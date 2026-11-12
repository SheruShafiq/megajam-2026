"""Look at a generated character before spending on it: front, three-quarter, side, and close-ups of the face
and the right hand, textured, in plain studio light. Prints its size and triangle count.

  blender --background --python Handoff/art/scripts/look_glb.py -- <model.glb> <out_sheet.png>
"""
import os
import subprocess
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
bpy.context.view_layer.update()
pts = [o.matrix_world @ v.co for o in meshes for v in o.data.vertices]
lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
h = hi.z - lo.z
tris = sum(len(p.vertices) - 2 for o in meshes for p in o.data.polygons)
print("LOOK size %.3f x %.3f x %.3f (model units), %d triangles, %d objects" % (hi.x - lo.x, hi.y - lo.y, h, tris, len(meshes)))
scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
sh = scene.display.shading
sh.light, sh.color_type, sh.show_cavity = "STUDIO", "TEXTURE", False
sh.background_type, sh.background_color = "VIEWPORT", (0.13, 0.13, 0.14)
scene.render.resolution_x, scene.render.resolution_y = 420, 560
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
scene.collection.objects.link(cam)
scene.camera = cam
cam.data.type = "ORTHO"
mid = (lo + hi) / 2


def shot(name, target, direction, scale):
    cam.data.ortho_scale = scale
    cam.location = target + Vector(direction).normalized() * 6.0
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    path = os.path.join(os.path.dirname(os.path.abspath(dst)), "_look_%s.png" % name)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return path


# glTF imports with the model's front toward Blender -Y.
head = Vector((mid.x, mid.y, lo.z + h * 0.92))
hand_pts = [p for p in pts if p.x < mid.x - (hi.x - lo.x) * 0.3]   # the far -X side: one hand
hand = sum(hand_pts, Vector()) / max(len(hand_pts), 1) if hand_pts else mid
files = [shot("front", mid, (0, -1, 0), h * 1.1), shot("threequarter", mid, (-0.7, -1, 0.15), h * 1.1),
         shot("side", mid, (-1, 0, 0), h * 1.1), shot("face", head, (0.15, -1, 0.05), h * 0.16),
         shot("hand", hand, (0, -1, 0.1), h * 0.16)]
subprocess.run(["magick", "montage"] + files + ["-tile", "5x", "-geometry", "+3+3", "-background", "#222", dst], check=True)
print("LOOK sheet " + dst)
