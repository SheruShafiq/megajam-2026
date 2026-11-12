"""Model the film's furniture in Blender, by script, to replace the scaled boxes of AsCharged/Scripts/make_sets.py.

  blender --background --python Handoff/props/scripts/build_props.py -- --out Handoff/props [--only Bed,Wardrobe] [--sheet]

Everything here is written in Unreal's terms: centimetres, Unreal axes (+X forward, +Y right, +Z up), each prop
in its own frame with the origin at the middle of its footprint on the floor (z = 0 at its lowest point), and
+X the way the box it replaces ran in the set. Parts are bevelled boxes and cylinders, one material slot per
paint of make_sets.py (Wood, WoodDark, Linen, Brass, Black, Rug, ...). The conversion to Blender happens in one
place (to_blender): Blender (x, y, z) metres are Unreal (100x, -100y, 100z) centimetres (CLAUDE.md).

Style (the lead's brief): painted flats, silhouette first, bold proportions, soft bevels so edges catch light,
no textures. Each prop is exported as Handoff/props/meshes/SM_<Name>.glb and listed in manifest.json with its
size, slots, triangle count and the make_sets.py labels it replaces. Written during the jam (2026-11-12).
"""
import json
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = os.path.abspath(argv[argv.index("--out") + 1] if "--out" in argv else "Handoff/props")
ONLY = argv[argv.index("--only") + 1].split(",") if "--only" in argv else None
SHEET = "--sheet" in argv

# Flat colours for the contact sheet only (the game assigns its own material instances by slot name).
PALETTE = {
    "Dark": (0.035, 0.035, 0.04), "Black": (0.012, 0.012, 0.014), "Wood": (0.16, 0.085, 0.045),
    "WoodDark": (0.06, 0.035, 0.022), "Linen": (0.62, 0.58, 0.50), "Brass": (0.86, 0.60, 0.26),
    "Rug": (0.24, 0.045, 0.04), "Curtain": (0.13, 0.10, 0.09), "Glow_Warm": (1.0, 0.72, 0.40),
    "Glow_Night": (0.22, 0.36, 0.85), "Stone": (0.20, 0.21, 0.24), "StoneLight": (0.30, 0.31, 0.35),
}


# ---------------------------------------------------------------------------------------------- building parts
class Prop:
    def __init__(self, name):
        self.name = name
        self.parts = []          # (object, slot)

    def _material(self, slot):
        mat = bpy.data.materials.get(slot) or bpy.data.materials.new(slot)
        rgb = PALETTE.get(slot, (0.5, 0.5, 0.5))
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        return mat

    def _finish(self, obj, slot, bevel):
        obj.data.materials.append(self._material(slot))
        if bevel > 0:
            mod = obj.modifiers.new("Bevel", "BEVEL")
            mod.width = bevel / 100.0
            mod.segments = 2
            mod.limit_method = "ANGLE"
            mod.harden_normals = True
        self.parts.append(obj)
        return obj

    def box(self, slot, x0, x1, y0, y1, z0, z1, bevel=0.8):
        """An axis-aligned box from corner to corner, in cm, Unreal axes."""
        bpy.ops.mesh.primitive_cube_add(size=1.0)
        obj = bpy.context.active_object
        cx, cy, cz = (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2
        obj.location = to_blender((cx, cy, cz))
        obj.scale = (abs(x1 - x0) / 100.0, abs(y1 - y0) / 100.0, abs(z1 - z0) / 100.0)
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
        bevel = min(bevel, 0.45 * min(abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)))
        return self._finish(obj, slot, bevel)

    def cyl(self, slot, x, y, z0, z1, radius, sides=16, bevel=0.6, radius_top=None):
        """An upright cylinder (or a cone frustum with radius_top) standing on z0."""
        bpy.ops.mesh.primitive_cone_add(vertices=sides, radius1=radius / 100.0,
                                        radius2=(radius if radius_top is None else radius_top) / 100.0,
                                        depth=(z1 - z0) / 100.0)
        obj = bpy.context.active_object
        obj.location = to_blender((x, y, (z0 + z1) / 2))
        bevel = min(bevel, 0.45 * min(radius, (z1 - z0)))
        return self._finish(obj, slot, bevel)

    def sphere(self, slot, x, y, z, radius, segments=12):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=segments, ring_count=max(6, segments // 2), radius=radius / 100.0)
        obj = bpy.context.active_object
        obj.location = to_blender((x, y, z))
        return self._finish(obj, slot, 0)

    def rod_x(self, slot, x0, x1, y, z, radius, sides=12):
        """A horizontal round bar along X."""
        bpy.ops.mesh.primitive_cylinder_add(vertices=sides, radius=radius / 100.0, depth=(x1 - x0) / 100.0)
        obj = bpy.context.active_object
        obj.rotation_euler = (0.0, math.pi / 2, 0.0)
        obj.location = to_blender(((x0 + x1) / 2, y, z))
        bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)
        return self._finish(obj, slot, 0)

    def folds(self, slot, x0, x1, y, z0, z1, depth, count, thickness=1.0):
        """A hanging cloth: a sheet across X with count soft vertical folds, depth cm deep, facing +-Y."""
        bm = bmesh.new()
        steps = count * 8
        rows = 2
        verts = []
        for r in range(rows):
            z = z0 + (z1 - z0) * r / (rows - 1)
            row = []
            for i in range(steps + 1):
                t = i / steps
                x = x0 + (x1 - x0) * t
                # wider folds near the bottom: the cloth gathers at the top
                d = depth * (0.55 + 0.45 * (1 - r)) * 0.5 * (1 - math.cos(2 * math.pi * count * t))
                row.append(bm.verts.new(to_blender((x, y + d - depth / 2, z))))
            verts.append(row)
        for r in range(rows - 1):
            for i in range(steps):
                bm.faces.new((verts[r][i], verts[r][i + 1], verts[r + 1][i + 1], verts[r + 1][i]))
        mesh = bpy.data.meshes.new(self.name + "_cloth")
        bm.to_mesh(mesh)
        bm.free()
        obj = bpy.data.objects.new(self.name + "_cloth", mesh)
        bpy.context.scene.collection.objects.link(obj)
        mod = obj.modifiers.new("Thick", "SOLIDIFY")
        mod.thickness = thickness / 100.0
        for p in obj.data.polygons:
            p.use_smooth = True
        return self._finish(obj, slot, 0)

    def build(self):
        """Apply modifiers, join into one object named SM_<name>, origin at the footprint centre on the floor."""
        bpy.ops.object.select_all(action="DESELECT")
        for obj in self.parts:
            obj.select_set(True)
            bpy.context.view_layer.objects.active = obj
            for mod in list(obj.modifiers):
                bpy.ops.object.modifier_apply(modifier=mod.name)
        bpy.context.view_layer.objects.active = self.parts[0]
        bpy.ops.object.join()
        obj = bpy.context.active_object
        # Bake every part's place into the mesh, so the object's origin is the prop's: footprint centre, floor.
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        obj.name = obj.data.name = "SM_" + self.name
        # Join already merges parts that share a material (one datablock per paint), so each paint is one slot.
        lo = Vector((min(v.co.x for v in obj.data.vertices), min(v.co.y for v in obj.data.vertices), min(v.co.z for v in obj.data.vertices)))
        hi = Vector((max(v.co.x for v in obj.data.vertices), max(v.co.y for v in obj.data.vertices), max(v.co.z for v in obj.data.vertices)))
        # Report in Unreal cm (Blender y is Unreal -y).
        size = [round((hi.x - lo.x) * 100, 1), round((hi.y - lo.y) * 100, 1), round((hi.z - lo.z) * 100, 1)]
        centre = [round((hi.x + lo.x) * 50, 1), round(-(hi.y + lo.y) * 50, 1), round(lo.z * 100, 1)]
        tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
        return obj, {"size_cm": size, "footprint_centre_and_floor_cm": centre, "triangles": tris,
                     "slots": [m.name for m in obj.data.materials]}


def to_blender(p):
    return Vector((p[0] / 100.0, -p[1] / 100.0, p[2] / 100.0))


# ---------------------------------------------------------------------------------------------- the props
# Each function builds one prop in its own frame. "replaces" are make_sets.py labels; "place" is where the
# origin goes in the set (set-local cm) and the yaw, worked out from those boxes.
PROPS = {}


def prop(name, replaces, place, note=""):
    def wrap(fn):
        PROPS[name] = {"fn": fn, "replaces": replaces, "place": place, "note": note}
        return fn
    return wrap


@prop("Bed", ["Bedroom_BedFrame", "Bedroom_Mattress", "Bedroom_Pillow", "Bedroom_Headboard", "Bedroom_Blanket"],
      {"set": "BED", "at": [275, -240, 0], "yaw": 0},
      "224 x 164 x 144: the union of the five boxes. Headboard at +X, as in the set.")
def bed(p):
    # legs and the frame that holds the mattress
    for x in (-104, 96):
        for y in (-74, 74):
            p.box("WoodDark", x - 6, x + 6, y - 6, y + 6, 0, 16, 1.0)
    p.box("WoodDark", -110, 102, -82, 82, 16, 40, 1.5)                 # the frame, its rails
    for y in (-78, 78):                                                 # footboard: two posts and a rail,
        p.box("WoodDark", -112, -102, y - 4, y + 4, 0, 66, 1.2)        # lower than the mattress top + blanket
    p.box("WoodDark", -111, -103, -76, 76, 34, 52, 1.0)
    p.box("WoodDark", -112, -102, -82, 82, 52, 58, 1.5)                # its cap rail
    p.box("Linen", -102, 100, -77, 77, 38, 57, 4.0)                    # mattress, soft edges
    p.box("Linen", 58, 96, -58, 58, 56, 70, 5.0)                       # pillow
    p.box("Rug", -104, 22, -80, 80, 55, 61, 2.5)                       # blanket over the foot half
    p.box("Rug", -104, 22, -81.5, -79.5, 30, 60, 0.8)                  # and hanging down each side
    p.box("Rug", -104, 22, 79.5, 81.5, 30, 60, 0.8)
    p.box("WoodDark", 102, 112, -82, 82, 0, 136, 1.5)                  # headboard
    p.box("WoodDark", 100, 112, -84 + 2, 84 - 2, 136, 144, 2.0)        # its cap rail
    for y in (-50, 0, 50):                                              # three raised boards on its face
        p.box("WoodDark", 99, 102, y - 21, y + 21, 66, 126, 1.0)


@prop("Wardrobe", ["Bedroom_Wardrobe"], {"set": "BED", "at": [-150, -318, 0], "yaw": 0},
      "150 x 58 x 216, doors on the +Y face (into the room).")
def wardrobe(p):
    p.box("WoodDark", -72, 72, -27, 23, 0, 10, 1.0)                    # plinth, set back
    p.box("WoodDark", -73, 73, -29, 23, 10, 206, 1.2)                  # carcass
    p.box("WoodDark", -75, 75, -29, 27, 206, 216, 2.0)                 # cornice, the top
    for side in (-1, 1):                                                # two doors, a gap between
        x0, x1 = (1, 71) if side > 0 else (-71, -1)
        p.box("WoodDark", x0, x1, 23, 26, 14, 202, 1.0)
        p.box("WoodDark", x0 + 9, x1 - 9, 26, 27.5, 112, 190, 1.0)     # raised panel, upper
        p.box("WoodDark", x0 + 9, x1 - 9, 26, 27.5, 24, 100, 1.0)      # raised panel, lower
        p.box("Brass", side * 5 - 1.2, side * 5 + 1.2, 26.5, 29, 96, 122, 0.6)   # handle


@prop("Nightstand", ["Bedroom_Nightstand", "Bedroom_Shade"], {"set": "BED", "at": [410, -120, 0], "yaw": 0},
      "48 x 48, 99 high with its lamp. Drawer and knob on the -X face (toward the room). The shade keeps "
      "slot Glow_Warm.")
def nightstand(p):
    for x in (-19, 19):
        for y in (-19, 19):
            p.box("WoodDark", x - 3, x + 3, y - 3, y + 3, 0, 10, 0.8)
    p.box("WoodDark", -22, 22, -22, 22, 10, 56, 1.2)
    p.box("WoodDark", -24, 24, -24, 24, 56, 60, 1.2)                   # top
    p.box("WoodDark", -23.5, -22, -18, 18, 34, 52, 0.6)                # drawer front
    p.sphere("Brass", -24, 0, 43, 1.6)                                  # knob
    p.cyl("Brass", 2, 0, 60, 63, 7, 16)                                 # lamp foot
    p.cyl("Brass", 2, 0, 63, 75, 1.2, 8)                                # stem
    p.cyl("Glow_Warm", 2, 0, 73, 99, 13, 24, 0.5, radius_top=9)        # shade, a little tapered


@prop("Dresser", ["Bedroom_Dresser", "Bedroom_DresserTop"], {"set": "BED", "at": [140, 326, 0], "yaw": 0},
      "156 x 52 x 92 (the top overhangs the 150 x 46 body). Drawers on the -Y face (into the room).")
def dresser(p):
    p.box("WoodDark", -72, 72, -21, 21, 0, 6, 1.0)                     # plinth
    p.box("WoodDark", -75, 75, -23, 23, 6, 88, 1.2)                    # body
    p.box("Wood", -78, 78, -26, 26, 88, 92, 1.5)                       # top
    for i, (z0, z1) in enumerate(((10, 34), (37, 61), (64, 85))):      # three drawers, two knobs each
        p.box("WoodDark", -71, 71, -24.5, -23, z0, z1, 0.8)
        for x in (-38, 38):
            p.sphere("Brass", x, -25, (z0 + z1) / 2, 1.8)


@prop("Chair", ["Bedroom_Chair_Seat", "Bedroom_Chair_Leg_*", "Bedroom_Chair_Back"], {"set": "BED", "at": [392, 236, 0], "yaw": 200},
      "42 x 46 x 98, faces +X (the sitter looks along +X), as chair() builds it.")
def chair(p):
    for x in (-17, 17):
        for y in (-17, 17):
            p.box("WoodDark", x - 2, x + 2, y - 2, y + 2, 0, 41, 0.5)  # legs
    for y in (-17, 17):                                                 # side stretchers
        p.box("WoodDark", -17, 17, y - 1, y + 1, 12, 15, 0.4)
    p.box("WoodDark", -21, 21, -21, 21, 41, 46, 1.2)                   # seat
    for y in (-17, 17):                                                 # back posts, rising from the rear legs
        p.box("WoodDark", -21, -17, y - 2, y + 2, 46, 98, 0.6)
    for z in (60, 74, 88):                                              # three back rails
        p.box("WoodDark", -21.5, -18, -17, 17, z - 3, z + 3, 0.6)


@prop("DoorLeaf", ["Bedroom_Door", "Bedroom_Door_PanelTop", "Bedroom_Door_PanelLow", "Bedroom_Door_Knob"],
      {"set": "BED", "at": [-447, -150, 0], "yaw": 0},
      "96 wide, 216 high, 6 thick (X); raised panels and a knob on both faces, so 18 deep with the knobs.")
def door_leaf(p):
    p.box("Black", -3, 3, -48, 48, 0, 216, 0.8)
    for side in (-1, 1):
        s0, s1 = (3, 4.5) if side > 0 else (-4.5, -3)
        p.box("WoodDark", s0, s1, -33, 33, 112, 196, 1.0)              # upper panel
        p.box("WoodDark", s0, s1, -33, 33, 16, 92, 1.0)                # lower panel
        p.cyl("Brass", side * 6.5, 37, 0, 0, 1, 1) if False else None
        p.box("Brass", min(side * 3, side * 6), max(side * 3, side * 6), 36, 38, 101, 103, 0.3)   # spindle
        p.sphere("Brass", side * 7.5, 37, 102, 3.0)                    # knob


@prop("DoorFrame", ["Bedroom_DoorFrame_L", "Bedroom_DoorFrame_R", "Bedroom_DoorFrame_T"],
      {"set": "BED", "at": [-445, -150, 0], "yaw": 0},
      "10 deep x 112 wide x 226 high: jambs and head with a stepped edge (architrave).")
def door_frame(p):
    for side in (-1, 1):
        y = side * 52
        p.box("WoodDark", -5, 5, y - 4, y + 4, 0, 226, 1.0)
        p.box("WoodDark", -5, -3, y - 4 + side * -1, y + 4, 0, 222, 0.6) if False else None
    p.box("WoodDark", -5, 5, -56, 56, 218, 226, 1.2)
    for side in (-1, 1):                                                # stepped outer edge on both faces
        x0, x1 = (3, 5) if side > 0 else (-5, -3)
        p.box("WoodDark", x0, x1, -56, -54, 0, 226, 0.5)
        p.box("WoodDark", x0, x1, 54, 56, 0, 226, 0.5)


@prop("Window", ["Bedroom_Window_Pane", "Bedroom_Window_BarV", "Bedroom_Window_BarH"],
      {"set": "BED", "at": [-40, -339, 92], "yaw": 0},
      "160 wide (X) x 160 high; origin at the bottom middle of the frame (it hangs on a wall: place z is the "
      "frame's bottom, 92 in the bedroom). The pane keeps slot Glow_Night; the frame and bars WoodDark.")
def window(p):
    p.box("Glow_Night", -75, 75, -1.5, 1.5, 5, 155, 0)                 # the pane
    p.box("WoodDark", -80, 80, -3, 3, 0, 6, 0.8)                       # frame: bottom, top, sides
    p.box("WoodDark", -80, 80, -3, 3, 154, 160, 0.8)
    p.box("WoodDark", -80, -74, -3, 3, 0, 160, 0.8)
    p.box("WoodDark", 74, 80, -3, 3, 0, 160, 0.8)
    p.box("WoodDark", -2, 2, -2.5, 2.5, 5, 155, 0.5)                   # glazing bars, a cross
    p.box("WoodDark", -75, 75, -2.5, 2.5, 78, 82, 0.5)
    p.box("WoodDark", -84, 84, -3, 3, -4, 0, 1.0) if False else None


@prop("Curtains", ["Bedroom_Window_Rod", "Bedroom_Window_Curtain_L", "Bedroom_Window_Curtain_R"],
      {"set": "BED", "at": [-40, -342, 67], "yaw": 0},
      "246 wide rod with two gathered curtains, 194 high below it; origin at the bottom middle (place z 67). "
      "Cloth folds modelled by script, not generated.")
def curtains(p):
    p.rod_x("WoodDark", -123, 123, 0, 194, 1.6)
    for x in (-125, 125):
        p.sphere("WoodDark", x, 0, 194, 3.0)                            # finials
    for side in (-1, 1):
        x0, x1 = (95 - 19, 95 + 19) if side > 0 else (-95 - 19, -95 + 19)
        p.folds("Curtain", x0, x1, 0, 0, 191, 6.0, 3, 1.2)


# ---------------------------------------------------------------------------------------------- run
def main():
    meshes = os.path.join(OUT, "meshes")
    os.makedirs(meshes, exist_ok=True)
    manifest_path = os.path.join(OUT, "manifest.json")
    manifest = json.load(open(manifest_path)) if os.path.exists(manifest_path) else {}
    built = []
    for name, spec in PROPS.items():
        if ONLY and name not in ONLY:
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        p = Prop(name)
        spec["fn"](p)
        obj, info = p.build()
        path = os.path.join(meshes, "SM_%s.glb" % name)
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=True, export_yup=True,
                                  export_materials="EXPORT", export_apply=True)
        info.update({"file": "meshes/SM_%s.glb" % name, "replaces": spec["replaces"], "place": spec["place"], "note": spec["note"]})
        manifest[name] = info
        built.append(name)
        print("PROP %-11s size %s cm, origin offset %s, %d triangles, slots %s" % (
            name, info["size_cm"], info["footprint_centre_and_floor_cm"], info["triangles"], info["slots"]))
        if SHEET:
            render(obj, os.path.join(OUT, "sheet", "SM_%s.png" % name), info)
    with open(manifest_path, "w") as fh:
        json.dump(manifest, fh, indent=1)
    print("PROP built: " + ", ".join(built))


def render(obj, path, info):
    """A plain, lit three-quarter view of one prop (Workbench, flat material colours)."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.display.shading.show_cavity = True
    scene.display.shading.show_shadows = True
    scene.display.shading.background_type = "VIEWPORT"
    scene.display.shading.background_color = (0.11, 0.11, 0.12)
    scene.render.resolution_x = scene.render.resolution_y = 480
    scene.render.filepath = path
    size = max(info["size_cm"]) / 100.0
    cam_data = bpy.data.cameras.new("cam")
    cam_data.type = "ORTHO"
    cam_data.ortho_scale = size * 1.45
    cam = bpy.data.objects.new("cam", cam_data)
    scene.collection.objects.link(cam)
    centre = Vector((0, 0, info["size_cm"][2] / 200.0))
    # Unreal's view from the room: from -X and -Y of the prop, a little above (Blender -Y is Unreal +Y).
    eye = centre + Vector((-1.0, -0.8, 0.55)).normalized() * size * 3
    cam.location = eye
    cam.rotation_euler = (centre - eye).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    bpy.ops.render.render(write_still=True)


main()
