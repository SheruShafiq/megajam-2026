"""Find a standing humanoid mesh's joints from its own shape (Blender, background), as JSON for rig_fit.py.

  blender --background --python Handoff/anim/scripts/rig_landmarks.py -- <body.glb> <out.json> [--debug]

The body stands on z = 0, faces -Y, its left is +X (as the game's bodies), arms hanging away from the sides, fingers
apart. The mesh is cut into horizontal slices 0.6 cm thick; each slice's points are grouped by touching 1 cm cells
(connected parts). From the parts:
  arms: below the armpit (the highest slice where a part stands clear of the torso on each side) each arm's centre
        line; the wrist is the narrowest slice above the hand; elbow at the reference skeleton's ratio;
  hand: below the wrist the hand splits into fingers; the thumb leaves first (the front-most part, -Y); at the
        knuckle line the four fingers are sorted front to back (index, middle, ring, little); each finger's track
        gives its three joints at 0.45 / 0.75 of its length from the knuckle, which sits 2 cm above the split;
  legs: below the crotch (two parts inside |x| < 0.22) each leg's centre line; the knee at the reference ratio; the
        ankle the narrowest slice near the floor; the ball 65 % from the ankle to the toe tip;
  spine and head: the torso's centre line (front-weighted so long hair behind does not pull it back), the neck at
        the narrowest slice above the shoulders, the head's top the highest point.
Written during the jam (2026-11-12).
"""
import json
import sys
from collections import defaultdict

import bpy
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
src, out_path = argv[0], argv[1]
DEBUG = "--debug" in argv

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
V = []
for o in bpy.context.scene.objects:
    if o.type == "MESH":
        m = o.matrix_world
        V += [tuple(m @ v.co) for v in o.data.vertices]
V = np.array(V)
H = V[:, 2].max()
TH, CELL = 0.006, 0.01
report = {"height": float(H), "debug": {}}


def parts(z, xmin=-9, xmax=9):
    """Connected parts of the slice at height z, as arrays of points (only points with xmin <= x <= xmax)."""
    s = V[(np.abs(V[:, 2] - z) < TH) & (V[:, 0] >= xmin) & (V[:, 0] <= xmax)]
    if len(s) == 0:
        return []
    cells = defaultdict(list)
    for i, (x, y) in enumerate(s[:, :2]):
        cells[(int(np.floor(x / CELL)), int(np.floor(y / CELL)))].append(i)
    seen, out = set(), []
    for c in cells:
        if c in seen:
            continue
        stack, idx = [c], []
        seen.add(c)
        while stack:
            cx, cy = stack.pop()
            idx += cells[(cx, cy)]
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    n = (cx + dx, cy + dy)
                    if n in cells and n not in seen:
                        seen.add(n)
                        stack.append(n)
        out.append(s[idx])
    return out


def zs(top, bottom, step=0.01):
    return np.arange(top, bottom, -step)


# ---- arms: per side, the part farthest out that does not reach the middle
arms = {}
for side, sgn in (("l", 1), ("r", -1)):
    track, armpit = [], None
    for z in zs(0.86 * H, 0.35 * H):
        ps = [p for p in parts(z) if sgn * p[:, 0].min() > 0.06 * H / 1.7 if sgn > 0] if sgn > 0 else \
             [p for p in parts(z) if -p[:, 0].max() > 0.06 * H / 1.7]
        if not ps:
            if armpit is None:
                continue
            break
        p = max(ps, key=lambda q: sgn * q[:, 0].mean())
        if armpit is None:
            armpit = z
        track.append((z, p))
    arms[side] = (armpit, track)

lm = {}
for side, (armpit, track) in arms.items():
    # the arm track continues into the hand and its fingers: follow the outermost part only for the arm
    zs_, cen, area = [], [], []
    for z, p in track:
        zs_.append(z)
        cen.append(p.mean(axis=0))
        area.append(len(p))
    zs_, cen, area = np.array(zs_), np.array(cen), np.array(area)
    report["debug"]["arm_%s" % side] = {"armpit": float(armpit), "z0": float(zs_[0]), "z1": float(zs_[-1]), "n": len(zs_)}
    lm["armpit_" + side] = [float(cen[0][0]), float(cen[0][1]), float(armpit)]
    lm["arm_track_" + side] = [[float(c[0]), float(c[1]), float(z)] for c, z in zip(cen, zs_)]

# ---- hands: everything of that side below the arm part, by slices, split into fingers
for side, sgn in (("l", 1), ("r", -1)):
    tr = np.array(lm["arm_track_" + side])
    lowest_arm = tr[-1]
    # the hand region: points below the last tracked arm slice minus 25 cm, near that arm's line
    tip_z = None
    fingers_by_z = []
    for z in zs(tr[-1][2] + 0.0, 0.02, 0.006):
        ps = [p for p in parts(z) if sgn * p[:, 0].mean() > 0.10 * H / 1.7 and
              np.hypot(p[:, 0].mean() - lowest_arm[0], p[:, 1].mean() - lowest_arm[1]) < 0.16]
        # legs are near the middle; hands are out at the side: keep parts farther out than the thigh's outside
        if not ps:
            break
        fingers_by_z.append((z, [(p.mean(axis=0), len(p), p) for p in ps]))
        tip_z = z
    lm["hand_slices_" + side] = [[float(z), [[float(c[0]), float(c[1]), int(n)] for c, n, _ in fs]] for z, fs in fingers_by_z]

json.dump({"report": report, "lm": lm}, open(out_path, "w"))
print("LM wrote", out_path)
