"""S4, the street's call (claude-sound, Nov 15): the ten lines of street_call.md, voiced the way gen_voices.py voices every
line (ElevenLabs speech v4 through fal, $0.08 per 1000 characters, one attempt each), then the handler's lines put
through a telephone (300-3400 Hz band, a little grit and compression), locally and free.

    python Handoff/sound/lane/make_street_call.py [--dry-run]

Raw takes: Handoff/sound/lane/raw/<name>/; WAVs: Handoff/sound/lane/wav/<name>.wav, mono 48 kHz 16-bit, peak -1 dBFS,
trimmed, as gen_voices.convert() makes them (the bank lifts vo_ lines itself). Only run after his yes on the lines.
Written during the jam (2026-11-15).
"""
import argparse
import glob
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
from make_lane_sounds import peak_of, length_of  # noqa: E402
sys.path.insert(0, os.path.join(REPO, "AsCharged", "Scripts"))
import gen_sounds as gs  # noqa: E402  (master(): speech to -19 LUFS, no peak over -1 dBFS, as every line in the game)

VOICE = "elevenlabs/tts/eleven-v4"
CLYDE = "Brian"     # his voice since "As charged" (gen_voices.py)
HANDLER = "Daniel"  # a stock voice no one else in the game uses: steady, measured, an office voice
CLYDE_STAB = 0.15   # gen_voices.py's DIRECTED, the family's lines
HANDLER_STAB = 0.45

LINES = {
    "vo_s_offbus": (HANDLER, "[even, unhurried, a man at a desk on the phone] You're off the bus. Good. You've read it."),
    "vo_s_read": (CLYDE, "[flat, tired, walking, on the phone] I read it."),
    "vo_s_close": (HANDLER, "[reasonable, almost warm] Then you know why it's you. Nobody else gets that close."),
    "vo_s_someone": (CLYDE, "[low, walking, on the phone] Find someone else."),
    "vo_s_morning": (HANDLER, "[patient, a little colder] There is no one else. There's you, and there's tomorrow morning."),
    "vo_s_wont": (CLYDE, "[a breath first, then quiet, final, a man who has decided] I won't do it. No matter what."),
    "vo_s_open": (HANDLER, "[a pause, then mild, the threat underneath] \"No matter what\" is a big thing to say on an open street, Clyde."),
    "vo_s_twice": (CLYDE, "[colder, quiet] Then don't make me say it twice."),
    "vo_s_wife": (HANDLER, "[kind, which is worse] Go home. Eat something. Kiss your wife. We'll talk when you've slept on it."),
    "vo_s_wont2": (CLYDE, "[flat, final] We won't."),
}

# The model said four lines twice (whisper, word times in seconds): each is cut at the quietest 30 ms inside the gap
# between the repeats (a 15 ms fade there), as the argument's lines were on Nov 14. name: list of (keep_from, keep_to)
# where each bound is either a time or a gap (a, b) whose quietest point is used.
CUTS = {
    "vo_s_read": [(0.0, (0.96, 1.50))],
    "vo_s_someone": [(0.0, (0.98, 1.52))],
    "vo_s_wont": [(0.0, (2.18, 2.68))],
    "vo_s_wife": [(0.0, (0.72, 1.14)), ((1.96, 2.38), None)],   # the second "Go home." dropped
}


def quietest(x, sr, gap):
    a, b = int(gap[0] * sr), int(gap[1] * sr)
    w = int(0.03 * sr)
    e = [float((x[i:i + w] ** 2).sum()) for i in range(a, max(a + 1, b - w), int(0.005 * sr))]
    return a + e.index(min(e)) * int(0.005 * sr) + w // 2


def cut(wav, spans):
    import numpy as np
    import soundfile as sf
    x, sr = sf.read(wav)
    fade = int(0.015 * sr)
    parts = []
    for start, end in spans:
        i = quietest(x, sr, start) if isinstance(start, tuple) else int(start * sr)
        j = len(x) if end is None else (quietest(x, sr, end) if isinstance(end, tuple) else int(end * sr))
        seg = x[i:j].copy()
        if i > 0:
            seg[:fade] *= np.linspace(0, 1, fade)
        if j < len(x):
            seg[-fade:] *= np.linspace(1, 0, fade)
        parts.append(seg)
    sf.write(wav, np.concatenate(parts), sr, subtype="PCM_16")


PHONE = "acompressor=threshold=-24dB:ratio=4:attack=5:release=80,asoftclip=type=tanh,highpass=f=300,highpass=f=300,lowpass=f=3400,lowpass=f=3400,lowpass=f=3400"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--only")
    opts = parser.parse_args()
    names = opts.only.split(",") if opts.only else list(LINES)
    spent = 0.0
    for name in names:
        voice, text = LINES[name]
        stability = HANDLER_STAB if voice == HANDLER else CLYDE_STAB
        out_dir = os.path.join(HERE, "raw", name)
        found = [f for f in glob.glob(os.path.join(out_dir, "*")) if f.lower().endswith((".mp3", ".wav"))]
        if not found:
            cost = len(text) * 0.00008
            if opts.dry_run:
                print(f"{name}: {voice} ${cost:.4f}: {text}")
                continue
            body = {"text": text, "voice": voice, "stability": stability, "similarity_boost": 0.75, "language_code": "en"}
            result = subprocess.run([sys.executable, os.path.join(REPO, "tools", "fal.py"), "run", VOICE, "--input", json.dumps(body),
                                     "--units", str(len(text) / 1000.0), "--out", out_dir, "--max-usd", "0.05"],
                                    capture_output=True, text=True, cwd=REPO)
            if result.returncode != 0:
                print(f"{name}: THE JOB FAILED: {result.stderr.strip()[-400:]}")
                continue
            spent += cost
            with open(os.path.join(out_dir, "place.json"), "w", encoding="utf-8") as handle:
                json.dump({"name": name, "place": "S4, the street's call", "text": text, "voice": voice, "endpoint": VOICE}, handle, indent=1)
            found = [f for f in glob.glob(os.path.join(out_dir, "*")) if f.lower().endswith((".mp3", ".wav"))]
        if not found:
            continue
        wav = os.path.join(HERE, "wav", name + ".wav")
        trim = "silenceremove=start_periods=1:start_threshold=-55dB:start_silence=0.005"
        pre = (PHONE + ",") if voice == HANDLER else ""
        tmp = os.path.join(out_dir, "_pre.wav")
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", found[0], "-ac", "1", "-ar", "48000",
                        "-af", f"{pre}{trim},areverse,{trim},areverse", "-c:a", "pcm_f32le", tmp], check=True)
        gain = -1.0 - peak_of(tmp)
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", tmp, "-af", f"volume={gain:.1f}dB",
                        "-c:a", "pcm_s16le", wav], check=True)
        os.remove(tmp)
        if name in CUTS:
            cut(wav, CUTS[name])
        gs.master(name, "voice", wav)
        loud = gs.loudness_of(wav)
        print(f"{name}: {length_of(wav):.2f} s, peak {peak_of(wav):.1f} dB, {loud} LUFS")
    print(f"spent about ${spent:.4f} in this run")


if __name__ == "__main__":
    main()
