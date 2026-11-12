# Editor Python (probe). ARGS: {"anim": "/Game/Anim/Accused/A_Pistol_Aim", "loc": [..], "rot": [x,y,z,w],
#   "muzzle": [4.9, 0, 17], "samples": 7}
# For a pistol held at the given grip (hand_r space): at evenly spaced times, is the gun upright (grip +X, the slide's
# side, against world up), does the barrel (grip +Z) point where the forearm (lowerarm_r -> hand_r) points (angle),
# and where is the muzzle (a point in grip space) in world and in hand_r space. World = component space here
# (the body stands at the origin facing +Y).
import math

import unreal

anim = unreal.load_asset(ARGS["anim"])
length = unreal.AnimationLibrary.get_sequence_length(anim)
n = ARGS.get("samples", 7)
W = unreal.AnimPoseSpaces.WORLD
g = unreal.Transform(location=unreal.Vector(*ARGS["loc"]), rotation=unreal.Quat(*ARGS["rot"]).rotator())
mz = unreal.Vector(*ARGS.get("muzzle", [4.9, 0.0, 17.0]))
rows = []
for i in range(n):
    t = length * i / max(n - 1, 1)
    p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, unreal.AnimPoseEvaluationOptions())
    hand = unreal.AnimPoseExtensions.get_bone_pose(p, "hand_r", W)
    low = unreal.AnimPoseExtensions.get_bone_pose(p, "lowerarm_r", W).translation
    grip = g * hand
    q = grip.rotation
    up = q.rotate_vector(unreal.Vector(1, 0, 0))
    barrel = q.rotate_vector(unreal.Vector(0, 0, 1))
    fore = hand.translation - low
    fl = fore.length()
    cosang = (barrel.x * fore.x + barrel.y * fore.y + barrel.z * fore.z) / max(fl, 1e-6)
    m = grip.transform_location(mz)
    mh = hand.inverse().transform_location(m)
    rows.append({"t": round(t, 2),
                 "slide_up_z": round(up.z, 2),
                 "barrel": [round(barrel.x, 2), round(barrel.y, 2), round(barrel.z, 2)],
                 "barrel_vs_forearm_deg": round(math.degrees(math.acos(max(-1.0, min(1.0, cosang)))), 1),
                 "muzzle_world": [round(m.x, 1), round(m.y, 1), round(m.z, 1)],
                 "muzzle_in_hand": [round(mh.x, 1), round(mh.y, 1), round(mh.z, 1)]})
{"length": round(length, 3), "rows": rows}
