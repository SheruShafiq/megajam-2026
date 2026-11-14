"""Blender 5.1, headless: the roof's stairhead, to replace the generated "brick hut" (his Nov 13 note: scaled to 4.2 m
so its 1.2 m door fits a man, it reads as a cottage). NOW.md's recommendation: a squat flat-roofed stairhead from the
house's own materials. Claude-side, Nov 14 night.

    blender -b --factory-startup --python Handoff/house/make_stairhead.py -- [--out Handoff/house/glb] [--render <dir>]

Unreal's numbers (cm, the level's x and y, z up); Blender metres = (x, -y, z) / 100, as make_house.py. The origin is
the middle of the footprint on the roof: place SM_Roof_Stairhead at the hut's spot, (390, -400, 0) in ROOF, yaw 0.
The door is in the +y face (toward the roof's open side, where the level's bulb and light already are), centred on x.
SM_Roof_StairheadDoor is the leaf alone, its origin on the hinge (the -x jamb), shut at yaw 0: swing it in the level.
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
opt = lambda f: args[args.index(f) + 1] if f in args else None
OUT, RENDER = opt("--out"), opt("--render")
HERE = os.path.dirname(os.path.abspath(__file__))
TEX = os.path.join(HERE, "tex")
CM = 0.01

W, D, H = 320.0, 220.0, 246.0      # footprint x by y, wall top
T = 24.0                           # wall thickness (a brick and a half)
DOOR_W, DOOR_H = 92.0, 206.0
FRONT = D / 2                      # the door's face, +y

MATS = {   # name: (picture, tile in metres, colour, roughness, metallic)
    "Brick": ("brick_soot.jpg", 1.8, None, 0.9, 0),
    "Coping": ("plaster.jpg", 2.0, (0.20, 0.20, 0.21), 0.85, 0),     # weathered concrete
    "Tar": (None, 1, (0.016, 0.016, 0.018), 0.7, 0),
    "Iron": (None, 1, (0.03, 0.034, 0.036), 0.55, 1),
    "DoorPaint": (None, 1, (0.035, 0.07, 0.06), 0.6, 0),            # old bottle-green paint on the iron leaf
    "Soot": (None, 1, (0.012, 0.011, 0.01), 0.95, 0),
}
_made = {}


def mat(name):
    if name in _made:
        return _made[name]
    pic, tile, rgb, rough, metal = MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Roughness"].default_value = rough
    p.inputs["Metallic"].default_value = metal
    if pic:
        tex = m.node_tree.nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(os.path.join(TEX, pic), check_existing=True)
        if rgb:   # tint a picture (the plaster as grey concrete)
            mix = m.node_tree.nodes.new("ShaderNodeMix")
            mix.data_type = "RGBA"
            mix.blend_type = "MULTIPLY"
            mix.inputs["Factor"].default_value = 1.0
            mix.inputs[7].default_value = (*[c * 1.3 for c in rgb], 1.0)
            m.node_tree.links.new(tex.outputs["Color"], mix.inputs[6])
            m.node_tree.links.new(mix.outputs[2], p.inputs["Base Color"])
        else:
            m.node_tree.links.new(tex.outputs["Color"], p.inputs["Base Color"])
    else:
        p.inputs["Base Color"].default_value = (*rgb, 1.0)
        m.diffuse_color = (*rgb, 1.0)
    _made[name] = (m, tile)
    return _made[name]


class Part:
    """One mesh built from boxes, each box with its own material, UVs by box projection at true scale."""

    def __init__(self, name):
        self.name, self.bm, self.mats = name, bmesh.new(), []

    def box(self, lo, hi, m):
        lo, hi = Vector(lo), Vector(hi)
        if m not in self.mats:
            self.mats.append(m)
        idx = self.mats.index(m)
        res = bmesh.ops.create_cube(self.bm, size=1.0)
        for v in res["verts"]:
            c = Vector((v.co.x + 0.5, v.co.y + 0.5, v.co.z + 0.5))
            p = Vector(lo[i] + (hi[i] - lo[i]) * c[i] for i in range(3))
            v.co = Vector((p.x * CM, -p.y * CM, p.z * CM))
        for f in {f for v in res["verts"] for f in v.link_faces}:
            f.material_index = idx

    def finish(self):
        bm = self.bm
        uv = bm.loops.layers.uv.new("UVMap")
        bm.normal_update()
        for f in bm.faces:
            n = f.normal
            tile = mat(self.mats[f.material_index])[1]
            ax = max(range(3), key=lambda i: abs(n[i]))
            for loop in f.loops:
                co = loop.vert.co
                u, v = {0: (co.y, co.z), 1: (co.x, co.z), 2: (co.x, co.y)}[ax]
                loop[uv].uv = (u / tile, v / tile)
        me = bpy.data.meshes.new(self.name)
        bm.to_mesh(me)
        bm.free()
        for m in self.mats:
            me.materials.append(mat(m)[0])
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        return ob


bpy.ops.wm.read_factory_settings(use_empty=True)
hut = Part("Roof_Stairhead")
x0, x1, y0, y1 = -W / 2, W / 2, -D / 2, D / 2
# walls: back, two sides, and the front in three pieces around the door
hut.box((x0, y0, 0), (x1, y0 + T, H), "Brick")
hut.box((x0, y0, 0), (x0 + T, y1, H), "Brick")
hut.box((x1 - T, y0, 0), (x1, y1, H), "Brick")
hut.box((x0 + T, y1 - T, 0), (-DOOR_W / 2, y1, H), "Brick")
hut.box((DOOR_W / 2, y1 - T, 0), (x1 - T, y1, H), "Brick")
hut.box((-DOOR_W / 2, y1 - T, DOOR_H + 18), (DOOR_W / 2, y1, H), "Brick")
# a concrete band a course under the roof, all round, so the top reads as built, not a box
for (a, b) in (((x0 - 2, y0 - 2), (x1 + 2, y0)), ((x0 - 2, y0 - 2), (x0, y1 + 2)), ((x1, y0 - 2), (x1 + 2, y1 + 2)), ((x0 - 2, y1), (x1 + 2, y1 + 2))):
    hut.box((a[0], a[1], H - 26), (b[0], b[1], H - 18), "Coping")
# concrete lintel over the door, a step in front of it, a plinth course along the foot of the walls
hut.box((-DOOR_W / 2 - 18, y1 - T - 1, DOOR_H), (DOOR_W / 2 + 18, y1 + 3, DOOR_H + 18), "Coping")
hut.box((-DOOR_W / 2 - 12, y1, 0), (DOOR_W / 2 + 12, y1 + 32, 13), "Coping")
for (a, b) in (((x0 - 3, y0 - 3), (x1 + 3, y0 + 2)), ((x0 - 3, y0 - 3), (x0 + 2, y1 + 3)), ((x1 - 2, y0 - 3), (x1 + 3, y1 + 3)),
               ((x0 - 3, y1 - 2), (-DOOR_W / 2, y1 + 3)), ((DOOR_W / 2, y1 - 2), (x1 + 3, y1 + 3))):
    hut.box((a[0], a[1], 0), (b[0], b[1], 22), "Coping")
# the flat roof: a concrete slab with a drip edge all round, tar on top, a low kerb
O = 12.0
hut.box((x0 - O, y0 - O, H), (x1 + O, y1 + O, H + 14), "Coping")
hut.box((x0 - O + 4, y0 - O + 4, H + 14), (x1 + O - 4, y1 + O - 4, H + 16), "Tar")
for (a, b) in (((x0 - O, y0 - O), (x1 + O, y0 - O + 8)), ((x0 - O, y1 + O - 8), (x1 + O, y1 + O)),
               ((x0 - O, y0 - O), (x0 - O + 8, y1 + O)), ((x1 + O - 8, y0 - O), (x1 + O, y1 + O))):
    hut.box((a[0], a[1], H + 14), (b[0], b[1], H + 22), "Coping")
# inside: dark, a landing and the first steps going down out of sight (the level's floor hides the rest)
hut.box((x0 + T, y0 + T, 0.5), (x1 - T, y1 - T, 1.5), "Soot")
for i in range(4):
    z = -18.0 * (i + 1)
    hut.box((x0 + T + 10, y0 + T, z), (x0 + T + 110, y1 - T - 40 - 28 * i, z + 18), "Soot")
# a vent pipe up the -x side and a gutter outlet with its downpipe at the back corner
for (cx, cy, z0, z1, r) in ((x0 - 9, 40, 0, H + 60, 5), (x1 - 20, y0 - 9, 0, H + 6, 4)):
    hut.box((cx - r, cy - r, z0), (cx + r, cy + r, z1), "Iron")
hut.box((x0 - 16, 40 - 9, H + 60), (x0 - 2, 40 + 9, H + 66), "Iron")          # the vent's cap
hut.box((x1 - 20 - 5, y0 - 14, H + 2), (x1 - 20 + 5, y0 + 2, H + 8), "Iron")   # the outlet through the kerb
# a lamp bracket over the door (the level's bulb hangs at z 222-234, x 390: 10 cm off the wall)
hut.box((-3, y1, DOOR_H + 28), (3, y1 + 16, DOOR_H + 32), "Iron")
hut.box((-7, y1 + 12, DOOR_H + 20), (7, y1 + 22, DOOR_H + 30), "Iron")
hut_ob = hut.finish()

leaf = Part("Roof_StairheadDoor")
lw, lh, lt = DOOR_W - 4, DOOR_H - 3, 5.0
leaf.box((0, -lt / 2, 1), (lw, lt / 2, lh), "DoorPaint")
for (u0, u1, v0, v1) in ((8, lw - 8, 18, 92), (8, lw - 8, 108, lh - 14)):     # two raised panels, both faces
    for s in (1, -1):
        leaf.box((u0, s * lt / 2, v0), (u1, s * (lt / 2 + 1.2), v1), "DoorPaint")
leaf.box((lw - 12, lt / 2, 98), (lw - 6, lt / 2 + 6, 104), "Iron")          # the handle
leaf.box((lw - 12, -lt / 2 - 6, 98), (lw - 6, -lt / 2, 104), "Iron")
for v in (24, lh - 30):                                                     # two strap hinges
    leaf.box((0, lt / 2, v), (34, lt / 2 + 1.5, v + 6), "Iron")
leaf_ob = leaf.finish()
leaf_ob.location = Vector((-DOOR_W / 2 + 2, -(FRONT - T / 2), 0)) * CM * Vector((1, 1, 1))   # shown shut, in its frame

if OUT:
    os.makedirs(OUT, exist_ok=True)
    for ob, name in ((hut_ob, "SM_Roof_Stairhead"), (leaf_ob, "SM_Roof_StairheadDoor")):
        keep = ob.location.copy()
        ob.location = (0, 0, 0)
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        path = os.path.join(OUT, name + ".glb")
        bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=True, export_yup=True, export_apply=True,
                                  export_materials="EXPORT", export_image_format="JPEG", export_image_quality=88)
        ob.location = keep
        print("MADE", name, len(ob.data.polygons), "faces", os.path.getsize(path) // 1024, "KB")

if RENDER:
    os.makedirs(RENDER, exist_ok=True)
    leaf_ob.rotation_euler = (0, 0, math.radians(-70))    # left open, as the level does
    leaf_ob.location = Vector((-DOOR_W / 2 + 2, -FRONT, 0)) * CM
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.resolution_x, sc.render.resolution_y = 1280, 800
    world = bpy.data.worlds.new("night")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.012, 0.016, 0.03, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 1.0
    sc.world = world
    ground = Part("Roof")
    ground.box((-900, -700, -10), (900, 700, 0), "Tar")
    ground.finish()
    moon = bpy.data.objects.new("moon", bpy.data.lights.new("moon", "SUN"))
    moon.data.energy, moon.data.color = 1.2, (0.6, 0.7, 1.0)
    moon.rotation_euler = (math.radians(55), 0, math.radians(150))
    bulb = bpy.data.objects.new("bulb", bpy.data.lights.new("bulb", "POINT"))
    bulb.data.energy, bulb.data.color, bulb.data.shadow_soft_size = 180, (1.0, 0.72, 0.42), 0.05
    bulb.location = (0, -(FRONT + 18) * CM, (DOOR_H + 16) * CM)
    for o in (moon, bulb):
        sc.collection.objects.link(o)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cam.data.lens = 35
    sc.collection.objects.link(cam)
    sc.camera = cam
    man = Part("ScaleMan")       # a 180 cm stand-in for scale only (not exported)
    man.box((240, 150, 0), (285, 178, 180), "Soot")
    man.finish()
    for tag, at, look in (("front", (2.6, -6.0, 1.6), (0.0, 0.0, 1.2)), ("side", (-6.2, -2.6, 1.7), (0.0, 0.0, 1.2))):
        cam.location = at
        d = Vector(look) - Vector(at)
        cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(RENDER, "stairhead_%s.png" % tag)
        bpy.ops.render.render(write_still=True)
