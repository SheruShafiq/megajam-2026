"""Write the landmarks for rigging the human's male protagonist model (Handoff/characters_in/protagonist_v1) with rig_fit.py.

  python Handoff/anim/protagonist_v1_landmarks.py <meshy_joints.json> <out.json>

Body joints: Meshy's auto-rig of the same subdivided mesh (task 01a1d169-43c2-74fc-8474-afb1eb1a5806, 5 credits), used
only as measured points. Hand joints: read from exact cross-sections of his left hand (rig_slices.py, every 6 mm).
His palms face forward: the thumb sticks out to the side (+x on the left hand) and ends near x 0.49; the index finger
parts from the palm at z 0.784, the others at 0.766; tips at 0.727 (index, little) and 0.703 (middle, ring); the
fingers curl a little forward. Each finger's knuckle sits 2 cm above where it parts; its two inner joints at 45 % and
75 % of the way to the tip. The right hand is the left mirrored across x = 0 and moved by the difference between the
two wrists. Blender metres, z up, front -Y. Written during the jam (2026-11-12).
"""
import json
import sys

mj = json.load(open(sys.argv[1]))["joints"]
J = lambda n: mj[n]["head"]
L = {
    "pelvis": J("Hips"), "neck_01": J("neck"), "head": J("Head"), "head_top": [-0.004, 0.0, 1.77],
    "clavicle_l": J("LeftShoulder"), "upperarm_l": J("LeftArm"), "lowerarm_l": J("LeftForeArm"), "hand_l": J("LeftHand"),
    "clavicle_r": J("RightShoulder"), "upperarm_r": J("RightArm"), "lowerarm_r": J("RightForeArm"), "hand_r": J("RightHand"),
    "thigh_l": J("LeftUpLeg"), "calf_l": J("LeftLeg"), "foot_l": J("LeftFoot"), "ball_l": J("LeftToeBase"), "toe_l": [0.29, -0.12, 0.02],
    "thigh_r": J("RightUpLeg"), "calf_r": J("RightLeg"), "foot_r": J("RightFoot"), "ball_r": J("RightToeBase"), "toe_r": [-0.294, -0.12, 0.02],
}


def finger(mcp, tip):
    def at(f):
        return [mcp[i] + (tip[i] - mcp[i]) * f for i in range(3)]
    return mcp, at(0.45), at(0.75), tip


hand_l = {}
for name, mcp, tip in (("index", [0.443, -0.072, 0.795], [0.463, -0.123, 0.727]),
                       ("middle", [0.418, -0.077, 0.785], [0.434, -0.143, 0.703]),
                       ("ring", [0.392, -0.074, 0.785], [0.412, -0.135, 0.703]),
                       ("pinky", [0.368, -0.072, 0.782], [0.380, -0.117, 0.727])):
    a, b, c, t = finger(mcp, tip)
    hand_l.update({name + "_01": a, name + "_02": b, name + "_03": c, name + "_tip": t})
hand_l.update({"thumb_01": [0.405, -0.045, 0.865], "thumb_02": [0.440, -0.075, 0.848], "thumb_03": [0.465, -0.095, 0.838],
               "thumb_tip": [0.490, -0.110, 0.825]})
wl, wr = J("LeftHand"), J("RightHand")
dx, dy, dz = wr[0] + wl[0], wr[1] - wl[1], wr[2] - wl[2]
for k, (x, y, z) in hand_l.items():
    L[k + "_l"] = [x, y, z]
    L[k + "_r"] = [-x + dx, y + dy, z + dz]
json.dump({"joints": L}, open(sys.argv[2], "w"), indent=1)
print("landmarks:", len(L))
