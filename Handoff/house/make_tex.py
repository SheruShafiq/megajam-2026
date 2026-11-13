"""The house's surfaces, from the generator's pictures to what the house wears (plain Python with Pillow).

    python Handoff/house/make_tex.py

The human, Nov 13 evening, on the first frames: "we might be going down a bit too much of a realism route, I wanna
remain stylised ... the rest of the game can't keep up". So every tiling surface is reduced to a few flat tones, the
way the game's own paint is flat: the picture is softened, cut to a handful of colours with no dither, pulled part
of the way to its own average, and darkened to the film's palette. No normal or roughness maps (a set was made
with the generator's material model, generated/fal/map_*, and set aside: relief on boards and tiles is exactly
the realism he does not want). The rug and the framed pictures are paintings already and keep their detail.
Written during the jam (2026-11-13).
"""
import glob
import os

from PIL import Image, ImageEnhance, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
GEN = os.path.join(HERE, "..", "..", "generated", "fal")
TEX = os.path.join(HERE, "tex")

# out name: (generated folder, tones, how far to its average 0..1, brightness, contrast before cutting)
SURFACES = {
    "wallpaper_bedroom": ("tex_wallpaper_bedroom", 4, 0.10, 0.62, 2.6),
    "wallpaper_hall": ("tex_wallpaper_hall", 4, 0.15, 0.55, 1.0),
    "wallpaper_kitchen": ("tex_wallpaper_kitchen", 4, 0.15, 0.78, 1.3),
    "floorboards": ("tex_floorboards", 6, 0.30, 0.80, 1.0),
    "kitchen_floor": ("tex_kitchen_floor", 6, 0.20, 0.80, 1.0),
    "plaster": ("tex_plaster", 3, 0.50, 0.80, 1.0),
    "brick_soot": ("tex_brick_soot", 6, 0.25, 0.60, 1.0),
    "oak": ("tex_oak_panel", 4, 0.35, 0.90, 1.0),
    "carpet_runner": ("tex_carpet_runner", 3, 0.30, 0.70, 1.0),
}


def flat(im, tones, to_mean, bright, contrast):
    im = ImageEnhance.Contrast(im).enhance(contrast)
    soft = im.filter(ImageFilter.MedianFilter(7)).filter(ImageFilter.GaussianBlur(1.6))
    cut = soft.quantize(colors=tones, method=Image.MEDIANCUT, dither=Image.NONE).convert("RGB")
    cut = cut.filter(ImageFilter.GaussianBlur(0.7))                      # a brush's edge, not a pixel's
    mean = Image.new("RGB", im.size, tuple(int(v) for v in cut.resize((1, 1), Image.BOX).getpixel((0, 0))))
    return ImageEnhance.Brightness(Image.blend(cut, mean, to_mean)).enhance(bright)


for out, (folder, tones, to_mean, bright, contrast) in SURFACES.items():
    src = Image.open(glob.glob(os.path.join(GEN, folder, "00_*.png"))[0]).convert("RGB")
    flat(src, tones, to_mean, bright, contrast).save(os.path.join(TEX, out + ".jpg"), quality=92)
    print("flat", out, tones, "tones")
for f in glob.glob(os.path.join(TEX, "*_n.jpg")) + glob.glob(os.path.join(TEX, "*_r.jpg")):
    os.remove(f)
