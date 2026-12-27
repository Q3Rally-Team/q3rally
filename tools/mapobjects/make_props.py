#!/usr/bin/env python3
"""Generate the roadside object models (rally_prop_*) and their textures.

    python3 tools/mapobjects/make_props.py [--out baseq3r]

  models/mapobjects/q3r_props/
    haybale.md3          rectangular straw bale, 56 x 28 x 24, two twines
    haybale_round.md3    round bale lying on its side, 38 across, 30 wide,
                         net wrap; axis along y
    tyre.md3             single car tyre lying flat, 16 across, 5.5 high
    tyrestack.md3        four tyres stacked (22 high), slightly askew
    tyrestack_painted.md3  the same, painted red and white
    waterbarrier_red.md3, waterbarrier_white.md3
                         water-filled plastic barrier, 52 long, 14 wide,
                         22 high, Jersey profile, along x
    chevron_left.md3, chevron_right.md3
                         curve marker: red/white chevron board on a post
                         with a rubber foot, board faces +x, 34 high
    crate.md3            wooden crate, 20 cube, battens on the edges
    crate_plank.md3, crate_plank_broken.md3, crate_splinter.md3
                         debris the crate throws when it breaks
  plus textures (implicit shaders: the shader name is the texture path).

Origins are on the ground, the sizes match the boxes in the .script
templates next to the models (1 m is about 25 units, a car is 100 x 50).
Needs numpy.
"""
import argparse
import math
import os

import numpy as np

from meshlib import Mesh, box_uv, lathe, noise, place, rot_x, rot_z, write_md3, write_tga

D = "models/mapobjects/q3r_props/"


# ---------------------------------------------------------------- helpers

def extrude_x(mesh, side, cap, sec, x0, x1, u_scale, v_scale, caps=True):
    """Prism along x from a closed (y, z) polygon. Flat-shaded sides with
    u = x * u_scale, v = perimeter * v_scale; caps planar (y, z) * v_scale."""
    sec = [tuple(p) for p in sec]
    cy = sum(p[0] for p in sec) / len(sec)
    cz = sum(p[1] for p in sec) / len(sec)
    acc = 0.0
    for (y0, z0), (y1, z1) in zip(sec, sec[1:] + sec[:1]):
        ln = math.hypot(y1 - y0, z1 - z0)
        if ln < 1e-6:
            continue
        ny, nz = (z1 - z0) / ln, -(y1 - y0) / ln
        if ny * ((y0 + y1) / 2 - cy) + nz * ((z0 + z1) / 2 - cz) < 0:
            ny, nz = -ny, -nz
        n = (0, ny, nz)
        q = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z1), (x0, y1, z1)]
        st = [(x0 * u_scale, acc * v_scale), (x1 * u_scale, acc * v_scale),
              (x1 * u_scale, (acc + ln) * v_scale), (x0 * u_scale, (acc + ln) * v_scale)]
        mesh.add(side, q, [n] * 4, st, [(0, 1, 2), (0, 2, 3)])
        acc += ln
    if not caps:
        return
    for x, nx in ((x0, -1), (x1, 1)):
        verts = [(x, y, z) for y, z in sec] + [(x, cy, cz)]
        c = len(sec)
        tris = [(i, (i + 1) % c, c) for i in range(c)]
        st = [(y * v_scale * -nx, -z * v_scale) for _, y, z in verts]
        mesh.add(cap, verts, [(nx, 0, 0)] * len(verts), st, tris)


def chamfer_rect(y0, y1, z0, z1, c):
    return [(y0 + c, z0), (y1 - c, z0), (y1, z0 + c), (y1, z1 - c),
            (y1 - c, z1), (y0 + c, z1), (y0, z1 - c), (y0, z0 + c)]


def rounded_profile(r0, r1, z0, z1, c, steps=1):
    """Closed rounded rectangle in the (r, z) plane for lathe(): list of
    (r, z, nr, nz, v) going round once, v = 0..1 by arc length; plus the v
    of each section start (inner wall, bottom, outer, top)."""
    pts = []
    corners = [((r0 + c, z0 + c), math.pi), ((r1 - c, z0 + c), 1.5 * math.pi),
               ((r1 - c, z1 - c), 0.0), ((r0 + c, z1 - c), 0.5 * math.pi)]
    # start half way up the inner wall, go down
    pts.append((r0, (z0 + z1) / 2, -1.0, 0.0))
    for (cr, cz), a0 in corners:
        for k in range(steps + 1):
            a = a0 + 0.5 * math.pi * k / steps
            pts.append((cr + c * math.cos(a), cz + c * math.sin(a), math.cos(a), math.sin(a)))
    pts.append((r0, (z0 + z1) / 2, -1.0, 0.0))
    acc = [0.0]
    for (ra, za, _, _), (rb, zb, _, _) in zip(pts, pts[1:]):
        acc.append(acc[-1] + math.hypot(rb - ra, zb - za))
    tot = acc[-1]
    prof = [(r, z, nr, nz, a / tot) for (r, z, nr, nz), a in zip(pts, acc)]
    marks = [acc[1 + k * (steps + 1)] / tot for k in range(4)]
    return prof, marks


def tex(path, img):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    write_tga(path, (np.clip(img, 0, 1) * 255).astype(np.uint8))


def grid_uv(w, h):
    v, u = np.mgrid[0:h, 0:w]
    return (u + 0.5) / w, (v + 0.5) / h


def stripes_noise(w, h, freq, seed, axis=1):
    """Fine fibre streaks along one axis (tiling)."""
    rng = np.random.default_rng(seed)
    k = np.fft.rfftfreq(h if axis == 1 else w)
    spec = rng.standard_normal(len(k)) + 1j * rng.standard_normal(len(k))
    spec *= np.exp(-(k * (h if axis == 1 else w) / freq) ** 2)
    spec[0] = 0
    line = np.fft.irfft(spec, h if axis == 1 else w)
    line = (line - line.min()) / (np.ptp(line) + 1e-9)
    return np.repeat(line[:, None], w, 1) if axis == 1 else np.repeat(line[None, :], h, 0)


def rgb(*c):
    return np.array(c, float) / 255.0


# ---------------------------------------------------------------- straw bales

def make_haybale():
    m = Mesh()
    L, W, H, C = 28.0, 14.0, 24.0, 2.6
    sec = chamfer_rect(-W, W, 0, H, C)
    extrude_x(m, D + "straw_side", D + "straw_end", sec, -L, L, 1 / 56, 1 / 52)
    for xc in (-L / 2, L / 2):                    # twines
        ring = chamfer_rect(-W - 0.25, W + 0.25, -0.25, H + 0.25, C)
        extrude_x(m, D + "twine", D + "twine", ring, xc - 0.45, xc + 0.45, 1 / 4, 1 / 8, caps=False)
    return m


def make_haybale_round():
    m = Mesh()
    R, HW, C = 19.0, 15.0, 3.0
    segs = 20
    # local: axis along z, centred; afterwards turned to lie along y
    end_lo = [(0.0, -HW, 0, -1, 0.0), (R - C, -HW, 0, -1, 1.0)]
    end_hi = [(R - C, HW, 0, 1, 1.0), (0.0, HW, 0, 1, 0.0)]
    side = []
    n = 4
    for k in range(n + 1):                         # lower rounded edge
        a = -0.5 * math.pi + 0.5 * math.pi * k / n
        side.append((R - C + C * math.cos(a), -HW + C + C * math.sin(a), math.cos(a), math.sin(a)))
    for k in range(n + 1):                         # upper rounded edge
        a = 0.5 * math.pi * k / n
        side.append((R - C + C * math.cos(a), HW - C + C * math.sin(a), math.cos(a), math.sin(a)))
    acc = [0.0]
    for a, b in zip(side, side[1:]):
        acc.append(acc[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    side = [(r, z, nr, nz, a / acc[-1]) for (r, z, nr, nz), a in zip(side, acc)]

    def build(mm):
        lathe(mm, D + "bale_round_end", end_lo, segs, 1.0)
        lathe(mm, D + "bale_round_end", end_hi, segs, 1.0)
        lathe(mm, D + "bale_round_net", side, segs, 3.0)
    place(m, build, rot_x(math.pi / 2), (0, 0, R))
    return m


# ---------------------------------------------------------------- tyres

TYRE_R0, TYRE_R1, TYRE_H, TYRE_C = 4.6, 8.0, 5.5, 1.7
TYRE_PROF, TYRE_MARKS = rounded_profile(TYRE_R0, TYRE_R1, 0.0, TYRE_H, TYRE_C)


def add_tyre(m, shader, x, y, z, phase):
    prof = [(r, zz + z, nr, nz, v) for r, zz, nr, nz, v in TYRE_PROF]

    def build(mm):
        lathe(mm, shader, prof, 18, 1.0, phase=phase)
    place(m, build, None, (x, y, 0))


def make_tyre():
    m = Mesh()
    add_tyre(m, D + "tyre", 0, 0, 0, 0.0)
    return m


def make_tyrestack(painted):
    m = Mesh()
    rng = np.random.default_rng(7)
    for k in range(4):
        sh = D + ("tyre_red" if k % 2 == 0 else "tyre_white") if painted else D + "tyre"
        add_tyre(m, sh, rng.uniform(-0.5, 0.5), rng.uniform(-0.5, 0.5), k * TYRE_H, rng.uniform(0, 6.28))
    return m


# ---------------------------------------------------------------- water barrier

BARRIER_SEC = [(7.0, 0.0), (7.0, 3.0), (4.6, 9.0), (4.6, 19.0), (3.7, 21.4), (2.4, 22.0),
               (-2.4, 22.0), (-3.7, 21.4), (-4.6, 19.0), (-4.6, 9.0), (-7.0, 3.0), (-7.0, 0.0)]


def barrier_height(v):
    """Height (z) on the barrier's side for texture v (perimeter / 64, as extrude_x maps it)."""
    pts = BARRIER_SEC + BARRIER_SEC[:1]
    acc, zs = [0.0], [pts[0][1]]
    for (y0, z0), (y1, z1) in zip(pts, pts[1:]):
        acc.append(acc[-1] + math.hypot(y1 - y0, z1 - z0))
        zs.append(z1)
    return np.interp(v * 64.0, acc, zs)


def make_waterbarrier(colour):
    m = Mesh()
    half = 26.0
    extrude_x(m, D + "barrier_" + colour, D + "barrier_" + colour + "_end", BARRIER_SEC, -half, half,
              1 / 52, 1 / 64)
    # fill cap on the top
    cap = []
    for k in range(10):
        a = 2 * math.pi * k / 10
        cap.append((2.0 * math.cos(a), 2.0 * math.sin(a)))
    ring = [(-16 + px, py) for px, py in cap]
    verts, norms, st, tris = [], [], [], []
    for i, (px, py) in enumerate(ring):              # short cylinder 22 .. 22.9
        j = (i + 1) % len(ring)
        qx, qy = ring[j]
        b = len(verts)
        verts += [(px, py, 22.0), (qx, qy, 22.0), (qx, qy, 22.9), (px, py, 22.9)]
        nx, ny = (px + qx) / 2 + 16, (py + qy) / 2
        ln = math.hypot(nx, ny)
        norms += [(nx / ln, ny / ln, 0)] * 4
        st += [(0.9, 0.9), (0.95, 0.9), (0.95, 0.95), (0.9, 0.95)]
        tris += [(b, b + 1, b + 2), (b, b + 2, b + 3)]
    b = len(verts)
    verts += [(x, y, 22.9) for x, y in ring] + [(-16, 0, 22.9)]
    norms += [(0, 0, 1)] * (len(ring) + 1)
    st += [(0.92, 0.92)] * (len(ring) + 1)
    tris += [(b + i, b + (i + 1) % len(ring), b + len(ring)) for i in range(len(ring))]
    m.add(D + "barrier_cap", verts, norms, st, tris)
    return m


# ---------------------------------------------------------------- chevron board

def make_chevron(side):
    m = Mesh()
    box_uv(m, D + "rubber", (-6, -6, 0), (6, 6, 1.4), 1 / 24)
    box_uv(m, D + "post", (-0.7, -0.7, 1.4), (0.7, 0.7, 34), 1 / 16)
    box_uv(m, D + "board_back", (0.7, -10, 17), (1.2, 10, 33), 1 / 32, skip=("+x",))
    u0, u1 = (1.0, 0.0) if side == "right" else (0.0, 1.0)     # the texture points to -u
    q = [(1.2, -10, 17), (1.2, 10, 17), (1.2, 10, 33), (1.2, -10, 33)]
    m.add(D + "chevron", q, [(1, 0, 0)] * 4, [(u0, 1), (u1, 1), (u1, 0), (u0, 0)], [(0, 1, 2), (0, 2, 3)])
    return m


# ---------------------------------------------------------------- crate

def make_crate():
    m = Mesh()
    S, T = 10.0, 2.4
    box_uv(m, D + "crate_planks", (-S + 0.5, -S + 0.5, 0.5), (S - 0.5, S - 0.5, 2 * S - 0.5), 1 / 19)
    for a in (-1, 1):                                   # battens on all twelve edges
        for b in (-1, 1):
            ylo, yhi = (S - T, S) if a > 0 else (-S, -S + T)
            zlo, zhi = (2 * S - T, 2 * S) if b > 0 else (0, T)
            box_uv(m, D + "crate_frame", (-S, ylo, zlo), (S, yhi, zhi), 1 / 20)          # along x
            xlo, xhi = (S - T, S) if a > 0 else (-S, -S + T)
            box_uv(m, D + "crate_frame", (xlo, -S, zlo), (xhi, S, zhi), 1 / 20)          # along y
            box_uv(m, D + "crate_frame", (xlo, ylo, 0), (xhi, yhi, 2 * S), 1 / 20)       # upright
    return m


def make_plank(length):
    m = Mesh()
    box_uv(m, D + "crate_frame", (-length / 2, -1.8, -0.4), (length / 2, 1.8, 0.4), 1 / 20)
    return m


def make_splinter():
    m = Mesh()
    box_uv(m, D + "crate_frame", (-3, -0.6, -0.3), (3, 0.6, 0.3), 1 / 20)
    def build(mm):
        box_uv(mm, D + "crate_frame", (-2, -0.5, -0.3), (2, 0.5, 0.3), 1 / 20)
    place(m, build, rot_z(0.6), (0.5, 1.2, 0))
    return m


# ---------------------------------------------------------------- textures

def textures(out):
    t = os.path.join(out, D)
    S = 256
    u, v = grid_uv(S, S)
    fine = lambda seed, cells=64: noise(S, cells, seed)

    # straw: fibres along u (the bale's length), compressed flakes across
    fib = stripes_noise(S, S, 90, 1, axis=1)
    fib2 = stripes_noise(S, S, 30, 2, axis=1)
    flakes = 0.5 + 0.5 * np.sin(2 * math.pi * (u * 7 + 0.4 * noise(S, 4, 3)))
    base = 0.62 + 0.22 * fib + 0.10 * fib2 - 0.08 * flakes ** 6 - 0.10 * fine(4, 32)
    dark = np.clip(noise(S, 8, 5) - 0.6, 0, 1) * 0.5
    straw = np.dstack([0.93 * base - dark * 0.3, 0.78 * base - dark * 0.35, 0.40 * base - dark * 0.25])
    tex(os.path.join(t, "straw_side.tga"), straw)
    # cut ends: short stalk ends in all directions
    rng = np.random.default_rng(6)
    ends = 0.55 + 0.2 * fine(7, 64) + 0.1 * noise(S, 16, 8)
    yy, xx = np.mgrid[0:S, 0:S]
    for _ in range(2600):
        cx, cy = rng.integers(0, S, 2)
        r = rng.uniform(0.6, 1.3)
        d = ((xx - cx + S / 2) % S - S / 2) ** 2 + ((yy - cy + S / 2) % S - S / 2) ** 2
        ends = np.where(d < r * r, ends * rng.uniform(0.8, 1.18), ends)
    ends = np.clip(ends, 0, 1) - np.clip(noise(S, 8, 9) - 0.6, 0, 1) * 0.25
    tex(os.path.join(t, "straw_end.tga"), np.dstack([0.88 * ends, 0.72 * ends, 0.36 * ends]))
    # twine: orange sisal, twisted
    tw = 0.7 + 0.3 * np.sin(2 * math.pi * (u * 4 + v * 16))
    tex(os.path.join(t, "twine.tga"), np.dstack([0.95 * tw, 0.52 * tw, 0.12 * tw]))

    # round bale: end = spiral of rolled straw (u = angle, v = radius)
    rings = 0.5 + 0.5 * np.sin(2 * math.pi * (v * 22 + u * 1.0) + 1.5 * noise(S, 8, 10))
    endb = 0.55 + 0.25 * rings ** 2 + 0.12 * fine(11) - 0.15 * (1 - v) ** 3
    tex(os.path.join(t, "bale_round_end.tga"),
        np.dstack([0.90 * endb, 0.74 * endb, 0.38 * endb]))
    # side: straw under a pale green net wrap (diamond mesh)
    strw = 0.6 + 0.22 * stripes_noise(S, S, 80, 12, axis=0) + 0.1 * fine(13)
    col = np.dstack([0.92 * strw, 0.77 * strw, 0.40 * strw])
    d1 = np.abs(((u * 16 + v * 6) % 1.0) - 0.5)
    d2 = np.abs(((u * 16 - v * 6) % 1.0) - 0.5)
    net = np.clip(1 - np.minimum(d1, d2) * 30, 0, 1)
    netc = rgb(200, 225, 205)
    col = col * (1 - 0.85 * net[..., None]) + netc * 0.85 * net[..., None]
    tex(os.path.join(t, "bale_round_net.tga"), col)

    # tyre: one strip, v = 0..1 round the cross-section (inner, bottom, tread, top, inner)
    W, H = 256, 128
    tu, tv = grid_uv(W, H)
    m0, m1, m2, m3 = TYRE_MARKS
    rubber = 0.10 + 0.03 * noise(W, 16, 20)[:H] + 0.02 * noise(W, 64, 21)[:H]
    tread_zone = (tv > m1) & (tv < m2)
    tz = np.clip((tv - m1) / (m2 - m1), 0, 1)
    blocks = ((np.floor(tu * 48) % 2) * (np.abs(tz - 0.5) < 0.42)
              + (np.abs(tz - 0.5) < 0.05)) > 0
    tyre = rubber - np.where(tread_zone & blocks, 0.05, 0.0)
    wall = ((tv > m0) & (tv < m1)) | ((tv > m2) & (tv < m3))
    rib = wall & (np.abs(((tv - m0) % (m1 - m0 + 1e-9)) / (m1 - m0) - 0.55) < 0.03)
    tyre = tyre + np.where(rib, 0.04, 0.0)
    dust = np.clip(noise(W, 8, 22)[:H] - 0.55, 0, 1) * 0.25
    tyre_rgb = np.dstack([tyre + dust * 0.6, tyre + dust * 0.5, tyre + dust * 0.4])
    tex(os.path.join(t, "tyre.tga"), tyre_rgb)
    # painted tyres: paint on everything but the tread, worn at the edges
    wear = np.clip(noise(W, 32, 23)[:H] - 0.72, 0, 1) * 4
    for name, c in (("tyre_red", rgb(196, 30, 30)), ("tyre_white", rgb(232, 232, 226))):
        paint = (~tread_zone).astype(float) * (1 - np.clip(wear, 0, 1))
        shade = 0.85 + 0.15 * noise(W, 32, 24)[:H]
        img = tyre_rgb * (1 - paint[..., None]) + (c * shade[..., None]) * paint[..., None]
        tex(os.path.join(t, name + ".tga"), img)

    # water barrier: moulded plastic; side v runs round the profile, so paint by height
    z = barrier_height(v)
    for name, c in (("barrier_red", rgb(205, 34, 28)), ("barrier_white", rgb(236, 236, 230))):
        sh = 0.9 + 0.06 * noise(S, 8, 30) + 0.03 * fine(31)
        ridges = 1 - 0.08 * ((np.abs(z - 9.0) < 0.35) | (np.abs(z - 14.0) < 0.3) | (np.abs(z - 19.0) < 0.35))
        dirt = np.clip(1 - z / 7.0, 0, 1) ** 1.5 * (0.5 + 0.5 * noise(S, 8, 32))
        slots = (np.abs(((u * 2) % 1) - 0.5) < 0.17) & (z > 0.4) & (z < 2.4)   # forklift slots in the foot
        img = c * (sh * ridges)[..., None]
        img = img * (1 - 0.45 * dirt[..., None]) + rgb(90, 75, 55) * 0.45 * dirt[..., None]
        img = np.where(slots[..., None], img * 0.3, img)
        tex(os.path.join(t, name + ".tga"), img)
        endc = c * (0.88 + 0.06 * noise(S, 8, 33))[..., None]
        tex(os.path.join(t, name + "_end.tga"), endc)
    tex(os.path.join(t, "barrier_cap.tga"), np.dstack([np.full((64, 64), 0.85)] * 2 + [np.full((64, 64), 0.2)]))

    # chevron board: white with three red chevrons pointing to -u
    C2 = 256
    cu, cv = grid_uv(C2, C2)
    phase = (cu * 3 - np.abs(cv - 0.5) * 2.4) % 1.0
    red = (phase > 0.08) & (phase < 0.5)
    border = (cu < 0.03) | (cu > 0.97) | (cv < 0.04) | (cv > 0.96)
    img = np.where(red[..., None], rgb(210, 22, 22), rgb(245, 245, 240))
    img = np.where(border[..., None], rgb(245, 245, 240), img)
    img = img * (0.93 + 0.07 * noise(C2, 8, 40))[..., None]
    tex(os.path.join(t, "chevron.tga"), img)
    tex(os.path.join(t, "board_back.tga"), np.dstack([0.55 + 0.05 * noise(64, 4, 41)] * 3))
    tex(os.path.join(t, "post.tga"), np.dstack([0.45 + 0.08 * noise(64, 8, 42)] * 3))
    tex(os.path.join(t, "rubber.tga"), np.dstack([0.12 + 0.04 * noise(64, 8, 43)] * 3))

    # crate: planks with gaps and nails; frame: darker, rougher boards
    grain = np.sin(2 * math.pi * (v * 3 + 0.25 * noise(S, 4, 50)) * 9 + 6 * noise(S, 8, 51)) * 0.04
    board = np.floor(u * 5)
    tone = 0.88 + 0.12 * ((np.sin(board * 12.9898) * 43758.5453) % 1)
    gap = (np.abs((u * 5) % 1 - 0.5) > 0.47)
    wood = (0.62 + grain + 0.08 * fine(52)) * tone
    wood = np.where(gap, wood * 0.35, wood)
    img = np.dstack([0.85 * wood, 0.64 * wood, 0.40 * wood])
    nails = (np.abs((u * 5) % 1 - 0.5) < 0.04) & ((np.abs(v - 0.12) < 0.012) | (np.abs(v - 0.88) < 0.012))
    img = np.where(nails[..., None], rgb(70, 70, 75), img)
    tex(os.path.join(t, "crate_planks.tga"), img)
    fr = 0.48 + np.sin(2 * math.pi * (u * 2 + 0.3 * noise(S, 4, 53)) * 7) * 0.04 + 0.08 * fine(54)
    tex(os.path.join(t, "crate_frame.tga"), np.dstack([0.80 * fr, 0.58 * fr, 0.36 * fr]))


# ---------------------------------------------------------------- main

MODELS = [
    ("haybale", make_haybale),
    ("haybale_round", make_haybale_round),
    ("tyre", make_tyre),
    ("tyrestack", lambda: make_tyrestack(False)),
    ("tyrestack_painted", lambda: make_tyrestack(True)),
    ("waterbarrier_red", lambda: make_waterbarrier("red")),
    ("waterbarrier_white", lambda: make_waterbarrier("white")),
    ("chevron_left", lambda: make_chevron("left")),
    ("chevron_right", lambda: make_chevron("right")),
    ("crate", make_crate),
    ("crate_plank", lambda: make_plank(18.0)),
    ("crate_plank_broken", lambda: make_plank(10.5)),
    ("crate_splinter", make_splinter),
]


def main():
    ap = argparse.ArgumentParser()
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
    ap.add_argument("--out", default=os.path.join(root, "baseq3r"))
    a = ap.parse_args()
    os.makedirs(os.path.join(a.out, D), exist_ok=True)
    for name, fn in MODELS:
        surfs, nv, nt, mins, maxs = write_md3(os.path.join(a.out, D, name + ".md3"), D + name + ".md3", fn())
        print(f"{name:20s} {surfs} surf {nv:4d} verts {nt:4d} tris  "
              f"mins {mins.round(1).tolist()} maxs {maxs.round(1).tolist()}")
    textures(a.out)


if __name__ == "__main__":
    main()
