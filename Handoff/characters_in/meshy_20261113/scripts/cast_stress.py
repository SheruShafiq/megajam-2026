"""A fitted body pushed to the far ends the film asks of it, photographed (Blender, background): a kneel, a deep
crouch, the arms overhead (the gavel raised), one arm forward (the aim), elbows fully bent, the trunk and head turned.
For finding skin that collapses, tears or bulges before the body goes to the engine.

  blender --background --python cast_stress.py -- <rigged.glb> <out_dir> [--poses kneel,crouch,...]

Turns are about world axes through each bone's head (a turn of + about X swings a hanging limb backwards), applied in order (front -Y, the body's left +X, up +Z). Each pose:
a front and a side view, plus close-ups of the joints it strains. Written during the jam (2026-11-13, claude-cast).
"""
import math
import os
import sys

import bpy
from mathutils import Quaternion, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], os.path.abspath(argv[1])
os.makedirs(out, exist_ok=True)
X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
POSES = {
    # (bone, world axis, degrees) in order
    "kneel": [("thigh_l", X, -95), ("calf_l", X, 95), ("thigh_r", X, 15), ("calf_r", X, 100), ("foot_r", X, -40),
              ("upperarm_l", Y, 75), ("upperarm_r", Y, -75)],
    "crouch": [("spine_01", X, 25), ("thigh_l", X, -115), ("calf_l", X, 130), ("thigh_r", X, -115), ("calf_r", X, 130),
               ("upperarm_l", Y, 70), ("upperarm_r", Y, -70), ("lowerarm_l", X, -60), ("lowerarm_r", X, -60)],
    "overhead": [("upperarm_l", Y, -85), ("upperarm_r", Y, 85), ("lowerarm_l", Y, -60), ("lowerarm_r", Y, 60),
                 ("spine_03", X, -10)],
    "aim": [("spine_02", Z, 30), ("upperarm_r", Z, 90), ("upperarm_r", X, 10), ("upperarm_l", Y, 75),
            ("lowerarm_l", X, -40), ("head", Z, 25)],
    "elbows": [("upperarm_l", Y, 75), ("upperarm_r", Y, -75), ("upperarm_l", X, 20), ("upperarm_r", X, 20),
               ("lowerarm_l", X, -140), ("lowerarm_r", X, -140), ("hand_l", X, -40), ("hand_r", X, 50)],
    "turn": [("spine_01", Z, 15), ("spine_02", Z, 15), ("spine_03", Z, 15), ("neck_01", Z, 25), ("head", Z, 40),
             ("head", X, 25), ("upperarm_l", Y, 75), ("upperarm_r", Y, -75), ("thigh_l", X, -30), ("calf_l", X, 40)],
}
if "--poses" in argv:
    keep = argv[argv.index("--poses") + 1].split(",")
    POSES = {k: v for k, v in POSES.items() if k in keep}
CLOSE = {"kneel": ["calf_l", "calf_r", "thigh_l"], "crouch": ["calf_l", "pelvis", "spine_01"],
         "overhead": ["upperarm_l", "lowerarm_l", "clavicle_l"], "aim": ["upperarm_r", "lowerarm_r", "spine_02"],
         "elbows": ["lowerarm_l", "lowerarm_r", "upperarm_l"], "turn": ["neck_01", "spine_02", "calf_l"]}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"][0]
M = arm.matrix_world
sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"
sh = sc.display.shading
sh.light, sh.color_type, sh.show_cavity = "STUDIO", "SINGLE" if "--grey" in argv else "TEXTURE", True
sh.single_color = (0.55, 0.55, 0.57)
sc.world = bpy.data.worlds.new("w")
sc.world.color = (0.66, 0.67, 0.7)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type = "ORTHO"
cam.data.clip_end = 30
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="POSE")


def turn(n, axis, deg):
    pb = arm.pose.bones[n]
    rest = (M @ pb.bone.matrix_local).to_quaternion()
    cur = (M @ pb.matrix).to_quaternion()
    # a world turn on top of what the bone already has (its parents included): express it in the bone's own frame
    local_axis = cur.inverted() @ Vector(axis)
    pb.rotation_mode = "QUATERNION"
    pb.rotation_quaternion = pb.rotation_quaternion @ Quaternion(local_axis, math.radians(deg))
    bpy.context.view_layer.update()


def shot(name, p, d, hw, res=(600, 600)):
    d = Vector(d).normalized()
    cam.location = p + d * 6
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    cam.data.ortho_scale = 2 * hw
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)


for pname, turns in POSES.items():
    for pb in arm.pose.bones:
        pb.rotation_mode = "QUATERNION"
        pb.rotation_quaternion = Quaternion()
    bpy.context.view_layer.update()
    for n, axis, deg in turns:
        turn(n, axis, deg)
    shot(pname + "_front", Vector((0, 0, 0.95)), (0, -1, 0.1), 1.05, (600, 800))
    shot(pname + "_side", Vector((0, 0, 0.95)), (1, -0.15, 0.1), 1.05, (600, 800))
    for i, b in enumerate(CLOSE[pname]):
        pb = arm.pose.bones[b]
        p = M @ pb.tail if b.startswith(("calf", "thigh", "upperarm", "lowerarm")) and b != "lowerarm_r" else M @ pb.head
        if b.startswith("calf"):
            p = M @ pb.head                 # the knee
        if b.startswith("upperarm") and pname != "aim":
            p = M @ pb.head                 # the shoulder
        if b.startswith("lowerarm"):
            p = M @ pb.head                 # the elbow
        side = 1 if b.endswith("_l") else -1
        d = (side * 0.8, -0.6, 0.15) if i % 2 == 0 else (side * 0.2, -1, 0.3)
        shot("%s_close%d" % (pname, i), p, d, 0.2)
print("STRESS wrote", out)
