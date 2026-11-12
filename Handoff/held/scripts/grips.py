"""Grip transforms per body: where a held thing sits in each hand bone's space, from each body's own skeleton.

  python Handoff/held/scripts/grips.py [--into-palm 3.0] [--along-fingers 7.5]

Today the game uses one pair (ACGripRight / ACGripLeft in ACPoses.h) computed from the accused's skeleton for all
four bodies. This computes the same thing (tools/pose/posekit.py Skeleton.grip: the point between palm and the
middle of the finger roots, in the hand bone's frame; thing +X out of the thumb side, +Z along the fingers) for
every body, and prints how far each body's grip is from the shared one. Pure Python; reads
AsCharged/Poses/<body>_skeleton.json. Written during the jam (2026-11-12).
"""
import argparse
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools", "pose"))
import posekit  # noqa: E402

SHARED = {"r": ((0.011961, 0.050466, 0.027595, 0.998273), (0.922, -3.153, 7.380)),
          "l": ((-0.003648, -0.016993, 0.999754, 0.013776), (-0.140, -3.251, 7.393))}


def angle_between(q1, q2):
    d = abs(sum(a * b for a, b in zip(q1, q2)))
    return math.degrees(2 * math.acos(min(1.0, d)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--into-palm", type=float, default=3.0)
    ap.add_argument("--along-fingers", type=float, default=7.5)
    a = ap.parse_args()
    out = {}
    for body in ("accused", "wife", "brother", "faceless"):
        sk = posekit.Skeleton.load(os.path.join(REPO, "AsCharged", "Poses", "%s_skeleton.json" % body))
        out[body] = {}
        for side in ("r", "l"):
            pos, rot = sk.grip(side, a.into_palm, a.along_fingers)
            spos, srot = SHARED[side][1], SHARED[side][0]
            off = math.dist(pos, spos)
            out[body][side] = {"rotation_xyzw": [round(v, 6) for v in rot], "location_cm": [round(v, 3) for v in pos],
                               "vs_shared_cm": round(off, 2), "vs_shared_deg": round(angle_between(rot, srot), 1)}
            print("%-9s %s  loc %s  rot %s   differs from the shared grip by %.2f cm, %.1f deg" % (
                body, side, out[body][side]["location_cm"], out[body][side]["rotation_xyzw"], off, out[body][side]["vs_shared_deg"]))
    json.dump(out, open(os.path.join(REPO, "Handoff", "held", "grips.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
