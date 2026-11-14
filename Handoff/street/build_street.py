"""Assemble the walk-home street from the fitted Rodin pieces, in Blender, for the game later.

  blender --background --python Handoff/street/build_street.py -- [--shots] [--export]

Reads the fitted GLBs in Handoff/props/generated (SM_St*.glb new for the street, SM_StreetLamp, SM_Car ... from
Nov 12). Lays out one dark terraced street along +X: the bus stop at x = 0 (where Clyde steps off), a corner bar with
neon at about x = 50, his house closing the far end at x = 104. Writes
  Handoff/street/street.blend         the assembled scene (pieces instanced, ground, lights, sky, wires)
  Handoff/street/street_layout.json   every placement in UNREAL centimetres and yaw (x, -y, z of Blender), for make_sets.py
  Handoff/street/preview/*.png        frames from the player's eye (with --shots)
Ground, kerbs and wires are Blender stand-ins (flat dark materials), the sky is a world shader and the moon a lit
disc: all to be swapped for the engine's own. Nothing here is a finished texture. Written 2026-11-14 night.
"""
import json
import math
import os
import sys

import bpy
from mathutils import Vector

REPO = r"D:\code\UnrealGameJam"
GEN = os.path.join(REPO, "Handoff", "props", "generated")
OUT = os.path.join(REPO, "Handoff", "street")
ARGV = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []

# --- the layout: (piece, x metres, y metres, facing, extra) --------------------------------------------------------
# facing: 'S' faces the road from the north side (front toward -Y), 'N' from the south side, 'W' faces -X (the house
# at the far end), 'E' faces +X (the bus, cars along the road). Blender metres; the road runs along y = 0.
ROAD_HALF = 3.6
WALK = 3.0
Y_WALL = 7.2          # garden walls
Y_FRONT = 10.2        # house fronts
FACE = {"S": 0.0, "N": 180.0, "W": -90.0, "E": 90.0}   # Blender rotation about Z, degrees (front starts at -Y)
# the pieces whose generated front is not -Y after the fit get a fix here, from the first look at the plan
FIX = {}

L = []


def put(piece, x, y, face="S", z=0.0, rot=0.0, scale=1.0):
    L.append(dict(piece=piece, x=x, y=y, z=z, face=face, rot=rot, scale=scale))


def row(side, pieces, x0, gap=0.4):
    """Houses side by side along one side of the street; the pivot is the middle of each footprint."""
    sizes = {"StTerraceA": (11.0, 3.8), "StTerraceB": (11.0, 3.8), "StTerraceC": (9.0, 4.2)}
    x = x0
    for p in pieces:
        w, d = sizes[p]
        yc = (Y_FRONT + d / 2) * (1 if side == "N" else -1)
        put(p, x + w / 2, yc, "S" if side == "N" else "N")
        x += w + gap
    return x


# north side (houses on +Y look toward -Y)
row("N", ["StTerraceA", "StTerraceB", "StTerraceC"], 6.0)
row("N", ["StTerraceB", "StTerraceA", "StTerraceC", "StTerraceB"], 42.0)
# south side, the bar on the corner
row("S", ["StTerraceC", "StTerraceB"], 6.0)
put("StShopShut", 30.0, -(Y_FRONT + 1.9), "N")
row("S", ["StTerraceA"], 33.8)
put("StBarBuilding", 50.5, -(Y_FRONT + 3.0 - 0.6), "N")
row("S", ["StTerraceA", "StTerraceB", "StTerraceC"], 57.5)
# his house, closing the far end
put("StHomeEnd", 104.5, 0.0, "W")

# the bus and the stop
put("StBus", -1.0, -1.9, "E")
put("StBusShelter", 6.0, -(ROAD_HALF + 1.5), "N")
for dx in (-1.2, 11.2):
    put("StBollard", dx + 0.0, -(ROAD_HALF + 0.35), "N")
put("StBollard", 10.0, -(ROAD_HALF + 0.35), "N")
put("StBinBags", 12.5, -(ROAD_HALF + 1.2), "N")

# lamps, one every 15 m alternating sides, a curved one at the bar
for i, x in enumerate(range(4, 100, 15)):
    side = 1 if i % 2 == 0 else -1
    put("StreetLamp", x, side * (ROAD_HALF + 0.55), "S" if side > 0 else "N")
put("StLampB", 47.0, ROAD_HALF + 0.5, "S")
put("StLampB", 96.0, -(ROAD_HALF + 0.5), "N")

# trees in the pavement between lamps
for x, side in [(12, 1), (27, -1), (36, 1), (57, -1), (72, 1), (87, -1)]:
    put("StTreeStreet", x, side * (ROAD_HALF + 1.7), "S")

# kerb furniture
put("StPillarBox", 31.5, ROAD_HALF + 0.9, "S")
put("StHydrant", 24.0, -(ROAD_HALF + 0.5), "N")
put("StHydrant", 66.0, ROAD_HALF + 0.5, "S")
put("StBinBags", 66.5, ROAD_HALF + 1.6, "S")
put("Dustbin", 18.5, -(ROAD_HALF + 1.2), "N")
put("Dustbin", 38.5, ROAD_HALF + 1.4, "S")
put("Bench", 82.0, ROAD_HALF + 1.5, "S")
put("Bicycle", 20.0, ROAD_HALF + 2.3, "E")
put("StCat", 44.5, -(Y_WALL - 0.05), "N", z=1.15)

# parked cars and a van on both kerbs
put("StCarB", 18.0, -(ROAD_HALF - 1.1), "E")
put("Car", 31.0, ROAD_HALF - 1.1, "W")
put("StVan", 64.0, -(ROAD_HALF - 1.2), "E")
put("StCarB", 80.0, ROAD_HALF - 1.1, "W")
put("Car", 86.0, -(ROAD_HALF - 1.1), "E")

# the bar's pavement: tables, crates, a chalkboard, and the neon
BX = 50.5
put("StBarTable", BX - 3.2, -(ROAD_HALF + 1.4), "N")
put("StBarTable", BX + 0.4, -(ROAD_HALF + 1.4), "N")
put("StCrates", BX + 4.4, -(Y_FRONT - 0.7), "N")
put("StChalkboard", BX - 5.0, -(ROAD_HALF + 0.9), "N")
put("StNeonGlass", BX + 3.6, -(Y_FRONT - 0.2), "N", z=2.4, scale=2.0)
put("StNeonMoon", BX - 1.0, -(Y_FRONT - 0.1), "N", z=4.5)
put("StNeonArrow", BX + 0.3, -(Y_FRONT - 0.15), "N", z=3.0, scale=2.2)

# wall and railings along each frontage, with a gate by each door
for side, ysign in (("N", 1), ("S", -1)):
    for x in range(6, 95, 4):
        if side == "S" and 45 < x < 56:
            continue        # the bar has no front wall
        put("StWall", x + 2.0, ysign * Y_WALL, "S" if ysign > 0 else "N")
# the pole line on the north walk
POLES = [20.0, 55.0, 90.0]
for x in POLES:
    put("StPole", x, ROAD_HALF + 2.6, "S", scale=(0.45, 0.45, 1.0))

# background: second rows of houses and trees behind the gardens, and a closing row beyond his house
for side in (1, -1):
    x = -14.0
    k = 0
    while x < 125:
        name = ("StTerraceB", "StTerraceA", "StTerraceC")[k % 3]
        w = 9.0 if name == "StTerraceC" else 11.0
        put(name, x + w / 2, side * 33.0, "S" if side < 0 else "N")
        x += w + 1.5
        k += 1
    for tx in range(-10, 125, 11):
        put("StTreeStreet", tx + (3 if side > 0 else 0), side * 19.0, "S", scale=1.15)
y = -22.0
while y < 22:
    put("StTerraceC", 128.0, y + 4.5, "W")
    y += 10.5
for ty in (-14, 13):
    put("StTreeStreet", 112.0, ty, "S", scale=1.1)

PIECES = sorted({p["piece"] for p in L})


def clean():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = "METRIC"
    return sc


def import_piece(name):
    path = os.path.join(GEN, "SM_%s.glb" % name)
    if not os.path.exists(path):
        return None
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == "MESH"]
    if not meshes:
        return None
    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    obj = bpy.context.active_object
    obj.parent = None
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for o in new:
        if o is not obj and o.name in bpy.data.objects:
            bpy.data.objects.remove(o, do_unlink=True)
    obj.name = "SRC_" + name
    return obj


def flat_material(name, rgba, rough=0.9, emit=None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = rgba
    b.inputs["Roughness"].default_value = rough
    if emit:
        b.inputs["Emission Color"].default_value = emit[0]
        b.inputs["Emission Strength"].default_value = emit[1]
    return m


def glow_from_texture(obj, strength, threshold, mode="G"):
    """Make the bright parts of a piece's own texture (lit windows, neon tubes) emit; the dark stays dark."""
    for slot in obj.material_slots:
        m = slot.material
        if not m or not m.use_nodes:
            continue
        nt = m.node_tree
        bsdf = next((n for n in nt.nodes if n.type == "BSDF_PRINCIPLED"), None)
        if not bsdf:
            continue
        link = bsdf.inputs["Base Color"].links
        src = link[0].from_node if link else None
        if src is None:
            continue
        sock = link[0].from_socket
        bw = nt.nodes.new("ShaderNodeSeparateColor")
        bw.mode = "RGB" if mode == "G" else "HSV"
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = threshold
        ramp.color_ramp.elements[1].position = min(1.0, threshold + 0.2)
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        mix.blend_type = "MULTIPLY"
        mix.inputs[0].default_value = 1.0
        nt.links.new(sock, bw.inputs["Color"])
        if mode == "G":     # yellowness (green minus blue): lit windows glow, white render and red brick do not
            sub = nt.nodes.new("ShaderNodeMath")
            sub.operation = "SUBTRACT"
            sub.use_clamp = True
            nt.links.new(bw.outputs["Green"], sub.inputs[0])
            nt.links.new(bw.outputs["Blue"], sub.inputs[1])
            nt.links.new(sub.outputs["Value"], ramp.inputs["Fac"])
        else:
            nt.links.new(bw.outputs["Blue"], ramp.inputs["Fac"])
        nt.links.new(sock, mix.inputs[6])
        nt.links.new(ramp.outputs["Color"], mix.inputs[7])
        nt.links.new(mix.outputs[2], bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = strength


GLOW = {  # piece: (strength, threshold, mode): G = lit windows (green channel), V = neon (brightest channel)
    "StTerraceA": (2.2, 0.18, "G"), "StTerraceB": (2.2, 0.18, "G"), "StTerraceC": (2.2, 0.18, "G"),
    "StHomeEnd": (2.8, 0.18, "G"), "StBarBuilding": (0.8, 0.18, "G"), "StBus": (1.2, 0.18, "G"),
    "StNeonGlass": (9.0, 0.35, "V"), "StNeonMoon": (9.0, 0.35, "V"), "StNeonArrow": (9.0, 0.35, "V"),
}


def tex_material(name, folder, tile_m, tint, rough):
    """A ground material from a generated tiling picture (fal z-image tiling), laid in world space every tile_m."""
    import glob
    path = glob.glob(os.path.join(REPO, "generated", "fal", folder, "00_*.png"))[0]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes["Principled BSDF"]
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    mp = nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (1.0 / tile_m, 1.0 / tile_m, 1.0)
    img = nt.nodes.new("ShaderNodeTexImage")
    img.image = bpy.data.images.load(path)
    mul = nt.nodes.new("ShaderNodeMix")
    mul.data_type = "RGBA"
    mul.blend_type = "MULTIPLY"
    mul.inputs[0].default_value = 1.0
    mul.inputs[7].default_value = tint
    nt.links.new(geo.outputs["Position"], mp.inputs["Vector"])
    nt.links.new(mp.outputs["Vector"], img.inputs["Vector"])
    nt.links.new(img.outputs["Color"], mul.inputs[6])
    nt.links.new(mul.outputs[2], b.inputs["Base Color"])
    b.inputs["Roughness"].default_value = rough
    return m


def build_ground(sc):
    asphalt = tex_material("Asphalt", "street_asphalt", 3.0, (0.16, 0.16, 0.18, 1), 0.35)
    paving = tex_material("Paving", "street_paving", 1.2, (0.12, 0.12, 0.13, 1), 0.7)
    soil = tex_material("GardenSoil", "street_garden", 2.0, (0.45, 0.45, 0.45, 1), 1.0)
    L0, L1 = -16.0, 112.0

    def box(name, x0, x1, y0, y1, z0, z1, mat):
        bpy.ops.mesh.primitive_cube_add()
        o = bpy.context.active_object
        o.name = name
        o.scale = ((x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2)
        o.location = ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)
        o.data.materials.append(mat)
        return o

    box("Road", L0, L1, -ROAD_HALF, ROAD_HALF, -0.3, 0.0, asphalt)
    for s in (1, -1):
        a, b = sorted((s * ROAD_HALF, s * (ROAD_HALF + WALK)))
        box("Pavement_%s" % ("N" if s > 0 else "S"), L0, L1, a, b, -0.3, 0.14, paving)
        a, b = sorted((s * (ROAD_HALF + WALK), s * 16.0))
        box("Gardens_%s" % ("N" if s > 0 else "S"), L0, L1, a, b, -0.3, 0.05, soil)
    box("EndPaving", 96.0, 106.0, -ROAD_HALF - WALK, ROAD_HALF + WALK, -0.3, 0.12, paving)
    box("HomePath", 99.0, 104.0, -1.0, 1.0, -0.3, 0.13, paving)


def build_lights(sc):
    # the moon: a cold sun low over the roofs at the far end, a lit disc far off in the same direction
    sun = bpy.data.lights.new("Moon", "SUN")
    sun.energy = 0.9
    sun.color = (0.55, 0.68, 1.0)
    sun.angle = math.radians(1.5)
    so = bpy.data.objects.new("Moon", sun)
    dirn = Vector((0.82, 0.38, 0.42)).normalized()                 # toward the moon: ahead, left, 25 degrees up
    so.rotation_euler = (-dirn).to_track_quat("-Z", "Y").to_euler()
    bpy.context.collection.objects.link(so)
    moon_pos = dirn * 520
    bpy.ops.mesh.primitive_uv_sphere_add(radius=9.0, location=moon_pos)
    mo = bpy.context.active_object
    mo.name = "MoonDisc"
    mo.data.materials.append(flat_material("MoonMat", (0.9, 0.93, 1, 1), 1, emit=((0.8, 0.88, 1, 1), 6.0)))
    # warm lamps and cool neon spill
    for o in [o for o in L if o["piece"] in ("StreetLamp",)]:
        add_point("Lamp", (o["x"], o["y"], 4.0), (1.0, 0.72, 0.38), 1400, 14.0)
    for o in [o for o in L if o["piece"] == "StLampB"]:
        add_point("LampB", (o["x"] + (-0.8 if o["y"] > 0 else 0.8), o["y"] * 0.55, 5.0), (1.0, 0.72, 0.38), 1600, 15.0)
    add_point("NeonPink", (BX + 3.6, -(Y_FRONT - 2.0), 2.8), (1.0, 0.2, 0.6), 450, 6.0)
    add_point("NeonBlue", (BX - 1.0, -(Y_FRONT - 1.0), 4.4), (0.2, 0.5, 1.0), 700, 6.0)
    add_point("NeonRed", (BX + 0.3, -(Y_FRONT - 1.0), 3.3), (1.0, 0.25, 0.1), 600, 6.0)
    add_point("BarWindows", (BX, -(Y_FRONT - 2.2), 1.6), (1.0, 0.65, 0.25), 220, 8.0)
    add_point("HomeWindow", (101.5, 0.0, 5.0), (1.0, 0.7, 0.35), 500, 8.0)
    add_point("BusInterior", (-1.0, -1.9, 2.0), (1.0, 0.85, 0.55), 400, 8.0)


def add_point(name, loc, col, watts, radius):
    li = bpy.data.lights.new(name, "POINT")
    li.energy = watts
    li.color = col
    li.shadow_soft_size = 0.15
    li.use_custom_distance = True
    li.cutoff_distance = radius * 1.6
    o = bpy.data.objects.new(name, li)
    o.location = loc
    bpy.context.collection.objects.link(o)


def build_sky(sc):
    w = bpy.data.worlds.new("NightSky")
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new("ShaderNodeOutputWorld")
    bg = nt.nodes.new("ShaderNodeBackground")
    texc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    vor = nt.nodes.new("ShaderNodeTexVoronoi")
    vor.voronoi_dimensions = "3D"
    vor.feature = "F1"
    vor.inputs["Scale"].default_value = 260.0
    vor.inputs["Randomness"].default_value = 1.0
    starramp = nt.nodes.new("ShaderNodeValToRGB")
    starramp.color_ramp.elements[0].position = 0.0
    starramp.color_ramp.elements[0].color = (1, 1, 1, 1)
    starramp.color_ramp.elements[1].position = 0.045
    starramp.color_ramp.elements[1].color = (0, 0, 0, 1)
    add = nt.nodes.new("ShaderNodeMix")
    add.data_type = "RGBA"
    add.blend_type = "ADD"
    add.inputs[0].default_value = 1.0
    mul = nt.nodes.new("ShaderNodeMix")
    mul.data_type = "RGBA"
    mul.blend_type = "MULTIPLY"
    mul.inputs[0].default_value = 1.0
    mul.inputs[7].default_value = (6, 6, 6, 1)
    ramp.color_ramp.elements[0].position = 0.0
    ramp.color_ramp.elements[0].color = (0.012, 0.016, 0.03, 1)      # horizon glow of the town
    ramp.color_ramp.elements[1].position = 0.7
    ramp.color_ramp.elements[1].color = (0.002, 0.004, 0.012, 1)     # zenith
    nt.links.new(texc.outputs["Generated"], sep.inputs[0])
    nt.links.new(sep.outputs["Z"], ramp.inputs["Fac"])
    nt.links.new(texc.outputs["Generated"], vor.inputs["Vector"])
    nt.links.new(vor.outputs["Distance"], starramp.inputs["Fac"])
    nt.links.new(starramp.outputs["Color"], mul.inputs[6])
    nt.links.new(ramp.outputs["Color"], add.inputs[6])
    nt.links.new(mul.outputs[2], add.inputs[7])
    nt.links.new(add.outputs[2], bg.inputs["Color"])
    nt.links.new(bg.outputs["Background"], out.inputs["Surface"])


def build_wires(sc):
    mat = flat_material("Wire", (0.01, 0.01, 0.01, 1), 0.6)
    ys = ROAD_HALF + 2.6
    pts = [(x, ys) for x in POLES]
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        for off, z0 in ((-0.55, 7.3), (0.0, 7.45), (0.55, 7.3)):
            cu = bpy.data.curves.new("wire", "CURVE")
            cu.dimensions = "3D"
            cu.bevel_depth = 0.012
            sp = cu.splines.new("BEZIER")
            sp.bezier_points.add(2)
            a, m, b = sp.bezier_points
            a.co = (x0, y0 + off, z0)
            b.co = (x1, y1 + off, z0)
            m.co = ((x0 + x1) / 2, (y0 + y1) / 2 + off, z0 - 1.1)
            for p in sp.bezier_points:
                p.handle_left_type = p.handle_right_type = "AUTO"
            ob = bpy.data.objects.new("Wire", cu)
            ob.data.materials.append(mat)
            bpy.context.collection.objects.link(ob)


def place_all(sc):
    srcs = {}
    for name in PIECES:
        o = import_piece(name)
        if o is None:
            print("MISSING piece", name)
            continue
        if name in GLOW:
            glow_from_texture(o, *GLOW[name])
        srcs[name] = o
    coll = bpy.data.collections.new("Street")
    sc.collection.children.link(coll)
    layout = []
    for e in L:
        src = srcs.get(e["piece"])
        if src is None:
            continue
        o = bpy.data.objects.new("%s_%02d" % (e["piece"], len(layout)), src.data)
        o.location = (e["x"], e["y"], e["z"])
        rotdeg = FACE[e["face"]] + e["rot"] + FIX.get(e["piece"], 0.0)
        o.rotation_euler = (0, 0, math.radians(rotdeg))
        sc3 = e["scale"] if isinstance(e["scale"], tuple) else (e["scale"],) * 3
        o.scale = sc3
        coll.objects.link(o)
        layout.append({"piece": e["piece"], "x_cm": round(e["x"] * 100, 1), "y_cm": round(-e["y"] * 100, 1),
                       "z_cm": round(e["z"] * 100, 1), "yaw_deg": round(-rotdeg, 1), "scale": list(sc3)})
    for o in srcs.values():                    # the sources stay as the instances' data; hide the original
        o.hide_set(True)
        o.hide_render = True
    json.dump(layout, open(os.path.join(OUT, "street_layout.json"), "w"), indent=1)
    print("PLACED", len(layout), "of", len(L), "pieces;", len(srcs), "distinct")
    return layout


def camera(name, loc, target, lens=24):
    cam = bpy.data.cameras.new(name)
    cam.lens = lens
    cam.sensor_width = 36
    o = bpy.data.objects.new(name, cam)
    o.location = loc
    d = Vector(target) - Vector(loc)
    o.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    bpy.context.collection.objects.link(o)
    return o


def shots(sc):
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.resolution_x, sc.render.resolution_y = 1600, 900
    sc.eevee.taa_render_samples = 48
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.exposure = 1.2
    os.makedirs(os.path.join(OUT, "preview"), exist_ok=True)
    views = {
        "01_from_the_bus": ((1.5, -1.5, 1.65), (60, 1.0, 3.0), 24),
        "02_walking_by_the_bar": ((40.0, 0.5, 1.65), (62, -3.0, 3.0), 24),
        "03_the_bar_close": ((42.0, -3.4, 1.65), (50.5, -9.8, 3.2), 32),
        "04_the_far_end": ((88.0, 0.0, 1.65), (104.5, 0.0, 4.0), 24),
        "05_looking_back_at_the_bus": ((30.0, 1.0, 1.7), (-1.0, -2.0, 1.8), 28),
        "06_opening_off_the_bus": ((-13.0, -7.8, 2.1), (28.0, 0.5, 2.2), 26),
        "00_plan": ((52, 0, 120), (52, 0, 0), 20),
    }
    for nm, (loc, tgt, lens) in views.items():
        c = camera(nm, loc, tgt, lens)
        sc.camera = c
        if nm == "00_plan":
            c.data.type = "ORTHO"
            c.data.ortho_scale = 135
            sc.render.resolution_x, sc.render.resolution_y = 2400, 1000
            sc.view_settings.exposure = 3.0
        else:
            sc.render.resolution_x, sc.render.resolution_y = 1600, 900
            sc.view_settings.exposure = 1.2
        sc.render.filepath = os.path.join(OUT, "preview", nm + ".png")
        bpy.ops.render.render(write_still=True)
        print("RENDERED", nm)


def main():
    sc = clean()
    build_ground(sc)
    build_wires(sc)
    place_all(sc)
    build_lights(sc)
    build_sky(sc)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "street.blend"))
    if "--shots" in ARGV:
        shots(sc)
    if "--export" in ARGV:
        bpy.ops.object.select_all(action="DESELECT")
        for o in bpy.data.objects:
            o.select_set(o.type == "MESH" and not o.hide_render)
        bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, "street_assembled.glb"), export_format="GLB",
                                  use_selection=True, export_yup=True, export_materials="EXPORT")


main()
