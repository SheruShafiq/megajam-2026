"""Drape generated clothes onto a rigged body with Blender's cloth simulation (background), keep the settled shape,
give it the body's skin weights, export body (untouched) and clothes together.

  blender --background --python Handoff/anim/scripts/drape_garments.py -- <rigged_body.glb> <landmarks.json> <out.glb>
          --garment "pants|<pants.glb>|Trousers" --garment "top|<shirt.glb>|Shirt" --garment "top|<coat.glb>|Coat|open"
          [--label "Coat|u0,v0,u1,v1"] [--sim-tris 14000] [--save-blend <file>]
  (older form: --pants <glb> --top <glb> [--label-uv u0 v0 u1 v1])

Garments drape in the order given, each over the ones before (those are bound to the armature at once, so they
follow the arms as colliders). Each is simulated as a proxy: an even remeshed copy of its outside, one piece; the
detailed garment rides on it by Surface Deform (simulating the reduced garment directly blew up on its sliver
triangles and loose pieces). "open" cuts a top down its front (x = 0, from below the lapels to the hem) and swings the
two panels apart before the drape.

The body is never cut or changed. Its collider is a lighter copy of it (decimated, same armature, so it follows the
pose). Each garment is reduced, sized to the body (pants: waistband above the hips, hem 2 cm off the floor, width at
the hips plus room; top: one even scale that makes its sleeves as long as the arm, its shoulders set 2 cm above the
body's), pushed clear of the body, then simulated:
  pants: the waistband's top 3 cm pinned; 70 frames of gravity onto the legs and hips;
  top:   the body's arms start posed at the sleeves' own angle (as generated) and swing back to the body's rest pose
         between frames 15 and 45, carrying the sleeves; settles to frame 80; the draped pants collide with it too.
The settled shape becomes the garment's mesh (its folds were made by the body under it), weights come from the body
by nearest-face interpolation, and the garment is bound to the armature. Textures are kept; --label-uv paints a
printed label flat in the top's images. Written during the jam (2026-11-13).
"""
import json
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree

argv = sys.argv[sys.argv.index("--") + 1:]
body_path, lm_path, dst = argv[0], argv[1], os.path.abspath(argv[2])


def arg(name, n=1, default=None, cast=str):
    if name not in argv:
        return default
    i = argv.index(name)
    v = [cast(x) for x in argv[i + 1:i + 1 + n]]
    return v if n > 1 else v[0]


PANTS, TOP = arg("--pants"), arg("--top")
SIM_TRIS = arg("--sim-tris", default=14000, cast=int)
LABEL = arg("--label-uv", 4, cast=float)
BLEND = arg("--save-blend")
LM = {k: Vector(v) for k, v in json.load(open(lm_path))["joints"].items()}
report = {}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=body_path)
scene = bpy.context.scene   # after the factory reset (an earlier handle is dead)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
body = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
body.name = "Body"
scene.frame_start, scene.frame_end = 1, 90

# ---- a floor the hems land on
bpy.ops.mesh.primitive_plane_add(size=6, location=(0, 0, 0))
floor = bpy.context.active_object
floor.name = "Floor"
floor.modifiers.new("Collision", "COLLISION")
floor.collision.thickness_outer = 0.004

# ---- the collider: a lighter copy of the body, following the same armature
# ---- the collider: the body baked to a plain, lighter mesh in its rest pose (a deforming armature copy let the
#      blazer fall straight through her; the arms no longer move during the drape, so a static collider is enough)
dg0 = bpy.context.evaluated_depsgraph_get()
cme = bpy.data.meshes.new_from_object(body.evaluated_get(dg0))
col = bpy.data.objects.new("BodyCollider", cme)
col.matrix_world = body.matrix_world.copy()
scene.collection.objects.link(col)
bm = bmesh.new()
bm.from_mesh(col.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
bm.to_mesh(col.data)
bm.free()
bpy.context.view_layer.objects.active = col
dm = col.modifiers.new("Dec", "DECIMATE")
dm.ratio = 0.35
bpy.ops.object.modifier_apply(modifier=dm.name)
cm = col.modifiers.new("Collision", "COLLISION")
col.collision.thickness_outer = 0.008
col.collision.thickness_inner = 0.004
col.collision.cloth_friction = 10.0
col.hide_render = True

def load_garment(path, name, tris):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    ms = [o for o in new if o.type == "MESH"]
    bpy.ops.object.select_all(action="DESELECT")
    for o in ms:
        o.select_set(True)
    bpy.context.view_layer.objects.active = ms[0]
    if len(ms) > 1:
        bpy.ops.object.join()
    g = bpy.context.active_object
    for o in new:
        if o is not g and o.name in bpy.data.objects:
            bpy.data.objects.remove(o, do_unlink=True)
    g.parent = None
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    g.name = g.data.name = name
    n0 = sum(len(p.vertices) - 2 for p in g.data.polygons)
    m = g.modifiers.new("Dec", "DECIMATE")
    m.ratio = min(1.0, tris / n0)
    m.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=m.name)
    bm = bmesh.new()
    bm.from_mesh(g.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
    # crumbs: loose bits of a few vertices (thread ends, stray triangles) fell to the floor as flecks. Buttons stay.
    seen, crumbs = set(), []
    for v0 in bm.verts:
        if v0 in seen:
            continue
        piece, stack = [], [v0]
        seen.add(v0)
        while stack:
            v = stack.pop()
            piece.append(v)
            for e in v.link_edges:
                w = e.other_vert(v)
                if w not in seen:
                    seen.add(w)
                    stack.append(w)
        if len(piece) < 25:
            crumbs += piece
    bmesh.ops.delete(bm, geom=crumbs, context="VERTS")
    report[name + "_crumbs_removed"] = len(crumbs)
    bm.to_mesh(g.data)
    bm.free()
    report[name + "_tris"] = [n0, sum(len(p.vertices) - 2 for p in g.data.polygons)]
    return g


def posed_bvh(obj):
    dg = bpy.context.evaluated_depsgraph_get()
    ev = obj.evaluated_get(dg)
    me = ev.to_mesh()
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.transform(obj.matrix_world)
    bm.normal_update()
    t = BVHTree.FromBMesh(bm)
    ev.to_mesh_clear()
    return t


def push_out(g, tree, gap):
    n = 0
    for v in g.data.vertices:
        loc, nrm, idx, d = tree.find_nearest(v.co)
        if loc is None:
            continue
        s = (v.co - loc).dot(nrm)
        if s < gap:
            v.co = v.co + nrm * (gap - s)
            n += 1
    g.data.update()
    return n


def push_out_smooth(g, tree, gap, rounds=10):
    """push_out, but leaving a smooth surface: each vertex shoved out on its own left the cloth faceted and spiky where
    a third of a jacket started inside the bust, and the settle could not iron it. Push, relax the pushed region and a
    ring around it toward its neighbours, push again; the last round is a plain push, so nothing ends inside."""
    nb = [[] for _ in g.data.vertices]
    for e in g.data.edges:
        a, b = e.vertices
        nb[a].append(b)
        nb[b].append(a)
    first = 0
    for r in range(rounds):
        n = push_out(g, tree, gap)
        first = first or n
        if r == rounds - 1:
            break
        moved = set()
        for v in g.data.vertices:
            loc, nrm, idx, d = tree.find_nearest(v.co)
            if loc is not None and (v.co - loc).dot(nrm) < gap * 1.5:
                moved.add(v.index)
        ring = set(moved)
        for _ in range(2):
            ring |= {j for i in ring for j in nb[i]}
        co = [v.co.copy() for v in g.data.vertices]
        for i in ring:
            if nb[i]:
                avg = sum((co[j] for j in nb[i]), co[i] * 0) / len(nb[i])
                g.data.vertices[i].co = co[i].lerp(avg, 0.5)
    g.data.update()
    return first


def cloth(g, pin=None, bend=0.5, mass=0.3):
    c = g.modifiers.new("Cloth", "CLOTH")
    s = c.settings
    s.quality = 12
    s.mass = mass
    s.tension_stiffness = s.compression_stiffness = 120.0   # woven cloth: at 15 it stretched to the floor under its own weight
    s.shear_stiffness = 40.0
    s.bending_stiffness = bend
    s.air_damping = 1.0
    if pin:
        s.vertex_group_mass = pin
        s.pin_stiffness = 1.0
    cs = c.collision_settings
    cs.use_collision = True
    cs.distance_min = 0.004
    cs.use_self_collision = False
    c.point_cache.frame_start, c.point_cache.frame_end = 1, 90
    return c


def make_proxy(g, tree, voxel=0.012, tris=9000):
    """The cloth that is simulated: an even surface (voxel remesh) of the garment's outside only (faces turned toward
    the body are dropped: the remesh's inner layer), one connected piece. The detailed garment follows it through a
    Surface Deform binding, so its buttons, folds and texture ride along. (Simulating the reduced garment itself blew
    up on its sliver triangles and loose pieces.)"""
    pr = g.copy()
    pr.data = g.data.copy()
    pr.name = g.name + "_Proxy"
    scene.collection.objects.link(pr)
    pr.data.materials.clear()
    for vg in list(pr.vertex_groups):
        pr.vertex_groups.remove(vg)
    bpy.context.view_layer.objects.active = pr
    r = pr.modifiers.new("Remesh", "REMESH")
    r.mode = "VOXEL"
    r.voxel_size = voxel
    bpy.ops.object.modifier_apply(modifier=r.name)
    bm = bmesh.new()
    bm.from_mesh(pr.data)
    bm.normal_update()
    inner = []
    for f in bm.faces:
        c = f.calc_center_median()
        loc, nrm, idx, d = tree.find_nearest(c)
        if loc is not None and f.normal.dot(c - loc) <= 0.0:
            inner.append(f)
    if KEEP_INNER is False:   # dropping the inner side broke the proxy into shards (310 on the blazer): keep the closed shell
        bmesh.ops.delete(bm, geom=inner, context="FACES")
    # keep the biggest connected piece (crumbs of the inner layer go)
    bm.verts.ensure_lookup_table()
    seen, pieces = set(), []
    for v in bm.verts:
        if v.index in seen:
            continue
        stack, part = [v], []
        seen.add(v.index)
        while stack:
            a = stack.pop()
            part.append(a)
            for e in a.link_edges:
                b = e.other_vert(a)
                if b.index not in seen:
                    seen.add(b.index)
                    stack.append(b)
        pieces.append(part)
    pieces.sort(key=len, reverse=True)
    for part in pieces[1:]:
        if len(part) < 0.05 * len(pieces[0]):
            bmesh.ops.delete(bm, geom=part, context="VERTS")
    bm.to_mesh(pr.data)
    bm.free()
    n = len(pr.data.polygons)
    if n > tris:
        d = pr.modifiers.new("Dec", "DECIMATE")
        d.ratio = tris / n
        bpy.ops.object.modifier_apply(modifier=d.name)
    tri = pr.modifiers.new("Tri", "TRIANGULATE")
    bpy.ops.object.modifier_apply(modifier=tri.name)
    # the detailed garment follows the proxy
    sd = g.modifiers.new("Follow", "SURFACE_DEFORM")
    sd.target = pr
    bpy.context.view_layer.objects.active = g
    bpy.ops.object.surfacedeform_bind(modifier=sd.name)
    report[g.name + "_proxy"] = {"verts": len(pr.data.vertices), "pieces_dropped": len(pieces) - 1, "bound": bool(sd.is_bound)}
    return pr


DEBUG = "--debug" in argv
KEEP_INNER = "--drop-inner" not in argv


def pieces_of(obj):
    """The connected pieces of a mesh, as lists of vertex indices."""
    adj = [[] for _ in obj.data.vertices]
    for e in obj.data.edges:
        a, b = e.vertices
        adj[a].append(b)
        adj[b].append(a)
    seen, out = set(), []
    for v in range(len(adj)):
        if v in seen:
            continue
        stack, part = [v], []
        seen.add(v)
        while stack:
            a = stack.pop()
            part.append(a)
            for b in adj[a]:
                if b not in seen:
                    seen.add(b)
                    stack.append(b)
        out.append(part)
    return out


def run_sim(last, watch=None):
    for f in range(1, last + 1):
        scene.frame_set(f)
        if DEBUG and watch is not None and (f % 10 == 0 or f in (1, 2, 3, 5)):
            dg = bpy.context.evaluated_depsgraph_get()
            ev = watch.evaluated_get(dg)
            co = [ev.matrix_world @ v.co for v in ev.data.vertices]
            lo = [round(min(c[i] for c in co), 2) for i in range(3)]
            hi = [round(max(c[i] for c in co), 2) for i in range(3)]
            print("SIM %s frame %d lo %s hi %s" % (watch.name, f, lo, hi), flush=True)


def freeze(g, frame):
    scene.frame_set(frame)
    bpy.context.view_layer.objects.active = g
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(g.evaluated_get(dg))
    old = g.data
    g.modifiers.clear()
    g.data = me
    me.name = g.name
    bpy.data.meshes.remove(old)
    me.update()


def body_band(z0, z1, xmax):
    pts = [body.matrix_world @ v.co for v in body.data.vertices]
    pts = [p for p in pts if z0 <= p.z <= z1 and abs(p.x) <= xmax]
    return (min(p.x for p in pts), max(p.x for p in pts), min(p.y for p in pts), max(p.y for p in pts))




# ---------------------------------------------------------------- the garments, in layering order
GARMENTS = []          # (kind, path, name, options)
for i, a in enumerate(argv):
    if a == "--garment":
        parts = argv[i + 1].split("|")
        GARMENTS.append((parts[0], parts[1], parts[2], set(parts[3:])))
if PANTS:
    GARMENTS.insert(0, ("pants", PANTS, "Pants", set()))
if TOP:
    GARMENTS.append(("top", TOP, "Top", set()))
LABELS = {}
for i, a in enumerate(argv):
    if a == "--label":
        nm, rect = argv[i + 1].split("|")
        LABELS[nm] = [float(v) for v in rect.split(",")]
if LABEL and TOP:
    LABELS["Top"] = LABEL


def paint_label(g, rect):
    mat = g.data.materials[0]
    for n in mat.node_tree.nodes:
        if n.type == "TEX_IMAGE" and n.image:
            img = n.image
            W, Hh = img.size
            px = list(img.pixels)
            u0, v0, u1, v1 = rect
            x0, x1, y0, y1 = int(u0 * W), int(u1 * W), int(v0 * Hh), int(v1 * Hh)
            if "normal" in img.name.lower():
                fill = [0.5, 0.5, 1.0]
            else:
                ring = [px[((y * W) + x) * 4:((y * W) + x) * 4 + 3] for y in (y0 - 3, y1 + 3) if 0 <= y < Hh for x in range(x0, x1)]
                fill = [sum(c[i] for c in ring) / max(len(ring), 1) for i in range(3)]
            for y in range(max(0, y0), min(Hh, y1)):
                for x in range(max(0, x0), min(W, x1)):
                    o = (y * W + x) * 4
                    px[o:o + 3] = fill
            img.pixels[:] = px
            img.pack()
            report.setdefault(g.name + "_label_painted", []).append(img.name)


def fit_pants(p, waist=0.18, uniform=False, hem=0.45):
    co = [v.co for v in p.data.vertices]
    lo = Vector([min(c[i] for c in co) for i in range(3)])
    hi = Vector([max(c[i] for c in co) for i in range(3)])
    z_top = LM["pelvis"].z + (LM["neck_01"].z - LM["pelvis"].z) * waist   # waist: a high-waisted cut is about 0.3
    hips = body_band(LM["thigh_l"].z - 0.10, LM["thigh_l"].z - 0.02, 0.24)
    band = [c for c in co if lo.z + (hi.z - lo.z) * 0.70 <= c.z <= lo.z + (hi.z - lo.z) * 0.80]
    gw = (max(c.x for c in band) - min(c.x for c in band)) / 2
    gd = (max(c.y for c in band) - min(c.y for c in band)) / 2
    hw = max(abs(hips[0]), abs(hips[1])) + 0.02
    hd = (hips[3] - hips[2]) / 2 + 0.02
    hem_z = LM["foot_l"].z * hem           # the hem breaks above the shoe (to the floor, it pooled there); bare
                                           # pointed feet caught a hem at 0.45 and pinched it: about 1.1 clears the ankle
    sz = (z_top - hem_z) / (hi.z - lo.z)
    gc = Vector(((max(c.x for c in band) + min(c.x for c in band)) / 2, (max(c.y for c in band) + min(c.y for c in band)) / 2, lo.z))
    kx, ky = hw / gw, hd / gd
    if uniform:                            # keep the cut: one scale from the length, never narrower than the hips need
        kx = ky = max(sz, kx * 0.92, ky * 0.92)
    p.data.transform(Matrix.Translation(Vector((0, (hips[3] + hips[2]) / 2, hem_z))) @ Matrix.Diagonal((kx, ky, sz, 1)) @ Matrix.Translation(-gc))
    report[p.name + "_scale"] = [round(kx, 3), round(ky, 3), round(sz, 3)]
    # the legs onto the body's legs: trouser legs are generated hanging straight, the body stands with its feet apart,
    # so its shins started out through the cloth. Each leg turns about the hip joint, blending in below the crotch.
    crotch = LM["thigh_l"].z - 0.10
    turns = {}
    for s, sgn in (("l", 1), ("r", -1)):
        hip = LM["thigh_" + s]
        leg = [v for v in p.data.vertices if sgn * v.co.x > 0 and v.co.z < crotch]
        if not leg:
            continue
        zmin = min(v.co.z for v in leg)
        hem = [v.co for v in leg if v.co.z < zmin + 0.05]
        hem_c = sum(hem, Vector()) / len(hem)
        q = (hem_c - hip).normalized().rotation_difference((LM["foot_" + s] - hip).normalized())
        for v in leg:
            w = max(0.0, min(1.0, (crotch - v.co.z) / 0.12))
            rel = v.co - hip
            v.co = hip + rel.lerp(q @ rel, w)
        turns[s] = round(math.degrees(q.angle), 1)
    p.data.update()
    report[p.name + "_leg_turn_deg"] = turns
    return z_top


def fit_top(t, sleeve=1.0, height=None):
    co = [v.co for v in t.data.vertices]
    lo = Vector([min(c[i] for c in co) for i in range(3)])
    hi = Vector([max(c[i] for c in co) for i in range(3)])
    H = hi.z - lo.z
    # sleeves: the cloth beside the torso's lower width (its narrowest band in the lower half), below the armpits
    bands = [(f, [c.x for c in co if lo.z + H * f <= c.z <= lo.z + H * (f + 0.05)]) for f in (0.05, 0.15, 0.25, 0.35)]
    torso_hw = min((max(xs) - min(xs)) / 2 for f, xs in bands if xs)
    shb = [c for c in co if lo.z + H * 0.85 <= c.z <= lo.z + H * 0.88]
    sh_g = {"l": Vector((max(c.x for c in shb), 0, lo.z + H * 0.865)), "r": Vector((min(c.x for c in shb), 0, lo.z + H * 0.865))}
    cuff_g = {}
    for s, sgn in (("l", 1), ("r", -1)):
        sl = [c for c in co if sgn * c.x > torso_hw * 0.92 and c.z < lo.z + H * 0.75]
        zmin = min(c.z for c in sl)
        low = [c for c in sl if c.z < zmin + 0.04]
        cuff_g[s] = sum(low, Vector()) / len(low)
    g_len = sum((cuff_g[s] - sh_g[s]).length for s in "lr") / 2
    a_len = sum((LM["hand_" + s] - LM["upperarm_" + s]).length for s in "lr") / 2
    k = a_len * sleeve / g_len          # sleeve: its share of the arm (a rolled three-quarter sleeve is about 0.7)
    if height:                            # or sized by its length, collar to hem (sleeves that hang close fool the cuff finder)
        k = height / H
    mid_g = (sh_g["l"] + sh_g["r"]) / 2
    chest = body_band(LM["upperarm_l"].z - 0.12, LM["upperarm_l"].z - 0.06, abs(LM["upperarm_l"].x) - 0.02)
    mid_b = Vector((0, (chest[2] + chest[3]) / 2, (LM["upperarm_l"].z + LM["upperarm_r"].z) / 2 + 0.06))
    M = Matrix.Translation(mid_b) @ Matrix.Diagonal((k, k, k, 1)) @ Matrix.Translation(-mid_g)
    t.data.transform(M)
    for s in "lr":
        sh_g[s] = M @ sh_g[s]
        cuff_g[s] = M @ cuff_g[s]
    report[t.name + "_scale"] = round(k, 3)
    return sh_g, cuff_g, lo.z * k + M.translation.z, (hi.z - lo.z) * k


def cut_front(objs, z_top, z_bot, y_front, half_strip=0.06):
    """Open a garment down its front: cut every given mesh by the plane x = 0 inside a strip at the front (|x| <
    half_strip, y in front of y_front) between z_bot and z_top, and split the cut so the two sides are free."""
    for o in objs:
        bm = bmesh.new()
        bm.from_mesh(o.data)
        faces = [f for f in bm.faces if abs(f.calc_center_median().x) < half_strip and f.calc_center_median().y < y_front
                 and z_bot - 0.02 <= f.calc_center_median().z <= z_top]
        geom = list({v for f in faces for v in f.verts}) + list({e for f in faces for e in f.edges}) + faces
        res = bmesh.ops.bisect_plane(bm, geom=geom, plane_co=Vector((0, 0, 0)), plane_no=Vector((1, 0, 0)), dist=1e-5)
        cut_edges = [e for e in res["geom_cut"] if isinstance(e, bmesh.types.BMEdge)]
        cut_edges = [e for e in cut_edges if all(z_bot - 0.03 <= v.co.z <= z_top for v in e.verts)]
        bmesh.ops.split_edges(bm, edges=cut_edges)
        bm.to_mesh(o.data)
        bm.free()
        o.data.update()
        report.setdefault("cut_edges", {})[o.name] = len(cut_edges)


def swing_open(pr, z_top, z_bot, y_front, deg=22.0):
    """Swing the two front panels outward a little about vertical hinges at the sides: more toward the hem."""
    for v in pr.data.vertices:
        c = v.co
        if c.y > y_front + 0.04 or c.z > z_top:
            continue
        sgn = 1 if c.x >= 0 else -1
        ramp = max(0.0, min(1.0, (z_top - c.z) / 0.25))
        a = math.radians(deg) * ramp * max(0.0, 1.0 - abs(c.x) / 0.2)
        hinge = Vector((sgn * 0.2, y_front + 0.06, c.z))
        rel = c - hinge
        q = Quaternion((0, 0, 1), -sgn * a)
        v.co = hinge + q @ rel
    pr.data.update()


def finalize(g):
    """Skin weights from the body (nearest face), bound to the armature: from now on it follows every pose."""
    for vgb in body.vertex_groups:
        if vgb.name not in g.vertex_groups:
            g.vertex_groups.new(name=vgb.name)
    m = g.modifiers.new("DT", "DATA_TRANSFER")
    m.object = body
    m.use_vert_data = True
    m.data_types_verts = {"VGROUP_WEIGHTS"}
    m.vert_mapping = "POLYINTERP_NEAREST"
    m.layers_vgroup_select_src = "ALL"
    m.layers_vgroup_select_dst = "NAME"
    bpy.context.view_layer.objects.active = g
    bpy.ops.object.modifier_apply(modifier=m.name)
    for vg in list(g.vertex_groups):
        if vg.name.startswith("hair_") or vg.name == "pin":
            g.vertex_groups.remove(vg)
    for v in g.data.vertices:
        gs = sorted(((x.weight, x.group) for x in v.groups if x.weight > 1e-4), reverse=True)[:4]
        tot = sum(w for w, _ in gs) or 1.0
        for x in list(v.groups):
            g.vertex_groups[x.group].remove([v.index])
        for w, gi in gs:
            g.vertex_groups[gi].add([v.index], w / tot, "REPLACE")
    g.parent = arm
    am = g.modifiers.new("Armature", "ARMATURE")
    am.object = arm
    bpy.ops.object.shade_smooth()


done = []
for kind, path, name, opts in GARMENTS:
    arm.animation_data_clear()
    for pb in arm.pose.bones:
        pb.rotation_mode = "QUATERNION"
        pb.rotation_quaternion = Quaternion()
    scene.frame_set(1)
    g = load_garment(path, name, SIM_TRIS)
    if name in LABELS:
        paint_label(g, LABELS[name])
    last = 70
    num = lambda key, d: next((float(o[len(key):]) for o in opts if o.startswith(key)), d)
    if kind == "pants":
        z_top = fit_pants(g, num("waist", 0.18), "uniform" in opts, num("hem", 0.45))
        tree = posed_bvh(col)
        pr = g if "direct" in opts else make_proxy(g, tree)   # "direct": a clean game-ready garment is simulated itself
        report[name + "_pushed_before"] = (push_out_smooth if pr is g else push_out)(pr, tree, 0.008)
        vg = pr.vertex_groups.new(name="pin")
        vg.add([v.index for v in pr.data.vertices if v.co.z > z_top - 0.03], 1.0, "REPLACE")
        # separate small parts (pocket flaps, buttons, loops) are held where they sit: unpinned, they fell to the floor
        parts = sorted(pieces_of(pr), key=len, reverse=True)
        for sh_ in parts[1:]:
            vg.add(list(sh_), 1.0, "REPLACE")
        report[name + "_held_parts"] = len(parts) - 1
        pin = "pin"
    else:
        sl = [float(o[6:]) for o in opts if o.startswith("sleeve")]
        hg = [float(o[6:]) for o in opts if o.startswith("height")]
        sh_g, cuff_g, z_hem, height = fit_top(g, sl[0] if sl else 1.0, hg[0] if hg else None)
        # the sleeves onto the arms, before the drape: each sleeve turns about its shoulder from its own angle (as
        # generated) to the arm's, blending in from the armpit. (Swinging the arms through the sleeves during the
        # simulation blew the cloth apart at frame 15.)
        turns = {}
        for s, sgn in (("l", 1), ("r", -1)):
            sh, cf = sh_g[s], cuff_g[s]
            g_dir = (cf - sh).normalized()
            a_dir = (LM["hand_" + s] - LM["upperarm_" + s]).normalized()
            q = g_dir.rotation_difference(a_dir)
            turns[s] = round(math.degrees(q.angle), 1)
            edge = abs(sh.x) - 0.04
            seg = cf - sh
            n = 0
            for v in g.data.vertices:
                c = v.co
                if sgn * c.x < edge - 0.02 or c.z > sh.z + 0.02:
                    continue
                t_ = max(0.0, min(1.0, (c - sh).dot(seg) / seg.length_squared))
                if (c - (sh + seg * t_)).length > 0.10:
                    continue
                w = max(0.0, min(1.0, (sgn * c.x - (edge - 0.02)) / 0.06))
                rel = c - sh
                v.co = sh + rel.lerp(q @ rel, w)
                n += 1
            turns[s + "_verts"] = n
        g.data.update()
        report[name + "_sleeve_turn_deg"] = turns
        scene.frame_set(1)
        tree = posed_bvh(col)
        pr = g if "direct" in opts else make_proxy(g, tree)   # "direct": a clean game-ready garment is simulated itself
        if "open" in opts:
            chest = body_band(LM["upperarm_l"].z - 0.12, LM["upperarm_l"].z - 0.06, abs(LM["upperarm_l"].x) - 0.02)
            y_front = (chest[2] + chest[3]) / 2 - 0.03
            z_cut = LM["upperarm_l"].z - 0.22          # below the lapels' V
            cut_front([g] if pr is g else [g, pr], z_cut, z_hem, y_front)
            if pr is not g:
                # the binding must see the cut: bind again
                sd = [m for m in g.modifiers if m.type == "SURFACE_DEFORM"][0]
                bpy.context.view_layer.objects.active = g
                bpy.ops.object.surfacedeform_bind(modifier=sd.name)
                bpy.ops.object.surfacedeform_bind(modifier=sd.name)
            swing_open(pr, z_cut, z_hem, y_front)
        report[name + "_pushed_before"] = (push_out_smooth if pr is g else push_out)(pr, tree, 0.01)
        # the collar band hangs from the neck and shoulders: pinned, so nothing slides off while it settles
        # every separate shell of it (jacket, inner top, a loose sleeve) hangs from its own top band: an unpinned
        # shell dropped to the floor
        vgp = pr.vertex_groups.new(name="pin")
        shells = pieces_of(pr)
        for sh_ in shells:
            zt = max(pr.data.vertices[i].co.z for i in sh_)
            vgp.add([i for i in sh_ if pr.data.vertices[i].co.z > zt - 0.035], 1.0, "REPLACE")
        report[name + "_shells"] = sorted((len(s) for s in shells), reverse=True)[:8]
        pin = "pin"
        last = 80
    for d in done:            # the garments already on collide too (they follow the pose: they are bound)
        d.modifiers.new("Collision", "COLLISION")
        d.collision.thickness_outer = 0.004
    last = int(num("frames", last))      # a game-ready garment already holds its shape: a short settle is enough
    cloth(pr, pin=pin, bend=num("bend", 2.0 if kind == "pants" else 5.0), mass=0.2)
    run_sim(last, pr)
    freeze(g, last)
    if pr is not g:
        bpy.data.objects.remove(pr, do_unlink=True)
    for d in done:
        for m in [m for m in d.modifiers if m.type == "COLLISION"]:
            d.modifiers.remove(m)
    arm.animation_data_clear()
    for pb in arm.pose.bones:
        pb.rotation_quaternion = Quaternion()
    scene.frame_set(1)
    report[name + "_pushed_after"] = push_out(g, posed_bvh(col), 0.004)
    co = [v.co for v in g.data.vertices]
    report[name + "_bounds"] = [[round(min(c[i] for c in co), 3) for i in range(3)], [round(max(c[i] for c in co), 3) for i in range(3)]]
    finalize(g)
    done.append(g)

bpy.data.objects.remove(col, do_unlink=True)

if BLEND:
    bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(BLEND))
# one mesh: body and clothes joined (one material slot each), so Unreal imports one skeletal mesh, not one per garment
bpy.ops.object.select_all(action="DESELECT")
for o in [body] + done:
    o.select_set(True)
bpy.context.view_layer.objects.active = body
if done:
    bpy.ops.object.join()
done = []
bpy.ops.object.select_all(action="DESELECT")
for o in [arm, body] + done:
    o.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=True, export_yup=True, export_apply=False,
                          export_skins=True, export_def_bones=False, export_animations=False, export_materials="EXPORT")
json.dump(report, open(os.path.splitext(dst)[0] + "_drape_report.json", "w"), indent=1)
print("DRAPE wrote", dst, json.dumps(report))
