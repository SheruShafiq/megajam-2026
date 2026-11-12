"""Is a garment mesh fit for cloth simulation? (Blender, background)

  blender --background --python cloth_mesh_check.py -- a.glb [b.glb ...]

Per file: vertices, triangles, loose pieces, open (boundary) edges, edges shared by more than two faces, edge length
spread (shortest, 5th percentile, median, longest; at a 1 m height), and how many faces have a near-twin facing the
other way within 3 mm (a closed, thick shell: cloth made of two skins). Written during the jam (2026-11-13).
"""
import sys

import bmesh
import bpy
from mathutils.kdtree import KDTree

for path in sys.argv[sys.argv.index("--") + 1:]:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    ms = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    bm = bmesh.new()
    for o in ms:
        me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        tmp = bmesh.new()
        tmp.from_mesh(me)
        tmp.transform(o.matrix_world)
        m2 = bpy.data.meshes.new("t")
        tmp.to_mesh(m2)
        bm.from_mesh(m2)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
    h = max(v.co.z for v in bm.verts) - min(v.co.z for v in bm.verts)
    bm.verts.ensure_lookup_table()
    seen, pieces = set(), []
    for v0 in bm.verts:
        if v0.index in seen:
            continue
        n, st = 0, [v0]
        seen.add(v0.index)
        while st:
            v = st.pop()
            n += 1
            for e in v.link_edges:
                w = e.other_vert(v)
                if w.index not in seen:
                    seen.add(w.index)
                    st.append(w)
        pieces.append(n)
    bnd = sum(1 for e in bm.edges if len(e.link_faces) == 1)
    nm = sum(1 for e in bm.edges if len(e.link_faces) > 2)
    L = sorted(e.calc_length() / h for e in bm.edges)
    bm.faces.ensure_lookup_table()
    kd = KDTree(len(bm.faces))
    for f in bm.faces:
        kd.insert(f.calc_center_median(), f.index)
    kd.balance()
    twins = 0
    for f in bm.faces:
        c, nrm = f.calc_center_median(), f.normal
        for co, i, d in kd.find_range(c, 0.003 * h):
            if i != f.index and bm.faces[i].normal.dot(nrm) < -0.7:
                twins += 1
                break
    print("CHECK %s | verts %d tris %d | pieces %s | open edges %d | >2-face edges %d | edge len min %.4f p5 %.4f med %.4f max %.4f | two-skin faces %.0f%%"
          % (path.rsplit("\\", 1)[-1], len(bm.verts), sum(len(f.verts) - 2 for f in bm.faces), sorted(pieces, reverse=True)[:6],
             bnd, nm, L[0], L[len(L) // 20], L[len(L) // 2], L[-1], 100.0 * twins / max(1, len(bm.faces))))
