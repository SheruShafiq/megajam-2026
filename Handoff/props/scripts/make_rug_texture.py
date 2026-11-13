"""Draws the house's rug: a worn red wool rug with borders and a medallion, as a colour texture.

    python Handoff/props/scripts/make_rug_texture.py <out.png>

Pillow and numpy only (no generator). The picture is 1536 x 1024, long side along U; make_house_smalls.py lays it
on the rug meshes. Wear is low-frequency noise that lightens and greys the pile, strongest along the long middle
where feet go. Written during the jam (2026-11-13).
"""
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

W, H = 1536, 1024
RED = (112, 22, 20)
DEEP = (58, 12, 14)
NAVY = (24, 28, 46)
OCHRE = (168, 118, 52)
CREAM = (196, 176, 138)

img = Image.new("RGB", (W, H), RED)
d = ImageDraw.Draw(img)


def frame(inset, width, colour):
    d.rectangle([inset, inset, W - 1 - inset, H - 1 - inset], outline=colour, width=width)


# borders, outside in
d.rectangle([0, 0, W - 1, H - 1], fill=NAVY)
d.rectangle([70, 70, W - 71, H - 71], fill=RED)
frame(18, 6, OCHRE)
frame(52, 5, OCHRE)
# a running motif in the outer border: small diamonds
for x in range(60, W - 60, 46):
    for y in (35, H - 36):
        d.polygon([(x, y - 11), (x + 11, y), (x, y + 11), (x - 11, y)], fill=CREAM if (x // 46) % 2 else OCHRE)
for y in range(60, H - 60, 46):
    for x in (35, W - 36):
        d.polygon([(x, y - 11), (x + 11, y), (x, y + 11), (x - 11, y)], fill=CREAM if (y // 46) % 2 else OCHRE)
frame(96, 4, DEEP)
frame(118, 3, OCHRE)
# corner pieces
for cx, cy in ((190, 190), (W - 191, 190), (190, H - 191), (W - 191, H - 191)):
    d.polygon([(cx, cy - 46), (cx + 46, cy), (cx, cy + 46), (cx - 46, cy)], fill=NAVY, outline=OCHRE, width=4)
    d.ellipse([cx - 9, cy - 9, cx + 9, cy + 9], fill=CREAM)
# the medallion: nested lozenges with points along the long axis
cx, cy = W // 2, H // 2
for (rx, ry, fill, line) in ((380, 250, DEEP, OCHRE), (300, 190, NAVY, OCHRE), (210, 130, RED, CREAM), (110, 70, NAVY, OCHRE)):
    d.polygon([(cx - rx, cy), (cx - rx * 0.55, cy - ry), (cx + rx * 0.55, cy - ry), (cx + rx, cy),
               (cx + rx * 0.55, cy + ry), (cx - rx * 0.55, cy + ry)], fill=fill, outline=line, width=5)
d.ellipse([cx - 26, cy - 26, cx + 26, cy + 26], fill=OCHRE)
for sx in (-1, 1):                                  # pendants off the medallion's points
    px = cx + sx * 430
    d.polygon([(px - 30 * sx, cy), (px, cy - 34), (px + 30 * sx, cy), (px, cy + 34)], fill=NAVY, outline=OCHRE, width=4)

a = np.asarray(img).astype(np.float32) / 255.0
rng = np.random.default_rng(7)
# pile: fine grain
grain = rng.normal(0, 0.035, (H, W, 1))
# wear: soft blobs, strongest along the long middle
small = rng.random((H // 64 + 2, W // 64 + 2)).astype(np.float32)
blob = np.asarray(Image.fromarray((small * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC).filter(ImageFilter.GaussianBlur(40))) / 255.0
yy = np.linspace(-1, 1, H)[:, None]
lane = np.exp(-(yy / 0.45) ** 2)
wear = np.clip((blob - 0.45) * 1.6, 0, 1) * (0.35 + 0.65 * lane)
grey = a.mean(axis=2, keepdims=True)
a = a * (1 - 0.45 * wear[..., None]) + (grey * 0.9 + 0.08) * 0.45 * wear[..., None]
a = np.clip(a + grain, 0, 1)
Image.fromarray((a * 255).astype(np.uint8)).save(sys.argv[1])
print("rug texture", sys.argv[1])
