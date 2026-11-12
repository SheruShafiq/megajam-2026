"""Photograph a GLB/FBX from a few sides so an agent can judge a generated model before paying to rig it.

  blender --background --python tools/blender/look_glb.py -- <model> <out_dir> [--views front,side,back,threeq] [--size 640]

Writes <out_dir>/<view>.png and prints the model's size, face count and bone names (if any).
Written during the jam (2026-11-12). A viewing tool: it changes nothing in the model.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
model, out_dir = argv[0], argv[1]
views = "front,side,back,threeq"
size = 640
if "--views" in argv:
    views = argv[argv.index("--views") + 1]
if "--size" in argv:
    size = int(argv[argv.index("--size") + 1])

bpy.ops.wm.read_factory_settings(use_empty=True)
ext = os.path.splitext(model)[1].lower()
if ext in (".glb", ".gltf"):
    bpy.ops.import_scene.gltf(filepath=model)
elif ext == ".fbx":
    bpy.ops.import_scene.fbx(filepath=model)
else:
    raise SystemExit("unsupported: " + ext)

meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
lo = Vector((1e9, 1e9, 1e9))
hi = Vector((-1e9, -1e9, -1e9))
faces = 0
for o in meshes:
    faces += len(o.data.polygons)
    for corner in o.bound_box:
        w = o.matrix_world @ Vector(corner)
        lo = Vector((min(lo.x, w.x), min(lo.y, w.y), min(lo.z, w.z)))
        hi = Vector((max(hi.x, w.x), max(hi.y, w.y), max(hi.z, w.z)))
centre = (lo + hi) / 2
extent = hi - lo
print("LOOK size_m x=%.3f y=%.3f z=%.3f  min_z=%.3f  faces=%d  meshes=%d" % (extent.x, extent.y, extent.z, lo.z, faces, len(meshes)))
for o in bpy.context.scene.objects:
    if o.type == "ARMATURE":
        names = [b.name for b in o.data.bones]
        print("LOOK armature %s bones=%d scale=%s" % (o.name, len(names), tuple(round(s, 4) for s in o.scale)))
        print("LOOK bones " + ",".join(names))
for o in meshes:
    print("LOOK mesh %s verts=%d groups=%d materials=%s" % (o.name, len(o.data.vertices), len(o.vertex_groups), [m.name for m in o.data.materials if m]))

scene = bpy.context.scene
scene.render.engine = "BLENDER_EEVEE"
scene.render.resolution_x = size
scene.render.resolution_y = size
scene.render.film_transparent = False
world = bpy.data.worlds.new("w")
world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.42, 0.42, 0.42, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 1.0
scene.world = world
sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
sun.data.energy = 3.0
sun.rotation_euler = (math.radians(50), 0, math.radians(35))
scene.collection.objects.link(sun)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
cam.data.type = "ORTHO"
cam.data.ortho_scale = max(extent.x, extent.y, extent.z) * 1.12
scene.collection.objects.link(cam)
scene.camera = cam
dist = max(extent.x, extent.y, extent.z) * 3
DIRS = {"front": (0, -1, 0), "back": (0, 1, 0), "side": (1, 0, 0), "threeq": (0.7, -0.7, 0.25), "top": (0, 0, 1)}
os.makedirs(out_dir, exist_ok=True)
for v in views.split(","):
    d = Vector(DIRS[v]).normalized()
    cam.location = centre + d * dist
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(out_dir, v + ".png")
    bpy.ops.render.render(write_still=True)
    print("LOOK wrote " + scene.render.filepath)
