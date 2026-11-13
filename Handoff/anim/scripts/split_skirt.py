"""Find a coat's skirt on a fused, rigged body and give it its own material slot (so Unreal makes it a section of its
own that cloth can be bound to); also write the skirt's top band as a separate mesh, the pinned part (Blender, background).

  blender --background --python split_skirt.py -- <rigged.glb> <out.glb> <band.glb> --cut 0.95 [--band 0.07] [--report]

The skirt: faces below the cut height, split into connected pieces (only faces below the cut count as connected), the
pieces that are not the legs. A coat open at the front that is fused only at the waist falls apart below the waist
into the legs and the skirt; the legs are the pieces that reach the floor (below 0.12 m) or wrap a thigh bone closely.
--report only prints the pieces (count, height span, distance from the leg bones) and writes nothing.
Written during the jam (2026-11-13).
"""
import sys

import bmesh
import bpy
from mathutils import Vector
from mathutils.geometry import intersect_point_line

argv = sys.argv[sys.argv.index("--") + 1:]
src, out, band_out = argv[0], argv[1], argv[2]
num = lambda k, d: float(argv[argv.index(k) + 1]) if k in argv else d
CUT, BAND, REPORT = num("--cut", 0.95), num("--band", 0.07), "--report" in argv
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
body = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
M = arm.matrix_world
legs = []
for s in "lr":
    for a, b in (("thigh_", "calf_"), ("calf_", "foot_")):
        legs.append((M @ arm.data.bones[a + s].head_local, M @ arm.data.bones[b + s].head_local))


def leg_dist(p):
    best = 9.0
    for a, b in legs:
        q, t = intersect_point_line(p, a, b)
        t = max(0.0, min(1.0, t))
        best = min(best, (p - (a + (b - a) * t)).length)
    return best


mw = body.matrix_world
bm = bmesh.new()
bm.from_mesh(body.data)
# faces turned inward (the judge's coat front, from the generator): a one-sided game material dropped them and the
# white outline shell showed through. Point every face outward, consistently per connected piece.
before_n = {f: f.normal.copy() for f in bm.faces}
bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
# recalc chooses each piece's side by itself and turned most of the judge inward; keep each piece's majority side,
# so only the faces that disagreed with their neighbours change
seen, turned = set(), 0
for f0 in bm.faces:
    if f0 in seen:
        continue
    piece, st = [], [f0]
    seen.add(f0)
    while st:
        f = st.pop()
        piece.append(f)
        for e in f.edges:
            for g in e.link_faces:
                if g not in seen:
                    seen.add(g)
                    st.append(g)
    flipped = [f for f in piece if f.normal.dot(before_n[f]) < 0]
    if len(flipped) * 2 > len(piece):
        bmesh.ops.reverse_faces(bm, faces=piece)
        turned += len(piece) - len(flipped)
    else:
        turned += len(flipped)
bm.normal_update()
print("NORMALS turned", turned)
bm.faces.ensure_lookup_table()
below = {f.index for f in bm.faces if (mw @ f.calc_center_median()).z < CUT}
# glTF splits vertices along texture seams: faces count as joined where they share an edge by position
vkey = {v.index: tuple(round(c, 5) for c in v.co) for v in bm.verts}
by_edge = {}
for f in bm.faces:
    if f.index in below:
        for e in f.edges:
            k = tuple(sorted((vkey[e.verts[0].index], vkey[e.verts[1].index])))
            by_edge.setdefault(k, []).append(f.index)
nbr = {i: set() for i in below}
for fs in by_edge.values():
    for a in fs:
        nbr[a].update(fs)
seen, pieces = set(), []
for f0 in bm.faces:
    if f0.index not in below or f0.index in seen:
        continue
    piece, st = [], [f0]
    seen.add(f0.index)
    while st:
        f = st.pop()
        piece.append(f.index)
        for gi in nbr[f.index]:
            if gi not in seen:
                seen.add(gi)
                st.append(bm.faces[gi])
    pieces.append(piece)
info = []
for pc in pieces:
    cs = [mw @ bm.faces[i].calc_center_median() for i in pc]
    zs = [c.z for c in cs]
    d = sorted(leg_dist(c) for c in cs)
    info.append({"faces": len(pc), "z": [round(min(zs), 3), round(max(zs), 3)], "leg_dist_med": round(d[len(d) // 2], 3)})
order = sorted(range(len(pieces)), key=lambda i: -len(pieces[i]))
for i in order[:12]:
    print("PIECE", i, info[i])
if REPORT:
    sys.exit(0)
skirt = set()
for i in order:
    inf = info[i]
    if inf["faces"] < 50:
        continue
    if inf["z"][0] < 0.12 or inf["leg_dist_med"] < 0.10:     # the legs (with shoes), or something hugging them
        continue
    skirt.update(pieces[i])
print("SKIRT faces", len(skirt))
mat = body.data.materials[0].copy()                       # a copy under its own name: with the same material the
mat.name = "CoatSkirt"                                    # importer merged both slots into one section
body.data.materials.append(mat)
for f in bm.faces:
    f.material_index = 1 if f.index in skirt else 0
bm.to_mesh(body.data)
body.data.update()
bpy.ops.object.select_all(action="SELECT")
bpy.ops.export_scene.gltf(filepath=out, export_format="GLB", export_yup=True, export_skins=True, export_animations=False)
# the band: the skirt's faces within BAND below its top, as a plain mesh in the same place
top = max((mw @ bm.faces[i].calc_center_median()).z for i in skirt)
keep = {i for i in skirt if (mw @ bm.faces[i].calc_center_median()).z > top - BAND}
bm2 = bm.copy()
bm2.faces.ensure_lookup_table()
bmesh.ops.delete(bm2, geom=[f for f in bm2.faces if f.index not in keep], context="FACES")
me = bpy.data.meshes.new("SkirtBand")
bm2.to_mesh(me)
bm2.free()
ob = bpy.data.objects.new("SkirtBand", me)
bpy.context.scene.collection.objects.link(ob)
ob.matrix_world = mw
bpy.ops.object.select_all(action="DESELECT")
ob.select_set(True)
bpy.context.view_layer.objects.active = ob
bpy.ops.export_scene.gltf(filepath=band_out, export_format="GLB", use_selection=True, export_yup=True)
# and the rest of the skirt (below the band): the cloth graph merges both as the reference a selection is transferred
# from, so each skirt point finds its nearest point in the right part (a band alone selected the whole skirt)
bm3 = bm.copy()
bm3.faces.ensure_lookup_table()
bmesh.ops.delete(bm3, geom=[f for f in bm3.faces if f.index not in skirt or f.index in keep], context="FACES")
me3 = bpy.data.meshes.new("SkirtLower")
bm3.to_mesh(me3)
bm3.free()
ob3 = bpy.data.objects.new("SkirtLower", me3)
bpy.context.scene.collection.objects.link(ob3)
ob3.matrix_world = mw
bpy.ops.object.select_all(action="DESELECT")
ob3.select_set(True)
bpy.context.view_layer.objects.active = ob3
lower_out = band_out.replace(".glb", "_lower.glb")
bpy.ops.export_scene.gltf(filepath=lower_out, export_format="GLB", use_selection=True, export_yup=True)
print("SPLIT wrote", out, band_out, lower_out, "skirt top %.3f, band faces %d" % (top, len(keep)))
