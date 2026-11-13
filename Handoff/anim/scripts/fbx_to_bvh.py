"""A Mixamo FBX (or any armature FBX) to a BVH in centimetres, with the armature's true rest (Mixamo's T-pose) as the
BVH rest, for the path that already works for Meshy and Kimodo motion (bvh_to_glb.py, import, retarget.py).

  blender --background --python Handoff/anim/scripts/fbx_to_bvh.py -- <in.fbx> <out.bvh>

Why (Nov 13): imported straight into Unreal with its character, a Mixamo clip's first animated frame became the
character's rest, so on Vee the elbows and knees stayed straight; through GLB the hips' travel came out a hundred
times too large. Mixamo's names lose their "mixamorig:" prefix. Written during the jam (2026-11-13, claude-anim).
"""
import sys

import bpy

src, dst = sys.argv[sys.argv.index("--") + 1:][:2]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src, use_anim=True)
for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
    bpy.data.objects.remove(o, do_unlink=True)
arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
for b in arm.data.bones:
    b.name = b.name.split(":")[-1]
act = arm.animation_data.action
lo, hi = int(act.frame_range[0]), int(act.frame_range[1])
bpy.context.scene.frame_start, bpy.context.scene.frame_end = lo, hi
bpy.context.view_layer.objects.active = arm
arm.select_set(True)
# the armature is at scale 0.01 with its bones in centimetres: 100 writes the BVH in centimetres, as Meshy's are
bpy.ops.export_anim.bvh(filepath=dst, frame_start=lo, frame_end=hi, global_scale=100.0 * arm.scale.x,
                        rotate_mode="NATIVE", root_transform_only=False)
print("BVH", dst, lo, hi, bpy.context.scene.render.fps)
