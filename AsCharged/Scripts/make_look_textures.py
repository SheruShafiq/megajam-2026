"""Write the two small pictures the painted look is shaped by. No download, no generator: numpy.

    python AsCharged/Scripts/make_look_textures.py

  SourceArt/Look/T_Brush.png   pushes the edge between light and shade about, so a band of light ends like a
                               brush mark and not like a ruled line. Red: long strokes one way. Green: strokes
                               across them. Blue: soft blotches. Mid grey means "leave the edge where it is".
  SourceArt/Look/T_Hatch.png   four weights of hand hatching for the engine's shadow hatching (red lightest,
                               then green, blue, alpha boldest): strokes that wander and break, not ruled lines.
Both tile without a seam. make_sets.py imports them. Written during the jam (2026-11-12).
"""
import os

import numpy
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(HERE), "SourceArt", "Look")
SIZE = 512


def field(rng, slope, stretch=(1.0, 1.0), lowest=2.0):
    """Tiling noise with a falling spectrum; stretch > 1 along an axis makes marks long that way."""
    fy = numpy.fft.fftfreq(SIZE)[:, None] * SIZE * stretch[1]
    fx = numpy.fft.fftfreq(SIZE)[None, :] * SIZE * stretch[0]
    radius = numpy.sqrt(fx * fx + fy * fy)
    radius[0, 0] = 1.0
    spectrum = (rng.normal(size=(SIZE, SIZE)) + 1j * rng.normal(size=(SIZE, SIZE))) * radius ** -slope
    spectrum[radius < lowest] = 0.0
    out = numpy.real(numpy.fft.ifft2(spectrum))
    low, high = numpy.percentile(out, [1, 99])
    return numpy.clip((out - low) / (high - low), 0.0, 1.0)


def brush():
    rng = numpy.random.default_rng(1112)
    along = field(rng, 1.7, stretch=(9.0, 1.0), lowest=3.0)      # long marks along x
    across = field(rng, 1.7, stretch=(1.0, 9.0), lowest=3.0)     # long marks along y
    blotch = field(rng, 2.3, lowest=2.0)
    # A stroke has a soft body and a ragged end: mix each direction with a little of the blotches.
    red = numpy.clip(0.75 * along + 0.25 * blotch, 0, 1)
    green = numpy.clip(0.75 * across + 0.25 * blotch, 0, 1)
    return numpy.dstack([red, green, blotch])


def hatch():
    rng = numpy.random.default_rng(2026)
    yy, xx = numpy.mgrid[0:SIZE, 0:SIZE].astype("float64")
    wander = field(rng, 2.2, lowest=2.0) * 22.0          # the hand does not keep a ruler
    breaks = field(rng, 1.4, stretch=(5.0, 1.0), lowest=4.0)   # where a stroke lifts off the page
    layers = []
    for lines, angle, weight, keep in ((24, 1, 0.34, 0.50), (24, 1, 0.50, 0.38), (32, -1, 0.50, 0.34), (48, 1, 0.62, 0.22)):
        # Diagonal strokes that tile: the phase runs a whole number of turns across the picture both ways.
        phase = (xx + angle * yy + wander) * (lines / SIZE)
        stroke = 0.5 + 0.5 * numpy.cos(2.0 * numpy.pi * phase)
        ink = numpy.clip((stroke - (1.0 - weight)) / 0.12, 0.0, 1.0) * numpy.clip((breaks - keep) / 0.1, 0.0, 1.0)
        layers.append(ink)
    # Each bolder weight keeps the lighter ones under it.
    red = layers[0]
    green = numpy.maximum(red, layers[1])
    blue = numpy.maximum(green, layers[2])
    alpha = numpy.maximum(blue, layers[3])
    # The engine reads white as "no hatching": store paper as 1 and ink as 0.
    return 1.0 - numpy.dstack([red, green, blue, alpha])


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    Image.fromarray((brush() * 255.0 + 0.5).astype("uint8"), "RGB").save(os.path.join(OUT, "T_Brush.png"))
    Image.fromarray((hatch() * 255.0 + 0.5).astype("uint8"), "RGBA").save(os.path.join(OUT, "T_Hatch.png"))
    print("wrote", OUT)
