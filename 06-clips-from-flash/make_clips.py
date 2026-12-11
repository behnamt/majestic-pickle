#!/usr/bin/env python3
"""Write the voice clips into data/ as 24 kHz mono 16-bit WAV files (macOS).

Speech comes from the built-in `say` command, the chime is computed here.
Run it again after changing a line:  python3 make_clips.py [--voice NAME]
`say -v '?'` lists the voices. Needs ffmpeg.
"""
import argparse
import array
import math
import subprocess
import tempfile
import wave
from pathlib import Path

RATE = 24000
PEAK = 0.9 * 32767  # every clip is as loud as the others; the sketch turns it down
DATA = Path(__file__).resolve().parent / "data"

# File names sort in the order the sketch numbers them.
CHIME = "1-wake.wav"
SPEECH = {
    "2-awakens.wav": "The Pickle awakens.",
    "3-lost.wav": "I am lost.",
    "4-password.wav": "That Wi-Fi password tastes wrong.",
    "5-yawn.wav": "Aaaaah. Ohhhh. So sleepy.",
    "6-low-battery.wav": "My juice is running low.",
}


def chime():
    """C5, E5, G5, C6 rising, as in Experiment 05."""
    out = array.array("h")
    for hz, ms in ((523.25, 120), (659.25, 120), (783.99, 120), (1046.50, 300)):
        total = RATE * ms // 1000
        out.extend(int(PEAK * math.sin(2 * math.pi * hz * i / RATE)) for i in range(total))
        fade(out, len(out) - total, len(out))
    return out


def speak(text, voice):
    with tempfile.TemporaryDirectory() as tmp:
        aiff = Path(tmp) / "say.aiff"
        subprocess.run(["say", "-v", voice, "-o", str(aiff), text], check=True)
        raw = subprocess.run(
            ["ffmpeg", "-v", "error", "-i", str(aiff), "-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"],
            check=True, capture_output=True).stdout
    samples = array.array("h", raw)
    loud = [i for i, s in enumerate(samples) if abs(s) > 300]
    if not loud:
        raise SystemExit(f"'{voice}' produced silence for: {text}")
    pad = RATE // 20  # keep 50 ms around the words
    samples = samples[max(0, loud[0] - pad):loud[-1] + pad]
    scale = PEAK / max(abs(s) for s in samples)
    samples = array.array("h", (int(s * scale) for s in samples))
    fade(samples, 0, len(samples))
    return samples


def fade(samples, start, end):
    """10 ms ramps at both ends, so nothing clicks."""
    n = min(RATE // 100, (end - start) // 2)
    for i in range(n):
        samples[start + i] = samples[start + i] * i // n
        samples[end - 1 - i] = samples[end - 1 - i] * i // n


def save(name, samples):
    with wave.open(str(DATA / name), "wb") as w:  # array and WAV are both little-endian here
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(samples.tobytes())
    print(f"  {name:20} {len(samples) / RATE:5.2f} s")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--voice", default="Daniel")
    voice = p.parse_args().voice
    DATA.mkdir(exist_ok=True)
    save(CHIME, chime())
    for name, text in SPEECH.items():
        save(name, speak(text, voice))


if __name__ == "__main__":
    main()
