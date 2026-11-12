"""The bedroom's room tone, made with numpy instead of generated: soft air and nothing else.

    python AsCharged/Scripts/make_room_tone.py        (writes AsCharged/SourceAudio/amb_room.wav; then import_audio.py)

Two generated room tones failed here on Nov 12. The first was two thirds rumble below 80 Hz with a whine at
1.6, 2.4 and 4.4 kHz: on the human's laptop the rumble vanished and the whine stayed ("a bizzare noise always
playing ... I paused the game and the noise wouldn't stop"). The second came back almost silent and needed
43 dB of gain, which is a recording of the codec. A room at night is filtered noise; this is filtered noise:
no tones by construction, the same at both ends so it loops, and quiet.
"""
import os
import wave

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "AsCharged", "SourceAudio", "amb_room.wav")
RATE, SECONDS, FADE = 48000, 13.5, 1.5


def shaped_noise(count, rng):
    """Noise with most of its energy between about 60 Hz and 1.5 kHz, falling away above: air in a closed room."""
    spectrum = np.fft.rfft(rng.standard_normal(count))
    freqs = np.fft.rfftfreq(count, 1.0 / RATE)
    gain = 1.0 / np.sqrt(np.maximum(freqs, 30.0))               # pink
    gain *= 1.0 / (1.0 + (freqs / 1500.0) ** 2)                 # and duller above 1.5 kHz
    gain *= (freqs / 60.0) ** 2 / (1.0 + (freqs / 60.0) ** 2)   # nothing down where small speakers only rattle
    return np.fft.irfft(spectrum * gain, count)


def main():
    rng = np.random.default_rng(1112)
    count, fade = int(RATE * SECONDS), int(RATE * FADE)
    channels = []
    for _ in range(2):
        long = shaped_noise(count + fade, rng)
        # The tail is cross-faded into the head, so the last sample runs into the first without a seam.
        ramp = np.linspace(0.0, 1.0, fade)
        body = long[:count].copy()
        body[:fade] = body[:fade] * np.sqrt(ramp) + long[count:] * np.sqrt(1.0 - ramp)
        # A slow breath of level, a whole number of cycles so that it loops too.
        swell = 1.0 + 0.18 * np.sin(2.0 * np.pi * 2.0 * np.arange(count) / count + rng.uniform(0, 6.28))
        channels.append(body * swell)
    stereo = np.stack(channels, axis=1)
    stereo *= 10 ** (-30.0 / 20.0) / np.sqrt(np.mean(stereo ** 2))   # -30 dBFS: under everything
    data = (np.clip(stereo, -1.0, 1.0) * 32767.0).astype("<i2")
    with wave.open(OUT, "wb") as handle:
        handle.setnchannels(2)
        handle.setsampwidth(2)
        handle.setframerate(RATE)
        handle.writeframes(data.tobytes())
    print("wrote", OUT, "%.1f s, %.1f dBFS rms, peak %.1f dBFS" % (SECONDS, 20 * np.log10(np.sqrt(np.mean(stereo ** 2))), 20 * np.log10(np.max(np.abs(stereo)))))


if __name__ == "__main__":
    main()
