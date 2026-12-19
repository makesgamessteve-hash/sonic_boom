#!/usr/bin/env python3
"""Synthesizes the sample set in data/assets/sounds/ (CC BY 4.0, Sonic Boom contributors).
Deterministic: re-running rewrites the same files. Usage: python3 tools/gen_samples.py"""
import math, os, random, struct, wave

RATE = 22050
OUT = os.path.join(os.path.dirname(__file__), "..", "data", "assets", "sounds")


def write(name, samples):
    peak = max(1e-9, max(abs(s) for s in samples))
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(s / peak * 0.9 * 32767)) for s in samples))


def render(seconds, fn):
    return [fn(i / RATE) for i in range(int(seconds * RATE))]


rng = random.Random(9)
noise = [rng.uniform(-1, 1) for _ in range(RATE * 2)]


def lowpass(xs, k):
    y, out = 0.0, []
    for x in xs:
        y += (x - y) * k
        out.append(y)
    return out


def tom():  # pitched membrane: falling sine with a soft click
    ph = [0.0]
    def f(t):
        ph[0] += 2 * math.pi * (110 + 90 * math.exp(-t * 30)) / RATE
        return math.sin(ph[0]) * math.exp(-t * 7) + noise[int(t * RATE)] * 0.3 * math.exp(-t * 80)
    return render(0.6, f)


def shaker():  # bright noise grains
    hp = [n - l for n, l in zip(noise, lowpass(noise, 0.3))]
    return [hp[i] * (1 - math.exp(-i / 200)) * math.exp(-i / RATE * 25) for i in range(int(0.18 * RATE))]


def gong():  # inharmonic metal partials
    parts = [(150, 1, 1.5), (241, 0.6, 2.2), (377, 0.5, 2.8), (528, 0.3, 4), (803, 0.2, 6)]
    return render(2.5, lambda t: sum(a * math.sin(2 * math.pi * f * t) * math.exp(-t * d) for f, a, d in parts))


def drop():  # water drop: fast rising sine blip, tuned to middle C at its end
    ph = [0.0]
    def f(t):
        ph[0] += 2 * math.pi * 261.63 * (0.5 + 0.5 * min(1, t * 40)) / RATE
        return math.sin(ph[0]) * math.exp(-t * 18)
    return render(0.35, f)


def vox():  # breathy "ah": a saw through two formants, tuned to middle C
    saw = render(1.2, lambda t: ((t * 261.63) % 1) * 2 - 1)
    a, b = lowpass(saw, 0.12), lowpass(saw, 0.35)
    breath = lowpass(noise[:len(saw)], 0.2)
    return [(a[i] * 0.7 + (b[i] - a[i]) * 0.4 + breath[i] * 0.15) * min(1, i / 2000) * min(1, (len(saw) - i) / 4000)
            for i in range(len(saw))]


if __name__ == "__main__":
    for name, fn in [("tom", tom), ("shaker", shaker), ("gong", gong), ("drop", drop), ("vox", vox)]:
        write(name, fn())
