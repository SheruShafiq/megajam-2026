"""The interface's own sounds, made with numpy: paper and a stamp. No generation, no cost.

    python AsCharged/Scripts/make_ui_sounds.py     (writes SourceAudio/ui_paper.wav, ui_stamp.wav; then import_audio.py)

The interface is paper and ink on the judge's bench (the human's yes, Nov 12 night). Each touch answers:
a sheet slid on wood when the choice moves, a rubber stamp coming down when a choice is taken.
"""
import os
import wave

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "AsCharged", "SourceAudio")
RATE = 48000


def band(noise, low, high):
    spectrum = np.fft.rfft(noise)
    freqs = np.fft.rfftfreq(len(noise), 1.0 / RATE)
    gain = 1.0 / (1.0 + (low / np.maximum(freqs, 1.0)) ** 4) / (1.0 + (freqs / high) ** 4)
    return np.fft.irfft(spectrum * gain, len(noise))


def write(name, mono, peak_db):
    mono = mono / np.max(np.abs(mono)) * 10 ** (peak_db / 20.0)
    data = (np.clip(mono, -1, 1) * 32767).astype("<i2")
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(RATE)
        handle.writeframes(data.tobytes())
    print("wrote", name, "%.2f s" % (len(mono) / RATE))


def main():
    rng = np.random.default_rng(1113)
    # A sheet slid a hand's width across wood: a soft hiss that swells and stops, with a little grain in it.
    n = int(RATE * 0.22)
    t = np.arange(n) / RATE
    hiss = band(rng.standard_normal(n), 1800.0, 9000.0)
    swell = np.sin(np.pi * np.clip(t / 0.22, 0, 1)) ** 1.5
    grain = 0.75 + 0.25 * band(rng.standard_normal(n), 20.0, 90.0) / 0.2
    write("ui_paper", hiss * swell * np.clip(grain, 0.3, 1.5), -14.0)
    # A rubber stamp on a pad of paper on a desk: a dull knock, the desk under it, a short slap of air.
    n = int(RATE * 0.38)
    t = np.arange(n) / RATE
    knock = np.sin(2 * np.pi * 92.0 * t) * np.exp(-t / 0.055) + 0.5 * np.sin(2 * np.pi * 61.0 * t) * np.exp(-t / 0.09)
    slap = band(rng.standard_normal(n), 400.0, 3500.0) * np.exp(-t / 0.012)
    write("ui_stamp", knock + 0.55 * slap, -6.0)


if __name__ == "__main__":
    main()
