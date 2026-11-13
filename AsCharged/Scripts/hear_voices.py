"""Hear the voices by transcription: each generated line is written down by a local speech recogniser (faster-whisper,
run on this machine, free) and compared with the words it should say. Flags lines with wrong or missing words, and
grunts where the audio tag was read out loud instead of performed.

  python AsCharged/Scripts/hear_voices.py [--only name,name] [--model small.en]

Development-time only. Written during the jam (2026-11-13).
"""
import argparse
import subprocess
import difflib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen_voices as gv  # noqa: E402


def words(text):
    text = re.sub(r"\[[^\]]*\]", " ", text).lower()
    return re.findall(r"[a-z']+", text)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--only")
    parser.add_argument("--model", default="small.en")
    opts = parser.parse_args()
    from faster_whisper import WhisperModel
    model = WhisperModel(opts.model, device="cpu", compute_type="int8")
    names = opts.only.split(",") if opts.only else list(gv.LINES)
    wav_dir = os.path.join(gv.gs.REPO, "AsCharged", "SourceAudio")
    bad = []
    for name in names:
        wav = os.path.join(wav_dir, name + ".wav")
        if not os.path.exists(wav):
            print(f"{name}: no file")
            continue
        pcm = subprocess.run(["ffmpeg", "-loglevel", "error", "-i", wav, "-ac", "1", "-ar", "16000", "-f", "f32le", "-"],
                             capture_output=True, check=True).stdout
        import numpy
        segments, _ = model.transcribe(numpy.frombuffer(pcm, dtype=numpy.float32), language="en", beam_size=5, vad_filter=False)
        heard = " ".join(s.text.strip() for s in segments).strip()
        want = gv.LINES[name][3]
        tag = re.findall(r"\[([^\]]*)\]", want)
        tag_words = set(words(" ".join(tag).replace(",", " "))) - {"a", "the", "as", "he", "is", "her", "his", "of", "to"}
        if name.startswith("gr_"):
            # A grunt fails if the recogniser hears the stage direction as words.
            spoken = set(words(heard))
            hit = sorted(spoken & tag_words)
            verdict = "TAG READ ALOUD" if len(hit) >= 2 else "ok"
            score = None
        else:
            score = difflib.SequenceMatcher(None, words(want), words(heard)).ratio()
            spoken = set(words(heard))
            hit = sorted(spoken & tag_words - set(words(re.sub(r"\[[^\]]*\]", "", want))))
            verdict = "ok" if score >= 0.8 and len(hit) < 2 else "CHECK"
        if verdict != "ok":
            bad.append(name)
        print(f"{verdict:14s} {name:18s} " + (f"{score:.2f} " if score is not None else "     ") + f"heard: {heard!r}")
    print("to look at:", ",".join(bad) if bad else "none")


if __name__ == "__main__":
    main()
