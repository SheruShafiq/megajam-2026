"""Blender 5.1, headless: the house as one place (NOW.md, the side job), and what is seen from its windows.

    blender -b --factory-startup --python Handoff/house/make_house.py -- [--out <dir>] [--render <dir>] [--blend <file>]

Everything is written in Unreal's own numbers: centimetres, x and y as the level script uses them, z up. The house
origin is the hall's south-west inside corner on the ground floor. Blender (x, y, z) metres = (x, -y, z) / 100, so
a GLB from here lands in the level where these numbers say.

The plan (inside faces; walls are 20 thick, ceilings 340, floor to floor 370):
    hall      x 0..320,    y 0..1060, both storeys open to the lid at 710; front door in its north wall
    stair     x 160..320,  climbs from y 773 down to y 260 (20 risers of 18.5, going 27)
    landing   x 0..320,    y 0..260, z 370; a window in the south wall; the bedroom door in the east wall at y 130
    kitchen   x -880..-20, y 440..1060, ground floor; origin of today's kitchen = (-450, 750, 0); its door at y 600
    bedroom   x 340..1640, y -170..730, first floor; origin of today's bedroom = (990, 280, 370); door at y 130
The kitchen and the bedroom keep today's inside sizes and door places, so every mark and prop keeps its numbers.

One mesh per wall run, floors and lids apart, trim joined per room. Surfaces are tiling pictures from the
generator (generated/fal/tex_*, kept copies in Handoff/house/tex), laid at true scale by box projection.
Written during the jam (2026-11-13).
"""
import math
import os
import random
import sys

import bmesh
import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


def opt(flag):
    return args[args.index(flag) + 1] if flag in args else None


OUT, RENDER, BLEND = opt("--out"), opt("--render"), opt("--blend")
ONLY = opt("--views")
HERE = os.path.dirname(os.path.abspath(__file__))
TEX = os.path.join(HERE, "tex")
CM = 0.01
T = 20.0                      # wall thickness
random.seed(7)

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


def P(p):
    return Vector((p[0] * CM, -p[1] * CM, p[2] * CM))


# ---------------------------------------------------------------------------------------------------- materials
# name: (picture or None, tile size in metres, base colour, roughness, metallic, emission strength, swap u and v)
MATS = {
    "BedPaper": ("wallpaper_bedroom.jpg", 1.0, None, 0.92, 0, 0, False),
    "HallPaper": ("wallpaper_hall.jpg", 1.0, None, 0.9, 0, 0, False),
    "KitPaper": ("wallpaper_kitchen.jpg", 1.2, None, 0.9, 0, 0, False),
    "BoardsX": ("floorboards.jpg", 2.0, None, 0.42, 0, 0, True),
    "BoardsY": ("floorboards.jpg", 2.0, None, 0.42, 0, 0, False),
    "KitTiles": ("kitchen_floor.jpg", 1.6, None, 0.35, 0, 0, False),
    "Plaster": ("plaster.jpg", 3.0, None, 0.95, 0, 0, False),
    "Brick": ("brick_soot.jpg", 1.8, None, 0.9, 0, 0, False),
    "Oak": ("oak.jpg", 1.2, None, 0.45, 0, 0, False),
    "Paint": (None, 1, (0.50, 0.47, 0.41), 0.5, 0, 0, False),          # the house's old off-white woodwork
    "BedDado": (None, 1, (0.085, 0.10, 0.14), 0.55, 0, 0, False),      # painted below the rail: slate blue
    "KitBoard": (None, 1, (0.17, 0.21, 0.15), 0.5, 0, 0, False),       # sage boarding below the kitchen rail
    "Brass": (None, 1, (0.62, 0.43, 0.16), 0.32, 1, 0, False),
    "Iron": (None, 1, (0.02, 0.02, 0.022), 0.5, 1, 0, False),
    "Soot": (None, 1, (0.012, 0.011, 0.01), 0.95, 0, 0, False),
    "Hearth": (None, 1, (0.012, 0.035, 0.03), 0.12, 0, 0, False),        # glazed bottle-green tiles
    "Velvet": (None, 1, (0.17, 0.018, 0.03), 1.0, 0, 0, False),        # wine-red, heavy
    "Cord": (None, 1, (0.36, 0.24, 0.07), 0.8, 0, 0, False),
    "Runner": ("carpet_runner.jpg", 0.7, None, 0.95, 0, 0, False),
    "PicPier": ("pic_pier.jpg", 1, None, 0.6, 0, 0, False),
    "PicViaduct": ("pic_viaduct.jpg", 1, None, 0.6, 0, 0, False),
    "PicStreet": ("pic_street.jpg", 1, None, 0.6, 0, 0, False),
    "RunnerEdge": (None, 1, (0.03, 0.035, 0.07), 0.95, 0, 0, False),
    "Glass": (None, 1, (0.02, 0.03, 0.05), 0.04, 0, 0, False),
    "Mirror": (None, 1, (0.75, 0.78, 0.80), 0.07, 1, 0, False),
    "Gilt": (None, 1, (0.55, 0.40, 0.14), 0.4, 1, 0, False),
    "Marble": (None, 1, (0.035, 0.035, 0.04), 0.18, 0, 0, False),      # black slate mantel, polished
    "Ivory": (None, 1, (0.62, 0.58, 0.48), 0.5, 0, 0, False),
    "SignMetal": (None, 1, (0.018, 0.02, 0.026), 0.45, 1, 0, False),
    "NeonRed": (None, 1, (1.0, 0.07, 0.20), 0.3, 0, 9.0, False),
    "NeonCyan": (None, 1, (0.10, 0.85, 1.0), 0.3, 0, 5.0, False),
    "NeonAmber": (None, 1, (1.0, 0.55, 0.12), 0.3, 0, 18.0, False),
    "WinLit": (None, 1, (1.0, 0.66, 0.30), 0.5, 0, 2.2, False),
    "WinDark": (None, 1, (0.012, 0.016, 0.03), 0.08, 0, 0, False),
    "Shade": (None, 1, (0.80, 0.62, 0.40), 0.9, 0, 0.45, False),        # a parchment lampshade, lit from inside
    "Rug": ("rug_bedroom.jpg", 1, None, 0.95, 0, 0, False),
    "PicHarbour": ("pic_harbour.jpg", 1, None, 0.6, 0, 0, False),
    "PicBotanical": ("pic_botanical.jpg", 1, None, 0.6, 0, 0, False),
    "PicMoor": ("pic_moor.jpg", 1, None, 0.6, 0, 0, False),
    "Yard": (None, 1, (0.02, 0.022, 0.028), 0.15, 0, 0, False),        # wet flagstones: they hold the sign
}
# No relief maps: the game is painted flat (the human, Nov 13: "I wanna remain stylised"). A set of normal and
# roughness maps was made and set aside; see make_tex.py. The table stays so the choice can be undone in one line.
MAPS = {}
_made = {}


def mat(name):
    if name in _made:
        return _made[name]
    pic, tile, rgb, rough, metal, glow, swap = MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Roughness"].default_value = rough
    p.inputs["Metallic"].default_value = metal
    if pic:
        tex = m.node_tree.nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(os.path.join(TEX, pic), check_existing=True)
        m.node_tree.links.new(tex.outputs["Color"], p.inputs["Base Color"])
    else:
        p.inputs["Base Color"].default_value = (*rgb, 1.0)
        m.diffuse_color = (*rgb, 1.0)
    if name in MAPS and all(os.path.exists(os.path.join(TEX, f)) for f in MAPS[name]):
        nrm, rgh = (m.node_tree.nodes.new("ShaderNodeTexImage") for _ in range(2))
        nrm.image = bpy.data.images.load(os.path.join(TEX, MAPS[name][0]), check_existing=True)
        rgh.image = bpy.data.images.load(os.path.join(TEX, MAPS[name][1]), check_existing=True)
        nrm.image.colorspace_settings.name = rgh.image.colorspace_settings.name = "Non-Color"
        bump = m.node_tree.nodes.new("ShaderNodeNormalMap")
        m.node_tree.links.new(nrm.outputs["Color"], bump.inputs["Color"])
        m.node_tree.links.new(bump.outputs["Normal"], p.inputs["Normal"])
        m.node_tree.links.new(rgh.outputs["Color"], p.inputs["Roughness"])
    if glow:
        p.inputs["Emission Color"].default_value = (*rgb, 1.0)
        p.inputs["Emission Strength"].default_value = glow
    if name in ("Velvet",):
        m.use_backface_culling = False
        if "Sheen Weight" in p.inputs:
            p.inputs["Sheen Weight"].default_value = 0.25
            p.inputs["Sheen Tint"].default_value = (0.6, 0.10, 0.12, 1.0)
    _made[name] = m
    return m


# ---------------------------------------------------------------------------------------------------- a part
PARTS = {}


class Part:
    """One mesh being put together, in Unreal's numbers. finish() makes the object."""

    def __init__(self, name, auto_uv=True):
        self.name, self.bm, self.mats, self.auto_uv = name, bmesh.new(), [], auto_uv
        self.uv = self.bm.loops.layers.uv.new("UVMap")
        self.keep = self.bm.faces.layers.int.new("keep_uv")

    def mi(self, name):
        if name not in self.mats:
            self.mats.append(name)
        return self.mats.index(name)

    def quad(self, pts, hint, m):
        f = self.bm.faces.new([self.bm.verts.new(P(p)) for p in pts])
        f.material_index = self.mi(m)
        f.normal_update()
        if f.normal.dot(Vector((hint[0], -hint[1], hint[2]))) < 0:
            f.normal_flip()
        return f

    def picture(self, pts, hint, m):
        """A quad that shows a whole picture once: pts from the picture's bottom left, then bottom right, and up."""
        f = self.bm.faces.new([self.bm.verts.new(P(p)) for p in pts])
        f.material_index = self.mi(m)
        for lp, uv in zip(f.loops, ((0, 0), (1, 0), (1, 1), (0, 1))):
            lp[self.uv].uv = uv
        f[self.keep] = 1
        f.normal_update()
        if f.normal.dot(Vector((hint[0], -hint[1], hint[2]))) < 0:
            f.normal_flip()

    def _solid(self, faces, smooth=False):
        bmesh.ops.recalc_face_normals(self.bm, faces=faces)
        for f in faces:
            f.smooth = smooth

    def box(self, lo, hi, m, bevel=0.0, f=None):
        """An upright box between two corners; f maps local numbers to the house's before it is made."""
        cs = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
        vs = [self.bm.verts.new(P(f(c) if f else c)) for c in cs]
        idx = ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3))
        faces = [self.bm.faces.new([vs[i] for i in q]) for q in idx]
        k = self.mi(m)
        for fc in faces:
            fc.material_index = k
        self._solid(faces)
        if bevel:
            edges = list({e for fc in faces for e in fc.edges})
            bmesh.ops.bevel(self.bm, geom=edges, offset=bevel * CM, offset_type="OFFSET", segments=1, profile=0.5,
                            affect="EDGES")
        return faces

    def prism(self, ring0, ring1, m, smooth=False, caps=True):
        """Two matching rings of points joined by a skin (a moulding run, a sloping board)."""
        a = [self.bm.verts.new(P(p)) for p in ring0]
        b = [self.bm.verts.new(P(p)) for p in ring1]
        n, k, faces = len(a), self.mi(m), []
        for i in range(n):
            j = (i + 1) % n
            faces.append(self.bm.faces.new((a[i], a[j], b[j], b[i])))
        if caps:
            faces.append(self.bm.faces.new(a))
            faces.append(self.bm.faces.new(b))
        for fc in faces:
            fc.material_index = k
        self._solid(faces, smooth)
        if caps:
            faces[-1].smooth = faces[-2].smooth = False
        return faces

    def cyl(self, a, b, r, m, segs=12, smooth=True):
        A, B = P(a), P(b)
        d = (B - A).normalized()
        u = d.orthogonal().normalized()
        v = d.cross(u)
        ra, rb = [], []
        for i in range(segs):
            t = 2 * math.pi * i / segs
            o = (u * math.cos(t) + v * math.sin(t)) * r * CM
            ra.append(self.bm.verts.new(A + o))
            rb.append(self.bm.verts.new(B + o))
        faces = [self.bm.faces.new((ra[i], ra[(i + 1) % segs], rb[(i + 1) % segs], rb[i])) for i in range(segs)]
        caps = [self.bm.faces.new(ra), self.bm.faces.new(rb)]
        k = self.mi(m)
        for fc in faces + caps:
            fc.material_index = k
        self._solid(faces + caps, smooth)
        for c in caps:
            c.smooth = False

    def lathe(self, base, profile, m, segs=16, axis=(0, 0, 1)):
        """profile: (radius, height) pairs turned about an axis through base."""
        O = P(base)
        d = Vector((axis[0], -axis[1], axis[2])).normalized()
        u = d.orthogonal().normalized()
        v = d.cross(u)
        rings = []
        for r, h in profile:
            if r < 1e-6:
                rings.append([self.bm.verts.new(O + d * h * CM)])
            else:
                rings.append([self.bm.verts.new(O + d * h * CM + (u * math.cos(2 * math.pi * i / segs) + v * math.sin(2 * math.pi * i / segs)) * r * CM)
                              for i in range(segs)])
        faces = []
        for q in range(len(rings) - 1):
            r0, r1 = rings[q], rings[q + 1]
            for i in range(segs):
                j = (i + 1) % segs
                if len(r0) == 1 and len(r1) == 1:
                    continue
                if len(r0) == 1:
                    faces.append(self.bm.faces.new((r0[0], r1[j], r1[i])))
                elif len(r1) == 1:
                    faces.append(self.bm.faces.new((r0[i], r0[j], r1[0])))
                else:
                    faces.append(self.bm.faces.new((r0[i], r0[j], r1[j], r1[i])))
        for end in (rings[0], rings[-1]):
            if len(end) > 1:
                faces.append(self.bm.faces.new(end))
        k = self.mi(m)
        for fc in faces:
            fc.material_index = k
        self._solid(faces, True)

    def tube(self, pts, r, m, normal, closed=False, segs=8):
        """A bent glass tube lying in a plane (normal), through pts."""
        n = Vector((normal[0], -normal[1], normal[2])).normalized()
        V = [P(p) for p in pts]
        N, rings = len(V), []
        for i in range(N):
            a = V[i - 1] if (i > 0 or closed) else V[i]
            b = V[(i + 1) % N] if (i < N - 1 or closed) else V[i]
            t = (b - a).normalized()
            s = n.cross(t).normalized()
            rings.append([self.bm.verts.new(V[i] + (n * math.cos(2 * math.pi * k / segs) + s * math.sin(2 * math.pi * k / segs)) * r * CM)
                          for k in range(segs)])
        faces = []
        for i in range(N if closed else N - 1):
            r0, r1 = rings[i], rings[(i + 1) % N]
            for k in range(segs):
                j = (k + 1) % segs
                faces.append(self.bm.faces.new((r0[k], r0[j], r1[j], r1[k])))
        if not closed:
            faces += [self.bm.faces.new(rings[0]), self.bm.faces.new(rings[-1])]
        k = self.mi(m)
        for fc in faces:
            fc.material_index = k
        self._solid(faces, True)

    def finish(self, collection=None):
        me = bpy.data.meshes.new("SM_" + self.name)
        if self.auto_uv:
            self.bm.normal_update()
            for f in self.bm.faces:
                if f[self.keep]:
                    continue
                pic, tile, _, _, _, _, swap = MATS[self.mats[f.material_index]]
                n = f.normal
                for lp in f.loops:
                    c = lp.vert.co
                    if abs(n.z) > 0.7:
                        u, v = c.x, c.y
                    elif abs(n.x) >= abs(n.y):
                        u, v = c.y, c.z
                    else:
                        u, v = c.x, c.z
                    if swap:
                        u, v = v, u
                    lp[self.uv].uv = (u / tile, v / tile)
        self.bm.to_mesh(me)
        self.bm.free()
        for name in self.mats:
            me.materials.append(mat(name))
        ob = bpy.data.objects.new("SM_" + self.name, me)
        (collection or scene.collection).objects.link(ob)
        PARTS[self.name] = ob
        return ob


def wf(axis, face, s):
    """Numbers on a wall: a along it, d into it from the room's face (minus is into the room), z up.
    axis 'x': the wall runs along x and its room face is at y = face; s = +1 when the room is on the +y side."""
    if axis == "x":
        return lambda a, d, z: (a, face - s * d, z)
    return lambda a, d, z: (face - s * d, a, z)


# ---------------------------------------------------------------------------------------------------- walls, floors
def finish_bands(kind, zf, top):
    """What a room's wall is covered with, from its floor up: (from, to, material)."""
    lower, rail, paper = {"bed": ("BedDado", 95, "BedPaper"), "hall": ("Oak", 110, "HallPaper"),
                          "kit": ("KitBoard", 120, "KitPaper")}[kind]
    return [(zf, zf + rail, lower), (zf + rail, zf + 288, paper), (zf + 288, top, "Plaster")]


def wall(name, axis, pos, a0, a1, z0, z1, neg=(), posf=(), openings=()):
    """A wall run as one mesh. axis 'x': along x, filling y pos..pos+T; neg is what covers its -y face, posf its +y
    face. openings: (centre, width, bottom, top) along the run; their sides are painted."""
    p = Part(name)

    def pt(a, t, z):
        return (a, pos + t, z) if axis == "x" else (pos + t, a, z)

    def nrm(sign):
        return (0, sign, 0) if axis == "x" else (sign, 0, 0)

    al = sorted({a0, a1} | {c - w / 2 for c, w, _, _ in openings} | {c + w / 2 for c, w, _, _ in openings}
                | {a for b in tuple(neg) + tuple(posf) if len(b) == 5 for a in b[3:] if a0 < a < a1})
    for t, sign, bands in ((0.0, -1, neg), (T, 1, posf)):
        zs = sorted({z0, z1} | {z for _, _, zb, zt in openings for z in (zb, zt)} | {z for b in bands for z in b[:2] if z0 < z < z1})
        for i in range(len(al) - 1):
            for j in range(len(zs) - 1):
                am, zm = (al[i] + al[i + 1]) / 2, (zs[j] + zs[j + 1]) / 2
                if any(abs(am - c) < w / 2 and zb < zm < zt for c, w, zb, zt in openings):
                    continue
                m = next((b[2] for b in bands if b[0] <= zm < b[1] and (len(b) == 3 or b[3] <= am < b[4])), "Plaster")
                p.quad([pt(al[i], t, zs[j]), pt(al[i + 1], t, zs[j]), pt(al[i + 1], t, zs[j + 1]), pt(al[i], t, zs[j + 1])], nrm(sign), m)
    for c, w, zb, zt in openings:
        for a, sg in ((c - w / 2, 1), (c + w / 2, -1)):
            p.quad([pt(a, 0, zb), pt(a, T, zb), pt(a, T, zt), pt(a, 0, zt)], (sg, 0, 0) if axis == "x" else (0, sg, 0), "Paint")
        p.quad([pt(c - w / 2, 0, zt), pt(c + w / 2, 0, zt), pt(c + w / 2, T, zt), pt(c - w / 2, T, zt)], (0, 0, -1), "Paint")
        if zb > z0:
            p.quad([pt(c - w / 2, 0, zb), pt(c + w / 2, 0, zb), pt(c + w / 2, T, zb), pt(c - w / 2, T, zb)], (0, 0, 1), "Paint")
    for a, sg in ((a0, -1), (a1, 1)):
        p.quad([pt(a, 0, z0), pt(a, T, z0), pt(a, T, z1), pt(a, 0, z1)], (sg, 0, 0) if axis == "x" else (0, sg, 0), "Plaster")
    for z, sg in ((z0, -1), (z1, 1)):
        p.quad([pt(a0, 0, z), pt(a1, 0, z), pt(a1, T, z), pt(a0, T, z)], (0, 0, sg), "Plaster")
    return p.finish()


def slab(name, x0, x1, y0, y1, top, thick, top_m, under_m="Plaster", side_m="Paint"):
    p = Part(name)
    z0 = top - thick
    p.quad([(x0, y0, top), (x1, y0, top), (x1, y1, top), (x0, y1, top)], (0, 0, 1), top_m)
    p.quad([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], (0, 0, -1), under_m)
    p.quad([(x0, y0, z0), (x1, y0, z0), (x1, y0, top), (x0, y0, top)], (0, -1, 0), side_m)
    p.quad([(x0, y1, z0), (x1, y1, z0), (x1, y1, top), (x0, y1, top)], (0, 1, 0), side_m)
    p.quad([(x0, y0, z0), (x0, y1, z0), (x0, y1, top), (x0, y0, top)], (-1, 0, 0), side_m)
    p.quad([(x1, y0, z0), (x1, y1, z0), (x1, y1, top), (x1, y0, top)], (1, 0, 0), side_m)
    return p.finish()


# ---------------------------------------------------------------------------------------------------- mouldings
SKIRT = [(0, 0), (2.2, 0), (2.2, 13), (1.6, 14.5), (1.6, 15.5), (0.8, 17), (0.8, 18), (0, 18)]
DADO = [(0, 0), (1.2, 0.5), (3.0, 1.5), (3.4, 3), (3.0, 4.5), (1.2, 5.5), (0, 6)]
PICTURE = [(0, 0), (1.5, 0.5), (2.5, 2), (2.8, 3.5), (1.0, 4.5), (0, 5)]
CORNICE = [(0, -14), (1.2, -14), (1.2, -12.5), (2.5, -12), (4, -9), (7, -5), (10.5, -3), (11.5, -2.5), (11.5, -1.2), (14, -1.2), (14, 0), (0, 0)]


def run(part, m, profile, axis, face, s, a0, a1, z):
    g = wf(axis, face, s)
    part.prism([g(a0, -d, z + h) for d, h in profile], [g(a1, -d, z + h) for d, h in profile], m)


def room_trim(part, x0, x1, y0, y1, zf, specs, gaps=None):
    """specs: (profile, material, height above the floor). gaps: side -> (from, to, bottom, top) left clear (doors,
    windows, the chimney breast), heights above the floor."""
    gaps = gaps or {}
    for side, axis, face, s, a0, a1 in (("S", "x", y0, 1, x0, x1), ("N", "x", y1, -1, x0, x1),
                                        ("W", "y", x0, 1, y0, y1), ("E", "y", x1, -1, y0, y1)):
        for profile, m, zr in specs:
            mid = zr + (max(h for _, h in profile) + min(h for _, h in profile)) / 2
            cuts = sorted((g0, g1) for g0, g1, zb, zt in gaps.get(side, ()) if zb <= mid <= zt)
            at = a0
            for g0, g1 in cuts + [(a1, a1)]:
                if g0 - at > 1:
                    run(part, m, profile, axis, face, s, at, g0, zf + zr)
                at = max(at, g1)


# ---------------------------------------------------------------------------------------------------- a sash window
def sash_window(frame, glass, axis, face, s, c, w, zb, zt, raised=0.0):
    """Six over six, painted, in a 20 cm wall: linings, a stool and apron inside, a sill outside, a moulded casing,
    the upper sash in the outer track and the lower in the inner. raised lifts the lower sash (a window left open)."""
    g = wf(axis, face, s)

    def b(a0, a1, d0, d1, z0, z1, m="Paint", bev=0.0):
        frame.box((c + a0, d0, z0), (c + a1, d1, z1), m, bev, f=lambda q: g(*q))

    h = w / 2
    b(-h, -h + 2.5, 0, T, zb, zt)
    b(h - 2.5, h, 0, T, zb, zt)
    b(-h, h, 0, T, zt - 2.5, zt)
    b(-h - 8, h + 8, -5.5, 6, zb - 3.5, zb, bev=0.6)              # the stool, with horns
    b(-h, h, 6, T + 5, zb - 4, zb - 0.6)                          # the sill outside
    b(-h - 6, h + 6, -2, 0, zb - 17, zb - 3.5, bev=0.4)           # the apron
    for sg in (-1, 1):
        b(sg * h if sg > 0 else -h - 10, sg * h + 10 if sg > 0 else -h, -2.2, 0, zb, zt + 10, bev=0.5)
        b(sg * (h + 8.5) - 1.6, sg * (h + 8.5) + 1.6, -3.4, 0, zb, zt + 10, bev=0.4)
    b(-h - 10, h + 10, -2.2, 0, zt, zt + 10, bev=0.5)
    b(-h - 12.5, h + 12.5, -4.5, 0, zt + 10, zt + 13.5, bev=0.6)  # the cap
    cw, zm = w - 5.0, (zb + zt) / 2

    def sash(d0, z0, z1, bottom):
        d1 = d0 + 4.0
        b(-cw / 2, -cw / 2 + 5, d0, d1, z0, z1, bev=0.3)
        b(cw / 2 - 5, cw / 2, d0, d1, z0, z1, bev=0.3)
        b(-cw / 2 + 5, cw / 2 - 5, d0, d1, z0, z0 + bottom, bev=0.3)
        b(-cw / 2 + 5, cw / 2 - 5, d0, d1, z1 - 5, z1, bev=0.3)
        gw = cw - 10
        for k in (1, 2):
            a = -gw / 2 + gw * k / 3
            b(a - 1.1, a + 1.1, d0 + 0.8, d1 - 0.8, z0 + bottom, z1 - 5)
        zmid = (z0 + bottom + z1 - 5) / 2
        b(-gw / 2, gw / 2, d0 + 0.8, d1 - 0.8, zmid - 1.1, zmid + 1.1)
        dg = d0 + 2.0
        glass.quad([g(c - gw / 2, dg, z0 + bottom), g(c + gw / 2, dg, z0 + bottom), g(c + gw / 2, dg, z1 - 5), g(c - gw / 2, dg, z1 - 5)],
                   tuple(q - r for q, r in zip(g(0, -1, 0), g(0, 0, 0))), "Glass")

    sash(10.5, zm - 2.2, zt - 2.5, 4.4)                           # upper, outside
    sash(5.5, zb + raised, zm + 2.2 + raised, 7.0)                # lower, inside
    frame.box((c - 3, 4.6, zm + 1.0 + raised), (c + 3, 5.6, zm + 3.4 + raised), "Brass", f=lambda q: g(*q))   # the catch


# ---------------------------------------------------------------------------------------------------- a door
def door_frame(part, axis, wall_pos, c, w, z0, h):
    """Linings through the wall, a moulded architrave on both faces, a threshold. wall_pos: where the wall starts."""
    g = wf(axis, wall_pos, -1)       # d runs 0..T through the wall from its low face

    def b(a0, a1, d0, d1, zz0, zz1, m="Paint", bev=0.0):
        part.box((c + a0, d0, z0 + zz0), (c + a1, d1, z0 + zz1), m, bev, f=lambda q: g(*q))

    hw = w / 2
    b(-hw - 0.2, -hw + 2.2, -0.6, T + 0.6, 0, h + 2.2)
    b(hw - 2.2, hw + 0.2, -0.6, T + 0.6, 0, h + 2.2)
    b(-hw, hw, -0.6, T + 0.6, h, h + 2.2)
    b(-hw, hw, -1.0, T + 1.0, -1.0, 1.2, "Oak")
    for d0, d1, dc0, dc1 in ((-2.6, 0, -4.4, 0), (T, T + 2.6, T, T + 4.4)):
        for sg in (-1, 1):
            b(min(sg * hw, sg * (hw + 11)), max(sg * hw, sg * (hw + 11)), d0, d1, 0, h + 11, bev=0.5)
            b(sg * (hw + 9.5) - 1.6, sg * (hw + 9.5) + 1.6, min(d0, d1) - (1.0 if d0 < 0 else 0), max(d0, d1) + (1.0 if d0 > 0 else 0), 0, h + 11, bev=0.4)
            b(min(sg * (hw - 0.5), sg * (hw + 12)), max(sg * (hw - 0.5), sg * (hw + 12)), dc0 if d0 < 0 else d0, d1 if d0 < 0 else dc1, 0, 24, bev=0.5)   # plinth block
        b(-hw - 11, hw + 11, d0, d1, h, h + 11, bev=0.5)
        b(-hw - 13.5, hw + 13.5, dc0 if d0 < 0 else d0, d1 if d0 < 0 else dc1, h + 11, h + 14.5, bev=0.6)


def door_leaf(name, w, h, m="Oak"):
    """The leaf alone, six panels, a brass knob on each face. Origin: the hinge line at the floor; the leaf runs
    along +y from it and is 4.4 thick about x 0, so a yaw turns it about its hinge."""
    p = Part(name)
    lw, lh, th = w - 4.6, h - 0.8, 4.4
    p.box((-1.0, 0, 0.6), (1.0, lw, lh), m)                                           # the panels' own board
    stile, mid = 13.0, 11.0
    rails = ((0.6, 24.0), (88.0, 106.0), (lh * 0.66, lh * 0.66 + 12.0), (lh - 13.0, lh))
    for y0, y1 in ((0, stile), (lw - stile, lw), (lw / 2 - mid / 2, lw / 2 + mid / 2)):
        p.box((-th / 2, y0, 0.6), (th / 2, y1, lh), m, 0.35)
    for z0, z1 in rails:
        p.box((-th / 2, stile, z0), (th / 2, lw - stile, z1), m, 0.35)
    for sx in (-1, 1):
        p.lathe((sx * th / 2, lw - 7.5, 100), [(0, 0), (3.0, 0), (3.0, 0.6), (1.0, 0.9), (1.0, 3.2), (2.6, 4.2), (2.8, 5.6), (2.0, 6.6), (0, 6.9)],
                "Brass", 14, axis=(sx, 0, 0))
        p.box((sx * th / 2 - 0.3, lw - 9.2, 84), (sx * th / 2 + 0.3, lw - 5.8, 96), "Brass")
    for z in (20.0, lh / 2, lh - 20.0):
        p.box((th / 2 - 0.4, -0.3, z - 5), (th / 2 + 0.6, 2.2, z + 5), "Brass")
    return p.finish()


def place(ob, at, yaw=0.0):
    ob.location = P(at)
    ob.rotation_euler = (0, 0, -math.radians(yaw))


# ---------------------------------------------------------------------------------------------------- curtains
def curtains(part, axis, face, s, c, w, zf, zt, seed=1):
    """A pair of heavy curtains on a pole with rings, drawn open and held by cords. The cloth is one surface per
    side: its folds are deep and uneven, pinched under the rings, gathered at the cord and loose below it."""
    g = wf(axis, face, s)
    rnd = random.Random(seed)
    zp = zt + 23.0                                    # the pole
    part.cyl(g(c - w / 2 - 52, -10, zp), g(c + w / 2 + 52, -10, zp), 1.7, "Oak", 12)
    for sg in (-1, 1):
        part.lathe(g(c + sg * (w / 2 + 52), -10, zp), [(1.7, 0), (2.4, 0.6), (2.4, 1.4), (1.3, 2.2), (3.6, 4.6), (4.1, 6.6), (3.4, 8.8), (1.6, 10.2), (0, 10.6)],
                   "Brass", 14, axis=tuple(q - r for q, r in zip(g(sg, 0, 0), g(0, 0, 0))))
        part.box((c + sg * (w / 2 + 44) - 1.2, -11.5, zp - 4.5), (c + sg * (w / 2 + 44) + 1.2, 0, zp - 1.9), "Brass", f=lambda q: g(*q))
    ztop, zbot = zp - 3.0, zf + 1.5
    ztb = zbot + 0.41 * (ztop - zbot)
    nf = 6
    for sg in (-1, 1):
        a_out = c + sg * (w / 2 + 40)
        ph = [rnd.uniform(0, 6.28) for _ in range(4)]
        amp = [rnd.uniform(0.75, 1.2) for _ in range(nf + 2)]

        def width(z):
            if z >= ztb:
                k = (z - ztb) / (ztop - ztb)
                k = k * k * (3 - 2 * k)
                return 17.0 + (64.0 - 17.0) * k ** 1.25
            k = (ztb - z) / (ztb - zbot)
            return 17.0 + 21.0 * (1 - (1 - k) ** 2)

        NS, NZ = 84, 46
        grid = []
        for iz in range(NZ + 1):
            z = ztop + (zbot - ztop) * iz / NZ
            wd = width(z)
            top_pinch = min(1.0, (ztop - z) / 22.0)                       # held flat-ish under the rings
            tie = math.exp(-((z - ztb) / 16.0) ** 2)                      # crushed at the cord
            row = []
            for i in range(NS + 1):
                sx = i / NS
                gs = sx + 0.035 * math.sin(2 * math.pi * 1.5 * sx + ph[0]) * (1 - tie)
                fold = nf * sx + (0.26 * math.sin(2 * math.pi * 2.3 * sx + ph[1]) + 0.14 * math.sin(2 * math.pi * 0.9 * sx + ph[3])) * top_pinch \
                    + 0.16 * math.sin(z / 47.0 + ph[2]) * top_pinch
                k = int(fold) % len(amp)
                a_mix = amp[k] + (amp[(k + 1) % len(amp)] - amp[k]) * (fold - int(fold))
                wave = math.sin(2 * math.pi * fold)
                wave += 0.22 * math.sin(4 * math.pi * fold + ph[0]) * top_pinch       # no two folds alike
                A = (2.6 + 3.6 * top_pinch) * a_mix * (1 - 0.35 * tie) + 1.6 * tie * math.sin(2 * math.pi * 3.1 * sx + ph[3])
                d = -9.0 - 1.5 * tie + A * wave - (1 - top_pinch) * 0.5
                a = a_out - sg * wd * gs
                row.append(part.bm.verts.new(P(g(a, d, z))))
            grid.append(row)
        k = part.mi("Velvet")
        for iz in range(NZ):
            for i in range(NS):
                f = part.bm.faces.new((grid[iz][i], grid[iz][i + 1], grid[iz + 1][i + 1], grid[iz + 1][i]))
                f.material_index, f.smooth = k, True
        # rings on the pole over the pinches, and the cord with its tassel
        for q in range(nf + 1):
            a = a_out - sg * width(ztop) * (q / nf)
            ring = [g(a, -10 + 3.0 * math.cos(t), zp + 3.0 * math.sin(t)) for t in [2 * math.pi * j / 10 for j in range(10)]]
            part.tube(ring, 0.4, "Brass", tuple(q2 - r for q2, r in zip(g(1, 0, 0), g(0, 0, 0))), closed=True, segs=6)
        ac = a_out - sg * 8.5
        loop = [g(ac + 11.0 * math.cos(t), -10.0 + 8.0 * math.sin(t), ztb + 2.5 * math.cos(t) * sg * -1) for t in [2 * math.pi * j / 16 for j in range(16)]]
        part.tube(loop, 0.8, "Cord", (0, 0, 1), closed=True, segs=8)
        part.cyl(g(a_out - sg * 5, -1.6, ztb + 2.5), g(a_out - sg * 5, 0.0, ztb + 2.5), 2.2, "Brass", 10)
        part.lathe(g(ac - sg * 10.5, -17.5, ztb - 17), [(0, 0), (2.3, 0.4), (2.0, 7.5), (1.0, 9.0), (1.4, 10.2), (0.9, 11.4), (0.4, 15.5)], "Cord", 10)


# ---------------------------------------------------------------------------------------------------- neon
W_ = 0.62
LETTERS = {
    "H": [[(0, 0), (0, 1)], [(W_, 0), (W_, 1)], [(0, .5), (W_, .5)]],
    "O": [[(0, 0), (W_, 0), (W_, 1), (0, 1), (0, 0)]],
    "T": [[(0, 1), (W_, 1)], [(W_ / 2, 0), (W_ / 2, 1)]],
    "E": [[(W_, 1), (0, 1), (0, 0), (W_, 0)], [(0, .5), (W_ * .8, .5)]],
    "L": [[(0, 1), (0, 0), (W_, 0)]],
    "P": [[(0, 0), (0, 1), (W_, 1), (W_, .5), (0, .5)]],
    "I": [[(W_ / 2, 0), (W_ / 2, 1)]],
    "C": [[(W_, 1), (0, 1), (0, 0), (W_, 0)]],
    "U": [[(0, 1), (0, 0), (W_, 0), (W_, 1)]],
    "R": [[(0, 0), (0, 1), (W_, 1), (W_, .5), (0, .5)], [(W_ * .35, .5), (W_, 0)]],
    "S": [[(W_, 1), (0, 1), (0, .5), (W_, .5), (W_, 0), (0, 0)]],
    "B": [[(0, 0), (0, 1), (W_ * .85, 1), (W_ * .85, .5), (0, .5)], [(W_ * .85, .5), (W_, .5), (W_, 0), (0, 0)]],
    "A": [[(0, 0), (0, 1), (W_, 1), (W_, 0)], [(0, .45), (W_, .45)]],
    "W": [[(0, 1), (W_ * .22, 0), (W_ * .5, .65), (W_ * .78, 0), (W_, 1)]],
    "N": [[(0, 0), (0, 1), (W_, 0), (W_, 1)]],
    "D": [[(0, 0), (0, 1), (W_ * .6, 1), (W_, .7), (W_, .3), (W_ * .6, 0), (0, 0)]],
    "G": [[(W_, 1), (0, 1), (0, 0), (W_, 0), (W_, .5), (W_ * .5, .5)]],
}


def rounded(pts, r, steps=5):
    """A bent tube's path: every corner of the stroke turned on a radius."""
    closed = pts[0] == pts[-1]
    core = pts[:-1] if closed else pts
    n, out = len(core), []
    for i, p in enumerate(core):
        if not closed and i in (0, n - 1):
            out.append(p)
            continue
        a, b = Vector(core[i - 1]), Vector(core[(i + 1) % n])
        p = Vector(p)
        da, db = (a - p), (b - p)
        k = min(r, da.length / 2, db.length / 2)
        s, e = p + da.normalized() * k, p + db.normalized() * k
        for j in range(steps + 1):
            t = j / steps
            out.append(tuple((1 - t) ** 2 * s + 2 * (1 - t) * t * p + t * t * e))
    return out, closed


def neon_text(part, text, origin, height, m, right=(1, 0, 0), up=(0, 0, 1), normal=(0, 1, 0), vertical=False, r=1.6, gap=0.30):
    """Single-stroke letters of bent tube. origin: the bottom left of the first letter (the top letter if vertical)."""
    R, U, O = Vector(right), Vector(up), Vector(origin)
    pen = 0.0
    for ch in text:
        if ch == " ":
            pen += 0.6
            continue
        for stroke in LETTERS[ch]:
            path, closed = rounded(stroke, 0.16)
            if vertical:
                pts = [tuple(O + R * (u * height) + U * ((v - 1 - pen) * height)) for u, v in path]
            else:
                pts = [tuple(O + R * ((u + pen) * height) + U * (v * height)) for u, v in path]
            part.tube(pts, r, m, normal, closed=closed)
        pen += (1.0 + gap) if vertical else (W_ + gap)
    return pen * height


# ==================================================================================================== THE HOUSE
BX0, BX1, BY0, BY1, BZ, BTOP = 340.0, 1640.0, -170.0, 730.0, 370.0, 710.0
bed, kit = finish_bands("bed", BZ, BTOP), finish_bands("kit", 0, 340)
hall_low = finish_bands("hall", 0, 340) + finish_bands("hall", 370, 710)            # under and on the landing
hall_well = [(0, 110, "Oak"), (110, 658, "HallPaper"), (658, 710, "Plaster")]        # the open height by the stair


def hall_side():
    return [b + (-100.0, 260.0) for b in hall_low] + [b + (260.0, 1100.0) for b in hall_well]

BW = [(950.0, 150.0, BZ + 75, BZ + 270), (1210.0, 150.0, BZ + 75, BZ + 270)]     # the bedroom's two windows
LW = (160.0, 120.0, BZ + 80, BZ + 270)                                           # the landing window
KW = (-600.0, 150.0, 95.0, 240.0)                                                # the kitchen window
DOOR_W, DOOR_H = 140.0, 240.0

wall("Hall_S", "x", -T, -T, 320, 0, 710, posf=hall_low, openings=[LW])
wall("Hall_N", "x", 1060, -T, 340, 0, 710, neg=hall_well, openings=[(120, DOOR_W, 0, DOOR_H), (120, DOOR_W, 252, 300)])
wall("Hall_W", "y", -T, 0, 1060, 0, 710, neg=kit, posf=hall_side(), openings=[(600, DOOR_W, 0, DOOR_H)])
wall("Hall_E", "y", 320, -170, 1060, 0, 710, neg=hall_side(), posf=bed,
     openings=[(130, DOOR_W, BZ, BZ + DOOR_H), (920, DOOR_W, 0, DOOR_H)])
wall("Bed_S", "x", BY0 - T, 320, BX1 + T, 340, 710, posf=bed, openings=BW)
wall("Bed_N", "x", BY1, 340, BX1 + T, 340, 710, neg=bed)
wall("Bed_E", "y", BX1, BY0, BY1, 340, 710, neg=bed)
wall("Kit_S", "x", 420, -900, -T, 0, 370, posf=kit, openings=[KW])
wall("Kit_N", "x", 1060, -900, -T, 0, 370, neg=kit)
wall("Kit_W", "y", -900, 440, 1060, 0, 370, posf=kit)

slab("Bed_Floor", BX0, BX1, BY0, BY1, BZ, 30, "BoardsX")
slab("Bed_Lid", BX0, BX1, BY0, BY1, BTOP + 30, 30, "Plaster")
slab("Hall_Floor", 0, 320, 0, 1060, 0, 30, "BoardsY")
slab("Hall_Lid", 0, 320, 0, 1060, 740, 30, "Plaster")
slab("Landing", 0, 320, 0, 260, BZ, 30, "BoardsY", side_m="Oak")
slab("Kit_Floor", -880, -T, 440, 1060, 0, 30, "KitTiles")
slab("Kit_Lid", -880, -T, 440, 1060, 370, 30, "Plaster")

# ---------------------------------------------------------------------------------------------------- the bedroom
FX, FW, FD = 760.0, 180.0, 36.0                       # the chimney breast on the north wall: centre, width, depth
trim = Part("Bed_Trim")
gaps = {"S": [(c - w / 2 - 13, c + w / 2 + 13, zb - BZ - 18, zt - BZ + 14) for c, w, zb, zt in BW],
        "W": [(130 - DOOR_W / 2 - 14, 130 + DOOR_W / 2 + 14, 0, DOOR_H + 15)],
        "N": [(FX - FW / 2, FX + FW / 2, 0, 400)]}
SPECS = [(SKIRT, "Paint", 0), (DADO, "Paint", 92), (PICTURE, "Paint", 286), (CORNICE, "Paint", 340)]
room_trim(trim, BX0, BX1, BY0, BY1, BZ, SPECS, gaps)
for profile, m, zr in SPECS:                           # the same mouldings round the breast
    d = max(q for q, _ in profile)
    if profile is SKIRT or profile is DADO:
        for a0, a1 in ((FX - FW / 2 - d, FX - 62), (FX + 62, FX + FW / 2 + d)):
            run(trim, m, profile, "x", BY1 - FD, -1, a0, a1, BZ + zr)
    else:
        run(trim, m, profile, "x", BY1 - FD, -1, FX - FW / 2 - d, FX + FW / 2 + d, BZ + zr)
    run(trim, m, profile, "y", FX - FW / 2, -1, BY1 - FD, BY1, BZ + zr)
    run(trim, m, profile, "y", FX + FW / 2, 1, BY1 - FD, BY1, BZ + zr)
trim.finish()

win = Part("Bed_Windows")
glass = Part("Bed_Glass")
for i, (c, w, zb, zt) in enumerate(BW):
    sash_window(win, glass, "x", BY0, 1, c, w, zb, zt, raised=14.0 if i == 0 else 0.0)   # one left open a hand: the night air
win.finish()
glass.finish()

cur = Part("Bed_Curtains", auto_uv=False)
for i, (c, w, zb, zt) in enumerate(BW):
    curtains(cur, "x", BY0, 1, c, w, BZ, zt, seed=11 + i)
cur.finish()

# the chimney breast, its fireplace, the mantel and what stands on it
fp = Part("Bed_Fireplace")
gF = wf("x", BY1, -1)                                  # a along x, d<0 into the room from the north wall
OPW, OPH = 84.0, 88.0                                  # the fire's opening


def fb(a0, a1, d0, d1, z0, z1, m, bev=0.0):
    fp.box((FX + a0, d0, BZ + z0), (FX + a1, d1, BZ + z1), m, bev, f=lambda q: gF(*q))


for z0, z1, m in ((0, 95, "BedDado"), (95, 288, "BedPaper"), (288, 340, "Plaster")):
    if z0 == 0:
        fb(-FW / 2, -OPW / 2, -FD, 0, 0, 95, m)
        fb(OPW / 2, FW / 2, -FD, 0, 0, 95, m)
        fb(-OPW / 2, OPW / 2, -FD, 0, OPH, 95, m)
    else:
        fb(-FW / 2, FW / 2, -FD, 0, z0, z1, m)
fb(-OPW / 2, OPW / 2, -1.0, 0, 0, OPH, "Soot")                         # the fire back
for sg in (-1, 1):
    fb(sg * OPW / 2 - 0.5, sg * OPW / 2 + 0.5, -FD + 1, 0, 0, OPH, "Soot")
fb(-OPW / 2, OPW / 2, -FD + 1, 0, 0, 0.8, "Soot")
fb(-FW / 2 + 2, FW / 2 - 2, -FD - 46, -FD, 0, 2.2, "Hearth", 0.5)     # the hearth
for sg in (-1, 1):                                                     # the slate surround
    fb(min(sg * (OPW / 2 + 1), sg * (OPW / 2 + 23)), max(sg * (OPW / 2 + 1), sg * (OPW / 2 + 23)), -FD - 5, -FD, 2.2, 112, "Marble", 0.5)
    fb(min(sg * (OPW / 2 - 9), sg * (OPW / 2 + 1)), max(sg * (OPW / 2 - 9), sg * (OPW / 2 + 1)), -FD - 1.2, -FD + 6, 2.2, OPH, "Hearth")   # tiled cheeks
    fb(sg * (OPW / 2 + 12) - 13, sg * (OPW / 2 + 12) + 13, -FD - 7, -FD, 2.2, 14, "Marble", 0.5)
    fb(sg * (OPW / 2 + 12) - 13, sg * (OPW / 2 + 12) + 13, -FD - 7, -FD, 100, 112, "Marble", 0.5)
fb(-OPW / 2 - 23, OPW / 2 + 23, -FD - 5, -FD, OPH + 8, 112, "Marble", 0.5)
fb(-OPW / 2 + 1, OPW / 2 - 1, -FD - 1.2, -FD + 6, OPH - 9, OPH + 8, "Hearth")
fb(-OPW / 2 - 31, OPW / 2 + 31, -FD - 17, -FD, 112, 117.5, "Marble", 0.8)   # the shelf
fb(-OPW / 2 - 27, OPW / 2 + 27, -FD - 11, -FD, 108.5, 112, "Marble", 0.5)
# an iron basket for the coals
for k in range(7):
    a = -27 + 9 * k
    fp.cyl(gF(FX + a, -FD + 4, BZ + 9), gF(FX + a, -FD + 4, BZ + 27), 0.8, "Iron", 8)
for z in (9, 27):
    fp.cyl(gF(FX - 29, -FD + 4, BZ + z), gF(FX + 29, -FD + 4, BZ + z), 0.9, "Iron", 8)
fb(-29, 29, -FD + 4, -4, 8, 10, "Iron")
for sg in (-1, 1):
    fp.cyl(gF(FX + sg * 29, -FD + 4, BZ + 0.8), gF(FX + sg * 29, -FD + 4, BZ + 31), 1.1, "Iron", 8)
    fp.lathe(gF(FX + sg * 29, -FD + 4, BZ + 31), [(1.1, 0), (2.2, 1.2), (2.4, 2.6), (1.4, 4.2), (0, 4.8)], "Brass", 10)
# the glass over the mantel: it faces the windows and holds the sign in it
MZ0, MZ1, MWD = 128.0, 262.0, 116.0
fb(-MWD / 2, MWD / 2, -FD - 2.4, -FD, MZ0, MZ1, "Gilt", 0.8)
fb(-MWD / 2 + 7, MWD / 2 - 7, -FD - 2.9, -FD - 2.4, MZ0 + 7, MZ1 - 7, "Mirror")
fb(-MWD / 2 - 3, MWD / 2 + 3, -FD - 4.2, -FD, MZ1, MZ1 + 5, "Gilt", 0.8)
# on the shelf: a clock between two candlesticks
fb(-11, 11, -FD - 13, -FD - 4, 117.5, 121, "Oak", 0.4)
fb(-9.5, 9.5, -FD - 12, -FD - 5, 121, 139, "Oak", 0.6)
fp.lathe(gF(FX, -FD - 12, BZ + 130), [(0, 0), (6.4, 0), (6.9, 0.5), (6.4, 1.0), (0, 1.0)], "Brass", 20, axis=(0, -1, 0))
fp.lathe(gF(FX, -FD - 12.9, BZ + 130), [(0, 0), (5.6, 0), (5.6, 0.25), (0, 0.25)], "Ivory", 20, axis=(0, -1, 0))
fb(-0.3, 0.3, -FD - 13.5, -FD - 13.2, 130, 134.2, "Iron")
fb(-0.3, 3.0, -FD - 13.5, -FD - 13.2, 129.7, 130.3, "Iron")
for sg in (-1, 1):
    fp.lathe(gF(FX + sg * 52, -FD - 9, BZ + 117.5), [(0, 0), (5.0, 0), (5.2, 0.8), (2.2, 1.8), (1.2, 3.5), (1.9, 6), (1.1, 8.5), (1.0, 17), (2.0, 18.5), (1.2, 20), (2.6, 21.5), (2.8, 22.6), (0, 22.6)],
             "Brass", 14)
    fp.lathe(gF(FX + sg * 52, -FD - 9, BZ + 140.1), [(0, 0), (1.05, 0), (1.05, 13 - 4 * (sg > 0)), (0.3, 14 - 4 * (sg > 0)), (0, 14 - 4 * (sg > 0))], "Ivory", 10)
fp.finish()

# the bedroom door: frame in the hall's east wall, leaf apart
bdf = Part("Bed_DoorFrame")
door_frame(bdf, "y", 320, 130, DOOR_W, BZ, DOOR_H)
bdf.finish()
leaf = door_leaf("DoorLeaf", DOOR_W, DOOR_H)
place(leaf, (330 + 7.8, 130 - DOOR_W / 2 + 2.3, BZ), -28)      # ajar into the room: the hall lamp falls through

# ---------------------------------------------------------------------------------------------------- lived in
def framed(part, axis, face, s, c, zc, w, h, pic, frame="Gilt", rail_z=None):
    """A picture in a moulded frame, hung by two cords from the picture rail as such houses hang them."""
    g = wf(axis, face, s)
    into = tuple(q - r for q, r in zip(g(0, -1, 0), g(0, 0, 0)))
    # which way is "right" for someone looking at the wall: turn the wall's inward normal a quarter left
    ax = tuple(q - r for q, r in zip(g(1, 0, 0), g(0, 0, 0)))
    right = (into[1], -into[0], 0)
    k = 1 if (ax[0] * right[0] + ax[1] * right[1]) > 0 else -1
    fw = 6.0
    for a0, a1, z0, z1 in ((-w / 2 - fw, w / 2 + fw, h / 2, h / 2 + fw), (-w / 2 - fw, w / 2 + fw, -h / 2 - fw, -h / 2),
                           (-w / 2 - fw, -w / 2, -h / 2, h / 2), (w / 2, w / 2 + fw, -h / 2, h / 2)):
        part.box((c + a0, -4.2, zc + z0), (c + a1, -0.6, zc + z1), frame, 0.9, f=lambda q: g(*q))
    part.box((c - w / 2 - 1, -1.6, zc - h / 2 - 1), (c + w / 2 + 1, -0.4, zc + h / 2 + 1), "Soot", f=lambda q: g(*q))
    part.picture([g(c - k * w / 2, -2.0, zc - h / 2), g(c + k * w / 2, -2.0, zc - h / 2),
                  g(c + k * w / 2, -2.0, zc + h / 2), g(c - k * w / 2, -2.0, zc + h / 2)], into, pic)
    if rail_z:
        for sg in (-1, 1):
            part.cyl(g(c + sg * (w / 2 - 4), -1.2, zc + h / 2 + fw), g(c + sg * 3, -3.0, rail_z + 2.5), 0.22, "Cord", 5)
        part.box((c - 5, -3.6, rail_z + 1.5), (c + 5, -2.6, rail_z + 6.5), "Brass", f=lambda q: g(*q))


def radiator(part, axis, face, s, c, zf, sections=14, m="Paint"):
    """A cast-iron column radiator on its feet, with its valve: the house is cold tonight."""
    g = wf(axis, face, s)
    pitch, H = 6.2, 64.0
    x0 = c - pitch * (sections - 1) / 2
    for i in range(sections):
        a = x0 + i * pitch
        for d in (-6.5, -13.5):
            part.cyl(g(a, d, zf + 10), g(a, d, zf + H - 4), 2.1, m, 8)
        part.box((a - 2.7, -16.0, zf + H - 8), (a + 2.7, -4.0, zf + H), m, 1.2, f=lambda q: g(*q))
        part.box((a - 2.7, -16.0, zf + 7), (a + 2.7, -4.0, zf + 15), m, 1.2, f=lambda q: g(*q))
    for a in (x0, x0 + pitch * (sections - 1)):
        for d in (-6.5, -13.5):
            part.cyl(g(a, d, zf), g(a, d, zf + 8), 1.6, m, 8)
    a = x0 + pitch * (sections - 1) + 3
    part.cyl(g(a, -10, zf + 11), g(a + 9, -10, zf + 11), 1.3, "Brass", 8)
    part.cyl(g(a + 9, -10, zf), g(a + 9, -10, zf + 17), 1.3, "Brass", 8)
    part.lathe(g(a + 9, -10, zf + 17), [(1.3, 0), (2.6, 0.6), (2.8, 1.8), (1.2, 2.6), (3.4, 3.2), (3.4, 4.4), (0, 4.8)], "Brass", 10)


def pendant(part, at, drop=78.0):
    """A plaster ceiling rose, a cord, a fringed parchment shade."""
    x, y, z = at
    part.lathe((x, y, z), [(0, 0), (34, 0), (34, -1.2), (30, -2.2), (27, -1.6), (22, -3.6), (17, -2.6), (11, -5.2), (5, -4.4), (3.2, -7.5), (0, -7.5)], "Paint", 28)
    part.cyl((x, y, z - 7), (x, y, z - drop + 26), 0.45, "Cord", 6)
    part.lathe((x, y, z - drop), [(9, 26), (10.5, 25.2), (24, 2.0), (24.6, 0), (23.8, 0), (9.8, 24), (9, 24.6)], "Shade", 24)
    part.lathe((x, y, z - drop), [(24.6, 0), (24.9, -4.5), (24.3, -4.5), (24.0, 0)], "Cord", 24)
    part.lathe((x, y, z - drop + 8), [(0, 0), (3.0, 2.5), (3.4, 6), (2.2, 9.5), (1.4, 12), (1.4, 16), (0, 16)], "Ivory", 12)


life = Part("Bed_Life")
framed(life, "y", BX1, -1, 60.0, BZ + 196, 104, 72, "PicHarbour", rail_z=BZ + 286)          # over the bed's head
framed(life, "x", BY1, -1, 1130.0, BZ + 190, 92, 64, "PicMoor", "Oak", rail_z=BZ + 286)     # over the dresser
framed(life, "y", BX0, 1, 330.0, BZ + 180, 38, 54, "PicBotanical", "Oak", rail_z=BZ + 286)  # by the door
radiator(life, "x", BY0, 1, BW[1][0], BZ)
pendant(life, (990.0, 400.0, BTOP))
life.finish()

rug = Part("Bed_Rug")
RX0, RX1, RY0, RY1, RZ = 990 - 270, 990 + 270, 300 - 180, 300 + 180, BZ + 1.3
rug.box((RX0, RY0, BZ), (RX1, RY1, RZ - 0.05), "RunnerEdge")
rug.picture([(RX0, RY1, RZ), (RX1, RY1, RZ), (RX1, RY0, RZ), (RX0, RY0, RZ)], (0, 0, 1), "Rug")
rug.finish()

# ---------------------------------------------------------------------------------------------------- the stair
RISE, GOING, STEPS = 18.5, 27.0, 20
YF = 260.0 + GOING * (STEPS - 1)                       # the foot of the first riser: y 773


def SL(q):
    """The stair's own numbers to the house's: l along the climb from the foot, w across (-80 the open side,
    +80 the wall), z."""
    return (240.0 + q[1], YF - q[0], q[2])


def zn(l):
    return RISE + l * RISE / GOING                     # the line of the nosings


st = Part("Stair")
for i in range(1, STEPS):
    st.box((GOING * (i - 1) - 2.6, -76.0, RISE * i - 2.8), (GOING * i, 77.0, RISE * i), "Oak", 0.7, f=SL)
for i in range(1, STEPS + 1):
    l, z0, z1 = GOING * (i - 1), RISE * (i - 1), RISE * i - 2.8
    st.box((l, -76.0, z0), (l + 2.0, 77.0, z1), "Paint", f=SL)
    st.box((l - 0.8, -38.0, z0), (l, 38.0, z1 + 0.6), "Runner", f=SL)
    for sg in (-1, 1):
        st.box((l - 0.95, sg * 38.0 - 2.5 * (sg > 0), z0), (l + 0.02, sg * 38.0 + 2.5 * (sg < 0), z1 + 0.7), "RunnerEdge", f=SL)
    if i < STEPS:
        st.box((l - 2.6 - 0.6, -38.0, RISE * i), (GOING * i - 0.8, 38.0, RISE * i + 0.9), "Runner", f=SL)
        for sg in (-1, 1):
            st.box((l - 3.3, sg * 38.0 - 2.5 * (sg > 0), RISE * i), (GOING * i - 0.8, sg * 38.0 + 2.5 * (sg < 0), RISE * i + 1.0), "RunnerEdge", f=SL)
    st.cyl(SL((l - 2.2, -43.0, z0 + 1.3)), SL((l - 2.2, 43.0, z0 + 1.3)), 0.55, "Brass", 8)
    for sg in (-1, 1):
        st.box((l - 2.6, sg * 43.0 - 0.6, z0 + 0.2), (l - 0.2, sg * 43.0 + 0.6, z0 + 2.6), "Brass", f=SL)
LT_ = GOING * (STEPS - 1)                              # 513: where the flight meets the landing
string = [(-8.0, 0.0), (-8.0, zn(-8.0) + 6), (LT_, zn(LT_) + 6), (LT_, 340.0), ((30 - RISE) * GOING / RISE, 0.0)]
for w0, w1 in ((-80.0, -76.0), (77.0, 80.0)):
    st.prism([SL((l, w0, z)) for l, z in string], [SL((l, w1, z)) for l, z in string], "Oak")
# under the open side: a panelled spandrel, and the cupboard under the stairs at its tall end
sp = [((30 - RISE) * GOING / RISE + 2, 0.0), (LT_, 338.0), (LT_, 0.0)]
st.prism([SL((l, -79.0, z)) for l, z in sp], [SL((l, -77.5, z)) for l, z in sp], "Oak")
for l in range(90, int(LT_), 70):
    st.box((l - 4.5, -80.0, 0.0), (l + 4.5, -78.6, zn(l) - 30.5), "Oak", 0.3, f=SL)
st.box((20.0, -80.6, 0.0), (LT_, -78.6, 16.0), "Oak", 0.4, f=SL)
st.box((LT_ - 4.0, -80.0, 0.0), (LT_, 80.0, 340.0), "Oak", f=SL)                      # the cupboard's front, under the landing's edge
for w0, w1 in ((-80.0, -68.0), (-9.0, 3.0), (68.0, 80.0)):
    st.box((LT_ - 0.2, w0, 0.0), (LT_ + 1.2, w1, 340.0), "Oak", 0.3, f=SL)
for z0, z1 in ((0.0, 20.0), (204.0, 216.0), (326.0, 340.0)):
    st.box((LT_ - 0.2, -80.0, z0), (LT_ + 1.2, 80.0, z1), "Oak", 0.3, f=SL)
st.lathe(SL((LT_ + 1.2, -14.0, 104.0)), [(0, 0), (1.8, 0), (1.8, 0.5), (0.7, 0.8), (0.7, 2.4), (1.9, 3.2), (1.5, 4.6), (0, 4.9)], "Brass", 10, axis=(0, -1, 0))
st.finish()

bal = Part("Stair_Balustrade")
BALUSTER = [(1.6, 0), (1.6, 0.10), (2.2, 0.12), (2.4, 0.15), (1.4, 0.19), (1.1, 0.27), (1.7, 0.44), (1.9, 0.52), (1.2, 0.72), (1.0, 0.80),
            (1.5, 0.83), (1.9, 0.855), (1.5, 0.88), (1.6, 0.90), (1.6, 1.0)]
RAIL = [(-3.2, -2.5), (3.2, -2.5), (3.7, 0), (2.6, 2.4), (0, 3.0), (-2.6, 2.4), (-3.7, 0)]


def newel(at, z0, z1):
    x, y = at
    bal.box((x - 5.5, y - 5.5, z0), (x + 5.5, y + 5.5, z1), "Oak", 0.6)
    bal.box((x - 7.0, y - 7.0, z1), (x + 7.0, y + 7.0, z1 + 2.6), "Oak", 0.5)
    bal.lathe((x, y, z1 + 2.6), [(0, 0), (3.0, 0), (2.0, 1.2), (2.0, 2.2), (4.6, 4.5), (5.4, 7.5), (4.6, 10.5), (2.4, 12.6), (0, 13.2)], "Oak", 14)
    bal.box((x - 6.3, y - 6.3, z0), (x + 6.3, y + 6.3, z0 + 22.0), "Oak", 0.5)


HR = 90.0                                               # the handrail above the nosings
newel(SL((-12.0, -78.0, 0.0))[:2], 0.0, zn(-12.0) + HR + 14)
newel((165.5, 254.5), BZ - 46.0, BZ + 118.0)
l0, l1 = -8.0, LT_ + 1.0
bal.prism([SL((l0, -78.0 + w, zn(l0) + HR + z)) for w, z in RAIL], [SL((l1, -78.0 + w, zn(l1) + HR + z)) for w, z in RAIL], "Oak")
for i in range(1, STEPS):
    for dl in (7.0, 20.5):
        l = GOING * (i - 1) + dl
        zb_, zt_ = zn(l) + 5.0, zn(l) + HR - 2.0
        bal.lathe(SL((l, -78.0, zb_)), [(r, h * (zt_ - zb_)) for r, h in BALUSTER], "Paint", 8)
# the landing's own rail, over the passage
bal.box((0.0, 256.0, BZ), (160.0, 261.5, BZ + 4.5), "Oak", 0.4)
bal.prism([(0.0, 258.5 + w, BZ + 96.0 + z) for w, z in RAIL], [(160.0, 258.5 + w, BZ + 96.0 + z) for w, z in RAIL], "Oak")
for k in range(13):
    bal.lathe((9.0 + k * 11.6, 258.5, BZ + 4.5), [(r, h * 89.5) for r, h in BALUSTER], "Paint", 8)
bal.box((0.0, 253.0, BZ), (5.5, 264.0, BZ + 112.0), "Oak", 0.5)                        # the half newel on the wall
bal.finish()


# ---------------------------------------------------------------------------------------------------- the hall
def panelling(part, axis, face, s, a0, a1, zf, gaps=(), top=110.0, m="Oak"):
    """Oak below the rail: a skirting, a moulded cap, and stiles between."""
    at = a0
    for g0, g1 in sorted(gaps) + [(a1, a1)]:
        if g0 - at > 6:
            run(part, m, SKIRT, axis, face, s, at, g0, zf)
            run(part, m, DADO, axis, face, s, at, g0, zf + top - 4)
            n = max(1, round((g0 - at) / 66.0))
            g = wf(axis, face, s)
            for k in range(n + 1):
                a = at + 4.5 + (g0 - at - 9.0) * k / n
                part.box((a - 4.5, -1.3, zf + 18), (a + 4.5, 0, zf + top - 4), m, 0.3, f=lambda q: g(*q))
            part.box((at, -1.0, zf + 18), (g0, 0, zf + 27), m, f=lambda q: g(*q))
            part.box((at, -1.0, zf + top - 13), (g0, 0, zf + top - 4), m, f=lambda q: g(*q))
        at = max(at, g1)


ht = Part("Hall_Trim")
DG = DOOR_W / 2 + 14
panelling(ht, "y", 0, 1, 0, 1060, 0, [(600 - DG, 600 + DG)])                         # west wall, ground
panelling(ht, "x", 1060, -1, 0, 320, 0, [(120 - DG, 120 + DG)])                      # north wall, either side of the front door
panelling(ht, "x", 0, 1, 0, 320, 0)                                                  # south wall under the landing
panelling(ht, "y", 320, -1, 0, 256, 0)                                               # east wall under the landing
panelling(ht, "y", 320, -1, YF + 14, 1060, 0, [(920 - DG, 920 + DG)])                # east wall by the front door
panelling(ht, "x", 0, 1, 0, 320, BZ, [(LW[0] - LW[1] / 2 - 13, LW[0] + LW[1] / 2 + 13)])   # the landing: south, round its window
panelling(ht, "y", 0, 1, 0, 256, BZ)                                                 #              west
panelling(ht, "y", 320, -1, 0, 262, BZ, [(130 - DG, 130 + DG)])                      #              east, round the bedroom door
room_trim(ht, 0, 320, 0, 1060, BZ, [(PICTURE, "Paint", 286), (CORNICE, "Paint", 340)])
room_trim(ht, 0, 320, 0, 256, 0, [(CORNICE, "Paint", 340)])                          # under the landing
sash_glass = Part("Hall_Glass")
sash_window(ht, sash_glass, "x", 0, 1, LW[0], LW[1], LW[2], LW[3])
# the fanlight over the front door: three lights
gN = wf("x", 1060, -1)
for a in (-70, -23.5, 23.5, 70):
    ht.box((120 + a - 1.6, 7, 252), (120 + a + 1.6, 12, 300), "Paint", f=lambda q: gN(*q))
for z in (252, 298):
    ht.box((50, 7, z), (190, 12, z + 2.2), "Paint", f=lambda q: gN(*q))
sash_glass.quad([gN(50, 9.5, 252), gN(190, 9.5, 252), gN(190, 9.5, 300), gN(50, 9.5, 300)], (0, -1, 0), "Glass")
sash_glass.finish()
door_frame(ht, "x", 1060, 120, DOOR_W, 0, DOOR_H)
door_frame(ht, "y", -T, 600, DOOR_W, 0, DOOR_H)
door_frame(ht, "y", 320, 920, DOOR_W, 0, DOOR_H)
# a runner down the passage, a row of coat pegs by the door, a lantern hung in the well
ht.box((36.0, 290.0, 0.0), (124.0, 1030.0, 0.9), "Runner")
for x0, x1 in ((36.0, 41.0), (119.0, 124.0)):
    ht.box((x0, 290.0, 0.0), (x1, 1030.0, 1.0), "RunnerEdge")
gW = wf("y", 0, 1)
ht.box((760.0, -2.4, 158.0), (900.0, 0, 170.0), "Oak", 0.5, f=lambda q: gW(*q))
for a in range(775, 900, 22):
    ht.cyl(gW(a, -2.4, 164.0), gW(a, -8.5, 166.5), 0.7, "Brass", 8)
    ht.lathe(gW(a, -8.5, 166.5), [(0, 0), (1.5, 0.3), (1.7, 1.2), (0, 1.8)], "Brass", 8, axis=(1, 0, 0.3))
for yy, zz, ww, hh, pic in ((650.0, 262.0, 46, 34, "PicPier"), (520.0, 352.0, 46, 34, "PicViaduct"), (392.0, 446.0, 34, 46, "PicStreet")):
    framed(ht, "y", 320, -1, yy, zz, ww, hh, pic, "Oak")                             # pictures climbing with the stair
LX, LY, LZ = 120.0, 900.0, 470.0
ht.cyl((LX, LY, 710.0), (LX, LY, LZ + 44), 0.5, "Iron", 6)
ht.lathe((LX, LY, 710.0), [(0, 0), (7, 0), (6, -2), (2, -4), (0, -4)], "Iron", 12)
for sx in (-1, 1):
    for sy in (-1, 1):
        ht.box((LX + sx * 11 - 0.7, LY + sy * 11 - 0.7, LZ), (LX + sx * 11 + 0.7, LY + sy * 11 + 0.7, LZ + 34), "Iron")
ht.box((LX - 12.5, LY - 12.5, LZ - 1.5), (LX + 12.5, LY + 12.5, LZ), "Iron")
ht.lathe((LX, LY, LZ + 34), [(17, 0), (16, 1.5), (5, 9), (2, 10), (0, 10)], "Iron", 4)
ht.lathe((LX, LY, LZ + 2), [(0, 0), (7.5, 0), (8.5, 14), (7.5, 28), (0, 28)], "Shade", 12)
ht.finish()
for name, at, yaw in (("DoorLeaf_Front", (120 - DOOR_W / 2 + 2.3, 1060 + 4.0, 0.0), -90.0),
                      ("DoorLeaf_Kitchen", (-T + 4.0, 600 - DOOR_W / 2 + 2.3, 0.0), 24.0),
                      ("DoorLeaf_FrontRoom", (320 + 4.0, 920 - DOOR_W / 2 + 2.3, 0.0), 0.0)):
    dup = leaf.copy()
    dup.name = "SM_" + name
    scene.collection.objects.link(dup)
    place(dup, at, yaw)

# ---------------------------------------------------------------------------------------------------- the kitchen
kt = Part("Kit_Trim")
KSPECS = [(SKIRT, "Paint", 0), (DADO, "Paint", 117), (PICTURE, "Paint", 286), (CORNICE, "Paint", 340)]
room_trim(kt, -880, -T, 440, 1060, 0, KSPECS,
          {"S": [(KW[0] - KW[1] / 2 - 13, KW[0] + KW[1] / 2 + 13, KW[2] - 18, KW[3] + 14)], "E": [(600 - DG, 600 + DG, 0, DOOR_H + 15)]})
kglass = Part("Kit_Glass")
sash_window(kt, kglass, "x", 440, 1, KW[0], KW[1], KW[2], KW[3])
kt.finish()
kglass.finish()
kcur = Part("Kit_Curtains", auto_uv=False)
curtains(kcur, "x", 440, 1, KW[0], KW[1], KW[2] - 22, KW[3], seed=31)
kcur.finish()

# ---------------------------------------------------------------------------------------------------- across the yard
# What the south windows look at: the back of a hotel, 15 m off, and its sign. The sign is the street's one loud
# colour and it reaches into the house: through the bedroom's two windows, the kitchen's, and the landing's.
YB = -1750.0
SX, SZ0, SZ1, SY = 950.0, 330.0, 1010.0, YB + 150.0          # a blade sign standing off the wall on iron arms
bd = Part("Backdrop_Hotel")
bd.box((-900, YB - 600, -20), (2700, YB, 1750), "Brick")
bd.box((-920, YB - 620, 1750), (2720, YB + 14, 1790), "Marble")                  # the coping
bd.box((-1400, YB, -20), (3200, BY0 - 30, -10), "Yard")                           # the wet yard between
lit = {(1, 3), (4, 1), (6, 4), (0, 0), (8, 2), (3, 4)}
for col in range(11):
    for row in range(5):
        x, z = -700 + col * 320, 250 + row * 290
        if SX - 130 < x < SX + 130 and row < 4:
            continue                                                             # the sign hangs here
        bd.box((x - 55, YB, z - 6), (x + 55, YB + 9, z), "Paint")
        bd.box((x - 50, YB - 1, z), (x + 50, YB + 2.5, z + 150), "WinLit" if (col, row) in lit else "WinDark")
        bd.box((x - 1.5, YB, z), (x + 1.5, YB + 4, z + 150), "SignMetal")
        bd.box((x - 50, YB, z + 73), (x + 50, YB + 4, z + 77), "SignMetal")
bd.finish()

sign = Part("Sign_Hotel")
sign.box((SX - 78, SY - 34, SZ0), (SX + 78, SY, SZ1), "SignMetal", 2.0)
for z in (SZ0 + 60, (SZ0 + SZ1) / 2, SZ1 - 60):
    sign.box((SX - 4, YB, z - 4), (SX + 4, SY - 34, z + 4), "SignMetal")
    sign.cyl((SX, YB, z + 70), (SX, SY - 20, z + 4), 1.6, "SignMetal", 8)
tubes = Part("Sign_Hotel_Tubes")
LH = 96.0
neon_text(tubes, "HOTEL", (SX - W_ * LH / 2, SY + 6, SZ1 - 38), LH, "NeonRed", vertical=True, r=2.3, gap=0.27)
border, _ = rounded([(SX - 68, SZ0 + 12), (SX + 68, SZ0 + 12), (SX + 68, SZ1 - 12), (SX - 68, SZ1 - 12), (SX - 68, SZ0 + 12)], 22.0, 6)
tubes.tube([(x, SY + 5, z) for x, z in border], 1.6, "NeonCyan", (0, 1, 0), closed=True)
sign.finish()
tubes.finish()

OWN = {"DoorLeaf": ((330 + 7.8, 130 - DOOR_W / 2 + 2.3, BZ), -28.0)}       # pieces with their own origin: where, and turned how
ph = Part("Sign_PictureHouse")                                             # origin: the middle of its foot; it reads from +y
PW, LHT = 660.0, 100.0
for x in (-PW / 2, 0.0, PW / 2):
    ph.cyl((x, 0, 0), (x, 0, 330), 4.0, "SignMetal", 8)
    ph.cyl((x, -140, 0), (x, 0, 250), 2.5, "SignMetal", 6)
for z in (60, 172, 190, 302):
    ph.cyl((-PW / 2 - 20, 0, z), (PW / 2 + 20, 0, z), 2.2, "SignMetal", 6)
for k in range(8):
    x0 = -PW / 2 + k * PW / 8
    ph.cyl((x0, 0, 60), (x0 + PW / 8, 0, 172), 1.2, "SignMetal", 5)
    ph.cyl((x0 + PW / 8, 0, 190), (x0, 0, 302), 1.2, "SignMetal", 5)
pt_ = Part("Sign_PictureHouse_Tubes")
neon_text(pt_, "PICTURE", (-7 * (W_ + 0.3) * LHT / 2 + 15, 7, 196), LHT, "NeonAmber", r=2.3)
neon_text(pt_, "HOUSE", (-5 * (W_ + 0.3) * LHT / 2 + 15, 7, 66), LHT, "NeonAmber", r=2.3)
pt_.tube([(-PW / 2 + 10, 7, 40), (PW / 2 - 10, 7, 40)], 1.8, "NeonCyan", (0, 1, 0))
pt_.tube([(-PW / 2 + 10, 7, 322), (PW / 2 - 10, 7, 322)], 1.8, "NeonCyan", (0, 1, 0))
ph.finish()
pt_.finish()
OWN["Sign_PictureHouse"] = OWN["Sign_PictureHouse_Tubes"] = ((-420.0, YB + 8.0, 1790.0), 0.0)
for name, (at, yaw) in OWN.items():
    place(PARTS[name], at, yaw)

# Small things people leave about (generated models, fitted by Handoff/props/scripts/fit_generated.py; the list of
# what each is and what it cost is Handoff/house/clutter_pieces.json). Where each stands in the house, and its yaw.
CLUTTER = {
    "HallBoots": ((38.0, 1034.0, 0.0), 100.0),             # by the front door, toes to the wall
    "HallCoats": ((12.0, 838.0, 56.0), 0.0),               # its own rod rests on the pegs
    "UmbrellaStand": ((292.0, 1034.0, 0.0), 0.0),          # the other side of the door
    "Slippers": ((1335.0, 40.0, BZ), -20.0),               # by the bed
    "BookStack": ((672.0, 580.0, BZ), 30.0),               # on the floor by the armchair
    "Wireless": ((1160.0, 708.0, BZ + 92.0), 90.0),         # on the dresser
    "CoalScuttle": ((868.0, 676.0, BZ), 0.0),              # at the hearth
    "LongcaseClock": ((92.0, 18.5, 0.0), 0.0),             # under the landing, its face up the passage
    "HallTable": ((26.0, 150.0, 0.0), 90.0),               # under the landing, along the west wall: telephone and lamp
    "Aspidistra": ((40.0, 40.0, BZ), 0.0),                 # the landing's corner by the window
}

# ==================================================================================================== HAND OVER
if OUT:
    import json
    os.makedirs(OUT, exist_ok=True)
    listing = {}
    for name, ob in sorted(PARTS.items()):
        keep = (ob.location.copy(), ob.rotation_euler.copy())
        ob.location, ob.rotation_euler = (0, 0, 0), (0, 0, 0)
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        path = os.path.join(OUT, "SM_House_%s.glb" % name)
        bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=True, export_yup=True, export_apply=True,
                                  export_materials="EXPORT", export_image_format="JPEG", export_image_quality=88)
        ob.location, ob.rotation_euler = keep
        lo = [min(v.co[i] for v in ob.data.vertices) / CM for i in range(3)]
        hi = [max(v.co[i] for v in ob.data.vertices) / CM for i in range(3)]
        at, yaw = OWN.get(name, ((0.0, 0.0, 0.0), 0.0))
        listing[name] = {"file": "glb/SM_House_%s.glb" % name, "at": list(at), "yaw": yaw,
                         "box_min": [round(lo[0], 1), round(-hi[1], 1), round(lo[2], 1)], "box_max": [round(hi[0], 1), round(-lo[1], 1), round(hi[2], 1)],
                         "faces": len(ob.data.polygons), "materials": [m.name for m in ob.data.materials]}
        print("MADE %-28s %6d faces  %s" % (name, len(ob.data.polygons), os.path.getsize(path) // 1024), "KB")
    data = {
        "units": "Unreal centimetres, relative to the house origin (the hall's south-west inside corner, ground floor). Every piece is "
                 "placed at 'at' with 'yaw' and no scale; all but the door leaf and the picture house sign sit at the origin.",
        "pieces": listing,
        "old_sets": {"kitchen_origin": [-450, 750, 0], "bedroom_origin": [990, 280, BZ],
                     "note": "today's Kitchen and Bedroom marks, props and lamps keep their numbers when KIT and BED are moved to "
                             "house origin + these. Ceilings are 340 now (were 290 and 300): pendants and ceiling lamps go up."},
        "doors": {"leaf_mesh": "DoorLeaf (136 x 239, hinge at its origin, runs along +y at yaw 0)",
                  "front": {"hinge": [120 - DOOR_W / 2 + 2.3, 1064.0, 0], "closed_yaw": -90, "opens": "into the hall: yaw toward -180"},
                  "kitchen": {"hinge": [-16.0, 600 - DOOR_W / 2 + 2.3, 0], "closed_yaw": 0, "opens": "into the kitchen: yaw toward +90"},
                  "bedroom": {"hinge": [337.8, 130 - DOOR_W / 2 + 2.3, BZ], "closed_yaw": 0, "opens": "into the bedroom: yaw toward -90"},
                  "front_room": {"hinge": [324.0, 920 - DOOR_W / 2 + 2.3, 0], "closed_yaw": 0, "opens": "never: nothing is behind it"}},
        "walk": {"front_door_inside": [120, 1000, 0], "stair_foot": [240, YF + 40, 0], "stair_top": [240, 230, BZ],
                 "bedroom_door_landing_side": [270, 130, BZ], "kitchen_door_hall_side": [60, 600, 0],
                 "stair_ramp": {"from": [240, YF, 0], "to": [240, 260, BZ], "width": 150,
                                "note": "lay the unseen ramp here as the old stair had; the balustrade side (x 160) needs a blocking wall "
                                        "from the ramp up 100, and the landing edge y 260 for x 0..160 the same"}},
        "walls": [{"name": n, "axis": a, "low_face": q, "from": a0, "to": a1, "z0": z0, "z1": z1}
                  for n, a, q, a0, a1, z0, z1 in (("Hall_S", "x", -T, -T, 320, 0, 710), ("Hall_N", "x", 1060, -T, 340, 0, 710),
                                                  ("Hall_W", "y", -T, 0, 1060, 0, 710), ("Hall_E", "y", 320, -170, 1060, 0, 710),
                                                  ("Bed_S", "x", BY0 - T, 320, BX1 + T, 340, 710), ("Bed_N", "x", BY1, 340, BX1 + T, 340, 710),
                                                  ("Bed_E", "y", BX1, BY0, BY1, 340, 710), ("Kit_S", "x", 420, -900, -T, 0, 370),
                                                  ("Kit_N", "x", 1060, -900, -T, 0, 370), ("Kit_W", "y", -900, 440, 1060, 0, 370))],
        "openings": {"bedroom_windows": BW, "landing_window": LW, "kitchen_window": KW, "door_width": DOOR_W, "door_height": DOOR_H,
                     "chimney_breast": {"centre_x": FX, "width": FW, "depth": FD, "wall": "bedroom north, y 730", "coals": [FX, BY1 - FD + 14, BZ + 20]}},
        "lights_as_framed_in_blender": [
            {"what": "the hotel sign's light through the bedroom windows: a spot, deep pink (1.0, 0.06, 0.22)", "from": [SX, SY + 40, 760], "aim": [SX, 250, BZ + 40], "cone_deg": 40},
            {"what": "the same through the landing window", "from": [SX, SY + 40, 760], "aim": [160, 60, 470], "cone_deg": 11},
            {"what": "the same through the kitchen window", "from": [SX, SY + 40, 760], "aim": [KW[0], 520, 120], "cone_deg": 9},
            {"what": "the moon: a directional light, pale blue (0.55, 0.70, 1.0), travelling", "direction": [900, 1200, -930]},
            {"what": "bedside lamp, warm", "at": [1590, 60, BZ + 105]}, {"what": "corner lamp, warm", "at": [670, 640, BZ + 150]},
            {"what": "coals in the grate, orange-red, low", "at": [FX, BY1 - FD - 8, BZ + 22]}, {"what": "bedroom pendant", "at": [990, 400, BTOP - 66]},
            {"what": "hall lantern, warm", "at": [120, 900, 455]}, {"what": "landing lamp", "at": [60, 60, BZ + 215]},
            {"what": "under the landing", "at": [40, 420, 215]}, {"what": "the hall table's lamp, small and warm", "at": [26, 128, 100]}, {"what": "kitchen pendant", "at": [-410, 750, 235]}],
        "clutter": {k: {"file": "../props/generated/SM_%s.glb" % k, "at": list(v[0]), "yaw": v[1],
                        "note": "a generated model; origin at the middle of its footprint, lowest point"} for k, v in CLUTTER.items()},
        "glow_materials": {"NeonRed": [1.0, 0.07, 0.20], "NeonCyan": [0.10, 0.85, 1.0], "NeonAmber": [1.0, 0.55, 0.12], "WinLit": [1.0, 0.66, 0.30], "Shade": [0.80, 0.62, 0.40],
                           "note": "the film is exposed for a mid grey of 5: give the neon a glow power of 30 or more, the lit windows about 8"},
    }
    json.dump(data, open(os.path.join(OUT, "..", "house_placement.json"), "w"), indent=1)

# ==================================================================================================== LOOK FRAMES
# Blender's own light, to judge shapes, surfaces and the idea of the light. The game's light is the driver's pass.
if RENDER or BLEND:
    os.makedirs(RENDER or os.path.dirname(BLEND), exist_ok=True)

    def light(name, kind, at, energy, rgb, aim=None, size=0.1, spot=None, blend=0.3):
        d = bpy.data.lights.new(name, kind)
        d.energy, d.color = energy, rgb
        if kind == "SPOT":
            d.spot_size, d.spot_blend, d.shadow_soft_size = spot, blend, size
        elif kind == "POINT":
            d.shadow_soft_size = size
        elif kind == "SUN":
            d.angle = size
        ob = bpy.data.objects.new(name, d)
        scene.collection.objects.link(ob)
        ob.location = P(at)
        if aim:
            ob.rotation_euler = (P(aim) - P(at)).to_track_quat("-Z", "Y").to_euler()
        return ob

    light("Bedside", "POINT", (1590, 60, BZ + 105), 90, (1.0, 0.62, 0.30), size=0.07)
    light("Corner", "POINT", (670, 640, BZ + 150), 60, (1.0, 0.66, 0.34), size=0.07)
    light("Coals", "POINT", (FX, BY1 - FD - 8, BZ + 22), 26, (1.0, 0.30, 0.08), size=0.05)
    light("Moon", "SUN", (300, -900, 1300), 1.6, (0.55, 0.70, 1.0), aim=(1200, 300, BZ), size=0.02)
    light("Neon", "SPOT", (SX, SY + 40, 760), 9000, (1.0, 0.06, 0.22), aim=(SX, 250, BZ + 40), size=0.9, spot=math.radians(40))
    bpy.data.lights["Neon"].volume_factor = 0.02
    glow = light("SignGlow", "POINT", (SX, SY + 60, 680), 420, (1.0, 0.07, 0.22), size=1.5)     # the sign in the mist, and on the hotel's bricks
    glow.data.volume_factor = 2.0
    light("Pendant", "POINT", (990, 400, BTOP - 66), 22, (1.0, 0.72, 0.45), size=0.1)
    try:
        probe = bpy.data.objects.new("MirrorProbe", bpy.data.lightprobes.new("MirrorProbe", "PLANE"))
        scene.collection.objects.link(probe)
        probe.location = P((FX, BY1 - FD - 3.2, BZ + 195))
        probe.rotation_euler = (-math.pi / 2, 0, 0)
        probe.scale = (0.56, 0.65, 1.0)
    except Exception as e:
        print("probe:", e)
    light("Lantern", "POINT", (120, 900, 455), 120, (1.0, 0.68, 0.38), size=0.12)
    light("LandingLamp", "POINT", (60, 60, BZ + 215), 35, (1.0, 0.70, 0.42), size=0.08)
    light("UnderLanding", "POINT", (40, 420, 215), 30, (1.0, 0.66, 0.36), size=0.08)
    light("TableLamp", "POINT", (34, 128, 104), 14, (1.0, 0.68, 0.38), size=0.06)
    n2 = light("NeonLanding", "SPOT", (SX, SY + 40, 760), 9000, (1.0, 0.06, 0.22), aim=(160, 60, 470), size=0.9, spot=math.radians(11))
    n3 = light("NeonKitchen", "SPOT", (SX, SY + 40, 760), 7000, (1.0, 0.06, 0.22), aim=(KW[0], 520, 120), size=0.9, spot=math.radians(9))
    n2.data.volume_factor = n3.data.volume_factor = 0.02
    light("KitchenLamp", "POINT", (-450, 750, 235), 80, (1.0, 0.70, 0.40), size=0.1)
    PARTS["Hall_Glass"].hide_render = PARTS["Kit_Glass"].hide_render = True


    PARTS["Bed_Glass"].hide_render = True           # Blender's glass would stop the sign's light; the game's will not
    PROPS = os.path.join(HERE, "..", "props", "generated", "tripo")
    BO = (990.0, 280.0, BZ)

    def dress(name, at, yaw=0.0, origin=BO, folder=None):
        path = os.path.join(folder or PROPS, "SM_%s.glb" % name)
        if not os.path.exists(path):
            print("no prop", name)
            return
        before = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=path)
        root = bpy.data.objects.new("Prop_" + name, None)
        scene.collection.objects.link(root)
        for ob in set(bpy.data.objects) - before:
            if ob.parent is None and ob is not root:
                ob.parent = root
        place(root, (origin[0] + at[0], origin[1] + at[1], origin[2] + (at[2] if len(at) > 2 else 0)), yaw)

    for name, at, yaw in (("BedT", (475, -340), 0), ("WardrobeT", (-250, -419), 0), ("NightstandLamp", (620, -220), 0),
                          ("DresserT", (140, 425), 0), ("KitchenChairT", (592, 336), 200), ("ScreenT", (-300, -235), 85),
                          ("BookcaseT", (-631, 130), -90), ("BookcaseT", (-631, 210), -90), ("ArmchairT", (-250, 270), -50),
                          ("ArmchairT", (-90, 330), -105)):
        dress(name, at, yaw)
    for name, at, yaw in (("KitchenTableT", (40, 0), 0), ("KitchenCupboardsPlain", (7.5, 282), 0), ("KitchenDresser", (-407, 150), 0),
                          ("KitchenCupboardsSink", (-205, 278), 0), ("KitchenRange", (230, 277), 0), ("KitchenPendant", (40, 0, 247), 0)):
        dress(name, at, yaw, origin=(-450.0, 750.0, 0.0))
    for name, (at, yaw) in CLUTTER.items():
        dress(name, at, yaw, origin=(0.0, 0.0, 0.0), folder=os.path.join(HERE, "..", "props", "generated"))
    world = bpy.data.worlds.new("Night")
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    bg.inputs["Color"].default_value = (0.012, 0.02, 0.05, 1.0)
    bg.inputs["Strength"].default_value = 0.6
    vol = world.node_tree.nodes.new("ShaderNodeVolumeScatter")
    vol.inputs["Density"].default_value = 0.004
    vol.inputs["Anisotropy"].default_value = 0.5
    world.node_tree.links.new(vol.outputs["Volume"], world.node_tree.nodes["World Output"].inputs["Volume"])
    scene.world = world
    try:
        scene.render.engine = "BLENDER_EEVEE"
    except TypeError:
        scene.render.engine = "BLENDER_EEVEE_NEXT"
    ee = scene.eevee
    for k, v in (("taa_render_samples", 48), ("use_raytracing", True), ("use_shadows", True), ("volumetric_end", 40.0),
                 ("volumetric_tile_size", "4"), ("volumetric_samples", 96), ("use_volumetric_shadows", True)):
        try:
            setattr(ee, k, v)
        except Exception as e:
            print("eevee:", k, e)
    scene.view_settings.exposure = 1.4
    try:
        scene.view_settings.look = "AgX - Medium High Contrast"
    except Exception:
        pass
    scene.render.resolution_x, scene.render.resolution_y = 1600, 900
    if BLEND:
        bpy.ops.wm.save_as_mainfile(filepath=BLEND)
    VIEWS = {
        "bed_enter": ((470, 380, BZ + 185), (1250, 180, BZ + 110), 22),
        "bed_windows": ((1010, 560, BZ + 165), (1060, -170, BZ + 175), 24),
        "bed_fire": ((1130, 330, BZ + 160), (760, 730, BZ + 125), 26),
        "bed_curtain_close": ((1000, 40, BZ + 150), (1090, -170, BZ + 150), 48),
        "bed_mantel_close": ((880, 560, BZ + 150), (800, 700, BZ + 140), 48),
        "sign": ((950, -260, BZ + 190), (950, YB, 700), 35),
        "hall_enter": ((120, 1035, 170), (215, 300, 265), 18),
        "hall_stair": ((205, 880, 165), (225, 0, 470), 22),
        "hall_landing": ((215, 330, BZ + 150), (250, 40, BZ + 150), 20),
        "hall_down": ((70, 150, BZ + 175), (140, 1060, 60), 20),
        "hall_newel_close": ((60, 900, 150), (175, 770, 80), 30),
        "hall_geo_close": ((120, 1035, 170), (215, 300, 265), 18),
        "hall_up_close": ((240, 700, 240), (200, 0, 500), 22),
        "kitchen": ((-60, 980, 175), (-640, 520, 120), 18),
        "kitchen_window": ((-520, 800, 165), (-600, 440, 165), 26),
        "roofs": ((160, -40, BZ + 180), (-420, YB, 1900), 35),
        "under_landing_close": ((90, 520, 160), (150, 0, 120), 20),
        "hall_door_close": ((185, 800, 150), (120, 1060, 85), 20),
        "hall_pegs_close": ((230, 990, 150), (0, 840, 120), 22),
        "hall_nook_close": ((120, 430, 165), (60, 40, 105), 22),
        "hall_nook": ((120, 430, 165), (60, 40, 105), 22),
        "landing_plant_close": ((215, 215, BZ + 150), (60, 30, BZ + 70), 24),
        "bed_dresser_close": ((1150, 540, BZ + 140), (1150, 730, BZ + 115), 28),
        "bed_hearth_close": ((800, 500, BZ + 120), (800, 700, BZ + 45), 26),
        "bed_slippers_close": ((1250, 190, BZ + 120), (1335, 40, BZ), 30),
        "bed_fight": ((880, 420, BZ + 175), (1150, -60, BZ + 120), 22),
        "bed_radiator_close": ((1150, 60, BZ + 120), (1215, -170, BZ + 70), 40),
    }
    if RENDER:
        for name, (at, to, lens) in VIEWS.items():
            if ONLY and name not in ONLY.split(","):
                continue
            cam = bpy.data.objects.new(name, bpy.data.cameras.new(name))
            cam.data.lens, cam.data.clip_start, cam.data.clip_end = lens, 0.05, 200
            scene.collection.objects.link(cam)
            cam.location = P(at)
            cam.rotation_euler = (P(to) - P(at)).to_track_quat("-Z", "Y").to_euler()
            scene.camera = cam
            work = light("Work", "POINT", at, 260 if name.endswith("_close") else 0, (1, 1, 1), size=0.5)   # close-ups get a plain lamp
            scene.render.filepath = os.path.join(RENDER, name + ".png")
            bpy.ops.render.render(write_still=True)
            print("FRAME", scene.render.filepath)
            bpy.data.objects.remove(work)

print("PARTS", len(PARTS), sorted(PARTS))
