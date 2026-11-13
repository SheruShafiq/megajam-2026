"""Proof picture for converted capture clips: per clip, six video frames on top, the solved figure (the BVH's joints,
from gem_to_bvh.py's .npz) seen from the phone below them, and the same figure seen from the side under that (the
phone cannot see depth: the side row shows what it guessed). Written during the jam (2026-11-13, claude-capture).

    D:/t/gemx/repo/.venv/Scripts/python.exe Handoff/capture_in/proof_sheet.py <out.png> <clip.npz> [<clip.npz> ...]
        [--frames 10,20,30,40,50,60] [--video <file>] [--mirror]
"""
import argparse
import os
import subprocess

import cv2
import numpy as np

W, H = 300, 300
BONE_L, BONE_R, BONE_C = (235, 140, 40), (40, 70, 230), (200, 200, 200)   # BGR: left blue, right red


def video_frame(path, t, mirror):
    out = subprocess.run(["ffmpeg", "-v", "error", "-ss", "%.3f" % t, "-i", path, "-frames:v", "1", "-f", "image2pipe",
                          "-vcodec", "png", "-"], capture_output=True).stdout
    img = cv2.imdecode(np.frombuffer(out, np.uint8), cv2.IMREAD_COLOR)
    if img is None:
        return np.zeros((H, W, 3), np.uint8)
    if mirror:
        img = img[:, ::-1]
    h, w = img.shape[:2]
    s = min(W / w, H / h)
    img = cv2.resize(img, (int(w * s), int(h * s)))
    pad = np.zeros((H, W, 3), np.uint8)
    y0, x0 = (H - img.shape[0]) // 2, (W - img.shape[1]) // 2
    pad[y0:y0 + img.shape[0], x0:x0 + img.shape[1]] = img
    return pad


def figure(P, parents, names, view, box):
    """P (J, 3) cm; view (3, 3) columns = screen x, screen y (down), depth in world; box = (x0, y0, scale)."""
    img = np.full((H, W, 3), 32, np.uint8)
    q = P @ view
    x0, y0, s = box
    pts = [(int((p[0] - x0) * s + W / 2), int((p[1] - y0) * s + H / 2)) for p in q]
    floor = np.array([[-200, 0, 0], [200, 0, 0], [0, 0, -200], [0, 0, 200]], float) @ view
    fl = [(int((p[0] - x0) * s + W / 2), int((p[1] - y0) * s + H / 2)) for p in floor]
    cv2.line(img, fl[0], fl[1], (70, 70, 70), 1)
    cv2.line(img, fl[2], fl[3], (70, 70, 70), 1)
    order = np.argsort([-(q[j][2] + q[parents[j]][2]) if parents[j] >= 0 else 0 for j in range(len(names))])
    for j in order:            # far bones first
        p = parents[j]
        if p < 0:
            continue
        n = names[j]
        c = BONE_L if n.startswith("Left") else BONE_R if n.startswith("Right") else BONE_C
        cv2.line(img, pts[p], pts[j], c, 3, cv2.LINE_AA)
    cv2.circle(img, pts[names.index("Head")], 6, BONE_C, -1, cv2.LINE_AA)
    return img


def label(img, text):
    cv2.putText(img, text, (8, 22), cv2.FONT_HERSHEY_SIMPLEX, 0.55, (255, 255, 255), 1, cv2.LINE_AA)
    return img


def clip_rows(npz, frames, video, mirror):
    d = np.load(npz, allow_pickle=True)
    P, parents, names = d["positions"], list(d["parents"]), [str(n) for n in d["names"]]
    fps, f0 = float(d["fps"]), int(d["frame_start"])
    cam = d["camera"]                                     # camera axes (x right, y down, z ahead) in world
    src = video or str(d["source"])
    t0 = float(d["source_start"])
    if not frames:
        frames = list(np.linspace(0, len(P) - 1, 8).round().astype(int)[1:-1])
    # side: the camera turned 90 degrees about the vertical; the phone's line of sight runs left to right
    ahead = cam[:, 2] * np.array([1, 0, 1])
    ahead /= np.linalg.norm(ahead)
    right = np.cross([0, 1, 0], ahead) * -1
    front = np.stack([cam[:, 0], cam[:, 1], cam[:, 2]], 1)
    side = np.stack([ahead, [0, -1, 0], right], 1)
    rows = [[], [], []]
    for v, view in ((1, front), (2, side)):
        q = P[frames].reshape(-1, 3) @ view
        lo, hi = q.min(0), q.max(0)
        box = ((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, 0.85 * min(W / max(hi[0] - lo[0], 1), H / max(hi[1] - lo[1], 1)))
        box = (box[0], box[1], min(box[2], 1.6))
        for f in frames:
            rows[v].append(label(figure(P[f], parents, names, view, box), "%s f%d" % ("phone" if v == 1 else "side", f)))
    for f in frames:
        rows[0].append(label(video_frame(src, t0 + (f0 + f) / fps, mirror), "video f%d" % f))
    title = np.full((34, W * len(frames), 3), 20, np.uint8)
    cv2.putText(title, os.path.basename(npz)[:-4] + "  (left limbs blue, right red)", (8, 24), cv2.FONT_HERSHEY_SIMPLEX,
                0.7, (255, 255, 255), 1, cv2.LINE_AA)
    return np.vstack([title] + [np.hstack(r) for r in rows])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("clips", nargs="+")
    ap.add_argument("--frames", help="comma-separated frame numbers (the same for every clip)")
    ap.add_argument("--video")
    ap.add_argument("--mirror", action="store_true", help="flip the video frames (for a mirrored clip)")
    a = ap.parse_args()
    frames = [int(x) for x in a.frames.split(",")] if a.frames else None
    sheet = np.vstack([clip_rows(c, frames, a.video, a.mirror) for c in a.clips])
    cv2.imwrite(a.out, sheet)
    print("wrote", a.out, sheet.shape)


if __name__ == "__main__":
    main()
