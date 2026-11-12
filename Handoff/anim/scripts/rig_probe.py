"""Measure a new body mesh and the game skeleton side by side (Blender, background), as JSON.

  blender --background --python Handoff/anim/scripts/rig_probe.py -- <new_body.glb> <rigged_reference.glb> <out.json>

Reports, in Blender metres (Z up): the new mesh's bounds, triangle count and which way its toes point; the reference
armature's joint heads and tails (rest pose, world space) and its mesh bounds. Written during the jam (2026-11-12).
"""
import json
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
new_path, ref_path, out_path = argv[:3]
out = {}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=new_path)
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
co = [o.matrix_world @ v.co for o in meshes for v in o.data.vertices]
lo = Vector([min(c[i] for c in co) for i in range(3)])
hi = Vector([max(c[i] for c in co) for i in range(3)])
low = [c for c in co if c.z < lo.z + 0.04]
out["new"] = {"objects": [(o.name, len(o.data.vertices), sum(len(p.vertices) - 2 for p in o.data.polygons)) for o in meshes],
              "lo": list(lo), "hi": list(hi),
              "feet_low_y_range": [min(c.y for c in low), max(c.y for c in low)] if low else None,
              "feet_low_mean": list(sum(low, Vector()) / len(low)) if low else None,
              "materials": [m.name for o in meshes for m in o.data.materials if m]}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=ref_path)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
rm = [o for o in bpy.context.scene.objects if o.type == "MESH"]
co = [o.matrix_world @ v.co for o in rm for v in o.data.vertices]
out["ref"] = {"lo": [min(c[i] for c in co) for i in range(3)], "hi": [max(c[i] for c in co) for i in range(3)],
              "bones": {b.name: {"head": list(arm.matrix_world @ b.head_local), "tail": list(arm.matrix_world @ b.tail_local),
                                 "parent": b.parent.name if b.parent else None, "roll_z": list((arm.matrix_world.to_3x3() @ b.matrix_local.to_3x3()).col[2])}
                        for b in arm.data.bones}}
json.dump(out, open(out_path, "w"), indent=1)
print("PROBE wrote", out_path)
