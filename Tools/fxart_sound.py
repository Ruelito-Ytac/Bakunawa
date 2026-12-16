"""Makes the drum waves' effect meshes and noise (FxArt/, imported by make_assets.py 'soundfx').

    python -I Tools/fxart_sound.py [outdir]

The waves are built the way the Free Spells pack builds its spells (2026-12-16 v4, the user: the 2D arcs were "not
that good"): glowing meshes whose UVs carry a soft band and whose panning noise flows along them and erodes them away.
Both meshes are in cm, their axis +X (the way a wave flies, or a ring faces), U along / round, V across:

  SoundFront.obj   a band on a 1 m sphere round +X, 30-50 degrees from the axis: a ring head-on, ")" side-on.
                   Nested at one centre, three of them are the wave's ")))" (Waves::SOUND_FRONT_RIM / _DEPTH).
  SoundRing.obj    a flat ring facing +X, 80-100 cm: the hit's shockwave and the ring at the drum.
  SoundNoise.png   tileable noise, 512 px: R soft billows, G thin bright creases, B fine grain.
"""
import math
import os
import sys

import numpy as np
from PIL import Image


def write_obj(path, verts, uvs, faces):
    with open(path, "w", newline="\n") as f:
        f.write("# Bakunawa drum-wave mesh (Tools/fxart_sound.py)\n")
        for v in verts:
            f.write("v %.4f %.4f %.4f\n" % v)
        for t in uvs:
            f.write("vt %.5f %.5f\n" % t)
        for a, b, c in faces:
            f.write("f %d/%d %d/%d %d/%d\n" % (a + 1, a + 1, b + 1, b + 1, c + 1, c + 1))


def grid_faces(cols, rows):
    """Two triangles per cell of a (cols + 1) x (rows + 1) vertex grid, row-major."""
    faces = []
    for j in range(rows):
        for i in range(cols):
            a = j * (cols + 1) + i
            b, c, d = a + 1, a + cols + 1, a + cols + 2
            faces += [(a, c, b), (b, c, d)]
    return faces


def front(seg=96, rows=8, r=100.0, th0=30.0, th1=50.0):
    verts, uvs = [], []
    for j in range(rows + 1):
        v = j / rows
        th = math.radians(th0 + (th1 - th0) * v)
        for i in range(seg + 1):
            u = i / seg
            ph = 2 * math.pi * u
            verts.append((r * math.cos(th), r * math.sin(th) * math.cos(ph), r * math.sin(th) * math.sin(ph)))
            uvs.append((u, v))
    return verts, uvs, grid_faces(seg, rows)


def ring(seg=96, r0=80.0, r1=100.0):
    verts, uvs = [], []
    for j in range(2):
        rr = r0 + (r1 - r0) * j
        for i in range(seg + 1):
            u = i / seg
            ph = 2 * math.pi * u
            verts.append((0.0, rr * math.cos(ph), rr * math.sin(ph)))
            uvs.append((u, float(j)))
    return verts, uvs, grid_faces(seg, 1)


def spectral(n, beta, seed, lo=2.0):
    """Tileable noise: white noise shaped to a 1/f^beta spectrum (periodic by construction), 0..1."""
    rng = np.random.default_rng(seed)
    f = np.fft.fft2(rng.standard_normal((n, n)))
    ky = np.fft.fftfreq(n)[:, None] * n
    kx = np.fft.fftfreq(n)[None, :] * n
    k = np.sqrt(kx * kx + ky * ky)
    amp = np.where(k < lo, 0.0, 1.0 / np.maximum(k, 1.0) ** (beta / 2.0 + 0.5))
    a = np.real(np.fft.ifft2(f * amp))
    a = (a - a.mean()) / (a.std() + 1e-9)
    return a


def noise(n=512):
    billow = spectral(n, 2.4, 11)
    ridge = (1.0 - np.clip(np.abs(spectral(n, 2.8, 23)), 0, 1)) ** 3   # thin bright creases where it crosses 0
    grain = spectral(n, 1.2, 37, lo=8.0)

    def norm(a, lo, hi):
        lo_v, hi_v = np.percentile(a, lo), np.percentile(a, hi)
        return np.clip((a - lo_v) / (hi_v - lo_v), 0, 1)

    rgb = np.stack([norm(billow, 2, 98), norm(ridge, 5, 99.5), norm(grain, 2, 98)], axis=-1)
    return Image.fromarray((rgb * 255 + 0.5).astype(np.uint8), "RGB")


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "FxArt")
    os.makedirs(out, exist_ok=True)
    for name, make in (("SoundFront", front), ("SoundRing", ring)):
        v, t, f = make()
        write_obj(os.path.join(out, name + ".obj"), v, t, f)
        print("wrote %s: %d verts, %d tris" % (name, len(v), len(f)))
    noise().save(os.path.join(out, "SoundNoise.png"))
    print("wrote SoundNoise.png")
