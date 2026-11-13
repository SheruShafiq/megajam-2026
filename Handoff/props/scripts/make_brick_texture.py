"""Draws a weathered brick wall as a tiling colour texture: 88 cm wide by 60 cm tall, four bricks a course, eight courses.

    python Handoff/props/scripts/make_brick_texture.py <out.png>

Pillow and numpy only (no generator). Stretcher bond (each course shifted half a brick), bricks 21 x 6.5 cm in
1 cm mortar, each brick its own shade of red-brown, soot darkening toward the top (rain and smoke on a roof), fine
grain. The picture tiles left to right and top to bottom. make_house_smalls.py lays it on the parapets at true size.
Written during the jam (2026-11-13).
"""
import sys

import numpy as np
from PIL import Image

PX = 1024 / 88.0                        # pixels per cm
W, H = 1024, int(round(60 * PX))
rng = np.random.default_rng(11)
img = np.zeros((H, W, 3), np.float32)
mortar = np.array([0.42, 0.40, 0.36])
img[:] = mortar
course = 7.5
for row in range(8):
    y0 = row * course + 0.5
    shift = 11.0 if row % 2 else 0.0
    for col in range(-1, 5):
        x0 = col * 22.0 + shift + 0.5
        base = np.array([0.42, 0.17, 0.11]) * rng.uniform(0.75, 1.15) + rng.uniform(-0.03, 0.03, 3)
        if rng.random() < 0.12:
            base = base * 0.6                                   # an over-fired dark brick here and there
        for px in range(int(x0 * PX), int((x0 + 21.0) * PX)):
            xx = px % W
            img[int(y0 * PX):int((y0 + 6.5) * PX), xx] = base
grain = rng.normal(0, 0.035, (H, W, 1)).astype(np.float32)
small = rng.random((H // 32 + 2, W // 32 + 2)).astype(np.float32)
blot = np.asarray(Image.fromarray((small * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC)) / 255.0
img = img * (0.85 + 0.3 * blot[..., None]) + grain
img = np.clip(img, 0, 1)
Image.fromarray((img * 255).astype(np.uint8)).save(sys.argv[1])
print("brick texture", sys.argv[1], W, H)
