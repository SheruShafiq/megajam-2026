"""Landmarks for rig_fit.py for the human's second Meshy cast (Nov 13 evening): Clyde (model 10), the judge (model 4),
Axon (model 3), each reduced to 60,000 triangles by body_base.py.

  python cast_landmarks.py <clyde|judge|axon|hand_measure.json> <meshy_joints.json> <out.json>

Body joints: the Meshy auto-rig of the same reduced mesh (5 credits each, DEVLOG ledger), used only as points; arms
made symmetric (mean of left and mirrored right), since cross-sections show each mesh's two hands mirror to the mm.
Hands: read from exact cross-sections of the left hand (rig_slices.py, every 4 mm, across x and horizontally), then
mirrored across x = 0 for the right. Blender metres, z up, front -Y, the body's left +X.

Fingers are paths (knuckle, points along the finger, tip); the two inner joints sit at 45 % and 75 % of the path's
length from the knuckle, so a curled finger (Axon's rest) gets its joints on the curve, not on a chord.
For the gloved hands (Clyde, the judge) the fingers lie close and part only near the tips, which hides the knuckles in
the sections; there the knuckle is put on the hand's own axis (wrist -> middle tip) at 57 % of the hand's length for
the middle finger (index 2 mm, ring 3 mm, little 10 mm nearer the wrist), and at 90 % of the finger's sideways offset.
Written during the jam (2026-11-13, claude-cast).
"""
import json
import sys

import numpy as np

who, joints_path, out_path = sys.argv[1], sys.argv[2], sys.argv[3]
mj = json.load(open(joints_path))
J = {k: np.array(v["head"]) for k, v in mj["joints"].items()}
top = mj["mesh_hi"][2]

# --- measured left hands (see the docstring); tips and thumbs from the sections -----------------------------------
HANDS = {
    "clyde": {
        "wrist": (0.550, -0.020, 1.367),
        "straight": {"index": (0.708, -0.069, 1.360), "middle": (0.721, -0.046, 1.362),
                     "ring": (0.717, -0.023, 1.364), "pinky": (0.698, -0.002, 1.361)},
        "mcp_z": 1.366,
        "thumb": [(0.575, -0.045, 1.358), (0.612, -0.090, 1.350), (0.632, -0.100, 1.346), (0.647, -0.105, 1.345)],
    },
    "judge": {
        "wrist": (0.540, -0.048, 1.465),
        "straight": {"index": (0.686, -0.119, 1.451), "middle": (0.698, -0.096, 1.449),
                     "ring": (0.694, -0.069, 1.450), "pinky": (0.684, -0.049, 1.448)},
        "mcp_z": 1.458,
        "thumb": [(0.562, -0.080, 1.452), (0.590, -0.115, 1.442), (0.607, -0.123, 1.437), (0.624, -0.131, 1.433)],
    },
    "axon": {
        "wrist": (0.505, 0.083, 1.420),
        # his fingers rest curled down: knuckle, points down the curve, tip (horizontal and across-x sections)
        "paths": {
            "index": [(0.597, 0.061, 1.411), (0.612, 0.058, 1.402), (0.622, 0.059, 1.388), (0.631, 0.062, 1.366), (0.632, 0.061, 1.359)],
            "middle": [(0.600, 0.080, 1.413), (0.618, 0.080, 1.404), (0.633, 0.081, 1.388), (0.641, 0.080, 1.372), (0.645, 0.080, 1.365)],
            "ring": [(0.599, 0.098, 1.412), (0.616, 0.099, 1.402), (0.628, 0.099, 1.386), (0.634, 0.098, 1.371), (0.636, 0.098, 1.366)],
            "pinky": [(0.596, 0.114, 1.409), (0.610, 0.116, 1.400), (0.620, 0.118, 1.388), (0.624, 0.117, 1.376), (0.627, 0.117, 1.370)],
        },
        "thumb": [(0.532, 0.066, 1.405), (0.560, 0.048, 1.392), (0.580, 0.043, 1.378), (0.596, 0.043, 1.363)],
    },
}.get(who) or json.load(open(who))      # or a hand measured by cast_hand_measure.py (the background cast)


def along(path, f):
    p = np.array(path, float)
    seg = np.linalg.norm(np.diff(p, axis=0), axis=1)
    s = np.concatenate([[0], np.cumsum(seg)]) / seg.sum()
    i = min(np.searchsorted(s, f, side="right") - 1, len(seg) - 1)
    t = (f - s[i]) / (s[i + 1] - s[i])
    return p[i] + (p[i + 1] - p[i]) * t


hand = {}
w = np.array(HANDS["wrist"])
if "straight" in HANDS:
    tips = {k: np.array(v) for k, v in HANDS["straight"].items()}
    u = tips["middle"] - w
    u[2] = 0
    u /= np.linalg.norm(u)
    lat = np.array([-u[1], u[0], 0.0])           # in the floor plane, across the hand
    L = float(np.dot(tips["middle"] - w, u))
    back = {"index": 0.002, "middle": 0.0, "ring": 0.003, "pinky": 0.010}
    paths = {}
    for f, t in tips.items():
        mcp = w + u * (0.57 * L - back[f]) + lat * 0.9 * float(np.dot(t - w, lat))
        mcp[2] = HANDS["mcp_z"]
        paths[f] = [tuple(mcp), tuple(t)]
else:
    paths = HANDS["paths"]
for f, p in paths.items():
    hand[f + "_01"] = np.array(p[0], float)
    hand[f + "_02"] = along(p, 0.45)
    hand[f + "_03"] = along(p, 0.75)
    hand[f + "_tip"] = np.array(p[-1], float)
for i, n in enumerate(("thumb_01", "thumb_02", "thumb_03", "thumb_tip")):
    hand[n] = np.array(HANDS["thumb"][i], float)
hand["hand"] = w

mir = lambda p: np.array([-p[0], p[1], p[2]])
sym = lambda a, b: (J[a] + mir(J[b])) / 2           # mean of a left joint and the mirrored right one
L = {
    "pelvis": J["Hips"], "neck_01": J["neck"], "head": J["Head"], "head_top": np.array([J["Head"][0], J["Head"][1], top - 0.02]),
}
for side, f in (("l", lambda p: p), ("r", mir)):
    L["clavicle_" + side] = f(sym("LeftShoulder", "RightShoulder"))
    L["upperarm_" + side] = f(sym("LeftArm", "RightArm"))
    L["lowerarm_" + side] = f(sym("LeftForeArm", "RightForeArm"))
    for k, v in hand.items():
        L[k + "_" + side] = f(v)
    leg = "Left" if side == "l" else "Right"
    L["thigh_" + side] = J[leg + "UpLeg"]
    L["calf_" + side] = J[leg + "Leg"]
    L["foot_" + side] = J[leg + "Foot"]
    L["ball_" + side] = J[leg + "ToeBase"]
    L["toe_" + side] = J[leg + "ToeBase"] + np.array([0, -0.06, 0])
    L["toe_" + side][2] = 0.02
json.dump({"joints": {k: [round(float(x), 5) for x in v] for k, v in L.items()}}, open(out_path, "w"), indent=1)
print("landmarks", who, len(L), "wrist->middle tip %.3f m" % np.linalg.norm(np.array(paths["middle"][-1]) - w))
