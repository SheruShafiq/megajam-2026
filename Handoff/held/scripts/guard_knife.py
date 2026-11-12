"""The knife guard: a body clip with the left forearm laid across the chest and a reverse-grip knife along it.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/held/scripts/guard_knife.py --body Accused [--base Pistol_Aim] [--dst Guard_Knife]
         [--hand -10,24,-6] [--elbow-side 1] [--keys "0:-10,24,-6;0.1:..."]

Per frame: the left wrist's target is --hand (cm, component axes: +X his left, +Y forward, +Z up) from spine_03, so the
guard rides the chest's breathing; upperarm_l / lowerarm_l are turned by a two-bone solve whose elbow bends toward
his left and down (the forearm then crosses the chest); hand_l is turned so that the knife (grip space of the left
hand: blade along -X, edge +Z; grips.json l_fist) lies along the forearm, blade toward the elbow, edge forward.
--keys moves the target over time (seconds: offset), eased, for a short move such as the deflect flick.
Fingers: the Knife_L curl. Written during the jam (2026-11-12).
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
from make_rest import arc, turn  # noqa: E402


def norm(v):
    return v / max(np.linalg.norm(v), 1e-9)


def mat_to_q(m):
    # columns are the frame's X, Y, Z in component space
    t = m[0, 0] + m[1, 1] + m[2, 2]
    if t > 0:
        s = math.sqrt(t + 1.0) * 2
        return np.array([(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, 0.25 * s])
    i = int(np.argmax([m[0, 0], m[1, 1], m[2, 2]]))
    j, k = (i + 1) % 3, (i + 2) % 3
    s = math.sqrt(1.0 + m[i, i] - m[j, j] - m[k, k]) * 2
    q = np.zeros(4)
    q[i] = 0.25 * s
    q[j] = (m[j, i] + m[i, j]) / s
    q[k] = (m[k, i] + m[i, k]) / s
    q[3] = (m[k, j] - m[j, k]) / s
    return q


def ease(x):
    return x * x * (3 - 2 * x)


def target_at(t, keys):
    if len(keys) == 1:
        return keys[0][1]
    for (t0, a), (t1, b) in zip(keys, keys[1:]):
        if t <= t1:
            u = 0.0 if t1 == t0 else max(0.0, min(1.0, (t - t0) / (t1 - t0)))
            return a + (b - a) * ease(u)
    return keys[-1][1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--base", default="Pistol_Aim")
    ap.add_argument("--dst", default="Guard_Knife")
    ap.add_argument("--hand", default="-10,24,-6")
    ap.add_argument("--keys", help="t:x,y,z;t:x,y,z (seconds: offset from spine_03), instead of --hand")
    ap.add_argument("--from-s", type=float)
    ap.add_argument("--to-s", type=float)
    ap.add_argument("--curl", default="Knife_L")
    ap.add_argument("--pole", default="1,0.6,-0.2", help="elbow direction (component axes) for the arm solve")
    a = ap.parse_args()
    global POLE
    POLE = [float(v) for v in a.pole.split(",")]
    c = uemcp.Client(timeout=900)
    d = c.python(os.path.join(REPO, "Handoff", "anim", "scripts", "ue_pose_dump.py"),
                 {"anim": "/Game/Anim/%s/A_%s" % (a.body, a.base), "fps": 30})
    names = d["names"]
    idx = {n: i for i, n in enumerate(names)}
    skel = json.load(open(os.path.join(REPO, "AsCharged", "Poses", "%s_skeleton.json" % a.body.lower()), encoding="utf-8"))
    parent_of = {b["name"]: b["parent"] for b in skel["bones"]}
    G = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))[a.body.lower()]["l_fist"]
    qgl, pgl = np.array(G["rotation_xyzw"]), np.array(G["location_cm"])
    over = json.load(open(os.path.join(REPO, "Handoff", "held", "grip_curls.json"), encoding="utf-8"))["poses"][a.body.lower()].get(a.curl, {})
    if a.keys:
        keys = [(float(k.split(":")[0]), np.array([float(v) for v in k.split(":")[1].split(",")])) for k in a.keys.split(";")]
    else:
        keys = [(0.0, np.array([float(v) for v in a.hand.split(",")]))]
    frames = d["frames"]
    if a.from_s is not None or a.to_s is not None:
        f0 = int(round((a.from_s or 0) * 30))
        f1 = int(round(a.to_s * 30)) if a.to_s is not None else len(frames) - 1
        frames = frames[f0:f1 + 1]
    ch, hl = idx["spine_03"], idx["hand_l"]
    ua, la = idx["upperarm_l"], idx["lowerarm_l"]
    up_tree = [ua] + [i for i, n in enumerate(names) if _under(n, "upperarm_l", parent_of)]
    lo_tree = [la] + [i for i, n in enumerate(names) if _under(n, "lowerarm_l", parent_of)]
    hl_tree = [hl] + [i for i, n in enumerate(names) if _under(n, "hand_l", parent_of)]
    bones = {n: {"pos": [], "rot": []} for n in names}
    track = []
    for k, fr in enumerate(frames):
        t = k / 30.0
        f = np.array(fr)
        S, E = f[ua, 4:7].copy(), f[la, 4:7].copy()
        # the knife's point: the item origin (fist) at the target; the wrist goes where the fist then puts it
        fist = f[ch, 4:7] + target_at(t, keys)
        la_len, lb_len = np.linalg.norm(E - S), np.linalg.norm(f[hl, 4:7] - E)
        # first guess of the wrist: the fist pulled back 9 cm toward the shoulder
        wrist = fist + norm(S - fist) * 9.0
        for _ in range(3):
            dvec = wrist - S
            dist = min(np.linalg.norm(dvec), la_len + lb_len - 0.5)
            u = norm(dvec)
            pole = norm(np.array(POLE))          # where the elbow goes: his left (+X), forward (+Y), down (-Z)
            v = norm(pole - np.dot(pole, u) * u)
            cos_a = (la_len ** 2 + dist ** 2 - lb_len ** 2) / (2 * la_len * dist)
            al = math.acos(max(-1.0, min(1.0, cos_a)))
            E2 = S + la_len * (math.cos(al) * u + math.sin(al) * v)
            W2 = S + u * dist
            # the knife frame: X from the elbow toward the hand, Z forward (edge out), Y = Z x X
            X = norm(W2 - E2)
            Z = norm(np.array([0.0, 1.0, 0.0]) - np.dot([0.0, 1.0, 0.0], X) * X)
            Y = np.cross(Z, X)
            qi = mat_to_q(np.column_stack([X, Y, Z]))
            qh = qmul(qi, qinv(qgl))
            wrist = fist - qrot(qh, pgl)
        turn(f, up_tree, arc(f[la, 4:7] - S, E2 - S), S)
        turn(f, lo_tree, arc(f[hl, 4:7] - E2, W2 - E2), E2)
        turn(f, hl_tree, qmul(qh, qinv(f[hl, :4])), f[hl, 4:7].copy())
        track.append((round(t, 2), np.round(f[hl, 4:7], 1).tolist(), np.round(E2, 1).tolist()))
        for i, n in enumerate(names):
            if n in over:
                lq, lp = np.array(over[n]["rot"]), np.array(over[n]["pos"])
            else:
                par = parent_of.get(n, "None")
                q, p = f[i, :4], f[i, 4:7]
                if par in idx:
                    j = idx[par]
                    lq = qmul(qinv(f[j, :4]), q)
                    lp = qrot(qinv(f[j, :4]), p - f[j, 4:7])
                else:
                    lq, lp = q, p
            bones[n]["pos"].append([float(x) for x in lp])
            bones[n]["rot"].append([float(x) for x in lq / np.linalg.norm(lq)])
    mesh = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s.SK_%s" % (a.body, a.body.lower(), a.body, a.body)
    w = c.python(os.path.join(REPO, "tools", "pose", "ue_write_anim.py"),
                 {"mesh": mesh, "folder": "/Game/Anim/" + a.body, "name": "A_" + a.dst, "fps": 30, "bones": bones, "save": True})
    print("guard %s -> %s: %s" % (a.base, a.dst, w))
    for row in track[:: max(1, len(track) // 6)]:
        print("  t %.2f wrist %s elbow %s" % row)


if __name__ == "__main__":
    main()
