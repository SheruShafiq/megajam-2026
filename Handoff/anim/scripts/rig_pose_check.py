"""A rigged body in a working pose, photographed (Blender, background): arms down from a T, elbows bent, one leg a stride
forward with the knee bent, fists closed. Shows what clips will do to sleeves, a coat over the legs and the hands.

  blender --background --python Handoff/anim/scripts/rig_pose_check.py -- <rigged.glb> <out_dir> [--arm-down 75]
          [--stride 30] [--curl 75]

Angles in degrees, each about the bone's own axes, found from the bone's direction (not assumed), so it works for a T or
an A rest pose. Renders: front, side, back, both hands close, the coat hem from the side. Written during the jam (2026-11-13).
"""
import math
import os
import sys

import bpy
from mathutils import Quaternion, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], os.path.abspath(argv[1])
num = lambda k, d: float(argv[argv.index(k) + 1]) if k in argv else d
ARM, STRIDE, CURL = num("--arm-down", 75), num("--stride", 30), num("--curl", 75)
os.makedirs(out, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="POSE")
M = arm.matrix_world


def turn_world(pb, axis_world, deg):
    """Turn a pose bone by deg about a world axis through its head (applied in its own rest frame)."""
    rest = (M @ pb.bone.matrix_local).to_quaternion()
    local_axis = rest.inverted() @ Vector(axis_world)
    pb.rotation_mode = "QUATERNION"
    pb.rotation_quaternion = Quaternion(local_axis, math.radians(deg)) @ pb.rotation_quaternion
    bpy.context.view_layer.update()


P = arm.pose.bones
for s, sgn in (("l", 1), ("r", -1)):
    ua = P["upperarm_" + s]
    d = (M @ ua.bone.tail_local - M @ ua.bone.head_local).normalized()
    # arm down: about the front axis, toward the body's side (how far depends on the rest pose: a T needs ~75)
    turn_world(ua, (0, sgn, 0), ARM * (1 if d.z > -0.5 else 0.2))
    turn_world(P["lowerarm_" + s], (sgn, 0, 0), 0)
    la = P["lowerarm_" + s]
    # elbow: bend the forearm forward about the body's side axis
    turn_world(la, (1, 0, 0), -35)
    for f in ("index", "middle", "ring", "pinky", "thumb"):
        for i in (1, 2, 3):
            n = "%s_0%d_%s" % (f, i, s)
            if n in P:
                pb = P[n]
                pb.rotation_mode = "QUATERNION"
                pb.rotation_quaternion = Quaternion((1, 0, 0), math.radians(CURL * (0.5 if f == "thumb" else 1)))
turn_world(P["thigh_l"], (1, 0, 0), STRIDE)      # left leg forward (front is -Y: positive about +X lifts it forward)
turn_world(P["calf_l"], (1, 0, 0), -STRIDE * 1.2)
turn_world(P["thigh_r"], (1, 0, 0), -STRIDE * 0.5)
bpy.ops.object.mode_set(mode="OBJECT")
bpy.context.view_layer.update()

sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"
sc.display.shading.light = "STUDIO"
sc.display.shading.color_type = "TEXTURE"
sc.display.shading.show_cavity = True
sc.world = bpy.data.worlds.new("w")
sc.world.color = (0.75, 0.75, 0.78)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type = "ORTHO"
dg = bpy.context.evaluated_depsgraph_get()


def bone_at(n):
    pb = arm.pose.bones[n]
    return M @ pb.head


shots = {"front": (Vector((0, 0, 0.9)), Vector((0, -1, 0.05)), 1.0, (700, 1000)),
         "side": (Vector((0, 0, 0.9)), Vector((1, 0, 0.05)), 1.0, (700, 1000)),
         "back": (Vector((0, 0, 0.9)), Vector((0, 1, 0.05)), 1.0, (700, 1000)),
         "hand_l": (bone_at("hand_l") + Vector((0, -0.03, -0.05)), Vector((0.7, -0.7, 0.1)), 0.13, (700, 700)),
         "hand_r": (bone_at("hand_r") + Vector((0, -0.03, -0.05)), Vector((-0.7, -0.7, 0.1)), 0.13, (700, 700)),
         "hem": (Vector((0, 0, 0.6)), Vector((0.8, -0.6, 0.0)), 0.45, (700, 700))}
for name, (p, d, hw, (w, h)) in shots.items():
    d = d.normalized()
    cam.location = p + d * 4
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    cam.data.ortho_scale = 2 * hw * max(1, w / h) if w >= h else 2 * hw
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)
print("POSE wrote", out)
