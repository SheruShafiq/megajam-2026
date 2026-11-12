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

# Clean the automatic skin weights, by plain rules. v2 (Handoff/anim, 2026-11-12) adds rule 0 and moves
# the centre line of rule 1; rules 1 and 2 are otherwise the original's.
#   0. NEW: no vertex takes weight from a helper bone that does not deform: root and the ik_* bones.
#      Rodin's rig gives them real weight (the wife's shins took 23% from ik_foot_root, her thighs 16%
#      from root, her hands 8-9% from ik_hand_*). Animation does not move those bones with the limb, so
#      that share of every vertex stays behind: the trousers web between the legs in a stride.
#   1. a vertex clearly on one side of the legs takes no weight from the other side's leg bones. v2 measures
#      that side from the line midway between the two thigh bones, not from x = 0 (the accused's thighs sit
#      at +10.9 and -7.3 cm, so x = 0 was 1.8 cm off his own centre);
#   2. a vertex above the hip line takes no weight from any leg bone.
# Weights are then renormalised. A vertex left with nothing goes to the nearest deforming bone.
LEG = ("thigh", "calf", "foot", "ball")
HELPERS = {"root", "ik_foot_root", "ik_foot_l", "ik_foot_r", "ik_hand_root", "ik_hand_gun", "ik_hand_l", "ik_hand_r"}
bones = armature.data.bones
pelvis_z = (armature.matrix_world @ bones["pelvis"].head_local).z
mid_x = ((armature.matrix_world @ bones["thigh_l"].head_local).x + (armature.matrix_world @ bones["thigh_r"].head_local).x) / 2
segments = [(b.name, armature.matrix_world @ b.head_local, armature.matrix_world @ b.tail_local)
            for b in bones if b.name not in HELPERS]


def nearest_bone(co):
    best, best_d = "pelvis", 1e9
    for name, a, b in segments:
        ab = b - a
        t = max(0.0, min(1.0, (co - a).dot(ab) / max(ab.length_squared, 1e-12)))
        d = (a + ab * t - co).length
        if d < best_d:
            best, best_d = name, d
    return best


cleaned = {"helper": 0, "helper_weight": 0.0, "cross": 0, "above": 0, "orphans": 0}
for o in meshes:
    names = {g.index: g.name for g in o.vertex_groups}
    for v in o.data.vertices:
        co = o.matrix_world @ v.co
        drop = []
        for g in v.groups:
            name = names[g.group]
            if g.weight <= 0.0:
                continue
            if name in HELPERS:
                drop.append(g.group)
                cleaned["helper"] += 1
                cleaned["helper_weight"] += g.weight
                continue
            if not name.startswith(LEG):
                continue
            side = name[-2:]
            if co.z > pelvis_z + 0.015:
                drop.append(g.group)
                cleaned["above"] += 1
            elif (side == "_r" and co.x - mid_x > 0.012) or (side == "_l" and co.x - mid_x < -0.012):
                drop.append(g.group)          # the character's left is +X (it faces -Y)
                cleaned["cross"] += 1
        for index in drop:
            o.vertex_groups[index].remove([v.index])
        total = sum(g.weight for g in v.groups)
        if total <= 1e-6:
            name = nearest_bone(co)
            group = o.vertex_groups.get(name) or o.vertex_groups.new(name=name)
            group.add([v.index], 1.0, "REPLACE")
            cleaned["orphans"] += 1
        else:
            for g in v.groups:
                g.weight = g.weight / total
print("PREP weights: %d helper-bone weights removed (%.1f vertices' worth), %d cross-leg, %d above-hip; %d vertices "
      "re-given to their nearest bone; legs' centre line at x = %.3f"
      % (cleaned["helper"], cleaned["helper_weight"], cleaned["cross"], cleaned["above"], cleaned["orphans"], mid_x))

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
