"""Synthesizes the spike's sounds as 16-bit mono WAVs (port of Bakunawa-Spike/synth.gd).

Run:  python Tools/synth_sounds.py      -> Tools/Sounds/*.wav
Same rates, lengths, partials and envelopes as synth.gd; noise uses a fixed seed so the
files are reproducible. Replace the imported assets with real recordings later.
"""
import math
import os
import random
import struct
import wave

TAU = math.tau
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Sounds")
rng = random.Random(7)


def noise() -> float:
    return rng.random() * 2.0 - 1.0


def write(name: str, samples: list, rate: int) -> None:
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, name + ".wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s)) * 32767.0)) for s in samples))
    print("wrote", path, len(samples), "samples @", rate)


def drum():
    rate = 44100
    n = int(rate * 0.5)
    s, ph = [], 0.0
    for i in range(n):
        t = i / rate
        ph += TAU * (48.0 + 120.0 * math.exp(-t * 26.0)) / rate
        click = noise() * math.exp(-t * 260.0) * 0.35
        s.append((math.sin(ph) * math.exp(-t * 6.5) + click) * 0.95)
    write("drum", s, rate)


def pot():
    rate = 44100
    n = int(rate * 0.45)
    f = [523.0, 1187.0, 1893.0, 2741.0, 3530.0]
    a = [1.0, 0.6, 0.45, 0.3, 0.2]
    d = [9.0, 12.0, 15.0, 20.0, 26.0]
    s = []
    for i in range(n):
        t = i / rate
        v = sum(a[k] * math.sin(TAU * f[k] * t) * math.exp(-t * d[k]) for k in range(len(f)))
        v += noise() * math.exp(-t * 110.0) * 0.6
        s.append(v * 0.32)
    write("pot", s, rate)


def bell():
    rate = 22050
    n = int(rate * 2.8)
    base = 392.0
    r = [0.5, 1.0, 1.19, 1.5, 2.0, 2.52, 3.0]
    a = [0.5, 1.0, 0.5, 0.4, 0.35, 0.2, 0.15]
    d = [1.0, 1.4, 1.8, 2.2, 2.8, 3.4, 4.0]
    s = []
    for i in range(n):
        t = i / rate
        v = sum(a[k] * math.sin(TAU * base * r[k] * t) * math.exp(-t * d[k]) for k in range(len(r)))
        s.append(v * 0.28 * min(1.0, t * 400.0))
    write("bell", s, rate)


def gong():
    rate = 22050
    n = int(rate * 3.0)
    base = 98.0
    r = [1.0, 1.48, 2.1, 2.76, 3.4]
    a = [1.0, 0.7, 0.5, 0.35, 0.2]
    d = [0.8, 1.1, 1.5, 2.0, 2.6]
    s = []
    for i in range(n):
        t = i / rate
        v = 0.0
        for k in range(len(r)):
            f = base * r[k] * (1.0 + 0.012 * (1.0 - math.exp(-t * 2.0)))
            v += a[k] * math.sin(TAU * f * t + 0.3 * math.sin(TAU * 3.0 * t)) * math.exp(-t * d[k])
        s.append(v * 0.36 * min(1.0, t * 300.0))
    write("gong", s, rate)


def mortar():
    rate = 44100
    n = int(rate * 0.35)
    s, lp = [], 0.0
    for i in range(n):
        t = i / rate
        lp += 0.08 * (noise() - lp)
        s.append((math.sin(TAU * 82.0 * t) * math.exp(-t * 16.0)
                  + math.sin(TAU * 190.0 * t) * math.exp(-t * 30.0) * 0.5
                  + lp * math.exp(-t * 25.0) * 2.0) * 0.7)
    write("mortar", s, rate)


def roar():
    rate = 22050
    n = int(rate * 2.2)
    s, lp, ph = [], 0.0, 0.0
    for i in range(n):
        t = i / rate
        env = min(1.0, t / 0.35) * max(0.0, min(1.0, (2.2 - t) / 0.9))
        lp += 0.06 * (noise() - lp)
        ph += TAU * (52.0 + 10.0 * math.sin(TAU * 0.7 * t)) / rate
        growl = math.sin(ph) * (0.6 + 0.4 * math.sin(TAU * 11.0 * t))
        s.append((growl * 0.7 + lp * 3.0) * env * 0.8)
    write("roar", s, rate)


def splash():
    rate = 22050
    n = int(rate * 1.0)
    s, lp = [], 0.0
    for i in range(n):
        t = i / rate
        alpha = 0.35 * math.exp(-t * 2.5) + 0.03
        lp += alpha * (noise() - lp)
        s.append(lp * min(1.0, t * 60.0) * math.exp(-t * 3.0) * 1.6)
    write("splash", s, rate)


if __name__ == "__main__":
    for fn in (drum, pot, bell, gong, mortar, roar, splash):
        fn()
