"""Pose a fitted body's hands with the game's own finger rotations and measure every joint against the hand's anatomy,
then photograph the hands close (Blender, background).

  blender --background --python cast_hand_check.py -- <fitted.glb> <landmarks.json> <out_dir>
          <pose_name>=<source>[,<source>...] ...
  source: curl:<grip_curls body>:<pose>   (Handoff/held/grip_curls.json, absolute local rotations, as a clip sets them)
          rest:<AsCharged/Poses/X_skeleton.json>  (that skeleton's own rest rotations for the finger bones)

Why absolute: a body that shares a skeleton plays every clip's local rotations as they are, so the bones point where
the clip's body's bones point, and the mesh deforms from its own bind pose to there. The measure is anatomical, not of
the bones: each finger segment gets a frame from the landmarks (along the segment; across the knuckle line; toward the
palm), carried by its bone. Each joint is the child frame seen from the parent frame: flexion (toward the palm +),
sideways (toward the thumb side +), twist about the segment. Limits are a living hand's, loose. Engine rotations map
to glTF as (x, z, y, -w); glTF to Blender as (x, -z, y). Written during the jam (2026-11-13, claude-cast).
"""
import json
import math
import os
import struct
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
PALM_SIDE = argv[argv.index("--palm") + 1] if "--palm" in argv else "down"   # down | up: where the palms face at rest
NOSHOT = "--no-shots" in argv
BODYSHOTS = "--body-shots" in argv
argv = [a for a in argv if a != "--body-shots"]
TURN = int(argv[argv.index("--turntable") + 1]) if "--turntable" in argv else 0
if TURN:
    i = argv.index("--turntable")
    argv = argv[:i] + argv[i + 2:]
EMIT = None
if "--emit" in argv:
    i = argv.index("--emit")
    EMIT = argv[i + 1:i + 4]
    argv = argv[:i] + argv[i + 4:]
argv = [a for i, a in enumerate(argv) if a not in ("--palm", "--no-shots") and (i == 0 or argv[i - 1] != "--palm")]
SRC, LMP, OUT = argv[0], argv[1], os.path.abspath(argv[2])
POSES = [a.split("=", 1) for a in argv[3:]]
REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", ".."))
os.makedirs(OUT, exist_ok=True)
FING = ("index", "middle", "ring", "pinky")


def qmat(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


# ---- the glTF skeleton (node locals, hierarchy) -----------------------------------------------------------------
if SRC.endswith(".json"):     # an engine skeleton dump (AsCharged/Poses/X_skeleton.json): measure only, no pictures
    SK = json.load(open(SRC))["bones"]
    idx = {b["name"]: i for i, b in enumerate(SK)}
    G = {"nodes": [], "skins": [{"joints": list(range(len(SK)))}]}
    for b in SK:
        x, y, z, w = b["rot"]
        px, py, pz = b["pos"]
        G["nodes"].append({"name": b["name"], "rotation": [x, z, y, -w], "translation": [px / 100, pz / 100, py / 100],
                           "children": [idx[c["name"]] for c in SK if c["parent"] == b["name"]]})
    NOSHOT = True
else:
    raw = open(SRC, "rb").read()
    G = json.loads(raw[20:20 + struct.unpack("<I", raw[12:16])[0]])
joints = G["skins"][0]["joints"]
names = [G["nodes"][j]["name"] for j in joints]
parent = {}
for i, n in enumerate(G["nodes"]):
    for c in n.get("children", []):
        parent[c] = i
LOC = {}
for j in joints:
    n = G["nodes"][j]
    LOC[n["name"]] = (qmat(n.get("rotation", [0, 0, 0, 1])), np.array(n.get("translation", [0, 0, 0]), float))
PAR = {G["nodes"][j]["name"]: (G["nodes"][parent[j]]["name"] if parent.get(j) in joints else None) for j in joints}
# the armature node's own world (if the skeleton root has a non-joint parent)
root_world = np.eye(4)
r = joints[0]
while r in parent:
    r = parent[r]
    n = G["nodes"][r]
    m = np.eye(4)
    m[:3, :3] = qmat(n.get("rotation", [0, 0, 0, 1])) * np.array(n.get("scale", [1, 1, 1]))
    m[:3, 3] = n.get("translation", [0, 0, 0])
    root_world = m @ root_world


def fk(over):
    out = {}
    def g(n):
        if n in out:
            return out[n]
        R, t = LOC[n]
        R = over.get(n, R)
        m = np.eye(4)
        m[:3, :3], m[:3, 3] = R, t
        p = PAR[n]
        out[n] = (g(p) if p else root_world) @ m
        return out[n]
    for n in names:
        g(n)
    return out


REST = fk({})


def pose_source(spec):
    kind, rest = spec.split(":", 1)
    if kind in ("curl", "file"):
        path = os.path.join(REPO, "Handoff", "held", "grip_curls.json")
        if kind == "file":
            path, rest = rest.rsplit(":", 2)[0], ":".join(rest.rsplit(":", 2)[1:])
        body, pose = rest.split(":")
        d = json.load(open(path))["poses"][body][pose]
        return {b: v["rot"] for b, v in d.items()}
    sk = json.load(open(os.path.join(REPO, rest)))["bones"]
    if kind == "all":       # every bone at that skeleton's rest rotation: what a clip keyed on it does to this body
        return {b["name"]: b["rot"] for b in sk if b["name"] != "root" and not b["name"].startswith("ik_")}
    return {b["name"]: b["rot"] for b in sk if any(b["name"].startswith(f) for f in FING + ("thumb",))}


def ue_to_gl(q):
    x, y, z, w = q
    return qmat([x, z, y, -w])


# ---- anatomical frames from the landmarks (Blender metres -> glTF) -------------------------------------------------
if LMP == "bones":       # no landmarks: the skeleton's own joints (tips one last segment on)
    LM = {n: REST[n][:3, 3].copy() for n in names}
    for n in names:
        if n.endswith(("_03_l", "_03_r")):
            LM[n.replace("_03_", "_tip_")] = 2 * LM[n] - LM[n.replace("_03_", "_02_")]
else:
    LM = {k: np.array([v[0], v[2], -v[1]]) for k, v in json.load(open(LMP))["joints"].items()}
nz = lambda v: v / np.linalg.norm(v)
def palm_dir(s):    # glTF: -y is Blender -z (down); x is the body's left
    return {"down": np.array([0, -1.0, 0]), "up": np.array([0, 1.0, 0]),
            "in": np.array([-1.0 if s == "l" else 1.0, 0, 0])}[PALM_SIDE]


def frames(s):
    k = LM["index_01_" + s] - LM["pinky_01_" + s]
    segs = {"meta_" + f: ("hand_" + s, LM["hand_" + s], LM[f + "_01_" + s]) for f in FING}
    segs["fore"] = ("lowerarm_" + s, LM["lowerarm_" + s], LM["hand_" + s])
    segs["palm"] = ("hand_" + s, LM["hand_" + s], LM["middle_01_" + s])
    for f in FING + ("thumb",):
        seq = [f + "_01", f + "_02", f + "_03", f + "_tip"]
        for a, b in zip(seq, seq[1:]):
            segs[a] = (a + "_" + s, LM[a + "_" + s], LM[b + "_" + s])
    F = {}
    a0 = nz(LM["middle_01_" + s] - LM["hand_" + s])
    sign = 1.0 if np.dot(np.cross(a0, nz(k - np.dot(k, a0) * a0)), palm_dir(s)) > 0 else -1.0
    for name, (bone, p, q) in segs.items():
        a = nz(q - p)
        l = nz(k - np.dot(k, a) * a)            # across the knuckles, toward the index (thumb) side
        n = sign * np.cross(a, l)               # toward the palm
        F[name] = (bone, np.stack([a, l, n], 1))
    return F


def angles(Fp, Fc):
    R = Fp.T @ Fc
    c = R[:, 0]
    flex = math.degrees(math.atan2(c[2], c[0]))
    side = math.degrees(math.asin(max(-1, min(1, c[1]))))
    # twist: what is left after the swing that takes x onto c
    x = np.array([1.0, 0, 0])
    ax = np.cross(x, c)
    s = np.linalg.norm(ax)
    if s < 1e-9:
        S = np.eye(3)
    else:
        ax /= s
        ang = math.atan2(s, np.dot(x, c))
        K = np.array([[0, -ax[2], ax[1]], [ax[2], 0, -ax[0]], [-ax[1], ax[0], 0]])
        S = np.eye(3) + math.sin(ang) * K + (1 - math.cos(ang)) * K @ K
    T = S.T @ R
    twist = math.degrees(math.atan2(T[2, 1], T[1, 1]))
    return flex, side, twist


LIM = {"MCP": ((-25, 95), 25, 15), "PIP": ((-5, 115), 12, 12), "DIP": ((-10, 90), 12, 12),
       "THUMB": ((-35, 95), 45, 40), "WRIST": ((-75, 80), 35, 25)}
JOINTS = [("WRIST", "fore", "palm")]
for f in FING:
    JOINTS += [("MCP", "meta_" + f, f + "_01"), ("PIP", f + "_01", f + "_02"), ("DIP", f + "_02", f + "_03")]
JOINTS += [("THUMB", "palm", "thumb_01"), ("THUMB", "thumb_01", "thumb_02"), ("THUMB", "thumb_02", "thumb_03")]


def measure(P, s):
    F = frames(s)
    res = []
    for kind, a, b in JOINTS:
        (ba, Fa), (bb, Fb) = F[a], F[b]
        Ra = P[ba][:3, :3] @ REST[ba][:3, :3].T @ Fa
        Rb = P[bb][:3, :3] @ REST[bb][:3, :3].T @ Fb
        fl, sd, tw = angles(Ra, Rb)
        (lo, hi), sl, tl = LIM[kind]
        bad = []
        if not lo <= fl <= hi:
            bad.append("flex")
        if abs(sd) > sl:
            bad.append("sideways")
        if abs(tw) > tl:
            bad.append("twist")
        res.append({"a": a, "b": b, "R": (Ra.T @ Rb).tolist(), "joint": b.replace("_01", " knuckle").replace("_02", " middle").replace("_03", " end") if kind != "WRIST" else "wrist",
                    "kind": kind, "flex": round(fl, 1), "side": round(sd, 1), "twist": round(tw, 1), "bad": bad})
    return res


report = {}
POSED = {}
for pname, specs in POSES:
    rot = {}
    for spec in specs.split(","):
        if spec != "none":
            rot.update(pose_source(spec))
    over = {b: ue_to_gl(q) for b, q in rot.items() if b in LOC}
    P = fk(over)
    POSED[pname] = P
    report[pname] = {}
    for s in ("l", "r"):
        if any(b.endswith("_" + s) for b in over) or pname == "bind":
            report[pname][s] = measure(P, s)
            # the fist's centre in the hand bone's own space, engine cm (ue_fist_centre.py's definition), and the grip
            # point by the rule used for every body so far: x+0.2, y-1.9, z*0.685
            Hi = np.linalg.inv(P["hand_" + s])
            loc = lambda b: (Hi @ P[b][:, 3])[:3]
            cs = [0.35 * (loc("%s_01_%s" % (f, s)) + loc("%s_03_%s" % (f, s))) + 0.3 * loc("%s_02_%s" % (f, s)) for f in FING]
            c = np.mean(cs, 0) * 100
            c = [c[0], c[2], c[1]]
            report[pname][s + "_fist_centre_cm"] = [round(float(v), 2) for v in c]
            report[pname][s + "_grip_location_cm"] = [round(float(c[0] + 0.2), 2), round(float(c[1] - 1.9), 2), round(float(c[2] * 0.685), 2)]
json.dump(report, open(os.path.join(OUT, "hand_angles.json"), "w"), indent=1)
for pname, sides in report.items():
    for s, rows in sides.items():
        if s not in ("l", "r"):
            print("GRIP %-10s %s %s" % (pname, s, rows))
            continue
        bad = [r for r in rows if r["bad"]]
        worst = max(rows, key=lambda r: max(abs(r["side"]), abs(r["twist"])))
        print("CHECK %-10s %s  out of range: %d  %s  | max sideways/twist at %s: %s/%s" % (
            pname, s, len(bad), "; ".join("%s %s (%s)" % (r["joint"], ",".join(r["bad"]), (r["flex"], r["side"], r["twist"])) for r in bad),
            worst["joint"], worst["side"], worst["twist"]))

# ---- --emit: this body's own curls, rebuilt from a donor's measured joints -----------------------------------------
# usage: ... --emit <out.json> <body name> <donor hand_angles.json>   (every pose and side the donor file has)
def rot_axis(axis, deg):
    a = np.radians(deg)
    x, y, z = axis
    K = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]])
    return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K


def gl_to_ue(R):
    m = R
    w = math.sqrt(max(0, 1 + m[0, 0] + m[1, 1] + m[2, 2])) / 2
    x = math.copysign(math.sqrt(max(0, 1 + m[0, 0] - m[1, 1] - m[2, 2])) / 2, m[2, 1] - m[1, 2])
    y = math.copysign(math.sqrt(max(0, 1 - m[0, 0] + m[1, 1] - m[2, 2])) / 2, m[0, 2] - m[2, 0])
    z = math.copysign(math.sqrt(max(0, 1 - m[0, 0] - m[1, 1] + m[2, 2])) / 2, m[1, 0] - m[0, 1])
    return [x, z, y, -w]


SIDE_CAP = {"MCP": 15, "PIP": 6, "DIP": 6}
# thumb (flex toward the palm, sideways toward the index +) at its base, knuckle and end joint, per kind of hold
THUMB = {"grip": [(30, -15), (35, -10), (35, -10)], "rest": [(12, -5), (5, -12), (5, -15)],
         "pinch": [(30, -10), (10, -20), (5, -15)]}
if EMIT:
    out_path, body_name, donor = EMIT
    D = json.load(open(donor))
    res = {}
    for pose, sides in D.items():
        for s, rows in sides.items():
            if pose == "bind" or s not in ("l", "r"):
                continue
            F = frames(s)
            Fpost = {}
            Bglob = {}
            for r in rows:
                if r["kind"] == "WRIST":
                    continue
                a, b = r["a"], r["b"]
                pa = Fpost.get(a, F[a][1])                          # parent segment, posed (hand: at rest)
                if r["kind"] == "THUMB":
                    # the thumb by anatomy too: its base swings toward the palm (flex) and across it (toward the little
                    # finger: sideways -); its two joints fold toward the fingers (sideways -), the nail facing out
                    kind = "rest" if pose.startswith("Rest") else "pinch" if pose.startswith("Paper") else "grip"
                    fl, sd = THUMB[kind][["palm", "thumb_01", "thumb_02"].index(a)]
                    Rrel = rot_axis((0, 0, 1), sd) @ rot_axis((0, -1, 0), fl)
                else:
                    sd = max(-SIDE_CAP[r["kind"]], min(SIDE_CAP[r["kind"]], r["side"]))
                    Rrel = rot_axis((0, -1, 0), r["flex"]) @ rot_axis((0, 0, 1), sd)
                Fpost[b] = pa @ Rrel
                bone = F[b][0]
                Bglob[bone] = Fpost[b] @ F[b][1].T @ REST[bone][:3, :3]
            curl = {}
            for bone, Bg in Bglob.items():
                par = PAR[bone]
                Pg = Bglob.get(par, REST[par][:3, :3])
                loc = Pg.T @ Bg
                t = LOC[bone][1] * 100
                curl[bone] = {"rot": gl_to_ue(loc), "pos": [t[0], t[2], t[1]]}
            res[pose if pose[-2:] in ("_R", "_L") else pose + "_" + s.upper()] = curl
    old = json.load(open(out_path)) if os.path.exists(out_path) else {"poses": {}}
    old.setdefault("poses", {})[body_name] = res
    old["about"] = ("Finger curls for the new cast, rebuilt per body by anatomy from a donor's measured grip "
                    "(cast_hand_check.py --emit): same flexion per joint, spread capped, no finger twist; the thumb from "
                    "anatomical bends set per kind of hold. Same format as Handoff/held/grip_curls.json (engine local rotations, cm).")
    json.dump(old, open(out_path, "w"), indent=1)
    print("EMIT", body_name, sorted(res))
    sys.exit(0)

# ---- photographs: the body posed in Blender with the same matrices ------------------------------------------------
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
C = np.array([[1, 0, 0, 0], [0, 0, -1, 0], [0, 1, 0, 0], [0, 0, 0, 1.0]])   # glTF -> Blender
Ci = np.linalg.inv(C)
AW = np.array(arm.matrix_world)
K = {b.name: np.linalg.inv(C @ REST[b.name] @ Ci) @ (AW @ np.array(b.matrix_local)) for b in arm.data.bones if b.name in REST}
sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"
sh = sc.display.shading
sh.light, sh.color_type, sh.show_cavity = "STUDIO", "TEXTURE", True
sh.show_specular_highlight = True
sc.render.resolution_x = sc.render.resolution_y = 700
sc.world = bpy.data.worlds.new("w")
sc.world.color = (0.62, 0.64, 0.68)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.lens = 60
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="POSE")
order = [b.name for b in arm.data.bones]                     # parents come before children
shots = []
for pname, P in ({} if NOSHOT else POSED).items():
    for b in order:
        if b not in K:
            continue
        pb = arm.pose.bones[b]
        pb.matrix = Matrix((np.linalg.inv(AW) @ (C @ P[b] @ Ci) @ K[b]).tolist())
        bpy.context.view_layer.update()
    if BODYSHOTS:
        for view, d, at, hw in (("body_front", (0, -1, 0.1), (0, 0, 0.9), 1.0), ("body_side", (1, 0, 0.1), (0, 0, 0.9), 1.0),
                                ("belly", (0.3, -1, 0.1), (0, 0, 1.05), 0.3), ("feet", (0.5, -1, 0.4), (0, -0.05, 0.08), 0.3)):
            d = Vector(d).normalized()
            cam.data.type = "ORTHO"
            cam.data.ortho_scale = 2 * hw
            cam.location = Vector(at) + d * 4
            cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
            sc.render.filepath = os.path.join(OUT, "%s_%s.png" % (pname, view))
            bpy.ops.render.render(write_still=True)
        for i in range(TURN):         # a turntable, 1.6 m out, at chest height, for a video of the whole body
            a = 2 * math.pi * i / TURN
            d = Vector((math.sin(a), -math.cos(a), 0.12)).normalized()
            cam.data.type = "PERSP"
            cam.data.lens = 50
            cam.location = Vector((0, 0, 0.95)) + d * 3.4
            cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
            sc.render.filepath = os.path.join(OUT, "%s_turn_%03d.png" % (pname, i))
            bpy.ops.render.render(write_still=True)
        cam.data.type = "PERSP"
    for s in [k for k in report[pname] if k in ("l", "r")]:
        h = Vector((C @ P["hand_" + s] @ np.array([0, 0, 0, 1.0]))[:3])
        m = Vector((C @ P["middle_02_" + s] @ np.array([0, 0, 0, 1.0]))[:3])
        c = h.lerp(m, 0.6)
        for view, d in (("back", (0, 0, 1)), ("palm", (0, 0, -1)), ("front", (0, -1, 0.25)), ("thumbside", (0.35 if s == "l" else -0.35, -1, -0.5))):
            d = Vector(d).normalized()
            cam.location = c + d * 0.45
            cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
            f = os.path.join(OUT, "%s_%s_%s.png" % (pname, s, view))
            sc.render.filepath = f
            bpy.ops.render.render(write_still=True)
            shots.append(f)
    for pb in arm.pose.bones:
        pb.matrix_basis = Matrix()
print("SHOTS", len(shots), OUT)
