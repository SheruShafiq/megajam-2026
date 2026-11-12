"""Stick-figure contact sheet from the points bvh_sheet.py writes. Row 1 side-on, row 2 from the front.
The right arm is drawn red so the sword hand reads at a glance. Written during the jam (2026-11-12)."""
import json
import sys

from PIL import Image, ImageDraw, ImageFont

data = json.load(open(sys.argv[1]))
dst = sys.argv[2]
frames = sorted(data["frames"], key=int)
W, H, PX = 220, 300, 120.0          # tile size, pixels per metre
img = Image.new("RGB", (W * len(frames), H * 2 + 30), (24, 26, 30))
d = ImageDraw.Draw(img)
try:
    font = ImageFont.truetype("consola.ttf", 13)
except OSError:
    font = ImageFont.load_default()
# Centre each view on the hips of the first frame.
h0 = data["frames"][frames[0]]["Hips"]
for col, f in enumerate(frames):
    pts = data["frames"][f]
    t = (int(f) - data["first"]) / data["fps"]
    tag = " TOP" if int(f) == data["top"] else (" BLOW" if int(f) == data["blow"] else "")
    d.text((col * W + 6, 4), "%.2fs%s" % (t, tag), font=font, fill=(255, 210, 120) if tag else (200, 200, 200))
    for row, (ax, sign) in enumerate([(1, -1), (0, 1)]):   # side: forward axis (y) to the right; front: x
        ox, oy = col * W + W / 2, 24 + row * H + H - 20
        d.line((col * W, oy, col * W + W, oy), fill=(70, 70, 70))
        for a, b in data["links"]:
            pa, pb = pts[a], pts[b]
            xa, ya = ox + sign * (pa[ax] - h0[ax]) * PX, oy - pa[2] * PX
            xb, yb = ox + sign * (pb[ax] - h0[ax]) * PX, oy - pb[2] * PX
            red = a.startswith("Right") and ("Arm" in a or "Hand" in a or "ForeArm" in a) or b.startswith("RightHand")
            d.line((xa, ya, xb, yb), fill=(235, 80, 70) if red else (200, 210, 225), width=3)
d.text((6, H * 2 + 12), "row 1: side-on (forward = right)   row 2: from the front   red: right arm", font=font, fill=(150, 150, 150))
img.save(dst)
print("sheet: " + dst)
