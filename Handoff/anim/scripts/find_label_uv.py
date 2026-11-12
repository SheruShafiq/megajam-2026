"""Find where a printed label sits in a garment's texture: the faces in a given box whose texture colour is far from
the garment's own colour; prints their UV rectangle (u0 v0 u1 v1, Blender's UV, v up) for fit_garment.py --label-uv.

  blender --background --python Handoff/anim/scripts/find_label_uv.py -- <garment.glb> --box x0 x1 y0 y1 zfrac0 zfrac1
          [--dark 0.25]

The box is in the garment's own metres for x and y and in fractions of its height for z. Written during the jam
(2026-11-13).
"""
import sys

import bpy
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
src = argv[0]
i = argv.index("--box")
x0, x1, y0, y1, f0, f1 = [float(v) for v in argv[i + 1:i + 7]]
dark = float(argv[argv.index("--dark") + 1]) if "--dark" in argv else 0.25
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
o = [x for x in bpy.context.scene.objects if x.type == "MESH"][0]
me = o.data
img = [n.image for n in me.materials[0].node_tree.nodes if n.type == "TEX_IMAGE" and n.image and "basecolor" in n.image.name.lower()][0]
W, H = img.size
px = np.array(img.pixels[:], dtype=np.float32).reshape(H, W, 4)
zs = [v.co.z for v in me.vertices]
zl, zh = min(zs), max(zs)
uv = me.uv_layers.active.data
hits = []
for p in me.polygons:
    c = o.matrix_world @ p.center
    fz = (c.z - zl) / (zh - zl)
    if not (x0 <= c.x <= x1 and y0 <= c.y <= y1 and f0 <= fz <= f1):
        continue
    us = [uv[li].uv for li in p.loop_indices]
    u = sum(t[0] for t in us) / len(us)
    v = sum(t[1] for t in us) / len(us)
    col = px[min(H - 1, int(v * H)), min(W - 1, int(u * W)), :3]
    if col.mean() < dark:
        hits.append((u, v, us))
if not hits:
    print("LABEL none found")
else:
    us = [t for h in hits for t in h[2]]
    u0, u1 = min(t[0] for t in us), max(t[0] for t in us)
    v0, v1 = min(t[1] for t in us), max(t[1] for t in us)
    print("LABEL faces %d uv %.4f %.4f %.4f %.4f" % (len(hits), u0, v0, u1, v1))
