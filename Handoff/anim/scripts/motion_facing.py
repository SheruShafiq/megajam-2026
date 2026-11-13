"""Which way does a motion clip face, and how far does its root travel? (Blender, background)

  blender --background --python motion_facing.py -- <clip.bvh|clip.fbx|clip.glb> [...]

Per file: the armature object's scale, the hips' height at the first frame and their travel over the clip, and the facing:
heel (ankle) to toe at the first frame, both feet averaged, as a horizontal direction. Game bodies face -Y in Blender
(Unreal +Y). Written during the jam (2026-11-13): a presiding clip arrived on the judge mirrored front to back.
"""
import sys

import bpy
from mathutils import Vector


def find(arm, *names):
    low = {b.name.lower(): b.name for b in arm.pose.bones}
    for n in names:
        if n.lower() in low:
            return low[n.lower()]
    return None


for src in sys.argv[sys.argv.index("--") + 1:]:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if src.lower().endswith(".fbx"):
        bpy.ops.import_scene.fbx(filepath=src, use_anim=True)
    elif src.lower().endswith(".bvh"):
        bpy.ops.import_anim.bvh(filepath=src, global_scale=0.01, axis_forward="-Z", axis_up="Y")
    else:
        bpy.ops.import_scene.gltf(filepath=src)
    arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
    act = arm.animation_data.action if arm.animation_data else None
    f0, f1 = (int(act.frame_range[0]), int(act.frame_range[1])) if act else (1, 1)
    hips = find(arm, "Hips", "Pelvis", "pelvis", "Root")
    feet = [(find(arm, "LeftFoot", "L_Ankle", "foot_l"), find(arm, "LeftToeBase", "L_Foot", "ball_l")),
            (find(arm, "RightFoot", "R_Ankle", "foot_r"), find(arm, "RightToeBase", "R_Foot", "ball_r"))]
    bpy.context.scene.frame_set(f0)
    M = arm.matrix_world
    h0 = M @ arm.pose.bones[hips].head
    d = Vector()
    for heel, toe in feet:
        if heel and toe:
            d += (M @ arm.pose.bones[toe].head) - (M @ arm.pose.bones[heel].head)
    d.z = 0
    bpy.context.scene.frame_set(f1)
    h1 = M @ arm.pose.bones[hips].head
    print("FACING %s | object scale %s | hips z %.3f m, travel %.3f m | faces (%.2f, %.2f) -> %s" % (
        src.rsplit("\\", 1)[-1], tuple(round(s, 3) for s in arm.scale), h0.z, (h1 - h0).length, d.normalized().x, d.normalized().y,
        "-Y (as the game bodies)" if d.normalized().y < -0.7 else "+Y (mirrored: turn it 180)" if d.normalized().y > 0.7 else "sideways"))
