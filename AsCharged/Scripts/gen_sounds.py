"""Generate the game's sound effects, one attempt per named place, and make them engine-ready.

  python AsCharged/Scripts/gen_sounds.py [--only parry,swing] [--dry-run]

Each sound is one fal job (ElevenLabs sound effects, $0.002 a second), sent through tools/fal.py so
the spend guard and the job log apply. A sound that already exists is never generated again: to
replace one, delete its folder on purpose. The MP3 is kept as generated; a mono 48 kHz WAV with
the silence trimmed off both ends goes to AsCharged/SourceAudio/ for import.
Written during the jam (2026-11-12).
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
ENDPOINT = "elevenlabs/sound-effects/v3"

# name: (place in the game, seconds, prompt)
SOUNDS = {
    "parry": ("her blade against his sheathed sword: every parried blow", 1.2,
              "A single sharp sword parry: a steel blade strikes a hard lacquered wooden scabbard, bright metallic clack with a short ringing tail, close and dry, no reverb, no voices"),
    "parry_heavy": ("the last or the heavy blow of an exchange, parried", 1.8,
                    "A single heavy sword blow blocked hard: deep weighty metallic clang with a long ringing resonance, close and dry, no reverb, no voices"),
    # First attempt (0.6 s) came back silent (peak -58 dBFS); kept in generated/fal/sfx_swing_silent. Asked again, longer.
    "swing": ("her blade cutting the air as a blow starts", 1.0,
              "A sword swung hard through the air once: one loud sharp whoosh, close and dry, no impact, no voices"),
    "tell": ("the glint: the instant before her blow lands", 0.5,
             "A very short high metallic shing, a blade edge ringing as it turns, quick and bright, close and dry, no voices"),
    "hit": ("a blow landing on the accused", 0.7,
            "A single dull heavy thud of a hard strike against a thick cloth jacket, short and blunt, close and dry, no voices, no blood"),
    "pistol": ("the accused's pistol shot", 1.5,
               "A single loud pistol gunshot fired indoors in a large bare room, sharp crack with a short room tail, no voices"),
    "step": ("the accused's footstep on a wooden floor", 0.5,
             "A single heavy leather boot footstep on an old wooden floor, close and dry, no voices"),
    "gavel": ("the judge's gavel: every hard cut in court", 1.6,
              "A single wooden judge's gavel strike on a sound block in a large quiet courtroom, heavy and final, with a short hall echo, no voices"),
    # First attempt (0.6 s) came back silent too; kept in generated/fal/sfx_slate_silent. Asked again, longer.
    "slate": ("the clapperboard when a take ends and the next begins", 1.0,
              "A film clapperboard clap: two wooden sticks snap together once, loud and sharp, close and dry, no voices"),
}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--only")
    parser.add_argument("--dry-run", action="store_true")
    opts = parser.parse_args()
    names = opts.only.split(",") if opts.only else list(SOUNDS)
    wav_dir = os.path.join(REPO, "AsCharged", "SourceAudio")
    os.makedirs(wav_dir, exist_ok=True)
    total = 0.0
    for name in names:
        place, seconds, prompt = SOUNDS[name]
        out_dir = os.path.join(REPO, "generated", "fal", "sfx_" + name)
        found = glob.glob(os.path.join(out_dir, "*.mp3"))
        if not found:
            body = json.dumps({"text": prompt, "duration_seconds": seconds, "prompt_influence": 0.6})
            command = [sys.executable, os.path.join(REPO, "tools", "fal.py"), "run", ENDPOINT, "--input", body,
                       "--units", str(seconds), "--out", out_dir, "--max-usd", "0.02"]
            if opts.dry_run:
                command.append("--dry-run")
            print(f"{name}: generating for '{place}' ({seconds} s, about ${seconds * 0.002:.4f})")
            subprocess.run(command, check=True)
            total += seconds * 0.002
            found = glob.glob(os.path.join(out_dir, "*.mp3"))
            if found:
                with open(os.path.join(out_dir, "place.json"), "w", encoding="utf-8") as handle:
                    json.dump({"name": name, "place": place, "prompt": prompt, "seconds": seconds}, handle, indent=1)
        if not found:
            continue
        wav = os.path.join(wav_dir, name + ".wav")
        # Mono, 48 kHz, 16-bit; silence trimmed from both ends (reverse, trim the start, reverse back).
        trim = "silenceremove=start_periods=1:start_threshold=-55dB:start_silence=0.005"
        # Every sound is brought to the same peak (-1 dBFS); how loud each plays is set in the game.
        probe = subprocess.run(["ffmpeg", "-hide_banner", "-i", found[0], "-af", "volumedetect", "-f", "null", "-"],
                               capture_output=True, text=True)
        match = re.search(r"max_volume: (-?[0-9.]+) dB", probe.stderr)
        peak = float(match.group(1)) if match else 0.0
        if peak < -40.0:
            print(f"{name}: SILENT OUTPUT (peak {peak} dB); not converted. Look at it, then decide.")
            continue
        gain = -1.0 - peak
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", found[0], "-ac", "1", "-ar", "48000",
                        "-af", f"volume={gain:.1f}dB,{trim},areverse,{trim},areverse", "-c:a", "pcm_s16le", wav], check=True)
        print(f"{name}: {wav} (gain {gain:+.1f} dB)")
    print(f"spent about ${total:.4f} in this run")


if __name__ == "__main__":
    main()
