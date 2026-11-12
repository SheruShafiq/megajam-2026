"""Measure and photograph a body model (Blender, background): size, triangles, materials and textures, and plain
renders from the front, back, side and of the hands, for comparing incoming models.

  blender --background --python Handoff/anim/scripts/body_look.py -- <body.glb> <out_dir> [--height 1.70]

With --height the model is scaled to that height (feet on z = 0) for the renders and the numbers. Renders are
Workbench with the model's own texture, so painted-in light shows as it is. Written during the jam (2026-11-12).
"""
import json
import os
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], os.path.abspath(argv[1])   # absolute: Blender reads a relative render path against its own folder
height = float(argv[argv.index("--height") + 1]) if "--height" in argv else None
os.makedirs(out, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]


def bounds():
    co = [o.matrix_world @ v.co for o in meshes for v in o.data.vertices]
    return Vector([min(c[i] for c in co) for i in range(3)]), Vector([max(c[i] for c in co) for i in range(3)])


lo, hi = bounds()
raw = {"lo": list(lo), "hi": list(hi)}
if height:
    s = height / (hi.z - lo.z)
    for o in [o for o in bpy.context.scene.objects if o.parent is None]:
        o.scale = o.scale * s
        o.location = (o.location - Vector((0, 0, lo.z))) * s
    bpy.context.view_layer.update()
    lo, hi = bounds()
imgs = []
for o in meshes:
    for m in o.data.materials:
        if m and m.use_nodes:
            for n in m.node_tree.nodes:
                if n.type == "TEX_IMAGE" and n.image:
                    imgs.append([m.name, n.image.name, list(n.image.size)])
info = {"raw_bounds": raw, "lo": list(lo), "hi": list(hi), "objects": len(meshes),
        "vertices": sum(len(o.data.vertices) for o in meshes),
        "triangles": sum(len(p.vertices) - 2 for o in meshes for p in o.data.polygons),
        "materials": sorted({m.name for o in meshes for m in o.data.materials if m}), "images": imgs,
        "armature": any(o.type == "ARMATURE" for o in bpy.context.scene.objects)}
json.dump(info, open(os.path.join(out, "info.json"), "w"), indent=1)
print("LOOK", json.dumps(info))

scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
sh = scene.display.shading
sh.light, sh.color_type = "STUDIO", "TEXTURE"
sh.background_type, sh.background_color = "VIEWPORT", (0.55, 0.55, 0.57)
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
cam.data.type = "ORTHO"
scene.collection.objects.link(cam)
scene.camera = cam
c = (lo + hi) / 2
size = hi - lo
views = {"front": (Vector((0, -1, 0)), size.z * 1.05, c), "back": (Vector((0, 1, 0)), size.z * 1.05, c),
         "side": (Vector((1, 0, 0)), size.z * 1.05, c)}
# hands: the lowest third of the arms, both sides, from the front
hz = lo.z + size.z * 0.42
views["hands_front"] = (Vector((0, -1, 0)), size.x * 1.1, Vector((c.x, c.y, hz)))
views["head_front"] = (Vector((0, -1, 0)), size.z * 0.2, Vector((c.x, c.y, hi.z - size.z * 0.08)))
for name, (d, scale, at) in views.items():
    cam.data.ortho_scale = scale
    scene.render.resolution_x, scene.render.resolution_y = (800, 800) if name.startswith(("hands", "head")) else (600, 1000)
    cam.location = at + d * 5
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()   # camera up = world up
    scene.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)
print("LOOK renders in", out)

