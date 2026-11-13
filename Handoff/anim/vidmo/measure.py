"""Numbers for one solved clip (the .npz gem_to_bvh_cam.py writes): when the body starts and stops moving, how fast
each hand gets, how far the hips travel, whether the planted feet slide, how close the end is to the opening pose.
Suggests where to cut. claude-vidmo, 2026-11-13.

  D:/t/gemx/repo/.venv/Scripts/python.exe Handoff/anim/vidmo/measure.py <clip.npz> [...]
"""
import sys
import numpy as np

for path in sys.argv[1:]:
    d = np.load(path, allow_pickle=True)
    P = d["positions"] / 100.0
    names = [str(n) for n in d["names"]]
    fps = float(d["fps"])
    k = {n: i for i, n in enumerate(names)}

    def speed(n):
        v = np.linalg.norm(np.diff(P[:, k[n]], axis=0), axis=1) * fps
        return np.convolve(v, np.ones(3) / 3, mode="same")
    parts = ["RightHand", "LeftHand", "Hips", "Head", "LeftFoot", "RightFoot"]
    V = np.stack([speed(n) for n in parts])
    allv = V.max(0)
    moving = np.where(allv > 0.6)[0]
    rel = P - P[:, k["Hips"]][:, None]
    back = np.linalg.norm(rel - rel[:5].mean(0), axis=2).mean(1)
    print("== %s: %.2f s" % (path.replace("\\", "/").split("/")[-1], len(P) / fps))
    if not len(moving):
        print("   never faster than 0.6 m/s anywhere: a held pose")
    else:
        on, off = moving[0] / fps, moving[-1] / fps
        print("   moves from %.2f s to %.2f s; suggested cut %.2f to %.2f" % (on, off, max(0, on - 0.25), min(len(P) / fps, off + 0.30)))
    for n in ("RightHand", "LeftHand"):
        v = V[parts.index(n)]
        print("   %-9s fastest %.1f m/s at %.2f s" % (n, v.max(), v.argmax() / fps))
    hip = P[:, k["Hips"]]
    trav = np.linalg.norm((hip - hip[0])[:, [0, 2]], axis=1)
    print("   hips: travel at most %.2f m (at %.2f s), end %.2f m from the start, height %.2f to %.2f m, forward (z) %+.2f to %+.2f, side (x) %+.2f to %+.2f"
          % (trav.max(), trav.argmax() / fps, trav[-1], hip[:, 1].min(), hip[:, 1].max(), (hip[:, 2] - hip[0, 2]).min(),
             (hip[:, 2] - hip[0, 2]).max(), (hip[:, 0] - hip[0, 0]).min(), (hip[:, 0] - hip[0, 0]).max()))
    line = " ".join("%.2f" % back[min(len(back) - 1, int(t * fps))] for t in np.arange(0, len(P) / fps, 0.5))
    print("   pose distance from the opening pose every 0.5 s (m): " + line)
    still = allv[: max(1, moving[0])] if len(moving) else allv
    print("   jitter while still at the start: %.2f m/s" % still.mean())
