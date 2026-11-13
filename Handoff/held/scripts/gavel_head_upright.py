"""Turn the gavel's head across its handle (the Rodin gavel came with a barrel head in line with the handle: a club,
which can only strike with its side; the human, Nov 13: "the gavel strikes sideways"). The head's vertices (past the
collar) are turned 90 degrees about Blender's Y axis round the head's centre, so the head's axis becomes the model's
up axis (Unreal Z); the handle, surfaces and UVs are untouched.

  blender --background --python Handoff/held/scripts/gavel_head_upright.py -- <in.glb> <out.glb>

Written during the jam (2026-11-13, claude-anim).
"""
import math
import sys

import bpy
from mathutils import Matrix, Vector

src, dst = sys.argv[sys.argv.index("--") + 1:][:2]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
CUT = 0.1545  # metres along the handle: the collar ends here, the head begins (its radius jumps 1.8 -> 3.5 cm)
SEAT = 0.201  # where the turned head's centre goes: its side (radius 5 cm) just takes the collar's end
for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
    print("object", o.name, o.data.name)
    mw, mi = o.matrix_world, o.matrix_world.inverted()
    head = [v for v in o.data.vertices if (mw @ v.co).x > CUT]
    xs = [(mw @ v.co).x for v in head]
    c = Vector(((min(xs) + max(xs)) / 2, 0, 0))
    turn = Matrix.Translation(Vector((SEAT, 0, 0))) @ Matrix.Rotation(math.radians(90), 4, "Y") @ Matrix.Translation(-c)
    for v in head:
        v.co = mi @ (turn @ (mw @ v.co))
    # faces that joined the collar to the head's old back now span the turn as a fin: dropped (the collar's end sits
    # inside the turned head, so nothing opens)
    moved = {v.index for v in head}
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(o.data)
    bm.verts.ensure_lookup_table()
    span = [f for f in bm.faces if 0 < sum(v.index in moved for v in f.verts) < len(f.verts)]
    bmesh.ops.delete(bm, geom=span, context="FACES_ONLY")
    bm.to_mesh(o.data)
    bm.free()
    print("dropped", len(span), "spanning faces")
    o.data.update()
    print("turned", len(head), "of", len(o.data.vertices), "about", tuple(c))
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", export_yup=True)
