"""HUD mock-up, "the record of the take" (claude-side, Nov 14). Draws the proposed HUD over two game frames.

  python Handoff/hud/make_mockup.py      -> Handoff/hud/hud_mockup_fight.png, hud_mockup_door.png

Backgrounds are review tiles (640 px wide) blown up to 1920x1080, so the picture is soft; the HUD is drawn at full
size. The numbers here are the spec (SPEC.md repeats them for the driver). Fonts: the game's own (OFL, logged).
"""
import math
import os

from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
FONTS = os.path.join(REPO, "AsCharged", "Content", "Fonts")
LOOK = os.path.join(REPO, "devlog", "look", "review_nov14")
W, H = 1920, 1080

PAPER = (237, 230, 214)      # #EDE6D6, every mark
INK = (12, 11, 12)           # plates and the tag's ink
RED = (200, 50, 42)          # #C8322A, health and the stamp
AMBER = (240, 180, 76)       # #F0B44C, guard and posture
DIM = (90, 86, 80)


def font(name, px):
    return ImageFont.truetype(os.path.join(FONTS, name), px)


CINZEL_B = lambda px: font("Cinzel-Bold.ttf", px)
COURIER = lambda px: font("CourierPrime-Regular.ttf", px)
COURIER_B = lambda px: font("CourierPrime-Bold.ttf", px)
COURIER_I = lambda px: font("CourierPrime-Italic.ttf", px)
LATO = lambda px: font("Lato-Regular.ttf", px)
LATO_B = lambda px: font("Lato-Bold.ttf", px)


def rgba(c, a):
    return c + (int(255 * a),)


def tracked(d, xy, text, f, fill, track=0.0, anchor="l"):
    """Text with letter spacing (track in em). anchor l/m/r on x; y is the top."""
    widths = [d.textlength(ch, font=f) for ch in text]
    total = sum(widths) + track * f.size * (len(text) - 1)
    x = xy[0] - (total / 2 if anchor == "m" else total if anchor == "r" else 0)
    for ch, w in zip(text, widths):
        d.text((x, xy[1]), ch, font=f, fill=fill)
        x += w + track * f.size
    return total


def background(path, box):
    tile = Image.open(path).convert("RGB").crop(box)
    big = tile.resize((W, H), Image.LANCZOS).filter(ImageFilter.UnsharpMask(radius=2, percent=60, threshold=2))
    return big.convert("RGBA")


def shadowed(base, draw_fn, blur=4, alpha=0.75):
    """Draw once into a shadow layer (blurred, dark) and once on top: the broadcast edge."""
    shadow = Image.new("RGBA", base.size, (0, 0, 0, 0))
    draw_fn(ImageDraw.Draw(shadow), (0, 0, 0, int(255 * alpha)))
    shadow = shadow.filter(ImageFilter.GaussianBlur(blur))
    base.alpha_composite(shadow)
    layer = Image.new("RGBA", base.size, (0, 0, 0, 0))
    draw_fn(ImageDraw.Draw(layer), None)
    base.alpha_composite(layer)


def corners(d):
    # Viewfinder marks: the frame is a take being shot.
    m, arm, t = 40, 38, 2
    c = rgba(PAPER, 0.32)
    for x, y, sx, sy in ((m, m, 1, 1), (W - m, m, -1, 1), (m, H - m, 1, -1), (W - m, H - m, -1, -1)):
        for ax, ay in ((arm, t), (t, arm)):
            x1, y1 = x + sx * ax, y + sy * ay
            d.rectangle((min(x, x1), min(y, y1), max(x, x1), max(y, y1)), fill=c)


def slate(d, take, scene, timecode):
    x, y = 64, 58
    d.ellipse((x, y + 5, x + 10, y + 15), fill=rgba(RED, 0.95))
    tracked(d, (x + 20, y), f"TAKE {take:02d}", COURIER_B(20), rgba(PAPER, 0.92), 0.12)
    tracked(d, (x + 20, y + 26), f"{scene}  {timecode}", COURIER(16), rgba(PAPER, 0.62), 0.06)


def foe_card(d, cx, top, name, count, health, posture):
    # count label, name, posture (amber, grows out from the centre), health (red, ticks every tenth)
    tracked(d, (cx, top), count, COURIER_B(14), rgba(PAPER, 0.85), 0.1, "m")
    tracked(d, (cx, top + 20), name, CINZEL_B(24), rgba(PAPER, 0.95), 0.42, "m")
    bw, by = 400, top + 60
    if posture > 0:
        pw = bw * posture
        d.rectangle((cx - pw / 2, by - 8, cx + pw / 2, by - 5), fill=rgba(AMBER, 0.95))
    d.rectangle((cx - bw / 2 - 1, by - 1, cx + bw / 2 + 1, by + 7), fill=rgba(INK, 0.55), outline=rgba(PAPER, 0.35))
    d.rectangle((cx - bw / 2, by, cx - bw / 2 + bw * health, by + 6), fill=rgba(RED, 0.95))
    for k in range(1, 10):
        x = cx - bw / 2 + bw * k / 10
        d.line((x, by, x, by + 6), fill=rgba(INK, 0.6), width=1)


def clyde(d, health, guard, maximum=5):
    x0, base = 64, H - 96
    tracked(d, (x0, base - 64), "CLYDE", CINZEL_B(17), rgba(PAPER, 0.75), 0.38)
    cw, ch, gap = 38, 16, 8
    for k in range(maximum):
        x = x0 + k * (cw + gap)
        box = (x, base - 34, x + cw, base - 34 + ch)
        if k < health:
            d.rounded_rectangle(box, 2, fill=rgba(PAPER, 0.95))
            # sprocket holes: a strip of film
            d.rectangle((x + 4, box[1] + 3, x + 8, box[1] + 6), fill=rgba(INK, 0.5))
            d.rectangle((x + cw - 8, box[1] + 3, x + cw - 4, box[1] + 6), fill=rgba(INK, 0.5))
        else:
            d.rounded_rectangle(box, 2, outline=rgba(RED, 0.75), width=2)
            d.line((box[0] + 3, box[3] - 3, box[2] - 3, box[1] + 3), fill=rgba(RED, 0.75), width=2)
    gw = maximum * cw + (maximum - 1) * gap
    tracked(d, (x0, base - 6), "GUARD", COURIER_B(13), rgba(PAPER, 0.6), 0.2)
    gx = x0 + 70
    d.rectangle((gx, base, gx + gw - 70, base + 4), fill=rgba(INK, 0.55))
    d.rectangle((gx, base, gx + (gw - 70) * guard, base + 4), fill=rgba(AMBER, 0.95))


def pistol(d, rounds, full=6, reload01=None):
    right, base = W - 64, H - 96
    tracked(d, (right, base - 64), "PISTOL", CINZEL_B(17), rgba(PAPER, 0.75), 0.38, "r")
    bw, bh, gap = 11, 34, 7
    shown = math.floor(reload01 * full) if reload01 is not None else rounds
    x_first = right - full * bw - (full - 1) * gap
    for k in range(full):
        x = x_first + k * (bw + gap)
        top, bottom = base - 36, base - 36 + bh
        shape = [(x, bottom), (x, top + 6), (x + bw / 2, top), (x + bw, top + 6), (x + bw, bottom)]
        if k < shown:
            d.polygon(shape, fill=rgba(PAPER, 0.55 if reload01 is not None else 0.95))
            d.line((x, top + 9, x + bw, top + 9), fill=rgba(INK, 0.5), width=1)
        else:
            d.line(shape + [shape[0]], fill=rgba(PAPER, 0.3), width=1)
    if reload01 is not None:
        label = "RELOADING"
        w = tracked(d, (x_first - 22, base - 34), label, COURIER_B(20), rgba(AMBER, 0.95), 0.12, "r")
        d.rectangle((x_first - 22 - w, base - 8, x_first - 22 - w + w * reload01, base - 6), fill=rgba(AMBER, 0.95))
    elif rounds <= 0:
        tracked(d, (x_first - 22, base - 34), "R  RELOAD", COURIER_B(20), rgba(RED, 0.95), 0.12, "r")
    else:
        tracked(d, (x_first - 22, base - 38), f"{rounds}/{full}", COURIER_B(28), rgba(PAPER, 0.92), 0.06, "r")


def subtitle(base, who, words, y=880):
    def draw(d, shade):
        tracked(d, (W / 2, y - 34), who, LATO_B(19), shade or rgba(AMBER, 0.95), 0.28, "m")
        f = LATO_B(42)
        d.text((W / 2, y), words, font=f, fill=shade or rgba(PAPER, 1.0), anchor="mt")
    shadowed(base, draw, blur=5, alpha=0.85)


def record(d, text, y=968):
    # The court's record: the tip, typed.
    label = "THE RECORD"
    f_l, f_t = COURIER_B(14), COURIER_I(22)
    lw = tracked(d, (0, -100), label, f_l, (0, 0, 0, 0), 0.25)
    tw = d.textlength(text, font=f_t)
    x = W / 2 - (lw + 18 + tw) / 2
    tracked(d, (x, y + 5), label, f_l, rgba(RED, 0.9), 0.25)
    d.text((x + lw + 18, y), text, font=f_t, fill=rgba(PAPER, 0.82))


def keys(d, pairs, y=1018):
    f_k, f_v = COURIER_B(14), LATO(18)
    parts = []
    for k, v in pairs:
        kw = max(26, d.textlength(k, font=f_k) + 14)
        parts.append((k, v, kw, d.textlength(v, font=f_v)))
    total = sum(kw + 8 + vw for _, _, kw, vw in parts) + 34 * (len(parts) - 1)
    x = W / 2 - total / 2
    for k, v, kw, vw in parts:
        d.rounded_rectangle((x, y, x + kw, y + 24), 3, outline=rgba(PAPER, 0.55), width=1)
        d.text((x + kw / 2, y + 12), k, font=f_k, fill=rgba(PAPER, 0.75), anchor="mm")
        d.text((x + kw + 8, y + 12), v, font=f_v, fill=rgba(PAPER, 0.6), anchor="lm")
        x += kw + 8 + vw + 34


def evidence_tag(base, anchor, at, verb):
    # A paper exhibit tag on a string from the thing F acts on: "F" in a key, the verb typed in ink.
    layer = Image.new("RGBA", base.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    x, y = at
    f_v = COURIER_B(22)
    tw, th = 46 + 14 + d.textlength(verb, font=f_v) + 22, 48
    body = [(x + 18, y), (x + tw, y), (x + tw, y + th), (x + 18, y + th), (x, y + th / 2)]
    d.line((anchor, (x + 12, y + th / 2)), fill=rgba(PAPER, 0.7), width=2)
    d.ellipse((anchor[0] - 4, anchor[1] - 4, anchor[0] + 4, anchor[1] + 4), fill=rgba(PAPER, 0.9))
    d.polygon(body, fill=rgba(PAPER, 0.96))
    d.ellipse((x + 10, y + th / 2 - 5, x + 20, y + th / 2 + 5), fill=rgba(INK, 0.85))
    d.rounded_rectangle((x + 30, y + 10, x + 30 + 28, y + th - 10), 3, fill=rgba(INK, 0.95))
    d.text((x + 44, y + th / 2), "F", font=COURIER_B(20), fill=rgba(PAPER, 1), anchor="mm")
    d.text((x + 30 + 28 + 14, y + th / 2), verb, font=f_v, fill=rgba(INK, 0.95), anchor="lm")
    shadow = layer.split()[3].filter(ImageFilter.GaussianBlur(6)).point(lambda a: int(a * 0.5))
    dark = Image.new("RGBA", base.size, (0, 0, 0, 255))
    dark.putalpha(shadow)
    base.alpha_composite(dark, (3, 4))
    base.alpha_composite(layer)


def stamp(base, text, centre, angle=-7):
    f = CINZEL_B(52)
    tmp = Image.new("RGBA", (520, 170), (0, 0, 0, 0))
    d = ImageDraw.Draw(tmp)
    tracked(d, (260, 44), text, f, rgba(RED, 0.92), 0.28, "m")
    d.rectangle((40, 30, 480, 140), outline=rgba(RED, 0.92), width=5)
    d.rectangle((52, 42, 468, 128), outline=rgba(RED, 0.6), width=2)
    # worn ink: knock out a speckle
    import random
    rnd = random.Random(7)
    px = tmp.load()
    for _ in range(2600):
        i, j = rnd.randrange(520), rnd.randrange(170)
        r, g, b, a = px[i, j]
        px[i, j] = (r, g, b, int(a * 0.25))
    tmp = tmp.rotate(angle, expand=True, resample=Image.BICUBIC)
    base.alpha_composite(tmp, (int(centre[0] - tmp.width / 2), int(centre[1] - tmp.height / 2)))


def crosshair(d, aiming=True):
    cx, cy = W / 2, H / 2
    a = 0.95 if aiming else 0.7
    gap, ln, th = (6 if aiming else 10), 10, 2
    for x0, y0, x1, y1 in ((cx - gap - ln, cy - th / 2, cx - gap, cy + th / 2), (cx + gap, cy - th / 2, cx + gap + ln, cy + th / 2),
                           (cx - th / 2, cy - gap - ln, cx + th / 2, cy - gap), (cx - th / 2, cy + gap, cx + th / 2, cy + gap + ln)):
        d.rectangle((x0 - 1, y0 - 1, x1 + 1, y1 + 1), fill=(0, 0, 0, int(180 * a)))
        d.rectangle((x0, y0, x1, y1), fill=rgba(PAPER, a))
    d.rectangle((cx - 2, cy - 2, cx + 2, cy + 2), fill=rgba(PAPER, a))


def with_edge(img, over):
    """Every HUD mark gets the same soft dark edge as the subtitles, so it reads on a lit window and in the dark."""
    a = over.split()[3].filter(ImageFilter.GaussianBlur(3)).point(lambda v: min(255, int(v * 1.6)))
    dark = Image.new("RGBA", over.size, (0, 0, 0, 255))
    dark.putalpha(a)
    img.alpha_composite(dark)
    img.alpha_composite(over)


def label(d, text):
    d.rectangle((0, H - 22, W, H), fill=(0, 0, 0, 160))
    d.text((12, H - 19), text, font=LATO(14), fill=(200, 200, 200, 230))


def frame_fight():
    img = background(os.path.join(LOOK, "waveb_ambush.png"), (0, 486 + 110, 640, 486 + 470))
    over = Image.new("RGBA", img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(over)
    corners(d)
    slate(d, 9, "THE BEDROOM", "23:47:12:08")
    foe_card(d, W / 2, 50, "VEE", "COUNT ONE", 0.72, 0.55)
    clyde(d, 4, 0.62)
    pistol(d, 5)
    crosshair(d, aiming=False)
    keys(d, [("LMB", "fire"), ("RMB", "aim"), ("SPACE", "knife"), ("R", "reload")])
    with_edge(img, over)
    evidence_tag(img, (840, 520), (900, 470), "push her off")
    stamp(img, "EXACT", (W / 2 + 330, H * 0.60))
    subtitle(img, "CLYDE", "Vee? Vee, what are you doing?", y=850)
    d2 = ImageDraw.Draw(img)
    record(d2, "Raise the knife as her blow lands.", y=940)
    label(d2, "MOCK-UP, background upscaled from a 640 px review tile. Shown at once: guard wearing, a perfect parry's stamp, F on a thing he can act on.")
    return img.convert("RGB")


def frame_door():
    img = background(os.path.join(LOOK, "waveb_entrance.png"), (1280, 60, 1920, 420))
    over = Image.new("RGBA", img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(over)
    corners(d)
    slate(d, 10, "THE BEDROOM", "23:49:03:21")
    foe_card(d, W / 2 - 270, 50, "VEE", "COUNT ONE", 0.46, 0.0)
    foe_card(d, W / 2 + 270, 50, "AXON", "COUNT TWO", 1.0, 0.0)
    clyde(d, 2, 0.0)
    pistol(d, 0, reload01=0.5)
    crosshair(d, aiming=True)
    keys(d, [("LMB", "fire"), ("RMB", "aim"), ("SPACE", "knife"), ("R", "reload")])
    with_edge(img, over)
    subtitle(img, "AXON", "Vee, get clear of him!", y=850)
    d2 = ImageDraw.Draw(img)
    record(d2, "He turns every shot away but one, to the legs.", y=940)
    label(d2, "MOCK-UP, background upscaled from a 640 px review tile. Two opponents side by side, the pistol reloading (3 of 6 back), two marks of health lost.")
    return img.convert("RGB")


if __name__ == "__main__":
    frame_fight().save(os.path.join(HERE, "hud_mockup_fight.png"))
    frame_door().save(os.path.join(HERE, "hud_mockup_door.png"))
    print("written")
