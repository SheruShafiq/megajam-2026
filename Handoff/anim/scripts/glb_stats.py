# blender --background --python glb_stats.py -- a.glb [b.glb ...]
# Prints, per file: meshes, triangles, UV layers, images, size (m) and the lowest/highest point. A quick look before draping.
import bpy, sys
from mathutils import Vector

for path in sys.argv[sys.argv.index("--") + 1:]:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    tris, lo, hi = 0, Vector((1e9,) * 3), Vector((-1e9,) * 3)
    for o in meshes:
        tris += sum(len(p.vertices) - 2 for p in o.data.polygons)
        for v in o.data.vertices:
            w = o.matrix_world @ v.co
            lo = Vector(map(min, lo, w)); hi = Vector(map(max, hi, w))
    print("STATS %s | meshes %d | tris %d | uv %s | images %d | size %s | lo %s"
          % (path.rsplit("\\", 1)[-1], len(meshes), tris, [len(o.data.uv_layers) for o in meshes], len(bpy.data.images),
             tuple(round(x, 3) for x in hi - lo), tuple(round(x, 3) for x in lo)))
