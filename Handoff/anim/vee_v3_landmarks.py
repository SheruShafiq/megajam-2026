"""Write the landmarks for rigging Vee v3 (the human's Meshy model, dressed, reduced to 60,000 triangles) with rig_fit.py.

  python Handoff/anim/vee_v3_landmarks.py <meshy_joints.json> <out.json>

Body joints: Meshy's auto-rig of the same reduced mesh (task 01a1d216-ecf2-7150-afa2-a7f06e0cb83d, 5 credits), used
only as measured points; its two arms disagreed by 4 cm at the elbow, so each arm joint is the mean of left and right,
mirrored. She stands in a T, palms down. Hand joints read from exact cross-sections of her left hand across x
(rig_slices.py --axis-x, every 5 mm): the wrist at x 0.60, the thumb parts from the palm at 0.690 (forward, y -0.05,
lower) and ends at 0.730; the little finger parts at 0.715 (y +0.032, tip 0.762), the index at 0.720 (y -0.031, tip
0.802), the middle and ring at 0.730 (y -0.005 and +0.017, tips 0.805 and 0.792). Each knuckle 2.5 cm behind its
parting, a little higher; the two inner joints at 45 % and 75 % of the way to the tip. The right hand is the left
mirrored across x = 0 and moved by the difference between the two wrists. Blender metres, z up, front -Y.
Written during the jam (2026-11-13).
"""
import json
import sys

mj = json.load(open(sys.argv[1]))["joints"]
J = lambda n: mj[n]["head"]


def sym(left, right):
    a, b = J(left), J(right)
    m = [(abs(a[0]) + abs(b[0])) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2]
    return [m[0], m[1], m[2]], [-m[0], m[1], m[2]]


L = {"pelvis": J("Hips"), "neck_01": J("neck"), "head": J("Head"), "head_top": [0.0, -0.005, 1.68]}
for ours, theirs in (("clavicle", "Shoulder"), ("upperarm", "Arm"), ("lowerarm", "ForeArm"), ("hand", "Hand"),
                     ("thigh", "UpLeg"), ("calf", "Leg"), ("foot", "Foot"), ("ball", "ToeBase")):
    L[ours + "_l"], L[ours + "_r"] = sym("Left" + theirs, "Right" + theirs)
L["toe_l"], L["toe_r"] = [0.17, -0.15, 0.015], [-0.17, -0.15, 0.015]


def finger(mcp, tip):
    def at(f):
        return [mcp[i] + (tip[i] - mcp[i]) * f for i in range(3)]
    return mcp, at(0.45), at(0.75), tip


hand_l = {}
for name, part_x, y, tip_x, z in (("index", 0.720, -0.031, 0.802, 1.337), ("middle", 0.730, -0.005, 0.805, 1.335),
                                  ("ring", 0.730, 0.016, 0.792, 1.326), ("pinky", 0.715, 0.033, 0.762, 1.314)):
    a, b, c, t = finger([part_x - 0.025, y * 0.9, z + 0.008], [tip_x, y, z])
    hand_l.update({name + "_01": a, name + "_02": b, name + "_03": c, name + "_tip": t})
hand_l.update({"thumb_01": [0.625, -0.025, 1.332], "thumb_02": [0.665, -0.045, 1.318], "thumb_03": [0.700, -0.055, 1.311],
               "thumb_tip": [0.730, -0.065, 1.305]})
wl, wr = L["hand_l"], L["hand_r"]
dx, dy, dz = wr[0] + wl[0], wr[1] - wl[1], wr[2] - wl[2]
for k, (x, y, z) in hand_l.items():
    L[k + "_l"] = [x, y, z]
    L[k + "_r"] = [-x + dx, y + dy, z + dz]
json.dump({"joints": L}, open(sys.argv[2], "w"), indent=1)
print("landmarks:", len(L))
