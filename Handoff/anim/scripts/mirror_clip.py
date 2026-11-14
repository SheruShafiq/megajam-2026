"""Bake a left-right mirror of a clip (e.g. A_Dodge_R -> A_Dodge_L) for a body whose left and right bones are named
*_l / *_r and whose sagittal plane is component X = 0 (the body faces +Y).

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/anim/scripts/mirror_clip.py --body Accused --src Dodge_R --dst Dodge_L

Per frame, in component space: each bone takes its opposite bone's transform reflected across X = 0, corrected by
that bone's own rest orientation (so the mirror of the rest pose is the rest pose), then is turned back into
parent-relative keys and written with tools/pose/ue_write_anim.py. Quaternions are (x, y, z, w); the reflection of
a rotation across the plane X = 0 is (x, -y, -z, w). Written during the jam (2026-11-12).
"""
import argparse
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return np.array([aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
                     aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz])


def qinv(q):
    return np.array([-q[0], -q[1], -q[2], q[3]]) / np.dot(q, q)


def qrot(q, v):
    return qmul(qmul(q, np.array([v[0], v[1], v[2], 0.0])), qinv(q))[:3]


def mirror_q(q):
    return np.array([q[0], -q[1], -q[2], q[3]])


def opposite(name, names):
    for a, b in (("_l", "_r"), ("_r", "_l")):
        if name.endswith(a) and name[:-2] + b in names:
            return name[:-2] + b
    return name


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--mesh", default="", help="the body's mesh when it does not sit at /Game/Characters/<Body>/<body>_ue (VeeV3: in Wife)")
    ap.add_argument("--skel", default="", help="the AsCharged/Poses/<skel>_skeleton.json to read the bone hierarchy from (default: the body); a v3 body shares its donor's (AxonV3: brotherv2)")
    ap.add_argument("--src", required=True)
    ap.add_argument("--dst", required=True)
    ap.add_argument("--no-mirror", action="store_true", help="copy the clip instead of mirroring it (use with --root-floor)")
    ap.add_argument("--root-floor", action="store_true",
                    help="put the root bone on the floor under the pelvis with no rotation (the Meshy-library clips "
                         "came through retargeting with the root at hip height); every other bone stays where it was")
    ap.add_argument("--in-place", action="store_true",
                    help="take out the pelvis's ground travel (x, y) relative to the first frame from every bone and "
                         "keep the root at the start: the clip plays on the spot (the game moves the body itself)")
    ap.add_argument("--from-s", type=float, default=None, help="keep only frames from this time (s)")
    ap.add_argument("--to-s", type=float, default=None, help="keep only frames up to this time (s)")
    a = ap.parse_args()
    c = uemcp.Client(timeout=900)
    d = c.python(os.path.join(HERE, "ue_pose_dump.py"), {"anim": "/Game/Anim/%s/A_%s" % (a.body, a.src), "fps": 30})
    names = d["names"]
    dumped = __import__("json").load(open(os.path.join(REPO, "AsCharged", "Poses", "%s_skeleton.json" % (a.skel or a.body).lower()), encoding="utf-8"))
    parent_of = {b["name"]: b["parent"] for b in dumped["bones"]}
    parents = [parent_of.get(n, "None") for n in names]
    idx = {n: i for i, n in enumerate(names)}
    ref = np.array(d["ref"])
    # Rest correction K_b = mirror(R_opp)^-1 * R_b, so the mirror of the rest pose is the rest pose.
    K = [qmul(qinv(mirror_q(ref[idx[opposite(n, idx)], :4])), ref[i, :4]) for i, n in enumerate(names)]
    out_rot = {n: [] for n in names}
    out_pos = {n: [] for n in names}
    pel0 = root0 = None
    frames = d["frames"]
    if a.from_s is not None or a.to_s is not None:
        f0 = int(round((a.from_s or 0.0) * 30))
        f1 = int(round(a.to_s * 30)) if a.to_s is not None else len(frames) - 1
        frames = frames[f0:f1 + 1]
    for frame in frames:
        f = np.array(frame)
        comp_q, comp_p = [], []
        for i, n in enumerate(names):
            if a.no_mirror:
                q, p = f[i, :4].copy(), f[i, 4:7].copy()
            else:
                o = idx[opposite(n, idx)]
                q = qmul(mirror_q(f[o, :4]), K[i])
                p = f[o, 4:7] * np.array([-1.0, 1.0, 1.0])
            comp_q.append(q / np.linalg.norm(q))
            comp_p.append(p)
        if a.in_place and "pelvis" in idx:
            if pel0 is None:
                pel0 = comp_p[idx["pelvis"]].copy()
                root0 = comp_p[idx["root"]].copy() if "root" in idx else None
            drift = comp_p[idx["pelvis"]] - pel0
            drift[2] = 0.0
            comp_p = [p - drift for p in comp_p]
            if root0 is not None:
                comp_p[idx["root"]] = root0.copy()
        if a.root_floor and "root" in idx:
            r = idx["root"]
            # keep the root's own ground travel (x, y) so root-motion readings stay what they were
            comp_q[r] = np.array([0.0, 0.0, 0.0, 1.0])
            comp_p[r] = np.array([comp_p[r][0], comp_p[r][1], 0.0])
        for i, n in enumerate(names):
            par = parents[i]
            if par in idx and par != "None":
                j = idx[par]
                lq = qmul(qinv(comp_q[j]), comp_q[i])
                lp = qrot(qinv(comp_q[j]), comp_p[i] - comp_p[j])
            else:
                lq, lp = comp_q[i], comp_p[i]
            out_rot[n].append([float(v) for v in lq / np.linalg.norm(lq)])
            out_pos[n].append([float(v) for v in lp])
    bones = {n: {"pos": out_pos[n], "rot": out_rot[n]} for n in names}
    mesh = a.mesh or "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s.SK_%s" % (a.body, a.body.lower(), a.body, a.body)
    w = c.python(os.path.join(REPO, "tools", "pose", "ue_write_anim.py"),
                 {"mesh": mesh, "folder": "/Game/Anim/" + a.body, "name": "A_" + a.dst, "fps": 30, "bones": bones, "save": True})
    print("mirrored %s -> %s: %s" % (a.src, a.dst, w))


if __name__ == "__main__":
    main()
