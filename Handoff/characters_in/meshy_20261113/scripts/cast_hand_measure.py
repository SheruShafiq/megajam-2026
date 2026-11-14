"""Read a T-posed left hand from exact cross-sections across x (Blender, background), for cast_landmarks.py: the
wrist, the four finger tips, the thumb's points and the knuckles' height; what this session first read by eye from
rig_slices.py output for Clyde, the judge and Axon (Nov 13), made repeatable for the background cast.

  blender --background --python cast_hand_measure.py -- <base.glb> <meshy_joints.json> <out.json>

Planes every 3 mm from the wrist (Meshy's LeftHand) out past the tips. Fingers: the plane with the most separate
small loops beyond the palm gives each finger's sideways place (a loop twice a finger's width is two fingers lying
together, split in two); each finger's tip is the farthest plane where a loop still sits at that place. Thumb: the
loops in front of the palm (toward -Y) by more than 2.5 cm; its tip is the farthest, the place it leaves the palm the
nearest. Fingers in a fist cannot be read this way: it says so. Written during the jam (2026-11-13, claude-cast).
"""
import json
import sys

import bmesh
import bpy
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
src, jpath, out = argv[0], argv[1], argv[2]
J = json.load(open(jpath))["joints"]
wrist = np.array(J["LeftHand"]["head"])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
o = [x for x in bpy.context.scene.objects if x.type == "MESH"][0]
bm = bmesh.new()
bm.from_mesh(o.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
bmesh.ops.triangulate(bm, faces=bm.faces[:])
bm.transform(o.matrix_world)
V = np.array([v.co[:] for v in bm.verts])
F = np.array([[v.index for v in f.verts] for f in bm.faces])
near = (np.abs(V[F][:, :, 1] - wrist[1]).max(1) < 0.15) & (np.abs(V[F][:, :, 2] - wrist[2]).max(1) < 0.12) & \
       (V[F][:, :, 0].max(1) > wrist[0] - 0.01)
F = F[near]


def loops_at(x):
    """Closed loops where the plane at x cuts the hand: centre (y, z), width in y, height in z. A triangle the plane
    cuts joins the two edges it cuts; edges joined that way form one loop."""
    P = V[F]
    s = P[:, :, 0] - x
    parent = {}

    def find(a):
        while parent.setdefault(a, a) != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    point = {}
    for f, p, sd in zip(F, P, s):
        cut = []
        for i, j in ((0, 1), (1, 2), (2, 0)):
            if (sd[i] < 0) != (sd[j] < 0):
                e = (min(f[i], f[j]), max(f[i], f[j]))
                t = sd[i] / (sd[i] - sd[j])
                point[e] = p[i] + (p[j] - p[i]) * t
                cut.append(e)
        if len(cut) == 2:
            parent[find(cut[0])] = find(cut[1])
    groups = {}
    for e, q in point.items():
        groups.setdefault(find(e), []).append(q)
    res = []
    for pts in groups.values():
        q = np.array(pts)
        if len(q) < 6:
            continue
        res.append({"y": q[:, 1].mean(), "z": q[:, 2].mean(), "w": np.ptp(q[:, 1]), "h": np.ptp(q[:, 2])})
    return res


xs = np.arange(wrist[0], wrist[0] + 0.26, 0.002)
S = [(x, loops_at(x)) for x in xs]
palm_y = np.median([max(L, key=lambda l: l["w"])["y"] for x, L in S[:12] if L])
# fingers: small loops not in front of the palm by the thumb's margin; a loop much wider than the narrowest finger
# is fingers lying together, split evenly; the plane that shows the most fingers (four, best) is used


PALMW = 0.055
is_palm = lambda L: any(l["w"] > PALMW for l in L)


def finger_places(L):
    if is_palm(L):
        return []
    fl = sorted([l for l in L if l["w"] < 0.07], key=lambda l: l["y"])
    out = []
    for l in fl:
        n = max(1, int(round(l["w"] / FW)))
        for i in range(n):
            out.append((l["y"] - l["w"] / 2 + l["w"] * (i + 0.5) / n, l["z"]))
    return out


# one finger's width: the median of the small loops beyond the palm, where most are single fingers
FW = float(np.median([l["w"] for x, L in S if not is_palm(L) for l in L if 0.008 < l["w"] < 0.035] or [0.018]))
cand = [(x, finger_places(L), sum(1 for l in L if l["w"] > 1.5 * FW)) for x, L in S]
four = [c for c in cand if len(c[1]) == 4]
best = min(four, key=lambda c: (c[2], c[0])) if four else max(cand, key=lambda c: len(c[1]))[:2]
best = best[:2]
x0, places = best
if len(places) != 4:
    print("HAND-MEASURE FAIL: %d finger places at x %.3f (a fist or a mitten?); read it by eye" % (len(places), x0))
    sys.exit(1)
tips = {}
for name, (y, z) in zip(("index", "middle", "ring", "pinky"), places):      # front (-Y) first: the index
    far = x0
    for x, L in S:
        if x > far and not is_palm(L) and any(abs(l["y"] - y) < 0.009 and abs(l["z"] - z) < 0.02 for l in L):
            far = x
    zz = [l["z"] for x, L in S if abs(x - far) < 0.004 for l in L if abs(l["y"] - y) < 0.009]
    tips[name] = [float(far + 0.002), float(y), float(np.mean(zz) if zz else z)]
HL = tips["middle"][0] - wrist[0]          # the hand's length along x: the thumb ends well short of the knuckles
th = sorted([(x, l) for x, L in S if is_palm(L) and wrist[0] + 0.03 < x < wrist[0] + 0.70 * HL for l in L
             if l["w"] < 0.045 and l["y"] < max(L, key=lambda m: m["w"])["y"]], key=lambda t: -t[0])
if not th:
    print("HAND-MEASURE FAIL: no thumb in front of the palm")
    sys.exit(1)
tracks = []                               # every small loop in front of the palm, followed plane to plane
for x, l in th:
    for t in tracks:
        px_, pl_ = t[-1]
        if 0 < px_ - x < 0.0045 and abs(l["y"] - pl_["y"]) < 0.015 and abs(l["z"] - pl_["z"]) < 0.015:
            t.append((x, l))
            break
    else:
        tracks.append([(x, l)])
tracks = [t for t in tracks if t[0][0] - t[-1][0] > 0.012] or tracks
track = min(tracks, key=lambda t: t[-1][0])   # the thumb leaves the palm first (nearest the wrist)
tx, tl = track[0]
px, pl = track[-1]
tip = np.array([tx + 0.002, tl["y"], tl["z"]])
part = np.array([px, pl["y"], pl["z"]])
mcp = part + (part - tip) / max(np.linalg.norm(part - tip), 1e-6) * 0.008
base = wrist + (mcp - wrist) * 0.45
ip = mcp + (tip - mcp) * 0.55
pz = [max(L, key=lambda l: l["w"])["z"] for x, L in S if L and x0 - 0.04 < x < x0 and is_palm(L)]
palm_z = float(np.median(pz)) if pz else float(np.mean([t[2] for t in tips.values()]))   # no palm plane there: the tips' height
res = {"wrist": wrist.round(4).tolist(), "straight": tips, "mcp_z": float(palm_z),
       "thumb": [p.round(4).tolist() for p in (base, mcp, ip, tip)], "fingers_seen_at_x": float(x0)}
json.dump(res, open(out, "w"), indent=1)
print("HAND-MEASURE", json.dumps(res))
