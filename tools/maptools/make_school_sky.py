"""The driving school's skies: a dry lake under four times of one day (env/q3r_school/<time>_*.jpg).

python3 tools/maptools/make_school_sky.py [size]   writes the six faces of each sky (default 1024)

One day at Dry Lake Proving Ground, a lesson a little later than the one before:

    morning    lessons 1, 2    clear and blue, a few small clouds
    noon       lessons 3, 4    the sun high, a pale washed-out horizon, heat
    afternoon  lessons 5 to 7  golden light from the west
    sunset     lesson 8        the sun on the horizon, red and violet

Every sky has the same mountains around the flat (the same ranges in the same directions, nearer
ranges darker than the far ones) and the pale floor of the dry lake below the horizon, so the
map's own floor and its haze meet the sky without a seam. The sun's direction here is the one
the map's sky shader gives to q3map_sun (SKIES below), so the shadows fall the right way.

Face layout as the renderer reads it (tr_sky.c, sky_texorder): rt looks along +X, lf -X, bk +Y,
ft -Y; image right is -Y, +Y, +X, -X for them; up and dn: image down is +X and -X, image right is -Y.
"""
from __future__ import annotations

import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'baseq3r' / 'env' / 'q3r_school'

# sun: azimuth (degrees, 0 = +X, 90 = +Y), elevation; colours as 0..1
SKIES = {
    'morning': dict(sun=(160, 32), zenith=(0.24, 0.47, 0.82), horizon=(0.82, 0.89, 0.96), glow=(1.0, 0.92, 0.78),
                    suncol=(1.0, 0.97, 0.90), floor=(0.84, 0.80, 0.73), clouds=0.22, cloudcol=(1.0, 1.0, 1.0),
                    haze=0.45),
    'noon': dict(sun=(120, 66), zenith=(0.20, 0.42, 0.78), horizon=(0.90, 0.92, 0.92), glow=(1.0, 0.98, 0.92),
                 suncol=(1.0, 1.0, 0.96), floor=(0.90, 0.86, 0.79), clouds=0.10, cloudcol=(1.0, 1.0, 1.0),
                 haze=0.70),
    'afternoon': dict(sun=(-60, 24), zenith=(0.24, 0.43, 0.76), horizon=(0.94, 0.86, 0.70),
                      glow=(1.0, 0.82, 0.52), suncol=(1.0, 0.88, 0.66), floor=(0.86, 0.76, 0.62), clouds=0.26,
                      cloudcol=(1.0, 0.92, 0.80), haze=0.55),
    'sunset': dict(sun=(195, 4), zenith=(0.30, 0.34, 0.58), horizon=(1.0, 0.66, 0.42), glow=(1.0, 0.50, 0.22),
                   suncol=(1.0, 0.62, 0.32), floor=(0.80, 0.62, 0.50), clouds=0.30, cloudcol=(1.0, 0.62, 0.46),
                   haze=0.50),
}

# the ranges around the flat: (elevation of the highest peaks in degrees, roughness, distance 0 near .. 1 far)
RANGES = [(8.0, 1.0, 1.0), (5.0, 1.3, 0.6), (2.4, 1.6, 0.3)]


def rng_noise(shape, seed):
    return np.random.default_rng(seed).random(shape)


def periodic_fbm(a, octaves, seed, base=6):
    """1D fractal noise over the azimuth a (radians), periodic around the circle."""
    out = np.zeros_like(a)
    amp, total = 1.0, 0.0
    for o in range(octaves):
        n = base * 2 ** o
        vals = rng_noise(n, seed + o)
        x = (a / (2 * math.pi) % 1.0) * n
        i = np.floor(x).astype(int)
        f = x - i
        f = f * f * (3 - 2 * f)
        out += amp * (vals[i % n] * (1 - f) + vals[(i + 1) % n] * f)
        total += amp
        amp *= 0.5
    return out / total


def fbm2(x, y, octaves, seed):
    """2D value noise, tiling every 64 cells."""
    out = np.zeros_like(x)
    amp, total = 1.0, 0.0
    for o in range(octaves):
        grid = rng_noise((64, 64), seed + 17 * o)
        s = 2 ** o
        xs, ys = x * s, y * s
        i, j = np.floor(xs).astype(int), np.floor(ys).astype(int)
        fx, fy = xs - i, ys - j
        fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
        g = lambda di, dj: grid[(i + di) % 64, (j + dj) % 64]
        v = (g(0, 0) * (1 - fx) + g(1, 0) * fx) * (1 - fy) + (g(0, 1) * (1 - fx) + g(1, 1) * fx) * fy
        out += amp * v
        total += amp
        amp *= 0.5
    return out / total


def face_dirs(face, n):
    """Unit view directions for every pixel of a face (row 0 at the top)."""
    c = (np.arange(n) + 0.5) / n * 2 - 1
    s, t = np.meshgrid(c, -c)          # s: image right, t: image up
    one = np.ones_like(s)
    v = {'rt': (one, -s, t), 'lf': (-one, s, t), 'bk': (s, one, t), 'ft': (-s, -one, t),
         'up': (-t, -s, one), 'dn': (t, -s, -one)}[face]
    v = np.stack(v, -1)
    return v / np.linalg.norm(v, axis=-1, keepdims=True)


def render(d, sky):
    x, y, z = d[..., 0], d[..., 1], d[..., 2]
    el = np.degrees(np.arcsin(np.clip(z, -1, 1)))
    az = np.arctan2(y, x)
    saz, sel = map(math.radians, sky['sun'])
    sun = np.array([math.cos(sel) * math.cos(saz), math.cos(sel) * math.sin(saz), math.sin(sel)])
    cosang = np.clip(d @ sun, -1, 1)
    ang = np.degrees(np.arccos(cosang))
    zen, hor, glow, sc = (np.array(sky[k]) for k in ('zenith', 'horizon', 'glow', 'suncol'))

    # the sky: from the horizon colour up to the zenith, brighter and warmer towards the sun
    h = np.clip(el / 90, 0, 1)[..., None]
    col = hor + (zen - hor) * (1 - (1 - h) ** 3.2)
    near = np.exp(-ang / 28)[..., None]
    col = col + glow * near * 0.55 * (1 - h * 0.6)
    col = col + glow * np.exp(-ang / 6)[..., None] * 0.5
    low = np.exp(-np.maximum(el, 0) / 5)[..., None]                  # a bright hazy band on the horizon
    col = col * (1 - low * 0.25) + hor * low * 0.25 + glow * low * np.exp(-ang / 70)[..., None] * 0.25

    # clouds on a plane above: thin, fading out towards the horizon
    up = np.maximum(z, 0.02)
    px, py = x / up * 1.6 + 7.3, y / up * 1.6 + 3.1
    dens = fbm2(px * 2.0, py * 2.0, 6, 11)
    dens = np.clip((dens - (0.70 - sky['clouds'] * 0.3)) * 5.0, 0, 1) * np.clip((el - 1.5) / 14, 0, 1)
    stretch = fbm2(px * 6, py * 1.5, 3, 5)
    dens = dens * (0.6 + 0.4 * stretch)
    lit = np.array(sky['cloudcol']) * (0.82 + 0.35 * near)
    col = col * (1 - dens[..., None] * 0.85) + lit * dens[..., None] * 0.85

    # the sun's disc
    disc = np.clip((0.9 - ang) / 0.25, 0, 1)[..., None]
    col = col * (1 - disc) + (sc * 1.3) * disc

    # the mountains, far to near: each range lies over the one behind it
    for k, (peak, rough, far) in enumerate(RANGES):
        macro = periodic_fbm(az, 3, 100 + 10 * k, base=4 + 2 * k)
        detail = periodic_fbm(az, 6, 200 + 10 * k, base=40 + 20 * k)
        detail = 1 - np.abs(detail * 2 - 1)                           # ridged: sharp crests
        lift = np.clip((macro - 0.28) / 0.5, 0, None)
        ridge = (lift ** 1.4 + lift * (detail - 0.5) * 0.5 * rough) * peak
        # a few gaps where the flat runs out to the horizon
        gaps = periodic_fbm(az, 3, 300 + k, base=3)
        ridge = ridge * np.clip((gaps - 0.25) * 5, 0, 1)
        inside = (el < ridge) & (el > -0.05)
        # lit side towards the sun's azimuth, a bit of rock texture
        slope = periodic_fbm(az + 0.003, 6, 200 + 10 * k, base=40 + 20 * k) - periodic_fbm(az - 0.003, 6, 200 + 10 * k,
                                                                                            base=40 + 20 * k)
        facing = np.clip(0.55 + np.cos(az - saz) * 0.2 + slope * 6 * np.sign(np.sin(az - saz)), 0.15, 1.0)
        rock = fbm2(az * 30, el * 0.6, 4, 50 + k)
        base = np.array([0.55, 0.47, 0.42]) * (0.55 + 0.45 * facing[..., None]) * (0.85 + 0.3 * rock[..., None])
        base = base * (0.6 + 0.4 * np.array(sky['suncol']))
        mist = 0.38 + 0.42 * far                                       # far ranges sink into the haze
        mist = mist * (0.6 + 0.4 * sky['haze'] / 0.7)
        mist = mist + (1 - mist) * np.exp(-np.maximum(el, 0) / 0.6) * 0.5    # their feet in the haze
        mist = mist[..., None]
        mcol = base * (1 - mist) + hor * mist
        col = np.where(inside[..., None], mcol, col)

    # the dry lake below the horizon: pale, into the haze at the horizon
    fl = np.array(sky['floor'])
    below = el < -0.05
    depth = np.clip(-el / 12, 0, 1)[..., None]
    floor = hor * (1 - depth) + fl * depth * (0.85 + 0.15 * near)
    col = np.where(below[..., None], floor, col)
    return np.clip(col, 0, 1)


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 1024
    OUT.mkdir(parents=True, exist_ok=True)
    for name, sky in SKIES.items():
        for face in ('rt', 'bk', 'lf', 'ft', 'up', 'dn'):
            img = render(face_dirs(face, n), sky)
            Image.fromarray((img * 255 + 0.5).astype(np.uint8)).save(OUT / f'{name}_{face}.jpg', quality=90)
        print(name)


if __name__ == '__main__':
    main()
