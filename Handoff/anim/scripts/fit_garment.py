"""Put generated clothes on a rigged body (Blender, background): reduce, fit to the body's own measurements, turn the
sleeves onto the arms, push the cloth out of the body, copy the body's skin weights, export body and clothes together.

  blender --background --python Handoff/anim/scripts/fit_garment.py -- <rigged_body.glb> <landmarks.json> <out.glb>
          --pants <pants.glb> --top <top.glb> [--tris 24000] [--gap 0.8] [--label-uv u0 v0 u1 v1] [--render <dir>]

Measurements (Blender metres, z up, front -Y) come from the body mesh and the rig's landmarks (rig_fit.py input):
  pants: the waistband's top to just above the body's own waist line (spine_01 + 4 cm), the hem to 2 cm above the
         floor, the width and depth at the hips scaled so the cloth clears the hips by --gap cm all round;
  top:   the collar's top to the base of the neck, the hem to the waist (pelvis + 6 cm), the body of the garment
         scaled to the chest; each sleeve (the cloth outside the torso's width, above the hem) turned about its
         shoulder so its long axis lies along that arm (upperarm -> hand), and stretched to the arm's length.
Then every cloth vertex inside the body or nearer than --gap cm to it is pushed out along the body's normal; the
cloth takes the body's weights by nearest-face interpolation (Blender's Data Transfer), is bound to the same armature
and exported with it. Each garment keeps its own textures. --label-uv paints a rectangle of the top's base colour
(and its normal map) flat with the colour around it: for a printed label. Written during the jam (2026-11-13).
"""
import json
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

argv = sys.argv[sys.argv.index("--") + 1:]
body_path, lm_path, dst = argv[0], argv[1], os.path.abspath(argv[2])


def arg(name, n=1, default=None, cast=str):
    if name not in argv:
        return default
    i = argv.index(name)
    v = [cast(x) for x in argv[i + 1:i + 1 + n]]
    return v if n > 1 else v[0]


PANTS = arg("--pants")
TOP = arg("--top")
TRIS = arg("--tris", default=24000, cast=int)
GAP = arg("--gap", default=0.8, cast=float) / 100.0
LABEL = arg("--label-uv", 4, cast=float)
RENDER = arg("--render")
LM = {k: Vector(v) for k, v in json.load(open(lm_path))["joints"].items()}
report = {}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=body_path)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
body = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
body.name = "Body"
dg = bpy.context.evaluated_depsgraph_get()
B_co = [body.matrix_world @ v.co for v in body.data.vertices]
bm_b = bmesh.new()
bm_b.from_mesh(body.data)
bm_b.transform(body.matrix_world)
bmesh.ops.remove_doubles(bm_b, verts=bm_b.verts[:], dist=1e-5)
bm_b.normal_update()
bvh = BVHTree.FromBMesh(bm_b)


def body_slice(z0, z1, xmax):
    pts = [c for c in B_co if z0 <= c.z <= z1 and abs(c.x) <= xmax]
    return (min(p.x for p in pts), max(p.x for p in pts), min(p.y for p in pts), max(p.y for p in pts)) if pts else None


def load_garment(path, name):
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
    if n0 > TRIS:
        m = g.modifiers.new("Dec", "DECIMATE")
        m.ratio = TRIS / n0
        m.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier=m.name)
    report[name + "_tris"] = [n0, sum(len(p.vertices) - 2 for p in g.data.polygons)]
    return g


def bounds(co):
    return Vector([min(c[i] for c in co) for i in range(3)]), Vector([max(c[i] for c in co) for i in range(3)])


def fit_box(g, z_top, z_bot, half_w, half_d, cx=0.0, cy=None, ref_band=None):
    """Scale and move the garment: its height to z_bot..z_top; its width and depth at the reference band (a fraction
    0..1 of its own height, measured on the garment) to half_w / half_d about (cx, cy)."""
    co = [v.co for v in g.data.vertices]
    lo, hi = bounds(co)
    sz = (z_top - z_bot) / (hi.z - lo.z)
    band = ref_band or (0.4, 0.6)
    bz0, bz1 = lo.z + (hi.z - lo.z) * band[0], lo.z + (hi.z - lo.z) * band[1]
    bp = [c for c in co if bz0 <= c.z <= bz1]
    gw = (max(c.x for c in bp) - min(c.x for c in bp)) / 2
    gd = (max(c.y for c in bp) - min(c.y for c in bp)) / 2
    gcx = (max(c.x for c in bp) + min(c.x for c in bp)) / 2
    gcy = (max(c.y for c in bp) + min(c.y for c in bp)) / 2
    sx, sy = half_w / gw, half_d / gd
    M = Matrix.Translation(Vector((cx, cy if cy is not None else 0.0, z_bot))) @ Matrix.Diagonal((sx, sy, sz, 1.0)) @ \
        Matrix.Translation(-Vector((gcx, gcy, lo.z)))
    g.data.transform(M)
    return {"scale": [round(sx, 3), round(sy, 3), round(sz, 3)]}


def push_out(g, gap, rounds=3):
    moved = 0
    for _ in range(rounds):
        n = 0
        for v in g.data.vertices:
            loc, nrm, idx, d = bvh.find_nearest(v.co)
            if loc is None:
                continue
            off = v.co - loc
            s = off.dot(nrm)
            if s < gap:
                v.co = loc + nrm * gap + (off - nrm * s) * 1.0
                n += 1
        moved = max(moved, n)
        if n == 0:
            break
    g.data.update()
    return moved


# ---- pants
objs = []
if PANTS:
    p = load_garment(PANTS, "Pants")
    waist = LM["pelvis"].lerp(LM["neck_01"], 0.0)
    z_top = (LM["pelvis"].z + (LM["neck_01"].z - LM["pelvis"].z) * 0.18)      # a high waist, above the hip bones
    hips = body_slice(LM["thigh_l"].z - 0.10, LM["thigh_l"].z - 0.02, 0.24)
    hw = max(abs(hips[0]), abs(hips[1])) + GAP * 2
    hd = (hips[3] - hips[2]) / 2 + GAP * 2
    cy = (hips[3] + hips[2]) / 2
    report["pants_fit"] = fit_box(p, z_top, 0.02, hw, hd, 0.0, cy, ref_band=(0.70, 0.80))
    report["pants_pushed"] = push_out(p, GAP)
    objs.append(p)

# ---- top
if TOP:
    t = load_garment(TOP, "Top")
    z_top = LM["neck_01"].z + 0.03
    z_bot = LM["pelvis"].z + 0.04
    chest = body_slice(LM["upperarm_l"].z - 0.12, LM["upperarm_l"].z - 0.06, abs(LM["upperarm_l"].x) - 0.02)
    hw = max(abs(chest[0]), abs(chest[1])) + GAP * 3
    hd = (chest[3] - chest[2]) / 2 + GAP * 3
    cy = (chest[3] + chest[2]) / 2
    report["top_fit"] = fit_box(t, z_top, z_bot, hw, hd, 0.0, cy, ref_band=(0.55, 0.70))
    # sleeves: the cloth outside the torso's width; turn each about its shoulder onto the arm and stretch to its length
    co = t.data.vertices
    for s, sgn in (("l", 1), ("r", -1)):
        sh = LM["upperarm_" + s]
        hand = LM["hand_" + s]
        edge = abs(sh.x) - 0.03
        idx = [v.index for v in co if sgn * v.co.x > edge and v.co.z < sh.z + 0.05]
        if len(idx) < 30:
            continue
        pts = [co[i].co.copy() for i in idx]
        lowest = min(pts, key=lambda c: c.z)
        g_axis = (lowest - sh).normalized()
        a_axis = (hand - sh).normalized()
        q = g_axis.rotation_difference(a_axis)
        g_len = (lowest - sh).length
        a_len = (hand - sh).length + 0.02
        k = a_len / max(g_len, 1e-6)
        for i in idx:
            v = co[i]
            rel = v.co - sh
            # blend in near the armpit: full turn once 6 cm out from the torso's edge
            w = max(0.0, min(1.0, (sgn * v.co.x - edge) / 0.06))
            along = rel.dot(g_axis)
            rel2 = q @ (rel + g_axis * along * (k - 1.0))
            v.co = sh + rel.lerp(rel2, w)
        report["sleeve_" + s] = {"turn_deg": round(math.degrees(q.angle), 1), "stretch": round(k, 2), "verts": len(idx)}
    t.data.update()
    report["top_pushed"] = push_out(t, GAP * 1.5)
    if LABEL:
        # paint the label out: the colour around it, in the base colour; flat in the normal map
        mat = t.data.materials[0]
        for n in mat.node_tree.nodes:
            if n.type == "TEX_IMAGE" and n.image:
                img = n.image
                W, H = img.size
                px = list(img.pixels)
                u0, v0, u1, v1 = LABEL
                x0, x1 = int(u0 * W), int(u1 * W)
                y0, y1 = int(v0 * H), int(v1 * H)
                isnormal = "normal" in img.name.lower()
                if not isnormal:
                    ring = []
                    for y in (y0 - 3, y1 + 3):
                        for x in range(x0, x1):
                            if 0 <= y < H:
                                o = (y * W + x) * 4
                                ring.append(px[o:o + 3])
                    fill = [sum(c[i] for c in ring) / max(len(ring), 1) for i in range(3)]
                else:
                    fill = [0.5, 0.5, 1.0]
                for y in range(max(0, y0), min(H, y1)):
                    for x in range(max(0, x0), min(W, x1)):
                        o = (y * W + x) * 4
                        px[o:o + 3] = fill
                img.pixels[:] = px
                img.pack()
                report.setdefault("label_painted", []).append(img.name)
    objs.append(t)

# ---- weights from the body, bound to the armature
for g in objs:
    for vg in body.vertex_groups:
        if vg.name not in g.vertex_groups:
            g.vertex_groups.new(name=vg.name)
    m = g.modifiers.new("DT", "DATA_TRANSFER")
    m.object = body
    m.use_vert_data = True
    m.data_types_verts = {"VGROUP_WEIGHTS"}
    m.vert_mapping = "POLYINTERP_NEAREST"
    m.layers_vgroup_select_src = "ALL"
    m.layers_vgroup_select_dst = "NAME"
    bpy.context.view_layer.objects.active = g
    bpy.ops.object.modifier_apply(modifier=m.name)
    # hair bones never move clothes
    for vg in list(g.vertex_groups):
        if vg.name.startswith("hair_"):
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

bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
body.select_set(True)
for g in objs:
    g.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=True, export_yup=True, export_apply=False,
                          export_skins=True, export_def_bones=False, export_animations=False, export_materials="EXPORT")
json.dump(report, open(os.path.splitext(dst)[0] + "_clothes_report.json", "w"), indent=1)
print("CLOTHES wrote", dst, json.dumps(report))
