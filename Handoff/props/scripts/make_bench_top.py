"""The judge's bench top as a real one: polished dark oak boards, and on the middle piece a leather desk pad
(oxblood leather in a darker leather frame, stitched) under the menu's three papers. No generation: the
textures are drawn here with numpy, the meshes are built in Blender 5.1 headless.

    python Handoff/props/scripts/make_bench_top.py

Writes Handoff/props/generated/court/SM_CourtBenchTop.glb (the two ends, 100 x 115 x 4 cm, oak only) and
SM_CourtBenchTopWide.glb (the middle, 100 x 240 x 4 cm, oak with the pad), plus
Handoff/props/manifest_generated_tripo_court_benchtop.json. That manifest sorts after
manifest_generated_tripo_court.json, so `import_assets.py --only furniture` imports these last and they replace
the green-leather slabs of the same names. make_sets.py places them unchanged (origin: middle of the footprint
on the floor; the oak surface at 4 cm, so the bench top stays at 240.3).

Why it looks like this (the human, Nov 13: "not a fan of the green ... Whatever's supposed to be there in real
life"): a court bench is a varnished hardwood top; the judge writes on a leather blotter. The pad is wide enough
to lie under all three papers (they span 118 cm), 2.5 mm proud of the oak, below the papers' underside (240.65).
Written during the jam (2026-11-13).
"""
import json
import os
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.1\blender.exe"
OUT = os.path.join(REPO, "Handoff", "props", "generated", "court")
TEX = os.path.join(OUT, "tex")

# sizes in Unreal cm: x (depth, toward the dock is -x), y (along the bench), z
SLAB_X, SLAB_Z = 100.0, 4.0
PIECES = {"CourtBenchTopWide": 240.0, "CourtBenchTop": 115.0}
TEX_LEN = 240.0                      # the oak picture covers 240 cm along the bench, 100 cm across
# the pad, in the slab's own frame (the slab stands at x 604; the papers lie at x 598, y -40..38)
PAD_CX, PAD_CY, PAD_X, PAD_Y, PAD_Z = -5.0, -1.0, 50.0, 132.0, 0.25
FRAME = 3.0                          # the darker leather band round the pad, cm


# ---------------------------------------------------------------- textures (plain python, numpy) ----------
def textures():
    import numpy as np
    from PIL import Image
    from scipy.ndimage import gaussian_filter, map_coordinates

    rng = np.random.default_rng(1113)
    os.makedirs(TEX, exist_ok=True)

    def noise(h, w, sy, sx, seed):
        """Smooth noise, sy/sx cells across the picture (anisotropic), about -1..1."""
        r = np.random.default_rng(seed).standard_normal((sy + 3, sx + 3))
        yy = np.linspace(1, sy + 1, h)[:, None] * np.ones((1, w))
        xx = np.linspace(1, sx + 1, w)[None, :] * np.ones((h, 1))
        out = map_coordinates(r, [yy, xx], order=3, mode="wrap")
        return out / (out.std() + 1e-6)

    def srgb(c):
        return np.array(c, dtype=np.float32) / 255.0

    def save(a, name):
        a = np.clip(a, 0, 1)
        Image.fromarray((a * 255 + 0.5).astype(np.uint8)).save(os.path.join(TEX, name))

    # ---- oak: rows = across the bench (x, 100 cm), columns = along it (y, 240 cm); grain runs along y
    H, W = 1024, 2048
    v = np.linspace(0, SLAB_X, H)[:, None] * np.ones((1, W))     # cm across
    u = np.linspace(0, TEX_LEN, W)[None, :] * np.ones((H, 1))    # cm along
    edges = [0.0]
    while edges[-1] < SLAB_X:
        edges.append(edges[-1] + rng.uniform(15.5, 21.0))
    edges[-1] = SLAB_X + 0.01
    board = np.digitize(v, edges[1:-1])
    col = np.zeros((H, W, 3), np.float32)
    height = np.zeros((H, W), np.float32)
    rough = np.zeros((H, W), np.float32)
    base = srgb((92, 57, 34))
    late = srgb((48, 27, 14))
    warp = noise(H, W, 10, 4, 3) * 1.4 + noise(H, W, 30, 10, 4) * 0.12
    pores = noise(H, W, 700, 12, 5)
    tint_n = noise(H, W, 5, 3, 6)
    for b in range(len(edges) - 1):
        m = board == b
        r2 = np.random.default_rng(100 + b)
        # flat-sawn: rings are long arches whose apex wanders along the board
        centre = (edges[b] + edges[b + 1]) / 2 + r2.uniform(-4, 4)
        apex = r2.uniform(0, TEX_LEN)
        span = r2.uniform(160, 300)
        d = np.abs(v - centre) * 1.0 + ((u - apex) / span) ** 2 * r2.uniform(3, 6) + warp
        period = r2.uniform(0.85, 1.3)
        ring = (d / period) % 1.0
        line = np.clip((ring - 0.55) / 0.3, 0, 1) ** 1.5 * np.clip((1.0 - ring) / 0.12, 0, 1)   # late wood: darkens slowly, ends sharp
        line *= 0.75 + 0.25 * np.clip(warp, -1, 1)
        tint = r2.uniform(-0.09, 0.07) + tint_n * 0.04
        c = base[None, None, :] * (1 + tint)[..., None]
        c = c * (1 - 0.6 * line[..., None]) + late[None, None, :] * (0.6 * line[..., None])
        c = c * (1 - 0.16 * np.clip(pores, 0, None)[..., None])
        col[m] = c[m]
        height[m] = (0.6 - 0.4 * line - 0.15 * np.clip(pores, 0, None))[m]
        rough[m] = (0.26 + 0.08 * line + 0.04 * np.abs(pores))[m]
    # oak's ray flecks: a few short pale flakes
    flecks = np.clip(noise(H, W, 160, 60, 7) - 2.4, 0, None)
    col *= (1 + 0.25 * flecks)[..., None]
    # the joints between boards: a hairline, darker and rougher, slightly sunk
    for e in edges[1:-1]:
        j = np.exp(-((v - e) / 0.09) ** 2)
        col *= (1 - 0.55 * j)[..., None]
        height -= 0.8 * j
        rough += 0.25 * j
    # wear: a little duller where the hands rest (the middle of the near edge, toward the judge)
    wear = np.exp(-(((v - 80) / 18) ** 2 + ((u - 120) / 60) ** 2))
    rough += 0.06 * wear
    save(col, "oak_color.png")
    rough_img = np.stack([np.zeros_like(rough), np.clip(rough, 0, 1), np.zeros_like(rough)], -1)   # glTF: G rough, B metal
    save(rough_img, "oak_rough.png")
    save(normal_from(height, 0.9, gaussian_filter), "oak_normal.png")

    # ---- leather pad: rows = across (x, 50 cm), columns = along (y, 132 cm)
    H, W = 512, 1536
    v = np.linspace(0, PAD_X, H)[:, None] * np.ones((1, W))
    u = np.linspace(0, PAD_Y, W)[None, :] * np.ones((H, 1))
    edge = np.minimum(np.minimum(v, PAD_X - v), np.minimum(u, PAD_Y - u))     # cm from the pad's edge
    grain = noise(H, W, 260, 660, 11) * 0.6 + noise(H, W, 80, 200, 12) * 0.4
    pebble = np.clip(grain, -2, 2)
    blotch = noise(H, W, 4, 9, 13)
    field = srgb((84, 27, 24))       # oxblood
    rim = srgb((52, 30, 20))         # dark brown frame
    inner = edge > FRAME
    col = np.where(inner[..., None], field[None, None, :], rim[None, None, :]).astype(np.float32)
    col *= (1 + 0.06 * pebble + 0.05 * blotch)[..., None]
    # the field is a touch lighter and smoother where it is written on (its middle)
    used = np.exp(-(((v - PAD_X / 2) / 14) ** 2 + ((u - PAD_Y / 2) / 40) ** 2))
    col *= (1 + 0.06 * used)[..., None]
    rough = 0.52 - 0.08 * used + 0.05 * pebble
    rough = np.where(inner, rough, 0.46 + 0.04 * pebble)
    height = 0.5 + 0.12 * pebble
    # the frame's step down to the field, and a line of stitches 1 cm inside the frame's outer edge
    step = np.exp(-((edge - FRAME) / 0.12) ** 2)
    col *= (1 - 0.45 * step)[..., None]
    height -= 0.5 * step
    along = np.where((np.abs(v - PAD_X / 2) > PAD_X / 2 - 1.0 - 0.2) | (np.abs(u - PAD_Y / 2) > PAD_Y / 2 - 1.0 - 0.2), 1, 0)
    on_line = np.exp(-((edge - 1.0) / 0.07) ** 2)
    dash = ((np.where(np.abs(v - PAD_X / 2) > PAD_X / 2 - 1.3, u, v) / 0.45) % 1.0) < 0.6
    stitch = on_line * dash * along
    thread = srgb((112, 86, 58))
    col = col * (1 - stitch[..., None]) + thread[None, None, :] * stitch[..., None]
    height += 0.3 * stitch
    rough = rough * (1 - stitch) + 0.7 * stitch
    save(col, "pad_color.png")
    save(np.stack([np.zeros_like(rough), np.clip(rough, 0, 1), np.zeros_like(rough)], -1), "pad_rough.png")
    save(normal_from(height, 1.2, gaussian_filter), "pad_normal.png")
    print("textures written to", TEX)


def normal_from(height, strength, gaussian_filter):
    import numpy as np
    h = gaussian_filter(height, 0.7)
    gy, gx = np.gradient(h)
    n = np.stack([-gx * strength * 4, gy * strength * 4, np.ones_like(h)], -1)   # glTF/OpenGL: +Y up
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n * 0.5 + 0.5


# ---------------------------------------------------------------- meshes (inside Blender) ------------------
def blender_main():
    import bpy
    import bmesh

    def material(name, tex, rough_default):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        nt = m.node_tree
        bsdf = nt.nodes["Principled BSDF"]
        def img(file, non_color=False):
            n = nt.nodes.new("ShaderNodeTexImage")
            n.image = bpy.data.images.load(os.path.join(TEX, file))
            if non_color:
                n.image.colorspace_settings.name = "Non-Color"
            return n
        c = img(tex + "_color.png")
        nt.links.new(c.outputs["Color"], bsdf.inputs["Base Color"])
        r = img(tex + "_rough.png", True)
        sep = nt.nodes.new("ShaderNodeSeparateColor")
        nt.links.new(r.outputs["Color"], sep.inputs["Color"])
        nt.links.new(sep.outputs["Green"], bsdf.inputs["Roughness"])
        nt.links.new(sep.outputs["Blue"], bsdf.inputs["Metallic"])
        nm = img(tex + "_normal.png", True)
        nmap = nt.nodes.new("ShaderNodeNormalMap")
        nt.links.new(nm.outputs["Color"], nmap.inputs["Color"])
        nt.links.new(nmap.outputs["Normal"], bsdf.inputs["Normal"])
        return m

    def slab_box(name, sx, sy, sz, z0, bevel):
        """A box in metres, bevelled on all edges, origin at the middle of its foot."""
        me = bpy.data.meshes.new(name)
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        for vtx in bm.verts:
            vtx.co.x *= sx
            vtx.co.y *= sy
            vtx.co.z = vtx.co.z * sz + sz / 2 + z0
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=2, affect="EDGES", profile=0.5)
        bm.to_mesh(me)
        bm.free()
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        return ob

    def uv(ob, umap):
        me = ob.data
        layer = me.uv_layers.new(name="UVMap")
        for poly in me.polygons:
            nrm = poly.normal
            for li in poly.loop_indices:
                co = me.vertices[me.loops[li].vertex_index].co
                layer.data[li].uv = umap(co, nrm)

    args = sys.argv[sys.argv.index("--") + 1:]
    out_dir = args[0]
    for name, length in PIECES.items():
        for ob in list(bpy.data.objects):
            bpy.data.objects.remove(ob)
        for coll in (bpy.data.meshes, bpy.data.materials, bpy.data.images):
            for item in list(coll):
                coll.remove(item)
        oak = material("BenchOak", "oak", 0.3)
        leather = material("BenchLeather", "pad", 0.5)
        L, X, Z = length / 100.0, SLAB_X / 100.0, SLAB_Z / 100.0
        slab = slab_box("SM_" + name, X, L, Z, 0.0, 0.004)
        # Blender y = -Unreal y. Picture: u along the bench (TEX_LEN), v across (x, 0 at the dock side)
        def slab_uv(co, n, L=L, X=X):
            along = (-co.y + L / 2) / (TEX_LEN / 100.0)
            across = (co.x + X / 2) / X
            if abs(n.y) > 0.7:                          # end grain faces: use the edge band
                return (co.z / (TEX_LEN / 100.0), across)
            if abs(n.x) > 0.7:                          # the long edges: along the bench, a thin strip
                return (along, co.z / X)
            return (along, 1.0 - across)
        uv(slab, slab_uv)
        slab.data.materials.append(oak)
        parts = [slab]
        if name == "CourtBenchTopWide":
            px, py, pz = PAD_X / 100, PAD_Y / 100, PAD_Z / 100
            pad = slab_box("Pad", px, py, pz, Z, 0.0008)
            pad.location = (PAD_CX / 100, -PAD_CY / 100, 0)
            def pad_uv(co, n, px=px, py=py):
                return ((-co.y + py / 2) / py, 1.0 - (co.x + px / 2) / px)
            uv(pad, pad_uv)
            pad.data.materials.append(leather)
            parts.append(pad)
        bpy.ops.object.select_all(action="DESELECT")
        for p in parts:
            p.select_set(True)
        bpy.context.view_layer.objects.active = slab
        if len(parts) > 1:
            bpy.ops.object.join()
        for poly in slab.data.polygons:
            poly.use_smooth = False
        dst = os.path.join(out_dir, "SM_%s.glb" % name)
        bpy.ops.export_scene.gltf(filepath=dst, export_format="GLB", use_selection=True, export_yup=True,
                                  export_materials="EXPORT")
        lo = [min(v.co[i] for v in slab.data.vertices) for i in range(3)]
        hi = [max(v.co[i] for v in slab.data.vertices) for i in range(3)]
        print("BENCH wrote %s: %.1f x %.1f x %.2f cm, %d faces" % (dst, (hi[0] - lo[0]) * 100, (hi[1] - lo[1]) * 100,
                                                                   (hi[2] - lo[2]) * 100, len(slab.data.polygons)))


def main():
    os.makedirs(OUT, exist_ok=True)
    textures()
    subprocess.run([BLENDER, "--background", "--factory-startup", "--python", os.path.abspath(__file__), "--", OUT],
                   check=True)
    manifest = {}
    notes = {"CourtBenchTopWide": "the middle: polished dark oak with the leather desk pad (132 x 50 cm, 2.5 mm) under the menu's papers",
             "CourtBenchTop": "the two ends: polished dark oak"}
    for name, length in PIECES.items():
        manifest[name] = {
            "file": "generated/court/SM_%s.glb" % name, "set": "Court", "size_cm": [SLAB_X, length, SLAB_Z],
            "origin": "middle of the footprint on the floor", "slot": name, "front": "any", "fit_yaw": 0,
            "source": "Handoff/props/scripts/make_bench_top.py (built in Blender, textures drawn with numpy; no generation)",
            "texture": "drawn: oak and leather colour, roughness, normal", "note": notes[name]}
    path = os.path.join(REPO, "Handoff", "props", "manifest_generated_tripo_court_benchtop.json")
    with open(path, "w", encoding="utf8") as handle:
        json.dump(manifest, handle, indent=1)
    print("manifest", path)


if __name__ == "__main__":
    try:
        import bpy  # noqa: F401
        blender_main()
    except ImportError:
        main()
