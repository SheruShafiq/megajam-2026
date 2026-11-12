"""Close-up renders of a GLB (Blender, background, Workbench with the model's texture).

  blender --background --python glb_closeup.py -- <in.glb> <out_dir> name:x,y,z:dx,dy,dz:half_width [name:... ...]

Each shot looks at point (x, y, z) in metres (Blender axes, model as exported: -Y is the front) from direction
(dx, dy, dz), orthographic, half_width metres either side. Written during the jam (2026-11-13) to judge cloth up close.
"""
import os
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = os.path.abspath(argv[0]), os.path.abspath(argv[1])
os.makedirs(out, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"
sc.display.shading.light = "STUDIO"
sc.display.shading.color_type = "TEXTURE"
sc.render.resolution_x = sc.render.resolution_y = 900
sc.render.film_transparent = False
sc.world = bpy.data.worlds.new("w")
sc.world.color = (0.75, 0.75, 0.78)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type = "ORTHO"
for spec in argv[2:]:
    name, p, d, hw = spec.split(":")
    p = Vector([float(v) for v in p.split(",")])
    d = Vector([float(v) for v in d.split(",")]).normalized()
    cam.location = p + d * 4.0
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    cam.data.ortho_scale = 2 * float(hw)
    cam.data.clip_end = 20
    sc.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)
    print("SHOT", sc.render.filepath)
