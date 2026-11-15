"""claude-sound lane (Nov 15): the street's air, the wash's tap and water, the fire before the flame.

    python Handoff/sound/lane/make_lane_sounds.py [--only amb_street,tap_on] [--dry-run]

One fal job per sound (ElevenLabs sound effects v3, $0.002 a second), one attempt each: a sound whose raw file exists is
never generated again. Raw files go to Handoff/sound/lane/raw/<name>/ (fal.py logs each call to
devlog/fal-generations.jsonl); finished WAVs to Handoff/sound/lane/wav/ in the game's format (gen_sounds.py's):
one-shots mono 48 kHz 16-bit, peak -1 dBFS, silence trimmed; loops stereo 48 kHz 16-bit, peak -3 dBFS, the first 1.5 s
cross-faded onto the end so the end runs into the start. The game's level is then set by sound_levels.py (C1).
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
SFX = "elevenlabs/sound-effects/v3"

# name: (kind, where in the game, seconds, prompt)
SOUNDS = {
    # The street (S4).
    "amb_street": ("loop", "the street, under the whole walk home", 22.0,
                   "A quiet residential street at night just after rain: a soft distant city traffic hum, far away tyres "
                   "hissing on wet roads, slow water dripping from gutters into puddles, a light breeze, calm and still, "
                   "no voices, no music, no sirens, no horns"),
    "neon_hum": ("loop", "the small bar's neon sign, placed at the sign (3D)", 8.0,
                 "Close steady electric buzz and hum of an old neon sign with a faint crackle now and then, outdoors at night, "
                 "no voices, no music"),
    "bus_away": ("sfx", "the street's first second: the bus he stepped off closes its doors and pulls away", 8.0,
                 "A city bus at a stop at night: the doors close with a pneumatic hiss, the diesel engine revs and the bus pulls "
                 "away on a wet road, fading into the distance, no voices, no music"),
    "phone_hangup": ("sfx", "the street: he cuts the call", 1.0,
                     "A mobile phone call ended outdoors: a single soft electronic click and the line going dead, close, no voices"),
    # The wash (A10).
    "tap_on": ("sfx", "the wash: the tap turned on", 1.5,
               "An old metal bathroom tap turned on by hand: a short squeak of the handle and the first gush of water into a "
               "porcelain basin, close, no voices"),
    "water_run": ("loop", "the wash: water running into the basin while he washes", 10.0,
                  "Steady water running from a tap into a porcelain bathroom washbasin, constant flow, close, no squeaks, no voices, "
                  "no music"),
    "tap_off": ("sfx", "the wash: the tap turned off", 1.5,
                "An old metal bathroom tap turned off by hand: water flow stops with a short squeak of the handle, then a few drips "
                "into a porcelain basin, close, no voices"),
    # The fire before the flame (A12).
    "fire_walls": ("sfx", "the fire: heard inside the walls before any flame shows, building", 15.0,
                   "A fire starting hidden inside the walls of a wooden house, heard from inside the room: at first only faint "
                   "ticking and soft crackles behind plaster, slowly growing to muffled popping timber and a low rising roar, "
                   "smoke hissing through gaps, no visible flames, no voices, no music"),
    "fire_take": ("sfx", "the fire: the moment the house takes, the first flame seen", 5.0,
                  "Fire breaking through a wall into a room: plaster and wood cracking and giving way, a deep soft whoomph as "
                  "flames rush out and catch, then fierce crackling, close, no explosion, no voices, no music"),
}

# Shaping done here, free, after measuring the first (only) take. fire_walls came flat (-28 dB every second, the crackle
# not rising): a 20 dB build over 13 s makes it the fire growing in the walls. amb_street: the energy under 35 Hz cut
# (a sub rumble a laptop cannot play and big speakers boom with).
PRE = {
    "fire_walls": "volume='pow(10,(-20+20*min(t/13,1))/20)':eval=frame",
    "amb_street": "highpass=f=35",
}

RAW = os.path.join(HERE, "raw")
WAV = os.path.join(HERE, "wav")


def probe(path, args):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", path] + args + ["-f", "null", "-"],
                          capture_output=True, text=True).stderr


def peak_of(path):
    import re
    m = re.findall(r"max_volume:\s+(-?[0-9.]+) dB", probe(path, ["-af", "volumedetect"]))
    return float(m[-1]) if m else -99.0


def length_of(path):
    out = subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", path],
                         capture_output=True, text=True).stdout.strip()
    return float(out or 0)


def convert(name, kind, source):
    os.makedirs(WAV, exist_ok=True)
    wav = os.path.join(WAV, name + ".wav")
    if name in PRE:
        shaped = os.path.join(os.path.dirname(source), "_shaped.wav")
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", source, "-af", PRE[name], "-c:a", "pcm_f32le", shaped],
                       check=True)
        source = shaped
    peak = peak_of(source)
    if peak < -52.0:
        print(f"{name}: SILENT OUTPUT (peak {peak} dB); not converted")
        return None
    if kind == "sfx":
        gain = -1.0 - peak
        trim = "silenceremove=start_periods=1:start_threshold=-55dB:start_silence=0.005"
        chain = f"volume={gain:.1f}dB,{trim},areverse,{trim},areverse"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", source, "-ac", "1", "-ar", "48000",
                        "-af", chain, "-c:a", "pcm_s16le", wav], check=True)
    else:
        gain = -3.0 - peak
        fade = 1.5
        graph = (f"[0:a]volume={gain:.1f}dB,aresample=48000,asplit=2[a][b];"
                 f"[a]atrim=0:{fade},asetpts=N/SR/TB[head];[b]atrim={fade},asetpts=N/SR/TB[rest];"
                 f"[rest][head]acrossfade=d={fade}:c1=tri:c2=tri[out]")
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", source, "-filter_complex", graph, "-map", "[out]",
                        "-ac", "2", "-c:a", "pcm_s16le", wav], check=True)
    print(f"{name}: {wav} ({length_of(wav):.2f} s, gain {gain:+.1f} dB)")
    return wav


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--only")
    parser.add_argument("--dry-run", action="store_true")
    opts = parser.parse_args()
    names = opts.only.split(",") if opts.only else list(SOUNDS)
    spent = 0.0
    for name in names:
        kind, place, seconds, prompt = SOUNDS[name]
        out_dir = os.path.join(RAW, name)
        found = [f for f in glob.glob(os.path.join(out_dir, "*")) if f.lower().endswith((".mp3", ".wav"))
                 and not os.path.basename(f).startswith("_")]
        if not found:
            body = {"text": prompt, "duration_seconds": seconds, "prompt_influence": 0.6}
            command = [sys.executable, os.path.join(REPO, "tools", "fal.py"), "run", SFX, "--input", json.dumps(body),
                       "--units", str(seconds), "--out", out_dir, "--max-usd", "0.10"]
            if opts.dry_run:
                print(f"{name}: would generate for '{place}' (${seconds * 0.002:.3f})")
                continue
            result = subprocess.run(command, capture_output=True, text=True, cwd=REPO)
            if result.returncode != 0:
                print(f"{name}: THE JOB FAILED: {result.stderr.strip()[-400:]}")
                continue
            spent += seconds * 0.002
            with open(os.path.join(out_dir, "place.json"), "w", encoding="utf-8") as handle:
                json.dump({"name": name, "kind": kind, "place": place, "prompt": prompt, "seconds": seconds}, handle, indent=1)
            found = [f for f in glob.glob(os.path.join(out_dir, "*")) if f.lower().endswith((".mp3", ".wav"))]
        if found:
            convert(name, kind, found[0])
    print(f"spent about ${spent:.3f} in this run")


if __name__ == "__main__":
    main()
