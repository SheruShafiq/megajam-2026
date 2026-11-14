"""Give chosen bones of a fitted body the clip donor's rest orientation in the world (Blender, background), so the
donor's clips leave those parts of the body as they stand instead of bending them into the donor's posture.

  blender --background --python cast_match_rest.py -- <fitted.glb> <donor.glb> <out.glb> [--bones a,b,...]

Why: a body that shares a skeleton plays the donor's local rotations as they are, so at the donor's rest pose every
bone points where the donor's does. rig_fit.py turns each donor bone onto the new body's own joint line; where the two
bodies stand alike but their joints sit differently in the flesh (Axon's knee placed forward of his leg, his ankle
high above the ball of the shoe, the old brother's head carried forward), the donor's rest then bends the new body:
the lean, the tilted head and the shoes turned up that the human saw in play (Nov 13 night). For bones whose posture
the two share (pelvis, spine, neck, head, legs, feet) this copies the donor's world rest orientation; head positions
and lengths stay the new body's own. Arms and hands are left alone (a T and an A differ there by design).
Exported as split_skirt.py exports. Written during the jam (2026-11-13, claude-cast).
"""
import sys

import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
src, donor, dst = argv[0], argv[1], argv[2]
BONES = (argv[argv.index("--bones") + 1].split(",") if "--bones" in argv else
         ["pelvis", "spine_01", "spine_02", "spine_03", "neck_01", "head",
          "thigh_l", "thigh_r", "thigh_twist_01_l", "thigh_twist_01_r", "calf_l", "calf_r", "calf_twist_01_l",
          "calf_twist_01_r", "foot_l", "foot_r", "ball_l", "ball_r"])

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=donor)
ref = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
REF = {b.name: (ref.matrix_world @ b.matrix_local).to_3x3().normalized() for b in ref.data.bones}
for o in list(bpy.context.scene.objects):
    bpy.data.objects.remove(o, do_unlink=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
inv = arm.matrix_world.to_3x3().inverted()
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="EDIT")
done = []
for n in BONES:
    if n not in arm.data.edit_bones or n not in REF:
        continue
    eb = arm.data.edit_bones[n]
    head, length = eb.head.copy(), eb.length
    m = (inv @ REF[n]).to_4x4()
    m.translation = head
    eb.matrix = m
    eb.length = length
    done.append(n)
# forearms: rolled about their own length so the forearm stands to the hand as the donor's does; otherwise, with the
# hand matched by its knuckle line and the forearm only by its direction, the donor's clips twist the wrist (a body
# standing in a T fitted to a donor in an A: 60-70 degrees, the ponytail woman on the wife, Nov 14)
import math  # noqa: E402
from mathutils import Matrix  # noqa: E402
rolled = []
for s in "lr":
    hn = arm.data.edit_bones.get("hand_" + s)
    if hn is None or "hand_" + s not in REF:
        continue
    want = hn.matrix.to_3x3().normalized() @ REF["hand_" + s].inverted() @ REF["lowerarm_" + s]
    for n in ("lowerarm_" + s, "lowerarm_twist_01_" + s):
        eb = arm.data.edit_bones.get(n)
        if eb is None:
            continue
        have = eb.matrix.to_3x3().normalized()
        y = have.col[1]
        wx = want.col[0] - y * want.col[0].dot(y)
        hx = have.col[0]
        ang = math.atan2(hx.cross(wx).dot(y), hx.dot(wx))
        eb.roll += ang
        rolled.append("%s %.1f" % (n, math.degrees(ang)))
print("ROLLED", ", ".join(rolled))
bpy.ops.object.mode_set(mode="OBJECT")
bpy.ops.object.select_all(action="DESELECT")
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", export_yup=True, export_skins=True, export_animations=False)
print("MATCHED", len(done), "bones to the donor's world rest:", ",".join(done))
