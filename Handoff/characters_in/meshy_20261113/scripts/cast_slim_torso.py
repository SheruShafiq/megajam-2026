"""Take depth out of a fitted body's torso, front to back (Blender, background): his note 4 (Nov 14), Axon's chest
"puffed up from the side". Vertices of the torso between the waist and the shoulders, inside the chest's width (arms
left alone), are drawn toward the spine's line along the body's facing by up to SQUEEZE, eased off toward the waist,
the shoulders and the sides. Positions only: weights, bones and materials are kept, so the game imports it as before.
  blender --background --python cast_slim_torso.py -- <in.glb> <out.glb> [squeeze 0.15]
Written during the jam (2026-11-14, claude-notes), exported as cast_match_rest.py exports.
"""
import sys
import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]
SQUEEZE = float(argv[2]) if len(argv) > 2 else 0.15

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
W = arm.matrix_world


def head(name):
    return W @ arm.data.bones[name].head_local


pelvis, spine1, spine3, neck = head("pelvis"), head("spine_01"), head("spine_03"), head("neck_01")
cl, cr = head("upperarm_l"), head("upperarm_r")   # the shoulder joints (the clavicles start at the breastbone)
forward = ((head("ball_l") + head("ball_r")) * 0.5 - (head("foot_l") + head("foot_r")) * 0.5)
forward.z = 0.0
forward.normalize()
side = Vector((-forward.y, forward.x, 0.0))
z_lo, z_hi = pelvis.z - 0.12, neck.z - 0.02     # just above the hips to the base of the neck (the bulge he saw is the belly too)
half_width = abs((cl - cr).dot(side)) * 0.5   # within the shoulders: he stands in a T, the arms are outside it


def spine_at(z):
    # the spine's line, by height, through pelvis, spine_01, spine_03 and the neck
    pts = [pelvis, spine1, spine3, neck]
    for a, b in zip(pts, pts[1:]):
        if a.z <= z <= b.z:
            t = (z - a.z) / max(b.z - a.z, 1e-6)
            return a.lerp(b, t)
    return pts[0] if z < pts[0].z else pts[-1]


def ease(x):
    x = max(0.0, min(1.0, x))
    return x * x * (3 - 2 * x)


moved = 0
for ob in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
    mw = ob.matrix_world
    inv = mw.inverted()
    for v in ob.data.vertices:
        p = mw @ v.co
        if not (z_lo <= p.z <= z_hi):
            continue
        centre = spine_at(p.z)
        across = abs((p - centre).dot(side))
        if across > half_width:
            continue
        # strength: full through the chest, easing out over the lowest and highest fifth and toward the sides
        span = z_hi - z_lo
        k_h = ease((p.z - z_lo) / (0.2 * span)) * ease((z_hi - p.z) / (0.2 * span))
        k_s = ease((half_width - across) / (0.35 * half_width))
        k = SQUEEZE * k_h * k_s
        if k <= 0.0:
            continue
        depth = (p - centre).dot(forward)
        p2 = p - forward * depth * k
        v.co = inv @ p2
        moved += 1
print("cast_slim_torso: moved", moved, "vertices, squeeze", SQUEEZE, "forward", tuple(round(c, 3) for c in forward), "half width", round(half_width, 3), "z", round(z_lo, 3), round(z_hi, 3), "meshes", [(o.name, len(o.data.vertices)) for o in bpy.context.scene.objects if o.type == "MESH"])
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", export_yup=True, export_skins=True, export_animations=False)
