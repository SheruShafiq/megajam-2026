"""Write the landmarks for rigging Clyde v2 (the human's Meshy model, dressed, reduced to 60,000 triangles) with rig_fit.py.

  python Handoff/anim/clyde_v2_landmarks.py <meshy_joints.json> <out.json>

Body joints: Meshy's auto-rig of the same reduced mesh (task 01a1d212-9633-7726-8c95-a8b9b23aebeb, 5 credits), used
only as measured points. He stands in a T, palms down, gloved. Hand joints read from exact cross-sections of his left
hand across x (rig_slices.py --axis-x, every 4 mm): the cuff ends at x 0.52, the wrist at 0.55, the thumb parts from
the palm at x 0.62 (forward, y -0.08) and ends at 0.648; the four fingers lie together and part at x 0.692, at y
-0.063 (index), -0.040, -0.015, +0.006 (little); tips at 0.708, 0.720, 0.716, 0.700. Fingers lying together hide the
knuckles in the sections: they sit 4.5 cm behind the parting (a gloved man's finger is about 7 cm), each finger's two
inner joints at 45 % and 75 % of the way to its tip. The right hand is the left mirrored across x = 0 and moved by the
difference between the two wrists. Blender metres, z up, front -Y. Written during the jam (2026-11-13).
"""
import json
import sys

mj = json.load(open(sys.argv[1]))["joints"]
J = lambda n: mj[n]["head"]
L = {
    "pelvis": J("Hips"), "neck_01": J("neck"), "head": J("Head"), "head_top": [0.0, -0.01, 1.77],
    "clavicle_l": J("LeftShoulder"), "upperarm_l": J("LeftArm"), "lowerarm_l": J("LeftForeArm"), "hand_l": J("LeftHand"),
    "clavicle_r": J("RightShoulder"), "upperarm_r": J("RightArm"), "lowerarm_r": J("RightForeArm"), "hand_r": J("RightHand"),
    "thigh_l": J("LeftUpLeg"), "calf_l": J("LeftLeg"), "foot_l": J("LeftFoot"), "ball_l": J("LeftToeBase"), "toe_l": [0.215, -0.205, 0.02],
    "thigh_r": J("RightUpLeg"), "calf_r": J("RightLeg"), "foot_r": J("RightFoot"), "ball_r": J("RightToeBase"), "toe_r": [-0.215, -0.2, 0.02],
}


def finger(mcp, tip):
    def at(f):
        return [mcp[i] + (tip[i] - mcp[i]) * f for i in range(3)]
    return mcp, at(0.45), at(0.75), tip


hand_l = {}
for name, y, tip_x in (("index", -0.063, 0.708), ("middle", -0.040, 0.720), ("ring", -0.015, 0.716), ("pinky", 0.006, 0.700)):
    mcp = [0.692 - 0.045 + (tip_x - 0.712) * 0.3, y * 0.85, 1.371]
    a, b, c, t = finger(mcp, [tip_x, y, 1.366])
    hand_l.update({name + "_01": a, name + "_02": b, name + "_03": c, name + "_tip": t})
hand_l.update({"thumb_01": [0.580, -0.040, 1.362], "thumb_02": [0.610, -0.068, 1.358], "thumb_03": [0.630, -0.080, 1.356],
               "thumb_tip": [0.648, -0.088, 1.355]})
wl, wr = J("LeftHand"), J("RightHand")
dx, dy, dz = wr[0] + wl[0], wr[1] - wl[1], wr[2] - wl[2]
for k, (x, y, z) in hand_l.items():
    L[k + "_l"] = [x, y, z]
    L[k + "_r"] = [-x + dx, y + dy, z + dz]
json.dump({"joints": L}, open(sys.argv[2], "w"), indent=1)
print("landmarks:", len(L))
