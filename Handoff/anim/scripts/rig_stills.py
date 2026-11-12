"""Stills of a rigged body in test poses (Blender, background), to judge skin weights by eye.

  blender --background --python Handoff/anim/scripts/rig_stills.py -- <rigged.glb> <out_dir> [--curl-axis X] [--curl 70]
          [--hair 20]

Poses: rest; a fist (every finger bone of both hands turned --curl degrees about its own --curl-axis, the thumb half
as much); the hair chains each turned --hair degrees per bone about their own X. Renders: hands close (outside and
palm side), head and hair from the side and back, whole body front. Workbench, texture colours, cavity on.
Written during the jam (2026-11-12).
"""
import math
import os
import sys

import bpy
from mathutils import Euler, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], os.path.abspath(argv[1])
AX = argv[argv.index("--curl-axis") + 1] if "--curl-axis" in argv else "X"
CURL = float(argv[argv.index("--curl") + 1]) if "--curl" in argv else 70.0
HAIR = float(argv[argv.index("--hair") + 1]) if "--hair" in argv else 20.0
os.makedirs(out, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
sh = scene.display.shading
sh.light, sh.color_type, sh.show_cavity = "STUDIO", "TEXTURE", True
sh.background_type, sh.background_color = "VIEWPORT", (0.55, 0.55, 0.57)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
cam.data.type = "ORTHO"
scene.collection.objects.link(cam)
scene.camera = cam
pb = arm.pose.bones


def turn(names, deg, axis):
    for n in names:
        if n in pb:
            pb[n].rotation_mode = "XYZ"
            e = [0.0, 0.0, 0.0]
            e["XYZ".index(axis.lstrip("-"))] = math.radians(-deg if axis.startswith("-") else deg)
            pb[n].rotation_euler = Euler(e, "XYZ")


def reset():
    for b in pb:
        b.rotation_mode = "XYZ"
        b.rotation_euler = Euler((0, 0, 0))
        b.location = Vector()


def shot(name, at, d, scale, res=(700, 700)):
    bpy.context.view_layer.update()
    cam.data.ortho_scale = scale
    scene.render.resolution_x, scene.render.resolution_y = res
    cam.location = Vector(at) + Vector(d).normalized() * 3
    cam.rotation_euler = (-Vector(d)).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)


def wpos(n):
    return arm.matrix_world @ pb[n].head


fingers = ["%s_0%d_%s" % (f, i, s) for f in ("index", "middle", "ring", "pinky") for i in (1, 2, 3) for s in ("l", "r")]
thumbs = ["thumb_0%d_%s" % (i, s) for i in (2, 3) for s in ("l", "r")]
hair = [b.name for b in pb if b.name.startswith("hair_")]
for pose in ("rest", "fist", "hair"):
    reset()
    if pose == "fist":
        turn(fingers, CURL, AX)
        turn(thumbs, CURL / 2, AX)
    if pose == "hair":
        turn(hair, HAIR, "X")
    bpy.context.view_layer.update()
    for s, sgn in (("l", 1), ("r", -1)):
        h = wpos("middle_01_" + s)
        shot("%s_hand_%s_out" % (pose, s), h - Vector((0, 0, 0.03)), (sgn, -0.3, 0.1), 0.25)
        shot("%s_hand_%s_palm" % (pose, s), h - Vector((0, 0, 0.03)), (-sgn, -0.5, 0.1), 0.25)
    hd = wpos("head")
    shot(pose + "_head_side", hd + Vector((0, 0.05, -0.05)), (1, 0, 0), 0.75, (600, 700))
    shot(pose + "_head_back", hd + Vector((0, 0.05, -0.05)), (0, 1, 0), 0.75, (600, 700))
    if pose == "rest":
        shot("rest_front", (0, 0, 0.85), (0, -1, 0), 1.8, (500, 900))
print("STILLS in", out)
