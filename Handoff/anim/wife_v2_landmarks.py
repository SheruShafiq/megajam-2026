"""Write the landmarks for rigging the human's model 2 of the wife (Handoff/characters_in/wife_v2) with rig_fit.py.

  python Handoff/anim/wife_v2_landmarks.py <meshy_joints.json> <out.json>

Body joints: Meshy's auto-rig of the same mesh (task 01a1d157-0da1-75eb-830c-ad592b8f6030, 5 credits), used only as
measured points. Hand joints: read from exact cross-sections of her left hand (rig_slices.py, every 6 mm: the thumb
parts from the palm at z 0.84, the four fingers at 0.745; tips at 0.725 thumb, 0.652 index, 0.646 middle, 0.660 ring,
0.682 little); the right hand is the left mirrored across x = 0 and moved by the difference between the two wrists.
Blender metres, z up, front -Y. Written during the jam (2026-11-12).
"""
import json
import sys

mj = json.load(open(sys.argv[1]))["joints"]
J = lambda n: mj[n]["head"]
L = {
    "pelvis": J("Hips"), "neck_01": J("neck"), "head": J("Head"), "head_top": [0.0, -0.041, 1.69],
    "clavicle_l": J("LeftShoulder"), "upperarm_l": J("LeftArm"), "lowerarm_l": J("LeftForeArm"), "hand_l": J("LeftHand"),
    "clavicle_r": J("RightShoulder"), "upperarm_r": J("RightArm"), "lowerarm_r": J("RightForeArm"), "hand_r": J("RightHand"),
    "thigh_l": J("LeftUpLeg"), "calf_l": J("LeftLeg"), "foot_l": J("LeftFoot"), "ball_l": J("LeftToeBase"), "toe_l": [0.262, -0.14, 0.015],
    "thigh_r": J("RightUpLeg"), "calf_r": J("RightLeg"), "foot_r": J("RightFoot"), "ball_r": J("RightToeBase"), "toe_r": [-0.267, -0.135, 0.015],
}
hand_l = {
    "thumb_01": [0.267, -0.070, 0.835], "thumb_02": [0.263, -0.093, 0.804], "thumb_03": [0.258, -0.106, 0.768], "thumb_tip": [0.250, -0.113, 0.725],
    "index_01": [0.298, -0.083, 0.768], "index_02": [0.295, -0.092, 0.716], "index_03": [0.285, -0.093, 0.681], "index_tip": [0.268, -0.090, 0.652],
    "middle_01": [0.302, -0.060, 0.768], "middle_02": [0.300, -0.066, 0.712], "middle_03": [0.284, -0.062, 0.674], "middle_tip": [0.266, -0.057, 0.646],
    "ring_01": [0.302, -0.037, 0.765], "ring_02": [0.302, -0.038, 0.716], "ring_03": [0.290, -0.030, 0.684], "ring_tip": [0.274, -0.024, 0.660],
    "pinky_01": [0.298, -0.016, 0.760], "pinky_02": [0.304, -0.015, 0.718], "pinky_03": [0.296, -0.010, 0.697], "pinky_tip": [0.288, -0.006, 0.682],
}
wl, wr = J("LeftHand"), J("RightHand")
dx, dy, dz = wr[0] + wl[0], wr[1] - wl[1], wr[2] - wl[2]
for k, (x, y, z) in hand_l.items():
    L[k + "_l"] = [x, y, z]
    L[k + "_r"] = [-x + dx, y + dy, z + dz]
json.dump({"joints": L}, open(sys.argv[2], "w"), indent=1)
print("landmarks:", len(L))
