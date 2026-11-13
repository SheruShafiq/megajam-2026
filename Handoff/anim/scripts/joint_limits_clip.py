"""The same joint checks as joint_limits.py, on clips by themselves (every candidate, before it goes in): each clip is
read bone by bone (local transforms at 30 per second, through the editor) and put together on the body's own skeleton
(AsCharged/Poses/<body>_skeleton.json). Arms and legs only by default: in play a held thing's curl replaces the
fingers (--fingers to check them anyway).

  python Handoff/anim/scripts/joint_limits_clip.py --skeleton veev3 --clips /Game/Anim/Wife/A_Atk_Cut_K,... [--fingers]

Written during the jam (2026-11-13, claude-anim).
"""
import argparse, json, os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
sys.path.insert(0, HERE)
import uemcp  # noqa: E402
from joint_limits import analyse, qrot  # noqa: E402

READ = r'''
import unreal, json
a = unreal.load_asset(ARGS["clip"])
L = a.get_play_length()
out = {"length": L, "frames": []}
t = 0.0
while t <= L - 0.001:
    f = {}
    for b in ARGS["bones"]:
        x = unreal.AnimationLibrary.get_bone_pose_for_time(a, b, t, False)
        q = x.rotation
        f[b] = [x.translation.x, x.translation.y, x.translation.z, q.x, q.y, q.z, q.w]
    out["frames"].append([t, f])
    t += 1.0 / 30
json.dumps(out)
'''


def qmul(a, b):
    x1, y1, z1, w1 = a; x2, y2, z2, w2 = b
    return np.array([w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2, w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2,
                     w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2, w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--skeleton", required=True)
    ap.add_argument("--clips", required=True)
    ap.add_argument("--fingers", action="store_true")
    a = ap.parse_args()
    sk = json.load(open(os.path.join(REPO, "AsCharged", "Poses", a.skeleton + "_skeleton.json")))["bones"]
    names = [b["name"] for b in sk]
    parent = {b["name"]: b["parent"] for b in sk}
    c = uemcp.Client(timeout=300)
    tmp = os.path.join(os.environ.get("TEMP", HERE), "jlc_%d.py" % os.getpid())
    open(tmp, "w").write(READ)
    sign = json.load(open(os.path.join(HERE, "joint_limits_palm.json")))
    try:
        for clip in a.clips.split(","):
            r = c.python(tmp, {"clip": clip, "bones": names})
            r = r if isinstance(r, dict) else json.loads(r)
            samples = []
            for t, f in r["frames"]:
                W = {}
                for n in names:              # parents come first in a reference skeleton
                    lp, lq = np.array(f[n][:3]), np.array(f[n][3:])
                    p = parent[n]
                    if p in W:
                        pp, pq = W[p]
                        W[n] = (pp + qrot(pq, lp), qmul(pq, lq))
                    else:
                        W[n] = (lp, lq)
                samples.append(dict({n: list(W[n][0]) + list(W[n][1]) for n in names}, _t=t))
            worst, flags = analyse(samples, sign)
            if not a.fingers:
                keep = ("elbow", "wrist", "knee", "arms")
                worst = {k: v for k, v in worst.items() if k.startswith(keep)}
                flags = [x for x in flags if x["joint"].startswith(keep)]
            bad = sorted({x["joint"] for x in flags})
            print("%-34s %5.2f s  %-34s %s" % (clip.rsplit("/", 1)[1], r["length"], "FLAGS " + ",".join(bad) if bad else "ok",
                  " ".join("%s %.0f" % (k, v[0]) for k, v in sorted(worst.items()))))
            for x in flags[:3]:
                print("      ", x)
    finally:
        os.remove(tmp)


if __name__ == "__main__":
    main()
