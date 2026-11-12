"""A rest stance with a held pistol, made from a body's idle clip: the right arm carried out from the thigh and the
wrist turned so the barrel points at the floor ahead. Every frame gets the same two turns, so the result loops as
cleanly as the idle does.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/held/scripts/make_rest.py --body Accused [--src Idle] [--dst Pistol_Rest] [--out-cm 8]
         [--barrel 0,0.5,-0.87] [--grip-key r_fist]

1. The arm: upperarm_r and everything under it turn about the body's forward axis (component +Y) through the
   shoulder joint, by the angle that moves the hand --out-cm further out (component -X) at the clip's first frame.
2. The wrist: hand_r and its children turn about the wrist by the shortest turn that brings the barrel (grip +Z, from
   grips.json) onto --barrel (component space: +Y forward, +Z up), recomputed per frame.
Parents are read from AsCharged/Poses/<body>_skeleton.json; written with tools/pose/ue_write_anim.py.
Written during the jam (2026-11-12).
"""
import argparse
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
sys.path.insert(0, os.path.join(REPO, "Handoff", "anim", "scripts"))
import uemcp  # noqa: E402
from mirror_clip import qinv, qmul, qrot  # noqa: E402
from compose_grip import _under  # noqa: E402


def axis_angle(axis, deg):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    s = math.sin(math.radians(deg) / 2)
    return np.array([axis[0] * s, axis[1] * s, axis[2] * s, math.cos(math.radians(deg) / 2)])


def arc(u, v):
    u = u / np.linalg.norm(u)
    v = v / np.linalg.norm(v)
    c = float(np.dot(u, v))
    if c < -0.9999:
        return axis_angle(np.cross(u, [1, 0, 0]) if abs(u[0]) < 0.9 else np.cross(u, [0, 1, 0]), 180)
    x = np.cross(u, v)
    q = np.array([x[0], x[1], x[2], 1.0 + c])
    return q / np.linalg.norm(q)


def turn(f, idxs, R, pivot):
    for i in idxs:
        f[i, :4] = qmul(R, f[i, :4])
        f[i, 4:7] = pivot + qrot(R, f[i, 4:7] - pivot)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--src", default="Idle")
    ap.add_argument("--dst", default="Pistol_Rest")
    ap.add_argument("--out-cm", type=float, default=8.0)
    ap.add_argument("--barrel", default="0,0.5,-0.87")
    ap.add_argument("--grip-key", default="r_fist")
    a = ap.parse_args()
    c = uemcp.Client(timeout=900)
    d = c.python(os.path.join(REPO, "Handoff", "anim", "scripts", "ue_pose_dump.py"),
                 {"anim": "/Game/Anim/%s/A_%s" % (a.body, a.src), "fps": 30})
    names = d["names"]
    idx = {n: i for i, n in enumerate(names)}
    skel = json.load(open(os.path.join(REPO, "AsCharged", "Poses", "%s_skeleton.json" % a.body.lower()), encoding="utf-8"))
    parent_of = {b["name"]: b["parent"] for b in skel["bones"]}
    gq = np.array(json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))[a.body.lower()][a.grip_key]["rotation_xyzw"])
    ua, h = idx["upperarm_r"], idx["hand_r"]
    arm = [ua] + [i for i, n in enumerate(names) if _under(n, "upperarm_r", parent_of)]
    hand = [h] + [i for i, n in enumerate(names) if _under(n, "hand_r", parent_of)]
    target = np.array([float(v) for v in a.barrel.split(",")])
    f0 = np.array(d["frames"][0])
    # the angle that moves the hand out by out_cm: hand's distance below the shoulder in the X-Z plane
    rel = f0[h, 4:7] - f0[ua, 4:7]
    r = math.hypot(rel[0], rel[2])
    ang = math.degrees(math.asin(min(a.out_cm / max(r, 1e-6), 0.9)))
    # positive turn about +Y moves a point below the shoulder toward -X (the right side, outward)
    R_arm = axis_angle([0, 1, 0], ang)
    bones = {n: {"pos": [], "rot": []} for n in names}
    report = []
    for fr in d["frames"]:
        f = np.array(fr)
        turn(f, arm, R_arm, f[ua, 4:7].copy())
        barrel = qrot(qmul(f[h, :4], gq), np.array([0.0, 0.0, 1.0]))
        turn(f, hand, arc(barrel, target), f[h, 4:7].copy())
        for i, n in enumerate(names):
            par = parent_of.get(n, "None")
            q, p = f[i, :4], f[i, 4:7]
            if par in idx:
                j = idx[par]
                lq = qmul(qinv(f[j, :4]), q)
                lp = qrot(qinv(f[j, :4]), p - f[j, 4:7])
            else:
                lq, lp = q, p
            bones[n]["pos"].append([float(v) for v in lp])
            bones[n]["rot"].append([float(v) for v in lq / np.linalg.norm(lq)])
        report.append(f[h, 4:7].tolist())
    mesh = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s.SK_%s" % (a.body, a.body.lower(), a.body, a.body)
    w = c.python(os.path.join(REPO, "tools", "pose", "ue_write_anim.py"),
                 {"mesh": mesh, "folder": "/Game/Anim/" + a.body, "name": "A_" + a.dst, "fps": 30, "bones": bones, "save": True})
    print("rest %s: arm out %.1f deg (hand %.1f cm out at frame 0), hand frame 0 %s -> %s"
          % (a.body, ang, a.out_cm, [round(v, 1) for v in f0[h, 4:7]], w))


if __name__ == "__main__":
    main()
