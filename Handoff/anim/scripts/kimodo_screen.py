"""Screen Kimodo variations before anything is imported (Nov 13, after the human's "her arms cross through each other,
painfully slow, none of it feels trained"): the arms' closest approach (cm, from shoulder to fingertip; under 7 the
sleeves meet), the knife hand's top speed (m/s) and when, the hips' height range (a crouch), how fast the feet move
(m/s, mean: light, quick feet score higher) and for walks the steps per second.

  python Handoff/anim/scripts/kimodo_screen.py D:/t/gen/kimodo/vee2/cut_v*.npz

Written during the jam (2026-11-13, claude-anim).
"""
import os, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "AsCharged", "Scripts"))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kimodo_score import world  # noqa: E402
from joint_limits import seg_gap  # noqa: E402

for f in sys.argv[1:]:
    d = np.load(f)
    n, W = world(d)
    W = W * 100.0                                   # cm
    J = lambda b: W[:, n.index(b)]
    arm = lambda s: [(J(s + "Arm"), J(s + "ForeArm")), (J(s + "ForeArm"), J(s + "Hand")), (J(s + "Hand"), J(s + "HandMiddleEnd"))]
    gaps = [min(seg_gap(a[k], b[k], c[k], e[k]) for a, b in arm("Left") for c, e in arm("Right")) for k in range(len(W))]
    hand = np.linalg.norm(np.diff(J("RightHand"), axis=0), axis=1) * 30 / 100
    feet = (np.linalg.norm(np.diff(J("LeftFoot"), axis=0), axis=1) + np.linalg.norm(np.diff(J("RightFoot"), axis=0), axis=1)) * 15 / 100
    hips = J("Hips")[:, 1]
    lf, rf = J("LeftFoot")[:, 1], J("RightFoot")[:, 1]
    lifts = sum(1 for k in range(1, len(lf)) for y in (lf, rf) if y[k] > y.min() + 6 and y[k - 1] <= y.min() + 6)
    k = int(np.argmax(hand))
    print("%-14s arms min %5.1f cm (%3d%% of frames under 7)  hand top %4.1f m/s at %.2f s  hips %3.0f-%3.0f cm  feet %.2f m/s  steps/s %.1f" % (
        os.path.basename(f), min(gaps), 100 * np.mean(np.array(gaps) < 7), hand[k], (k + 0.5) / 30, hips.min(), hips.max(),
        feet.mean(), lifts / (len(lf) / 30)))
