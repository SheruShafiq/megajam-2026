"""One stride of a Kimodo walk (npz) as an in-place, seamless loop BVH: frames [start, end) only; the hips' travel
and the heading drift over the stride removed (linear parts only, so the sway stays); turned so the stride faces
where the clip began (Kimodo's own forward, as the blows are). Then bvh_to_glb.py as usual. claude-anim, Nov 13.

  python loop_bvh.py <in.npz> <out.bvh> <start_s> <end_s>
"""
import math, os, sys
import numpy as np
sys.path.insert(0, "AsCharged/Scripts")
import kimodo_gen as kg
from kimodo_score import world

src, dst, s_s, e_s = sys.argv[1], sys.argv[2], float(sys.argv[3]), float(sys.argv[4])
d = np.load(src)
fps = int(d["fps"])
names = list(d["names"])
pos, rot, skp = d["positions"].copy(), d["rotations"].copy(), d["parents"]
s, e = int(round(s_s * fps)), int(round(e_s * fps))
_, W = world(d)
li, ri = names.index("LeftLeg"), names.index("RightLeg")
side = W[:, li] - W[:, ri]
h = np.unwrap(np.arctan2(side[:, 0], side[:, 2]))
win = np.arange(s, e)                      # the end frame is the start again: left out
t = (win - s) / (e - s)
theta = (h[0] - h[s:e].mean()) - (h[e] - h[s]) * (t - 0.5)
pelvis = names.index("Hips")
root = pos[0].copy()
root[:, 1] = pos[pelvis, :, 1]
travel = root[s] + (root[e] - root[s]) * t[:, None]
travel[:, 1] = 0.0                         # the height stays: only the ground covered goes
out_root = root[win] - travel
out_root[:, [0, 2]] += root[s, [0, 2]] * 0     # in place, about the origin
out_rot = rot[:, win].copy()
for k in range(len(win)):
    a = theta[k]
    qy = np.array([0.0, math.sin(a / 2), 0.0, math.cos(a / 2)])
    # premultiply the hips' rotation (the BVH root's, world) by the turn; the root position turns with it
    q = out_rot[pelvis, k]
    x1, y1, z1, w1 = qy; x2, y2, z2, w2 = q
    out_rot[pelvis, k] = [w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2, w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2,
                          w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2, w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2]
    c, sn = math.cos(a), math.sin(a)
    x, z = out_root[k, 0], out_root[k, 2]
    out_root[k, 0], out_root[k, 2] = x * c + z * sn, -x * sn + z * c
REST = np.load(kg.REST)
jn = names[1:]
parents = [(p if p != i else -1) for i, p in enumerate(skp)]
offsets = pos[1:, 0, :].copy()
offsets[pelvis - 1] = [0.0, float(REST["hips_height"]), 0.0]
offsets, rots = kg.rest_on_first_frame(parents, offsets, out_rot[1:], REST["rotations"][1:])
kg.write_bvh(dst, jn, parents, offsets * 100.0, out_root * 100.0, rots, fps)
print("wrote", dst, len(win), "frames; heading drift removed %.1f deg; turned %.1f deg" % (
    math.degrees(h[e] - h[s]), math.degrees(h[0] - h[s:e].mean())))
