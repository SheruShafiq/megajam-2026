"""Model the three things the fighters hold, from plain boxes, and export each as a GLB.

  blender --background --python AsCharged/Scripts/blender/make_props.py -- <out_dir>

Every prop is built in "grip space", the frame the game attaches to a hand:
  origin = the centre of the fist, +X = out of the thumb side of the fist, +Z = along the fingers.
  Sword:          blade along +X, cutting edge toward +Z.
  SheathedSword:  held by the scabbard just under the guard; the handle points +X, the scabbard runs -X.
  Pistol:         barrel along +Z (the way the fingers point), top of the gun toward +X.
Our own shapes: flat, few colours. Written during the jam (2026-11-12).
"""
import os
import sys

import bmesh
import bpy
from mathutils import Vector

out_dir = sys.argv[sys.argv.index("--") + 1]
os.makedirs(out_dir, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)


def material(name, rgb, rough=0.6, metal=0.0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (rgb[0], rgb[1], rgb[2], 1.0)
    bsdf.inputs["Roughness"].default_value = rough
    bsdf.inputs["Metallic"].default_value = metal
    return mat


STEEL = material("Steel", (0.72, 0.74, 0.78), 0.32, 1.0)
BLACK = material("Lacquer", (0.025, 0.025, 0.03), 0.35)
WRAP = material("Wrap", (0.30, 0.035, 0.03), 0.8)
BRASS = material("Brass", (0.55, 0.42, 0.18), 0.45, 1.0)
GUN = material("Gunmetal", (0.07, 0.075, 0.085), 0.42, 0.85)


def build(name, parts):
    """parts: list of (material, x0, x1, y_size, z0, z1[, taper]) boxes in metres. taper cuts the far-x, low-z corner."""
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    bm = bmesh.new()
    mats = []
    for part in parts:
        mat, x0, x1, ysize, z0, z1 = part[:6]
        taper = part[6] if len(part) > 6 else 0.0
        if mat not in mats:
            mats.append(mat)
        index = mats.index(mat)
        corners = [Vector((x, y, z)) for x in (x0, x1) for y in (-ysize / 2, ysize / 2) for z in (z0, z1)]
        verts = [bm.verts.new(c) for c in corners]
        if taper:
            for v in verts:
                if abs(v.co.x - x1) < 1e-9 and abs(v.co.z - z0) < 1e-9:
                    v.co.x -= taper       # the spine side of the tip is cut back: a single-edged point
        # corner order: (x0,-y,z0) (x0,-y,z1) (x0,+y,z0) (x0,+y,z1) (x1,-y,z0) (x1,-y,z1) (x1,+y,z0) (x1,+y,z1)
        for quad in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)):
            face = bm.faces.new([verts[i] for i in quad])
            face.material_index = index
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    for mat in mats:
        mesh.materials.append(mat)
    return obj


# Sword: fist centred on the handle, a hand's width under the guard.
build("Sword", [
    (WRAP, -0.150, 0.095, 0.024, -0.016, 0.016),
    (BRASS, -0.162, -0.150, 0.028, -0.019, 0.019),
    (BRASS, 0.095, 0.107, 0.060, -0.036, 0.036),
    (STEEL, 0.107, 0.880, 0.006, -0.014, 0.017, 0.085),
])

# Sheathed sword: fist on the scabbard just under the guard; handle forward (+X), scabbard behind.
build("SheathedSword", [
    (BLACK, -0.760, 0.060, 0.026, -0.021, 0.021),
    (WRAP, -0.090, -0.050, 0.031, -0.025, 0.025),
    (BRASS, -0.772, -0.760, 0.028, -0.023, 0.023),
    (BRASS, 0.060, 0.072, 0.060, -0.036, 0.036),
    (WRAP, 0.072, 0.320, 0.024, -0.016, 0.016),
    (BRASS, 0.320, 0.332, 0.028, -0.019, 0.019),
])

# Pistol: grip in the fist, barrel along the fingers (+Z), top of the slide toward +X.
build("Pistol", [
    (GUN, -0.085, 0.030, 0.030, -0.030, 0.012),
    (GUN, 0.030, 0.068, 0.032, -0.045, 0.165),
    (BRASS, 0.062, 0.070, 0.008, 0.145, 0.160),
    (GUN, 0.004, 0.012, 0.010, 0.012, 0.060),
    (GUN, 0.004, 0.030, 0.010, 0.056, 0.064),
])

# Gavel: the handle runs out of the thumb side of the fist (+X), the head sits at its end.
build("Gavel", [
    (WRAP, -0.060, 0.200, 0.022, -0.011, 0.011),
    (BLACK, 0.200, 0.262, 0.056, -0.066, 0.066),
    (BRASS, 0.196, 0.266, 0.060, -0.010, 0.010),
])

for name in ("Sword", "SheathedSword", "Pistol", "Gavel"):
    bpy.ops.object.select_all(action="DESELECT")
    obj = bpy.data.objects[name]
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    path = os.path.join(out_dir, name + ".glb")
    bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=True, export_yup=True, export_materials="EXPORT")
    print("PROP wrote", path)
