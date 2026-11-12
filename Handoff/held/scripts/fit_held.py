"""Fit a generated weapon (Rodin GLB) into the game's grip space, replacing a make_props.py box model.

  blender --background --python Handoff/held/scripts/fit_held.py -- <in.glb> <out.glb> --name Sword
          --bounds x0 x1 y0 y1 z0 z1 --long x [--guard-side -x | --head-side +x] [--tris 2500] [--render pic.png]

Grip space (make_props.py): origin = the centre of the fist, +X out of the thumb side, +Z along the fingers; numbers
here are Blender metres, as make_props.py writes them (the GLB route turns them into Unreal cm, y mirrored).
Steps: join the model; turn it so its longest extent lies along --long and its thinnest along Y (a blade's flat);
find its "guard" (the slice of the long axis with the widest cross-section) and put that end on the requested side
(for a sword the guard sits near the handle, so the shorter run from the guard goes to -X); scale each axis to the
exact bounds of the box model it replaces; decimate; one material slot named --name; export GLB.
Prints the stretch per axis (far from 1.0 means the generated proportions differ) for a look before trusting it.
Written during the jam (2026-11-12).
"""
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


name = arg("--name", default="Held")
b = arg("--bounds", 6, cast=float)
long_axis = "xyz".index(arg("--long", default="x"))
guard_side = arg("--guard-side")
head_side = arg("--head-side")
tris = arg("--tris", default=2500, cast=int)
render = arg("--render")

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
if "--drop-plates" in argv:
    # a generator sometimes adds a stand or a sound block (a flat plate) to a hand-held thing: split the loose parts
    # and drop every part shaped like a plate (thinnest side under a fifth of the middle, middle over half the longest)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.separate(type="LOOSE")
    bpy.ops.object.mode_set(mode="OBJECT")
    parts = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    keep = []
    dims = {}
    for o in parts:
        co = [v.co for v in o.data.vertices]
        dims[o.name] = sorted(max(c[i] for c in co) - min(c[i] for c in co) for i in range(3))
    platey = {n for n, d in dims.items() if d[0] < 0.2 * d[1] and d[1] > 0.5 * d[2] and len(bpy.data.objects[n].data.vertices) > 30}
    longest_solid = max(d[2] for n, d in dims.items() if n not in platey)
    for o in parts:
        co = [v.co for v in o.data.vertices]
        d = dims[o.name]
        # only a plate longer than the thing itself is a stand or a block (a flat ring, like a brass band, is shorter)
        plate = o.name in platey and d[2] > longest_solid
        if len(co) < 10:   # stray specks (a handful of loose triangles) also go: they fake a wide end
            bpy.data.objects.remove(o, do_unlink=True)
            continue
        print("HELD part %s: %d verts, dims %.3f %.3f %.3f%s" % (o.name, len(co), d[0], d[1], d[2], "  PLATE, dropped" if plate else ""))
        if plate:
            bpy.data.objects.remove(o, do_unlink=True)
        else:
            keep.append(o)
    bpy.ops.object.select_all(action="DESELECT")
    for o in keep:
        o.select_set(True)
    bpy.context.view_layer.objects.active = keep[0]
    if len(keep) > 1:
        bpy.ops.object.join()
    obj = bpy.context.active_object
for o in list(bpy.context.scene.objects):
    if o is not obj:
        bpy.data.objects.remove(o, do_unlink=True)
obj.parent = None
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
me = obj.data


def extents():
    co = [v.co for v in me.vertices]
    lo = Vector([min(c[i] for c in co) for i in range(3)])
    hi = Vector([max(c[i] for c in co) for i in range(3)])
    return lo, hi


# 1. Axis order: source axes sorted by extent; longest -> long_axis, thinnest -> Y, middle -> the remaining one.
lo, hi = extents()
size = hi - lo
order = sorted(range(3), key=lambda i: size[i])          # thin, middle, long
thin, middle, longest = order
target = [None, None, None]
target[longest] = long_axis
target[thin] = 1
target[middle] = ({0, 1, 2} - {long_axis, 1}).pop()
perm = Matrix.Identity(3)
for src_axis, dst_axis in enumerate(target):
    for k in range(3):
        perm[dst_axis][k] = 1.0 if k == src_axis else 0.0
if perm.determinant() < 0:                                 # keep it a rotation: flip the thin axis
    perm[1] = -perm[1]
me.transform(perm.to_4x4())

# 2. Which end: the slice of the long axis with the widest cross-section (a guard, a gavel head).
lo, hi = extents()
L = long_axis
bins = 40
width = [0.0] * bins
ctr = (lo + hi) / 2   # measured about the cross-section's centre, so an off-centre model does not fake a wide end
for v in me.vertices:
    t = (v.co[L] - lo[L]) / max(hi[L] - lo[L], 1e-9)
    k = min(int(t * bins), bins - 1)
    other = [v.co[i] - ctr[i] for i in range(3) if i != L]
    width[k] = max(width[k], abs(other[0]) + abs(other[1]))
peak = max(range(bins), key=lambda k: width[k])
peak_pos = lo[L] + (peak + 0.5) / bins * (hi[L] - lo[L])
mid = (lo[L] + hi[L]) / 2
flip = False
if guard_side:   # the guard sits near the end that goes to guard_side ("-x": guard toward the low end)
    want_low = guard_side.startswith("-")
    flip = (peak_pos < mid) != want_low
elif head_side:  # the head (widest slice) goes to head_side
    want_high = head_side.startswith("+")
    flip = (peak_pos > mid) != want_high
if flip:
    rot = Matrix.Rotation(3.14159265, 4, "Z" if L != 2 else "X")
    me.transform(rot)
if "--flip-long" in argv:   # end for end along the long axis, turning about the remaining (non-thin) axis
    other = ({0, 1, 2} - {L, 1}).pop()
    me.transform(Matrix.Rotation(3.14159265, 4, "XYZ"[other]))
    flip = not flip
if "--flip-edge" in argv:   # turn it over about its own long axis: a blade's edge and spine change sides
    me.transform(Matrix.Rotation(3.14159265, 4, "XYZ"[L]))
print("HELD %s: guard/head slice at %.0f%% of the length, flipped %s" % (name, 100 * peak / bins, flip))

# 3. Exact bounds.
lo, hi = extents()
want_lo = Vector((b[0], b[2], b[4]))
want_hi = Vector((b[1], b[3], b[5]))
stretch = Vector([(want_hi[i] - want_lo[i]) / max(hi[i] - lo[i], 1e-9) for i in range(3)])
if "--uniform" in argv:
    # keep the generated proportions: one scale from the long axis; the long axis starts at the box's low end, the
    # other two are centred on the box's centre (the box's thickness was a placeholder guess)
    s = stretch[L]
    me.transform(Matrix.Diagonal((s, s, s, 1.0)) @ Matrix.Translation(-lo))
    lo2, hi2 = extents()
    off = Vector([want_lo[i] - lo2[i] if i == L else (want_lo[i] + want_hi[i]) / 2 - (lo2[i] + hi2[i]) / 2 for i in range(3)])
    me.transform(Matrix.Translation(off))
    stretch = Vector((s, s, s))
else:
    me.transform(Matrix.Translation(want_lo) @ Matrix.Diagonal((*stretch, 1.0)) @ Matrix.Translation(-lo))
before = sum(len(p.vertices) - 2 for p in me.polygons)
if before > tris:
    mod = obj.modifiers.new("Decimate", "DECIMATE")
    mod.ratio = tris / before
    bpy.ops.object.modifier_apply(modifier=mod.name)
after = sum(len(p.vertices) - 2 for p in me.polygons)
for m in me.materials:
    if m:
        m.name = name
        break
obj.name = me.name = name
lo, hi = extents()
print("HELD %s: bounds x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f m, %d -> %d triangles, stretch %.2f %.2f %.2f" % (
    name, lo.x, hi.x, lo.y, hi.y, lo.z, hi.z, before, after, *stretch))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=True, export_yup=True, export_materials="EXPORT")
print("HELD wrote " + dst)

if render:
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    sh = scene.display.shading
    sh.light, sh.color_type = "STUDIO", "TEXTURE"
    sh.background_type, sh.background_color = "VIEWPORT", (0.13, 0.13, 0.14)
    scene.render.resolution_x, scene.render.resolution_y = 640, 360
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = max(hi - lo) * 1.2
    scene.collection.objects.link(cam)
    c = (lo + hi) / 2
    cam.location = c + Vector((0, -2, 0))           # looking along +Y at the flat: X right, Z up
    cam.rotation_euler = (1.5708, 0, 0)
    scene.camera = cam
    # a small axis marker at the grip origin: the fist
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.012, location=(0, 0, 0))
    scene.render.filepath = render
    bpy.ops.render.render(write_still=True)
