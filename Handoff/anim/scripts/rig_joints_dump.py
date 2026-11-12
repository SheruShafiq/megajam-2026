"""Dump a rigged GLB's joint positions (rest pose, world, Blender metres) and its mesh bounds as JSON.

  blender --background --python Handoff/anim/scripts/rig_joints_dump.py -- <rigged.glb> <out.json>

Written during the jam (2026-11-12).
"""
import json
import sys

import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=argv[0])
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
ms = [o for o in bpy.context.scene.objects if o.type == "MESH"]
co = [o.matrix_world @ v.co for o in ms for v in o.data.vertices]
out = {"mesh_lo": [min(c[i] for c in co) for i in range(3)], "mesh_hi": [max(c[i] for c in co) for i in range(3)],
       "joints": {b.name: {"head": list(arm.matrix_world @ b.head_local), "tail": list(arm.matrix_world @ b.tail_local),
                           "parent": b.parent.name if b.parent else None} for b in arm.data.bones}}
json.dump(out, open(argv[1], "w"), indent=1)
print("DUMP", len(out["joints"]), "joints")
