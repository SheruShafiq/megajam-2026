"""The interface's own pictures and one more sound, made here: rubber stamps and a typewriter key. No generation.

    python AsCharged/Scripts/make_ui_art.py          (writes SourceArt/ui/*.png and SourceAudio/ui_key.wav)
    python tools/uemcp.py py AsCharged/Scripts/import_ui_art.py     (textures into /Game/Look/UI)
    python tools/uemcp.py py AsCharged/Scripts/import_audio.py

A stamp is its words in the typewriter's bold face inside a double frame, worn the way a rubber stamp prints:
uneven ink, missing specks, a little heavier on one side. White on clear, so the game inks it any colour.
"""
import os
import wave

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FONT = os.path.join(ROOT, "AsCharged", "Content", "Fonts", "CourierPrime-Bold.ttf")
ART = os.path.join(ROOT, "AsCharged", "SourceArt", "ui")
AUDIO = os.path.join(ROOT, "AsCharged", "SourceAudio")
RATE = 48000


def stamp(name, words, seed):
    rng = np.random.default_rng(seed)
    width, height = 1024, 384
    mask = Image.new("L", (width, height), 0)
    pen = ImageDraw.Draw(mask)
    pen.rounded_rectangle((18, 18, width - 18, height - 18), radius=34, outline=255, width=16)
    pen.rounded_rectangle((48, 48, width - 48, height - 48), radius=20, outline=255, width=5)
    size = 190
    while True:
        font = ImageFont.truetype(FONT, size)
        left, top, right, bottom = pen.textbbox((0, 0), words, font=font)
        if right - left < width - 150 or size < 60:
            break
        size -= 6
    pen.text(((width - (right - left)) / 2 - left, (height - (bottom - top)) / 2 - top), words, fill=255, font=font)
    ink = np.asarray(mask.filter(ImageFilter.GaussianBlur(1.2)), dtype=np.float32) / 255.0
    # Wear: broad unevenness (the pad was drier on one side), and specks where the rubber did not meet the paper.
    broad = np.asarray(Image.fromarray((rng.random((12, 32)) * 255).astype(np.uint8)).resize((width, height), Image.BICUBIC), dtype=np.float32) / 255.0
    fine = np.asarray(Image.fromarray((rng.random((height // 3, width // 3)) * 255).astype(np.uint8)).resize((width, height), Image.BILINEAR), dtype=np.float32) / 255.0
    ink *= np.clip(0.55 + 0.75 * broad, 0.0, 1.0)
    ink *= (fine > 0.16).astype(np.float32) * 0.85 + 0.15
    ink *= np.linspace(1.0, 0.82, width)[None, :]
    rgba = np.zeros((height, width, 4), dtype=np.uint8)
    rgba[..., :3] = 255
    rgba[..., 3] = (np.clip(ink, 0, 1) * 255).astype(np.uint8)
    os.makedirs(ART, exist_ok=True)
    Image.fromarray(rgba, "RGBA").save(os.path.join(ART, name + ".png"))
    print("wrote", name)


def key_sound():
    rng = np.random.default_rng(7)
    n = int(RATE * 0.07)
    t = np.arange(n) / RATE
    # A typewriter's type bar on paper: a hard tick and the small ring of the machine behind it.
    tick = rng.standard_normal(n) * np.exp(-t / 0.0035)
    ring = 0.35 * np.sin(2 * np.pi * 2350.0 * t) * np.exp(-t / 0.018) + 0.2 * np.sin(2 * np.pi * 410.0 * t) * np.exp(-t / 0.02)
    mono = tick + ring
    mono = mono / np.max(np.abs(mono)) * 10 ** (-9.0 / 20.0)
    with wave.open(os.path.join(AUDIO, "ui_key.wav"), "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(RATE)
        handle.writeframes((mono * 32767).astype("<i2").tobytes())
    print("wrote ui_key")


if __name__ == "__main__":
    stamp("T_Stamp_Ordered", "SO ORDERED", 11)
    stamp("T_Stamp_Adjourned", "ADJOURNED", 12)
    stamp("T_Stamp_Proceed", "PROCEED", 13)
    key_sound()
