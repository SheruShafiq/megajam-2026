"""Even out the front of a fitted body's chest, side-on (Blender, background). Nov 14 (claude-side), after
cast_slim_torso.py (claude-notes, 2d098ab): that pass eases out over the top fifth of the torso, so the band under the
collar (about 1.33-1.47 m on Axon) stayed 1.5-2 cm ahead of the slimmed chest below it: a shelf that reads as a
puffed upper chest from the side. This pass takes the front of every height in the band back to no further forward
than the chest below it (the front at REF_Z), front half only, eased toward the sides and out above the collar.
Positions only: weights, bones and materials are kept.
  blender --background --python cast_chest_profile.py -- <in.glb> <out.glb>
"""
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]
REF_Z = 1.20          # the slimmed chest's front here is the line the band is brought back to
Z_LO, Z_HI = 1.26, 1.49   # the band: eased in from Z_LO to 1.32, full to 1.44, eased out to Z_HI
MARGIN = 0.004        # allowed forward of the reference (a slight swell, not a board)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
W = arm.matrix_world
head = lambda n: W @ arm.data.bones[n].head_local
cl, cr = head("upperarm_l"), head("upperarm_r")
half_width = abs(cl.x - cr.x) * 0.5
# Facing is -Y in the glTF import (the face is at -Y); the centre line is the spine's y.
spine_y = (head("spine_03").y + head("neck_01").y) * 0.5
body = bpy.data.objects["Body"]
mw, inv = body.matrix_world, body.matrix_world.inverted()


def ease(x):
    x = max(0.0, min(1.0, x))
    return x * x * (3 - 2 * x)


def front_at(z0, z1):
    ys = [(mw @ v.co).y for v in body.data.vertices if z0 <= (mw @ v.co).z < z1 and abs((mw @ v.co).x) < 0.10]
    return min(ys)


limit = front_at(REF_Z - 0.03, REF_Z + 0.03) - MARGIN   # most forward allowed (y is negative forward)
fronts = {}
for i in range(int(Z_LO * 100), int(Z_HI * 100) + 1):
    z = i / 100.0
    fronts[i] = front_at(z - 0.01, z + 0.01)
moved = 0
for v in body.data.vertices:
    p = mw @ v.co
    if not (Z_LO <= p.z <= Z_HI) or p.y >= spine_y:
        continue
    k_h = ease((p.z - Z_LO) / 0.06) * ease((Z_HI - p.z) / 0.05)
    k_s = ease((half_width - abs(p.x)) / (0.45 * half_width))
    front = fronts.get(int(round(p.z * 100)))
    if front is None or front >= limit or k_h * k_s <= 0.0:
        continue
    s = (limit - spine_y) / (front - spine_y)     # < 1: scales the front half so the front-most point lands on limit
    s = 1.0 - (1.0 - s) * k_h * k_s
    p2 = Vector((p.x, spine_y + (p.y - spine_y) * s, p.z))
    v.co = inv @ p2
    moved += 1
print("cast_chest_profile: moved", moved, "limit y", round(limit, 3), "spine y", round(spine_y, 3), "half width", round(half_width, 3))
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", export_yup=True, export_skins=True, export_animations=False)
