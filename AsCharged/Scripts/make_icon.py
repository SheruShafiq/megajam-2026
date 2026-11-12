"""Draw the game's icon and its start-up picture. No editor needed.

    python AsCharged/Scripts/make_icon.py

Writes
  AsCharged/Build/Windows/Application.ico   the icon of the packaged .exe (a gavel and the red rule of the title cards)
  AsCharged/Content/Splash/Splash.bmp       shown while the game starts (the title card, as in the game)
  devlog/img/icon-preview.png               both, for a person to look at

The lettering is Cinzel (SIL Open Font License, in AsCharged/Content/Fonts), the face of the game's title card. Drawn by script during the jam (2026-11-12); nothing is downloaded.
"""
import os

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FONTS = r"C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts"
INK = (9, 9, 11)
PAPER = (237, 232, 219)
RED = (217, 51, 41)


def gavel(size):
    """A gavel caught on its way down, paper on black, with the title cards' red rule under it."""
    big = size * 4
    tile = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw = ImageDraw.Draw(tile)
    draw.rounded_rectangle([0, 0, big - 1, big - 1], radius=int(big * 0.17), fill=INK + (255,))

    layer = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    pen = ImageDraw.Draw(layer)
    cx, cy = big * 0.50, big * 0.50
    handle_len, handle_thick = big * 0.58, big * 0.062
    head_long, head_thick = big * 0.36, big * 0.19
    # The handle lies along x; the head sits across its right end.
    pen.rounded_rectangle([cx - handle_len * 0.52, cy - handle_thick / 2, cx + handle_len * 0.40, cy + handle_thick / 2],
                          radius=int(handle_thick / 2), fill=PAPER + (255,))
    hx = cx + handle_len * 0.40
    pen.rounded_rectangle([hx - head_thick / 2, cy - head_long / 2, hx + head_thick / 2, cy + head_long / 2],
                          radius=int(big * 0.018), fill=PAPER + (255,))
    band = big * 0.022
    for at in (-0.36, 0.36):
        y = cy + head_long * at
        pen.rectangle([hx - head_thick / 2, y - band / 2, hx + head_thick / 2, y + band / 2], fill=INK + (255,))
    layer = layer.rotate(38, resample=Image.BICUBIC, center=(cx, cy))
    # Lift it a little so the rule has room underneath.
    lifted = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    lifted.paste(layer, (int(-big * 0.02), int(-big * 0.075)), layer)
    tile = Image.alpha_composite(tile, lifted)

    draw = ImageDraw.Draw(tile)
    rule_w, rule_t = big * 0.30, big * 0.035
    ry = big * 0.80
    draw.rectangle([big / 2 - rule_w / 2, ry, big / 2 + rule_w / 2, ry + rule_t], fill=RED + (255,))
    return tile.resize((size, size), Image.LANCZOS)


def tracked(draw, text, font, centre_x, top, tracking, fill):
    """Capitals set wide, letter by letter, the way the game's title is."""
    widths = [draw.textlength(ch, font=font) for ch in text]
    total = sum(widths) + tracking * (len(text) - 1)
    x = centre_x - total / 2
    for ch, width in zip(text, widths):
        draw.text((x, top), ch, font=font, fill=fill)
        x += width + tracking


def splash(width=720, height=370):
    scale = 3
    image = Image.new("RGB", (width * scale, height * scale), (0, 0, 0))
    draw = ImageDraw.Draw(image)
    size = 58 * scale
    font = ImageFont.truetype(os.path.join(ROOT, "AsCharged", "Content", "Fonts", "Cinzel-Regular.ttf"), size)
    tracked(draw, "AS CHARGED", font, width * scale / 2, height * scale * 0.36, size * 0.30, PAPER)
    rule_w, rule_t = 40 * scale, 2 * scale
    y = height * scale * 0.62
    draw.rectangle([width * scale / 2 - rule_w / 2, y, width * scale / 2 + rule_w / 2, y + rule_t], fill=RED)
    return image.resize((width, height), Image.LANCZOS)


def main():
    icon_path = os.path.join(ROOT, "AsCharged", "Build", "Windows", "Application.ico")
    splash_path = os.path.join(ROOT, "AsCharged", "Content", "Splash", "Splash.bmp")
    preview_path = os.path.join(ROOT, "devlog", "img", "icon-preview.png")
    for path in (icon_path, splash_path, preview_path):
        os.makedirs(os.path.dirname(path), exist_ok=True)

    sizes = [256, 128, 64, 48, 32, 24, 16]
    master = gavel(256)
    master.save(icon_path, format="ICO", sizes=[(s, s) for s in sizes])
    card = splash()
    card.save(splash_path, format="BMP")

    # One sheet to judge them on: the icon large, at the sizes Windows shows it, and the start-up picture.
    sheet = Image.new("RGB", (1120, 420), (60, 62, 66))
    sheet.paste(master, (24, 24), master)
    x = 300
    for s in (64, 48, 32, 24, 16):
        small = gavel(s)
        sheet.paste(small, (x, 24 + (64 - s)), small)
        x += s + 18
    light = Image.new("RGB", (240, 100), (236, 236, 236))
    for index, s in enumerate((48, 32, 16)):
        small = gavel(s)
        light.paste(small, (16 + index * 70, 26 + (48 - s) // 2), small)
    sheet.paste(light, (300, 130))
    sheet.paste(card.resize((504, 259), Image.LANCZOS), (592, 24))
    sheet.save(preview_path)
    print("wrote", icon_path, splash_path, preview_path)


if __name__ == "__main__":
    main()
