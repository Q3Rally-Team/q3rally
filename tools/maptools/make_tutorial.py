#!/usr/bin/env python3
"""Generate q3r_tutorial "Red Mesa Junction": the tutorial map, an old desert railway station.

    python3 tools/maptools/make_tutorial.py

A linear course in eight stations, late afternoon. Each station has a card
(target_tutorial), a test (trigger_tutorial, a gate, barrels) and ends at a
checkpoint; when it is done the car starts at the next station (target_position
"spot", see g_rally_tutorial.c). The layout follows the approved sketch
(docs/maps/tutorial/sketch.png, 10 units to a pixel):

  1 Drive       the station forecourt: three gates of cones
  2 Brake       stop in the marked box before the buffer stop
  3 Handbrake   the hairpin round the water tower
  4 NOS         the long straight along the line, a speed trap at the signal
  5 Lights      a dark tunnel through the mesa, the level crossing, a jump off
                the loading ramp
  6 Weapons     the freight yard: a machine gun, three barrels
  7 Race        a short run through checkpoint gates
  8 Modes       the roundhouse: every door a game mode; the finish on the turntable

The ground is one height field (desert dunes, two mesas, the course and the
railway flat) with the q3r_canyonrush ground layers and shaders (run
make_canyonrush.py first), collision as closed triangular detail brushes on a
128/256 grid. Rails and wagons are the q3r_rail models of Industrial Crossfire.
Writes the .map, index map, shader script, the generated textures, an
overview image and docs/maps/tutorial/validation.json.
Run with Python 3 + Pillow.
"""
from __future__ import annotations

import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
NAME = "q3r_tutorial"
TEX = "q3r_canyonrush/"          # desert ground, rock, sky
OWN = "q3r_tutorial/"            # this map's textures (cones, signs, buffer stop)
IND = "q3r_ctf4_03/"             # ballast, propclip
RAILM = "models/mapobjects/q3r_rail/"
DETAIL = 134217728
STEP = 128
FLOOR = -256
HX, HY = 7424, 6144              # half size of the ground
SAMPLE = 32
HW = 280                         # half width of the road
MESA_H = 820
TUNNEL_H = 300

LAYERS = ("sand", "track", "gravel", "rock", "cliff")
L_SAND, L_TRACK, L_GRAVEL, L_ROCK, L_CLIFF = range(5)
FRICTION = {L_SAND: "sand", L_TRACK: "dirt", L_GRAVEL: "gravel", L_ROCK: "plain", L_CLIFF: "plain"}

GRID, MAT, LEAVES, LEAFOF, TRIS = {}, {}, [], {}, []
BRUSHES, GROUPS, ENTITIES, SOLIDS, TRIGGERS = [], {}, [], [], []
BOUNDS = {"x0": -HX, "y0": -HY}


def P(px, py):
    """Sketch pixel to map units."""
    return ((px - 715) * 10.0, (620 - py) * 10.0)


# the course through the sketch, from the spawn to the turntable
COURSE = [(640, 470), (560, 470), (400, 470), (250, 470), (165, 468), (122, 420), (125, 360),
          (160, 318), (260, 280), (500, 252), (800, 252), (1000, 300), (1110, 350), (1180, 356),
          (1290, 360), (1322, 430), (1330, 520), (1318, 700), (1295, 790), (1150, 780), (900, 770),
          (650, 780), (562, 832), (620, 900), (1000, 900), (1145, 980), (1000, 1060), (560, 1060),
          (430, 980), (322, 922)]
SPUR = [(250, 470), (120, 470)]                     # the buffer stop's dead end (station 2)
MESAS = [[(1060, 140), (1400, 140), (1400, 470), (1300, 525), (1150, 475), (1090, 420)],
         [(60, 130), (300, 130), (225, 205), (60, 228)]]
RAIL_Y = P(0, 600)[1]                               # the main line, all across
SIDING = (P(300, 650), P(1000, 650))
YARD = (P(560, 700), P(1160, 700))                  # wagons beside the yard road
BRANCH = (P(640, 600), P(560, 700))
TOWER = P(235, 368)
TURNTABLE, TT_R = P(260, 950), 640


def smooth(a, b, x):
    t = min(1.0, max(0.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


# ---------------------------------------------------------------- the course line

PATH, TAN, NOR, S = [], [], [], []


def catmull(points, step):
    pts = [P(*p) for p in points]
    pts = [pts[0]] + pts + [pts[-1]]
    out = []
    for k in range(1, len(pts) - 2):
        p0, p1, p2, p3 = pts[k - 1], pts[k], pts[k + 1], pts[k + 2]
        n = max(2, int(math.dist(p1, p2) / 8))
        for j in range(n):
            t = j / n
            t2, t3 = t * t, t * t * t
            out.append(tuple(0.5 * (2 * p1[i] + (-p0[i] + p2[i]) * t + (2 * p0[i] - 5 * p1[i] + 4 * p2[i] - p3[i]) * t2
                                    + (-p0[i] + 3 * p1[i] - 3 * p2[i] + p3[i]) * t3) for i in range(2)))
    out.append(pts[-2])
    res, acc = [out[0]], 0.0
    for a, b in zip(out, out[1:]):
        acc += math.dist(a, b)
        if acc >= step:
            res.append(b)
            acc = 0.0
    return res


def build_path():
    PATH.extend(catmull(COURSE, SAMPLE))
    s = 0.0
    for i, p in enumerate(PATH):
        if i:
            s += math.dist(PATH[i - 1], p)
        S.append(s)
        a, b = PATH[max(0, i - 2)], PATH[min(len(PATH) - 1, i + 2)]
        l = math.dist(a, b) or 1
        t = ((b[0] - a[0]) / l, (b[1] - a[1]) / l)
        TAN.append(t)
        NOR.append((-t[1], t[0]))


BUCKET = 512
HASH = {}
EXTRA = []      # other flat roads: (sample points)


def hash_points():
    for i, (x, y) in enumerate(PATH):
        HASH.setdefault((int(x // BUCKET), int(y // BUCKET)), []).append(("c", i, x, y))
    a, b = P(*SPUR[0]), P(*SPUR[1])
    n = int(math.dist(a, b) // SAMPLE)
    for k in range(n + 1):
        x, y = a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n
        HASH.setdefault((int(x // BUCKET), int(y // BUCKET)), []).append(("s", k, x, y))


def nearest(x, y, radius=1600):
    """Distance to the road (course or spur) and the course index (or None)."""
    best, idx = 1e9, None
    r = int(radius // BUCKET) + 1
    bx, by = int(x // BUCKET), int(y // BUCKET)
    for i in range(bx - r, bx + r + 1):
        for j in range(by - r, by + r + 1):
            for kind, k, px, py in HASH.get((i, j), ()):
                d = (px - x) ** 2 + (py - y) ** 2
                if d < best:
                    best, idx = d, (k if kind == "c" else None)
    return math.sqrt(best), idx


def index_at(px, py):
    """The course sample nearest to a sketch point."""
    x, y = P(px, py)
    return min(range(len(PATH)), key=lambda i: (PATH[i][0] - x) ** 2 + (PATH[i][1] - y) ** 2)


# ---------------------------------------------------------------- the ground

def seg_dist(x, y, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    t = max(0.0, min(1.0, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy)))
    return math.hypot(x - a[0] - t * dx, y - a[1] - t * dy)


def poly_sd(x, y, poly):
    """Signed distance to a sketch polygon (negative inside)."""
    pts = [P(*p) for p in poly]
    d = min(seg_dist(x, y, a, b) for a, b in zip(pts, pts[1:] + pts[:1]))
    inside = False
    for (ax, ay), (bx, by) in zip(pts, pts[1:] + pts[:1]):
        if (ay > y) != (by > y) and x < ax + (y - ay) * (bx - ax) / (by - ay):
            inside = not inside
    return -d if inside else d


def rail_dist(x, y):
    d = abs(y - RAIL_Y)
    for a, b in (SIDING, YARD, BRANCH):
        d = min(d, seg_dist(x, y, a, b))
    return d


def mesa(x, y):
    best = 0.0
    for k, poly in enumerate(MESAS):
        sd = poly_sd(x, y, poly) + 60 * math.sin(x / 310 + k) * math.cos(y / 270)
        top = (MESA_H if k == 0 else 620) + 50 * math.cos(x / 700) * math.sin(y / 650)
        best = max(best, top * smooth(-40, 260, -sd))
    return best


def height(x, y):
    d, _ = nearest(x, y)
    dunes = 12 * math.cos(x / 530) * math.cos(y / 610) + 18 * math.cos(x / 1300 + 1) * math.cos(y / 1100)
    flat = min(smooth(HW + 60, HW + 700, d), smooth(160, 600, rail_dist(x, y)),
               smooth(TT_R + 900, TT_R + 1500, math.dist((x, y), TURNTABLE)))
    z = (dunes + 18) * flat
    m = mesa(x, y)
    if m > 0:
        m *= smooth(HW + 40, HW + 220, d)        # the course cuts through
        z = max(z, m)
    edge = min(HX - abs(x), HY - abs(y))
    return z + 900 * (1 - smooth(0, 1600, edge)) * smooth(HW + 60, HW + 500, d)


def build_terrain():
    raw = {}
    for y in range(-HY, HY + 1, STEP):
        for x in range(-HX, HX + 1, STEP):
            raw[x, y] = height(x, y)
    GRID.update(raw)
    for (x, y), z in raw.items():
        gx = (raw.get((x + STEP, y), z) - raw.get((x - STEP, y), z)) / (2 * STEP)
        gy = (raw.get((x, y + STEP), z) - raw.get((x, y - STEP), z)) / (2 * STEP)
        slope = math.hypot(gx, gy)
        d, _ = nearest(x, y)
        if slope > 0.9:
            m = L_CLIFF
        elif slope > 0.45:
            m = L_ROCK
        elif d < HW - 30:
            m = L_TRACK
        elif d < HW + 90 or rail_dist(x, y) < 120:
            m = L_GRAVEL
        else:
            patch = math.cos(x / 370) * math.cos(y / 430) + 0.5 * math.cos(x / 157) * math.cos(y / 181)
            m = L_GRAVEL if patch > 1.15 else L_SAND
        MAT[x, y] = m
    big = 2 * STEP
    for cy in range(-HY, HY, big):
        for cx in range(-HX, HX, big):
            pts = [(cx + i * STEP, cy + j * STEP) for i in range(3) for j in range(3)]
            a, b = raw[cx, cy], raw[cx + big, cy]
            c, d = raw[cx + big, cy + big], raw[cx, cy + big]
            hc = raw[cx + STEP, cy + STEP]
            diag = "ac" if abs((a + c) / 2 - hc) <= abs((b + d) / 2 - hc) else "bd"
            flat = max(abs(raw[p] - cell_height(cx, cy, big, diag, *p)) for p in pts) < 1.0
            if flat and len({MAT[p] for p in pts}) == 1:
                LEAVES.append((cx, cy, big))
            else:
                for fy in (cy, cy + STEP):
                    for fx in (cx, cx + STEP):
                        LEAVES.append((fx, fy, STEP))
    for (lx, ly, size) in LEAVES:
        if size == STEP:
            continue
        for (ax, ay), (bx, by) in (((lx, ly), (lx + size, ly)), ((lx + size, ly), (lx + size, ly + size)),
                                   ((lx, ly + size), (lx + size, ly + size)), ((lx, ly), (lx, ly + size))):
            GRID[(ax + bx) // 2, (ay + by) // 2] = (GRID[ax, ay] + GRID[bx, by]) / 2
    for k in GRID:
        GRID[k] = round(GRID[k] * 8) / 8
    order = ("plain", "sand", "gravel", "dirt")
    for (lx, ly, size) in LEAVES:
        a, b = (lx, ly, GRID[lx, ly]), (lx + size, ly, GRID[lx + size, ly])
        c, d = (lx + size, ly + size, GRID[lx + size, ly + size]), (lx, ly + size, GRID[lx, ly + size])
        hc = height(lx + size / 2, ly + size / 2) if size == STEP else (a[2] + c[2]) / 2
        diag = "ac" if abs((a[2] + c[2]) / 2 - hc) <= abs((b[2] + d[2]) / 2 - hc) else "bd"
        for fx in range(lx, lx + size, STEP):
            for fy in range(ly, ly + size, STEP):
                LEAFOF[fx, fy] = (lx, ly, size, diag)
        tris = ((a, b, c), (a, c, d)) if diag == "ac" else ((a, b, d), (b, c, d))
        for tri in tris:
            TRIS.append(tri)
            classes = [FRICTION[MAT[p[0], p[1]]] for p in tri]
            major = max(set(classes), key=lambda k: (classes.count(k), order.index(k)))
            prism(tri, TEX + "t_" + major, group=major)


def cell_height(x0, y0, size, diag, x, y):
    u, v = (x - x0) / size, (y - y0) / size
    a, b = GRID[x0, y0], GRID[x0 + size, y0]
    c, d = GRID[x0 + size, y0 + size], GRID[x0, y0 + size]
    if diag == "ac":
        if v <= u:
            return a + (b - a) * u + (c - b) * v
        return a + (c - d) * u + (d - a) * v
    if u + v <= 1:
        return a + (b - a) * u + (d - a) * v
    return c + (d - c) * (1 - u) + (b - c) * (1 - v)


def ground(x, y):
    fx = BOUNDS["x0"] + math.floor((x - BOUNDS["x0"]) / STEP) * STEP
    fy = BOUNDS["y0"] + math.floor((y - BOUNDS["y0"]) / STEP) * STEP
    lx, ly, size, diag = LEAFOF[fx, fy]
    return cell_height(lx, ly, size, diag, x, y)


# ---------------------------------------------------------------- brushes

def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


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


def face(points, material, scale=0.5, detail=True):
    p = " ".join("( %s )" % " ".join(num(v) for v in xyz) for xyz in points)
    return f"{p} {material} 0 0 0 {num(scale)} {num(scale)} {DETAIL if detail else 0} 0 0"


def face_fit(n, p, material, x0, x1, z0, z1, tw=512, th=128):
    """A vertical face (outward normal n) whose texture spans exactly x0..x1 (world points, left to
    right seen from outside) and z0..z1 once (Q3 base texture axes)."""
    pts = plane(n, p)
    xmajor = abs(n[0]) >= abs(n[1])
    a, b = (x0[1], x1[1]) if xmajor else (x0[0], x1[0])
    ss = (b - a) / tw
    st = (z1 - z0) / th
    shift_s = -a / ss
    shift_t = z1 / st
    q = " ".join("( %s )" % " ".join(num(v) for v in xyz) for xyz in pts)
    return (f"{q} {material} {num(shift_s % tw)} {num(shift_t % th)} 0 {num(ss)} {num(st)} "
            f"{DETAIL} 0 0")


def banner(cx, cy, t, half, z0, z1, mat, frame):
    """A banner beam across direction t: the texture once on both broad sides, readable from both."""
    n = (-t[1], t[0])
    faces = []
    for sgn in (1, -1):
        nn = (t[0] * sgn, t[1] * sgn, 0)
        p = (cx + nn[0] * 6, cy + nn[1] * 6, z0)
        right = (-nn[1], nn[0])                       # left to right seen from outside
        x0 = (cx - right[0] * half, cy - right[1] * half)
        x1 = (cx + right[0] * half, cy + right[1] * half)
        faces.append(face_fit(nn, p, mat, x0, x1, z0, z1))
    for sgn in (1, -1):
        faces.append(face(plane((n[0] * sgn, n[1] * sgn, 0), (cx + n[0] * sgn * half, cy + n[1] * sgn * half, z0)),
                          frame))
    faces.append(face(plane((0, 0, 1), (cx, cy, z1)), frame))
    faces.append(face(plane((0, 0, -1), (cx, cy, z0)), frame))
    brush(faces)


def gantry(cx, cy, t, reach, label):
    """Two posts and a banner across the road: start, checkpoint, finish."""
    n = (-t[1], t[0])
    for sgn in (-1, 1):
        x, y = cx + n[0] * sgn * reach, cy + n[1] * sgn * reach
        cylinder(x, y, 12, ground(x, y) - 10, ground(cx, cy) + 380, OWN + "steel", sides=8)
    banner(cx, cy, t, reach + 12, ground(cx, cy) + 300, ground(cx, cy) + 375, OWN + "banner_" + label,
           OWN + "steel")


def brush(faces, group=None, into=None):
    text = "{\n" + "\n".join(faces) + "\n}"
    if into is not None:
        into.append(text)
    else:
        (BRUSHES if group is None else GROUPS.setdefault(group, [])).append(text)


def prism(vertices, material, group=None):
    a, b, c = vertices
    faces = [face((a, c, b), material, scale=1),
             face(plane((0, 0, -1), (0, 0, FLOOR)), "common/caulk")]
    for p, q in ((a, b), (b, c), (c, a)):
        faces.append(face(((p[0], p[1], FLOOR), p, q), "common/caulk"))
    brush(faces, group)


def polytope(planes):
    eq = [(n, sum(a * b for a, b in zip(n, p))) for n, p in planes]
    out = []
    for i in range(len(eq)):
        for j in range(i + 1, len(eq)):
            for k in range(j + 1, len(eq)):
                (n1, d1), (n2, d2), (n3, d3) = eq[i], eq[j], eq[k]
                c23, c31, c12 = cross(n2, n3), cross(n3, n1), cross(n1, n2)
                det = sum(a * b for a, b in zip(n1, c23))
                if abs(det) < 1e-9:
                    continue
                p = tuple((d1 * c23[m] + d2 * c31[m] + d3 * c12[m]) / det for m in range(3))
                if all(sum(a * b for a, b in zip(n, p)) <= d + 0.01 for n, d in eq):
                    out.append(p)
    return out


def convex(planes, solid=True, scale=0.5, detail=True, into=None):
    """(outward normal, point, material) planes."""
    brush([face(plane(n, p), m, scale=scale, detail=detail) for n, p, m in planes], into=into)
    if solid and into is None:
        corners = polytope([(n, p) for n, p, _ in planes])
        SOLIDS.append((tuple(min(c[i] for c in corners) for i in range(3)),
                       tuple(max(c[i] for c in corners) for i in range(3))))


def obox(cx, cy, t, along, across, z0, z1, mat, side=None, solid=True, top=None, into=None):
    """Box turned to the direction t (unit), centred on cx, cy."""
    n = (-t[1], t[0])
    side = side or mat
    convex([((t[0], t[1], 0), (cx + t[0] * along, cy + t[1] * along, z0), side),
            ((-t[0], -t[1], 0), (cx - t[0] * along, cy - t[1] * along, z0), side),
            ((n[0], n[1], 0), (cx + n[0] * across, cy + n[1] * across, z0), mat),
            ((-n[0], -n[1], 0), (cx - n[0] * across, cy - n[1] * across, z0), mat),
            ((0, 0, 1), (cx, cy, z1), top or side), ((0, 0, -1), (cx, cy, z0), side)],
           solid=solid, into=into)


def box(lo, hi, mat, top=None, solid=True):
    (ax, ay, az), (bx, by, bz) = lo, hi
    convex([((0, 0, -1), (ax, ay, az), mat), ((0, 0, 1), (bx, by, bz), top or mat),
            ((-1, 0, 0), (ax, ay, az), mat), ((1, 0, 0), (bx, by, bz), mat),
            ((0, -1, 0), (ax, ay, az), mat), ((0, 1, 0), (bx, by, bz), mat)], solid=solid)


def cylinder(x, y, r, z0, z1, mat, sides=12, taper=0.0, top=None, into=None, solid=True):
    planes = [((0, 0, -1), (x, y, z0), mat), ((0, 0, 1), (x, y, z1), top or mat)]
    for k in range(sides):
        a = 2 * math.pi * (k + 0.5) / sides
        planes.append(((math.cos(a), math.sin(a), taper), (x + r * math.cos(a), y + r * math.sin(a), z0), mat))
    convex(planes, into=into, solid=solid)


def hexa(corners, mat, solid=True):
    """Convex 8-corner block: corners 0-3 one end (ring order), 4-7 the other."""
    c = [sum(p[i] for p in corners) / 8 for i in range(3)]
    quads = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    planes = []
    for q in quads:
        p0, p1, p2 = corners[q[0]], corners[q[1]], corners[q[2]]
        n = cross(tuple(b - a for a, b in zip(p0, p1)), tuple(b - a for a, b in zip(p0, p2)))
        if sum(nc * (pc - cc) for nc, pc, cc in zip(n, p0, c)) < 0:
            n = tuple(-v for v in n)
        planes.append((n, p0, mat))
    convex(planes, solid=solid)


def entity(classname, x, y, z, **keys):
    fields = {"classname": classname, "origin": f"{round(x)} {round(y)} {round(z)}", **keys}
    ENTITIES.append(fields)
    return fields


def heading(i):
    return math.degrees(math.atan2(TAN[i][1], TAN[i][0]))


def at(i, lateral=0.0):
    x, y = PATH[i]
    return x + NOR[i][0] * lateral, y + NOR[i][1] * lateral


# ---------------------------------------------------------------- the course's entities

def gate(classname, i, depth=128, reach=None, z1=420, tex=None, lateral=0.0, **keys):
    """A trigger brush entity across the road at course sample i (from i on, depth units long)."""
    (px, py), t, n = PATH[i], TAN[i], NOR[i]
    reach = reach or HW + 160
    cx, cy = px + t[0] * depth / 2 + n[0] * lateral, py + t[1] * depth / 2 + n[1] * lateral
    tex = tex or {"rally_checkpoint": "common/checkpoint", "rally_start": "common/startfinish",
                  "rally_finish": "common/startfinish"}.get(classname, "common/trigger")
    z = ground(px, py)
    body = []
    obox(cx, cy, t, depth / 2, reach, z - 80, z + z1, tex, into=body)
    keys = {"classname": classname, **{k: str(v) for k, v in keys.items()}}
    TRIGGERS.append("{\n" + "\n".join(f'"{k}" "{v}"' for k, v in keys.items()) + "\n" + body[0] + "\n}")


def marker(classname, i, name, **keys):
    x, y = PATH[i]
    return entity(classname, x, y, ground(x, y) + 40, targetname=name, angle=f"{heading(i):.0f}", **keys)


CARD_N = [0]


def card(name, station, title, text, flags=0, **keys):
    CARD_N[0] += 1
    x, y = P(40 + 24 * CARD_N[0], 1100)
    entity("target_tutorial", x, y, 200, targetname=name, station=str(station), title=title, text=text,
           **({"spawnflags": str(flags)} if flags else {}), **{k: str(v) for k, v in keys.items()})


def checkpoint(i, number, spot=None, **keys):
    """A checkpoint gate (128 deep) at sample i; spot: a target_position 240 past its end."""
    gate("rally_checkpoint", i, number=number, target=f"cp{number}", **keys)
    marker("info_notnull", max(0, i - 4), f"cp{number}")
    j = i + 2
    gantry(PATH[j][0], PATH[j][1], TAN[j], HW + 60, f"cp{number}")
    if spot:
        marker("target_position", i + (128 + 240) // SAMPLE, spot, checkpoint=number + 1)


def stations():
    """Cards, tests, checkpoints and the start spots of the eight stations (see the module text)."""
    DONE, RETRY = 1, 2
    # start: the forecourt in front of the station building
    i_spawn, i_start = index_at(632, 470), index_at(575, 470)
    x, y = PATH[i_spawn]
    entity("info_player_start", x, y, ground(x, y) + 48, angle=f"{heading(i_spawn):.0f}")
    entity("info_player_deathmatch", x, y, ground(x, y) + 48, angle=f"{heading(i_spawn):.0f}")
    gate("rally_start", i_start, target="start")
    gantry(PATH[i_start + 2][0], PATH[i_start + 2][1], TAN[i_start + 2], HW + 60, "start")
    marker("target_position", i_start + (128 + 240) // SAMPLE, "at1", checkpoint=1)
    marker("info_notnull", i_spawn, "start")
    sx, sy = at(i_start, -HW - 90)
    entity("rally_startlight", sx, sy, ground(sx, sy), angle=f"{heading(i_start) + 90:.0f}")
    gate("trigger_multiple", index_at(700, 470), depth=600, target="st1", wait=-1)

    # 1 drive: three gates of cones
    card("st1", 1, "Drive", "{+forward} accelerates, {+left} {+right} steer. Drive through the three gates of cones.",
         what="Gates", count=3, target="st1done")
    card("st1retry", 1, "Drive", "You missed a gate. Steer with {+left} {+right} between the cones.", RETRY,
         status="Back to the start", spot="at1", checkpoint=1)
    card("st1done", 1, "Drive", "{+forward} accelerates, {+left} {+right} steer.|"
         "Each station ends at a checkpoint gate: the bar at the top counts them.", DONE,
         status="Brake at the buffer stop", spot="at2", checkpoint=2, target="st2")
    for k, px in enumerate((500, 440, 380)):
        i = index_at(px, 470)
        off = (-170, 170, -170)[k]
        for lat in (off - 150, off + 150):
            cx, cy = at(i, lat)
            cylinder(cx, cy, 14, ground(cx, cy) - 4, ground(cx, cy) + 40, OWN + "cone", sides=8, taper=0.3,
                     solid=False)
        gate("trigger_tutorial", i, depth=48, reach=136, lateral=off, target="st1")
    gate("trigger_multiple", index_at(350, 470), target="st1retry", wait=2)
    checkpoint(index_at(320, 470), 1, spot="at2")

    # 2 brake: stand still in the box before the buffer stop
    card("st2", 2, "Brake", "Stop in the marked box: brake with {+back} until the car stands.")
    card("st2retry", 2, "Brake", "You missed the box. Brake earlier with {+back}.", RETRY,
         status="Back to the start of the forecourt", spot="at2", checkpoint=2)
    card("st2done", 2, "Brake", "{+back} brakes; once the car stands, it reverses.|Brake before the corner, not in it.",
         DONE, status="Handbrake at the water tower", spot="at3", checkpoint=3, target="st3")
    i0, i1 = index_at(250, 470), index_at(212, 470)
    gate("trigger_tutorial", i0, depth=S[i1] - S[i0], reach=HW + 40, target="st2done", spawnflags=1)
    for i in (i0, i1):
        cx, cy = at(i, 0)
        obox(cx, cy, TAN[i], 8, HW - 20, ground(cx, cy) - 6, ground(cx, cy) + 1.5, OWN + "paint", solid=False)
    gate("trigger_multiple", index_at(196, 470), depth=64, target="st2retry", wait=2)
    checkpoint(index_at(188, 469), 2, spot="at3")

    # 3 handbrake: the hairpin round the water tower
    card("st3", 3, "Handbrake", "Round the water tower: pull the handbrake {+button14} in the hairpin "
         "to swing the back of the car round.")
    card("st3done", 3, "Handbrake", "{+button14} locks the rear wheels: the car turns tighter.|"
         "Let go before the exit and accelerate.", DONE, status="NOS on the long straight",
         spot="at4", checkpoint=4, target="st4")
    gate("trigger_multiple", index_at(300, 272), target="st3done", wait=-1)
    checkpoint(index_at(330, 268), 3, spot="at4")

    # 4 NOS: a speed trap at the signal
    card("st4", 4, "NOS", "Pick up NOS, then hold {+speed} on the approach to the signal. Pass it at "
         f"{TRAP_KMH} km/h or faster.")
    card("st4retry", 4, "NOS", "Pass the signal at {need} or faster with NOS active. Your speed was {speed}. "
         "Hold {+speed} to use NOS.", RETRY,
         status="Back to the start of the straight", spot="at4", checkpoint=4)
    card("st4done", 4, "NOS", "{+speed} burns NOS: the bar under the speed shows what is left.|"
         "NOS bottles lie along many tracks.", DONE, status="Lights in the tunnel", spot="at5", checkpoint=5,
         target="st5")
    for px, lat in ((420, -70), (470, 70)):
        cx, cy = at(index_at(px, 258), lat)
        entity("rally_item_turbo", cx, cy, ground(cx, cy) + 24, wait="2", count="10000")
    i_trap = index_at(790, 252)
    gate("trigger_tutorial", i_trap, depth=64, target="st4done", target2="st4retry", minspeed=TRAP_KMH,
         spawnflags=4)
    signal(i_trap)
    checkpoint(index_at(860, 262), 4, spot="at5")

    # 5 lights and terrain: the tunnel, the level crossing, the loading ramp
    card("st5", 5, "Lights", "Switch on the headlights with {headlights} and drive through the tunnel.")
    card("st5retry", 5, "Lights", "The lights are off. Press {headlights} before the tunnel.", RETRY,
         status="Back to the tunnel", spot="at5", checkpoint=5)
    card("st5lit", 5, "Lights", "Lights on. Now over the level crossing and off the loading ramp: "
         "let go of the throttle in the air.")
    card("st5done", 5, "Lights", "{headlights} switches the headlights on and off.|"
         "Bumps and jumps: let go of the throttle in the air, land straight.", DONE,
         status="Weapons in the freight yard", spot="at6", checkpoint=6, target="st6")
    gate("trigger_tutorial", index_at(1215, 357), depth=64, reach=HW + 20, z1=TUNNEL_H - 20,
         target="st5lit", target2="st5retry", spawnflags=2)
    gate("trigger_multiple", index_at(1300, 778), target="st5done", wait=-1)
    checkpoint(index_at(1250, 786), 5, spot="at6")

    # 6 weapons: the machine gun and three barrels beside the wagons
    card("st6", 6, "Weapons", "Pick up the machine gun and hit the three barrels with {+attack}.",
         what="Barrels", count=3, target="st6done")
    card("st6retry", 6, "Weapons", "Hit all three barrels first. {+attack} fires.", RETRY,
         status="Back to the freight yard", spot="at6", checkpoint=6)
    card("st6done", 6, "Weapons", "Drive over a weapon to pick it up; {+attack} fires.|"
         "{+button12} fires a rear weapon, {dropWeapon} drops it.", DONE,
         status="A short race", spot="at7", checkpoint=7, target="st7")
    cx, cy = at(index_at(1160, 780), 0)
    entity("weapon_machinegun", cx, cy, ground(cx, cy) + 24)
    for px in (1010, 880, 760):
        i = index_at(px, 772)
        side = 1 if NOR[i][1] > 0 else -1          # the wagons' side (north)
        bx, by = at(i, side * (HW + 230))
        z = ground(bx, by)
        body = []
        cylinder(bx, by, 30, z - 8, z + 92, OWN + "barrel", sides=10, top=OWN + "barrel_top", into=body)
        TRIGGERS.append('{\n"classname" "func_breakable"\n"target" "st6"\n"health" "20"\n"spawnflags" "8192"\n'
                        + body[0] + "\n}")
    gate("trigger_multiple", index_at(612, 792), target="st6retry", wait=2)
    checkpoint(index_at(590, 812), 6, spot="at7")

    # 7 race: checkpoint gates
    card("st7", 7, "Race", "A race is a run through checkpoint gates in order. Drive through every gate: "
         "miss one and you must go back for it.")
    card("st7done", 7, "Race", "The checkpoints count in order: the HUD shows where you are.|"
         "The time runs from the start line to the finish.", DONE, status="The modes at the roundhouse",
         spot="at8", checkpoint=10, target="st8")
    checkpoint(index_at(800, 900), 7)
    checkpoint(index_at(1130, 1030), 8)
    checkpoint(index_at(640, 1060), 9, spot="at8", target2="st7done")

    # 8 modes: the roundhouse; the finish on the turntable
    card("st8", 8, "Modes", "Every door of the roundhouse is a game mode: drive up to a door to read about it. "
         "The finish is under the gantry in the middle of the turntable.")
    for key, (title, text) in MODE_CARDS.items():
        card("mode_" + key, 8, title, text)
    cx, cy = TURNTABLE
    t = TAN[-1]
    body = []
    obox(cx, cy, t, 220, 260, ground(cx, cy) - 40, ground(cx, cy) + 400, "common/startfinish", into=body)
    TRIGGERS.append('{\n"classname" "rally_finish"\n"target" "finish"\n' + body[0] + "\n}")
    entity("info_notnull", cx - t[0] * 300, cy - t[1] * 300, ground(cx, cy) + 40, targetname="finish",
           angle=f"{math.degrees(math.atan2(t[1], t[0])):.0f}")
    gantry(cx, cy, t, 300, "finish")


TRAP_KMH = 90


# ---------------------------------------------------------------- buildings and props

def signal(i):
    """The semaphore signal at the speed trap, beside the road."""
    x, y = at(i, -HW - 120)
    z = ground(x, y)
    cylinder(x, y, 10, z - 8, z + 520, OWN + "steel", sides=8)
    t = (TAN[i][0], TAN[i][1])
    obox(x - t[0] * 4, y - t[1] * 4, t, 6, 60, z + 440, z + 470, OWN + "signal_arm", solid=False)


def railway():
    def track(a, b, skip=()):
        """track.md3 pieces (256 long, rails at +-36) from a to b on ballast; skip: (lo, hi) along."""
        L = math.dist(a, b)
        t = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
        n = max(1, round(L / 256))
        seg = L / n
        ang = math.degrees(math.atan2(t[1], t[0]))
        for k in range(n):
            c = (k + 0.5) * seg
            if any(lo - 128 < c < hi + 128 for lo, hi in skip):
                continue
            x, y = a[0] + t[0] * c, a[1] + t[1] * c
            entity("misc_model", x, y, 0, angle=f"{ang:.2f}", model=RAILM + "track.md3",
                   modelscale_vec=f"{seg / 256:.4f} 1 1")
            obox(x, y, t, seg / 2, 74, -16, 2, IND + "ballast", solid=False)
        for off in (-36, 36):
            obox((a[0] + b[0]) / 2 + t[1] * -off, (a[1] + b[1]) / 2 + t[0] * off, t, L / 2, 4, 0, 7,
                 IND + "propclip", solid=False)
    xc = PATH[index_at(1328, 600)][0]
    track((-HX + 200, RAIL_Y), (HX - 200, RAIL_Y), skip=[(xc + HX - 200 - 300, xc + HX - 200 + 300)])
    # the level crossing: planks between and beside the rails
    box((xc - HW - 60, RAIL_Y - 70, -8), (xc + HW + 60, RAIL_Y + 70, 7), OWN + "planks")
    track(*SIDING)
    track(*YARD)
    track(*BRANCH)
    # the buffer stop at the end of the spur
    bx, by = P(*SPUR[1])
    box((bx - 50, by - 120, 0), (bx, by + 120, 90), OWN + "buffer")
    # wagons in the yard (q3r_rail models, invisible collision)
    (ax, ay), (bx, by) = YARD
    for k, name in enumerate(("boxcar_red", "tankcar", "boxcar_brown", "flatcar", "boxcar_grey")):
        x = ax + 500 + k * 1100
        y = ay + (by - ay) * (x - ax) / (bx - ax)
        entity("misc_model", x, y, 0, angle="0", model=RAILM + name + ".md3")
        box((x - 175, y - 52, 7), (x + 175, y + 52, 194 if name != "flatcar" else 40), IND + "propclip")
    # passenger platform and station building north of the main line
    x0, x1 = P(280, 0)[0], P(700, 0)[0]
    box((x0, RAIL_Y + 90, -20), (x1, RAIL_Y + 300, 40), OWN + "platform_edge", top=OWN + "platform")
    hx0, hx1 = P(330, 0)[0], P(540, 0)[0]
    box((hx0, RAIL_Y + 300, -20), (hx1, RAIL_Y + 640, 300), OWN + "station_wall", top=OWN + "roof")
    box((hx0 - 40, RAIL_Y + 260, 300), (hx1 + 40, RAIL_Y + 680, 324), OWN + "roof")
    sx = (hx0 + hx1) / 2
    banner(sx, RAIL_Y + 646, (0, 1), 260, 210, 340, OWN + "sign_station", OWN + "wood")


def water_tower():
    x, y = TOWER
    z = ground(x, y)
    for dx, dy in ((-110, -110), (110, -110), (110, 110), (-110, 110)):
        cylinder(x + dx, y + dy, 14, z - 10, z + 420, OWN + "wood", sides=6, taper=0.03)
    cylinder(x, y, 190, z + 400, z + 640, OWN + "tank", sides=16, top=OWN + "wood")
    cylinder(x, y, 200, z + 640, z + 700, OWN + "roof", sides=16, taper=0.9)


def tunnel():
    """A roof over the course's cut through the mesa: the dark tunnel."""
    lo, hi = index_at(1150, 356), index_at(1268, 360)
    for i in range(lo, hi, 4):
        x, y = PATH[i]
        z = ground(x, y)
        obox(x, y, TAN[i], SAMPLE * 2 + 8, HW + 260, z + TUNNEL_H, z + MESA_H + 60, TEX + "rock")
    for i in (lo, hi):
        x, y = PATH[i]
        z = ground(x, y)
        obox(x, y, TAN[i], 24, HW + 40, z + TUNNEL_H - 40, z + TUNNEL_H + 10, OWN + "wood")


def loading_ramp():
    i = index_at(1318, 690)
    t, n = TAN[i], NOR[i]
    x, y = PATH[i]
    z = ground(x, y)
    L, H, W = 360, 64, HW - 30
    pts = []
    for along, top in ((-L, 0), (0, H)):
        for lat in (-W, W):
            pts.append((x + t[0] * along + n[0] * lat, y + t[1] * along + n[1] * lat, z - 16))
    a0, a1, b0, b1 = pts
    hexa([a0, a1, b1, b0,
          (a0[0], a0[1], z - 1), (a1[0], a1[1], z - 1), (b1[0], b1[1], z + H), (b0[0], b0[1], z + H)],
         OWN + "ramp")


def roundhouse():
    cx, cy = TURNTABLE
    z = ground(cx, cy)
    cylinder(cx, cy, TT_R, z - 32, z + 6, OWN + "turntable", sides=32, top=OWN + "turntable")
    rx = 160
    box((cx - TT_R + 20, cy - rx / 2, z + 6), (cx + TT_R - 20, cy - rx / 2 + 12, z + 18), OWN + "steel",
        solid=False)
    for k, sign in enumerate(MODES):
        a = math.radians(-200 - k * 140 / (len(MODES) - 1))
        t = (math.cos(a), math.sin(a))
        r0, r1 = TT_R + 500, TT_R + 1300
        mx, my = cx + t[0] * (r0 + r1) / 2, cy + t[1] * (r0 + r1) / 2
        n = (-t[1], t[0])
        half = (r1 - r0) / 2
        for side in (-1, 1):
            wx, wy = mx + n[0] * side * 170, my + n[1] * side * 170
            obox(wx, wy, t, half, 16, z - 20, z + 330, OWN + "brick")
        obox(cx + t[0] * (r1 - 16), cy + t[1] * (r1 - 16), t, 16, 186, z - 20, z + 330, OWN + "brick")
        obox(mx, my, t, half + 30, 200, z + 330, z + 360, OWN + "roof")
        banner(cx + t[0] * (r0 + 6), cy + t[1] * (r0 + 6), t, 160, z + 250, z + 330, OWN + "sign_" + sign,
               OWN + "wood")
        entity("light", cx + t[0] * (r0 - 60), cy + t[1] * (r0 - 60), z + 380, light="350", _color="1 0.85 0.6")
        body = []
        obox(cx + t[0] * (r0 + 160), cy + t[1] * (r0 + 160), t, 140, 150, z - 40, z + 300, "common/trigger",
             into=body)
        TRIGGERS.append('{\n"classname" "trigger_multiple"\n"target" "mode_%s"\n"wait" "2"\n' % sign
                        + body[0] + "\n}")


MODES = ("racing", "derby", "elimination", "deathmatch", "ctf", "autoball", "drag")
MODE_TEXT = {"racing": ("RACING", "SPRINT · TEAM RACING"), "derby": ("DERBY", "LAST CAR STANDING"),
             "elimination": ("ELIMINATION", "LAST PLACE IS OUT"), "deathmatch": ("DEATHMATCH", "TEAM DM · RACING DM"),
             "ctf": ("CTF", "DOMINATION · KING OF THE HILL"), "autoball": ("AUTOBALL", "CAR FOOTBALL"),
             "drag": ("DRAG RACE", "QUARTER MILE")}


MODE_CARDS = {
    "racing": ("Racing", "Laps through the checkpoints; the first over the line wins. Sprint runs from A to B, "
               "Team Racing adds up the team."),
    "derby": ("Derby", "Demolition Derby: ram the others for points. Last Car Standing: the last car still "
              "running wins."),
    "elimination": ("Elimination", "A race in which the last car drops out, lap after lap, until one is left."),
    "deathmatch": ("Deathmatch", "Weapons on: the most frags win. Also as Team Deathmatch, and Racing "
                   "Deathmatch is a race with weapons."),
    "ctf": ("Team modes", "Capture the Flag: bring the other team's flag home. Domination: hold the points. "
            "King of the Hill: hold the hill."),
    "autoball": ("Autoball", "Car football: two teams push the big ball into the other goal."),
    "drag": ("Drag Race", "A straight duel: launch at the right revs and shift up in time."),
}


def dressing():
    railway()
    water_tower()
    tunnel()
    loading_ramp()
    roundhouse()
    entity("info_player_intermission", *P(560, 380), 900, angles="25 225 0")


# ---------------------------------------------------------------- shell

def shell():
    m, top = 64, max(GRID.values()) + 1800
    sky = TEX + "sky"
    for lo, hi, mat in (((-HX - m, -HY - m, FLOOR - 64), (HX + m, HY + m, FLOOR), "common/caulk"),
                        ((-HX - m, -HY - m, FLOOR), (-HX, HY + m, top), sky),
                        ((HX, -HY - m, FLOOR), (HX + m, HY + m, top), sky),
                        ((-HX, -HY - m, FLOOR), (HX, -HY, top), sky),
                        ((-HX, HY, FLOOR), (HX, HY + m, top), sky),
                        ((-HX - m, -HY - m, top), (HX + m, HY + m, top + m), sky)):
        (ax, ay, az), (bx, by, bz) = lo, hi
        brush([face(plane(nrm, pt), mat, detail=False) for nrm, pt in
               (((0, 0, -1), (ax, ay, az)), ((0, 0, 1), (bx, by, bz)), ((-1, 0, 0), (ax, ay, az)),
                ((1, 0, 0), (bx, by, bz)), ((0, -1, 0), (ax, ay, az)), ((0, 1, 0), (bx, by, bz)))])
    # invisible walls a little inside the edge hills
    e = 700
    for lo, hi in (((-HX, -HY, FLOOR), (-HX + e, HY, top)), ((HX - e, -HY, FLOOR), (HX, HY, top)),
                   ((-HX, -HY, FLOOR), (HX, -HY + e, top)), ((-HX, HY - e, FLOOR), (HX, HY, top))):
        box(lo, hi, TEX + "boundary", solid=False)


# ---------------------------------------------------------------- textures and shaders

def write_textures():
    from PIL import Image, ImageDraw, ImageFont
    out = ROOT / "baseq3r" / "textures" / "q3r_tutorial"
    out.mkdir(parents=True, exist_ok=True)
    font = ROOT / "launcher" / "assets" / "fonts" / "BarlowCondensed-Bold.ttf"

    def noise(im, amount, seed):
        import random
        rnd = random.Random(seed)
        px = im.load()
        for y in range(im.height):
            for x in range(im.width):
                k = rnd.randint(-amount, amount)
                px[x, y] = tuple(max(0, min(255, c + k)) for c in px[x, y])
        return im

    def stripes(w, h, a, b, n, vertical=False):
        im = Image.new("RGB", (w, h), a)
        d = ImageDraw.Draw(im)
        for k in range(n):
            if k % 2:
                if vertical:
                    d.rectangle((k * w // n, 0, (k + 1) * w // n - 1, h), fill=b)
                else:
                    d.rectangle((0, k * h // n, w, (k + 1) * h // n - 1), fill=b)
        return im

    noise(stripes(64, 64, (235, 110, 30), (240, 240, 235), 4), 6, 1).save(out / "cone.jpg", quality=90)
    noise(stripes(128, 64, (190, 30, 25), (235, 235, 230), 6, True), 6, 2).save(out / "buffer.jpg", quality=90)
    noise(Image.new("RGB", (64, 64), (232, 228, 214)), 8, 3).save(out / "paint.jpg", quality=90)
    noise(Image.new("RGB", (64, 64), (92, 96, 100)), 10, 4).save(out / "steel.jpg", quality=90)
    noise(stripes(128, 32, (200, 30, 25), (235, 235, 230), 4, True), 6, 5).save(out / "signal_arm.jpg", quality=90)
    # boards: weathered planks
    im = Image.new("RGB", (256, 256), (122, 86, 56))
    d = ImageDraw.Draw(im)
    for k in range(8):
        shade = 110 + (k * 37) % 30
        d.rectangle((0, k * 32, 256, k * 32 + 29), fill=(shade, int(shade * 0.72), int(shade * 0.48)))
        d.line((0, k * 32 + 30, 256, k * 32 + 30), fill=(60, 42, 28), width=2)
    noise(im, 10, 6).save(out / "wood.jpg", quality=90)
    noise(im.rotate(90), 10, 7).save(out / "planks.jpg", quality=90)
    noise(stripes(256, 256, (110, 78, 50), (98, 70, 46), 16, True), 8, 8).save(out / "tank.jpg", quality=90)
    # roof: rusty corrugated iron
    im = Image.new("RGB", (128, 128))
    px = im.load()
    for x in range(128):
        v = 0.75 + 0.25 * math.cos(x / 128 * 16 * math.pi)
        for y in range(128):
            px[x, y] = (int(120 * v), int(70 * v), int(48 * v))
    noise(im, 12, 9).save(out / "roof.jpg", quality=90)
    # adobe station wall, brick roundhouse, concrete platform, ramp, turntable
    noise(Image.new("RGB", (256, 256), (206, 170, 128)), 12, 10).save(out / "station_wall.jpg", quality=90)
    im = Image.new("RGB", (256, 256), (150, 72, 50))
    d = ImageDraw.Draw(im)
    for row in range(16):
        y = row * 16
        d.line((0, y, 256, y), fill=(190, 175, 150), width=2)
        for col in range(9):
            x = col * 32 + (16 if row % 2 else 0)
            d.line((x, y, x, y + 16), fill=(190, 175, 150), width=2)
    noise(im, 12, 11).save(out / "brick.jpg", quality=90)
    noise(Image.new("RGB", (128, 128), (170, 166, 156)), 10, 12).save(out / "platform.jpg", quality=90)
    noise(stripes(128, 128, (170, 166, 156), (230, 200, 40), 16), 8, 13).save(out / "platform_edge.jpg", quality=90)
    noise(stripes(128, 128, (140, 136, 128), (120, 116, 110), 8), 10, 14).save(out / "ramp.jpg", quality=90)
    noise(stripes(256, 256, (96, 90, 84), (82, 76, 70), 16, True), 10, 15).save(out / "turntable.jpg", quality=90)
    noise(stripes(64, 128, (40, 90, 130), (46, 100, 140), 8, True), 8, 16).save(out / "barrel.jpg", quality=90)
    noise(Image.new("RGB", (64, 64), (40, 90, 130)), 8, 17).save(out / "barrel_top.jpg", quality=90)

    def sign(name, big, small, w=512, h=128):
        im = Image.new("RGB", (w, h), (28, 26, 24))
        d = ImageDraw.Draw(im)
        d.rectangle((4, 4, w - 5, h - 5), outline=(225, 90, 40), width=4)
        f1 = ImageFont.truetype(str(font), 62)
        d.text((w // 2, 52), big, font=f1, fill=(245, 240, 230), anchor="mm")
        if small:
            f2 = ImageFont.truetype(str(font), 26)
            d.text((w // 2, 100), small, font=f2, fill=(225, 90, 40), anchor="mm")
        im.save(out / f"{name}.jpg", quality=92)
    sign("sign_station", "RED MESA JUNCTION", "ELEV. 4207 FT")

    def banner_tex(name, text, colour):
        im = Image.new("RGB", (512, 128), (24, 22, 20))
        d = ImageDraw.Draw(im)
        d.rectangle((0, 0, 511, 9), fill=colour)
        d.rectangle((0, 118, 511, 127), fill=colour)
        f = ImageFont.truetype(str(font), 84)
        d.text((256, 66), text, font=f, fill=(245, 240, 230), anchor="mm")
        im.save(out / f"banner_{name}.jpg", quality=92)
    banner_tex("start", "START", (225, 90, 40))
    banner_tex("finish", "FINISH", (46, 224, 82))
    for k in range(1, 10):
        banner_tex(f"cp{k}", f"CHECKPOINT {k}", (225, 90, 40))
    for key, (big, small) in MODE_TEXT.items():
        sign("sign_" + key, big, small)


def write_shader():
    lines = ["// Generated by tools/maptools/make_tutorial.py: q3r_tutorial (Red Mesa Junction)", ""]
    for name, parm in (("cone", "surfaceparm nonsolid"), ("paint", "surfaceparm nonsolid\n\tpolygonOffset"),
                       ("signal_arm", "surfaceparm nonsolid")):
        lines += [f"textures/q3r_tutorial/{name}", "{", "\tqer_editorimage textures/q3r_tutorial/" + name + ".jpg",
                  "\t" + parm, "\t{", f"\t\tmap textures/q3r_tutorial/{name}.jpg", "\t\trgbGen identity", "\t}",
                  "\t{", "\t\tmap $lightmap", "\t\tblendFunc GL_DST_COLOR GL_ZERO", "\t\trgbGen identity", "\t}",
                  "}", ""]
    (ROOT / "baseq3r" / "scripts" / "q3r_tutorial.shader").write_text("\n".join(lines), encoding="ascii")


def index_map():
    from PIL import Image
    nx, ny = 2 * HX // STEP + 1, 2 * HY // STEP + 1
    im = Image.new("L", (nx, ny))
    im.putdata([MAT[-HX + i * STEP, HY - j * STEP] for j in range(ny) for i in range(nx)])
    im.save(ROOT / "baseq3r" / "maps" / f"{NAME}_index.pcx")


# ---------------------------------------------------------------- checks

def validate():
    road = [ground(*PATH[i]) for i in range(len(PATH))]
    grade = max(abs(b - a) / SAMPLE for a, b in zip(road, road[1:]))
    tunnel_roof = min(ground(*PATH[i]) + TUNNEL_H for i in range(index_at(1150, 356), index_at(1268, 360)))
    # the gates of different legs must not overlap: other legs keep HW + 200 away
    close = []
    for i in range(0, len(PATH), 4):
        for j in range(i + 120, len(PATH), 4):
            if math.dist(PATH[i], PATH[j]) < 2 * HW + 160:
                close.append((i, j))
    starts = [e for e in ENTITIES if e["classname"] in ("info_player_start", "target_position")]
    for e in starts:
        x, y, z = map(float, e["origin"].split())
        for lo, hi in SOLIDS:
            assert not (x + 60 > lo[0] and x - 60 < hi[0] and y + 60 > lo[1] and y - 60 < hi[1]
                        and z + 30 > lo[2] and z - 60 < hi[2]), e
    return {"map": NAME, "course_length": round(S[-1]), "terrain_triangles": len(TRIS),
            "leaves": {s: sum(1 for c in LEAVES if c[2] == s) for s in (STEP, 2 * STEP)},
            "brushes": len(BRUSHES) + sum(len(v) for v in GROUPS.values()), "triggers": len(TRIGGERS),
            "road_max_grade_deg": round(math.degrees(math.atan(grade)), 1),
            "tunnel_roof_min_z": round(tunnel_roof), "legs_too_close": len(close)}


def overview(report):
    from PIL import Image, ImageDraw
    w = 1100
    sc = 2 * HX / w
    h = int(2 * HY / sc)
    im = Image.new("RGB", (w, h))
    pix = im.load()
    colors = {L_SAND: (214, 170, 120), L_TRACK: (150, 112, 80), L_GRAVEL: (165, 150, 130),
              L_ROCK: (150, 78, 52), L_CLIFF: (170, 92, 62)}
    zmax = max(GRID.values())
    for v in range(h):
        y = HY - v * sc
        gy = -HY + round((y + HY) / STEP) * STEP
        for u in range(w):
            x = -HX + u * sc
            gx = -HX + round((x + HX) / STEP) * STEP
            z = GRID[gx, gy]
            shade = 0.75 + 0.4 * z / zmax
            pix[u, v] = tuple(max(0, min(255, int(k * shade))) for k in colors[MAT[gx, gy]])
    d = ImageDraw.Draw(im)
    for e in ENTITIES:
        if e["classname"] in ("target_position", "info_player_start", "rally_item_turbo", "weapon_machinegun"):
            x, y, _ = map(float, e["origin"].split())
            u, v = (x + HX) / sc, (HY - y) / sc
            d.ellipse((u - 4, v - 4, u + 4, v + 4), fill="white" if e["classname"] != "rally_item_turbo" else "cyan")
    out = ROOT / "docs" / "maps" / "tutorial"
    out.mkdir(parents=True, exist_ok=True)
    im.save(out / "tutorial_layout.png")
    (out / "validation.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


def write_map():
    fields = {"classname": "worldspawn", "message": "Red Mesa Junction", "tutorial": "1", "tutorialStations": "8",
              "gravity": "1400", "_ambient": "18", "_minlight": "6", "gridsize": "128 128 256",
              "_blocksize": "1024 1024 4096"}
    text = ["// Generated by tools/maptools/make_tutorial.py. Q3 brush format.",
            "// Ground: maps/q3r_tutorial_index.pcx with the q3r_canyonrush ground shaders.", "{"]
    text += [f'"{k}" "{v}"' for k, v in fields.items()]
    text += BRUSHES
    text.append("}")
    for group in ("sand", "dirt", "gravel", "plain"):
        keys = {"classname": "func_group", "_terrain": f"ground, {group} friction",
                "_indexmap": f"maps/{NAME}_index.pcx", "_layers": str(len(LAYERS)),
                "_shader": TEX + "ter", "min": f"{-HX} {-HY} {FLOOR}", "max": f"{HX} {HY} 4096"}
        text.append("{\n" + "\n".join(f'"{k}" "{v}"' for k, v in keys.items()))
        text += GROUPS.get(group, [])
        text.append("}")
    text += TRIGGERS
    for ent in ENTITIES:
        text.append("{\n" + "\n".join(f'"{k}" "{v}"' for k, v in ent.items()) + "\n}")
    (ROOT / "baseq3r" / "maps" / f"{NAME}.map").write_text("\n".join(text) + "\n", encoding="ascii")


def main():
    build_path()
    hash_points()
    build_terrain()
    stations()
    dressing()
    shell()
    report = validate()
    index_map()
    write_textures()
    write_shader()
    write_map()
    overview(report)
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
