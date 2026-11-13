"""Bake a held-object finger curl (and, if asked, a hand turn) over a body clip: one frame for close-ups, or the
whole clip as a ready-made held move.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/held/scripts/compose_grip.py --body Accused --src Look_Aim --time 0 --curl Pistol_R --dst Look_Aim_Pistol
         [--roll-hand 180] [--roll-axis z|y] [--all-frames]

Reads the clip (ue_pose_dump.py, component space), turns each frame into parent-relative keys, replaces the finger
and thumb bones' local keys with the curl from Handoff/held/grip_curls.json (body, object and hand), and writes an
AnimSequence /Game/Anim/<Body>/A_<dst> through tools/pose/ue_write_anim.py (two equal keys for one frame, or every
frame with --all-frames). --roll-hand turns the hand about the wrist, round an axis of the body's grip
(grips.json): z, the held thing's long axis (the game's Aim pose holds the right hand thumb-down: 180 sets a pistol
upright), or y, the palm's normal (a wrist bend: -90 lays a gavel's handle forward with the head face-down).
In the game the curl clips (A_Grip_<Object>_<R|L>) are layered over the finger bones instead.
Written during the jam (2026-11-12).
"""
import argparse
import json
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
sys.path.insert(0, os.path.join(REPO, "Handoff", "anim", "scripts"))
import uemcp  # noqa: E402
from mirror_clip import qinv, qmul, qrot  # noqa: E402


def _under(name, ancestor, parent_of):
    p = parent_of.get(name)
    while p and p != "None":
        if p == ancestor:
            return True
        p = parent_of.get(p)
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--src", required=True)
    ap.add_argument("--time", type=float, default=0.0)
    ap.add_argument("--all-frames", action="store_true", help="bake every frame of the clip, not one")
    ap.add_argument("--curl", action="append", default=[])
    ap.add_argument("--dst", required=True)
    ap.add_argument("--roll-hand", type=float, default=0.0, help="degrees to turn hand_<side> about the wrist")
    ap.add_argument("--roll-axis", default="z", help="grip axis to turn about: z (long axis: roll) or y (palm normal: bend)")
    ap.add_argument("--side", default="r")
    ap.add_argument("--skeleton", help="skeleton JSON (names, parents) for a body not in AsCharged/Poses")
    ap.add_argument("--curl-from", help="take the curl from this body's entry in grip_curls.json (default: the body)")
    ap.add_argument("--grip-from", help="take the grip axes from this body's entry in grips.json (the new judge holds things as faceless)")
    ap.add_argument("--rot-only", action="store_true", help="the curl turns the finger bones but keeps their own lengths")
    a = ap.parse_args()
    c = uemcp.Client(timeout=900)
    d = c.python(os.path.join(REPO, "Handoff", "anim", "scripts", "ue_pose_dump.py"),
                 {"anim": "/Game/Anim/%s/A_%s" % (a.body, a.src), "fps": 30})
    names = d["names"]
    idx = {n: i for i, n in enumerate(names)}
    skel = json.load(open(a.skeleton or os.path.join(REPO, "AsCharged", "Poses", "%s_skeleton.json" % a.body.lower()), encoding="utf-8"))
    parent_of = {b["name"]: b["parent"] for b in skel["bones"]}
    curls = json.load(open(os.path.join(REPO, "Handoff", "held", "grip_curls.json"), encoding="utf-8"))["poses"][(a.curl_from or a.body).lower()]
    grips = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))
    gb = grips.get((a.grip_from or a.body).lower()) or grips[(a.curl_from or a.body).lower()]   # a new body uses its curl donor's grip axes
    gq = np.array(gb[a.side]["rotation_xyzw"])
    over = {}
    for key in a.curl:
        over.update(curls[key])
    h = idx["hand_" + a.side]
    kids = [i for i, n in enumerate(names) if n != names[h] and _under(n, names[h], parent_of)]
    if a.all_frames:
        frames = [np.array(fr) for fr in d["frames"]]
    else:
        frames = [np.array(d["frames"][min(int(round(a.time * 30)), len(d["frames"]) - 1)])] * 2
    bones = {n: {"pos": [], "rot": []} for n in names}
    for f in frames:
        f = f.copy()
        if a.roll_hand:
            axis = qrot(qmul(f[h, :4], gq), np.array([0.0, 1.0, 0.0]) if a.roll_axis == "y" else np.array([0.0, 0.0, 1.0]))
            axis = axis / np.linalg.norm(axis)
            s = np.sin(np.radians(a.roll_hand) / 2)
            R = np.array([axis[0] * s, axis[1] * s, axis[2] * s, np.cos(np.radians(a.roll_hand) / 2)])
            f[h, :4] = qmul(R, f[h, :4])
            for i in kids:   # the hand's children go round the same turn about the wrist
                f[i, :4] = qmul(R, f[i, :4])
                f[i, 4:7] = f[h, 4:7] + qrot(R, f[i, 4:7] - f[h, 4:7])
        for i, n in enumerate(names):
            if n in over and not a.rot_only:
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
            if n in over and a.rot_only:
                lq = np.array(over[n]["rot"])
            lq = lq / np.linalg.norm(lq)
            bones[n]["pos"].append([float(v) for v in lp])
            bones[n]["rot"].append([float(v) for v in lq])
    mesh = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s.SK_%s" % (a.body, a.body.lower(), a.body, a.body)
    w = c.python(os.path.join(REPO, "tools", "pose", "ue_write_anim.py"),
                 {"mesh": mesh, "folder": "/Game/Anim/" + a.body, "name": "A_" + a.dst, "fps": 30, "bones": bones, "save": True})
    print("composed %s%s + %s -> %s: %s" % (a.src, "" if a.all_frames else "@%.2f" % a.time, ",".join(a.curl), a.dst, w))


if __name__ == "__main__":
    main()
