"""Blender, headless: one three-quarter picture of every GLB in a folder, as painted, and their real sizes.

    blender -b --factory-startup --python props_sheet.py -- <folder> <out_dir>
"""
import glob
import json
import math
import os
import sys

import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:]
folder, out_dir = args[0], args[1]
os.makedirs(out_dir, exist_ok=True)

scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "TEXTURE"
scene.display.render_aa = "8"
scene.world = bpy.data.worlds.new("w")
scene.world.color = (0.20, 0.20, 0.21)
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y = 420, 420
cam_data = bpy.data.cameras.new("cam")
cam_data.type = "ORTHO"
cam = bpy.data.objects.new("cam", cam_data)
scene.collection.objects.link(cam)
scene.camera = cam

report = {}
for path in sorted(glob.glob(os.path.join(folder, "*.glb"))):
    name = os.path.splitext(os.path.basename(path))[0]
    for obj in [o for o in scene.objects if o.type != "CAMERA"]:
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [o for o in scene.objects if o.type == "MESH"]
    low = Vector((1e9, 1e9, 1e9))
    high = Vector((-1e9, -1e9, -1e9))
    tris = 0
    for obj in meshes:
        tris += sum(len(p.vertices) - 2 for p in obj.data.polygons)
        for corner in obj.bound_box:
            w = obj.matrix_world @ Vector(corner)
            low = Vector((min(low.x, w.x), min(low.y, w.y), min(low.z, w.z)))
            high = Vector((max(high.x, w.x), max(high.y, w.y), max(high.z, w.z)))
    size = high - low
    centre = (low + high) * 0.5
    report[name] = {"size": [round(v, 3) for v in size], "tris": tris}
    yaw, pitch = math.radians(35.0), math.radians(22.0)
    direction = Vector((math.sin(yaw) * math.cos(pitch), -math.cos(yaw) * math.cos(pitch), math.sin(pitch)))
    cam.location = centre + direction * 10.0
    cam.rotation_euler = (math.radians(90.0) - pitch, 0.0, yaw)
    cam_data.ortho_scale = max(size.x, size.y, size.z) * 1.45
    scene.render.filepath = os.path.join(out_dir, name + ".png")
    bpy.ops.render.render(write_still=True)
json.dump(report, open(os.path.join(out_dir, "sizes.json"), "w"), indent=1)
print("SHEET done", len(report))
