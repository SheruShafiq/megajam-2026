"""Turn a BVH motion clip into a GLB Unreal can import: the BVH skeleton plus a plain stick body skinned
rigidly to it (Unreal needs a skinned mesh to create a skeleton), with the motion as one animation.

  blender --background --python Handoff/anim/scripts/bvh_to_glb.py -- <clip.bvh> <out.glb> [--name A_Clip]

Metres in, metres out; the glTF exporter writes Unreal-ready units (CLAUDE.md: GLB keeps bone scale 1, and
"slide to zero" so the clip starts on its first frame). Written during the jam (2026-11-12).
"""
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]
name = argv[argv.index("--name") + 1] if "--name" in argv else "Motion"
# --start / --end: seconds of the clip to keep (Nov 13: the judge's presiding clip steps out at 7.2 s; the strike
# has two blows and only the first is wanted)
start_s = float(argv[argv.index("--start") + 1]) if "--start" in argv else None
end_s = float(argv[argv.index("--end") + 1]) if "--end" in argv else None

bpy.ops.wm.read_factory_settings(use_empty=True)
if src.lower().endswith(".fbx"):   # Meshy text-to-motion "prime" gives FBX; its own mesh is dropped for the stick body
    bpy.ops.import_scene.fbx(filepath=src, use_anim=True)
    for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
        bpy.data.objects.remove(o, do_unlink=True)
    # its armature comes in at scale 0.01 (centimetres): baked, or the clip reaches Unreal a hundredth the size
    a0 = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
    bpy.ops.object.select_all(action="DESELECT")
    a0.select_set(True)
    bpy.context.view_layer.objects.active = a0
    # Mixamo's FBX (Nov 13) comes in at scale 1 with its bones in centimetres: a person 170 "metres" tall. A skeleton
    # over 5 m tall is put at a hundredth first, so both kinds bake the same way below.
    tall = max((a0.matrix_world @ b.head_local).z for b in a0.data.bones)
    if tall > 5.0:
        a0.scale = a0.scale * 0.01
        bpy.context.view_layer.update()
    k = a0.scale.x
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if a0.animation_data and a0.animation_data.action and abs(k - 1.0) > 1e-6:
        act0 = a0.animation_data.action
        curves = list(getattr(act0, "fcurves", []) or [])
        for layer in getattr(act0, "layers", []):          # Blender 5: layered actions keep curves in channel bags
            for strip in layer.strips:
                for bag in getattr(strip, "channelbags", []):
                    curves += list(bag.fcurves)
        for fc in curves:   # the keyed positions were in the old units too
            if fc.data_path.endswith(".location"):
                for kp in fc.keyframe_points:
                    kp.co[1] *= k
                    kp.handle_left[1] *= k
                    kp.handle_right[1] *= k
    fps_src = bpy.context.scene.render.fps
else:
    bpy.ops.import_anim.bvh(filepath=src, global_scale=0.01, update_scene_fps=True, update_scene_duration=True,
                            axis_forward="-Z", axis_up="Y")
arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
act = arm.animation_data.action
act.name = name
first, last = int(act.frame_range[0]), int(act.frame_range[1])
fps = bpy.context.scene.render.fps / bpy.context.scene.render.fps_base
if start_s is not None:
    first = max(first, first + int(round(start_s * fps)))
if end_s is not None:
    last = min(last, int(act.frame_range[0]) + int(round(end_s * fps)))
bpy.context.scene.frame_start, bpy.context.scene.frame_end = first, last
bpy.context.scene.frame_set(first)

# A thin box along every bone (in rest pose), weighted 100% to that bone.
mesh = bpy.data.meshes.new("StickBody")
body = bpy.data.objects.new("StickBody", mesh)
bpy.context.scene.collection.objects.link(body)
bm = bmesh.new()
groups = []
for bone in arm.data.bones:
    head, tail = arm.matrix_world @ bone.head_local, arm.matrix_world @ bone.tail_local
    length = (tail - head).length
    if length < 1e-4:
        continue
    start = len(bm.verts)
    r = max(0.008, min(0.03, length * 0.12))
    axis = (tail - head).normalized()
    side = axis.cross(Vector((0, 0, 1)) if abs(axis.z) < 0.9 else Vector((1, 0, 0))).normalized()
    up = axis.cross(side).normalized()
    ring = [side * r + up * r, -side * r + up * r, -side * r - up * r, side * r - up * r]
    vs = [bm.verts.new(head + o) for o in ring] + [bm.verts.new(tail + o) for o in ring]
    for i in range(4):
        j = (i + 1) % 4
        bm.faces.new((vs[i], vs[j], vs[4 + j], vs[4 + i]))
    bm.faces.new((vs[3], vs[2], vs[1], vs[0]))
    bm.faces.new((vs[4], vs[5], vs[6], vs[7]))
    groups.append((bone.name, list(range(start, start + 8))))
bm.to_mesh(mesh)
bm.free()
for bone_name, verts in groups:
    g = body.vertex_groups.new(name=bone_name)
    g.add(verts, 1.0, "REPLACE")
body.parent = arm
mod = body.modifiers.new("Armature", "ARMATURE")
mod.object = arm

bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
body.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=True, export_yup=True,
                          export_skins=True, export_animations=True, export_anim_slide_to_zero=True,
                          export_force_sampling=True, export_frame_range=True, export_def_bones=False)
print("BVH2GLB wrote %s: %d bones, frames %d..%d, action %s" % (dst, len(arm.data.bones), first, last, name))
