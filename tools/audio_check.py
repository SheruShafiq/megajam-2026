"""See a sound: waveform, spectrogram and the numbers that say whether it is usable.

Tool script prepared before the jam (Official Rules 7h). It holds no game content.
For an agent that cannot hear: every generated sound gets looked at before it goes into the game.

  python tools/audio_check.py gavel.wav                      one PNG + one summary line
  python tools/audio_check.py a.wav b.mp3 c.ogg --sheet      also one sheet with all of them stacked
  python tools/audio_check.py sounds/*.wav --out some/dir    where the PNGs go
  python tools/audio_check.py a.wav --json                   the numbers as JSON lines instead of text

Per file it reports:
  duration, sample rate, channels
  peak: sample peak in dBFS, and true peak (ffmpeg ebur128, catches peaks between samples)
  loudness: integrated LUFS and loudness range (ffmpeg ebur128; under about 0.4 s it cannot measure)
  loudest transient: the time of the sharpest rise in level (the hit), and the time of the peak
  silence: how long the file is silent at the start and at the end
  clipping: samples stuck at full scale, and whether the first/last sample is far from zero (a click)
  flags: plain warnings (TOO QUIET, CLIPPED, LATE START, LONG TAIL, CLICK AT START/END, DC OFFSET, SILENT)

Needs ffmpeg and ffprobe on PATH, numpy and PIL. PNGs go to generated/audio_check/ unless --out is given.
"""
import argparse
import glob
import json
import math
import os
import re
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SILENCE_DB = -60.0      # below this the file counts as silent
CLIP_LEVEL = 0.999      # at or above this a sample counts as full scale
W, PAD = 1400, 16       # panel width, margin
WAVE_H, SPEC_H, HEAD_H, AXIS_H = 190, 260, 92, 22
BG, FG, DIM, WARN, OK = (16, 18, 22), (225, 228, 232), (120, 128, 138), (255, 96, 80), (110, 210, 130)
WAVE, GRID = (90, 190, 255), (44, 50, 58)


def die(msg):
    print(msg, file=sys.stderr)
    sys.exit(1)


def font(size, bold=False):
    for name in (("consolab.ttf", "DejaVuSansMono-Bold.ttf") if bold else ("consola.ttf", "DejaVuSansMono.ttf")):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def run(cmd):
    return subprocess.run(cmd, capture_output=True)


def probe(path):
    p = run(["ffprobe", "-v", "error", "-select_streams", "a:0", "-show_entries",
             "stream=sample_rate,channels,codec_name", "-of", "json", path])
    if p.returncode != 0:
        return None
    streams = json.loads(p.stdout or b"{}").get("streams") or []
    return streams[0] if streams else None


def decode(path, channels):
    """All samples as float32, shape (n, channels), at the file's own sample rate."""
    p = run(["ffmpeg", "-v", "error", "-i", path, "-map", "a:0", "-f", "f32le", "-acodec", "pcm_f32le", "-"])
    if p.returncode != 0:
        return None
    x = np.frombuffer(p.stdout, dtype="<f4")
    return x[: len(x) // channels * channels].reshape(-1, channels)


def ebur128(path):
    """(integrated LUFS, loudness range LU, true peak dBFS); None where ffmpeg cannot say."""
    p = run(["ffmpeg", "-nostats", "-hide_banner", "-i", path, "-map", "a:0", "-af", "ebur128=peak=true", "-f", "null", "-"])
    tail = p.stderr.decode(errors="replace").split("Summary:")[-1]

    def grab(pattern):
        m = re.search(pattern, tail)
        if not m:
            return None
        try:
            v = float(m.group(1))
        except ValueError:
            return None
        return v if math.isfinite(v) else None

    lufs = grab(r"I:\s+(-?[\d.]+|-?inf|nan) LUFS")
    if lufs is not None and lufs <= -69.9:   # ffmpeg prints -70.0 when it measured nothing
        lufs = None
    return lufs, grab(r"LRA:\s+(-?[\d.]+) LU"), grab(r"Peak:\s+(-?[\d.]+|-?inf) dBFS")


def db(v):
    return 20.0 * math.log10(v) if v > 0 else -math.inf


def fmt_db(v, unit="dBFS"):
    if v is None:
        return "n/a"
    return ("-inf " if v == -math.inf else "%.1f " % v) + unit


def envelope(mono, sr, win_ms=10.0, hop_ms=2.0):
    """RMS level in dB over short windows. Returns (times of window centres, dB)."""
    win, hop = max(1, int(sr * win_ms / 1000)), max(1, int(sr * hop_ms / 1000))
    if len(mono) < win:
        return np.array([0.0]), np.array([db(float(np.sqrt(np.mean(mono ** 2))) if len(mono) else 0.0)])
    c = np.concatenate(([0.0], np.cumsum(mono.astype(np.float64) ** 2)))
    starts = np.arange(0, len(mono) - win + 1, hop)
    rms = np.sqrt((c[starts + win] - c[starts]) / win)
    return (starts + win / 2) / sr, 20 * np.log10(np.maximum(rms, 1e-7))


def analyse(path):
    info = probe(path)
    if not info:
        return {"file": path, "error": "not an audio file ffmpeg can read"}
    sr, ch = int(info["sample_rate"]), int(info["channels"])
    x = decode(path, ch)
    if x is None or len(x) == 0:
        return {"file": path, "error": "no samples decoded"}
    mono = x.mean(axis=1)
    n = len(mono)
    dur = n / sr
    absx = np.abs(x).max(axis=1)          # loudest channel per sample
    peak = float(absx.max())
    peak_i = int(absx.argmax())
    lufs, lra, true_peak = ebur128(path)

    # Silence at the ends: first and last sample above the threshold.
    loud = np.nonzero(absx > 10 ** (SILENCE_DB / 20))[0]
    silent = len(loud) == 0
    lead = 0.0 if silent else loud[0] / sr
    tail = 0.0 if silent else (n - 1 - loud[-1]) / sr

    # Loudest transient: the sharpest rise of the short-time level, counted only where it ends up loud.
    t_env, e = envelope(mono, sr)
    floor = max(SILENCE_DB, e.max() - 40)
    lag = 5                                # 5 hops of 2 ms: a 10 ms rise
    if len(e) > lag:
        rise = np.maximum(e[lag:], floor) - np.maximum(e[:-lag], floor)
        k = int(rise.argmax())
        trans_t, trans_rise = float(t_env[k + lag] - 0.005), float(rise[k])
        # A sound that starts at full level in sample 0 has no rise to find: its hit is the start.
        if max(e[0], floor) - floor > trans_rise:
            trans_t, trans_rise = 0.0, float(max(e[0], floor) - floor)
    else:
        trans_t, trans_rise = peak_i / sr, 0.0

    # Clipping: runs of three or more samples in a row at full scale, on any channel.
    at_full = absx >= CLIP_LEVEL
    clipped = int(at_full.sum())
    runs = 0
    if clipped:
        edges = np.diff(np.concatenate(([0], at_full.astype(np.int8), [0])))
        lengths = np.nonzero(edges == -1)[0] - np.nonzero(edges == 1)[0]
        runs = int((lengths >= 3).sum())
    clip_times = (np.nonzero(at_full)[0] / sr) if clipped else np.array([])
    first, last = float(absx[0]), float(absx[-1])
    dc = float(abs(mono.mean()))
    # Crest factor: peak over RMS of the sounding part. A sine is 3 dB, a square wave 0 dB. A lossy
    # codec or a volume change hides clipping from the full-scale test, but not from this one.
    body = x[loud[0]:loud[-1] + 1] if not silent else x
    rms = float(np.sqrt(np.mean(body.astype(np.float64) ** 2)))
    crest = db(peak / rms) if rms > 0 and peak > 0 else None

    flags = []
    if silent:
        flags.append("SILENT")
    else:
        if runs:
            flags.append("CLIPPED (%d runs)" % runs)
        elif true_peak is not None and true_peak > 0.0:
            flags.append("TRUE PEAK OVER 0 dB")
        if not runs and crest is not None and crest < 2.0:
            flags.append("FLAT TOPS (crest %.1f dB: clipped before export, or a square wave)" % crest)
        if peak < 10 ** (-12 / 20):
            flags.append("TOO QUIET (peak %.0f dB)" % db(peak))
        if lead > 0.05:
            flags.append("LATE START (%d ms silence)" % round(lead * 1000))
        if tail > 0.5:
            flags.append("LONG TAIL (%d ms silence)" % round(tail * 1000))
        if first > 10 ** (-30 / 20):
            flags.append("CLICK AT START")
        if last > 10 ** (-30 / 20):
            flags.append("CLICK AT END")
        if dc > 0.01:
            flags.append("DC OFFSET")
    return {
        "file": path, "name": os.path.basename(path), "codec": info.get("codec_name"), "sample_rate": sr,
        "channels": ch, "duration_s": round(dur, 3), "peak_dbfs": round(db(peak), 2) if peak else None,
        "peak_time_s": round(peak_i / sr, 3), "true_peak_dbfs": true_peak, "lufs": lufs, "lra_lu": lra,
        "transient_time_s": round(trans_t, 3), "transient_rise_db": round(trans_rise, 1),
        "lead_silence_ms": round(lead * 1000), "tail_silence_ms": round(tail * 1000),
        "clipped_samples": clipped, "clip_runs": runs, "crest_db": round(crest, 1) if crest is not None else None,
        "first_sample_dbfs": round(db(first), 1) if first else None,
        "last_sample_dbfs": round(db(last), 1) if last else None, "flags": flags,
        "_mono": mono, "_absx": absx, "_clip_times": clip_times, "_env": (t_env, e),
    }


def summary(r):
    if "error" in r:
        return "%s: ERROR %s" % (os.path.basename(r["file"]), r["error"])
    return ("%s: %.2f s, %d Hz, %d ch | peak %s at %.3f s (true peak %s, crest %s) | %s, range %s | loudest transient at %.3f s "
            "(+%.0f dB) | silence start %d ms, end %d ms | clipping: %s | %s" % (
                r["name"], r["duration_s"], r["sample_rate"], r["channels"], fmt_db(r["peak_dbfs"]), r["peak_time_s"],
                fmt_db(r["true_peak_dbfs"]), fmt_db(r["crest_db"], "dB"),
                fmt_db(r["lufs"], "LUFS") if r["lufs"] is not None else "LUFS n/a (too short or silent)",
                fmt_db(r["lra_lu"], "LU"), r["transient_time_s"], r["transient_rise_db"], r["lead_silence_ms"],
                r["tail_silence_ms"], "%d samples in %d runs" % (r["clipped_samples"], r["clip_runs"]) if r["clipped_samples"] else "none",
                "FLAGS: " + ", ".join(r["flags"]) if r["flags"] else "ok"))


# Dark-to-bright colour ramp for the spectrogram (quiet = black, loud = yellow-white).
RAMP = np.array([[0, 0, 4], [40, 11, 84], [101, 21, 110], [159, 42, 99], [212, 72, 66], [245, 125, 21],
                 [250, 193, 39], [252, 255, 164]], dtype=np.float64)


def colour(v):
    """v in 0..1 (array) -> RGB uint8."""
    p = np.clip(v, 0, 1) * (len(RAMP) - 1)
    i = np.minimum(p.astype(int), len(RAMP) - 2)
    f = (p - i)[..., None]
    return (RAMP[i] * (1 - f) + RAMP[i + 1] * f).astype(np.uint8)


def spectrogram(mono, sr, width, height, f_lo=40.0):
    """Log-frequency spectrogram image (height x width x 3), 80 dB range below the loudest bin."""
    n_fft = 2048
    win = np.hanning(n_fft)
    centres = np.linspace(0, max(len(mono) - 1, 0), width).astype(int)
    padded = np.concatenate((np.zeros(n_fft // 2), mono, np.zeros(n_fft // 2)))
    frames = np.stack([padded[c:c + n_fft] for c in centres]) * win
    mag = np.abs(np.fft.rfft(frames, axis=1)) / (n_fft / 4)
    f_hi = sr / 2
    rows = f_lo * (f_hi / f_lo) ** (np.arange(height)[::-1] / max(height - 1, 1))   # top row = highest
    bins = np.clip(rows / f_hi * (n_fft // 2), 0, n_fft // 2)
    lo = np.floor(bins).astype(int)
    hi = np.minimum(lo + 1, n_fft // 2)
    frac = bins - lo
    spec = mag[:, lo] * (1 - frac) + mag[:, hi] * frac                               # (width, height)
    d = 20 * np.log10(np.maximum(spec, 1e-9))
    top = max(float(d.max()), -80.0)
    return colour((d.T - (top - 80)) / 80), f_lo, f_hi


def nice_step(span, target=8):
    raw = span / target if span > 0 else 1
    mag = 10 ** math.floor(math.log10(raw))
    return next(m * mag for m in (1, 2, 5, 10) if m * mag >= raw)


def panel(r):
    """One file as an image: header numbers, waveform, spectrogram, shared time axis."""
    h = HEAD_H + WAVE_H + SPEC_H + AXIS_H + PAD * 3
    img = Image.new("RGB", (W, h), BG)
    d = ImageDraw.Draw(img)
    f_big, f_txt, f_small = font(20, True), font(15), font(12)
    x0, x1 = PAD + 44, W - PAD
    pw = x1 - x0
    if "error" in r:
        d.text((PAD, PAD), os.path.basename(r["file"]), font=f_big, fill=FG)
        d.text((PAD, PAD + 30), "ERROR: " + r["error"], font=f_txt, fill=WARN)
        return img.crop((0, 0, W, 80))
    dur = r["duration_s"]
    d.text((PAD, PAD - 4), r["name"], font=f_big, fill=FG)
    d.text((PAD, PAD + 24), "%.3f s   %d Hz   %d ch   %s" % (dur, r["sample_rate"], r["channels"], r["codec"]), font=f_txt, fill=DIM)
    d.text((PAD, PAD + 44), "peak %s (true %s, crest %s)   loudness %s   range %s" % (
        fmt_db(r["peak_dbfs"]), fmt_db(r["true_peak_dbfs"]), fmt_db(r["crest_db"], "dB"), fmt_db(r["lufs"], "LUFS") if r["lufs"] is not None else "n/a (too short)",
        fmt_db(r["lra_lu"], "LU")), font=f_txt, fill=FG)
    d.text((PAD, PAD + 64), "transient %.3f s   silence start %d ms / end %d ms   clipping %s" % (
        r["transient_time_s"], r["lead_silence_ms"], r["tail_silence_ms"],
        "%d samples" % r["clipped_samples"] if r["clipped_samples"] else "none"), font=f_txt, fill=FG)
    flag_text = "  ".join(r["flags"]) if r["flags"] else "OK"
    tw = d.textlength(flag_text, font=f_big)
    d.text((W - PAD - tw, PAD - 4), flag_text, font=f_big, fill=WARN if r["flags"] else OK)

    mono, absx = r["_mono"], r["_absx"]
    n = len(mono)
    xs = lambda t: x0 + (t / dur * pw if dur > 0 else 0)

    # Waveform: min and max of each pixel column, on a linear scale of -1..+1.
    wy0 = HEAD_H + PAD
    mid, half = wy0 + WAVE_H / 2, WAVE_H / 2 - 2
    d.rectangle((x0, wy0, x1, wy0 + WAVE_H), outline=GRID)
    for lvl, label in ((1.0, "0 dB"), (0.5, "-6"), (0.0, ""), (-0.5, ""), (-1.0, "")):
        y = mid - lvl * half
        d.line((x0, y, x1, y), fill=GRID)
        if label:
            d.text((PAD, y - 6), label, font=f_small, fill=DIM)
    edges = np.linspace(0, n, pw + 1).astype(int)
    for i in range(pw):
        a, b = edges[i], max(edges[i + 1], edges[i] + 1)
        seg = mono[a:b]
        if len(seg):
            d.line((x0 + i, mid - float(seg.max()) * half, x0 + i, mid - float(seg.min()) * half), fill=WAVE)
    # Silence at the ends, shaded; clipped samples, marked red along the top.
    if r["lead_silence_ms"] > 0:
        d.rectangle((x0, wy0 + 1, xs(r["lead_silence_ms"] / 1000), wy0 + WAVE_H - 1), outline=DIM)
    if r["tail_silence_ms"] > 0:
        d.rectangle((xs(dur - r["tail_silence_ms"] / 1000), wy0 + 1, x1, wy0 + WAVE_H - 1), outline=DIM)
    for t in r["_clip_times"][:: max(1, len(r["_clip_times"]) // 2000)]:
        d.line((xs(t), wy0, xs(t), wy0 + 8), fill=WARN)

    # Spectrogram, log frequency.
    sy0 = wy0 + WAVE_H + PAD
    spec, f_lo, f_hi = spectrogram(mono, r["sample_rate"], pw, SPEC_H)
    img.paste(Image.fromarray(spec, "RGB"), (x0, sy0))
    for f in (100, 1000, 10000):
        if f_lo < f < f_hi:
            y = sy0 + (1 - math.log(f / f_lo) / math.log(f_hi / f_lo)) * (SPEC_H - 1)
            d.line((x0 - 4, y, x0, y), fill=DIM)
            d.text((PAD, y - 6), "%dk" % (f // 1000) if f >= 1000 else str(f), font=f_small, fill=DIM)
    d.text((PAD, sy0 - 2), "Hz", font=f_small, fill=DIM)

    # The loudest transient (white) and the peak (red tick), through both plots.
    tx = xs(r["transient_time_s"])
    d.line((tx, wy0, tx, sy0 + SPEC_H), fill=(255, 255, 255))
    d.text((min(tx + 4, x1 - 70), wy0 + 2), "transient", font=f_small, fill=(255, 255, 255))
    px = xs(r["peak_time_s"])
    d.line((px, wy0 + WAVE_H - 10, px, wy0 + WAVE_H), fill=WARN)

    # Time axis.
    ay = sy0 + SPEC_H + 3
    step = nice_step(dur)
    t = 0.0
    while t <= dur + 1e-9:
        d.line((xs(t), ay, xs(t), ay + 4), fill=DIM)
        d.text((xs(t) - 10, ay + 6), ("%.2f" if step < 1 else "%.0f") % t, font=f_small, fill=DIM)
        t += step
    d.text((PAD, ay + 6), "sec", font=f_small, fill=DIM)
    return img


def main():
    ap = argparse.ArgumentParser(description="Picture and numbers for audio files (waveform, spectrogram, loudness).")
    ap.add_argument("files", nargs="+", help="wav/mp3/ogg/flac files; wildcards are expanded")
    ap.add_argument("--out", default=os.path.join(REPO, "generated", "audio_check"), help="folder for the PNGs")
    ap.add_argument("--sheet", action="store_true", help="also write one sheet with every file stacked")
    ap.add_argument("--sheet-only", action="store_true", help="write only the sheet")
    ap.add_argument("--json", action="store_true", help="print the numbers as JSON lines")
    a = ap.parse_args()
    for tool in ("ffmpeg", "ffprobe"):
        if run([tool, "-version"]).returncode != 0:
            die("%s not found on PATH" % tool)
    paths = []
    for f in a.files:
        hits = sorted(glob.glob(f)) if any(c in f for c in "*?[") else [f]
        paths += hits or [f]
    os.makedirs(a.out, exist_ok=True)
    panels, bad = [], 0
    for path in paths:
        r = analyse(path) if os.path.isfile(path) else {"file": path, "error": "file not found"}
        img = panel(r)
        panels.append(img)
        png = None
        if not a.sheet_only:
            png = os.path.join(a.out, os.path.basename(path) + ".check.png")
            img.save(png)
        if "error" in r or r["flags"]:
            bad += 1
        if a.json:
            print(json.dumps({k: v for k, v in r.items() if not k.startswith("_")} | {"png": png}, ensure_ascii=False))
        else:
            print(summary(r))
            if png:
                print("  picture: " + png)
    if (a.sheet or a.sheet_only) and panels:
        sheet = Image.new("RGB", (W, sum(p.height for p in panels)), BG)
        y = 0
        for p in panels:
            sheet.paste(p, (0, y))
            y += p.height
        path = os.path.join(a.out, "sheet.png")
        sheet.save(path)
        print("sheet: " + path)
    sys.exit(2 if bad else 0)   # 2 = at least one file has a flag or could not be read


if __name__ == "__main__":
    main()
