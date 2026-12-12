#!/usr/bin/env python3
"""Generate q3r_funland "Funland": deathmatch in an abandoned amusement park.

Stage 1: the playable layout, all brushwork with the map's own shader
(scripts/q3r_funland.shader, three generated textures). Props, signs and
string lights come in stage 2.

- The park is 4352 square (inner half 2176). Round it runs the dry log flume:
  a concrete channel 352 wide along the park wall. On every side it dips
  128 deep (ramps of 600, 12 degrees), the corners lie at ground level: a
  fast lower lap with ways in and out at every corner, turbos in the dips.
- Middle: plaza with a carousel (solid base, the roof turns above car height).
- South: the main avenue from the entrance gate to the plaza, stalls as cover.
- North: the ferris wheel (func_rotating) over the north lane; cars drive
  underneath between its legs. Mega health under it.
- West: the bumper car hall (roof on posts, a low rail with three ways in).
- East: the roller coaster station as an elevated deck (256 high, ramps of
  16 degrees) right at the flume; the railgun on it, posts underneath.
- North-west: the splash pool, a dry bowl (160 deep, 28 degrees), rockets.
- North-east: the ghost train, a dark U to drive through, quad at the back.
- South-west: the shooting gallery (plasma). South-east: the food stalls
  (flamethrower, mines).

Writes baseq3r/maps/q3r_funland.map, scripts/q3r_funland.shader and .arena,
textures/q3r_funland/ and docs/maps/funland/ (layout and validation).
Run with Python 3 + numpy + scipy + Pillow.
"""
from __future__ import annotations

import json
import math
import random
from pathlib import Path

import numpy as np
from scipy.spatial import ConvexHull

ROOT = Path(__file__).resolve().parents[2]
NAME = "q3r_funland"
TEX = "q3r_funland/"
DETAIL = 134217728

I = 2176.0              # inner half of the park
CW = 352.0              # flume width
FO = I + CW             # outer edge of the flume = park wall
WALL_T, WALL_H = 64.0, 320.0
BASE = -192.0           # bottom of the ground brushes
DIP = -128.0            # flume floor in the dips
FLAT, RAMP_END = 1700.0, 1100.0    # along a side: flat from the corner to 1700, ramp down to 1100
SKY = 3328.0            # half size of the sky box
SKY_TOP = 3072.0

WHEEL = (0.0, 1500.0, 820.0)       # ferris wheel axle
WHEEL_R = 560.0
COASTER_X = (1800.0, 2152.0)
DECK, DECK_T = 256.0, 24.0
DECK_Y, RAMP_Y = 450.0, 1350.0
BOWL_C, BOWL_H, BOWL_F, BOWL_D = (-1300.0, 1350.0), 460.0, 160.0, 160.0
HALL = (-1900.0, -860.0, -576.0, 576.0)
GHOST = (720.0, 1500.0, 960.0, 1760.0)
SUN_YAW, SUN_ELEV = 200, 22

BRUSHES, ENTITIES, SOLIDS, FOOT = [], [], [], []
OUT = BRUSHES           # where brushes go (the world or a brush entity)


# ---------------------------------------------------------------- brush basics

def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def plane(normal, point):
    up = (1, 0, 0) if abs(normal[0]) < 1e-9 and abs(normal[1]) < 1e-9 else (0, 0, 1)
    t1 = cross(up, normal)
    t2 = cross(normal, t1)
    size = max(abs(c) for c in t1 + t2)
    return (point, tuple(p + c * 128 / size for p, c in zip(point, t2)),
            tuple(p + c * 128 / size for p, c in zip(point, t1)))


def num(v):
    s = f"{v:.4f}".rstrip("0").rstrip(".")
    return s if s not in ("", "-0") else "0"


def face(points, material, detail=True, tex="0 0 0 0.5 0.5"):
    p = " ".join("( %s )" % " ".join(num(v) for v in xyz) for xyz in points)
    return f"{p} {material} {tex} {DETAIL if detail else 0} 0 0"


def hull(points, top, side=None, bot="common/caulk", detail=True, solid=True):
    """Convex brush round the points. Faces up get top, down bot, the rest side."""
    pts = np.array(points, dtype=float)
    h = ConvexHull(pts)
    uniq = []
    for eq in h.equations:
        n, d = eq[:3] / np.linalg.norm(eq[:3]), float(-eq[3]) / np.linalg.norm(eq[:3])
        if not any(np.allclose(n, m, atol=1e-5) and abs(d - e) < 0.05 for m, e in uniq):
            uniq.append((n, d))
    faces, solid_planes = [], []
    for n, d in uniq:
        n = tuple(float(c) for c in n)
        p = tuple(c * d for c in n)
        mat = top if n[2] > 0.7 else bot if n[2] < -0.7 else (side or top)
        faces.append(face(plane(n, p), TEX + mat if "/" not in mat else mat, detail))
        solid_planes.append((n, d))
    OUT.append("{\n" + "\n".join(faces) + "\n}")
    if solid and OUT is BRUSHES:
        SOLIDS.append(solid_planes)
        z = pts[:, 2]
        FOOT.append((pts[:, :2], float(z.max()), top))


def box(x0, y0, z0, x1, y1, z1, top, side=None, bot="common/caulk", **kw):
    hull([(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)], top, side, bot, **kw)


def prism(xy, z0, z1, top, side=None, bot="common/caulk", **kw):
    hull([(x, y, z) for x, y in xy for z in (z0, z1)], top, side, bot, **kw)


def ngon(cx, cy, r, n, phase=0.0):
    return [(cx + r * math.cos(phase + 2 * math.pi * k / n), cy + r * math.sin(phase + 2 * math.pi * k / n))
            for k in range(n)]


def beam(a, b, w, mat, **kw):
    """Square beam w wide from point a to point b (any direction)."""
    d = np.subtract(b, a)
    d = d / np.linalg.norm(d)
    u = np.cross(d, (0, 0, 1)) if abs(d[2]) < 0.9 else np.cross(d, (1, 0, 0))
    u = u / np.linalg.norm(u)
    v = np.cross(d, u)
    pts = [tuple(np.add(p, s * w / 2 * u + t * w / 2 * v)) for p in (a, b) for s in (-1, 1) for t in (-1, 1)]
    hull(pts, mat, **kw)


def entity(classname, x, y, z, **keys):
    fields = {"classname": classname, "origin": f"{num(x)} {num(y)} {num(z)}", **keys}
    ENTITIES.append(fields)
    return fields


def brush_entity(classname, **keys):
    """Start a brush entity; brushes go into it until end_entity()."""
    global OUT
    ent = {"classname": classname, **keys, "_brushes": []}
    ENTITIES.append(ent)
    OUT = ent["_brushes"]
    return ent


def end_entity():
    global OUT
    OUT = BRUSHES


def light(x, y, z, value, rgb=(1, 0.86, 0.66), **kw):
    entity("light", x, y, z, light=str(value), _color=" ".join(num(c) for c in rgb), **kw)


def rect_minus(rect, holes):
    """Rectangles covering rect = (x0, y0, x1, y1) without the hole rectangles."""
    xs = sorted({rect[0], rect[2], *[h[0] for h in holes], *[h[2] for h in holes]})
    ys = sorted({rect[1], rect[3], *[h[1] for h in holes], *[h[3] for h in holes]})
    xs = [x for x in xs if rect[0] <= x <= rect[2]]
    ys = [y for y in ys if rect[1] <= y <= rect[3]]
    cells = []
    for x0, x1 in zip(xs, xs[1:]):
        run = None
        for y0, y1 in zip(ys, ys[1:]):
            inside = any(h[0] <= x0 and x1 <= h[2] and h[1] <= y0 and y1 <= h[3] for h in holes)
            if inside:
                if run:
                    cells.append(run)
                run = None
            else:
                run = (x0, run[1] if run else y0, x1, y1)
        if run:
            cells.append(run)
    return cells


# ---------------------------------------------------------------- ground and flume

def side_xy(side, s, d):
    """A point on a side: s along it, d outward (distance from the middle)."""
    return {"S": (s, -d), "N": (-s, d), "W": (-d, -s), "E": (d, s)}[side]


def side_z(s):
    a = abs(s)
    if a >= FLAT:
        return 0.0
    if a <= RAMP_END:
        return DIP
    return DIP * (FLAT - a) / (FLAT - RAMP_END)


def ground():
    bowl = (BOWL_C[0] - BOWL_H, BOWL_C[1] - BOWL_H, BOWL_C[0] + BOWL_H, BOWL_C[1] + BOWL_H)
    for x0, y0, x1, y1 in rect_minus((-I, -I, I, I), [bowl]):
        box(x0, y0, BASE, x1, y1, 0, "paving", "flume_wall", detail=False)
    # corners of the flume at ground level
    for sx in (-1, 1):
        for sy in (-1, 1):
            xs, ys = sorted((sx * I, sx * FO)), sorted((sy * I, sy * FO))
            box(xs[0], ys[0], BASE, xs[1], ys[1], 0, "flume", "flume_wall", detail=False)
    # the four sides: flat, ramp, dip, ramp, flat
    cuts = [-I, -FLAT, -RAMP_END, RAMP_END, FLAT, I]
    for side in "SNWE":
        for s0, s1 in zip(cuts, cuts[1:]):
            pts = []
            for s in (s0, s1):
                for d in (I, FO):
                    x, y = side_xy(side, s, d)
                    pts += [(x, y, BASE), (x, y, side_z(s))]
            hull(pts, "flume", "flume_wall", detail=False)
    # park wall
    for side in "SNWE":
        e = FO + WALL_T if side in "SN" else FO
        a, b = side_xy(side, -e, FO), side_xy(side, e, FO + WALL_T)
        box(min(a[0], b[0]), min(a[1], b[1]), BASE, max(a[0], b[0]), max(a[1], b[1]), WALL_H, "wallcap", "parkwall",
            detail=False)
    # flume edge: a yellow kerb on the inner edge where it drops
    for side in "SNWE":
        a, b = side_xy(side, -FLAT, I - 16), side_xy(side, FLAT, I)
        box(min(a[0], b[0]), min(a[1], b[1]), 0, max(a[0], b[0]), max(a[1], b[1]), 4, "kerb")


def paths():
    """Surfaces 2 over the paving: asphalt lanes, cobbles on the plaza, grass beds."""
    box(-256, -I, 0, 256, -600, 2, "asphalt")                       # avenue
    box(-256, 600, 0, 256, I, 2, "asphalt")                         # north lane under the wheel
    box(-860, -224, 0, -560, 224, 2, "asphalt")                     # to the hall
    box(560, -224, 0, 1800, 224, 2, "asphalt")                      # to the coaster
    prism(ngon(0, 0, 640, 32), 0, 2.5, "cobbles")                   # plaza
    rnd = random.Random(11)
    for cx, cy, hx, hy in ((-720, -1450, 120, 260), (700, -1050, 120, 160), (-700, 700, 160, 160),
                           (650, 700, 160, 160), (-1700, -1150, 160, 120), (450, 1900, 120, 160)):
        pts = [(cx + hx * math.cos(a) * rnd.uniform(0.9, 1.0), cy + hy * math.sin(a) * rnd.uniform(0.9, 1.0))
               for a in np.linspace(0, 2 * math.pi, 12, endpoint=False)]
        prism(pts, 0, 4, "grass", "kerbstone")


# ---------------------------------------------------------------- attractions

def carousel():
    prism(ngon(0, 0, 280, 24), 0, 40, "boards", "carousel_skirt")
    prism(ngon(0, 0, 48, 12), 40, 230, "brass")
    brush_entity("func_rotating", speed="14")   # the origin brush sets the pivot
    box(-8, -8, 112, 8, 8, 128, "common/origin")
    for x, y in ngon(0, 0, 230, 12, math.pi / 12):
        prism(ngon(x, y, 6, 6), 40, 232, "brass")
        horse(x, y)
    prism(ngon(0, 0, 300, 24), 232, 248, "stripes_rw", "stripes_rw", "carousel_under")
    hull([(x, y, 248) for x, y in ngon(0, 0, 300, 24)] + [(0, 0, 340)], "stripes_rw", "stripes_rw", "carousel_under")
    end_entity()
    light(0, 0, 200, 260, (1, 0.8, 0.55))


def stall(cx, cy, facing, w=200.0, d=150.0, roof="stripes_rw"):
    """A stall: back, sides, counter towards facing (degrees), striped roof."""
    a = math.radians(facing)
    f, r = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))

    def P(u, v):          # u forward, v sideways
        return (cx + f[0] * u + r[0] * v, cy + f[1] * u + r[1] * v)

    def block(u0, u1, v0, v1, z0, z1, top, side):
        prism([P(u0, v0), P(u1, v0), P(u1, v1), P(u0, v1)], z0, z1, top, side)
    block(-d / 2, -d / 2 + 12, -w / 2, w / 2, 0, 128, "wood", "wood")
    block(-d / 2 + 12, d / 2, -w / 2, -w / 2 + 12, 0, 128, "wood", "wood")
    block(-d / 2 + 12, d / 2, w / 2 - 12, w / 2, 0, 128, "wood", "wood")
    block(d / 2 - 16, d / 2, -w / 2 + 12, w / 2 - 12, 0, 52, "counter", "wood")
    block(-d / 2 - 8, d / 2 + 32, -w / 2 - 12, w / 2 + 12, 128, 140, roof, roof)
    light(*P(0, 0), 112, 90, (1, 0.75, 0.5))


def avenue():
    for y in (-1700, -1250, -800):
        stall(-432, y, 0)
        stall(432, y, 180, roof="stripes_by")
    # entrance gate over the avenue
    for sx in (-1, 1):
        box(sx * 288 - 32, -2032, 0, sx * 288 + 32, -1968, 400, "gatepost", "gatepost")
        light(sx * 288, -1940, 380, 160, (1, 0.8, 0.55))
    sign(-352, -2016, 392, 352, -1984, 512, "funland", (1024, 176), faces="-y+y")
    # lamp posts round the plaza
    for x, y in ngon(0, 0, 580, 4, math.pi / 4):
        prism(ngon(x, y, 8, 8), 2, 220, "lamppost")
        box(x - 14, y - 14, 220, x + 14, y + 14, 240, "bulb_warm")
        light(x, y, 200, 280, (1, 0.82, 0.58))


def ferris_wheel():
    wx, wy, wz = WHEEL
    # A-frame legs and the axle (static)
    for sx in (-1, 1):
        for sy in (-1, 1):
            beam((sx * 400, wy + sy * 240, 0), (sx * 24, wy + sy * 112, wz), 40, "steel_white")
        beam((sx * 400, wy - 240, 140), (sx * 400, wy + 240, 140), 24, "steel_white")
    beam((0, wy - 140, wz), (0, wy + 140, wz), 48, "steel_white")
    # the wheel and its hanging gondolas: drawn by cgame (misc_ferris_wheel, cg_rally_fx.c);
    # the model is half size (MD3 only reaches 512 units), hence modelscale 2
    entity("misc_ferris_wheel", wx, wy, wz, angle="90", model="models/mapobjects/q3r_funland/ferris_wheel.md3",
           model2="models/mapobjects/q3r_funland/ferris_gondola_*.md3", variants="4", count="16",
           radius=num(WHEEL_R), modelscale="2", speed="5", sway="2.5")
    light(0, wy, 120, 200, (1, 0.8, 0.6))
    light(0, wy - 200, wz + 200, 600, (1, 0.75, 0.5))


def bumper_hall():
    x0, x1, y0, y1 = HALL
    box(x0, y0, 0, x1, y1, 4, "rink")
    # posts on the edge, the roof over all
    gap_ns, gap_e = (-1650, -1300), (-200, 200)
    for x in np.linspace(x0, x1 - 32, 6):
        if gap_ns[0] - 32 < x < gap_ns[1]:
            continue
        for y in (y0, y1 - 32):
            box(x, y, 4, x + 32, y + 32, 320, "post_red")
    for y in (-400, 400 - 32):
        for x in (x0, x1 - 32):
            box(x, y, 4, x + 32, y + 32, 320, "post_red")
    box(x0 - 32, y0 - 32, 320, x1 + 32, y1 + 32, 344, "stripes_by", "stripes_by", "hall_ceiling")
    # glowing strips under the roof
    for y in (-360, -120, 120, 360):
        box(x0 + 120, y - 8, 304, x1 - 120, y + 8, 320, "bulb_cold", solid=False)
        for x in (x0 + 260, (x0 + x1) / 2, x1 - 260):
            light(x, y, 280, 220, (0.85, 0.9, 1))
    # the rail round the rink: three ways in (east to the plaza, north, south)
    i0, i1, j0, j1 = x0 + 48, x1 - 48, y0 + 48, y1 - 48
    for (a, b) in ((i0, gap_ns[0]), (gap_ns[1], i1)):
        box(a, j0, 4, b, j0 + 24, 44, "rail_rubber")
        box(a, j1 - 24, 4, b, j1, 44, "rail_rubber")
    box(i0, j0 + 24, 4, i0 + 24, j1 - 24, 44, "rail_rubber")
    box(i1 - 24, j0 + 24, 4, i1, gap_e[0], 44, "rail_rubber")
    box(i1 - 24, gap_e[1], 4, i1, j1 - 24, 44, "rail_rubber")
    # the cash booth in the middle of the rink
    box(-1476, -96, 4, -1284, 96, 112, "booth_top", "booth")
    box(-1492, -112, 112, -1268, 112, 128, "stripes_rw")


def coaster():
    xa, xb = COASTER_X
    # deck with a rail towards the flume
    box(xa, -DECK_Y, DECK - DECK_T, xb, DECK_Y, DECK, "deck", "steel_red")
    box(xb - 12, -DECK_Y, DECK, xb, DECK_Y, DECK + 48, "steel_red")
    # station roof over the deck
    for y in (-DECK_Y + 40, 0, DECK_Y - 40):
        box(xb - 40, y - 16, DECK, xb - 12, y + 16, DECK + 280, "steel_white")
    box(xa + 120, -DECK_Y, DECK + 280, xb + 16, DECK_Y, DECK + 296, "stripes_rw", "stripes_rw", "hall_ceiling")
    for y in (-300, 0, 300):
        light((xa + xb) / 2 + 60, y, DECK + 240, 220, (1, 0.85, 0.65))
    # posts under the deck: 300 apart, room to drive between
    for y in (-DECK_Y, -150, 150, DECK_Y - 32):
        for x in (xa, xb - 32):
            box(x, y, 0, x + 32, y + 32, DECK - DECK_T, "steel_white")
    # ramps: solid where low, a deck on posts above 120
    for sgn in (-1, 1):
        ys, ye = sgn * RAMP_Y, sgn * DECK_Y
        y_solid = ys + (ye - ys) * 120 / DECK
        pts = []
        for x in (xa, xb):
            pts += [(x, ys, 0), (x, y_solid, 0), (x, y_solid, 120)]
        hull(pts, "deck", "ramp_side")
        pts = []
        for x in (xa, xb):
            pts += [(x, y_solid, 120), (x, ye, DECK), (x, y_solid, 120 - DECK_T), (x, ye, DECK - DECK_T)]
        hull(pts, "deck", "steel_red")
        ym = (y_solid + ye) / 2
        for x in (xa, xb - 32):
            zt = 120 + (DECK - 120) * (ym - y_solid) / (ye - y_solid) - DECK_T
            box(x, ym - 16, 0, x + 32, ym + 16, zt - 4, "steel_white")
        # side rail on the flume side
        hull([(xb - 12, ys, 0), (xb, ys, 0), (xb - 12, ye, DECK), (xb, ye, DECK),
              (xb - 12, ys, 48), (xb, ys, 48), (xb - 12, ye, DECK + 48), (xb, ye, DECK + 48)], "steel_red")
    # a loop of track outside the park wall: a landmark over the wall
    lx, ly, lz, lr = FO + 300.0, -1500.0, 560.0, 220.0
    n = 20
    for k in range(n):
        a0, a1 = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
        pts = [(lx + dx, ly + r * math.cos(a), lz + r * math.sin(a))
               for a in (a0, a1) for r in (lr - 10, lr + 10) for dx in (-20, 20)]
        hull(pts, "steel_red", solid=False)
    for sy in (-1, 1):
        beam((lx, ly + sy * 260, -8), (lx, ly + sy * 70, lz - lr + 14), 28, "steel_white", solid=False)
        beam((lx, ly + sy * 260, -8), (lx, ly + sy * 120, lz + 40), 20, "steel_white", solid=False)


def splash_pool():
    cx, cy = BOWL_C
    H, F, D = BOWL_H, BOWL_F, BOWL_D
    corners = [(1, 1), (-1, 1), (-1, -1), (1, -1)]
    for k in range(4):
        (ax, ay), (bx, by) = corners[k], corners[(k + 1) % 4]
        pts = []
        for sx, sy in ((ax, ay), (bx, by)):
            pts += [(cx + sx * H, cy + sy * H, 0), (cx + sx * H, cy + sy * H, BASE),
                    (cx + sx * F, cy + sy * F, -D), (cx + sx * F, cy + sy * F, BASE)]
        hull(pts, "pool", "pool")
    box(cx - F, cy - F, BASE, cx + F, cy + F, -D, "pool_floor", "pool")
    # coping round the rim (flat, 4 high, outside the bowl)
    for k in range(4):
        (ax, ay), (bx, by) = corners[k], corners[(k + 1) % 4]
        pts = []
        for sx, sy in ((ax, ay), (bx, by)):
            for g in (0, 32):
                pts += [(cx + sx * (H + g), cy + sy * (H + g), z) for z in (0, 4)]
        hull(pts, "coping")
    light(cx, cy, 120, 300, (0.9, 0.95, 1))


def ghost_train():
    x0, x1, y0, y1 = GHOST
    t, h = 24.0, 288.0
    xm = (x0 + x1) / 2
    gw, ge = (x0 + 40, xm - 52), (xm + 52, x1 - 40)      # the two ways in on the south face
    box(x0, y0, 0, x1, y1, 2, "ghost_floor", solid=False)
    box(x0, y0 + t, 2, x0 + t, y1 - t, h, "ghost_wall", "ghost_facade")
    box(x1 - t, y0 + t, 2, x1, y1 - t, h, "ghost_wall", "ghost_facade")
    box(x0, y1 - t, 2, x1, y1, h, "ghost_wall", "ghost_facade")
    for a, b in ((x0, gw[0]), (gw[1], ge[0]), (ge[1], x1)):
        box(a, y0, 0, b, y0 + t, h, "ghost_wall", "ghost_facade")
    box(gw[0], y0, 176, gw[1], y0 + t, h, "ghost_wall", "ghost_facade")
    box(ge[0], y0, 176, ge[1], y0 + t, h, "ghost_wall", "ghost_facade")
    box(xm - 12, y0 + t, 2, xm + 12, y0 + 480, h, "ghost_wall")                 # the partition: a U
    box(x0 - 16, y0 - 16, h, x1 + 16, y1 + 16, h + 24, "ghost_roof", "ghost_facade", "ghost_wall")
    # turrets on the front corners
    for x in (x0, x1):
        prism(ngon(x, y0, 56, 8), h, h + 160, "ghost_facade")
        hull([(px, py, h + 160) for px, py in ngon(x, y0, 72, 8)] + [(x, y0, h + 300)], "ghost_roof")
    # the dark inside: a few coloured lamps
    for (x, y, rgb) in ((xm - 200, y0 + 200, (0.9, 0.1, 0.1)), (xm + 200, y0 + 200, (0.1, 0.9, 0.3)),
                        (xm, y1 - 140, (0.6, 0.15, 1.0)), (x0 + 120, y1 - 120, (0.9, 0.1, 0.1)),
                        (x1 - 120, y1 - 120, (0.1, 0.9, 0.3))):
        light(x, y, 200, 140, rgb)
        box(x - 8, y - 8, h - 16, x + 8, y + 8, h, "bulb_red" if rgb[0] > 0.5 and rgb[2] < 0.5 else
            "bulb_green" if rgb[1] > 0.5 else "bulb_purple", solid=False)
    for x in (gw, ge):
        light((x[0] + x[1]) / 2, y0 - 40, 200, 160, (0.6, 0.15, 1.0))


def shooting_gallery():
    x0, x1, y0, y1 = -1500.0, -900.0, -1520.0, -1180.0
    box(x0, y0, 0, x1, y0 + 24, 200, "wood")                                  # back wall
    box(x0, y0 + 24, 0, x0 + 24, y1, 200, "wood")
    box(x1 - 24, y0 + 24, 0, x1, y1, 200, "wood")
    box(x0 + 24, y1 - 24, 0, x1 - 24, y1, 56, "counter", "wood")
    box(x0 - 16, y0 - 16, 200, x1 + 16, y1 + 48, 216, "stripes_by")
    box(x0 + 40, y0 + 24, 100, x1 - 40, y0 + 40, 180, "targets", solid=False)
    light((x0 + x1) / 2, y1 - 100, 170, 200, (1, 0.85, 0.6))
    # ticket booth by the gate
    box(-760, -2100, 0, -600, -1980, 144, "booth_top", "booth")
    box(-776, -2116, 144, -584, -1964, 160, "stripes_rw")


def food_court():
    stall(800, -1650, 90, w=240, d=160, roof="stripes_by")
    stall(1250, -1650, 90, w=240, d=160)
    stall(1550, -1100, 180, w=240, d=160, roof="stripes_by")
    for x, y in ((850, -1200), (1150, -1250), (1000, -900)):
        box(x - 60, y - 30, 0, x + 60, y + 30, 28, "wood")                    # tables (low: cars bump them)
    prism(ngon(1000, -1050, 12, 6), 0, 180, "lamppost")                         # sunshade
    hull([(x, y, 180) for x, y in ngon(1000, -1050, 160, 8)] + [(1000, -1050, 220)], "stripes_rw",
         bot="stripes_rw")
    light(1000, -1050, 150, 200, (1, 0.8, 0.55))


# ---------------------------------------------------------------- players and items

def players():
    out = [(0, -2080, 0, 90), (-2350, -2350, 0, 90), (2350, 2350, 0, 270), (-2350, 2350, 0, 0),
           (2350, -2350, 0, 180), (-700, -380, 0, 180), (-1300, -800, 0, 0), (1350, 650, 0, 90),
           (650, 1980, 0, 180), (-650, 1980, 0, 0), (1250, -800, 0, 270), (-1700, -1800, 0, 0)]
    for x, y, z, yaw in out:
        entity("info_player_deathmatch", x, y, z + 40, angle=str(yaw))
    entity("info_player_intermission", -1700, -2250, 720, angles="12 48 0")


def items():
    cx, cy = BOWL_C
    xm = (COASTER_X[0] + COASTER_X[1]) / 2
    put = [
        ("weapon_railgun", xm, 0, DECK), ("ammo_slugs", xm, -380, DECK), ("ammo_slugs", xm, 380, DECK),
        ("item_armor_yellow", xm, 0, 0),
        ("weapon_rocketlauncher", cx, cy, -BOWL_D), ("ammo_rockets", cx, cy + BOWL_H + 120, 0),
        ("ammo_rockets", cx + BOWL_H + 120, cy, 0),
        ("weapon_shotgun", -1380, 300, 4), ("ammo_shells", -1700, -300, 4), ("ammo_shells", -1100, -360, 4),
        ("weapon_plasmagun", -1200, -1050, 0), ("ammo_cells", -780, -1100, 0), ("ammo_cells", -1650, -1000, 0),
        ("weapon_flamethrower", 1150, -1050, 0), ("ammo_flame", 700, -1300, 0), ("ammo_flame", 1500, -1450, 0),
        ("rally_item_quad", (GHOST[0] + GHOST[1]) / 2, GHOST[3] - 140, 2),
        ("item_health_mega", 0, WHEEL[1], 2),
        ("rally_weapon_mine", 900, -850, 0), ("rally_weapon_smoke", 0, -1100, 2),
        ("rally_weapon_oil", 0, I + CW / 2, DIP),
        ("rally_item_turbo", -(I + CW / 2), 0, DIP), ("rally_item_turbo", I + CW / 2, 0, DIP),
        ("item_armor_green", 0, -(I + CW / 2), DIP),
        ("item_health_large", -(I + CW / 2), 1950, 0), ("item_health_large", I + CW / 2, -1950, 0),
        ("item_health_large", 0, 760, 2),
        ("item_health", -480, -480, 2.5), ("item_health", 480, 480, 2.5), ("item_health", 480, -480, 2.5),
        ("item_health", -480, 480, 2.5),
        ("item_fuelcan", -720, -1880, 0), ("item_fuelcan", 520, 1150, 0),
    ]
    for cls, x, y, z in put:
        entity(cls, x, y, z + 24)



# ---------------------------------------------------------------- stage 2: signs, lights, props, backdrop

SIGNS = {   # name: (text, letter colour, board colour)
    "funland": ("FUNLAND", (255, 214, 64), (150, 22, 26)),
    "autoscooter": ("AUTOSCOOTER", (255, 236, 120), (24, 52, 120)),
    "geisterbahn": ("GEISTERBAHN", (170, 255, 120), (40, 14, 52)),
    "schiessbude": ("SCHIESSBUDE", (255, 230, 150), (110, 30, 22)),
    "imbiss": ("IMBISS", (255, 244, 200), (22, 90, 54)),
}
SIGN_SIZE = {}


def sign(x0, y0, z0, x1, y1, z1, name, size, faces="-y"):
    """Sign board; the faces named in faces ("-y", "+x", ...) carry the sign,
    fitted to the face and readable from outside; the rest is its frame."""
    SIGN_SIZE[name] = size
    W, H = size
    mat = f"{TEX}sign_{name}"
    frame = f"{TEX}sign_frame"
    lines = []
    for n, p in (((0, 0, 1), (x0, y0, z1)), ((0, 0, -1), (x0, y0, z0)), ((1, 0, 0), (x1, y0, z0)),
                 ((-1, 0, 0), (x0, y0, z0)), ((0, 1, 0), (x0, y1, z0)), ((0, -1, 0), (x0, y0, z0))):
        key = ("+" if sum(n) > 0 else "-") + "xyz"[[abs(c) for c in n].index(1)]
        if key in faces and n[2] == 0:
            if n[0]:
                a, b = (y0, y1) if n[0] > 0 else (y1, y0)
            else:
                a, b = (x0, x1) if n[1] < 0 else (x1, x0)
            xs = (b - a) / W
            ys = (z1 - z0) / H
            tex = f"{num(-a / xs)} {num(z1 / ys)} 0 {num(xs)} {num(ys)}"
            lines.append(face(plane(n, p), mat, True, tex))
        elif n[2] == 0 and (key[0] == "+" and "-" + key[1] in faces or key[0] == "-" and "+" + key[1] in faces):
            lines.append(face(plane(n, p), f"{TEX}stripes_rw"))       # painted back of the board
        else:
            lines.append(face(plane(n, p), frame))
    OUT.append("{\n" + "\n".join(lines) + "\n}")


def signs():
    x0, x1, y0, y1 = HALL
    sign(x1 - 8, -420, 344, x1 + 24, 420, 456, "autoscooter", (1024, 128), faces="+x")
    gx0, gx1, gy0, _ = GHOST
    sign(gx0 + 40, gy0 - 40, 190, gx1 - 40, gy0 - 16, 280, "geisterbahn", (1024, 128), faces="-y")
    sign(-1470, -1164, 216, -930, -1148, 296, "schiessbude", (1024, 152), faces="+y")
    sign(1000, -1586, 140, 1400, -1570, 206, "imbiss", (512, 84), faces="+y")
    # posts and frames carrying the signs
    for x in (-1440, -960):
        box(x - 6, -1170, 200, x + 6, -1156, 216, "lamppost", solid=False)


def horse(px, py):
    """Carousel horse on its pole, galloping along the turn (anticlockwise)."""
    r = math.hypot(px, py)
    t = (-py / r, px / r)                     # tangent = forward
    q = (px / r, py / r)                      # outward

    def P(u, v, z):
        return (px + t[0] * u + q[0] * v, py + t[1] * u + q[1] * v, z)

    def part(pts, mat="horse"):
        hull([P(*c) for c in pts], mat)

    def blk(u0, u1, v0, v1, z0, z1, mat="horse"):
        part([(u, v, z) for u in (u0, u1) for v in (v0, v1) for z in (z0, z1)], mat)
    blk(-17, 15, -6, 6, 86, 100)                                        # body
    part([(9, -4, 96), (15, -4, 96), (9, 4, 96), (15, 4, 96),           # neck up and forward
          (16, -3, 114), (22, -3, 114), (16, 3, 114), (22, 3, 114)])
    part([(16, -4, 110), (30, -3, 106), (16, 4, 110), (30, 3, 106),     # head, nose down
          (16, -4, 118), (30, -3, 112), (16, 4, 118), (30, 3, 112)])
    blk(14, 18, -2, 2, 112, 122, "horse_mane")                          # mane tuft
    blk(-8, 6, -7, 7, 99, 103, "horse_saddle")                          # saddle
    for u, v, fwd in ((11, -4, 1), (11, 4, 1), (-13, -4, -1), (-13, 4, -1)):   # legs: forward and back
        part([(u - 2, v - 2, 88), (u + 2, v - 2, 88), (u - 2, v + 2, 88), (u + 2, v + 2, 88),
              (u + fwd * 10 - 2, v - 2, 68), (u + fwd * 10 + 2, v - 2, 68),
              (u + fwd * 10 - 2, v + 2, 68), (u + fwd * 10 + 2, v + 2, 68)])
    part([(-17, -2, 98), (-17, 2, 98), (-17, -2, 94), (-17, 2, 94),     # tail
          (-26, -2, 84), (-26, 2, 84), (-24, -2, 80), (-24, 2, 80)], "horse_mane")


def string(a, b, sag, n, colours=("warm", "red", "warm", "green", "warm", "blue")):
    """A string of bulbs hanging from a to b (sag at the middle); not solid."""
    pts = []
    for k in range(n + 1):
        f = k / n
        p = [a[i] + (b[i] - a[i]) * f for i in range(3)]
        p[2] -= sag * 4 * f * (1 - f)
        pts.append(p)
    for k in range(n):
        beam(pts[k], pts[k + 1], 1.5, "wire", solid=False)
    for k in range(1, n):
        x, y, z = pts[k]
        box(x - 3, y - 3, z - 9, x + 3, y + 3, z - 2, "bulb_" + colours[k % len(colours)], solid=False)


def string_lights():
    for y in (-1700, -1250, -800):
        string((-330, y - 100, 140), (330, y + 100, 140), 46, 15)   # odd: no bulb where they cross
        string((-330, y + 100, 140), (330, y - 100, 140), 46, 15)
    for y0, y1 in ((-1700, -1250), (-1250, -800)):          # along the stall fronts
        for x in (-340, 340):
            string((x, y0 + 100, 140), (x, y1 - 100, 140), 24, 6)
    for sx in (-1, 1):                                       # gate to the first stalls
        string((sx * 300, -1990, 392), (sx * 330, -1800, 140), 30, 8)
    posts = ngon(0, 0, 580, 4, math.pi / 4)                  # round the plaza, lamp to lamp
    for k in range(4):
        (ax, ay), (bx, by) = posts[k], posts[(k + 1) % 4]
        string((ax, ay, 226), (bx, by, 226), 70, 16)
    gx0, gx1, gy0, _ = GHOST                                 # spooky: green and purple at the ghost train
    string((gx0, gy0 - 8, 288), (gx1, gy0 - 8, 288), 40, 18, ("green", "purple"))
    x0, x1, y0, y1 = HALL                                    # the hall's eaves
    for y in (y0 - 40, y1 + 40):
        string((x0, y, 316), (x1, y, 316), 30, 20, ("warm", "red", "blue", "warm", "green"))


BUMPERCARS = ((-1760, -420, 30, "red"), (-1620, -260, 120, "blue"), (-1720, 380, 300, "yellow"),
              (-1080, 430, 200, "green"), (-1010, -140, 160, "red"), (-1160, -430, 60, "yellow"),
              (-1560, 440, 250, "green"), (-1240, -300, 10, "blue"))


def bumper_cars():
    """Bumper cars as physics objects: cars can shove them round the rink."""
    for x, y, yaw, colour in BUMPERCARS:
        entity("rally_scripted_object", x, y, 4 + 14 + 1,
               model=f"models/mapobjects/q3r_funland/bumpercar_{colour}.md3", physics="dynamic",
               angle=str(yaw), mins="-36 -24 -14", maxs="36 24 14", mass="140", health="0",
               elasticity="0.7", friction="0.8", rolling_friction="0.15", spinning_friction="0.05",
               vehicle_impact_scale="0.6", collision_shape="box", inertia_shape="box")


def hill_heights(side, s):
    """Height of the hills beyond the wall at s along a side: near (300 out) and far."""
    k = "SNWE".index(side)
    near = 90 + 50 * math.sin(s / 410 + k) + 30 * math.sin(s / 170 + 2 * k)
    far = 520 + 170 * math.sin(s / 900 + 1.7 * k) + 90 * math.sin(s / 330 + k * 0.6)
    return near, far


def hills():
    d0, d1, d2 = FO + WALL_T, FO + WALL_T + 420, SKY
    cuts = list(np.linspace(-d0, d0, 17))
    for side in "SNWE":
        for s0, s1 in zip(cuts, cuts[1:]):
            n0, f0 = hill_heights(side, s0)
            n1, f1 = hill_heights(side, s1)
            for (da, za0, za1), (db, zb0, zb1) in (((d0, -8, -8), (d1, n0, n1)), ((d1, n0, n1), (d2, f0, f1))):
                pts = []
                for s, za, zb in ((s0, za0, zb0), (s1, za1, zb1)):
                    for d, z in ((da, za), (db, zb)):
                        x, y = side_xy(side, s, d)
                        pts += [(x, y, BASE), (x, y, z)]
                hull(pts, "outside", "outside", solid=False)
    for sx in (-1, 1):                                    # the four corners
        for sy in (-1, 1):
            ca = hill_heights("E" if sx > 0 else "W", sy * d0 * (1 if sx > 0 else -1))
            cb = hill_heights("N" if sy > 0 else "S", sx * d0 * (-1 if sy > 0 else 1))
            pts = [(sx * d0, sy * d0, -8), (sx * d2, sy * d0, ca[1]), (sx * d0, sy * d2, cb[1]),
                   (sx * d2, sy * d2, max(ca[1], cb[1])), (sx * d1, sy * d0, ca[0]), (sx * d0, sy * d1, cb[0])]
            hull(pts + [(x, y, BASE) for x, y, _ in pts], "outside", "outside", solid=False)
    # trees: full models in the first row behind the wall, cheap crossed sprites behind them
    rnd = random.Random(23)
    for side in "SNWE":
        s = -d0 + 120
        while s < d0 - 60:
            d = d0 + 150 + rnd.uniform(-40, 60)
            x, y = side_xy(side, s, d)
            near, _ = hill_heights(side, s)
            z = -8 + near * (d - d0) / (d1 - d0) - 10
            kind = rnd.choice(("GR_trees/tree4.md3", "oak/oak2.md3", "GR_trees/tree4.md3"))
            entity("misc_model", x, y, z, model="models/mapobjects/" + kind,
                   modelscale=f"{rnd.uniform(2.0, 2.6):.2f}", angle=str(rnd.randrange(360)))
            s += rnd.uniform(230, 330)
        s = -d0 + 60
        while s < d0:
            d = d1 + rnd.uniform(60, SKY - 90 - d1)          # stay inside the sky box
            x, y = side_xy(side, s, d)
            near, far = hill_heights(side, s)
            z = near + (far - near) * (d - d1) / (d2 - d1) - 16
            kind = rnd.choice(("oak", "beech_g", "spruce", "beech_g"))
            entity("misc_model", x, y, z, model=f"models/mapobjects/q3r_timberrun/cross_{kind}.md3",
                   modelscale=f"{rnd.uniform(2.2, 3.2):.2f}", angle=str(rnd.randrange(90)))
            s += rnd.uniform(140, 220)

# ---------------------------------------------------------------- shell

def shell():
    m = 64.0
    box(-SKY - m, -SKY - m, BASE - 128, SKY + m, SKY + m, BASE - 64, "common/caulk", detail=False, solid=False)
    for lo, hi in (((-SKY - m, -SKY - m, BASE - 64), (-SKY, SKY + m, SKY_TOP)),
                   ((SKY, -SKY - m, BASE - 64), (SKY + m, SKY + m, SKY_TOP)),
                   ((-SKY, -SKY - m, BASE - 64), (SKY, -SKY, SKY_TOP)),
                   ((-SKY, SKY, BASE - 64), (SKY, SKY + m, SKY_TOP)),
                   ((-SKY - m, -SKY - m, SKY_TOP), (SKY + m, SKY + m, SKY_TOP + m))):
        box(*lo, *hi, "sky", "sky", "sky", detail=False, solid=False)
    hills()
    # an invisible lid over the wall keeps cars in the park
    for side in "SNWE":
        e = FO + WALL_T if side in "SN" else FO
        a, b = side_xy(side, -e, FO), side_xy(side, e, FO + WALL_T)
        box(min(a[0], b[0]), min(a[1], b[1]), WALL_H, max(a[0], b[0]), max(a[1], b[1]), 1400, "boundary")


# ---------------------------------------------------------------- textures and shader

def write_textures():
    from PIL import Image, ImageDraw, ImageFilter
    out = ROOT / "baseq3r" / "textures" / "q3r_funland"
    out.mkdir(parents=True, exist_ok=True)
    rnd = random.Random(3)

    def weathered(img, amount=26):
        px = img.load()
        for y in range(img.height):
            for x in range(img.width):
                n = rnd.randint(-amount, amount // 2)
                px[x, y] = tuple(max(0, min(255, c + n)) for c in px[x, y])
        return img.filter(ImageFilter.GaussianBlur(0.6))

    for name, a, b in (("stripes_rw", (196, 52, 44), (232, 222, 200)), ("stripes_by", (40, 86, 168), (236, 190, 52))):
        img = Image.new("RGB", (256, 256), b)
        d = ImageDraw.Draw(img)
        for k in range(4):
            d.rectangle([k * 64, 0, k * 64 + 31, 255], fill=a)
        weathered(img).save(out / f"{name}.jpg", quality=90)
    img = Image.new("RGB", (256, 256), (214, 200, 168))
    d = ImageDraw.Draw(img)
    for cx in (64, 192):
        for cy in (64, 192):
            for r, col in ((52, (190, 40, 36)), (40, (230, 224, 210)), (28, (190, 40, 36)), (14, (230, 224, 210)),
                           (6, (30, 30, 30))):
                d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col)
    weathered(img, 18).save(out / "targets.jpg", quality=90)
    # marquee signs: painted board, bulbs round the edge; *_glow.jpg lights letters and bulbs
    from PIL import ImageFont
    font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
    for name, (text, letter, board) in SIGNS.items():
        W, H = SIGN_SIZE[name]
        base = Image.new("RGB", (W, H), board)
        glow_im = Image.new("RGB", (W, H), (0, 0, 0))
        db, dg = ImageDraw.Draw(base), ImageDraw.Draw(glow_im)
        m = max(10, H // 9)
        db.rectangle([m // 2, m // 2, W - m // 2, H - m // 2], outline=(214, 170, 60), width=max(3, m // 3))
        size = int(H * 0.62)
        font = ImageFont.truetype(font_path, size)
        while font.getlength(text) > W - 5 * m and size > 10:
            size -= 2
            font = ImageFont.truetype(font_path, size)
        tw = font.getlength(text)
        x, y = (W - tw) / 2, (H - size) / 2 - size * 0.12
        db.text((x + 4, y + 4), text, font=font, fill=(20, 12, 8))
        db.text((x, y), text, font=font, fill=letter)
        dg.text((x, y), text, font=font, fill=tuple(int(c * 0.9) for c in letter))
        step = 2.2 * m
        k = 0
        for bx in np.arange(m, W - m / 2, step):
            for by in (m, H - m):
                on = (255, 236, 170) if k % 3 else (255, 120, 90)
                db.ellipse([bx - m / 2.6, by - m / 2.6, bx + m / 2.6, by + m / 2.6], fill=on)
                dg.ellipse([bx - m / 2.6, by - m / 2.6, bx + m / 2.6, by + m / 2.6], fill=on)
                k += 1
        weathered(base, 14).save(out / f"sign_{name}.jpg", quality=92)
        glow_im.filter(ImageFilter.GaussianBlur(1.2)).save(out / f"sign_{name}_glow.jpg", quality=92)
    # brighter ground: the park's paving, the painted flume and pool concrete
    src = ROOT / "baseq3r" / "textures" / "q3r_road"
    for name, base, gain in (("paving", "concrete2.jpg", (1.55, 1.50, 1.45)),
                             ("flume", "concrete.jpg", (1.05, 1.40, 1.62)),
                             ("pool", "concrete.jpg", (0.95, 1.32, 1.66))):
        im = Image.open(src / base).convert("RGB")
        im = Image.merge("RGB", [ch.point(lambda v, g=g: min(255, int(v * g))) for ch, g in zip(im.split(), gain)])
        im.save(out / f"{name}.jpg", quality=90)


def write_shader():
    T = f"textures/{TEX}"

    def lit(name, image, extra=(), stage=()):
        return [T + name, "{", f"\tqer_editorimage {image}", *extra, "\t{", f"\t\tmap {image}", *stage,
                "\t\trgbGen identity" if not any("rgbGen" in s for s in stage) else "", "\t}",
                "\t{", "\t\tmap $lightmap", "\t\tblendFunc GL_DST_COLOR GL_ZERO", "\t\trgbGen identity", "\t}", "}", ""]

    def tinted(name, image, rgb, extra=()):
        return lit(name, image, extra, (f"\t\trgbGen const ( {rgb[0]:.2f} {rgb[1]:.2f} {rgb[2]:.2f} )",))

    def world(name, image, tile, extra=(), rgb=None):
        k = 1.0 / tile
        st = [f"\t\ttcGen vector ( {k:.6f} 0 0 ) ( 0 {k:.6f} 0 )"]
        if rgb:
            st.append(f"\t\trgbGen const ( {rgb[0]:.2f} {rgb[1]:.2f} {rgb[2]:.2f} )")
        return lit(name, image, ("\tq3map_nonplanar",) + tuple(extra), tuple(st))

    def glow(name, rgb, value):
        return [T + name, "{", "\tqer_editorimage textures/q3r_signage/white.jpg", "\tsurfaceparm nomarks",
                "\tsurfaceparm nonsolid", "\tsurfaceparm trans",
                "\tsurfaceparm nolightmap", f"\tq3map_surfacelight {value}",
                f"\tq3map_lightRGB {rgb[0]} {rgb[1]} {rgb[2]}", "\t{", "\t\tmap textures/q3r_signage/white.jpg",
                f"\t\trgbGen const ( {rgb[0]} {rgb[1]} {rgb[2]} )", "\t}", "}", ""]

    def invisible(name, comment, extra=()):
        return [T + name, "{", "\tqer_trans 0.15", f"\t// {comment}", "\tsurfaceparm nodraw", "\tsurfaceparm nolightmap",
                "\tsurfaceparm trans", "\tsurfaceparm nomarks", *extra, "\tsurfaceparm detail", "}", ""]

    metal = ("\tsurfaceparm SURF_METAL",)
    asph = ("\tsurfaceparm SURF_ASPHALT",)
    out = ["// Funland - deathmatch in an abandoned amusement park at sunset.",
           "// Written by tools/maptools/make_funland.py. Compile with -custinfoparms.", ""]
    out += [T + "sky", "{", "\tqer_editorimage env/ely_sunset/sunset_ft.tga", "\tsurfaceparm noimpact",
            "\tsurfaceparm nolightmap", "\tsurfaceparm sky", "\tq3map_globaltexture",
            f"\tq3map_sun 1 0.66 0.44 260 {SUN_YAW} {SUN_ELEV}", "\tq3map_skylight 130 4",
            f"\tq3gl2_sun 1 0.64 0.40 115 {SUN_YAW} {SUN_ELEV} 0.6", "\tskyparms env/ely_sunset/sunset - -",
            "\tq3r_haze 0.62 0.46 0.40 6500\t// Q3Rally: warm evening haze over the park",
            "\tq3r_colorLut gfx/luts/dusk", "}", ""]
    out += world("paving", f"textures/{TEX}paving.jpg", 256, asph)
    out += world("asphalt", "textures/q3r_road/asph02.jpg", 256, asph, (0.92, 0.90, 0.92))
    out += world("cobbles", "textures/q3r_road/cobbles01.jpg", 192, asph)
    out += world("grass", "textures/q3r_dirt_grass/grass07.tga", 256, ("\tsurfaceparm SURF_GRASS",))
    out += world("flume", f"textures/{TEX}flume.jpg", 192, asph)
    out += lit("flume_wall", "textures/q3r_building/concrete02.jpg")
    out += world("outside", "textures/q3r_dirt_grass/grass07.tga", 384, (), (0.50, 0.48, 0.36))
    out += world("pool", f"textures/{TEX}pool.jpg", 160, asph)
    out += world("pool_floor", f"textures/{TEX}pool.jpg", 160, asph, (0.85, 0.85, 0.88))
    out += world("coping", f"textures/{TEX}paving.jpg", 128, asph)
    out += world("kerb", "textures/q3r_signage/white.jpg", 64, (), (0.90, 0.72, 0.16))
    out += lit("kerbstone", "textures/q3r_road/concrete2.jpg")
    out += lit("parkwall", "textures/q3r_building/brick4.jpg")
    out += lit("wallcap", "textures/q3r_road/concrete2.jpg")
    out += lit("stripes_rw", f"textures/{TEX}stripes_rw.jpg")
    out += lit("stripes_by", f"textures/{TEX}stripes_by.jpg")
    out += lit("targets", f"textures/{TEX}targets.jpg")
    out += lit("wood", "textures/q3r_wood/Holz.jpg")
    out += tinted("counter", "textures/q3r_wood/Holz.jpg", (0.70, 0.52, 0.40))
    out += world("boards", "textures/q3r_wood/Holz.jpg", 128)
    out += tinted("carousel_skirt", "textures/q3r_building/stucco01.jpg", (0.86, 0.30, 0.30))
    out += tinted("carousel_under", "textures/q3r_building/stucco01.jpg", (0.95, 0.85, 0.60))
    out += tinted("brass", "textures/q3r_metals/plate01.tga", (1.0, 0.80, 0.42), metal)
    out += tinted("horse", "textures/q3r_building/stucco01.jpg", (0.96, 0.94, 0.90))
    out += tinted("gatepost", "textures/q3r_building/stucco01.jpg", (0.92, 0.82, 0.60))
    out += tinted("gate_sign", "textures/q3r_metals/plate01.tga", (0.86, 0.22, 0.20), metal)
    out += tinted("lamppost", "textures/q3r_metals/plate01.tga", (0.20, 0.28, 0.24), metal)
    out += tinted("steel_white", "textures/q3r_metals/plate01.tga", (0.90, 0.90, 0.88), metal)
    out += tinted("steel_red", "textures/q3r_metals/cormetal03.tga", (0.95, 0.30, 0.24), metal)
    out += tinted("wheel_rim", "textures/q3r_metals/plate01.tga", (0.95, 0.92, 0.85), metal)
    out += tinted("hub", "textures/q3r_metals/plate01.tga", (0.40, 0.40, 0.42), metal)
    for k, rgb in zip("rgby", ((0.85, 0.22, 0.18), (0.22, 0.62, 0.30), (0.20, 0.40, 0.82), (0.92, 0.74, 0.16))):
        out += tinted(f"gondola_{k}", "textures/q3r_building/wellblech.jpg", rgb, metal)
    out += lit("deck", "textures/base_floor/diamond2.jpg", metal)
    out += tinted("ramp_side", "textures/q3r_building/concrete02.jpg", (0.80, 0.78, 0.74))
    out += world("rink", "textures/q3r_road/asph02.jpg", 96, metal, (0.55, 0.62, 0.78))
    out += tinted("post_red", "textures/q3r_metals/plate01.tga", (0.80, 0.20, 0.18), metal)
    out += tinted("hall_ceiling", "textures/q3r_building/wellblech.jpg", (0.30, 0.30, 0.34), metal)
    out += tinted("rail_rubber", "textures/q3r_metals/plate01.tga", (0.16, 0.16, 0.18))
    out += tinted("booth", "textures/q3r_building/stucco01.jpg", (0.95, 0.88, 0.70))
    out += lit("booth_top", "textures/q3r_road/concrete2.jpg")
    out += tinted("ghost_facade", "textures/q3r_building/bricks06.jpg", (0.42, 0.30, 0.50))
    out += tinted("ghost_wall", "textures/q3r_building/concrete02.jpg", (0.22, 0.20, 0.26))
    out += world("ghost_floor", "textures/base_floor/clang_floor.jpg", 128, metal, (0.30, 0.28, 0.34))
    out += tinted("ghost_roof", "textures/q3r_metals/metrust01.tga", (0.40, 0.34, 0.46), metal)
    out += glow("bulb_warm", (1.0, 0.82, 0.52), 1200)
    out += glow("bulb_cold", (0.88, 0.92, 1.0), 900)
    out += glow("bulb_red", (1.0, 0.12, 0.10), 600)
    out += glow("bulb_green", (0.15, 1.0, 0.35), 600)
    out += glow("bulb_purple", (0.65, 0.20, 1.0), 600)
    out += glow("bulb_blue", (0.25, 0.45, 1.0), 600)
    for name in SIGNS:
        img, gl = f"textures/{TEX}sign_{name}.jpg", f"textures/{TEX}sign_{name}_glow.jpg"
        out += [T + f"sign_{name}", "{", f"\tqer_editorimage {img}", "\tsurfaceparm nomarks",
                "\tq3map_surfacelight 180", f"\tq3map_lightImage {gl}",
                "\t{", f"\t\tmap {img}", "\t\trgbGen identity", "\t}",
                "\t{", "\t\tmap $lightmap", "\t\tblendFunc GL_DST_COLOR GL_ZERO", "\t\trgbGen identity", "\t}",
                "\t{", f"\t\tmap {gl}", "\t\tblendFunc GL_ONE GL_ONE", "\t\trgbGen wave sin 0.9 0.1 0 0.6", "\t}",
                "}", ""]
    out += tinted("sign_frame", "textures/q3r_metals/plate01.tga", (0.22, 0.18, 0.16), metal)
    out += [T + "wire", "{", "\tqer_editorimage textures/q3r_signage/white.jpg", "\tsurfaceparm nonsolid",
            "\tsurfaceparm trans", "\tsurfaceparm nomarks", "\tsurfaceparm nolightmap", "\t{",
            "\t\tmap textures/q3r_signage/white.jpg", "\t\trgbGen const ( 0.06 0.06 0.06 )", "\t}", "}", ""]
    out += tinted("horse_mane", "textures/q3r_building/stucco01.jpg", (0.55, 0.36, 0.20))
    out += tinted("horse_saddle", "textures/q3r_building/stucco01.jpg", (0.80, 0.16, 0.14))
    out += ["models/mapobjects/q3r_funland/ferris_bulb", "{", "\tqer_editorimage models/mapobjects/q3r_funland/ferris_bulb.jpg",
            "\tsurfaceparm nomarks", "\t{", "\t\tmap models/mapobjects/q3r_funland/ferris_bulb.jpg",
            "\t\trgbGen wave sin 0.92 0.08 0 0.4", "\t}", "}", ""]
    out += invisible("boundary", "invisible but SOLID (Bullet only takes solid brushes); keeps cars in the park",
                     ("\tsurfaceparm noimpact",))
    path = ROOT / "baseq3r" / "scripts" / f"{NAME}.shader"
    path.write_text("\n".join(out), encoding="utf-8")
    lst = ROOT / "baseq3r" / "scripts" / "shaderlist.txt"
    names = lst.read_text(encoding="utf-8").splitlines()
    if NAME not in names:
        names.append(NAME)
        lst.write_text("\n".join(names) + "\n", encoding="utf-8")


# ---------------------------------------------------------------- checks and output

def clear(x, y, z, r=40, h=20):
    for planes in SOLIDS:
        hit = True
        for n, d in planes:
            reach = r * (abs(n[0]) + abs(n[1])) + h * abs(n[2])
            if dot(n, (x, y, z)) - reach > d:
                hit = False
                break
        if hit:
            return False
    return True


def validate():
    starts = [e for e in ENTITIES if e["classname"] == "info_player_deathmatch"]
    pickups = [e for e in ENTITIES if e["classname"].startswith(("item_", "ammo_", "weapon_", "rally_")) and e["classname"] != "rally_scripted_object"]
    bad = []
    for e in starts:
        x, y, z = map(float, e["origin"].split())
        if not clear(x, y, z, r=56, h=20):
            bad.append(e)
    for e in pickups:
        x, y, z = map(float, e["origin"].split())
        if not clear(x, y, z, r=20, h=14):
            bad.append(e)
    assert not bad, bad
    # spawns apart from each other
    pos = [tuple(map(float, e["origin"].split())) for e in starts]
    min_gap = min(math.dist(a[:2], b[:2]) for i, a in enumerate(pos) for b in pos[i + 1:])
    assert min_gap > 500, min_gap

    def free(pts, z_of):
        return all(clear(x, y, z_of(x, y) + 24, r=34, h=12) for x, y in pts)
    lines = {}
    # the flume all round (centre line, floor height)
    ring = []
    for side in "SNWE":
        for s in np.linspace(-FO + 80, FO - 80, 80):
            ring.append((side, *side_xy(side, s, I + CW / 2), s))
    lines["flume"] = all(clear(x, y, side_z(s) + 24, r=34, h=12) for _, x, y, s in ring)
    lines["avenue"] = free([(0, y) for y in np.linspace(-2150, -650, 40)], lambda x, y: 2)
    lines["under_wheel"] = free([(0, y) for y in np.linspace(700, 2150, 40)], lambda x, y: 2)
    xm = (COASTER_X[0] + COASTER_X[1]) / 2
    lines["under_deck"] = free([(xm, y) for y in np.linspace(-DECK_Y + 60, DECK_Y - 60, 20)], lambda x, y: 0)

    def deck_z(x, y):
        a = abs(y)
        return DECK if a <= DECK_Y else DECK * (RAMP_Y - a) / (RAMP_Y - DECK_Y)
    lines["coaster_top"] = all(clear(xm, y, deck_z(xm, y) + 30, r=30, h=8)
                               for y in np.linspace(-RAMP_Y + 40, RAMP_Y - 40, 60))
    lines["bowl_floor"] = clear(BOWL_C[0], BOWL_C[1], -BOWL_D + 24, r=34, h=12)
    gx = (GHOST[0] + GHOST[1]) / 2
    u = [(gx - 190, y) for y in np.linspace(GHOST[2] - 100, GHOST[3] - 150, 20)] + \
        [(x, GHOST[3] - 150) for x in np.linspace(gx - 190, gx + 190, 10)] + \
        [(gx + 190, y) for y in np.linspace(GHOST[3] - 150, GHOST[2] - 100, 20)]
    lines["ghost_train"] = free(u, lambda x, y: 2)
    lines["hall_way_in"] = free([(x, 0) for x in np.linspace(-500, HALL[1] - 200, 20)], lambda x, y: 4)
    assert all(lines.values()), lines
    return {
        "map": NAME, "park": [2 * I, 2 * I], "flume": {"width": CW, "dip": DIP, "ramp": FLAT - RAMP_END,
                                                       "ramp_degrees": round(math.degrees(math.atan(-DIP / (FLAT - RAMP_END))), 1)},
        "coaster": {"deck": DECK, "deck_length": 2 * DECK_Y, "ramp_length": RAMP_Y - DECK_Y,
                    "ramp_degrees": round(math.degrees(math.atan(DECK / (RAMP_Y - DECK_Y))), 1),
                    "clearance_under_deck": DECK - DECK_T},
        "ferris_wheel": {"radius": WHEEL_R, "axle": WHEEL[2], "lowest_gondola": round(WHEEL[2] - WHEEL_R - 134),
                         "drive_under": "x -380..380"},
        "splash_pool": {"depth": BOWL_D, "degrees": round(math.degrees(math.atan(BOWL_D / (BOWL_H - BOWL_F))), 1)},
        "spawns": len(starts), "spawn_min_gap": round(min_gap), "paths_clear": lines,
        "brushes_world": len(BRUSHES),
        "brushes_movers": sum(len(e.get("_brushes", [])) for e in ENTITIES),
        "pickups": {c: sum(1 for e in pickups if e["classname"] == c) for c in sorted({e["classname"] for e in pickups})},
    }


def write_map():
    fields = {"classname": "worldspawn", "message": "Funland", "_ambient": "18", "_minlight": "14",
              "gridsize": "96 96 128", "_blocksize": "1024 1024 4096", "autoExposureMinMax": "-2 1",
              "weather": "rain", "weatherChance": "20", "weatherCycle": "120 240", "weatherStrength": "0.2 0.6",
              "weatherWind": "15 200"}
    text = ["// Generated by tools/maptools/make_funland.py. Q3 brush format.", "{"]
    text += [f'"{k}" "{v}"' for k, v in fields.items()]
    text += BRUSHES
    text.append("}")
    for ent in ENTITIES:
        body = [f'"{k}" "{v}"' for k, v in ent.items() if k != "_brushes"] + ent.get("_brushes", [])
        text.append("{\n" + "\n".join(body) + "\n}")
    target = ROOT / "baseq3r" / "maps" / f"{NAME}.map"
    target.write_text("\n".join(text) + "\n", encoding="ascii")
    arena = ROOT / "baseq3r" / "scripts" / f"{NAME}.arena"
    arena.write_text("\n".join([
        "{", f'map "{NAME}"', 'longname "Funland"', "fraglimit 20", 'type "q3r_dm q3r_team_dm"',
        'bots "Jim Bobby Sam Bee"', 'starts "12"', 'observerspots "0"', 'weapons "RL,RG,SG,PG,FT"',
        'powerups "Quad & Mines"', 'author "Q3Rally Team"', "}", ""]), encoding="ascii")
    return target


def overview(report):
    from PIL import Image, ImageDraw
    E = FO + 200
    size = 1100
    s = size / (2 * E)
    im = Image.new("RGB", (size, size), (34, 40, 30))
    d = ImageDraw.Draw(im, "RGBA")

    def P(x, y):
        return ((x + E) * s, (E - y) * s)
    colours = {"paving": (150, 144, 134), "flume": (96, 140, 160), "asphalt": (82, 82, 88), "cobbles": (128, 112, 96),
               "grass": (70, 110, 50), "pool": (80, 130, 170), "pool_floor": (70, 112, 150)}
    for pts, ztop, mat in sorted(FOOT, key=lambda f: f[1]):
        if ztop > 2000:
            continue
        hullp = pts[ConvexHull(pts).vertices] if len(np.unique(pts, axis=0)) > 2 else pts
        col = colours.get(mat)
        if col is None:
            g = int(min(235, 120 + ztop / 3))
            col = (g, g - 16, g - 36)
        d.polygon([P(*p) for p in hullp], fill=col + (255,))
    for e in ENTITIES:
        if "origin" not in e or e["classname"] in ("light", "func_rotating", "misc_ferris_wheel"):
            continue
        x, y, _ = map(float, e["origin"].split())
        u, v = P(x, y)
        c = e["classname"]
        if c == "info_player_deathmatch":
            a = math.radians(float(e["angle"]))
            d.ellipse([u - 6, v - 6, u + 6, v + 6], fill=(40, 200, 255))
            d.line([u, v, u + 14 * math.cos(a), v - 14 * math.sin(a)], fill=(40, 200, 255), width=2)
        elif c.startswith(("weapon_", "rally_weapon")):
            d.rectangle([u - 5, v - 5, u + 5, v + 5], fill=(230, 40, 40))
        elif c.startswith(("item_", "ammo_", "rally_item")):
            d.rectangle([u - 3, v - 3, u + 3, v + 3], fill=(250, 180, 0))
    # the wheel's circle seen from above is a line: draw where it turns
    d.line([P(-WHEEL_R, WHEEL[1]), P(WHEEL_R, WHEEL[1])], fill=(255, 255, 255), width=4)
    out = ROOT / "docs" / "maps" / "funland"
    out.mkdir(parents=True, exist_ok=True)
    im.save(out / "funland_layout.png")
    (out / "validation.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


def main():
    ground()
    paths()
    carousel()
    avenue()
    ferris_wheel()
    bumper_hall()
    coaster()
    splash_pool()
    ghost_train()
    shooting_gallery()
    food_court()
    signs()
    string_lights()
    bumper_cars()
    shell()
    players()
    items()
    report = validate()
    write_textures()
    write_shader()
    target = write_map()
    overview(report)
    print(json.dumps(report, indent=2))
    print("wrote", target)


if __name__ == "__main__":
    main()
