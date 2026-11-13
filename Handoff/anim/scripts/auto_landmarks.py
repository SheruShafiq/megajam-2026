"""Landmarks for rig_fit.py from a reduced body and its Meshy auto-rig joints, hands found automatically (Blender, background).

  blender --background --python auto_landmarks.py -- <body_base.glb> <meshy_joints.json> <out.json>

Body joints: Meshy's, used as points. Head top: the highest point of the mesh above the head joint. Toes: 6 cm in
front of the ball. Hands, each on its own (no mirroring): the hand is turned to point straight down from its wrist
(along forearm -> hand), cut every 3 mm across, and each closed loop of the cut followed upward from the tips: a loop
that meets another ends, and its top is where that finger parts from the palm. The five longest are the digits; the
thumb is the one that parts nearest the wrist; the fingers are ordered by their distance from the thumb (index first).
Each knuckle sits a third of the finger's length above where it parts; the two inner joints at 45 % and 75 % of the
way to the tip. Fingers lying together (gloves, a fist) cannot be separated: then it says so and stops, and the hand is
measured by hand (rig_slices.py). Written during the jam (2026-11-13).
"""
import json
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, joints_path, out_path = argv[0], argv[1], argv[2]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
P, T, off = [], [], 0
for o in bpy.context.scene.objects:
    if o.type != "MESH":
        continue
    bm = bmesh.new()
    bm.from_mesh(o.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    P += [tuple(o.matrix_world @ v.co) for v in bm.verts]
    T += [tuple(v.index + off for v in f.verts) for f in bm.faces]
    off += len(bm.verts)
    bm.free()
P, T = np.array(P), np.array(T)
mj = json.load(open(joints_path))["joints"]
J = lambda n: np.array(mj[n]["head"])

L = {"pelvis": J("Hips"), "neck_01": J("neck"), "head": J("Head")}
near_head = P[np.hypot(P[:, 0] - L["head"][0], P[:, 1] - L["head"][1]) < 0.12]
L["head_top"] = np.array([L["head"][0], L["head"][1], near_head[:, 2].max() - 0.01])
for ours, theirs in (("clavicle", "Shoulder"), ("upperarm", "Arm"), ("lowerarm", "ForeArm"), ("hand", "Hand"),
                     ("thigh", "UpLeg"), ("calf", "Leg"), ("foot", "Foot"), ("ball", "ToeBase")):
    L[ours + "_l"], L[ours + "_r"] = J("Left" + theirs), J("Right" + theirs)
for s in "lr":
    L["toe_" + s] = L["ball_" + s] + np.array([0.0, -0.06, 0.0])
    L["toe_" + s][2] = 0.02


def loops_at(Q, Tq, z):
    zz = Q[Tq][:, :, 2]
    cut = (zz.min(1) < z) & (zz.max(1) >= z)
    parent, pos = {}, {}

    def find(k):
        while parent[k] != k:
            parent[k] = parent[parent[k]]
            k = parent[k]
        return k
    for tri in Tq[cut]:
        ks = []
        for a, b in ((tri[0], tri[1]), (tri[1], tri[2]), (tri[2], tri[0])):
            za, zb = Q[a][2], Q[b][2]
            if (za < z) != (zb < z):
                k = (min(a, b), max(a, b))
                if k not in pos:
                    t = (z - za) / (zb - za)
                    pos[k] = Q[a][:2] + (Q[b][:2] - Q[a][:2]) * t
                    parent[k] = k
                ks.append(k)
        if len(ks) == 2:
            ra, rb = find(ks[0]), find(ks[1])
            if ra != rb:
                parent[ra] = rb
    groups = {}
    for k in pos:
        groups.setdefault(find(k), []).append(pos[k])
    return [np.array(g) for g in groups.values() if len(g) >= 4]


report = {}
for s, side in (("l", "Left"), ("r", "Right")):
    w, e = J(side + "Hand"), J(side + "ForeArm")
    d = (w - e) / np.linalg.norm(w - e)
    # the hand's own direction: a bent wrist turns it off the forearm's (an elderly man's hanging palm-forward hand cut
    # across the forearm showed four digits side-on). Wrist to the middle of the hand's farthest points.
    rel = P - w
    along = rel @ d
    radial = np.linalg.norm(rel - np.outer(along, d), axis=1)
    hand = rel[(along > 0.01) & (along < 0.25) & (radial < 0.12)]
    if len(hand) > 50:
        dist = np.linalg.norm(hand, axis=1)
        far = hand[dist > np.percentile(dist, 95)]
        d2 = far.mean(0) / np.linalg.norm(far.mean(0))
        report[s + "_bend_deg"] = round(float(np.degrees(np.arccos(np.clip(d2 @ d, -1, 1)))), 1)
        d = d2
    # a frame with d as -Z
    zax = -d
    xax = np.cross([0.0, 1.0, 0.0], zax)
    if np.linalg.norm(xax) < 1e-3:
        xax = np.cross([1.0, 0.0, 0.0], zax)
    xax /= np.linalg.norm(xax)
    yax = np.cross(zax, xax)
    R = np.array([xax, yax, zax])                       # rows: local axes in world
    Q = (P - w) @ R.T
    rad = np.hypot(Q[:, 0], Q[:, 1])
    keepv = (rad < 0.11) & (Q[:, 2] < 0.03) & (Q[:, 2] > -0.30)
    Tq = T[keepv[T].all(1)]
    tracks, active = [], []
    zs = np.arange(-0.30, 0.0, 0.003)
    for z in zs:                                          # from below the fingertips up to the wrist
        loops = [q for q in loops_at(Q, Tq, z) if np.hypot(*q.mean(0)) < 0.09]
        boxes = [(q[:, 0].min() - 0.003, q[:, 0].max() + 0.003, q[:, 1].min() - 0.003, q[:, 1].max() + 0.003) for q in loops]
        new_active = []
        used = set()
        for q, (x0, x1, y0, y1) in zip(loops, boxes):
            inside = [t for t in active if x0 <= t["c"][-1][0] <= x1 and y0 <= t["c"][-1][1] <= y1]
            if len(inside) == 1 and id(inside[0]) not in used:
                t = inside[0]
                used.add(id(t))
                t["c"].append(q.mean(0))
                t["z"].append(z)
                new_active.append(t)
            else:
                for t in inside:                          # tracks meeting here end: they part from the palm here
                    used.add(id(t))
                t = {"c": [q.mean(0)], "z": [z], "merged": len(inside) > 1}
                tracks.append(t)
                new_active.append(t)
        active = new_active
    digits = [t for t in tracks if not t.get("merged") and t["z"][-1] < -0.01 and (t["z"][-1] - t["z"][0]) > 0.006]
    digits.sort(key=lambda t: t["z"][-1] - t["z"][0], reverse=True)
    digits = digits[:5]
    report[s] = [(round(t["z"][0], 3), round(t["z"][-1], 3)) for t in digits]
    if len(digits) < 5:
        print("AUTO-LM FAIL hand %s: %d separate digits (%s); measure it by hand" % (s, len(digits), report[s]))
        sys.exit(2)
    thumb = max(digits, key=lambda t: t["z"][-1])
    fingers = [t for t in digits if t is not thumb]
    part = lambda t: np.array([t["c"][-1][0], t["c"][-1][1], t["z"][-1]])
    tip = lambda t: np.array([t["c"][0][0], t["c"][0][1], t["z"][0] - 0.004])
    tp = part(thumb)
    fingers.sort(key=lambda t: np.hypot(*(part(t)[:2] - tp[:2])))
    back = lambda v: (w + R.T @ v).tolist()
    # fingers lying together part late (an old man's, 2 cm from the tips): a knuckle is never further from the wrist
    # than about half the hand's length (wrist to the farthest tip)
    lowest = min(tip(t)[2] for t in fingers)
    for name, t in zip(("index", "middle", "ring", "pinky"), fingers):
        p, q = part(t), tip(t)
        length = p[2] - q[2]
        mcp = p + np.array([0.0, 0.0, max(0.02, length / 3)])
        mcp[2] = max(mcp[2], 0.52 * lowest)
        mcp[:2] = p[:2] * 0.9
        L[name + "_01_" + s] = back(mcp)
        L[name + "_02_" + s] = back(mcp + (q - mcp) * 0.45)
        L[name + "_03_" + s] = back(mcp + (q - mcp) * 0.75)
        L[name + "_tip_" + s] = back(q)
    p, q = tp, tip(thumb)
    base = np.array([p[0] * 0.5, p[1] * 0.5, p[2] * 0.4])
    L["thumb_01_" + s] = back(base + (p - base) * 0.3)
    L["thumb_02_" + s] = back(p)
    L["thumb_03_" + s] = back(p + (q - p) * 0.5)
    L["thumb_tip_" + s] = back(q)
out = {k: (v.tolist() if isinstance(v, np.ndarray) else v) for k, v in L.items()}
json.dump({"joints": out, "auto_hands": report}, open(out_path, "w"), indent=1)
print("AUTO-LM wrote %s: %d joints; digits (tip z, parting z) in the hand frame %s" % (out_path, len(out), report))
