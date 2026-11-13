"""A finger curl that can only fold: every finger joint turns about one hinge axis, the hand's own across-the-knuckles
direction (hand-space X, index to pinky), so the fingers close toward the palm and never twist or splay. For rigs
whose finger bones rest at angles posekit's curl does not expect (the new judge, Nov 13: posekit bent his fingers
sideways into knots). The thumb folds about its own hinge (across the thumb and the palm's normal).

  python Handoff/held/scripts/hinge_curl.py --body judgev2 --object Gavel [--angles 55,75,45] [--thumb 15,30,30]

Writes the body's <Object>_R entry in Handoff/held/grip_curls.json (local rot and pos per finger bone, as
compose_grip.py reads it). Hand space: fingers point +Z, the palm faces -Y (measured on the judge, ue_fist_centre.py).
Written during the jam (2026-11-13).
"""
import argparse
import json
import os

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))


def qmul(a, b):
    x1, y1, z1, w1 = a
    x2, y2, z2, w2 = b
    return np.array([w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2, w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2,
                     w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2, w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2])


def qinv(q):
    return np.array([-q[0], -q[1], -q[2], q[3]]) / np.dot(q, q)


def qrot(q, v):
    p = qmul(qmul(q, np.array([v[0], v[1], v[2], 0.0])), qinv(q))
    return p[:3]


def axis_angle(axis, deg):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    s = np.sin(np.radians(deg) / 2)
    return np.array([axis[0] * s, axis[1] * s, axis[2] * s, np.cos(np.radians(deg) / 2)])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--object", required=True)
    ap.add_argument("--side", default="r")
    ap.add_argument("--angles", default="55,75,45", help="degrees at the knuckle, middle and last joint")
    ap.add_argument("--thumb", default="15,30,30")
    a = ap.parse_args()
    sk = json.load(open(os.path.join(REPO, "AsCharged", "Poses", "%s_skeleton.json" % a.body), encoding="utf-8"))
    B = {b["name"]: b for b in sk["bones"]}
    s = a.side
    angles = [float(v) for v in a.angles.split(",")]
    thumb = [float(v) for v in a.thumb.split(",")]
    out = {}
    report = {}
    for f in ("index", "middle", "ring", "pinky", "thumb"):
        names = ["%s_%02d_%s" % (f, k, s) for k in (1, 2, 3)]
        assert B[names[0]]["parent"] == "hand_" + s, (names[0], B[names[0]]["parent"])
        # rest chain in hand space
        P, Q = [], []
        pq, pp = np.array([0, 0, 0, 1.0]), np.zeros(3)
        for n in names:
            lq, lp = np.array(B[n]["rot"]), np.array(B[n]["pos"])
            pp = pp + qrot(pq, lp)
            pq = qmul(pq, lq)
            P.append(pp.copy())
            Q.append(pq.copy())
        # a tip point one last-segment length beyond the last joint, to report where the finger ends
        seg = P[2] - P[1]
        tip = P[2] + seg
        if f == "thumb":
            d = P[2] - P[0]
            axis = np.cross(d / np.linalg.norm(d), np.array([0.0, -1.0, 0.0]))   # fold toward the palm side
            degs = thumb
        else:
            axis = np.array([1.0, 0.0, 0.0])
            degs = angles
        # the sign that moves the tip toward the palm (-Y)
        t = axis_angle(axis, 20)
        if qrot(t, tip - P[0])[1] > (tip - P[0])[1]:
            axis = -axis
        rest_tip = tip.copy()
        for k in range(3):
            R = axis_angle(axis, degs[k])
            piv = P[k].copy()
            for j in range(k, 3):
                P[j] = piv + qrot(R, P[j] - piv)
                Q[j] = qmul(R, Q[j])
            tip = piv + qrot(R, tip - piv)
        for j, n in enumerate(names):
            parent_q = np.array([0, 0, 0, 1.0]) if j == 0 else Q[j - 1]
            lq = qmul(qinv(parent_q), Q[j])
            lq = lq / np.linalg.norm(lq) * (1 if lq[3] >= 0 else -1)
            out[n] = {"rot": [float(v) for v in lq], "pos": [float(v) for v in B[n]["pos"]]}
        report[f] = {"rest_tip": [round(v, 1) for v in rest_tip], "tip": [round(v, 1) for v in tip]}
    path = os.path.join(REPO, "Handoff", "held", "grip_curls.json")
    d = json.load(open(path, encoding="utf-8"))
    d["poses"].setdefault(a.body, {})["%s_%s" % (a.object, s.upper())] = out
    json.dump(d, open(path, "w"), indent=1)
    print(json.dumps(report))


if __name__ == "__main__":
    main()
