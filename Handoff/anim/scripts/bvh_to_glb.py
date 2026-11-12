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

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_anim.bvh(filepath=src, global_scale=0.01, update_scene_fps=True, update_scene_duration=True,
                        axis_forward="-Z", axis_up="Y")
arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
act = arm.animation_data.action
act.name = name
first, last = int(act.frame_range[0]), int(act.frame_range[1])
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
