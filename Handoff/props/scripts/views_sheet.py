"""Blender, headless: each named GLB seen flat from its four sides and from above, to learn which way it faces.

    blender -b --factory-startup --python views_sheet.py -- <folder> <out_dir> name1 name2 ...

Writes <out_dir>/<name>_<view>.png, views labelled in Unreal axes: ux+ is the face that points along Unreal +X
(Blender +X), uy+ the face along Unreal +Y (Blender -Y), top from above with Unreal +X to the right and Unreal -Y up.
Workbench render with the model's own texture. Written during the jam (2026-11-13).
"""
import math
import os
import sys

import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:]
folder, out_dir, names = args[0], args[1], args[2:]
os.makedirs(out_dir, exist_ok=True)

scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "TEXTURE"
scene.display.render_aa = "8"
scene.world = bpy.data.worlds.new("w")
scene.world.color = (0.20, 0.20, 0.21)
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y = 360, 360
cam_data = bpy.data.cameras.new("cam")
cam_data.type = "ORTHO"
cam = bpy.data.objects.new("cam", cam_data)
scene.collection.objects.link(cam)
scene.camera = cam

# view name -> direction from the model's centre to the camera (Blender axes)
VIEWS = {"ux+": (1, 0, 0), "ux-": (-1, 0, 0), "uy+": (0, -1, 0), "uy-": (0, 1, 0), "top": (0, 0, 1)}

for name in names:
    for obj in [o for o in scene.objects if o.type != "CAMERA"]:
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.ops.import_scene.gltf(filepath=os.path.join(folder, name + ".glb"))
    meshes = [o for o in scene.objects if o.type == "MESH"]
    low = Vector((1e9, 1e9, 1e9))
    high = -low
    for o in meshes:
        for c in o.bound_box:
            w = o.matrix_world @ Vector(c)
            low = Vector(map(min, low, w))
            high = Vector(map(max, high, w))
    mid = (low + high) / 2
    span = max(high - low)
    cam_data.ortho_scale = span * 1.15
    for view, d in VIEWS.items():
        d = Vector(d)
        cam.location = mid + d * span * 3
        if view == "top":
            cam.rotation_euler = (0, 0, 0)          # looking down: Unreal +X right, Unreal -Y up
        else:
            cam.rotation_euler = d.to_track_quat("Z", "Y").to_euler()
        scene.render.filepath = os.path.join(out_dir, "%s_%s.png" % (name, view))
        bpy.ops.render.render(write_still=True)
