"""Contact sheet: tile frames into one picture, so a move can be judged at a glance.

Tool script prepared before the jam (Official Rules 7h). It holds no game content.

  python tools/sheet.py --out sheet.png [--cols 6] [--cell 320] [--labels "a,b,c"] frame1.png frame2.png ...

Frames keep their aspect ratio; each is scaled to --cell pixels wide. Labels (comma-separated, or
the file names when omitted) are drawn in the corner of each cell.
"""
import argparse
import os

from PIL import Image, ImageDraw


def build(paths, out, cols=6, cell=320, labels=None, crop=None):
    frames = [Image.open(p).convert("RGB") for p in paths]
    if crop:  # left, top, right, bottom as fractions of the frame
        frames = [f.crop((int(f.width * crop[0]), int(f.height * crop[1]), int(f.width * crop[2]), int(f.height * crop[3])))
                  for f in frames]
    height = max(1, round(cell * frames[0].height / frames[0].width))
    rows = (len(frames) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * cell, rows * height), (18, 18, 20))
    draw = ImageDraw.Draw(sheet)
    for i, frame in enumerate(frames):
        x, y = (i % cols) * cell, (i // cols) * height
        sheet.paste(frame.resize((cell, height), Image.LANCZOS), (x, y))
        label = labels[i] if labels and i < len(labels) else os.path.splitext(os.path.basename(paths[i]))[0]
        draw.rectangle((x, y, x + 8 + 7 * len(label), y + 16), fill=(0, 0, 0))
        draw.text((x + 4, y + 2), label, fill=(255, 255, 255))
    sheet.save(out)
    return out


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("frames", nargs="+")
    parser.add_argument("--out", required=True)
    parser.add_argument("--cols", type=int, default=6)
    parser.add_argument("--cell", type=int, default=320)
    parser.add_argument("--labels")
    parser.add_argument("--crop", help="left,top,right,bottom as fractions, e.g. 0.25,0.1,0.75,0.9")
    opts = parser.parse_args()
    print(build(opts.frames, opts.out, opts.cols, opts.cell, opts.labels.split(",") if opts.labels else None,
                [float(v) for v in opts.crop.split(",")] if opts.crop else None))
