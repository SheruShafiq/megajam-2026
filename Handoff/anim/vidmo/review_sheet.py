"""The review every generated video gets before GEM-X (the rule of Nov 13: one came back with three arms and was
passed on a sheet too small to count limbs). Finds the part of the clip where the body moves, takes 16 frames evenly
across it, crops each to the performer (dark clothes on a light studio) and tiles them 4 x 4 at 450 px, so the body
is 300 px or more on a sheet that is read at its own size. claude-vidmo, 2026-11-14.

  D:/t/gemx/repo/.venv/Scripts/python.exe Handoff/anim/vidmo/review_sheet.py <video.mp4> <sheet.jpg> [--all]
  --all: sample the whole clip (a held pose, a slow move), not only the moving part
"""
import sys

import cv2
import numpy as np

src, dst = sys.argv[1], sys.argv[2]
cap = cv2.VideoCapture(src)
fps = cap.get(cv2.CAP_PROP_FPS)
frames = []
ok, f = cap.read()
while ok:
    frames.append(f)
    ok, f = cap.read()
small = np.array([cv2.resize(cv2.cvtColor(f, cv2.COLOR_BGR2GRAY), (160, 90)).astype(np.float32) for f in frames])
diff = np.abs(np.diff(small, axis=0)).mean(axis=(1, 2))
diff = np.convolve(diff, np.ones(3) / 3, mode="same")
if "--all" in sys.argv or diff.max() < 0.6:
    a, b = 0, len(frames) - 1
else:
    moving = np.where(diff > max(0.35, 0.2 * diff.max()))[0]
    a, b = max(0, moving[0] - 3), min(len(frames) - 1, moving[-1] + 4)
idx = np.linspace(a, b, 16).round().astype(int)
# the performer: dark clothes against the light wall and floor, over every sampled frame
dark = np.zeros(small.shape[1:], bool)
for i in range(a, b + 1):
    dark |= small[i] < 95
ys, xs = np.where(dark)
h, w = frames[0].shape[:2]
sx, sy = w / 160.0, h / 90.0
x0, x1, y0, y1 = xs.min() * sx, (xs.max() + 1) * sx, ys.min() * sy, (ys.max() + 1) * sy
cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
side = min(max(x1 - x0, y1 - y0) * 1.25, h)       # head and hands are lighter than the clothes: leave room
X0 = int(np.clip(cx - side / 2, 0, w - side))
Y0 = int(np.clip(cy - side / 2, 0, h - side))
side = int(side)
tiles = []
for i in idx:
    t = cv2.resize(frames[i][Y0:Y0 + side, X0:X0 + side], (450, 450), interpolation=cv2.INTER_AREA)
    cv2.putText(t, "%.2fs" % (i / fps), (6, 18), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 0, 0), 1, cv2.LINE_AA)
    tiles.append(t)
sheet = np.vstack([np.hstack(tiles[r * 4:r * 4 + 4]) for r in range(4)])
cv2.imwrite(dst, sheet, [cv2.IMWRITE_JPEG_QUALITY, 82])
print("%s: frames %d-%d of %d (%.2f-%.2f s), crop %d px square, body about %d px tall on the sheet"
      % (dst, a, b, len(frames), a / fps, b / fps, side, int((y1 - y0) * 450 / side)))
