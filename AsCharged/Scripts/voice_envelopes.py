"""Idea 36, the measuring half: every voiced line's loudness curve, for the speaker's outline to brighten with the voice.

  python AsCharged/Scripts/voice_envelopes.py      -> AsCharged/SourceAudio/voice_envelopes.json

For each vo_*.wav and gr_*.wav in SourceAudio: RMS over 50 ms windows, 30 values a second, in dB mapped to 0..1
(-24 dB under the line's own loudest window is 0, its loudest is 1), with a fast attack and a 120 ms release so the
light follows syllables without flicker. The game reads it as {name: [values]} at 30 per second from the line's start.
Free, local, deterministic. Written during the jam (2026-11-14, claude-side).
"""
import glob
import json
import os
import wave

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
AUDIO = os.path.join(os.path.dirname(HERE), "SourceAudio")
RATE, WINDOW, FLOOR_DB, RELEASE = 30, 0.05, 24.0, 0.12


def curve(path):
    with wave.open(path, "rb") as w:
        sr, ch = w.getframerate(), w.getnchannels()
        x = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.float64) / 32768.0
    if ch > 1:
        x = x.reshape(-1, ch).mean(axis=1)
    hop, win = int(sr / RATE), int(sr * WINDOW)
    db = np.array([20 * np.log10(np.sqrt(np.mean(x[i:i + win] ** 2)) + 1e-9) for i in range(0, max(1, len(x) - hop), hop)])
    v = np.clip((db - (db.max() - FLOOR_DB)) / FLOOR_DB, 0.0, 1.0)
    fall = np.exp(-1.0 / (RATE * RELEASE))
    out, last = [], 0.0
    for s in v:
        last = s if s > last else last * fall + s * (1 - fall)
        out.append(round(float(last), 2))
    return out


if __name__ == "__main__":
    table = {}
    for path in sorted(glob.glob(os.path.join(AUDIO, "vo_*.wav")) + glob.glob(os.path.join(AUDIO, "gr_*.wav"))):
        table[os.path.basename(path)[:-4]] = curve(path)
    dst = os.path.join(AUDIO, "voice_envelopes.json")
    with open(dst, "w", encoding="utf-8") as handle:
        json.dump({"rate": RATE, "lines": table}, handle, separators=(",", ":"))
    print(len(table), "lines,", os.path.getsize(dst) // 1024, "KB ->", dst)
