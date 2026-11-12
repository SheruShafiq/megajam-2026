"""List a mesh's connected parts (after welding seam vertices) with their size and place, largest first.

  blender --background --python Handoff/anim/scripts/mesh_parts.py -- <body.glb> [<out.json>]

A body generated in one piece often comes as several parts (hair locks, eyes, nails); knowing which part is which
lets each be weighted on its own (hair to hair bones). Written during the jam (2026-11-12).
"""
import json
import sys

import bmesh
import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=argv[0])
o = [x for x in bpy.context.scene.objects if x.type == "MESH"][0]
bm = bmesh.new()
bm.from_mesh(o.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
bm.verts.ensure_lookup_table()
seen = set()
parts = []
for v in bm.verts:
    if v.index in seen:
        continue
    stack, idx = [v], []
    seen.add(v.index)
    while stack:
        a = stack.pop()
        idx.append(a.index)
        for e in a.link_edges:
            b = e.other_vert(a)
            if b.index not in seen:
                seen.add(b.index)
                stack.append(b)
    co = [bm.verts[i].co for i in idx]
    lo = [min(c[k] for c in co) for k in range(3)]
    hi = [max(c[k] for c in co) for k in range(3)]
    parts.append({"verts": len(idx), "lo": [round(x, 3) for x in lo], "hi": [round(x, 3) for x in hi]})
parts.sort(key=lambda p: -p["verts"])
print("PARTS %d" % len(parts))
for p in parts[:25]:
    print("  %6d  x %+.3f..%+.3f  y %+.3f..%+.3f  z %.3f..%.3f" % (p["verts"], p["lo"][0], p["hi"][0], p["lo"][1], p["hi"][1], p["lo"][2], p["hi"][2]))
if len(argv) > 1:
    json.dump(parts, open(argv[1], "w"))
