#!/usr/bin/env python3
"""Props for q3r_funland "Funland": models and their textures.

    python3 tools/maptools/make_funland_models.py [--out baseq3r]

Everything is generated here (own content, GPL like the game).

  models/mapobjects/q3r_funland/
    bumpercar_<colour>.md3   bumper car, 72 x 48, colours red, blue, yellow, green.
                             Centred on its collision box (-36 -24 -14 .. 36 24 14) for
                             rally_scripted_object with physics "dynamic"; the
                             antenna (to z 70) is not part of the box.
    ferris_wheel.md3         ferris wheel at HALF size (radius 280, draw with modelscale 2):
                             axle along x, middle at the origin, 16 gondola pivots at
                             angles 0, 22.5, ... in the y-z plane. For misc_ferris_wheel.
    ferris_gondola_<n>.md3   gondola, n = 1..4 (red, green, blue, yellow); hangs from its
                             origin (the pivot), 134 deep and 90 across.
Shaders: ferris_bulb (glowing bulbs) is in scripts/q3r_funland.shader.
Needs numpy and Pillow.
"""
from __future__ import annotations

import argparse
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "koth"))
sys.path.insert(0, HERE)
from make_koth_models import Mesh, noise, write_md3  # noqa: E402
from make_figure8_models import box, beam, quad  # noqa: E402

DIR = "models/mapobjects/q3r_funland"
COLOURS = {"red": (196, 40, 34), "blue": (36, 84, 176), "yellow": (236, 186, 30), "green": (40, 150, 74)}
BOX = (36.0, 24.0, 14.0)     # half extents of the collision box


def paint_tex(rgb, seed, number):
    """Glossy paint with a chrome stripe, a white number disc and scuffs."""
    rnd = np.random.default_rng(seed)
    img = np.ones((128, 128, 3)) * np.array(rgb, float)
    img *= 0.92 + 0.10 * noise(128, 6, seed)[..., None]
    img[54:66, :, :] = (205, 205, 200)
    im = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    for _ in range(9):                                  # scuffs from years of bumping
        x, y = rnd.integers(0, 128, 2)
        d.line([x, y, x + rnd.integers(-18, 18), y + rnd.integers(-4, 4)], fill=(150, 150, 150), width=1)
    d.ellipse([84, 12, 116, 44], fill=(240, 236, 226))
    d.text((92, 18), str(number), fill=(30, 30, 30))
    return im.filter(ImageFilter.GaussianBlur(0.4))


def rubber_tex(seed):
    img = np.ones((64, 64, 3)) * 34 * (0.85 + 0.3 * noise(64, 8, seed)[..., None])
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))


def seat_tex(seed):
    img = np.ones((64, 64, 3)) * np.array((70, 40, 34), float)
    img *= 0.8 + 0.3 * noise(64, 6, seed)[..., None]
    img[::8, :, :] *= 0.7                               # stitched seams
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))


def chrome_tex():
    g = np.linspace(120, 235, 64)[None, :, None] * np.ones((64, 64, 3))
    return Image.fromarray(np.clip(g, 0, 255).astype(np.uint8))


def bumpercar(colour):
    m = Mesh()
    base = -BOX[2]                                       # the model's floor
    P = f"{DIR}/bumpercar_{colour}"
    R = f"{DIR}/bumpercar_rubber"
    S = f"{DIR}/bumpercar_seat"
    C = f"{DIR}/bumpercar_chrome"
    # chassis plate and the thick rubber ring round it (rounded with an octagon)
    box(m, R, (-34, -22, base), (34, 22, base + 6))
    ring = [(36, 0), (32, 20), (20, 24), (-20, 24), (-32, 20), (-36, 0), (-32, -20), (-20, -24), (20, -24), (32, -20)]
    for k in range(len(ring)):
        (x0, y0), (x1, y1) = ring[k], ring[(k + 1) % len(ring)]
        z0, z1 = base + 4, base + 16
        n = np.array((y1 - y0, -(x1 - x0), 0.0))
        n = tuple(n / np.linalg.norm(n))
        quad(m, R, [(x0, y0, z0), (x1, y1, z0), (x1, y1, z1), (x0, y0, z1)], n,
             [(0, 0), (1, 0), (1, 0.25), (0, 0.25)])
    top = [(x * 0.9, y * 0.9) for x, y in ring]
    for k in range(len(ring)):                           # top of the ring slopes inwards
        (x0, y0), (x1, y1) = ring[k], ring[(k + 1) % len(ring)]
        (a0, b0), (a1, b1) = top[k], top[(k + 1) % len(top)]
        quad(m, R, [(x0, y0, base + 16), (x1, y1, base + 16), (a1, b1, base + 18), (a0, b0, base + 18)], (0, 0, 1),
             [(0, 0), (1, 0), (1, 0.1), (0, 0.1)])
    # the painted tub, higher at the back, with a rounded nose
    box(m, P, (-28, -19, base + 16), (22, 19, base + 26), uv=64.0)
    box(m, P, (-30, -19, base + 26), (-12, 19, base + 40), uv=64.0)       # back
    for k in range(6):                                                   # nose: a half disc
        a0, a1 = -math.pi / 2 + math.pi * k / 6, -math.pi / 2 + math.pi * (k + 1) / 6
        p0 = (22 + 10 * math.cos(a0), 19 * math.sin(a0))
        p1 = (22 + 10 * math.cos(a1), 19 * math.sin(a1))
        n = (math.cos((a0 + a1) / 2), math.sin((a0 + a1) / 2), 0)
        quad(m, P, [(p0[0], p0[1], base + 16), (p1[0], p1[1], base + 16), (p1[0], p1[1], base + 28),
                    (p0[0], p0[1], base + 28)], n, [(0, 0.4), (0.2, 0.4), (0.2, 0.6), (0, 0.6)])
        m.add(P, [(22, 0, base + 28), (p0[0], p0[1], base + 28), (p1[0], p1[1], base + 28)], [(0, 0, 1)] * 3,
              [(0.5, 0.5), (0.4, 0.4), (0.6, 0.4)], [(0, 1, 2)])
    # seat and dashboard
    box(m, S, (-12, -15, base + 26), (2, 15, base + 30))
    box(m, S, (-14, -15, base + 30), (-10, 15, base + 46))
    box(m, P, (8, -15, base + 26), (22, 15, base + 33))
    beam(m, C, (10, 0, base + 33), (4, 0, base + 41), 3)                 # steering column
    for k in range(8):                                                   # wheel
        a0, a1 = 2 * math.pi * k / 8, 2 * math.pi * (k + 1) / 8
        beam(m, R, (3 + 2 * math.sin(a0), 7 * math.cos(a0), base + 41 + 7 * math.sin(a0) * 0.3),
             (3 + 2 * math.sin(a1), 7 * math.cos(a1), base + 41 + 7 * math.sin(a1) * 0.3), 2)
    # the antenna pole that once took current from the ceiling net
    beam(m, C, (-24, 0, base + 40), (-24, 0, base + 84), 3)
    box(m, C, (-26, -2, base + 84), (-22, 2, base + 87))
    return m


def ring_tube(m, shader, x, r, half_w, half_d, segs, v_rep=8.0):
    """Square-section ring round the x axis: radius r, half width along x half_w,
    half depth (radial) half_d."""
    for k in range(segs):
        a0, a1 = 2 * math.pi * k / segs, 2 * math.pi * (k + 1) / segs
        c0, s0, c1, s1 = math.cos(a0), math.sin(a0), math.cos(a1), math.sin(a1)
        u0, u1 = k / segs * v_rep, (k + 1) / segs * v_rep
        for rr, sgn in ((r + half_d, 1), (r - half_d, -1)):          # outer and inner faces
            pts = [(x - half_w, rr * c0, rr * s0), (x + half_w, rr * c0, rr * s0),
                   (x + half_w, rr * c1, rr * s1), (x - half_w, rr * c1, rr * s1)]
            n = (0, sgn * math.cos((a0 + a1) / 2), sgn * math.sin((a0 + a1) / 2))
            quad(m, shader, pts, n, [(0, u0), (0.25, u0), (0.25, u1), (0, u1)])
        for xx, sgn in ((x + half_w, 1), (x - half_w, -1)):            # the two flat sides
            pts = [(xx, (r - half_d) * c0, (r - half_d) * s0), (xx, (r + half_d) * c0, (r + half_d) * s0),
                   (xx, (r + half_d) * c1, (r + half_d) * s1), (xx, (r - half_d) * c1, (r - half_d) * s1)]
            quad(m, shader, pts, (sgn, 0, 0), [(0, u0), (0.25, u0), (0.25, u1), (0, u1)])


def cylinder_x(m, shader, x0, x1, r, segs=16, caps=True):
    for k in range(segs):
        a0, a1 = 2 * math.pi * k / segs, 2 * math.pi * (k + 1) / segs
        pts = [(x0, r * math.cos(a0), r * math.sin(a0)), (x1, r * math.cos(a0), r * math.sin(a0)),
               (x1, r * math.cos(a1), r * math.sin(a1)), (x0, r * math.cos(a1), r * math.sin(a1))]
        n = (0, math.cos((a0 + a1) / 2), math.sin((a0 + a1) / 2))
        quad(m, shader, pts, n, [(k / segs, 0), ((k + 1) / segs, 0), ((k + 1) / segs, 1), (k / segs, 1)])
        if caps:
            for xx, sgn in ((x0, -1), (x1, 1)):
                m.add(shader, [(xx, 0, 0), (xx, r * math.cos(a0), r * math.sin(a0)), (xx, r * math.cos(a1), r * math.sin(a1))],
                      [(sgn, 0, 0)] * 3, [(0.5, 0.5), (0.5 + 0.5 * math.cos(a0), 0.5 + 0.5 * math.sin(a0)),
                                          (0.5 + 0.5 * math.cos(a1), 0.5 + 0.5 * math.sin(a1))], [(0, 1, 2)])


def ferris_wheel():
    """Half size: radius 280; the map draws it with modelscale 2."""
    m = Mesh()
    ST = f"{DIR}/ferris_steel"
    HB = f"{DIR}/ferris_hub"
    BU = f"{DIR}/ferris_bulb"
    R, X = 280.0, 24.0
    for x in (-X, X):
        ring_tube(m, ST, x, R, 4, 6, 48)                 # outer rim
        ring_tube(m, ST, x, 170, 2.5, 3.5, 32, 4)        # inner stiffening ring
        for k in range(16):                              # spokes, slightly tangential like cables
            a = 2 * math.pi * k / 16
            b = a + (0.10 if x > 0 else -0.10)
            beam(m, ST, (x * 0.6, 26 * math.cos(b), 26 * math.sin(b)),
                 (x, (R - 6) * math.cos(a), (R - 6) * math.sin(a)), 2.4)
        for k in range(48):                              # bulbs round the outer rim
            a = 2 * math.pi * (k + 0.5) / 48
            cy, cz = (R + 7.5) * math.cos(a), (R + 7.5) * math.sin(a)
            box(m, BU, (x - 2, cy - 2, cz - 2), (x + 2, cy + 2, cz + 2))
    cylinder_x(m, HB, -34, 34, 26)                       # hub
    cylinder_x(m, HB, -42, 42, 9, 10)                    # axle stub
    for k in range(16):                                  # cross beams and pivot pins at the gondolas
        a = 2 * math.pi * k / 16
        cy, cz = R * math.cos(a), R * math.sin(a)
        beam(m, ST, (-X - 4, cy, cz), (X + 4, cy, cz), 4)
        beam(m, HB, (-X - 8, cy, cz), (-X - 4, cy, cz), 3)
        beam(m, HB, (X + 4, cy, cz), (X + 8, cy, cz), 3)
    return m


def ferris_gondola(n):
    """Hangs from its origin; full scale (96 deep, 64 across)."""
    m = Mesh()
    PA = f"{DIR}/ferris_gondola_{n}"
    CH = f"{DIR}/bumpercar_chrome"
    FL = f"{DIR}/bumpercar_seat"
    oct_ = [(30 * math.cos(math.pi / 8 + k * math.pi / 4), 30 * math.sin(math.pi / 8 + k * math.pi / 4)) for k in range(8)]

    def band(z0, z1, scale0, scale1, shader, v0=0.0, v1=1.0, inward=False):
        for k in range(8):
            (x0, y0), (x1, y1) = oct_[k], oct_[(k + 1) % 8]
            pts = [(x0 * scale0, y0 * scale0, z0), (x1 * scale0, y1 * scale0, z0),
                   (x1 * scale1, y1 * scale1, z1), (x0 * scale1, y0 * scale1, z1)]
            n = np.cross(np.subtract(pts[1], pts[0]), np.subtract(pts[3], pts[0]))
            n = n / np.linalg.norm(n)
            if (np.dot(n, (x0 + x1, y0 + y1, 0)) < 0) != inward:
                n = -n
            quad(m, shader, pts, tuple(n), [(k / 8, v0), ((k + 1) / 8, v0), ((k + 1) / 8, v1), (k / 8, v1)])

    def disc(z, scale, shader, up):
        for k in range(8):
            (x0, y0), (x1, y1) = oct_[k], oct_[(k + 1) % 8]
            m.add(shader, [(0, 0, z), (x0 * scale, y0 * scale, z), (x1 * scale, y1 * scale, z)],
                  [(0, 0, 1 if up else -1)] * 3, [(0.5, 0.5), (0.5 + x0 / 64, 0.5 + y0 / 64), (0.5 + x1 / 64, 0.5 + y1 / 64)],
                  [(0, 1, 2)])
    # hanger: a yoke from the pivot to the roof
    for sy in (-1, 1):
        beam(m, CH, (0, sy * 6, 0), (0, sy * 20, -22), 2.5)
    box(m, CH, (-3, -7, -3), (3, 7, 3))
    # roof: a flat cone with an eave
    band(-30, -22, 1.18, 0.35, PA, 0.0, 0.2)
    disc(-22, 0.35, PA, True)
    band(-33, -30, 1.18, 1.18, PA, 0.2, 0.3)
    disc(-33, 1.18, PA, False)
    # window posts between roof and parapet
    for x, y in oct_:
        beam(m, CH, (x * 0.97, y * 0.97, -33), (x * 0.97, y * 0.97, -66), 2.2)
    # parapet (painted) and the floor, open in between
    band(-96, -66, 1.0, 1.0, PA, 0.4, 1.0)
    band(-96, -66, 0.86, 0.86, PA, 0.4, 1.0, inward=True)  # inner skin
    for k in range(8):                                    # top rim of the parapet: a ring
        (x0, y0), (x1, y1) = oct_[k], oct_[(k + 1) % 8]
        quad(m, PA, [(x0 * 0.86, y0 * 0.86, -66), (x1 * 0.86, y1 * 0.86, -66), (x1, y1, -66), (x0, y0, -66)],
             (0, 0, 1), [(k / 8, 0.38), ((k + 1) / 8, 0.38), ((k + 1) / 8, 0.4), (k / 8, 0.4)])
    disc(-96, 1.0, PA, False)
    disc(-90, 0.86, FL, True)                             # floor inside
    box(m, FL, (-6, -20, -90), (6, 20, -78))              # bench
    for pieces in m.parts.values():                       # built at 96 deep, used 40 % bigger
        for i, (V, N, S, T) in enumerate(pieces):
            pieces[i] = (V * GONDOLA_SCALE, N, S, T)
    return m


def gondola_tex(rgb, seed):
    img = np.ones((128, 128, 3)) * np.array(rgb, float)
    img *= 0.88 + 0.16 * noise(128, 6, seed)[..., None]
    img[96:104, :, :] = (230, 220, 190)                   # cream stripe on the parapet
    img[:24, :, :] *= 0.85
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))


def steel_tex(seed, rgb=(226, 224, 216)):
    img = np.ones((64, 64, 3)) * np.array(rgb, float)
    img *= 0.86 + 0.18 * noise(64, 5, seed)[..., None]
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))


GONDOLA_SCALE = 1.4
GONDOLAS = ((196, 44, 36), (40, 140, 70), (40, 84, 176), (232, 182, 30))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(HERE, "..", "..", "baseq3r"))
    out = os.path.abspath(ap.parse_args().out)
    os.makedirs(os.path.join(out, DIR), exist_ok=True)
    for i, (name, rgb) in enumerate(COLOURS.items()):
        paint_tex(rgb, 40 + i, i + 3).save(os.path.join(out, DIR, f"bumpercar_{name}.jpg"), quality=92)
    rubber_tex(7).save(os.path.join(out, DIR, "bumpercar_rubber.jpg"), quality=92)
    seat_tex(8).save(os.path.join(out, DIR, "bumpercar_seat.jpg"), quality=92)
    chrome_tex().save(os.path.join(out, DIR, "bumpercar_chrome.jpg"), quality=92)
    for name in COLOURS:
        path = os.path.join(out, DIR, f"bumpercar_{name}.md3")
        write_md3(path, f"bumpercar_{name}", bumpercar(name))
        print("wrote", path)
    steel_tex(11).save(os.path.join(out, DIR, "ferris_steel.jpg"), quality=92)
    steel_tex(12, (120, 118, 112)).save(os.path.join(out, DIR, "ferris_hub.jpg"), quality=92)
    Image.new("RGB", (16, 16), (255, 230, 170)).save(os.path.join(out, DIR, "ferris_bulb.jpg"), quality=95)
    path = os.path.join(out, DIR, "ferris_wheel.md3")
    write_md3(path, "ferris_wheel", ferris_wheel())
    print("wrote", path)
    for n, rgb in enumerate(GONDOLAS, 1):
        gondola_tex(rgb, 60 + n).save(os.path.join(out, DIR, f"ferris_gondola_{n}.jpg"), quality=92)
        path = os.path.join(out, DIR, f"ferris_gondola_{n}.md3")
        write_md3(path, f"ferris_gondola_{n}", ferris_gondola(n))
        print("wrote", path)


if __name__ == "__main__":
    main()
