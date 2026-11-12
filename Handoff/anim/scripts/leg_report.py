"""Report how a prepped body's legs are built and weighted (read-only).

  blender --background --python Handoff/anim/scripts/leg_report.py -- <body.glb>

Prints, in height bands below the crotch: faces that bridge the two legs (vertices on both sides of the
centre line), and how much weight vertices there take from bones other than their own leg.
"""
import sys

import bpy
from mathutils import Vector

src = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
bpy.context.view_layer.update()


def head(name):
    return arm.matrix_world @ arm.data.bones[name].head_local


tl, tr = head("thigh_l"), head("thigh_r")
cl, cr = head("calf_l"), head("calf_r")
print("LEG thigh_l %s thigh_r %s calf_l z %.3f" % (tuple(round(c, 3) for c in tl), tuple(round(c, 3) for c in tr), cl.z))
mid_x = (tl.x + tr.x) / 2
crotch = min(tl.z, tr.z)
LEG = ("thigh", "calf", "foot", "ball")
for o in meshes:
    me = o.data
    names = {g.index: g.name for g in o.vertex_groups}
    world = [o.matrix_world @ v.co for v in me.vertices]
    print("LEG mesh %s: %d verts, %d faces" % (o.name, len(me.vertices), len(me.polygons)))
    bands = [(crotch, crotch - 0.10), (crotch - 0.10, crotch - 0.25), (crotch - 0.25, cl.z), (cl.z, 0.0)]
    for top, bottom in bands:
        bridge = 0
        for p in me.polygons:
            zs = [world[i].z for i in p.vertices]
            if not (bottom <= sum(zs) / len(zs) < top):
                continue
            xs = [world[i].x - mid_x for i in p.vertices]
            if min(xs) < -0.003 and max(xs) > 0.003:
                bridge += 1
        n = other = 0
        foreign = 0.0
        by_bone = {}
        for v in me.vertices:
            w = world[v.index]
            if not (bottom <= w.z < top):
                continue
            n += 1
            side = "_l" if w.x - mid_x > 0 else "_r"
            f = 0.0
            for g in v.groups:
                nm = names[g.group]
                if not (nm.startswith(LEG) and nm.endswith(side)):
                    f += g.weight
                    by_bone[nm] = by_bone.get(nm, 0.0) + g.weight
            foreign += f
            if f > 0.05:
                other += 1
        top_bones = sorted(by_bone.items(), key=lambda kv: -kv[1])[:4]
        print("LEG band z %.2f..%.2f: %4d bridging faces; %5d verts, %4d take >5%% from other bones (mean %.2f) %s"
              % (bottom, top, bridge, n, other, foreign / max(n, 1), [(k, round(v / max(n, 1), 2)) for k, v in top_bones]))
    # How wide is the gap between the legs at knee height?
    knee = [w for w in world if abs(w.z - cl.z) < 0.02]
    inner_l = min((w.x - mid_x for w in knee if w.x - mid_x > 0), default=None)
    inner_r = max((w.x - mid_x for w in knee if w.x - mid_x < 0), default=None)
    print("LEG at knee height the mesh comes within %s m (left) and %s m (right) of the centre line" % (
        None if inner_l is None else round(inner_l, 3), None if inner_r is None else round(inner_r, 3)))
