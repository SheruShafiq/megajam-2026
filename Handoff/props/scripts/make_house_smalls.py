"""Blender 5.1, headless: the house's small things, modelled by script (no generator made them).

    blender -b --factory-startup --python Handoff/props/scripts/make_house_smalls.py -- <out_dir> [--render <png>]

Writes one GLB per piece to <out_dir> (SM_<Name>.glb), sizes in real centimetres (Blender metres become Unreal
centimetres; Blender (x, y, z) is Unreal (x, -y, z)). Turned things (plate, pot, jars) are lathed from a profile;
the coat and scarf are cloth, simulated hanging from their hooks against the wall, then frozen.
Origins:
  Plate, Pot, Crock, Tin: middle of the footprint on the floor.
  Clock: the middle of its back, on the wall; it faces -X.
  HookRail: the middle of the rail's back on the wall, at the rail's height; everything hangs toward -X and down.
  BedroomWindow: the middle of the opening, on the wall; faces -X (place with yaw -90 on a wall that faces +Y).
  DresserRunner: the middle of the dresser's top, at its height (a cloth laid on a 140 x 50 top).
  RugBedroom, RugKitchen: the middle of the rug on the floor (texture from make_rug_texture.py).
  BedroomDoor: the bottom middle of the opening, on the wall; faces -X (place with yaw 180 on a wall that faces +X).
  RoofAirUnit, RoofVent, RoofMast: the middle of the footprint on the floor.
  ParapetLong (1400 cm), ParapetShort (1000 cm): the middle of the footprint on the roof; the wall runs along X.
  BedroomCurtains: the middle of the rod's back on the wall, at rod height; hangs toward -X and down (place with
  yaw -90 on a wall that faces +Y).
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
    m.diffuse_color = (*rgb, 1.0)          # the colour the check render shows
    return m


GLAZE = material("Glaze", (0.80, 0.76, 0.66), 0.25)
BAND = material("GlazeBand", (0.12, 0.20, 0.38), 0.25)
IRON = material("CastIron", (0.035, 0.034, 0.033), 0.55, 0.6)
BRASS = material("Brass", (0.62, 0.43, 0.16), 0.35, 1.0)
CROCK = material("Stoneware", (0.70, 0.62, 0.48), 0.45)
CROCKTOP = material("StonewareBrown", (0.26, 0.14, 0.07), 0.3)
CORK = material("Cork", (0.42, 0.29, 0.17), 0.85)
TIN = material("TinPaint", (0.20, 0.27, 0.22), 0.4, 0.3)
WOOD = material("WoodDark", (0.14, 0.08, 0.045), 0.55)
FACE = material("ClockFace", (0.82, 0.78, 0.68), 0.5)
INK = material("ClockInk", (0.03, 0.03, 0.03), 0.5)
WOOL = material("Wool", (0.055, 0.055, 0.065), 0.95)
SCARF = material("ScarfRed", (0.42, 0.06, 0.05), 0.9)
DRAPE = material("Drape", (0.16, 0.12, 0.10), 0.95)   # dark cloth: under the moon lamp a pale one burnt out (Nov 12)
ROD = material("Rod", (0.10, 0.06, 0.035), 0.5)
SASH = material("SashPaint", (0.55, 0.52, 0.46), 0.55)   # old off-white paint on the window's wood
LINEN = material("Linen", (0.72, 0.68, 0.58), 0.9)
DOORWOOD = material("DoorWood", (0.10, 0.055, 0.03), 0.45)   # dark stain: the door spill light paled a lighter one
FRINGE = material("Fringe", (0.66, 0.60, 0.48), 0.95)
GALV = material("Galvanised", (0.30, 0.31, 0.32), 0.45, 0.8)
GALVDARK = material("GalvanisedDark", (0.06, 0.06, 0.065), 0.6, 0.5)
RUG_TEX = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "generated", "made", "tex", "rug.png")


def textured(name, path, rough=0.95):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nodes = m.node_tree.nodes
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(os.path.abspath(path))
    m.node_tree.links.new(tex.outputs["Color"], nodes["Principled BSDF"].inputs["Base Color"])
    nodes["Principled BSDF"].inputs["Roughness"].default_value = rough
    m.diffuse_color = (0.4, 0.08, 0.07, 1)
    return m


RUG = textured("RugWool", RUG_TEX)
BRICK = textured("ParapetBrick", os.path.join(os.path.dirname(RUG_TEX), "brick.png"), rough=0.85)
COPING = material("Coping", (0.36, 0.35, 0.33), 0.8)


def obj_from(name, verts, faces, mats, face_mats):
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    for m in mats:
        me.materials.append(m)
    for f, i in zip(me.polygons, face_mats):
        f.material_index = i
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


def lathe(name, profile, mats, seg_mats=None, segs=48, at=(0, 0, 0)):
    """profile: [(radius cm, z cm), ...] traced as one line; seg_mats: material per profile segment."""
    verts, faces, fm = [], [], []
    n = len(profile)
    for j in range(segs):
        a = 2 * math.pi * j / segs
        for r, z in profile:
            verts.append(((at[0] + r * math.cos(a)) * CM, (at[1] + r * math.sin(a)) * CM, (at[2] + z) * CM))
    for j in range(segs):
        k = (j + 1) % segs
        for i in range(n - 1):
            faces.append((j * n + i, k * n + i, k * n + i + 1, j * n + i + 1))
            fm.append(seg_mats[i] if seg_mats else 0)
    return obj_from(name, verts, faces, mats, fm)


def box(name, centre, size, mat, rot_x=0.0, rot_y=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1)
    ob = bpy.context.active_object
    ob.name = name
    ob.scale = (size[0] * CM, size[1] * CM, size[2] * CM)
    ob.rotation_euler = (rot_x, rot_y, 0)
    ob.location = (centre[0] * CM, centre[1] * CM, centre[2] * CM)
    ob.data.materials.append(mat)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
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
    print("MADE %s: %.1f x %.1f x %.1f cm, %d triangles -> %s" % (ob.name, *((hi - lo) / CM),
          sum(len(p.vertices) - 2 for p in ob.data.polygons), path))


made = []

# ---- a dinner plate, 26 cm, cream glaze with a blue band near the rim
plate = lathe("Plate", [(0, 0.95), (8.5, 0.95), (10.4, 1.3), (11.6, 1.75), (12.1, 1.95), (12.9, 2.25), (13, 2.1),
                        (12.4, 1.75), (10.2, 0.85), (8.6, 0.35), (8.4, 0.0), (7.6, 0.0), (7.5, 0.25), (0, 0.25)],
              [GLAZE, BAND], seg_mats=[0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0])
made.append(join("KitchenPlate", [plate]))

# ---- a cast-iron pot with its lid, brass knob, two loop handles: 22 cm across, 17 tall
body = lathe("PotBody", [(0, 0.6), (8.0, 0.6), (9.6, 0.0), (10.6, 0.7), (11.0, 2.2), (11.0, 10.6), (11.35, 11.0),
                         (11.35, 11.5), (10.4, 11.5)], [IRON])
lid = lathe("PotLid", [(0, 11.4), (11.25, 11.4), (11.25, 11.9), (10.6, 12.4), (8.0, 13.6), (4.0, 14.3), (0, 14.4)], [IRON])
knob = lathe("PotKnob", [(0, 14.3), (1.4, 14.3), (1.1, 15.2), (2.3, 16.2), (2.2, 16.9), (1.2, 17.2), (0, 17.25)], [BRASS], segs=24)
handles = []
for side in (-1, 1):
    bpy.ops.mesh.primitive_torus_add(major_radius=2.3 * CM, minor_radius=0.65 * CM, major_segments=24, minor_segments=10,
                                     location=(side * 11.4 * CM, 0, 9.4 * CM))
    t = bpy.context.active_object
    t.scale = (1.0, 1.25, 1.0)
    t.data.materials.append(IRON)
    bpy.ops.object.transform_apply(scale=True)
    handles.append(t)
made.append(join("KitchenPot", [body, lid, knob] + handles))

# ---- storage on the shelf: a stoneware crock with a cork stopper, and a painted tin canister; 14 cm across, 28 tall
crock = lathe("Crock", [(0, 0), (5.8, 0), (6.6, 0.6), (7.0, 3.0), (7.0, 21.0), (6.6, 23.6), (5.0, 24.6), (4.6, 25.2)],
              [CROCK, CROCKTOP], seg_mats=[0, 0, 0, 0, 1, 1, 1])
stopper = lathe("Stopper", [(4.75, 24.6), (4.9, 27.6), (4.2, 28.0), (0, 28.0)], [CORK], segs=32)
made.append(join("KitchenCrock", [crock, stopper]))
tin = lathe("Tin", [(0, 0), (6.6, 0), (6.9, 0.5), (6.9, 24.4)], [TIN])
tin_lid = lathe("TinLid", [(7.15, 23.6), (7.15, 26.6), (6.8, 27.4), (2.0, 27.6), (1.6, 28.0), (0, 28.0)], [BRASS])
made.append(join("KitchenTin", [tin, tin_lid]))

# ---- a wall clock: wooden rim 34 cm, cream face, twelve marks, two hands; faces -X, back on the wall (x 0)
rim = lathe("Rim", [(0, 0), (17, 0), (17, 4.2), (16.2, 5.0), (14.6, 5.0), (14.4, 4.4), (14.2, 3.4)], [WOOD], segs=64)
face = lathe("Face", [(14.3, 3.4), (0, 3.4)], [FACE], segs=64)
parts = [rim, face]
for h in range(12):
    a = 2 * math.pi * h / 12
    long_mark = h % 3 == 0
    r = 12.4 if long_mark else 12.9
    mark = box("Mark%d" % h, (0, 0, 0), (1.0 if long_mark else 0.6, 2.6 if long_mark else 1.6, 0.2), INK)
    mark.data.transform(Matrix.Translation((r * math.sin(a) * CM, r * math.cos(a) * CM, 3.5 * CM)) @ Matrix.Rotation(-a, 4, "Z"))
    parts.append(mark)
for name, length, width, angle in (("Hour", 7.5, 1.0, math.radians(300)), ("Minute", 11.0, 0.6, math.radians(60))):
    bpy.ops.mesh.primitive_cube_add(size=1)
    hand = bpy.context.active_object
    hand.scale = (width * CM, length * CM, 0.2 * CM)
    hand.location = (0, length / 2 * CM - 1.0 * CM, 3.75 * CM)
    hand.data.materials.append(INK)
    bpy.ops.object.transform_apply(location=True, scale=True)
    hand.data.transform(Matrix.Rotation(-angle, 4, "Z"))
    parts.append(hand)
parts.append(lathe("Pin", [(0, 3.95), (0.7, 3.95), (0.7, 3.4)], [BRASS], segs=16))
clock = join("KitchenClock", parts)
# turn so the face looks along -X (it was built looking up +Z): rotate -90 about Y
clock.data.transform(Matrix.Rotation(math.radians(-90), 4, "Y"))
clock.data.transform(Matrix.Rotation(math.radians(90), 4, "X"))   # twelve o'clock up
made.append(clock)

# ---- the hook rail, a coat and a scarf: cloth hung from the hooks against the wall, simulated, then frozen
rail = box("Rail", (-1.5, 0, 0), (3, 110, 7), WOOD)
hook_parts = [rail]
HOOKS = (-28.0, 4.0, 40.0)       # cm along the rail (Blender y)
for hy in HOOKS:
    hook_parts.append(lathe("Peg%d" % hy, [(0.0, 0.0), (0.7, 0.0), (0.6, 5.0), (1.1, 5.4), (0.9, 6.2), (0, 6.3)], [BRASS], segs=16,
                            at=(0, 0, 0)))
    peg = hook_parts[-1]
    peg.data.transform(Matrix.Rotation(math.radians(-90), 4, "Y"))           # point the peg out of the wall, along -X
    peg.data.transform(Matrix.Rotation(math.radians(12), 4, "Y"))            # tipped up a little
    peg.data.transform(Matrix.Translation(((-3.0) * CM, hy * CM, 0)))


def hang(name, width, length, pin_half, hook_y, mat, cuts_w, cuts_l, offset_x=-6.5):
    """A cloth rectangle hung from one hook: its top edge pinned over pin_half cm each side of the hook."""
    bpy.ops.mesh.primitive_grid_add(x_subdivisions=cuts_w, y_subdivisions=cuts_l, size=1)
    ob = bpy.context.active_object
    ob.name = name
    ob.scale = (width * CM, length * CM, 1)
    bpy.ops.object.transform_apply(scale=True)
    ob.rotation_euler = (math.radians(90), 0, math.radians(90))               # hang it in the wall's plane (Y-Z)
    ob.location = (offset_x * CM, hook_y * CM, (2.0 - length / 2) * CM)
    bpy.ops.object.transform_apply(location=True, rotation=True)
    group = ob.vertex_groups.new(name="pin")
    top = max(v.co.z for v in ob.data.vertices)
    # a flat sheet hanging in its own plane never buckles (its in-plane stiffness holds the corners up): give it
    # small ripples out of the plane, as cloth has, so gravity can fold it
    for v in ob.data.vertices:
        v.co.x += 0.012 * math.sin(v.co.y * 61.0) * math.sin(v.co.z * 23.0 + 0.7)
    pins = [v.index for v in ob.data.vertices if v.co.z > top - 1e-4 and abs(v.co.y - hook_y * CM) <= pin_half * CM]
    group.add(pins, 1.0, "REPLACE")
    print("CLOTH %s: %d of %d vertices pinned, top z %.3f, y %.3f..%.3f" % (name, len(pins), len(ob.data.vertices), top,
          min(v.co.y for v in ob.data.vertices), max(v.co.y for v in ob.data.vertices)))
    cloth = ob.modifiers.new("Cloth", "CLOTH")
    cloth.settings.vertex_group_mass = "pin"
    cloth.settings.quality = 8
    cloth.settings.mass = 0.4
    cloth.settings.tension_stiffness = 15
    cloth.settings.shear_stiffness = 0.5
    cloth.settings.bending_stiffness = 2.0
    cloth.settings.air_damping = 4.0
    cloth.collision_settings.distance_min = 0.006
    ob.data.materials.append(mat)
    return ob


wall = box("Wall", (0.5, 0, -60), (1, 300, 200), WOOD)
wall.modifiers.new("Collision", "COLLISION")
# the scarf goes over its hook: a long strip laid level with only its middle on the peg; both ends fall
scarf = hang("Scarf", 110, 17, 3.0, HOOKS[2], SCARF, 66, 8, offset_x=-5.0)
coat = hang("Coat", 52, 98, 5.0, HOOKS[0], WOOL, 26, 48)
scene.frame_start, scene.frame_end = 1, 160
for f in range(1, 161):
    scene.frame_set(f)
    if f in (2, 40, 160):
        for ob in (coat, scarf):
            ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get())
            print("CLOTH frame %d %s lowest z %.3f, widest y %.3f" % (f, ob.name, min(v.co.z for v in ev.data.vertices),
                  max(v.co.y for v in ev.data.vertices) - min(v.co.y for v in ev.data.vertices)))
for ob in (coat, scarf):
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.ops.object.modifier_apply(modifier="Cloth")
    sol = ob.modifiers.new("Thick", "SOLIDIFY")
    sol.thickness = 1.2 * CM
    sol.offset = 1.0
    bpy.ops.object.modifier_apply(modifier="Thick")
    for p in ob.data.polygons:
        p.use_smooth = True
bpy.data.objects.remove(wall, do_unlink=True)
made.append(join("KitchenHookRail", hook_parts + [coat, scarf]))

# ---- bedroom curtains: two dark panels gathered on a wooden rod, open on the window, hung by cloth simulation
wall = box("Wall", (0.5, 0, -125), (1, 320, 280), WOOD)
wall.modifiers.new("Collision", "COLLISION")
panels = []
for side in (-1, 1):
    panel = hang("Curtain%d" % side, 82, 244, 42.0, side * 86.0, DRAPE, 41, 90, offset_x=-10.0)
    for v in panel.data.vertices:              # pleats: the gathered heading, held by the pinned top, falls in folds
        # uneven, as a hand gathers them: the period wanders and a longer swell runs under it
        v.co.x += 0.026 * math.sin(v.co.y * 2 * math.pi / 0.14 + 0.9 * math.sin(v.co.y * 11.0 + side))             + 0.012 * math.sin(v.co.y * 2 * math.pi / 0.37 + 1.3 * side)
    panels.append(panel)
for f in range(1, 121):
    scene.frame_set(f)
for ob in panels:
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    bpy.ops.object.modifier_apply(modifier="Cloth")
    sol = ob.modifiers.new("Thick", "SOLIDIFY")
    sol.thickness = 0.8 * CM
    bpy.ops.object.modifier_apply(modifier="Thick")
    for p in ob.data.polygons:
        p.use_smooth = True
bpy.data.objects.remove(wall, do_unlink=True)
bpy.ops.mesh.primitive_cylinder_add(radius=1.6 * CM, depth=236 * CM, vertices=16, location=(-7.5 * CM, 0, 4.0 * CM),
                                    rotation=(math.radians(90), 0, 0))
rod = bpy.context.active_object
rod.data.materials.append(ROD)
bpy.ops.object.transform_apply(location=True, rotation=True)
rod_parts = [rod]
for side in (-1, 1):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=3.0 * CM, segments=16, ring_count=8, location=(-7.5 * CM, side * 120 * CM, 4.0 * CM))
    knob = bpy.context.active_object
    knob.data.materials.append(ROD)
    bpy.ops.object.transform_apply(location=True)
    rod_parts.append(knob)
    rod_parts.append(box("Bracket%d" % side, (-4.0, side * 108, 4.0), (8, 2, 3), ROD))
made.append(join("BedroomCurtains", rod_parts + panels))

# ---- a sash window for the bedroom: painted frame, a deep sill, two sashes of six panes each, no glass
# (the set's night-glow pane stands on the wall behind it). Opening 150 x 150; built facing -X from the wall (x 0).
W, H, D = 150.0, 150.0, 10.0
parts = []
parts.append(box("Head", (-D / 2, 0, H / 2 + 6), (D, W + 24, 12), SASH))
parts.append(box("JambL", (-D / 2, -(W / 2 + 6), 0), (D, 12, H), SASH))
parts.append(box("JambR", (-D / 2, W / 2 + 6, 0), (D, 12, H), SASH))
parts.append(box("Sill", (-8.0, 0, -H / 2 - 3), (16, W + 34, 6), SASH))
parts.append(box("Apron", (-1.5, 0, -H / 2 - 12), (3, W + 10, 12), SASH))
for k, (dx, z0) in enumerate(((-3.5, 0.0), (-7.0, -H / 2))):     # upper sash behind, lower sash in front
    zc = z0 + H / 4
    parts.append(box("Top%d" % k, (dx, 0, z0 + H / 2 - 3), (3.5, W, 6), SASH))
    parts.append(box("Bot%d" % k, (dx, 0, z0 + 3.5), (3.5, W, 7 if k == 1 else 5), SASH))
    parts.append(box("SideL%d" % k, (dx, -W / 2 + 3, zc), (3.5, 6, H / 2), SASH))
    parts.append(box("SideR%d" % k, (dx, W / 2 - 3, zc), (3.5, 6, H / 2), SASH))
    for gy in (-W / 6, W / 6):
        parts.append(box("BarV%d_%d" % (k, gy), (dx, gy, zc), (2.5, 2.2, H / 2 - 8), SASH))
    parts.append(box("BarH%d" % k, (dx, 0, zc), (2.5, W - 10, 2.2), SASH))
parts.append(box("Latch", (-9.2, 0, 1.0), (1.2, 8, 2), BRASS))
made.append(join("BedroomWindow", parts))

# ---- a linen runner laid on the chest of drawers (its top came with a mirror let into it, grey in the game's light)
top = box("DresserBody", (0, 0, -46), (140, 50, 92), WOOD)
top.modifiers.new("Collision", "COLLISION")
top.collision.thickness_outer = 0.004
bpy.ops.mesh.primitive_grid_add(x_subdivisions=64, y_subdivisions=30, size=1, location=(0, 0, 3 * CM))
runner = bpy.context.active_object
runner.name = "Runner"
runner.scale = (128 * CM, 58 * CM, 1)
bpy.ops.object.transform_apply(location=True, scale=True)
for v in runner.data.vertices:
    v.co.z += 0.004 * math.sin(v.co.x * 37.0) * math.sin(v.co.y * 29.0)
cl = runner.modifiers.new("Cloth", "CLOTH")
cl.settings.quality = 8
cl.settings.mass = 0.15
cl.settings.bending_stiffness = 0.5
cl.settings.air_damping = 3.0
cl.collision_settings.distance_min = 0.003
for f in range(1, 81):
    scene.frame_set(f)
bpy.context.view_layer.objects.active = runner
bpy.ops.object.select_all(action="DESELECT")
runner.select_set(True)
bpy.ops.object.modifier_apply(modifier="Cloth")
sol = runner.modifiers.new("Thick", "SOLIDIFY")
sol.thickness = 0.5 * CM
sol.offset = 1.0
bpy.ops.object.modifier_apply(modifier="Thick")
for p in runner.data.polygons:
    p.use_smooth = True
runner.data.materials.append(LINEN)
bpy.data.objects.remove(top, do_unlink=True)
made.append(join("DresserRunner", [runner]))

# ---- a rooftop air unit: a galvanised cabinet on skids, louvred long sides, a round fan shroud with a grille on top
L, Wd, Ht = 210.0, 84.0, 140.0
unit = []
unit.append(box("Skid", (0, -Wd / 2 + 6, 4), (L + 10, 8, 8), GALVDARK))
unit.append(box("Skid2", (0, Wd / 2 - 6, 4), (L + 10, 8, 8), GALVDARK))
unit.append(box("Body", (0, 0, 8 + Ht / 2), (L - 6, Wd - 6, Ht), GALVDARK))          # the dark inside behind the louvres
for sx in (-1, 1):
    for sy in (-1, 1):
        unit.append(box("Post", (sx * (L / 2 - 3), sy * (Wd / 2 - 3), 8 + Ht / 2), (6, 6, Ht), GALV))
for sy in (-1, 1):
    unit.append(box("RailT", (0, sy * (Wd / 2 - 2), 8 + Ht - 3), (L, 4, 6), GALV))
    unit.append(box("RailB", (0, sy * (Wd / 2 - 2), 11), (L, 4, 6), GALV))
    for k in range(int((Ht - 14) / 6)):                                                 # louvres, tipped down
        z = 17 + k * 6
        unit.append(box("Louvre", (0, sy * (Wd / 2 - 2.5), z), (L - 12, 0.6, 5.2), GALV, rot_x=math.radians(sy * 35)))
for sx in (-1, 1):
    unit.append(box("EndPanel", (sx * (L / 2 - 2), 0, 8 + Ht / 2), (2, Wd - 6, Ht - 4), GALV))
unit.append(box("Lid", (0, 0, 8 + Ht + 1), (L + 2, Wd + 2, 2), GALV))
for fx in (-L / 4, L / 4):
    shroud = lathe("Shroud", [(30, 0), (31, 0), (31, 9), (29.5, 10), (29, 1)], [GALV], segs=40, at=(fx, 0, 8 + Ht + 2))
    unit.append(shroud)
    unit.append(lathe("FanHub", [(0, 3), (5, 3), (4, 6), (0, 6.5)], [GALVDARK], segs=20, at=(fx, 0, 8 + Ht + 2)))
    unit.append(lathe("FanWell", [(0, 1), (29, 1)], [GALVDARK], segs=40, at=(fx, 0, 8 + Ht + 2)))
    for g in range(-5, 6):
        unit.append(box("Grille", (fx + g * 5.2, 0, 8 + Ht + 12), (0.8, 58 * math.sqrt(max(0.0, 1 - (g / 5.6) ** 2)), 0.8), GALV))
    unit.append(box("GrilleX", (fx, 0, 8 + Ht + 12.4), (58, 1.0, 0.8), GALV))
made.append(join("RoofAirUnit", unit))

# ---- a cowled roof vent: a pipe with a mushroom cap, 50 cm across, 80 tall
vent = lathe("Vent", [(0, 0), (16, 0), (16, 3), (13, 4), (13, 58), (22, 62), (25, 66), (24, 70), (14, 78), (0, 80)], [GALV], segs=40)
made.append(join("RoofVent", [vent]))

# ---- roof parapets: brick at true size (the texture tiles every 88 x 60 cm) under a stone coping, 46 cm in all
def parapet(name, length):
    wall = box("Brick", (0, 0, 20), (length, 20, 40), BRICK)
    me = wall.data
    uv = me.uv_layers.active or me.uv_layers.new()
    for poly in me.polygons:
        n = poly.normal
        for li in poly.loop_indices:
            co = me.vertices[me.loops[li].vertex_index].co / CM
            if abs(n.y) > 0.5:
                uv.data[li].uv = (co.x / 88.0, co.z / 60.0)
            elif abs(n.x) > 0.5:
                uv.data[li].uv = (co.y / 88.0, co.z / 60.0)
            else:
                uv.data[li].uv = (co.x / 88.0, co.y / 60.0)
    parts = [wall, box("Coping", (0, 0, 43), (length + 6, 28, 6), COPING)]
    for k in range(int(length // 100)):                          # joints between coping stones
        parts.append(box("Joint", (-length / 2 + 50 + k * 100, 0, 46.05), (0.8, 28.2, 0.2), material("CopingJoint", (0.2, 0.2, 0.19), 0.9)))
    return join(name, parts)


made.append(parapet("ParapetLong", 1400))
made.append(parapet("ParapetShort", 1000))


# ---- a lattice mast: three legs tapering from 34 to 18 cm apart, zigzag bracing, two arms; 380 cm (the beacon stays scripted)
def strut(a, b, r, mat):
    a, b = Vector(a) * CM, Vector(b) * CM
    d = b - a
    bpy.ops.mesh.primitive_cylinder_add(radius=r * CM, depth=d.length, vertices=8, location=(a + b) / 2)
    ob = bpy.context.active_object
    ob.rotation_euler = d.to_track_quat("Z", "Y").to_euler()
    ob.data.materials.append(mat)
    bpy.ops.object.transform_apply(location=True, rotation=True)
    return ob


def leg_at(i, z):
    half = 17.0 - 8.0 * z / 380.0
    a = 2 * math.pi * i / 3 + math.pi / 2
    return (half * math.cos(a), half * math.sin(a), z)


mast = []
for i in range(3):
    mast.append(strut(leg_at(i, 0), leg_at(i, 380), 1.4, GALVDARK))
    for k in range(9):
        z0, z1 = k * 42.0, (k + 1) * 42.0
        mast.append(strut(leg_at(i, z0), leg_at((i + 1) % 3, z1), 0.6, GALVDARK))
        mast.append(strut(leg_at(i, z1), leg_at((i + 1) % 3, z1), 0.6, GALVDARK))
for z, half in ((330, 60), (280, 40)):
    mast.append(strut((0, -half, z), (0, half, z), 1.0, GALVDARK))
    for sy in (-1, 1):
        mast.append(strut((0, sy * half, z), (0, sy * half, z - 14), 0.5, GALVDARK))   # a short whip at each end
mast.append(box("Foot", (0, 0, 2), (46, 46, 4), GALVDARK))
made.append(join("RoofMast", mast))

# ---- rugs: a 1 cm pile with the drawn pattern on top and a cream fringe at both short ends
def rug(name, length, width):
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 0, 1.0 * CM))
    top = bpy.context.active_object
    top.scale = (length * CM, width * CM, 1)
    bpy.ops.object.transform_apply(scale=True)
    top.data.materials.append(RUG)
    sol = top.modifiers.new("Pile", "SOLIDIFY")
    sol.thickness = 1.0 * CM
    bpy.ops.object.modifier_apply(modifier="Pile")
    parts = [top]
    for sx in (-1, 1):
        for i in range(int(width / 2.2)):
            y = -width / 2 + 1.1 + i * 2.2
            parts.append(box("Fr", (sx * (length / 2 + 3.0), y + 0.4 * math.sin(i * 1.7), 0.15), (6.0, 0.7, 0.3), FRINGE))
    return join(name, parts)


made.append(rug("RugBedroom", 430, 290))
made.append(rug("RugKitchen", 330, 230))

# ---- a four-panel door in a moulded architrave: opening 96 x 216, built facing -X on the wall (x 0)
OW, OH = 96.0, 216.0
door = [box("Leaf", (-1.2, 0, OH / 2), (2.4, OW - 4, OH - 2), DOORWOOD)]
for (py, pz, ph) in ((-21, 158, 92), (21, 158, 92), (-21, 50, 74), (21, 50, 74)):
    door.append(box("Field", (-3.6, py, pz), (2.6, 30, ph - 4), DOORWOOD))        # the raised field, 2.4 cm proud
    door.append(box("BevelT", (-2.9, py, pz + ph / 2 + 1.5), (1.0, 36, 2), DOORWOOD))
    door.append(box("BevelB", (-2.9, py, pz - ph / 2 - 1.5), (1.0, 36, 2), DOORWOOD))
    door.append(box("BevelL", (-2.9, py - 17.5, pz), (1.0, 2, ph + 6), DOORWOOD))
    door.append(box("BevelR", (-2.9, py + 17.5, pz), (1.0, 2, ph + 6), DOORWOOD))
for sy in (-1, 1):
    door.append(box("Arch", (-1.6, sy * (OW / 2 + 5), (OH + 10) / 2), (3.2, 10, OH + 10), SASH))
    door.append(box("Plinth", (-2.0, sy * (OW / 2 + 5), 11), (4.0, 11, 22), SASH))
door.append(box("ArchTop", (-1.6, 0, OH + 5), (3.2, OW + 20, 10), SASH))
door.append(box("ArchCap", (-2.6, 0, OH + 11), (5.2, OW + 26, 2.5), SASH))
door.append(lathe("Rose", [(0, 0), (3.0, 0), (3.0, 0.6), (0, 0.9)], [BRASS], segs=24))
door.append(lathe("Knob", [(0, 0.9), (1.0, 0.9), (1.0, 3.2), (2.6, 4.2), (2.8, 5.6), (2.0, 6.6), (0, 6.9)], [BRASS], segs=24))
door.append(box("Escutcheon", (-9, 0, 0.3), (6.0, 2.6, 0.6), BRASS))   # in the knob's frame: x becomes up
for part in door[-3:]:                                   # knob set: turned to face -X, 38 cm in from the hinge, 100 up
    part.data.transform(Matrix.Translation((-2.4 * CM, (OW / 2 - 12) * CM, 100 * CM)) @ Matrix.Rotation(math.radians(-90), 4, "Y"))
made.append(join("BedroomDoor", door))

for ob in made:
    export(ob)

if RENDER:
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.render.resolution_x, scene.render.resolution_y = 1400, 360
    x = 0.0
    for ob in made:
        lo = min(v.co.y for v in ob.data.vertices)
        hi = max(v.co.y for v in ob.data.vertices)
        ob.location.y = x - lo
        x += (hi - lo) + 0.15
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = x + 0.1
    scene.collection.objects.link(cam)
    cam.location = (-3.0, x / 2, 0.1)
    cam.rotation_euler = (math.radians(90), 0, math.radians(-90))
    scene.camera = cam
    scene.render.filepath = RENDER
    bpy.ops.render.render(write_still=True)
    hooks = made[-1]                       # and the hook rail from the side, to see the cloth's depth
    for ob in made[:-1]:
        ob.hide_render = True
    hooks.location.y = 0
    cam.data.ortho_scale = 1.3
    cam.location = (-0.3, -3.0, -0.4)
    cam.rotation_euler = (math.radians(90), 0, 0)
    scene.render.resolution_x, scene.render.resolution_y = 500, 600
    scene.render.filepath = RENDER.replace(".png", "_side.png")
    bpy.ops.render.render(write_still=True)
