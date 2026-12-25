#!/usr/bin/env python3
"""Write Content/Audio/piano.wav: one note of an old upright, middle C and a bit of felt.

The game plays it faster or slower for the other notes (SnazHouseRules.h). Every
run gives the same file. After a change bake and prepare the assets again.
"""
import array
import math
from pathlib import Path
import random
import wave

RATE, SECONDS, ROOT_NOTE = 48000, 2.4, 261.63


def note():
    luck = random.Random(1857)
    count = int(RATE * SECONDS)
    left, right = [0.0] * count, [0.0] * count
    # Two strings per key, a hair apart. That slow beating is what an upright sounds like.
    for cents, pan in ((-1.3, 0.62), (1.6, 0.38)):
        base = ROOT_NOTE * 2 ** (cents / 1200)
        for partial in range(1, 15):
            # Stiff strings: high partials sit a little sharp.
            tone = base * partial * math.sqrt(1 + 0.00042 * partial * partial)
            level = math.exp(-0.36 * (partial - 1)) * abs(math.sin(math.pi * partial / 7.6)) ** 0.7
            fast, slow = 5.5 + 1.5 * partial, 1.05 + 0.42 * partial
            phase = luck.uniform(0, math.tau)
            step = math.tau * tone / RATE
            for i in range(count):
                t = i / RATE
                value = level * (0.62 * math.exp(-fast * t) + 0.38 * math.exp(-slow * t)) * math.sin(phase + step * i)
                left[i] += value * pan
                right[i] += value * (1 - pan)
    # The hammer: a soft knock of wood and felt.
    knock = 0.0
    for i in range(int(0.05 * RATE)):
        knock += (luck.uniform(-1, 1) - knock) * 0.06
        thump = knock * 1.1 * math.exp(-i / RATE * 95)
        left[i] += thump
        right[i] += thump
    # In over two milliseconds, out over the last quarter second.
    for i in range(count):
        t = i / RATE
        edge = min(1.0, t / 0.002) * min(1.0, (SECONDS - t) / 0.25)
        left[i] *= edge
        right[i] *= edge
    peak = max(max(map(abs, left)), max(map(abs, right)))
    scale = 32767 * 10 ** (-5 / 20) / peak
    return array.array("h", (round(v * scale) for pair in zip(left, right) for v in pair))


if __name__ == "__main__":
    path = Path(__file__).resolve().parents[1] / "Content/Audio/piano.wav"
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(2)
        wav.setframerate(RATE)
        wav.writeframes(note().tobytes())
    print(path)
