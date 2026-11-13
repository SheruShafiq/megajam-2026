"""Fit a generated mesh (Rodin GLB) to the place of the boxes it replaces, ready for Unreal.

  blender --background --python Handoff/props/scripts/fit_generated.py -- <in.glb> <out.glb> --name Bed
          --size 224 164 144 [--yaw 90] [--tall-end +x] [--tris 3000] [--slot Bed] [--render sheet.png]
          [--square] [--keep-above 0.88] [--keep-span y 0.0 0.72]

Steps, in order:
  1. join the model into one object, apply its transforms;
  1b. --keep-above f: keep only what lies above f of its height (the top slab of a desk, say), cut flat;
  1b'. --keep-span axis lo hi: keep only the part between fractions lo and hi of the model's extent along a
      Blender axis (as delivered, before any turn), cut flat: a run of cupboards without its sink end;
  1c. --square: turn it about the vertical so its footprint is the smallest rectangle (a model that came out
      standing a few degrees askew in plan is straightened before anything else);
  2. turn it about the vertical by --yaw degrees (Unreal yaw, counter-clockwise seen from above) so that its
     front or head points the way the set needs; with --tall-end +x the end of the longest axis that stands
     highest (a bed's headboard) is turned to Unreal +X automatically;
  3. scale each axis to the exact footprint and height (Unreal cm) of the boxes it replaces;
  4. put the origin at the middle of the footprint on the floor (z = 0 at its lowest point);
  5. reduce to about --tris triangles (Blender's collapse decimation; UVs and the generated texture are kept);
  6. name the one material slot --slot and export GLB (the route proven to arrive in Unreal at the right
     size: Blender metres become Unreal centimetres; Blender (x, y, z) is Unreal (x, -y, z)).
Prints the size, triangle count and how far each axis was stretched (a stretch far from 1.0 means the
generated shape had other proportions than the set's box: worth a look). Written during the jam (2026-11-12).
"""
import math
import sys

import bpy
from mathutils import Matrix, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]


def arg(name, n=1, default=None, cast=str):
    if name not in argv:
        return default
    i = argv.index(name)
    vals = [cast(v) for v in argv[i + 1:i + 1 + n]]
    return vals if n > 1 else vals[0]


name = arg("--name", default="Prop")
size = arg("--size", 3, cast=float)
yaw = arg("--yaw", default=0.0, cast=float)
tall_end = arg("--tall-end")
tris = arg("--tris", default=3000, cast=int)
slot = arg("--slot", default=name)
render_path = arg("--render")
square = "--square" in argv
keep_above = arg("--keep-above", default=None, cast=float)
keep_span = arg("--keep-span", 3)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
bpy.ops.object.select_all(action="DESELECT")
for o in meshes:
    o.select_set(True)
bpy.context.view_layer.objects.active = meshes[0]
if len(meshes) > 1:
    bpy.ops.object.join()
obj = bpy.context.active_object
for o in list(bpy.context.scene.objects):          # drop empties left by the importer, keep the mesh
    if o is not obj:
        bpy.data.objects.remove(o, do_unlink=True)
obj.parent = None
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
before = sum(len(p.vertices) - 2 for p in obj.data.polygons)


def bounds():
    xs = [v.co.x for v in obj.data.vertices]
    ys = [v.co.y for v in obj.data.vertices]
    zs = [v.co.z for v in obj.data.vertices]
    return Vector((min(xs), min(ys), min(zs))), Vector((max(xs), max(ys), max(zs)))


def turn(deg):
    # Unreal yaw +deg (counter-clockwise from above, Unreal is left-handed) is Blender rotation -deg about Z.
    obj.data.transform(Matrix.Rotation(math.radians(-deg), 4, "Z"))


if keep_above is not None:
    import bmesh
    lo, hi = bounds()
    cut = lo.z + (hi.z - lo.z) * keep_above
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(0, 0, cut),
                           plane_no=(0, 0, 1), clear_inner=True)
    bm.to_mesh(obj.data)
    bm.free()
    print("FIT kept above z %.3f (%.0f %% of the height)" % (cut, keep_above * 100))
if keep_span is not None:
    import bmesh
    axis = "xyz".index(keep_span[0])
    lo, hi = bounds()
    cuts = [lo[axis] + (hi[axis] - lo[axis]) * float(f) for f in keep_span[1:]]
    normal = [0, 0, 0]
    normal[axis] = 1
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=[cuts[0] if i == axis else 0 for i in range(3)],
                           plane_no=normal, clear_inner=True)
    bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=[cuts[1] if i == axis else 0 for i in range(3)],
                           plane_no=normal, clear_outer=True)
    bm.to_mesh(obj.data)
    bm.free()
    print("FIT kept %s from %.3f to %.3f" % (keep_span[0], cuts[0], cuts[1]))
if square:
    pts = [(v.co.x, v.co.y) for v in obj.data.vertices]
    best = None
    for tenth in range(0, 900):                     # 0 to 90 degrees in tenths
        a = math.radians(tenth / 10.0)
        c, s_ = math.cos(a), math.sin(a)
        xs = [x * c - y * s_ for x, y in pts]
        ys = [x * s_ + y * c for x, y in pts]
        area = (max(xs) - min(xs)) * (max(ys) - min(ys))
        if best is None or area < best[0]:
            best = (area, tenth / 10.0)
    if best[1] > 45.0:
        best = (best[0], best[1] - 90.0)            # the smaller turn that gives the same rectangle
    obj.data.transform(Matrix.Rotation(math.radians(best[1]), 4, "Z"))
    print("FIT squared: turned %.1f degrees in plan (Blender)" % best[1])
if tall_end:
    lo, hi = bounds()
    long_axis = 0 if (hi.x - lo.x) >= (hi.y - lo.y) else 1
    mid = (lo[long_axis] + hi[long_axis]) / 2
    top_pos = max(obj.data.vertices, key=lambda v: v.co.z).co
    # Which end (in Blender axes) is tall; Unreal +X is Blender +X.
    if long_axis == 0:
        turn_deg = 0.0 if top_pos.x > mid else 180.0
    else:  # Blender +Y is Unreal -Y: tall end at Blender +Y means Unreal -Y, which yaw +90 brings to +X
        turn_deg = 90.0 if top_pos.y > mid else -90.0
    turn(turn_deg)
    print("FIT tall end turned to +X by yaw %.0f" % turn_deg)
if yaw:
    turn(yaw)

lo, hi = bounds()
cur = hi - lo
want = Vector((size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
stretch = Vector((want.x / cur.x, want.y / cur.y, want.z / cur.z))
centre = Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))
obj.data.transform(Matrix.Diagonal((stretch.x, stretch.y, stretch.z, 1.0)) @ Matrix.Translation(-centre))

if before > tris:
    mod = obj.modifiers.new("Decimate", "DECIMATE")
    mod.ratio = tris / before
    mod.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=mod.name)
after = sum(len(p.vertices) - 2 for p in obj.data.polygons)
for m in obj.data.materials:
    if m:
        m.name = slot
        break
obj.name = obj.data.name = "SM_" + name
lo, hi = bounds()
print("FIT %s: size %.1f x %.1f x %.1f cm, %d -> %d triangles, stretch x %.2f y %.2f z %.2f, slots %s" % (
    name, (hi.x - lo.x) * 100, (hi.y - lo.y) * 100, (hi.z - lo.z) * 100, before, after,
    stretch.x, stretch.y, stretch.z, [m.name for m in obj.data.materials if m]))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=True, export_yup=True, export_materials="EXPORT")
print("FIT wrote " + dst)

if render_path:
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.display.shading.show_cavity = True
    scene.display.shading.background_type = "VIEWPORT"
    scene.display.shading.background_color = (0.11, 0.11, 0.12)
    scene.render.resolution_x = scene.render.resolution_y = 480
    scene.render.filepath = render_path
    big = max(size) / 100.0
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = big * 1.45
    scene.collection.objects.link(cam)
    c = Vector((0, 0, size[2] / 200.0))
    eye = c + Vector((-1.0, -0.8, 0.55)).normalized() * big * 3
    cam.location = eye
    cam.rotation_euler = (c - eye).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    bpy.ops.render.render(write_still=True)
