"""A sheet of typed paper for the judge's left hand, modelled by script (no generator, no credits).

  python Handoff/held/scripts/make_paper.py                    (writes the page picture, then runs Blender)

The page (A5, 14.8 x 21 cm) is typed in Courier Prime (SIL OFL, already in AsCharged/Content/Fonts) with PIL, then
Blender 5.1 builds a 0.4 mm sheet with a slight sag, the text reading right from both faces, and exports
Handoff/held/meshes/Paper.glb. Its origin is the corner held in the hand; the sheet lies in the X-Z plane, running
-X (14.8 cm) and +Z (21 cm) in Unreal (Blender X, Z), so in the left hand's space (fingers +Z, palm -Y, index toward
-X) it rises past the fingertips and reaches past the index finger toward him. Written during the jam (2026-11-13).
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.1\blender.exe"
PNG = os.path.join(REPO, "Handoff", "held", "meshes", "paper_page.png")
GLB = os.path.join(REPO, "Handoff", "held", "meshes", "Paper.glb")

LINES = [   # the indictment as AsCharged/SCRIPT.md has the court read it (second draft, Nov 12)
    ("b", "THE INDICTMENT"),
    ("", ""),
    ("", "The defendant, Clyde, stands charged"),
    ("", "as follows."),
    ("", ""),
    ("b", "COUNT ONE   MURDER"),
    ("", "That on the night in question he"),
    ("", "murdered his wife, Vee."),
    ("", ""),
    ("b", "COUNT TWO   MURDER"),
    ("", "That on the same night he murdered"),
    ("", "his brother, Axon."),
    ("", ""),
    ("b", "COUNT THREE   ARSON"),
    ("", "That he set fire to the house he"),
    ("", "shared with them, the said Vee and"),
    ("", "Axon lying within."),
    ("", ""),
    ("b", "COUNT FOUR   MURDER"),
    ("", "That in the nine days that followed,"),
    ("", "at his place of employment and"),
    ("", "elsewhere, he murdered one hundred"),
    ("", "and fourteen persons."),
]


def page():
    from PIL import Image, ImageDraw, ImageFont
    W, H = 1184, 1680                       # 80 px per cm
    img = Image.new("RGB", (W, H), (226, 219, 200))
    d = ImageDraw.Draw(img)
    fonts = os.path.join(REPO, "AsCharged", "Content", "Fonts")
    f = {"": ImageFont.truetype(os.path.join(fonts, "CourierPrime-Regular.ttf"), 34),
         "b": ImageFont.truetype(os.path.join(fonts, "CourierPrime-Bold.ttf"), 38),
         "i": ImageFont.truetype(os.path.join(fonts, "CourierPrime-Italic.ttf"), 34)}
    y = 130
    for style, text in LINES:
        if style == "b":
            w = d.textlength(text, font=f["b"])
            d.text(((W - w) / 2, y), text, fill=(38, 34, 30), font=f["b"])
        else:
            d.text((110, y), text, fill=(52, 47, 42), font=f[style])
        y += 58
    d.line([(110, H - 110), (520, H - 110)], fill=(60, 55, 50), width=3)   # a signature line
    img.save(PNG)


BL = r'''
import bpy, bmesh, math, sys
png, glb = sys.argv[sys.argv.index("--") + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
W, H, T, N = 0.148, 0.21, 0.0004, 12
me = bpy.data.meshes.new("Paper")
bm = bmesh.new()
uv = bm.loops.layers.uv.new()
def sag(x, z):                       # a slight bow away from the hand and a curl at the far corner
    return 0.006 * (x / W) ** 2 + 0.004 * (z / H) ** 2 * (x / W)
grid = {}
for side, yoff in (("f", -T / 2), ("b", T / 2)):
    for i in range(N + 1):
        for j in range(N + 1):
            x, z = -W * i / N, H * j / N
            grid[side, i, j] = bm.verts.new((x, yoff + sag(-x, z), z))
for i in range(N):
    for j in range(N):
        for side in ("f", "b"):
            q = [grid[side, i, j], grid[side, i + 1, j], grid[side, i + 1, j + 1], grid[side, i, j + 1]]
            face = bm.faces.new(q if side == "b" else q[::-1])
            for l in face.loops:
                ii = round(-l.vert.co.x / W * N); jj = round(l.vert.co.z / H * N)
                u = ii / N if side == "f" else 1 - ii / N
                l[uv].uv = (1 - u if side == "f" else u, jj / N)
for i in range(N):                    # the edges between the two faces
    for a, b in ((grid["f", i, 0], grid["f", i + 1, 0]), (grid["f", i, N], grid["f", i + 1, N])):
        pass
bm.normal_update()
bm.to_mesh(me)
bm.free()
ob = bpy.data.objects.new("Paper", me)
bpy.context.scene.collection.objects.link(ob)
mat = bpy.data.materials.new("Paper")
mat.use_nodes = True
nt = mat.node_tree
bsdf = nt.nodes["Principled BSDF"]
tex = nt.nodes.new("ShaderNodeTexImage")
tex.image = bpy.data.images.load(png)
nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
bsdf.inputs["Roughness"].default_value = 0.85
mat.use_backface_culling = False
me.materials.append(mat)
bpy.ops.export_scene.gltf(filepath=glb, export_format="GLB", use_selection=False)
print("PAPER", glb, len(me.vertices), "verts")
'''


def main():
    page()
    tmp = os.path.join(os.environ.get("TEMP", HERE), "make_paper_bl.py")
    open(tmp, "w", encoding="utf-8").write(BL)
    r = subprocess.run([BLENDER, "--background", "--python", tmp, "--", PNG, GLB], capture_output=True, text=True)
    print([l for l in r.stdout.splitlines() if l.startswith("PAPER") or "Error" in l] or r.stderr[-2000:])


if __name__ == "__main__":
    main()
