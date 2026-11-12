"""Two-handed pistol: put the left hand on the gun as the support hand, over a body's one-handed or loose-handed aim.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/held/scripts/support_hand.py --body Accused [--src Pistol_Aim] [--dst Pistol_Aim2]
         [--offset -1,3.5,4] [--turn 0] [--curl Sword_L] [--report-only]

The support hand closes round a virtual handle placed in the pistol's own frame (grip space of the right hand:
+Z barrel, +X slide side, origin the handle's middle): --offset (cm) from the gun's handle, turned --turn degrees
about the barrel. The left hand's own fist grip (grips.json r_fist of the body, mirrored across the hand's X) holds
that virtual handle. Per frame: the gun's place comes from hand_r and the right grip; the left wrist's target from
the virtual handle; upperarm_l and lowerarm_l are turned by a two-bone solve that keeps the elbow's own bend plane;
hand_l takes the target rotation; the fingers take the curl (Sword_L: all four fingers closed). Prints, per body, the
left hand bone's transform in the gun's frame (what the game needs to place the hand itself) and how far the
original clip's left hand was from it. Written during the jam (2026-11-12).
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
from make_rest import arc, axis_angle, turn  # noqa: E402


def norm(v):
    return v / max(np.linalg.norm(v), 1e-9)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--src", default="Pistol_Aim")
    ap.add_argument("--dst", default="Pistol_Aim2")
    ap.add_argument("--offset", default="-1,3.5,4")
    ap.add_argument("--turn", type=float, default=0.0)
    ap.add_argument("--curl", default="Sword_L")
    ap.add_argument("--report-only", action="store_true")
    a = ap.parse_args()
    c = uemcp.Client(timeout=900)
    d = c.python(os.path.join(REPO, "Handoff", "anim", "scripts", "ue_pose_dump.py"),
                 {"anim": "/Game/Anim/%s/A_%s" % (a.body, a.src), "fps": 30})
    names = d["names"]
    idx = {n: i for i, n in enumerate(names)}
    skel = json.load(open(os.path.join(REPO, "AsCharged", "Poses", "%s_skeleton.json" % a.body.lower()), encoding="utf-8"))
    parent_of = {b["name"]: b["parent"] for b in skel["bones"]}
    G = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))[a.body.lower()]
    qgr, pgr = np.array(G["r_fist"]["rotation_xyzw"]), np.array(G["r_fist"]["location_cm"])
    qgl = np.array(G["l"]["rotation_xyzw"])
    # the left fist: the left grip moved into the curl by the right hand's correction, mirrored across the hand's X
    pgl = np.array(G["l"]["location_cm"]) + (np.array(G["r_fist"]["location_cm"]) - np.array(G["r"]["location_cm"])) * np.array([-1.0, 1.0, 1.0])
    curls = json.load(open(os.path.join(REPO, "Handoff", "held", "grip_curls.json"), encoding="utf-8"))["poses"][a.body.lower()]
    over = curls.get(a.curl, {}) if a.curl else {}
    off = np.array([float(v) for v in a.offset.split(",")])
    qoff = axis_angle([0, 0, 1], a.turn) if a.turn else np.array([0.0, 0.0, 0.0, 1.0])
    hr, hl = idx["hand_r"], idx["hand_l"]
    ua, la = idx["upperarm_l"], idx["lowerarm_l"]
    up_tree = [ua] + [i for i, n in enumerate(names) if _under(n, "upperarm_l", parent_of)]
    lo_tree = [la] + [i for i, n in enumerate(names) if _under(n, "lowerarm_l", parent_of)]
    hl_tree = [hl] + [i for i, n in enumerate(names) if _under(n, "hand_l", parent_of)]
    bones = {n: {"pos": [], "rot": []} for n in names}
    miss = []
    for k, fr in enumerate(d["frames"]):
        f = np.array(fr)
        # the gun, and the virtual handle the left hand closes on
        qi = qmul(f[hr, :4], qgr)
        pi = f[hr, 4:7] + qrot(f[hr, :4], pgr)
        qv = qmul(qi, qoff)
        pv = pi + qrot(qi, off)
        # the left hand bone that puts its fist on the virtual handle
        qt = qmul(qv, qinv(qgl))
        pt = pv - qrot(qt, pgl)
        if k == 0:
            # the original left hand in the gun's frame, and the target, for the report
            rel_now = qrot(qinv(qi), f[hl, 4:7] - pi)
            rel_t = qrot(qinv(qi), pt - pi)
            rep = {"left_hand_now_in_gun_frame": np.round(rel_now, 1).tolist(),
                   "left_hand_target_in_gun_frame": np.round(rel_t, 1).tolist(),
                   "left_hand_target_rot_in_gun_frame": np.round(qmul(qinv(qi), qt), 4).tolist(),
                   "moved_cm": round(float(np.linalg.norm(rel_now - rel_t)), 1)}
            print(a.body, json.dumps(rep))
            if a.report_only:
                return
        S, E, W = f[ua, 4:7].copy(), f[la, 4:7].copy(), f[hl, 4:7].copy()
        la_len, lb_len = np.linalg.norm(E - S), np.linalg.norm(W - E)
        dvec = pt - S
        dist = min(np.linalg.norm(dvec), la_len + lb_len - 0.01)
        miss.append(max(0.0, np.linalg.norm(dvec) - (la_len + lb_len - 0.01)))
        u = norm(dvec)
        v = norm((E - S) - np.dot(E - S, u) * u)
        cos_a = (la_len ** 2 + dist ** 2 - lb_len ** 2) / (2 * la_len * dist)
        alpha = math.acos(max(-1.0, min(1.0, cos_a)))
        E2 = S + la_len * (math.cos(alpha) * u + math.sin(alpha) * v)
        turn(f, up_tree, arc(E - S, E2 - S), S)
        Wn = f[hl, 4:7].copy()
        turn(f, lo_tree, arc(Wn - E2, S + u * dist - E2), E2)
        turn(f, hl_tree, qmul(qt, qinv(f[hl, :4])), f[hl, 4:7].copy())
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
    print("support %s: reach short by up to %.1f cm; %s" % (a.body, max(miss), w))


if __name__ == "__main__":
    main()
