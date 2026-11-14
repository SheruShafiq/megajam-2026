"""Three views of a solved hold in hand space (cm): side (z right, x up), top (z right, y up), end (y right, x up).
Gun surface samples grey, the grip darker, the hand's bones as thick lines (index red, middle orange, ring green,
pinky blue, thumb magenta), joints as dots.

  python viz.py <body> [<out.png>]
"""
import json
import sys

import numpy as np
from PIL import Image, ImageDraw

from geom import Skel, gun_points, qrot

body = sys.argv[1]
out = sys.argv[2] if len(sys.argv) > 2 else "D:/t/gun/viz_%s.png" % body
d = json.load(open("D:/t/gun/hold_%s.json" % body))
S = Skel(body)
V, T, P, N = gun_points(d["gun"])
q = np.array(d["rot"]); t = np.array(d["pos"])
M = np.array([qrot(q, e) for e in np.eye(3)]).T
Ph = P @ M.T + t
rot = {b: np.array(v) for b, v in d["fingers"].items()}
COL = {"index": (220, 40, 40), "middle": (240, 150, 30), "ring": (40, 180, 60), "pinky": (40, 90, 230), "thumb": (200, 50, 200)}
SC, W, Hh = 22, 640, 520
views = [("side", 2, 0), ("top", 2, 1), ("end", 1, 0)]
img = Image.new("RGB", (W * 3, Hh), (250, 250, 248))
dr = ImageDraw.Draw(img)
for vi, (name, a, b) in enumerate(views):
    ox = vi * W + (60 if a == 2 else W // 2)
    oy = Hh // 2
    def to(p):
        return (ox + p[a] * SC, oy - p[b] * SC)
    for p in Ph[::3]:
        x, y = to(p)
        dr.point((x, y), fill=(170, 170, 170))
    dr.text((vi * W + 8, 8), "%s  (%s right, %s up)" % (name, "xyz"[a], "xyz"[b]), fill=(0, 0, 0))
    # the hand: wrist, palm outline by the knuckles, fingers
    wrist = S.in_hand("hand_r")[0]
    for f, col in COL.items():
        pts = [wrist] + [S.in_hand("%s_%02d_r" % (f, k), rot)[0] for k in (1, 2, 3)]
        tip = pts[-1] + (pts[-1] - pts[-2]) * 0.85
        pts.append(tip)
        for p0, p1 in zip(pts[:-1], pts[1:]):
            dr.line([to(p0), to(p1)], fill=col, width=int(0.085 * np.linalg.norm(S.in_hand("middle_01_r")[0]) * SC * 2) if p0 is not wrist else 3)
        for p in pts[1:]:
            x, y = to(p)
            dr.ellipse([x - 3, y - 3, x + 3, y + 3], fill=(0, 0, 0))
    fa = S.in_hand("lowerarm_r")[0]
    dr.line([to(fa), to(wrist)], fill=(90, 60, 30), width=6)
img.save(out)
print(out)
