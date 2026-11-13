"""Flipbooks for the game's effects, made by simulating them: a small 2D fluid solver in numpy (heat, smoke and
velocity on a grid; buoyancy, vortices, a pressure solve), its frames laid out as a flipbook texture that the
particle systems play. No generator, no download, no hand painting. Written during the jam (2026-11-13).

    python AsCharged/Scripts/fx_sim.py flame [--frames 64] [--seed 3] [--preview]

Writes AsCharged/SourceArt/FX/T_<Name>_8x8.png (RGBA: colour in RGB, cover in A) and, with --preview,
a contact sheet and a looping GIF in Saved/fx_preview to look at before anything goes into the engine.
"""
import argparse
import os

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates, zoom

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(HERE), "SourceArt", "FX")
PREVIEW = os.path.join(os.path.dirname(HERE), "Saved", "fx_preview")


class Fluid:
    """Arrays are [y, x] with y = 0 at the bottom. Cell units; time in sim steps."""

    def __init__(self, w, h, seed):
        self.w, self.h = w, h
        self.u = np.zeros((h, w))
        self.v = np.zeros((h, w))
        self.heat = np.zeros((h, w))
        self.smoke = np.zeros((h, w))
        self.rng = np.random.default_rng(seed)
        yy, xx = np.mgrid[0:h, 0:w].astype(float)
        self.xx, self.yy = xx, yy
        edge = np.minimum.reduce([xx / 10.0, (w - 1 - xx) / 10.0, (h - 1 - yy) / 24.0, np.full_like(xx, 1.0)])
        self.sponge = np.clip(edge, 0, 1) ** 0.5

    def advect(self, f, dt, order=3):
        x = self.xx - dt * self.u
        y = self.yy - dt * self.v
        return map_coordinates(f, [y, x], order=order, mode="constant", cval=0.0, prefilter=order > 1)

    def project(self):
        """Make the flow incompressible, exactly, in Fourier space (a grid solve on a plain grid left stripes:
        its odd and even cells drifted apart). The grid wraps round, so the edges are a sponge that stills the
        flow before it can come back in on the other side."""
        h, w = self.u.shape
        kx = 2 * np.pi * np.fft.fftfreq(w)[None, :]
        ky = 2 * np.pi * np.fft.fftfreq(h)[:, None]
        k2 = kx * kx + ky * ky
        k2[0, 0] = 1.0
        U, V = np.fft.fft2(self.u), np.fft.fft2(self.v)
        d = (kx * U + ky * V) / k2
        self.u = np.real(np.fft.ifft2(U - kx * d)) * self.sponge
        self.v = np.real(np.fft.ifft2(V - ky * d)) * self.sponge

    def confine(self, eps, dt):
        """Vorticity confinement: puts back the small curls the grid smears away; it is what makes flame lick."""
        u, v = self.u, self.v
        w = np.zeros_like(u)
        w[1:-1, 1:-1] = 0.5 * (v[1:-1, 2:] - v[1:-1, :-2] - u[2:, 1:-1] + u[:-2, 1:-1])
        a = np.abs(w)
        gx = np.zeros_like(u)
        gy = np.zeros_like(u)
        gx[1:-1, 1:-1] = 0.5 * (a[1:-1, 2:] - a[1:-1, :-2])
        gy[1:-1, 1:-1] = 0.5 * (a[2:, 1:-1] - a[:-2, 1:-1])
        n = np.sqrt(gx * gx + gy * gy) + 1e-6
        u += dt * eps * (gy / n) * w
        v -= dt * eps * (gx / n) * w


def flame(frames, seed, warm=90, w=128, h=256, sub=2):
    """A tongue of fire: heat let in along a broken line at the foot, rising by buoyancy, curled by vortices,
    cooling unevenly so tongues tear off at the top. Returns frames of (heat, smoke)."""
    f = Fluid(w, h, seed)
    rng = f.rng
    cx = w / 2.0
    # The bed: a row of hot spots whose strength wanders, so the fire has several roots that flare in turn.
    N = 9
    roots = np.linspace(cx - w * 0.28, cx + w * 0.28, N) + rng.normal(0, 2.5, N)
    phase = rng.uniform(0, 6.28, N)
    speed = rng.uniform(0.06, 0.16, N)
    out = []
    dt = 1.0
    for step in range((warm + frames) * sub):
        t = step / sub
        src = np.zeros((h, w))
        for i in range(N):
            s = 0.5 + 0.6 * np.sin(phase[i] + speed[i] * t) + 0.25 * rng.normal()
            src += max(s, 0.0) * np.exp(-(((f.xx - roots[i]) / 6.5) ** 2 + ((f.yy - 13.0) / 5.5) ** 2))
        f.heat = np.maximum(f.heat, np.clip(src, 0, 1.0))
        f.v += src * 0.25 * dt
        # The bed shivers sideways: smooth noise, only where the heat comes in.
        f.u += np.clip(src, 0, 1) * gaussian_filter(rng.normal(0, 1, (h, w)), 3.0) * 0.8
        # Buoyancy: heat rises, smoke is a little heavy; a slow side wind that changes keeps it from being a column.
        f.v += dt * (0.12 * f.heat - 0.002 * f.smoke)
        f.u += dt * 0.006 * np.sin(t * 0.05 + f.yy * 0.025) * (f.yy / h)
        f.confine(0.18, dt)
        f.u = f.advect(f.u, dt, order=1)
        f.v = f.advect(f.v, dt, order=1)
        sp = np.sqrt(f.u * f.u + f.v * f.v)
        cap = np.minimum(1.0, 8.0 / (sp + 1e-6))      # no faster than eight cells a step
        f.u *= cap * 0.99
        f.v *= cap * 0.99
        # Grid-scale wobble (two cells a period) is invisible to the curl and the solve and showed as teeth
        # on the flame's edges: a light blur takes it out.
        f.u = gaussian_filter(f.u, 0.7)
        f.v = gaussian_filter(f.v, 0.7)
        f.project()
        heat = np.clip(f.advect(f.heat, dt, order=1), 0, 1.0)
        smoke = np.clip(f.advect(f.smoke, dt, order=1), 0, None)
        # Cooling that is uneven in space and time tears the tops of the tongues away.
        n = gaussian_filter(rng.random((h, w)), 5.0)
        n = (n - n.mean()) / (n.std() + 1e-6)
        cool = (0.0060 + 0.0050 * n) * dt * (0.15 + 2.4 * (f.yy / h) ** 1.3)
        burnt = np.minimum(heat, np.clip(cool, 0.002, None))
        f.heat = (heat - burnt) * f.sponge
        f.smoke = smoke * 0.996 + burnt * 1.6
        if step % sub == sub - 1 and step // sub >= warm:
            out.append((f.heat.copy(), f.smoke.copy()))
    return out


def ramp(t):
    """Heat to the colour of flame: nothing, deep red, orange, gold, a pale yellow core."""
    keys = np.array([0.0, 0.12, 0.30, 0.55, 0.80, 1.05])
    cols = np.array([[0.0, 0.0, 0.0], [0.40, 0.02, 0.0], [0.90, 0.12, 0.01], [1.0, 0.33, 0.03],
                     [1.0, 0.60, 0.14], [1.0, 0.85, 0.50]])
    return np.stack([np.interp(t, keys, cols[:, c]) for c in range(3)], -1)


def flame_rgba(heat, size, foot=14):
    """The frame as the sprite shows it. The bottom rows (where heat is let in, a flat bright pad) are cut off, so
    the flame starts at the sprite's foot already burning; stacked sprites showed the pads as a row of beads."""
    heat = heat[foot:]
    h = zoom(heat, (size[1] / heat.shape[0], size[0] / heat.shape[1]), order=3)
    h = np.clip(h, 0, None)[::-1]          # y up in the sim, down in the picture
    rgb = ramp(h)
    # Cover rises steeply with heat: the thin cool wisps at the top only tint, the body is solid.
    a = np.clip((h - 0.08) / 0.28, 0, 1)
    a = a * a * (3 - 2 * a)
    # Fade the first rows in so the cut edge never shows as a line.
    a[-6:] *= np.linspace(1.0, 0.0, 6)[:, None]
    return np.dstack([rgb, a])


def atlas(cells, cols):
    ch, cw = cells[0].shape[:2]
    rows = (len(cells) + cols - 1) // cols
    sheet = np.zeros((rows * ch, cols * cw, 4))
    for i, c in enumerate(cells):
        r, k = divmod(i, cols)
        sheet[r * ch:(r + 1) * ch, k * cw:(k + 1) * cw] = c
    return sheet


def save_rgba(arr, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    Image.fromarray((np.clip(arr, 0, 1) * 255 + 0.5).astype("uint8"), "RGBA").save(path)


def preview(cells, name):
    """What it looks like over a dark wall: the contact sheet and a GIF at 30 frames a second."""
    os.makedirs(PREVIEW, exist_ok=True)
    bg = np.array([0.06, 0.05, 0.07])
    shown = [c[..., :3] * c[..., 3:] * 1.0 + bg * (1 - c[..., 3:]) for c in cells]
    shown = [np.clip(s, 0, 1) for s in shown]
    sheet = atlas([np.dstack([s, np.ones(s.shape[:2])]) for s in shown[::4]], 8)
    Image.fromarray((sheet[..., :3] * 255).astype("uint8")).save(os.path.join(PREVIEW, name + "_sheet.png"))
    ims = [Image.fromarray((s * 255).astype("uint8")) for s in shown]
    ims[0].save(os.path.join(PREVIEW, name + ".gif"), save_all=True, append_images=ims[1:], duration=33, loop=0)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("what", choices=["flame"])
    ap.add_argument("--frames", type=int, default=64)
    ap.add_argument("--seed", type=int, default=3)
    ap.add_argument("--preview", action="store_true")
    a = ap.parse_args()
    if a.what == "flame":
        sim = flame(a.frames, a.seed)
        cells = [flame_rgba(heat, (128, 256)) for heat, _ in sim]
        save_rgba(atlas(cells, 8), os.path.join(OUT, "T_Flame_8x8.png"))
        if a.preview:
            preview(cells, "flame")
        print("flame: %d frames, peak heat %.2f" % (len(cells), max(hh.max() for hh, _ in sim)))


if __name__ == "__main__":
    main()
