"""Make an incoming body ready to rig (Blender, background): one mesh, standing on z = 0, a given height, centred in
X and Y, optionally smooth-subdivided or reduced (UVs and texture kept), exported as GLB.

  blender --background --python Handoff/anim/scripts/body_base.py -- <in.glb> <out.glb> --height 1.70 [--subdiv 1 | --decimate 60000]

The subdivision gives a light model enough rows at the finger joints, elbows and knees to bend without creases.
Written during the jam (2026-11-12).
"""
import os
import sys

import bpy
from mathutils import Matrix, Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], os.path.abspath(argv[1])
H = float(argv[argv.index("--height") + 1]) if "--height" in argv else 1.70
SUB = int(argv[argv.index("--subdiv") + 1]) if "--subdiv" in argv else 0
DEC = int(argv[argv.index("--decimate") + 1]) if "--decimate" in argv else 0   # target triangles for a heavy model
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
for o in list(bpy.context.scene.objects):
    if o is not obj:
        bpy.data.objects.remove(o, do_unlink=True)
obj.parent = None
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
co = [v.co for v in obj.data.vertices]
lo = Vector([min(c[i] for c in co) for i in range(3)])
hi = Vector([max(c[i] for c in co) for i in range(3)])
s = H / (hi.z - lo.z)
obj.data.transform(Matrix.Diagonal((s, s, s, 1.0)) @ Matrix.Translation(-Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))))
before = sum(len(p.vertices) - 2 for p in obj.data.polygons)
# glTF arrives with vertices split along texture seams: weld them (UVs live on face corners, so the mapping is
# kept), or subdivision creases every seam and the bone-heat weights fail on the open edges
import bmesh  # noqa: E402
bm = bmesh.new()
bm.from_mesh(obj.data)
n0 = len(bm.verts)
bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
welded = n0 - len(bm.verts)
bm.to_mesh(obj.data)
bm.free()
print("BASE welded %d seam vertices" % welded)
if DEC and before > DEC:
    # a heavy generated model (Meshy full detail, 461k) down to game size: edge collapse keeps UVs and the shape far
    # better than the generator's own remesh, which left facets on the face
    m = obj.modifiers.new("Dec", "DECIMATE")
    m.ratio = DEC / before
    m.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=m.name)
if SUB:
    m = obj.modifiers.new("Sub", "SUBSURF")
    m.levels = m.render_levels = SUB
    m.uv_smooth = "PRESERVE_BOUNDARIES"
    bpy.ops.object.modifier_apply(modifier=m.name)
bpy.ops.object.shade_smooth()
after = sum(len(p.vertices) - 2 for p in obj.data.polygons)
obj.name = obj.data.name = "Body"
bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=False, export_yup=True, export_materials="EXPORT")
print("BASE wrote %s: height %.3f m, triangles %d -> %d" % (dst, H, before, after))


