"""Score Kimodo variations (the .npz files kimodo_gen.py writes) by measurement, so the pick is not by eye:
the right hand's fastest fall (m/s, the blow), how far the torso tips from upright at worst (degrees), how far the
hips drop (cm, knee bend), the hips' height range (a seated clip stays near 50 cm), how far the hand rises above
where it starts (cm) and how far the feet slide (cm). Written during the jam (2026-11-13).

    python AsCharged/Scripts/kimodo_score.py D:/t/gen/kimodo/strike*_v*.npz
"""
import glob
import sys

import numpy as np


def qmat(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def world(d):
    """Joint positions (frames, joints, 3), metres, Y up."""
    names = list(d["names"])
    P, R, par = d["positions"], d["rotations"], d["parents"]
    out = np.zeros((P.shape[1], len(names), 3))
    for f in range(P.shape[1]):
        G = [None] * len(names)
        G[0] = qmat(R[0, f])
        out[f, 0] = P[0, f]
        for s in range(1, len(names)):
            p = par[s - 1]
            ps = 0 if (p < 0 or p == s - 1) else p + 1
            out[f, s] = out[f, ps] + G[ps] @ P[s, f]
            G[s] = G[ps] @ qmat(R[s, f])
    return names, out


def score(path):
    d = np.load(path)
    names, W = world(d)
    fps = float(d["fps"])
    i = {n: k for k, n in enumerate(names)}
    hand = W[:, i["RightHand"]]
    fall = -np.diff(hand[:, 1]) * fps
    up = W[:, i["Head"]] - W[:, i["Hips"]]
    tilt = np.degrees(np.arccos(np.clip(up[:, 1] / np.linalg.norm(up, axis=1), -1, 1)))
    hips_drop = (W[0, i["Hips"], 1] - W[:, i["Hips"], 1].min()) * 100
    slide = max(np.linalg.norm((W[:, i[k]] - W[0, i[k]])[:, [0, 2]], axis=1).max() for k in ("LeftFoot", "RightFoot")) * 100
    return {"clip": path.replace("\\", "/").rsplit("/", 1)[-1], "blow_m_s": round(fall.max(), 2),
            "blow_at_s": round(int(fall.argmax()) / fps, 2), "hand_top_m": round(hand[:, 1].max(), 2),
            "tilt_max_deg": round(tilt.max(), 1), "hips_drop_cm": round(hips_drop, 1),
            "hips_cm": [round(W[:, i["Hips"], 1].min() * 100), round(W[:, i["Hips"], 1].max() * 100)],
            "hand_rise_cm": round((hand[:, 1].max() - hand[0, 1]) * 100), "foot_slide_cm": round(slide, 1)}


if __name__ == "__main__":
    for pattern in sys.argv[1:]:
        for p in sorted(glob.glob(pattern)):
            print(score(p))
