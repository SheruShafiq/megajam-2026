"""Put a newly generated held model into the frame of the one its grips were fitted to (Blender, background).

  blender --background --python match_held.py -- <reference.glb> <new.glb> <out.glb> --length 0.22
      [--forward +X] [--down -Z]

The new model's forward (muzzle or blade tip) and down (toward the handle) axes, as generated, become the reference's
(the held pistol stands barrel up, +Z, grip toward -X). It is scaled to --length metres along forward, and moved so the
centroids of the two handles (the lower part of each, measured along down) meet. So the hand's grip offset and rotation
already in grips.json fit the new model unchanged. Written during the jam (2026-11-13).
"""
import argparse
import sys

import bpy
from mathutils import Matrix, Vector

a = argparse.ArgumentParser()
a.add_argument("ref")
a.add_argument("new")
a.add_argument("out")
a.add_argument("--length", type=float, required=True)
a.add_argument("--forward", default="+X")
a.add_argument("--down", default="-Z")
a.add_argument("--ref-forward", default="+Z")
a.add_argument("--ref-down", default="-X")
a = a.parse_args(sys.argv[sys.argv.index("--") + 1:])


def axis(s):
    v = Vector((0, 0, 0))
    v["XYZ".index(s[1])] = 1.0 if s[0] == "+" else -1.0
    return v


def load(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    ms = [o for o in bpy.data.objects if o not in before and o.type == "MESH"]
    bpy.ops.object.select_all(action="DESELECT")
    for o in ms:
        o.select_set(True)
    bpy.context.view_layer.objects.active = ms[0]
    if len(ms) > 1:
        bpy.ops.object.join()
    o = bpy.context.active_object
    o.parent = None
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return o


def handle_centroid(o, fwd, down):
    co = [v.co.copy() for v in o.data.vertices]
    d = [c.dot(down) for c in co]
    f = [c.dot(fwd) for c in co]
    dlo, dhi = min(d), max(d)
    flo, fhi = min(f), max(f)
    # the handle: the lowest 45 % along down, in the rear 60 % along forward (not a muzzle or a trigger guard's front)
    sel = [c for c, dd, ff in zip(co, d, f) if dd > dhi - 0.45 * (dhi - dlo) and ff < flo + 0.6 * (fhi - flo)]
    return sum(sel, Vector()) / len(sel), fhi - flo


bpy.ops.wm.read_factory_settings(use_empty=True)
ref = load(a.ref)
rf, rd = axis(a.ref_forward), axis(a.ref_down)
ref_c, ref_len = handle_centroid(ref, rf, rd)
new = load(a.new)
nf, nd = axis(a.forward), axis(a.down)
# rotation taking (nf, nd, nf x nd) to (rf, rd, rf x rd)
src = Matrix((nf, nd, nf.cross(nd))).transposed()
dst = Matrix((rf, rd, rf.cross(rd))).transposed()
R = (dst @ src.inverted()).to_4x4()
new.data.transform(R)
_, nlen = handle_centroid(new, rf, rd)
k = a.length / nlen
new.data.transform(Matrix.Diagonal((k, k, k, 1)))
new_c, _ = handle_centroid(new, rf, rd)
new.data.transform(Matrix.Translation(ref_c - new_c))
new.data.update()
bpy.data.objects.remove(ref, do_unlink=True)
bpy.ops.object.select_all(action="DESELECT")
new.select_set(True)
bpy.context.view_layer.objects.active = new
bpy.ops.export_scene.gltf(filepath=a.out, use_selection=True, export_format="GLB")
print("MATCHED", a.out, "scale %.4f" % k, "ref length %.3f" % ref_len, "handle at", tuple(round(x, 4) for x in ref_c))
