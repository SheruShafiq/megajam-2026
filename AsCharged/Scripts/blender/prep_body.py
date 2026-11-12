"""Make a Rodin-rigged body ready for Unreal: feet on the floor at the origin, a chosen height, clean
transforms, exported as GLB (the route proven to arrive with exact positions and bone scale 1;
the FBX arrives in Unreal with a root bone scaled 100).

  blender --background --python AsCharged/Scripts/blender/prep_body.py -- <rigged.fbx> <out.glb> [--height 1.80] [--diffuse tex.png]

Prints the size before and after and where the main bones ended up.
Written during the jam (2026-11-12). It changes proportions only by one uniform scale.
"""
import os
import sys

import bpy
from mathutils import Matrix, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]
height = float(argv[argv.index("--height") + 1]) if "--height" in argv else 1.80
diffuse = argv[argv.index("--diffuse") + 1] if "--diffuse" in argv else None

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)

objects = list(bpy.context.scene.objects)
armature = next(o for o in objects if o.type == "ARMATURE")
meshes = [o for o in objects if o.type == "MESH"]


def bounds():
    lo = Vector((1e9, 1e9, 1e9))
    hi = Vector((-1e9, -1e9, -1e9))
    bpy.context.view_layer.update()
    for o in meshes:
        for v in o.data.vertices:
            w = o.matrix_world @ v.co
            lo = Vector((min(lo.x, w.x), min(lo.y, w.y), min(lo.z, w.z)))
            hi = Vector((max(hi.x, w.x), max(hi.y, w.y), max(hi.z, w.z)))
    return lo, hi


lo, hi = bounds()
print("PREP before: height %.3f m, min z %.3f, centre x %.3f y %.3f" % (hi.z - lo.z, lo.z, (lo.x + hi.x) / 2, (lo.y + hi.y) / 2))
scale = height / (hi.z - lo.z)
# Feet to the floor, body centred over the origin, then one uniform scale about the origin.
fix = Matrix.Scale(scale, 4) @ Matrix.Translation((-(lo.x + hi.x) / 2, 0.0, -lo.z))
for o in objects:
    if o.parent is None:
        o.matrix_world = fix @ o.matrix_world
bpy.context.view_layer.update()

bpy.ops.object.select_all(action="DESELECT")
for o in [armature] + meshes:
    o.select_set(True)
bpy.context.view_layer.objects.active = armature
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

# The root bone goes to the floor at the origin with no rotation, so the skeleton's root is the ground point.
bpy.ops.object.mode_set(mode="EDIT")
root = armature.data.edit_bones.get("root")
if root:
    for child in root.children:
        child.use_connect = False
    root.head = Vector((0, 0, 0))
    root.tail = Vector((0, 0.1, 0))
    root.roll = 0.0
bpy.ops.object.mode_set(mode="OBJECT")

# Clean the automatic skin weights, by two plain rules (the generated rig lets each leg pull on the
# other and on the clothes above it, which webs the trousers and tears the hem in a deep lunge):
#   1. a vertex clearly on one side of the body takes no weight from the other side's leg bones;
#   2. a vertex above the hip line takes no weight from any leg bone.
# Weights are then renormalised. A vertex left with nothing is given to the pelvis.
LEG = ("thigh", "calf", "foot", "ball")
pelvis_z = (armature.matrix_world @ armature.data.bones["pelvis"].head_local).z
cleaned = {"cross": 0, "above": 0}
for o in meshes:
    names = {g.index: g.name for g in o.vertex_groups}
    pelvis_group = o.vertex_groups.get("pelvis")
    for v in o.data.vertices:
        co = o.matrix_world @ v.co
        drop = []
        for g in v.groups:
            name = names[g.group]
            if not name.startswith(LEG) or g.weight <= 0.0:
                continue
            side = name[-2:]
            if co.z > pelvis_z + 0.015:
                drop.append(g.group)
                cleaned["above"] += 1
            elif (side == "_r" and co.x > 0.012) or (side == "_l" and co.x < -0.012):
                drop.append(g.group)          # the character's left is +X (it faces -Y)
                cleaned["cross"] += 1
        for index in drop:
            o.vertex_groups[index].remove([v.index])
        total = sum(g.weight for g in v.groups)
        if total <= 1e-6:
            if pelvis_group:
                pelvis_group.add([v.index], 1.0, "REPLACE")
        else:
            for g in v.groups:
                g.weight = g.weight / total
print("PREP weights: %d cross-leg and %d above-hip leg weights removed" % (cleaned["cross"], cleaned["above"]))

if diffuse:
    image = bpy.data.images.load(os.path.abspath(diffuse))
    for o in meshes:
        for mat in o.data.materials:
            if not mat or not mat.use_nodes:
                continue
            bsdf = next((n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
            if not bsdf:
                continue
            tex = mat.node_tree.nodes.new("ShaderNodeTexImage")
            tex.image = image
            for link in list(bsdf.inputs["Base Color"].links):
                mat.node_tree.links.remove(link)
            mat.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])

lo, hi = bounds()
print("PREP after: height %.3f m, min z %.4f, x %.3f..%.3f, y %.3f..%.3f, scale applied %.4f" % (hi.z - lo.z, lo.z, lo.x, hi.x, lo.y, hi.y, scale))
for name in ("root", "pelvis", "spine_03", "head", "hand_l", "hand_r", "foot_l", "ball_l"):
    bone = armature.data.bones.get(name)
    if bone:
        h = armature.matrix_world @ bone.head_local
        print("PREP bone %-9s head (%.3f, %.3f, %.3f)" % (name, h.x, h.y, h.z))
print("PREP faces %d, armature scale %s" % (sum(len(o.data.polygons) for o in meshes), tuple(round(s, 4) for s in armature.scale)))

bpy.ops.object.select_all(action="DESELECT")
for o in [armature] + meshes:
    o.select_set(True)
bpy.context.view_layer.objects.active = armature
os.makedirs(os.path.dirname(os.path.abspath(dst)), exist_ok=True)
bpy.ops.export_scene.gltf(
    filepath=dst, export_format="GLB", use_selection=True, export_yup=True, export_apply=False,
    export_skins=True, export_def_bones=False, export_animations=False, export_materials="EXPORT",
)
print("PREP wrote " + dst)
