"""Rig a new body on the game's skeleton (Blender, background): the game wife's 68 bones re-placed on the new body,
hair chains added, skin weights, GLB out.

  blender --background --python Handoff/anim/scripts/rig_fit.py -- <body_base.glb> <reference_rigged.glb>
          <landmarks.json> <out.glb> [--hair-chains 4] [--render <dir>]

landmarks.json (Blender metres, z up, front -Y, the body's left +X):
  {"joints": {"pelvis": [x,y,z], "neck_01": .., "head": .., "head_top": .., "clavicle_l": .., "upperarm_l": ..,
   "lowerarm_l": .., "hand_l": .., "thigh_l": .., "calf_l": .., "foot_l": .., "ball_l": .., "toe_l": ..,
   "<finger>_0<n>_l": .., "<finger>_tip_l": .., (and _r for every _l)}}
Bones not given (spine_01..03, the twist bones, ik bones) are placed at the reference skeleton's own proportions.

Joint axes: every bone keeps the reference bone's axes turned by the smallest rotation that takes the reference
bone's direction (toward its main child) onto the new one, so local rotations from clips and finger curls made for
the reference body mean the same on the new one. (Blender's glTF round trip keeps joints within 0.04 degrees.)
Weights: Blender's automatic (bone heat) weights on the deforming bones; then the hair: vertices of the head-and-hair
part outside the skull go to the nearest hair chain, softly (the share grows over 4 cm outside the skull), the rest
stay on the head. Written during the jam (2026-11-12).
"""
import json
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Quaternion, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
base, ref_path, lm_path, dst = argv[:4]
dst = os.path.abspath(dst)
NH = int(argv[argv.index("--hair-chains") + 1]) if "--hair-chains" in argv else 4
RENDER = os.path.abspath(argv[argv.index("--render") + 1]) if "--render" in argv else None
LM = {k: Vector(v) for k, v in json.load(open(lm_path))["joints"].items()}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=ref_path, bone_heuristic="BLENDER")
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
    bpy.data.objects.remove(o, do_unlink=True)
assert arm.matrix_world == Matrix.Identity(4), "reference armature is not at the origin"
bpy.ops.import_scene.gltf(filepath=base)
body = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
body.parent = None
# glTF splits vertices along texture seams on every import: weld them (UVs live on face corners) or bone heat fails
_bm = bmesh.new()
_bm.from_mesh(body.data)
_n0 = len(_bm.verts)
bmesh.ops.remove_doubles(_bm, verts=_bm.verts[:], dist=1e-5)
print("RIG welded %d seam vertices" % (_n0 - len(_bm.verts)))
_bm.to_mesh(body.data)
_bm.free()

bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="EDIT")
eb = arm.data.edit_bones
REF = {b.name: {"head": b.head.copy(), "tail": b.tail.copy(), "y": (b.tail - b.head).normalized(), "z": b.z_axis.copy(),
                "len": b.length, "parent": b.parent.name if b.parent else None} for b in eb}
for b in eb:
    b.use_connect = False

SIDES = ("l", "r")
MAIN = {"pelvis": "spine_01", "spine_01": "spine_02", "spine_02": "spine_03", "spine_03": "neck_01", "neck_01": "head"}
for s in SIDES:
    MAIN.update({"clavicle_" + s: "upperarm_" + s, "upperarm_" + s: "lowerarm_" + s, "lowerarm_" + s: "hand_" + s,
                 "hand_" + s: "middle_01_" + s, "thigh_" + s: "calf_" + s, "calf_" + s: "foot_" + s, "foot_" + s: "ball_" + s})
    for f in ("thumb", "index", "middle", "ring", "pinky"):
        MAIN["%s_01_%s" % (f, s)] = "%s_02_%s" % (f, s)
        MAIN["%s_02_%s" % (f, s)] = "%s_03_%s" % (f, s)
# a leaf's direction comes from a target point
TIPS = {}
for s in SIDES:
    for f in ("thumb", "index", "middle", "ring", "pinky"):
        TIPS["%s_03_%s" % (f, s)] = "%s_tip_%s" % (f, s)
    TIPS["ball_" + s] = "toe_" + s
TIPS["head"] = "head_top"

# ---- new heads
T = {}
for n in REF:
    if n in LM:
        T[n] = LM[n].copy()
# spine: at the reference's proportions between pelvis and neck, on the straight line between the new ones
for n in ("spine_01", "spine_02", "spine_03"):
    if n not in T:
        f = (REF[n]["head"].z - REF["pelvis"]["head"].z) / (REF["neck_01"]["head"].z - REF["pelvis"]["head"].z)
        T[n] = T["pelvis"].lerp(T["neck_01"], f)
# twist bones: the same fraction along their limb as in the reference
TW = {"upperarm_twist_01_%s": ("upperarm_%s", "lowerarm_%s"), "lowerarm_twist_01_%s": ("lowerarm_%s", "hand_%s"),
      "thigh_twist_01_%s": ("thigh_%s", "calf_%s"), "calf_twist_01_%s": ("calf_%s", "foot_%s")}
for pat, (a, b) in TW.items():
    for s in SIDES:
        n, A, B = pat % s, a % s, b % s
        if n in REF and n not in T:
            ra, rb, rn = REF[A]["head"], REF[B]["head"], REF[n]["head"]
            f = (rn - ra).dot(rb - ra) / max((rb - ra).length_squared, 1e-9)
            T[n] = T[A].lerp(T[B], f)
# ik bones and root: the reference's place scaled to the new height; the ik hands and feet follow the real ones
k = LM["head_top"].z / REF["head"]["tail"].z if "head_top" in LM else 1.0
for n in REF:
    if n not in T:
        T[n] = REF[n]["head"] * k
for s in SIDES:
    if "ik_foot_" + s in REF:
        T["ik_foot_" + s] = T["foot_" + s].copy()
    if "ik_hand_" + s in REF:
        T["ik_hand_" + s] = T["hand_" + s].copy()
if "ik_hand_gun" in REF:
    T["ik_hand_gun"] = T["hand_r"].copy()
T["root"] = Vector((0, 0, 0))
missing = [n for n in REF if n not in T]
assert not missing, missing

# ---- turn and place, parents first
order = []


def walk(n):
    order.append(n)
    for c in [c for c in REF if REF[c]["parent"] == n]:
        walk(c)


for r in [n for n in REF if REF[n]["parent"] is None]:
    walk(r)


def arc(u, v):
    u, v = u.normalized(), v.normalized()
    d = u.dot(v)
    if d > 0.999999:
        return Quaternion()
    if d < -0.999999:
        ax = u.orthogonal().normalized()
        return Quaternion(ax, math.pi)
    return Quaternion(u.cross(v).normalized(), math.acos(max(-1.0, min(1.0, d))))


def frame(d, side):
    """Orthonormal frame: y along d, x the side vector made square to it, z = x cross y."""
    y = d.normalized()
    x = (side - y * side.dot(y)).normalized()
    return Matrix((x, y, x.cross(y))).transposed()


def frame_rot(ref_d, ref_side, new_d, new_side):
    return (frame(new_d, new_side) @ frame(ref_d, ref_side).transposed()).to_quaternion()


# Whole-part turns (direction AND twist), so a bone's own axes sit on the new body as on the old one: the hand
# and the arm by the line across the knuckles, the foot by up. (A turn by direction alone left the fingers' curl
# axis 45 degrees off on the first try.)
PART = {}
for s in SIDES:
    kn_ref = REF["index_01_" + s]["head"] - REF["pinky_01_" + s]["head"]
    kn_new = T["index_01_" + s] - T["pinky_01_" + s]
    hand_q = frame_rot(REF["middle_01_" + s]["head"] - REF["hand_" + s]["head"], kn_ref, T["middle_01_" + s] - T["hand_" + s], kn_new)
    PART["hand_" + s] = hand_q
    for f in ("thumb", "index", "middle", "ring", "pinky"):
        for i in (1, 2, 3):
            PART["%s_0%d_%s" % (f, i, s)] = hand_q   # then a small correction onto the real finger direction
    # the arm keeps its twist from its direction alone: the elbow bends about a sideways axis whichever way the palm
    # faces (a palm-led twist turned the upper arm 68 degrees off the reference). The forearm's own twist bone takes
    # half of the palm's turn.
    q_lo = arc(REF["hand_" + s]["head"] - REF["lowerarm_" + s]["head"], T["hand_" + s] - T["lowerarm_" + s])
    q_palm = frame_rot(REF["hand_" + s]["head"] - REF["lowerarm_" + s]["head"], kn_ref, T["hand_" + s] - T["lowerarm_" + s], kn_new)
    PART["lowerarm_twist_01_" + s] = q_lo.slerp(q_palm, 0.5)
    up = Vector((0, 0, 1))
    PART["foot_" + s] = frame_rot(REF["ball_" + s]["head"] - REF["foot_" + s]["head"], up.cross(REF["ball_" + s]["head"] - REF["foot_" + s]["head"]),
                                  T["ball_" + s] - T["foot_" + s], up.cross(T["ball_" + s] - T["foot_" + s]))
    PART["ball_" + s] = PART["foot_" + s]

ROT = {}
report = {}
for n in order:
    b = eb[n]
    if n in PART:
        q0 = PART[n]
        if n in MAIN and MAIN[n] in T:
            nd = T[MAIN[n]] - T[n]
        elif n in TIPS and TIPS[n] in LM:
            nd = LM[TIPS[n]] - T[n]
        else:
            nd = q0 @ REF[n]["y"]
        q = arc(q0 @ REF[n]["y"], nd) @ q0
        L = nd.length if (n in MAIN or n in TIPS) else REF[n]["len"] * k
    elif n in MAIN and MAIN[n] in T:
        rd = REF[MAIN[n]]["head"] - REF[n]["head"]
        nd = T[MAIN[n]] - T[n]
        q = arc(rd, nd)
        L = nd.length
    elif n == "head" and "neck_01" in T:
        # the head turns as the line from the neck to it turned. (Turned onto the head top instead, it went by the
        # reference bone's own axis, which points nowhere anatomical on these imports: 150 degrees off on every body
        # fitted to the accused, harmless through the retargeter, but the game plays clips straight: heads in chests.)
        q = arc(REF["head"]["head"] - REF["neck_01"]["head"], T["head"] - T["neck_01"])
        L = (LM["head_top"] - T[n]).length if "head_top" in LM else REF[n]["len"] * k
    elif n in TIPS and TIPS[n] in LM:
        rd = REF[n]["y"]
        nd = LM[TIPS[n]] - T[n]
        q = arc(rd, nd)
        L = nd.length
    else:
        p = REF[n]["parent"]
        q = ROT.get(p, Quaternion()) if (n.startswith(("upperarm_twist", "lowerarm_twist", "thigh_twist", "calf_twist"))) else Quaternion()
        L = REF[n]["len"] * k
    ROT[n] = q
    y = q @ REF[n]["y"]
    z = q @ REF[n]["z"]
    b.head = T[n]
    b.tail = T[n] + y * max(L, 0.005)
    b.align_roll(z)
    report[n] = round(math.degrees(q.angle), 1)

# ---- hair chains, from the hair itself (the head-and-hair part outside the skull)
bpy.ops.object.mode_set(mode="OBJECT")
me = body.data
bm = bmesh.new()
bm.from_mesh(me)
bm.verts.ensure_lookup_table()
# parts by connectivity, welding seam copies by position
key = {}
for v in bm.verts:
    key.setdefault(tuple(round(c, 6) for c in v.co), []).append(v.index)
parent_of = list(range(len(bm.verts)))


def find(i):
    while parent_of[i] != i:
        parent_of[i] = parent_of[parent_of[i]]
        i = parent_of[i]
    return i


def union(a, b):
    ra, rb = find(a), find(b)
    if ra != rb:
        parent_of[ra] = rb


for ids in key.values():
    for i in ids[1:]:
        union(ids[0], i)
for e in bm.edges:
    union(e.verts[0].index, e.verts[1].index)
groups = {}
for v in bm.verts:
    groups.setdefault(find(v.index), []).append(v.index)
head_top = LM["head_top"]
# the head-and-hair part: the biggest part whose top is the top of the body
hp = max((g for g in groups.values() if max(bm.verts[i].co.z for i in g) > head_top.z - 0.02), key=len)
skull_c = Vector((T["head"].x, T["head"].y, (T["head"].z + head_top.z) / 2 + 0.01))
skull_r = (head_top.z - T["head"].z) / 2 + 0.005
hair = [i for i in hp if (bm.verts[i].co - skull_c).length > skull_r] if NH > 0 else []   # --hair-chains 0: short hair, no chains
hv = [bm.verts[i].co.copy() for i in hair]
low = min(c.z for c in hv) if hv else None
chains = {"back": lambda c: c.y > skull_c.y + 0.03 and abs(c.x - skull_c.x) < 0.09,
          "l": lambda c: c.x > skull_c.x + 0.07 and c.y > skull_c.y - 0.03,     # behind the face plane: the sides
          "r": lambda c: c.x < skull_c.x - 0.07 and c.y > skull_c.y - 0.03}
top_z = skull_c.z - 0.02
CH = {}
for name, sel in (chains.items() if NH > 0 else []):
    pts = [c for c in hv if sel(c)]
    zl = min(c.z for c in pts)
    joints = []
    for i in range(NH + 1):
        z = top_z + (zl + 0.02 - top_z) * i / NH
        band = [c for c in pts if abs(c.z - z) < 0.04] or pts
        cen = sum(band, Vector()) / len(band)
        joints.append(Vector((cen.x, cen.y, z)))
    CH[name] = joints
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="EDIT")
eb = arm.data.edit_bones
for name, js in CH.items():
    par = eb["head"]
    for i in range(NH):
        b = eb.new("hair_%s_%d" % (name, i + 1))
        b.head, b.tail = js[i], js[i + 1]
        b.parent = par
        b.use_connect = i > 0
        b.align_roll(Vector((0, -1, 0)))
        par = b
bpy.ops.object.mode_set(mode="OBJECT")
for n in ("root", "ik_foot_root", "ik_foot_l", "ik_foot_r", "ik_hand_root", "ik_hand_gun", "ik_hand_l", "ik_hand_r"):
    if n in arm.data.bones:
        arm.data.bones[n].use_deform = False
for b in arm.data.bones:
    if b.name.startswith("hair_"):
        b.use_deform = True

# ---- weights: bone heat, then the hair by distance to its chains
bpy.ops.object.select_all(action="DESELECT")
body.select_set(True)
arm.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.parent_set(type="ARMATURE_AUTO")
empty = [v.index for v in me.vertices if not any(g.weight > 0 for g in v.groups)]
hair_set = set(hair)
# seam copies of hair vertices are hair too
for ids in key.values():
    if any(i in hair_set for i in ids):
        hair_set.update(ids)
vg = {g.name: g for g in body.vertex_groups}
for name in CH:
    for i in range(NH):
        n = "hair_%s_%d" % (name, i + 1)
        if n not in vg:
            vg[n] = body.vertex_groups.new(name=n)
segs = [("hair_%s_%d" % (name, i + 1), CH[name][i], CH[name][i + 1]) for name in CH for i in range(NH)]


def seg_d(p, a, b):
    ab = b - a
    t = max(0.0, min(1.0, (p - a).dot(ab) / max(ab.length_squared, 1e-12)))
    return (p - (a + ab * t)).length


for i in hair_set:
    p = me.vertices[i].co
    share = max(0.0, min(1.0, ((p - skull_c).length - skull_r) / 0.04))
    # the face is the head's: in front of the skull's middle and above the jaw nothing goes to the hair
    if p.y < skull_c.y - 0.04 and p.z > T["head"].z - 0.01:
        share = 0.0
    if share <= 0:
        continue
    ds = sorted(((seg_d(p, a, b), n) for n, a, b in segs))[:2]
    # a lock far from every chain (in front of the chest) keeps its heat weights: it rides the body, not a chain
    share *= max(0.0, min(1.0, 1.0 - (ds[0][0] - 0.06) / 0.06))
    if share <= 0:
        continue
    w1 = 1.0 / max(ds[0][0], 0.005) ** 2
    w2 = 1.0 / max(ds[1][0], 0.005) ** 2
    for g in list(me.vertices[i].groups):
        body.vertex_groups[g.group].add([i], g.weight * (1.0 - share), "REPLACE")
    vg[ds[0][1]].add([i], share * w1 / (w1 + w2), "ADD")
    vg[ds[1][1]].add([i], share * w2 / (w1 + w2), "ADD")
# any vertex the heat left empty: its nearest deforming bone
deform = [b for b in arm.data.bones if b.use_deform]
fixed = 0
for i in empty:
    if i in hair_set:
        continue
    p = me.vertices[i].co
    b = min(deform, key=lambda b: seg_d(p, b.head_local, b.tail_local))
    vg.setdefault(b.name, body.vertex_groups.get(b.name) or body.vertex_groups.new(name=b.name)).add([i], 1.0, "REPLACE")
    fixed += 1
# normalise, at most 4 influences
for v in me.vertices:
    gs = sorted(((g.weight, g.group) for g in v.groups if g.weight > 1e-4), reverse=True)
    keep = gs[:4]
    tot = sum(w for w, _ in keep) or 1.0
    for g in list(v.groups):
        body.vertex_groups[g.group].remove([v.index])
    for w, gi in keep:
        body.vertex_groups[gi].add([v.index], w / tot, "REPLACE")

bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
body.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=True, export_yup=True, export_apply=False,
                          export_skins=True, export_def_bones=False, export_animations=False, export_materials="EXPORT")
out = {"turns_deg": report, "hair_vertices": len(hair_set), "heat_empty": len(empty), "empty_fixed": fixed,
       "chains": {k: [list(map(lambda x: round(x, 3), j)) for j in v] for k, v in CH.items()}, "hair_low_z": round(low, 3) if low is not None else None}
json.dump(out, open(os.path.splitext(dst)[0] + "_rig_report.json", "w"), indent=1)
print("RIG wrote %s; hair %d vertices; heat left %d empty (%d given their nearest bone)" % (dst, len(hair_set), len(empty), fixed))
print("RIG chains", json.dumps(out["chains"]))
