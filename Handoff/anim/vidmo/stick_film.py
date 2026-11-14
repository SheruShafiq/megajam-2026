"""Scratch (claude-vidmo, 2026-11-13): the source video beside the solved figure from the camera and from the side,
every frame, at real speed and then at half speed. Uses proof_sheet.py's drawing.

  D:/t/gemx/repo/.venv/Scripts/python.exe D:/t/vidmo/stick_film.py <clip.npz> <video.mp4> <out.mp4> [--t0 S]
"""
import argparse
import importlib.util
import subprocess

import cv2
import numpy as np

spec = importlib.util.spec_from_file_location("ps", "D:/code/UnrealGameJam/Handoff/capture_in/proof_sheet.py")
ps = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ps)
ps.W = ps.H = 480

ap = argparse.ArgumentParser()
ap.add_argument("npz")
ap.add_argument("video")
ap.add_argument("out")
ap.add_argument("--t0", type=float, default=0.0, help="seconds into the video where the clip's first frame is")
a = ap.parse_args()

d = np.load(a.npz, allow_pickle=True)
P, parents, names = d["positions"], list(d["parents"]), [str(n) for n in d["names"]]
fps, cam = float(d["fps"]), d["camera"]
ahead = cam[:, 2] * np.array([1, 0, 1])
ahead /= np.linalg.norm(ahead)
right = np.cross([0, 1, 0], ahead) * -1
views = [("from the camera", np.stack([cam[:, 0], cam[:, 1], cam[:, 2]], 1)),
         ("from the side", np.stack([ahead, [0, -1, 0], right], 1))]
boxes = []
for _, v in views:
    q = P.reshape(-1, 3) @ v
    lo, hi = q.min(0), q.max(0)
    s = min(0.85 * min(ps.W / max(hi[0] - lo[0], 1), ps.H / max(hi[1] - lo[1], 1)), 2.4)
    boxes.append(((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, s))

cap = cv2.VideoCapture(a.video)
vfps = cap.get(cv2.CAP_PROP_FPS)
frames = []
ok, img = cap.read()
while ok:
    frames.append(img)
    ok, img = cap.read()


def vid(f):
    i = min(len(frames) - 1, int(round((a.t0 + f / fps) * vfps)))
    img = frames[i]
    h, w = img.shape[:2]
    if w >= h:                                   # landscape: the middle square
        c = img[:, (w - h) // 2:(w + h) // 2]
        return cv2.resize(c, (ps.W, ps.H))
    k = ps.H / float(h)                          # portrait (a phone held upright): the whole frame, bars at the sides
    r = cv2.resize(img, (int(w * k), ps.H))
    pad = np.zeros((ps.H, ps.W, 3), np.uint8)
    x0 = (ps.W - r.shape[1]) // 2
    pad[:, x0:x0 + r.shape[1]] = r
    return pad


tmp = a.out + ".raw.mp4"
wr = cv2.VideoWriter(tmp, cv2.VideoWriter_fourcc(*"mp4v"), fps, (ps.W * 3, ps.H))
for speed, tag in ((1, "real speed"), (2, "half speed")):
    for f in range(len(P)):
        row = [ps.label(vid(f), "generated video, %s" % tag)]
        for (name, v), box in zip(views, boxes):
            row.append(ps.label(ps.figure(P[f], parents, names, v, box), "solved motion, %s" % name))
        fr = np.hstack(row)
        for _ in range(speed):
            wr.write(fr)
wr.release()
subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", tmp, "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "20", a.out], check=True)
print("wrote", a.out, len(P), "frames at", fps)
