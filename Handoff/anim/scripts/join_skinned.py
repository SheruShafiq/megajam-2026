"""Join every skinned mesh of a rigged GLB (a body and its clothes) into one mesh, one material slot per part, and
export it again (Blender, background). Unreal then imports one skeletal mesh, not one per garment.

  blender --background --python Handoff/anim/scripts/join_skinned.py -- <in.glb> <out.glb> [--name Body]

Vertex groups merge by name, so every part keeps its skin weights. Written during the jam (2026-11-13).
"""
import os
import sys

import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], os.path.abspath(argv[1])
name = argv[argv.index("--name") + 1] if "--name" in argv else "Body"
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
ms = [o for o in bpy.context.scene.objects if o.type == "MESH" and o.find_armature() == arm]
body = next((o for o in ms if o.name.lower().startswith("body")), ms[0])
bpy.ops.object.select_all(action="DESELECT")
for o in ms:
    o.select_set(True)
bpy.context.view_layer.objects.active = body
if len(ms) > 1:
    bpy.ops.object.join()
body.name = body.data.name = name
bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
body.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=True, export_yup=True, export_apply=False,
                          export_skins=True, export_def_bones=False, export_animations=False, export_materials="EXPORT")
print("JOIN wrote %s: %d parts, %d material slots" % (dst, len(ms), len(body.data.materials)))
