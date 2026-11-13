"""Draws the proposed house plan (ground floor, first floor, roof) as one picture: python Handoff/house/draw_plan.py <out.png>.

Units are centimetres, x from the street (0) to the back, y across the front. Written during the jam (2026-11-13).
"""
import sys

from PIL import Image, ImageDraw, ImageFont

S = 0.42                      # px per cm
W_HOUSE, D_HOUSE = 1500, 1300
PAD = 70
PANEL = int(W_HOUSE * S) + 2 * PAD
img = Image.new("RGB", (PANEL * 3, int(D_HOUSE * S) + 2 * PAD + 120), (247, 244, 236))
d = ImageDraw.Draw(img)
try:
    font = ImageFont.truetype("arial.ttf", 15)
    big = ImageFont.truetype("arialbd.ttf", 20)
except OSError:
    font = big = ImageFont.load_default()

WALL = (40, 36, 32)
FILL = {"hall": (226, 214, 190), "living": (236, 205, 160), "kitchen": (240, 222, 170), "bed": (205, 210, 232),
        "bath": (205, 226, 226), "landing": (226, 214, 190), "roof": (196, 200, 210), "stair": (180, 160, 130),
        "box": (220, 214, 205)}


def P(panel, x, y):
    # plan drawn with the street at the bottom: x (depth) goes up the page, y (width) goes right
    return (panel * PANEL + PAD + y * S, PAD + (D_HOUSE - x) * S)


def room(panel, x0, y0, x1, y1, kind, label, dims=True):
    a, b = P(panel, x1, y0), P(panel, x0, y1)
    d.rectangle([a, b], fill=FILL[kind], outline=WALL, width=4)
    cx, cy = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
    text = label + ("\n%.1f x %.1f m" % ((y1 - y0) / 100, (x1 - x0) / 100) if dims else "")
    d.multiline_text((cx, cy), text, fill=(30, 28, 26), font=font, anchor="mm", align="center")


def gap(panel, x0, y0, x1, y1, colour):
    a, b = P(panel, x1, y0), P(panel, x0, y1)
    d.rectangle([a, b], fill=colour)


def stair(panel, x0, x1, y0, y1, steps, label):
    a, b = P(panel, x1, y0), P(panel, x0, y1)
    d.rectangle([a, b], fill=FILL["stair"], outline=WALL, width=2)
    for k in range(1, steps):
        x = x0 + (x1 - x0) * k / steps
        d.line([P(panel, x, y0), P(panel, x, y1)], fill=WALL, width=1)
    d.text(((a[0] + b[0]) / 2, (a[1] + b[1]) / 2), label, fill=(20, 20, 20), font=font, anchor="mm")


def title(panel, text):
    d.text((panel * PANEL + PAD, 18), text, fill=(20, 20, 20), font=big)
    d.text((panel * PANEL + PAD + W_HOUSE * S / 2, PAD + D_HOUSE * S + 26), "street", fill=(90, 90, 90), font=font, anchor="mm")


# ---- ground floor: hall with the stair, front room, kitchen-dining behind through a wide arch
title(0, "Ground floor (ceilings 3.4 m)")
room(0, 0, 0, 1300, 260, "hall", "", dims=False)
room(0, 0, 260, 600, 1500, "living", "Front room\nfire, sofa, armchairs")
room(0, 600, 260, 1300, 1500, "kitchen", "Kitchen and dining\nrange, table, dresser")
stair(0, 300, 800, 20, 170, 20, "stair up")
d.text(P(0, 1000, 130), "hall\n2.6 m wide", fill=(20, 20, 20), font=font, anchor="mm")
gap(0, 560, 500, 640, 1050, FILL["kitchen"])            # the arch, 5.5 m wide
d.text(P(0, 600, 775), "wide arch", fill=(90, 60, 30), font=font, anchor="mm")
gap(0, 150, 255, 290, 265, FILL["hall"])                # door hall to front room
gap(0, 900, 255, 1060, 265, FILL["hall"])               # door hall to kitchen
gap(0, -4, 70, 4, 190, (250, 210, 120))                 # front door
d.text(P(0, -40, 130), "front door", fill=(120, 70, 20), font=font, anchor="mm")
for wy in (520, 1240):
    gap(0, -4, wy - 90, 4, wy + 90, (150, 180, 230))    # front windows
for wy in (600, 1100):
    gap(0, 1296, wy - 80, 1304, wy + 80, (150, 180, 230))

# ---- first floor: landing over the hall, the bedroom (the fight room), bathroom and box room at the front
title(1, "First floor (ceilings 3.4 m)")
room(1, 0, 0, 1300, 260, "landing", "", dims=False)
stair(1, 300, 800, 20, 170, 20, "stair down")
stair(1, 850, 1250, 20, 170, 14, "to the roof")
d.text(P(1, 120, 130), "landing", fill=(20, 20, 20), font=font, anchor="mm")
room(1, 400, 260, 1300, 1500, "bed", "Bedroom (the fights)\nbed, wardrobe, armchairs,\nscreen, bookcases")
room(1, 0, 260, 400, 820, "bath", "Bathroom")
room(1, 0, 820, 400, 1500, "box", "Box room\n(Axon's things)")
gap(1, 520, 255, 680, 265, FILL["bed"])                 # bedroom door: Axon fires from here
d.text(P(1, 600, 360), "door\n(Axon)", fill=(30, 30, 90), font=font, anchor="mm")
for wx in (700, 1100):
    gap(1, wx - 90, 1496, wx + 90, 1504, (150, 180, 230))   # bedroom side windows

# ---- roof: a flat terrace with parapets, the stair hut over the landing, chimneys and the tank as cover
title(2, "Roof terrace (the roof duel)")
room(2, 0, 0, 1300, 1500, "roof", "", dims=False)
room(2, 850, 0, 1300, 260, "hall", "stair hut")
for (x, y, w, h) in ((380, 520, 110, 100), (820, 980, 110, 110), (300, 1250, 150, 150)):
    a, b = P(2, x + h, y), P(2, x, y + w)
    d.rectangle([a, b], fill=(150, 120, 100), outline=WALL, width=2)
d.text(P(2, 650, 750), "15 x 13 m, parapets 0.5 m\nchimneys, tank, air unit as cover\nthe city all round", fill=(20, 20, 20),
       font=font, anchor="mm", align="center")

d.text((PAD, img.height - 40), "One house, walked through without cuts: street - front door - hall - kitchen - stair - landing - "
       "bedroom - roof - and back down and out. Footprint 15 x 13 m, two storeys of 3.4 m plus the terrace.",
       fill=(40, 40, 40), font=font)
img.save(sys.argv[1])
print("plan", sys.argv[1])
