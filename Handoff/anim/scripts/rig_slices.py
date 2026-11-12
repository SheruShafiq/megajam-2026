"""Exact cross-sections of a mesh by horizontal planes, as separate closed loops, inside a box.

  blender --background --python Handoff/anim/scripts/rig_slices.py -- <body.glb> <out.json> --box x0 x1 y0 y1 z0 z1
          [--step 0.004] [--axis-x]

For each plane z (top to bottom, every --step m): every triangle that the plane cuts gives one segment between the
points where it cuts two of the triangle's edges; segments that share a cut edge belong to the same loop, so the
loops are exact whatever the mesh's density (a finger is one loop, two touching fingers are two). Each loop inside the
box is written with its centre, its perimeter (m) and its x/y extent. Used to find fingers, limbs and narrow places
(wrist, ankle, neck). Written during the jam (2026-11-12).
"""
import json
import sys

import bmesh
import bpy
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
src, out_path = argv[0], argv[1]


def arg(name, n=1, default=None):
    if name not in argv:
        return default
    i = argv.index(name)
    v = [float(x) for x in argv[i + 1:i + 1 + n]]
    return v if n > 1 else v[0]


box = arg("--box", 6)
step = arg("--step", default=0.004)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
P, T = [], []
off = 0
for o in bpy.context.scene.objects:
    if o.type != "MESH":
        continue
    bm = bmesh.new()
    bm.from_mesh(o.data)
    # glTF splits vertices along texture seams; weld them (for measuring only) so loops do not break at seams
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    m = o.matrix_world
    P += [tuple(m @ v.co) for v in bm.verts]
    T += [tuple(v.index + off for v in f.verts) for f in bm.faces]
    off += len(bm.verts)
    bm.free()
P, T = np.array(P), np.array(T)
x0, x1, y0, y1, z0, z1 = box
if "--axis-x" in argv:
    # planes across x (a T-posed arm and hand): measure in (y, z, x); each plane's value is then x, its loops' "c",
    # "x" and "y" are the original y and z. The box stays in the original axes.
    P = P[:, [1, 2, 0]]
    x0, x1, y0, y1, z0, z1 = y0, y1, z0, z1, x0, x1
tz = P[T][:, :, 2]
tx = P[T][:, :, 0]
ty = P[T][:, :, 1]
sel = (tx.max(1) >= x0) & (tx.min(1) <= x1) & (ty.max(1) >= y0) & (ty.min(1) <= y1) & (tz.max(1) >= z0) & (tz.min(1) <= z1)
T = T[sel]
out = []
for z in np.arange(z1, z0, -step):
    zz = P[T][:, :, 2]
    cut = (zz.min(1) < z) & (zz.max(1) >= z)
    parent = {}

    def find(k):
        while parent[k] != k:
            parent[k] = parent[parent[k]]
            k = parent[k]
        return k

    pos = {}
    for tri in T[cut]:
        ks = []
        for a, b in ((tri[0], tri[1]), (tri[1], tri[2]), (tri[2], tri[0])):
            za, zb = P[a][2], P[b][2]
            if (za < z) != (zb < z):
                k = (min(a, b), max(a, b))
                if k not in pos:
                    t = (z - za) / (zb - za)
                    pos[k] = P[a][:2] + (P[b][:2] - P[a][:2]) * t
                    parent[k] = k
                ks.append(k)
        if len(ks) == 2:
            ra, rb = find(ks[0]), find(ks[1])
            if ra != rb:
                parent[ra] = rb
    groups = {}
    for k in pos:
        groups.setdefault(find(k), []).append(pos[k])
    loops = []
    for g in groups.values():
        q = np.array(g)
        c = q.mean(axis=0)
        if not (x0 <= c[0] <= x1 and y0 <= c[1] <= y1):
            continue
        # perimeter, roughly: points ordered by angle about the centre
        ang = np.arctan2(q[:, 1] - c[1], q[:, 0] - c[0])
        r = q[np.argsort(ang)]
        per = float(np.linalg.norm(np.diff(np.vstack([r, r[:1]]), axis=0), axis=1).sum())
        loops.append({"c": [float(c[0]), float(c[1])], "n": len(q), "per": per,
                      "x": [float(q[:, 0].min()), float(q[:, 0].max())], "y": [float(q[:, 1].min()), float(q[:, 1].max())]})
    out.append([float(z), loops])
json.dump(out, open(out_path, "w"))
print("SLICES wrote %s: %d planes" % (out_path, len(out)))
