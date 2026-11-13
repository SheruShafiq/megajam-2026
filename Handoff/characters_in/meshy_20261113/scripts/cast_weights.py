"""Skin weights for layered clothes (Blender, background): stacked layers (coat over waistcoat over shirt, a lining
inside a coat) move as one, and a coat skirt follows the legs only half way, so it no longer tears between them.

  blender --background --python cast_weights.py -- <rigged.glb> <out.glb> [--radius 0.025] [--skirt-share 0.5]

1. Layers: every vertex not on a hand takes the gaussian average of the weights of all vertices within --radius in
   space (not along the surface), so surfaces lying close over each other get the same weights and cannot pass
   through each other when a joint bends. Bone heat weights each layer on its own, which is where the slivers of
   lining and waistcoat poking through the coat at a bent knee or a raised arm came from. Hands, fingers and thumbs
   are left as they are (gloved fingers touch: they must not share weights).
2. The skirt (faces with the CoatSkirt material, from split_skirt.py), if there is one: smoothed wider (6 cm, among
   skirt vertices only), then its leg bones' share scaled down to --skirt-share from 25 cm below its top, the rest
   given to the pelvis (at the top unchanged, so there is no seam with the coat above).
At most four bones per vertex, normalised. Exported as split_skirt.py exports. Written during the jam
(2026-11-13, claude-cast).
"""
import math
import sys

import bpy
import numpy as np
from mathutils import kdtree

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]
num = lambda k, d: float(argv[argv.index(k) + 1]) if k in argv else d
R, SHARE = num("--radius", 0.025), num("--skirt-share", 0.5)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
body = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
me = body.data
G = [g.name for g in body.vertex_groups]
gi = {n: i for i, n in enumerate(G)}
nv = len(me.vertices)
W = np.zeros((nv, len(G)))
for v in me.vertices:
    for e in v.groups:
        W[v.index, e.group] = e.weight
W /= np.maximum(W.sum(1, keepdims=True), 1e-9)
P = np.array([body.matrix_world @ v.co for v in me.vertices])
HAND = np.zeros(len(G), bool)
for n, i in gi.items():
    HAND[i] = n.startswith(("hand_", "index_", "middle_", "ring_", "pinky_", "thumb_"))
on_hand = W[:, HAND].sum(1) > 0.5
kd = kdtree.KDTree(nv)
for i, p in enumerate(P):
    kd.insert(p, i)
kd.balance()


def smooth(W, rows, radius, among=None):
    out = W.copy()
    s2 = 2 * (radius / 2) ** 2
    for i in rows:
        acc, tot = 0, 0
        for co, j, d in kd.find_range(P[i], radius):
            if among is not None and not among[j]:
                continue
            g = math.exp(-d * d / s2)
            acc = acc + g * W[j]
            tot += g
        out[i] = acc / tot
    return out


rows = np.nonzero(~on_hand)[0]
W = smooth(W, rows, R)
print("WEIGHTS layers: %d vertices smoothed over %.1f cm, %d hand vertices kept" % (len(rows), R * 100, on_hand.sum()))

skirt = np.zeros(nv, bool)
if "CoatSkirt" in [m.name for m in me.materials]:
    k = [m.name for m in me.materials].index("CoatSkirt")
    for f in me.polygons:
        if f.material_index == k:
            skirt[list(f.vertices)] = True
if skirt.any():
    W = smooth(W, np.nonzero(skirt)[0], 0.06, among=skirt)
    top = P[skirt, 2].max()
    LEG = np.array([n.startswith(("thigh", "calf", "foot", "ball")) for n in G])
    for i in np.nonzero(skirt)[0]:
        f = 1 - (1 - SHARE) * min(1, max(0, (top - P[i, 2]) / 0.25))
        moved = W[i, LEG].sum() * (1 - f)
        W[i, LEG] *= f
        W[i, gi["pelvis"]] += moved
    print("WEIGHTS skirt: %d vertices, legs' share %.2f from %.2f m down" % (skirt.sum(), SHARE, top - 0.25))

# four bones at most, normalised, written back
for v in me.vertices:
    w = W[v.index]
    keep = np.argsort(w)[-4:]
    keep = [j for j in keep if w[j] > 0.01]
    tot = sum(w[j] for j in keep)
    for g in body.vertex_groups:
        g.remove([v.index])
    for j in keep:
        body.vertex_groups[j].add([v.index], float(w[j] / tot), "REPLACE")
bpy.ops.object.select_all(action="DESELECT")
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", export_yup=True, export_skins=True, export_animations=False)
print("WEIGHTS wrote", dst)
