"""Blender 5.1, headless: the stair between the kitchen and the bedroom, and a door that can swing.

    blender -b --factory-startup --python AsCharged/Scripts/blender/make_stairs.py -- <out_dir> [--render <png>]

Writes SM_<Name>.glb to <out_dir>, real centimetres (Blender (x, y, z) becomes Unreal (x, -y, z)).
  StairFlight: eighteen risers of 18 cm, seventeen treads of 27 cm going (a domestic stair, 34 degrees), 160 cm
      wide between the walls. Oak treads with a rounded nosing, painted risers, a wall string on each side, a red
      wool runner held by brass stair rods, a handrail on brackets on the left wall going up. Origin: the foot of
      the first riser, the middle of the width, on the floor; it climbs toward +X.
  DoorFrame: the opening (96 x 216) through a 30 cm wall: jamb and head linings and a moulded architrave on both
      faces. Origin: the bottom middle of the opening, in the middle of the wall's thickness.
  DoorLeaf: the four-panel leaf alone (92 x 214, 4 cm), panels and a brass knob on both faces. Origin: the hinge
      line at the floor; the leaf runs along Unreal +Y from it, so a yaw turns it about its hinge.
The walking surface is not this mesh: make_sets.py lays an unseen ramp along the tread middles (smooth for the
feet and the camera); this is what is seen.
Written during the jam (2026-11-13).
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

args = sys.argv[sys.argv.index("--") + 1:]
OUT = args[0]
RENDER = args[args.index("--render") + 1] if "--render" in args else None
os.makedirs(OUT, exist_ok=True)
CM = 0.01

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


def material(name, rgb, rough=0.6, metal=0.0):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*rgb, 1.0)
    p.inputs["Roughness"].default_value = rough
    p.inputs["Metallic"].default_value = metal
    m.diffuse_color = (*rgb, 1.0)
    return m


OAK = material("StairOak", (0.20, 0.115, 0.06), 0.5)           # worn treads: a step lighter than the door
PAINT = material("SashPaint", (0.55, 0.52, 0.46), 0.55)         # the house's old off-white woodwork
RUNNER = material("RunnerWool", (0.30, 0.05, 0.045), 0.95)      # deep red wool, darker than the scarf
BRASS = material("Brass", (0.62, 0.43, 0.16), 0.35, 1.0)
RAIL = material("WoodDark", (0.14, 0.08, 0.045), 0.55)
DOORWOOD = material("DoorWood", (0.10, 0.055, 0.03), 0.45)


def box(name, centre, size, mat, rot_y=0.0):
    """centre and size in Unreal-style cm, but in Blender axes (y is Unreal -y)."""
    bpy.ops.mesh.primitive_cube_add(size=1)
    ob = bpy.context.active_object
    ob.name = name
    ob.scale = (size[0] * CM, size[1] * CM, size[2] * CM)
    ob.rotation_euler = (0, rot_y, 0)
    ob.location = (centre[0] * CM, centre[1] * CM, centre[2] * CM)
    ob.data.materials.append(mat)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return ob


def cylinder(name, a, b, r, mat, segs=16):
    """A rod from point a to point b (cm)."""
    a, b = Vector(a), Vector(b)
    d = b - a
    bpy.ops.mesh.primitive_cylinder_add(vertices=segs, radius=r * CM, depth=d.length * CM)
    ob = bpy.context.active_object
    ob.name = name
    ob.rotation_mode = "QUATERNION"
    ob.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(d.normalized())
    ob.location = (a + d / 2) * CM
    ob.data.materials.append(mat)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for f in ob.data.polygons:
        f.use_smooth = True
    return ob


def lathe(name, profile, mat, segs=24):
    verts, faces = [], []
    n = len(profile)
    for j in range(segs):
        a = 2 * math.pi * j / segs
        for r, z in profile:
            verts.append((r * math.cos(a) * CM, r * math.sin(a) * CM, z * CM))
    for j in range(segs):
        k = (j + 1) % segs
        for i in range(n - 1):
            faces.append((j * n + i, k * n + i, k * n + i + 1, j * n + i + 1))
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    scene.collection.objects.link(ob)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bm.to_mesh(me)
    bm.free()
    for f in me.polygons:
        f.use_smooth = True
    return ob


def bevel(ob, width_cm, segments=2):
    mod = ob.modifiers.new("Bevel", "BEVEL")
    mod.width = width_cm * CM
    mod.segments = segments
    mod.limit_method = "ANGLE"
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.modifier_apply(modifier=mod.name)
    for f in ob.data.polygons:
        f.use_smooth = False
    return ob


def join(name, parts):
    bpy.ops.object.select_all(action="DESELECT")
    for p in parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    if len(parts) > 1:
        bpy.ops.object.join()
    ob = bpy.context.active_object
    ob.name = ob.data.name = "SM_" + name
    return ob


def export(ob):
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    path = os.path.join(OUT, ob.name + ".glb")
    bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=True, export_yup=True,
                              export_materials="EXPORT", export_apply=True)
    lo = Vector([min(v.co[i] for v in ob.data.vertices) for i in range(3)])
    hi = Vector([max(v.co[i] for v in ob.data.vertices) for i in range(3)])
    print("MADE %s: %.1f x %.1f x %.1f cm, %d faces -> %s" % (ob.name, *((hi - lo) / CM), len(ob.data.polygons), path))


made = []

# ---------------------------------------------------------------------------------------------------- the flight
RISE, GOING, STEPS, WIDTH = 18.0, 27.0, 18, 160.0
TREAD_T, NOSE, RISER_T = 2.8, 2.6, 2.0
RUN_W = 76.0
parts = []
for i in range(1, STEPS):                                # treads 1..17 (the eighteenth riser lands on the landing)
    x0, x1, z = GOING * (i - 1), GOING * i, RISE * i
    t = box("Tread", ((x0 + x1) / 2 - NOSE / 2, 0, z - TREAD_T / 2), (GOING + NOSE, WIDTH - 4, TREAD_T), OAK)
    parts.append(bevel(t, 0.9))
for i in range(1, STEPS + 1):                            # risers, under each nosing
    x, z0, z1 = GOING * (i - 1), RISE * (i - 1), RISE * i - TREAD_T
    parts.append(box("Riser", (x + RISER_T / 2, 0, (z0 + z1) / 2), (RISER_T, WIDTH - 4, z1 - z0), PAINT))
    # the runner: over the tread in front of this riser and down its face, held by a brass rod in the angle
    parts.append(box("RunRiser", (x - 0.4, 0, (z0 + z1) / 2 + 0.5), (0.8, RUN_W, z1 - z0 + 1.0), RUNNER))
    if i < STEPS:
        tx0, tx1, tz = GOING * (i - 1), GOING * i, RISE * i
        parts.append(box("RunTread", ((tx0 + tx1) / 2 - NOSE / 2 - 0.6, 0, tz + 0.45), (GOING + NOSE - 1.2, RUN_W, 0.9), RUNNER))
    rod_z = z0 + (0.0 if i == 1 else 0.0) + 1.3
    parts.append(cylinder("Rod", (x - 2.2, -(RUN_W / 2 + 4), rod_z), (x - 2.2, RUN_W / 2 + 4, rod_z), 0.55, BRASS, 10))
    for sy in (-1, 1):
        parts.append(box("RodEye", (x - 1.0, sy * (RUN_W / 2 + 4), rod_z), (2.0, 1.2, 2.2), BRASS))
# wall strings: a board on each wall, following the nosings 7 cm above and 22 cm below
L = math.hypot(GOING * STEPS, RISE * STEPS)
pitch = math.atan2(RISE * STEPS, GOING * STEPS)
mid_x = GOING * STEPS / 2 - 9
mid_z = RISE + mid_x * RISE / GOING - 7.5
for sy in (-1, 1):
    s = box("String", (mid_x, sy * (WIDTH / 2 - 1.6), mid_z), (L - 30, 3.2, 30), PAINT, rot_y=-pitch)
    parts.append(bevel(s, 0.6))
# the handrail on the left wall going up (Blender +y is Unreal -y: the south wall), on brass brackets
RAIL_H, RAIL_Y = 88.0, WIDTH / 2 - 8.0
def nosing_z(x):
    return RISE + x * RISE / GOING


a = Vector((-20.0, RAIL_Y, nosing_z(-20.0) + RAIL_H))
b = Vector((470.0, RAIL_Y, nosing_z(470.0) + RAIL_H))
parts.append(cylinder("Rail", a, b, 2.4, RAIL, 20))
for k in range(5):
    f = (k + 0.5) / 5.0
    p = a.lerp(b, f)
    parts.append(cylinder("Bracket", (p.x, WIDTH / 2 - 0.5, p.z - 5.0), (p.x, RAIL_Y, p.z - 5.0), 0.7, BRASS, 10))
    parts.append(cylinder("BracketUp", (p.x, RAIL_Y, p.z - 5.0), (p.x, RAIL_Y, p.z - 1.0), 0.7, BRASS, 10))
    parts.append(cylinder("Rose", (p.x, WIDTH / 2 - 0.6, p.z - 5.0), (p.x, WIDTH / 2 - 0.1, p.z - 5.0), 2.6, BRASS, 16))
made.append(join("StairFlight", parts))

# ---------------------------------------------------------------------------------------------------- the door
OW, OH, WALL = 96.0, 216.0, 30.0
frame = []
for sy in (-1, 1):
    frame.append(box("Jamb", (0, sy * (OW / 2 + 1.0), OH / 2 + 1), (WALL + 1, 2.0, OH + 2), PAINT))
    for sx in (-1, 1):                                  # an architrave on each face
        face = sx * (WALL / 2 + 1.6)
        frame.append(bevel(box("Arch", (face, sy * (OW / 2 + 5), (OH + 10) / 2), (3.2, 10, OH + 10), PAINT), 0.6))
        frame.append(box("Plinth", (sx * (WALL / 2 + 2.0), sy * (OW / 2 + 5), 11), (4.0, 11, 22), PAINT))

    frame.append(box("Stop", (7.0, sy * (OW / 2 - 0.6), OH / 2), (3.0, 1.2, OH), PAINT))   # the leaf shuts against it from the room side
frame.append(box("Head", (0, 0, OH + 1), (WALL + 1, OW + 4, 2.0), PAINT))
frame.append(box("StopHead", (7.0, 0, OH - 0.6), (3.0, OW, 1.2), PAINT))
for sx in (-1, 1):
    frame.append(bevel(box("ArchTop", (sx * (WALL / 2 + 1.6), 0, OH + 5), (3.2, OW + 20, 10), PAINT), 0.6))
    frame.append(bevel(box("ArchCap", (sx * (WALL / 2 + 2.6), 0, OH + 11), (5.2, OW + 26, 2.5), PAINT), 0.6))
frame.append(box("Sill", (0, 0, 0.6), (WALL + 6, OW, 1.2), OAK))
made.append(join("DoorFrame", frame))

LW, LH, LT = 92.0, 214.0, 4.0
# Built along Blender -y from the hinge (Unreal +y); the hinge line is x 0, y 0.
leaf = [bevel(box("Leaf", (0, -LW / 2, LH / 2 + 1), (LT, LW, LH), DOORWOOD), 0.5)]
for sx in (-1, 1):
    for (py, pz, ph) in ((-25, 159, 92), (25, 159, 92), (-25, 51, 74), (25, 51, 74)):
        y = -LW / 2 + py
        leaf.append(bevel(box("Field", (sx * (LT / 2 + 1.0), y, pz), (2.0, 30, ph - 4), DOORWOOD), 0.4))
        for (dy, dz, sw, sh) in ((0, ph / 2 + 1.5, 36, 2), (0, -ph / 2 - 1.5, 36, 2), (-17.5, 0, 2, ph + 6), (17.5, 0, 2, ph + 6)):
            leaf.append(box("Bevel", (sx * (LT / 2 + 0.5), y + dy, pz + dz), (1.0, sw, sh), DOORWOOD))
    # a brass rose and knob on each face, 12 cm in from the free edge, 100 cm up
    knob = lathe("Knob", [(0, 0), (3.0, 0), (3.0, 0.6), (1.0, 0.9), (1.0, 3.2), (2.6, 4.2), (2.8, 5.6), (2.0, 6.6), (0, 6.9)], BRASS)
    knob.data.transform(Matrix.Translation((sx * LT / 2 * CM, -(LW - 12) * CM, 100 * CM)) @ Matrix.Rotation(math.radians(90 * sx), 4, "Y"))
    leaf.append(knob)
    leaf.append(box("Escutcheon", (sx * (LT / 2 + 0.3), -(LW - 12), 91), (0.6, 2.6, 6.0), BRASS))
for hz in (22.0, 190.0):                                 # two butt hinges on the hinge edge
    leaf.append(box("Hinge", (LT / 2 - 0.5, 0.2, hz), (1.0, 2.4, 10.0), BRASS))
made.append(join("DoorLeaf", leaf))

for ob in made:
    export(ob)

if RENDER:
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.render.resolution_x, scene.render.resolution_y = 1600, 700
    flight, frame_ob, leaf_ob = made
    frame_ob.location = (-1.2, 0.0, 0.0)
    leaf_ob.location = (-1.2 + 0.14, 0.46, 0.0)
    leaf_ob.rotation_euler = (0, 0, math.radians(35))
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cam.data.lens = 28
    scene.collection.objects.link(cam)
    cam.location = (-3.2, 3.6, 2.6)
    target = Vector((1.6, 0.0, 1.4))
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    scene.render.filepath = RENDER
    bpy.ops.render.render(write_still=True)
