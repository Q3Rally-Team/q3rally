#!/usr/bin/env python3
"""Canyon Cruise (q3r_sk1), rebuilt: sandstone canyon around the unchanged track.

Reads the original map (tools/maptools/src/q3r_sk1_orig.map, by SystemKrash & insellium) and keeps
its floor, road, low obstacles, signs and every entity. The old wooden wall slabs, their caps, the
hollow sky boxes and the block clips go. In their place:

* the canyon wall line, taken from the old walls and smoothed: the foot of the new rock,
* invisible clip prisms that follow that foot line exactly (what you see is what you hit),
* the rock itself as OBJ models (misc_model, baked into the BSP by q3map2): horizontal sandstone
  layers, hard ones as cliffs, soft ones as recesses, so the wall steps back with ledges; vertical
  joints; nothing comes in front of the foot line, and below the clip lid (291) the rock stays
  within a few units behind it (no air gap between rock and collision),
* zones: the overhang over the start grid, the slot canyon after the start,
* a plateau behind the rim, structural caulk inside the rock masses for vis, a new sky box.

Python 3 + numpy + scipy + shapely + Pillow.
"""
from __future__ import annotations

import json
import math
import random
import re
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from shapely.geometry import LineString, MultiPoint, Point, Polygon, box
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from mapparse import Brush, split_entities  # noqa: E402

NAME = "q3r_sk1"
SRC = ROOT / "tools" / "maptools" / "src" / "q3r_sk1_orig.map"
DOCS = ROOT / "docs" / "maps" / "canyoncruise"
MODELDIR = ROOT / "baseq3r" / "models" / "mapobjects" / "q3r_canyoncruise"
MODELPATH = "models/mapobjects/q3r_canyoncruise/"
TEXDIR = ROOT / "baseq3r" / "textures" / "q3r_canyoncruise"
SHADER = ROOT / "baseq3r" / "scripts" / "q3r_canyoncruise.shader"
TEX = "textures/q3r_canyoncruise/"
PHOTOS = ROOT / "tools" / "maptools" / "src" / "ambientcg"   # CC0 photos from ambientcg.com
UV = 384.0             # world units per rock texture tile
DETAIL = 134217728
CAULK, CLIP, SKY = "common/caulk", "common/clip", "skies/hellsky"

SAFE_Z = 300.0         # the clip lid starts at 291: no car gets above this
FOOT_Z = -72.0         # the rock starts below the floor and the river bed
WORLD = (-6656, -3200, 5120, 5632)     # sky box (x0, y0, x1, y1)
SKY_Z = (-128.0, 2560.0)
STEP = 56.0            # column spacing along the foot line
CLIP_DEPTH = 48.0      # clip prisms reach this far into the rock
SEED = 2026

# zones (x0, y0, x1, y1)
SLOT = (-2700.0, 1980.0, -1880.0, 3700.0)      # section 2: the slot canyon after the start
OVERHANG = (-3700.0, 3480.0, -2650.0, 3800.0)  # section 1: the rock roof over the start grid (north wall)

REPORT: dict = {}
ROAD = [None]
BRUSHES: list[str] = []
ENTITIES: list[dict] = []
BLOCKS: list = []
STONES: list = []
STONES_FROM = [10 ** 9]
WF_COLS: list = []
FALLS = "textures/q3r_canyoncruise/falls"


# ---------------------------------------------------------------- small helpers

def num(v):
    s = f"{v:.3f}".rstrip("0").rstrip(".")
    return s if s not in ("", "-0") else "0"


def h2(ix, iy, seed):
    n = (ix * 374761393 + iy * 668265263 + seed * 2147483647) & 0xFFFFFFFF
    n = (n ^ (n >> 13)) * 1274126177 & 0xFFFFFFFF
    return ((n ^ (n >> 16)) & 0xFFFF) / 65535.0


def vnoise(x, y, scale, seed):
    """Value noise in 0..1."""
    fx, fy = x / scale, y / scale
    ix, iy = math.floor(fx), math.floor(fy)
    tx, ty = fx - ix, fy - iy
    tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
    a, b = h2(ix, iy, seed), h2(ix + 1, iy, seed)
    c, d = h2(ix, iy + 1, seed), h2(ix + 1, iy + 1, seed)
    return a + (b - a) * tx + (c - a) * ty + (a - b - c + d) * tx * ty


def fbm(x, y, scale, seed, octaves=3):
    v, a, t = 0.0, 1.0, 0.0
    for o in range(octaves):
        v += a * vnoise(x, y, scale / (2 ** o), seed + 17 * o)
        t += a
        a *= 0.5
    return v / t


def smoothstep(a, b, x):
    t = min(1.0, max(0.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def zone_weight(zone, x, y, feather=260.0):
    """1 inside the zone, falling to 0 over `feather` outside it."""
    dx = max(zone[0] - x, 0.0, x - zone[2])
    dy = max(zone[1] - y, 0.0, y - zone[3])
    return 1.0 - smoothstep(0.0, feather, math.hypot(dx, dy))


def plane_points(n, d):
    n = np.asarray(n, float)
    p = n * d
    up = np.array([0.0, 0.0, 1.0]) if abs(n[2]) < 0.9 else np.array([1.0, 0.0, 0.0])
    t1 = np.cross(up, n)
    t1 /= np.linalg.norm(t1)
    t2 = np.cross(n, t1)
    return p, p + t2 * 64, p + t1 * 64


def face_text(pts, tex, scale=0.5, detail=True):
    s = " ".join("( %s )" % " ".join(num(v) for v in q) for q in pts)
    return f"{s} {tex} 0 0 0 {num(scale)} {num(scale)} {DETAIL if detail else 0} 0 0"


def hull_brush(points, tex, detail=True, scale=0.5):
    """A convex brush from points (one texture on all faces)."""
    from scipy.spatial import ConvexHull
    P = np.round(np.asarray(points, float), 2)
    try:
        h = ConvexHull(P)
    except Exception:
        return False
    planes = []
    for eq in h.equations:
        n, d = eq[:3], -eq[3]
        if any(np.allclose(n, q[0], atol=1e-5) and abs(d - q[1]) < 0.02 for q in planes):
            continue
        planes.append((n, d))
    if len(planes) < 4:
        return False
    faces = [face_text(plane_points(n, d), tex, scale=scale, detail=detail) for n, d in planes]
    BRUSHES.append("{\n" + "\n".join(faces) + "\n}")
    return True


def box_brush(x0, y0, z0, x1, y1, z1, tex, detail=False):
    pts = [(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]
    hull_brush(pts, tex, detail=detail)


# ---------------------------------------------------------------- the old map

def split_brushes(entity_text):
    body = entity_text.strip()[1:-1]
    brushes, depth, start, rest, pos = [], 0, None, [], 0
    for m in re.finditer(r"^[{}]\s*$", body, re.M):
        if m.group().strip() == "{":
            if depth == 0:
                start = m.start()
                rest.append(body[pos:start])
            depth += 1
        else:
            depth -= 1
            if depth == 0:
                brushes.append(body[start:m.end()])
                pos = m.end()
    rest.append(body[pos:])
    kv = dict(re.findall(r'"([^"]*)" "([^"]*)"', "".join(rest)))
    return kv, brushes


def hull2d(b):
    return MultiPoint([tuple(v[:2]) for v in b.verts]).convex_hull


WALL = "q3r_dirt_grass/dirt01road03"
DROP_TEX = ("q3r_metals/cormetal02", "q3r_metals/ladder01")   # the jump ramp and the ladder of the old shortcut


def read_original():
    ents = [split_brushes(e) for e in split_entities(SRC.read_text(encoding="latin1"))]
    kv, brushes = ents[0]
    parsed = []
    for text in brushes:
        if "patchDef" in text:
            parsed.append((text, None))
            continue
        b = Brush(text)
        parsed.append((text, b if b.mins is not None else None))
    uppers = [hull2d(b) for _, b in parsed if b is not None and WALL in b.textures and b.mins[2] >= 60]
    upper_union = unary_union([u for u in uppers if u.area > 1]).buffer(2)
    floors, walls, candidates = [], [], []
    stats = {"walls": 0, "caps": 0, "sky": 0, "clips": 0, "dropped_shortcut": 0, "floors": 0, "obstacles": 0}
    kept, roads = [], []
    for text, b in parsed:
        if b is None:
            if "patchDef" in text:
                kept.append(text.strip())
            continue
        tex = set(b.textures)
        if any("sky" in t for t in tex):
            stats["sky"] += 1
            continue
        if any(t in tex for t in DROP_TEX):
            stats["dropped_shortcut"] += 1
            continue
        hull = hull2d(b)
        if tex <= {CLIP, CAULK} and CLIP in tex:
            if b.mins[2] >= 280 and hull.area > 1e7:
                kept.append(text.strip())          # the lid over the whole map stays
            else:
                stats["clips"] += 1
            continue
        if WALL in tex and b.mins[2] >= 60:
            stats["caps"] += 1
            continue
        if WALL in tex and b.maxs[2] > 60:
            if b.maxs[2] < 300 and hull.intersection(upper_union).area < 0.3 * hull.area:
                candidates.append((text, b, hull))     # maybe a low block on the road; decided below
            else:
                walls.append(hull)
                stats["walls"] += 1
            continue
        if b.maxs[2] <= 60 and b.mins[2] > -60 and any(t.startswith(("q3r_dirt_grass/dirt02road", "q3r_dirt_grass/checker")) for t in tex):
            roads.append(hull)
        if b.maxs[2] <= 60 and b.mins[2] > -60:
            if 0.5 < b.maxs[2] and not tex <= {CAULK} and not any("checkpoint" in t for t in tex) and hull.area > 1:
                floors.append(hull)
            stats["floors"] += 1
            kept.append(text.strip())
            continue
        candidates.append((text, b, hull))
    ROAD[0] = unary_union(roads)
    return kv, kept, candidates, ents[1:], floors, walls, stats


def clean_corridor(main):
    main = main.buffer(18, join_style=2).buffer(-28, join_style=2).buffer(10, join_style=2)
    if hasattr(main, "geoms"):
        main = max(main.geoms, key=lambda g: g.area)
    main = Polygon(main.exterior, [r for r in main.interiors if Polygon(r).area > 6000])
    return orient(main, 1.0)


def canyon(floors, walls):
    """The space the cars drive in: the floor less the old walls (their gaps closed)."""
    F = unary_union(floors).buffer(6, join_style=2).buffer(-6, join_style=2)
    Wc = unary_union(walls).buffer(40, join_style=2).buffer(-40, join_style=2)
    free = F.difference(Wc).buffer(0)
    parts = getattr(free, "geoms", [free])
    main = [g for g in parts if g.contains(Point(-3000, 3330))][0]
    main = main.buffer(-1, join_style=2).buffer(1, join_style=2)
    if hasattr(main, "geoms"):
        main = max(main.geoms, key=lambda g: g.area)
    main = Polygon(main.exterior, [r for r in main.interiors if Polygon(r).area > 6000])
    # small loops and spurs of the old slab line (a ring touching itself folds the rock): open and close by 10
    main = main.buffer(-10, join_style=2).buffer(20, join_style=2).buffer(-10, join_style=2)
    if hasattr(main, "geoms"):
        main = max(main.geoms, key=lambda g: g.area)
    return orient(main, 1.0)


# ---------------------------------------------------------------- the foot line

def chaikin(pts, it=2):
    P = np.asarray(pts, float)
    for _ in range(it):
        Q = np.roll(P, -1, axis=0)
        P = np.stack([0.75 * P + 0.25 * Q, 0.25 * P + 0.75 * Q], 1).reshape(-1, 2)
    return P


def cut_pinches(c):
    """A ring that passes the same point twice has a small loop there: cut the shorter part out."""
    c = [tuple(p) for p in c]
    changed = True
    while changed:
        changed = False
        n = len(c)
        for i in range(n):
            for j in range(i + 2, n):
                if math.dist(c[i], c[j]) < 2.0:
                    inner = j - i
                    c = c[:i + 1] + c[j + 1:] if inner <= n - inner else c[i:j]
                    changed = True
                    break
            if changed:
                break
    return np.array(c + [c[0]])


def foot_rings(free):
    """Closed foot lines, corridor on the left, rock on the right, resampled every STEP."""
    rings = []
    for ring in [free.exterior] + list(free.interiors):
        line = LineString(cut_pinches(np.asarray(ring.coords)[:-1])).simplify(6)
        c = np.asarray(line.coords)[:-1]
        c = chaikin(c, 2)
        closed = LineString(np.vstack([c, c[:1]]))
        L = closed.length
        n = max(8, int(round(L / STEP)))
        P = np.array([closed.interpolate(L * k / n).coords[0] for k in range(n)])
        # right normal (towards the rock), smoothed
        d = np.roll(P, -1, 0) - np.roll(P, 1, 0)
        d /= np.linalg.norm(d, axis=1)[:, None]
        N = np.stack([d[:, 1], -d[:, 0]], 1)
        for _ in range(3):
            N = (np.roll(N, 1, 0) + 2 * N + np.roll(N, -1, 0))
            N /= np.linalg.norm(N, axis=1)[:, None]
        rings.append((P, N, L))
    return rings


def clip_prisms(rings):
    """The collision: per foot segment a box CLIP_DEPTH into the rock, wedges at the outer corners."""
    count = 0
    z0, z1 = FOOT_Z - 8, SAFE_Z + 8
    for P, N, L in rings:
        n = len(P)
        segN = []
        for i in range(n):
            a, b = P[i], P[(i + 1) % n]
            d = b - a
            d = d / np.linalg.norm(d)
            segN.append(np.array([d[1], -d[0]]))
        for i in range(n):
            a, b = P[i], P[(i + 1) % n]
            m = segN[i]
            q = [a, b, b + m * CLIP_DEPTH, a + m * CLIP_DEPTH]
            pts = [(x, y, z) for x, y in q for z in (z0, z1)]
            count += hull_brush(pts, CLIP, detail=True)
            # wedge between this and the next segment where the rock is convex (the gap side)
            m2 = segN[(i + 1) % n]
            if m[0] * m2[1] - m[1] * m2[0] < -1e-3 or np.dot(m, m2) < 0.999:
                q = [b, b + m * CLIP_DEPTH, b + m2 * CLIP_DEPTH]
                if abs((q[1] - q[0])[0] * (q[2] - q[0])[1] - (q[1] - q[0])[1] * (q[2] - q[0])[0]) > 4:
                    count += hull_brush([(x, y, z) for x, y in q for z in (z0, z1)], CLIP, detail=True)
    REPORT["clip_brushes"] = count


# ---------------------------------------------------------------- the rock profile

def strata(rng):
    """The layer table: (bottom z, top z, hardness). Horizontal across the whole canyon."""
    layers, z = [], -120.0
    while z < 1400:
        t = rng.choice([34, 48, 60, 76, 96, 120])
        hard = rng.random()
        layers.append((z, z + t, hard))
        z += t
    return layers


def rim_height(x, y):
    h = 640 + 260 * fbm(x, y, 1800, 3, 2) + 70 * vnoise(x, y, 420, 5)
    w = zone_weight(SLOT, x, y, 300)
    return h * (1 - w) + (980 + 60 * vnoise(x, y, 300, 7)) * w


class Profile:
    """Rock offset behind the foot line (positive = into the rock) at a column and height."""

    def __init__(self, layers):
        self.layers = layers
        # stair-step: soft layers retreat, the wall steps back with height
        base, acc = [], 0.0
        for zb, zt, hard in layers:
            if zb > 140 and hard < 0.45:
                acc += 6 + 22 * (0.45 - hard) / 0.45
            base.append(acc)
        self.base = base

    def layer_at(self, z):
        for k, (zb, zt, hard) in enumerate(self.layers):
            if z < zt:
                return k
        return len(self.layers) - 1

    def offset(self, x, y, z, joint):
        k = self.layer_at(z)
        zb, zt, hard = self.layers[k]
        t = min(1.0, max(0.0, (z - zb) / (zt - zb)))
        col = fbm(x, y, 700, 11, 2)                 # this stretch of wall: more or less stepped back
        loc = vnoise(x, y, 160, 13 + k)             # this layer here
        off = self.base[k] * (0.6 + 0.8 * col)
        if hard >= 0.45:
            off += -5 * math.sin(math.pi * t) * hard + 8 * loc     # resistant: near vertical, a slight belly
        else:
            depth = (10 + 34 * (0.45 - hard) / 0.45) * (0.5 + loc)
            off += depth * math.sin(math.pi * t) ** 0.7            # soft: a recess, the layer above overhangs
        off += 40 * (col - 0.5) * smoothstep(200, 500, z)          # big bays and buttresses higher up
        off += joint * smoothstep(40, 160, z)
        # slot canyon: smooth flowing grooves, walls lean in over the cars
        ws = zone_weight(SLOT, x, y)
        if ws > 0:
            groove = 16 * math.sin(2 * math.pi * z / (58 + 22 * vnoise(x, y, 500, 19)) + 6.28 * vnoise(x, y, 260, 23))
            lean = -150 * smoothstep(SAFE_Z, 900, z)
            smooth_off = 10 + groove * smoothstep(20, 120, z) + lean
            off = off * (1 - ws) + smooth_off * ws
        # the overhang over the start grid
        wo = zone_weight(OVERHANG, x, y, 200)
        if wo > 0:
            bump = math.exp(-((z - 420) / 90) ** 2)
            off -= 120 * wo * bump * smoothstep(SAFE_Z, SAFE_Z + 60, z)
        # what a car can reach: never in front of the foot line, at most a few units behind it
        if z < SAFE_Z:
            cap = 12 + 36 * smoothstep(110, 280, z)
            off = min(max(off, 0.0), cap)
        return off


def rows_for(layers, top):
    """Heights of the mesh rows: the foot, per layer one or two rows inside (soft layers bulge in, so they
    get two), two rows 2 units apart at each boundary (the ledge), up to the rim."""
    zs = [FOOT_Z, 0.0]
    for k, (zb, zt, hard) in enumerate(layers):
        if zt <= 8:
            continue
        if zb >= top:
            break
        zb2, zt2 = max(zb, 8.0), min(zt, top)
        inner = 2 if hard < 0.45 and zt2 - zb2 > 50 else 1
        for s in range(1, inner + 1):
            zs.append(zb2 + (zt2 - zb2) * s / (inner + 1))
        if zt2 < top:
            zs += [zt2 - 1.0, zt2 + 1.0]
        else:
            zs.append(zt2)
    return zs


# ---------------------------------------------------------------- meshes (OBJ)

class Mesh:
    def __init__(self):
        self.v, self.vt, self.faces, self.index = [], [], {}, {}

    def vert(self, mat, p, t):
        key = (mat, round(p[0], 2), round(p[1], 2), round(p[2], 2), round(t[0], 4), round(t[1], 4))
        i = self.index.get(key)
        if i is None:
            i = self.index[key] = len(self.v)
            self.v.append(p)
            self.vt.append(t)
        return i

    def add_tri(self, mat, a, b, c, ta, tb, tc):
        self.faces.setdefault(mat, []).append((self.vert(mat, a, ta), self.vert(mat, b, tb), self.vert(mat, c, tc)))

    def write(self, path):
        lines = [f"mtllib {path.stem}.mtl", f"o {path.stem}"]
        # OBJ is y-up: q3map2 (assimp) turns (x, y, z) into (x, -z, y), so write (x, z, -y)
        lines += ["v %s %s %s" % (num(p[0]), num(p[2]), num(-p[1])) for p in self.v]
        lines += ["vt %.4f %.4f" % (t[0], t[1]) for t in self.vt]
        for mat, fs in self.faces.items():
            lines.append("usemtl " + mat)
            lines += ["f %d/%d %d/%d %d/%d" % (a + 1, a + 1, b + 1, b + 1, c + 1, c + 1) for a, b, c in fs]
        path.write_text("\n".join(lines) + "\n")
        self.nverts = len(self.v)
        mtl = []
        for mat in self.faces:
            mtl += [f"newmtl {mat}", "Kd 1 1 1", f"map_Kd {mat}.jpg", ""]
        path.with_suffix(".mtl").write_text("\n".join(mtl))
        return sum(len(f) for f in self.faces.values())


ROCK, LEDGE, TOP = TEX + "sandstone", TEX + "ledge", TEX + "plateau"
BLOCK = TEX + "block"      # brushes: solid
WASH = TEX + "wash"
FAR = TEX + "sandstone_far"


def uv_dominant(pts, n, scale):
    """World projection along the normal's main axis: never stretched (seams where the axis changes)."""
    a = np.abs(n)
    if a[2] >= a[0] and a[2] >= a[1]:
        return [(v[0] / scale, v[1] / scale) for v in pts]
    if a[0] >= a[1]:
        return [(v[1] / scale, v[2] / scale) for v in pts]
    return [(v[0] / scale, v[2] / scale) for v in pts]


def tri_mat_uv(p, q, r, su):
    """Material and UVs for one rock triangle: walls by (along, height) so the strata run round the
    canyon; up-facing by world xy; where (along, height) would stretch the texture (tunnel roofs and
    jambs, undersides) by the main axis of the normal."""
    n = np.cross(q - p, r - p)
    L = np.linalg.norm(n)
    if L < 1e-3:
        return None
    n = n / L
    if n[2] > 0.62:
        return LEDGE, uv_dominant((p, q, r), n, UV)
    uv = [(s / UV, v[2] / UV) for s, v in zip(su, (p, q, r))]
    a2 = abs((uv[1][0] - uv[0][0]) * (uv[2][1] - uv[0][1]) - (uv[2][0] - uv[0][0]) * (uv[1][1] - uv[0][1])) * UV * UV
    if a2 < 0.45 * L:
        uv = uv_dominant((p, q, r), n, UV)
    return ROCK, uv


def rock_ring(mesh_for, P, N, L, prof, rng, tag):
    n = len(P)
    # vertical joints: notches every few hundred units
    joints = np.zeros(n)
    k = 0
    while k < n:
        k += rng.randint(4, 12)
        w = rng.randint(1, 3)
        dep = rng.uniform(20, 70)
        for j in range(-w, w + 1):
            joints[(k + j) % n] = max(joints[(k + j) % n], dep * (1 - abs(j) / (w + 1)))
    # the ring's texture seam goes into the deepest joint, where its shadow hides it
    j0 = int(np.argmax(joints))
    P, N, joints = np.roll(P, -j0, 0), np.roll(N, -j0, 0), np.roll(joints, -j0)
    s_along = np.arange(n) * (L / n)
    us = s_along * (round(L / UV) * UV / L)        # u wraps cleanly round the ring
    cols = []
    tops = []
    for j in range(n):
        x, y = P[j]
        top = rim_height(x, y)
        tops.append(top)
    tops = np.array(tops)
    # one common row table per ring keeps the grid regular: rows from the highest rim, clamped per column
    zs_all = rows_for(prof.layers, float(tops.max()))
    # sharp floors and ceilings for the rail tunnels and the gallery
    extra = []
    for zz in {RAIL_Z0, RAIL_Z1}:
        extra += [zz - 1.0, zz + 1.0]
    zs_all = sorted(set(zs_all) | {z for z in extra if FOOT_Z < z < tops.max()})
    for j in range(n):
        x, y = P[j]
        m = N[j]
        col = []
        wf = math.dist((x, y), WATERFALL) < WF_HALF + 30
        if wf:
            WF_COLS.append(j)
        rec = recess_at(x, y)
        if rec:
            RECESS_COLS.setdefault(rec[0], []).append((j, x, y, m))
        for z in zs_all:
            zc = min(z, tops[j])
            off = prof.offset(x, y, zc, 0 if (wf or rec) else joints[j])
            if rec and RAIL_Z0 <= zc <= RAIL_Z1:
                off = max(off, rec[1])
            if wf:
                # a chute behind the fall, a lip at the rim the water shoots off
                off = 30 - 50 * smoothstep(tops[j] - 70, tops[j] - 10, zc) if zc > 40 else min(off, 12)
            col.append((x + m[0] * off, y + m[1] * off, zc, off))
        # the cap: round over the rim and back onto the plateau
        o_top = col[-1][3]
        for doff, dz in ((10, 8), (40, 14), (110, 14), (None, 10)):
            o = o_top + doff if doff is not None else max(o_top + 260, 520)
            col.append((x + m[0] * o, y + m[1] * o, tops[j] + dz, o))
        cols.append(np.array(col))
    # the waterfall: a sheet that shoots off the lip and falls into the pool
    wfj = sorted(j for j in WF_COLS if j < n)
    WF_COLS.clear()
    for j in wfj:
        j2 = j + 1
        if j2 not in wfj:
            continue
        mesh = mesh_for(P[j])
        sheet = []
        for jj in (j, j2):
            x, y = P[jj]
            m = N[jj]
            top = tops[jj] - 8
            colw = []
            for zz in np.linspace(WATER_Z - 2, top, 14):
                off = -20 - 55 * math.sqrt(max(0.0, top - zz) / max(top, 1.0))
                colw.append((x + m[0] * off, y + m[1] * off, zz))
            sheet.append(colw)
        for r in range(len(sheet[0]) - 1):
            a, b, c, d = sheet[0][r], sheet[1][r], sheet[1][r + 1], sheet[0][r + 1]
            ua, ub = us[j] / 128.0, (us[j] + L / n) / 128.0
            for p_, q_, r_, tp, tq, tr in ((a, c, b, (ua, a[2] / 256), (ub, c[2] / 256), (ub, b[2] / 256)),
                                          (a, d, c, (ua, a[2] / 256), (ua, d[2] / 256), (ub, c[2] / 256))):
                mesh.add_tri(FALLS, p_, q_, r_, tp, tq, tr)
    tris = 0
    for j in range(n):
        j2 = (j + 1) % n
        A, B = cols[j], cols[j2]
        mesh = mesh_for(P[j])
        for r in range(len(A) - 1):
            a, b, c, d = A[r][:3], B[r][:3], B[r + 1][:3], A[r + 1][:3]
            su = (us[j], us[j2] if j2 else us[j] + (L / n) * (round(L / UV) * UV / L), 0)
            for tri, s3 in (((a, b, c), (su[0], su[1], su[1])), ((a, c, d), (su[0], su[1], su[0]))):
                p, q, rr = (np.array(t) for t in tri)
                # the corridor is on the left of the ring: faces must look into it (-N)
                res = tri_mat_uv(p, rr, q, (s3[0], s3[2], s3[1]))
                if res is None:
                    continue
                mat, uv = res
                mesh.add_tri(mat, tuple(p), tuple(rr), tuple(q), uv[0], uv[1], uv[2])
                tris += 1
    REPORT.setdefault("rock_tris", {})[tag] = tris
    return cols, tops


def rock_block(mesh_for, verts, seed, amp_scale=1.0):
    """A rough sandstone skin round a box-like obstacle: its hull, subdivided, each vertex moved by a
    few units (mostly outward), the bottom kept on the floor."""
    from scipy.spatial import ConvexHull
    V = np.asarray(verts, float)
    h = ConvexHull(V)
    c = V.mean(0)
    tris = []
    for simp in h.simplices:
        a, b, d = V[simp]
        if np.dot(np.cross(b - a, d - a), a - c) < 0:
            b, d = d, b
        tris.append((a, b, d))
    for _ in range(2):
        nt = []
        for a, b, d in tris:
            ab, bd, da = (a + b) / 2, (b + d) / 2, (d + a) / 2
            nt += [(a, ab, da), (ab, b, bd), (da, bd, d), (ab, bd, da)]
        tris = nt
    zmin = V[:, 2].min()

    def move(p):
        key = tuple(np.round(p, 1))
        if key in cache:
            return cache[key]
        n = p - c
        n[2] *= 0.6
        n /= np.linalg.norm(n) + 1e-9
        amp = (3 + 9 * fbm(p[0] + p[2] * 0.7, p[1] - p[2] * 0.5, 60, 101 + seed, 2) - 2) * amp_scale
        q = p + n * amp * smoothstep(zmin, zmin + 12, p[2])
        cache[key] = q
        return q
    cache = {}
    mesh = mesh_for(c[:2])
    for a, b, d in tris:
        a2, b2, d2 = move(a.copy()), move(b.copy()), move(d.copy())
        nrm = np.cross(b2 - a2, d2 - a2)
        if np.linalg.norm(nrm) < 1e-3:
            continue
        uv = uv_dominant((a2, b2, d2), nrm / np.linalg.norm(nrm), UV)
        # add_tri takes the corners so that (b - a) x (c - a) points at the viewer, like the rock
        mesh.add_tri(ROCK, tuple(a2), tuple(b2), tuple(d2), uv[0], uv[1], uv[2])


def plateau(free, mesh_for):
    """The tableland behind the rim: a coarse height field where the caps end."""
    x0, y0, x1, y1 = WORLD
    G = 128.0
    keep_out = free.buffer(300, join_style=1)
    xs = np.arange(x0, x1 + 1, G)
    ys = np.arange(y0, y1 + 1, G)

    def zf(x, y):
        return rim_height(x, y) - 4 - 24 * vnoise(x, y, 900, 41)
    cells = 0
    for x in xs[:-1]:
        for y in ys[:-1]:
            if keep_out.intersects(box(x, y, x + G, y + G)):
                continue
            q = [np.array((x, y, zf(x, y))), np.array((x + G, y, zf(x + G, y))),
                 np.array((x + G, y + G, zf(x + G, y + G))), np.array((x, y + G, zf(x, y + G)))]
            mesh = mesh_for((x, y))
            for a, b, c in ((q[0], q[1], q[2]), (q[0], q[2], q[3])):
                uv = [(v[0] / 512.0, v[1] / 512.0) for v in (a, b, c)]
                mesh.add_tri(TOP, tuple(a), tuple(b), tuple(c), *uv)
            cells += 1
    REPORT["plateau_cells"] = cells


def occluders(free, rings_cols):
    """Structural caulk inside the rock masses, so vis can split the canyon into legs."""
    G = 128.0
    x0, y0, x1, y1 = WORLD
    away = free.buffer(300, join_style=1)
    count = 0
    xs = np.arange(x0, x1, G)
    ys = np.arange(y0, y1, G)
    grid = np.zeros((len(xs), len(ys)), bool)
    for i, x in enumerate(xs):
        for j, y in enumerate(ys):
            grid[i, j] = not away.intersects(box(x, y, x + G, y + G))
    used = np.zeros_like(grid)
    for i in range(len(xs)):
        for j in range(len(ys)):
            if not grid[i, j] or used[i, j]:
                continue
            j2 = j
            while j2 + 1 < len(ys) and grid[i, j2 + 1] and not used[i, j2 + 1]:
                j2 += 1
            i2 = i
            while i2 + 1 < len(xs) and all(grid[i2 + 1, j:j2 + 1]) and not any(used[i2 + 1, j:j2 + 1]):
                i2 += 1
            used[i:i2 + 1, j:j2 + 1] = True
            bx0, by0, bx1, by1 = xs[i], ys[j], xs[i2] + G, ys[j2] + G
            top = min(rim_height(x, y) for x in (bx0, bx1) for y in (by0, by1)) - 60
            top = max(SAFE_Z + 40, min(top, 560))
            box_brush(bx0, by0, FOOT_Z - 40, bx1, by1, top, CAULK, detail=False)
            count += 1
    REPORT["occluders"] = count


def sky():
    x0, y0, x1, y1 = WORLD
    z0, z1 = SKY_Z
    t = 16
    for b in ((x0 - t, y0 - t, z0 - t, x1 + t, y0, z1 + t), (x0 - t, y1, z0 - t, x1 + t, y1 + t, z1 + t),
              (x0 - t, y0, z0 - t, x0, y1, z1 + t), (x1, y0, z0 - t, x1 + t, y1, z1 + t),
              (x0, y0, z1, x1, y1, z1 + t)):
        box_brush(*b, SKY)
    box_brush(x0, y0, z0 - t, x1, y1, z0, CAULK)


# ---------------------------------------------------------------- the river (stage 2)
# A waterfall off the inner plateau at the east end of the long bottom straight, a deep bed along the
# north side, a ford across the road where the old creek and its metal deck were, then along the south
# side, round the corner and up the valley (track length 1), out through a narrow slot.
# (x, y, half width): the bed is about half of it, the banks the rest, the edge at the half width.
RIVER_CTRL = [
    (900, -385, 150), (880, -470, 145), (700, -545, 105), (300, -556, 100), (-300, -560, 100),
    (-800, -562, 100), (-1080, -585, 100), (-1250, -700, 100), (-1376, -896, 100), (-1500, -1060, 100),
    (-1700, -1160, 100), (-2300, -1162, 100), (-3000, -1162, 100), (-3700, -1162, 100), (-4300, -1162, 100),
    (-4560, -1110, 100), (-4780, -930, 100), (-4990, -680, 100), (-5040, -300, 100), (-5040, 600, 100),
    (-5040, 1300, 100), (-5060, 1700, 94), (-5150, 1980, 84), (-5300, 2140, 70), (-5430, 2310, 62),
    (-5470, 2520, 58),
]
WATER_Z = -8.0
WATERFALL = (900.0, -268.0)       # where the water comes over the rim (back of the pool)
WF_HALF = 118.0                    # half width of the fall along the wall
BED, SHORE = TEX + "riverbed", TEX + "shore"
WATER = TEX + "river"


class River:
    def __init__(self, free):
        P = np.array([(x, y) for x, y, w in RIVER_CTRL], float)
        W = np.array([w for x, y, w in RIVER_CTRL], float)
        # Catmull-Rom through the control points, sampled every 8 units
        pts, ws = [], []
        Pp = np.vstack([P[0] * 2 - P[1], P, P[-1] * 2 - P[-2]])
        Wp = np.r_[W[0], W, W[-1]]
        for i in range(1, len(Pp) - 2):
            p0, p1, p2, p3 = Pp[i - 1:i + 3]
            seg = np.linalg.norm(p2 - p1)
            for t in np.linspace(0, 1, max(2, int(seg / 8)), endpoint=False):
                t2, t3 = t * t, t * t * t
                pts.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
                ws.append(Wp[i] + (Wp[i + 1] - Wp[i]) * t)
        pts.append(P[-1]); ws.append(W[-1])
        self.c = np.array(pts)
        d = np.diff(self.c, axis=0)
        self.s = np.r_[0, np.cumsum(np.linalg.norm(d, axis=1))]
        tan = np.gradient(self.c, axis=0)
        self.tan = tan / np.linalg.norm(tan, axis=1)[:, None]
        self.nor = np.stack([self.tan[:, 1], -self.tan[:, 0]], 1)      # right of the flow
        # the ford: where the centre line crosses the road
        road = ROAD[0]
        k = np.where((self.c[:, 1] > -1024) & (self.c[:, 1] < -768) &
                     (self.c[:, 0] > -2200) & (self.c[:, 0] < -700))[0]
        self.s_ford = float(self.s[k].mean()) if len(k) else -1e9
        self.ford_pt = self.c[np.argmin(np.abs(self.s - self.s_ford))]
        f = 1 - np.array([smoothstep(230, 360, abs(si - self.s_ford)) for si in self.s])
        self.f = f
        self.hw = np.array(ws) + 170 * f                   # gentle, wide banks at the ford
        # which side the road is on (the corridor of the old map), or 0 in the slot / at the pool
        side = []
        for p, n, hw in zip(self.c, self.nor, self.hw):
            a = free.contains(Point(*(p + n * (hw + 70))))
            b = free.contains(Point(*(p - n * (hw + 70))))
            side.append(1 if a and not b else -1 if b and not a else 0)
        self.side = np.array(side)
        self.end_s = self.s[-1]
        from scipy.spatial import cKDTree
        self.tree = cKDTree(self.c)
        fw = np.array(ws) + 170 * f
        near = unary_union([Point(*p).buffer(w * 0.8, 8) for p, w, ff in zip(self.c[::4], fw[::4], f[::4]) if ff > 0.99])
        self.ford_area = ROAD[0].union(box(-2176, -1024, -768, -768)).intersection(
            box(-2300, -1400, -500, -400)).intersection(near.buffer(60))
        if self.ford_area.is_empty:
            self.ford_area = None
        polys = [Point(*p).buffer(hw, 12) for p, hw in zip(self.c[::3], self.hw[::3])]
        self.poly = unary_union(polys).buffer(0).simplify(2)

    def depth_at(self, i):
        """Bed level along the river: a deep pool under the fall, deeper into the slot at the end."""
        si = self.s[i]
        return -56 - 30 * (1 - smoothstep(120, 320, si)) - 50 * smoothstep(self.end_s - 700, self.end_s, si)

    def ford_weight(self, x, y):
        """1 on and near the road where it crosses the river, 0 from 220 units away."""
        if self.ford_area is None:
            return 0.0
        return 1 - smoothstep(70, 220, self.ford_area.distance(Point(x, y)))

    def z(self, x, y):
        d, i = self.tree.query((x, y))
        hw = self.hw[i]
        f = self.ford_weight(x, y)
        # the ford: one long smooth dip across the river, no step (cars at speed must not take off)
        zf = 4 - 18 * 0.5 * (1 + math.cos(math.pi * min(1.0, d / hw)))
        if f > 0.999:
            return zf
        bed = self.depth_at(i)
        far = self.side[i] == 0 or np.dot(np.array((x, y)) - self.c[i], self.nor[i]) * self.side[i] < 0
        if far and d >= 0.85 * hw:
            z = -20 + 4 * (vnoise(x, y, 70, 63) - 0.5)       # the rock goes straight into the water
            return z if f < 0.001 else z * (1 - f) + zf * f
        # the river: bed, an underwater slope, then a steep bank up to the floor (a clean waterline)
        if d < 0.5 * hw:
            z = bed + 4 * (vnoise(x, y, 90, 61) - 0.5)
        elif d < 0.85 * hw:
            z = bed + (-20 - bed) * smoothstep(0.5 * hw, 0.85 * hw, d)
        elif d < 0.97 * hw:
            z = -20 + 8 * smoothstep(0.85 * hw, 0.97 * hw, d)
        else:
            z = -12 + 16 * smoothstep(0.97 * hw, hw, d)
        return z if f < 0.001 else z * (1 - f) + zf * f


def prism_brush(tri, bottom, top_tex, scale=0.5):
    """A triangle prism: the top textured, the rest caulk (detail)."""
    a, b, c = (np.asarray(t, float) for t in tri)
    n = np.cross(b - a, c - a)
    if np.linalg.norm(n) < 1e-3:
        return False
    if n[2] < 0:
        b, c = c, b
    faces = [face_text((a, c, b), top_tex, scale=scale)]
    faces.append(face_text(((0, 0, bottom), (1, 0, bottom), (0, 1, bottom)), CAULK))
    for p, q in ((a, b), (b, c), (c, a)):
        faces.append(face_text((tuple(p), tuple(q), (q[0], q[1], q[2] - 64)), CAULK))
    BRUSHES.append("{\n" + "\n".join(faces) + "\n}")
    return True


def poly_prisms(poly, z0, z1, top_tex):
    """Brushes (z0..z1) that fill a polygon: constrained triangles, merged back into convex pieces."""
    import shapely
    n = 0
    for g in getattr(poly, "geoms", [poly]):
        if g.area < 4:
            continue
        tris = shapely.constrained_delaunay_triangles(g)
        for t in tris.geoms:
            if t.area < 2:
                continue
            c = list(t.exterior.coords)[:3]
            n += prism_brush([(x, y, z1) for x, y in c], z0, top_tex)
    return n


def river_floor(river, kept, free=None, floors=None):
    """Cut the old floor brushes where the river runs, lay the bed and banks, the water and the road
    over the ford; the old metal deck over the creek goes."""
    C = river.poly
    keep, cut = [], 0
    for text in kept:
        if "patchDef" in text:
            keep.append(text)
            continue
        b = Brush(text)
        tex = set(b.textures) - {CAULK}
        if b.mins is None:
            keep.append(text)
            continue
        hull = hull2d(b)
        deck = any(t.startswith(("q3r_metals/cormetal0", "q3r_metals/plate01", "liquids/calm_pool")) for t in tex) \
            and -2300 < b.mins[0] < -600 and b.maxs[1] < -500
        if deck:
            cut += 1
            continue
        if b.maxs[2] <= 60 and b.mins[2] > -60 and hull.intersection(C).area > 1 and not tex <= {CLIP} \
                and not any("checkpoint" in t or "startfinish" in t for t in tex):
            top = [p[3] for p in b.planes if abs(np.cross(p[2] - p[0], p[1] - p[0])[2]) > 1e-3
                   and np.cross(p[2] - p[0], p[1] - p[0])[2] * 1 != 0]
            # the top texture: the face whose points sit at the brush top
            top_tex = next((p[3] for p in b.planes if abs(p[0][2] - b.maxs[2]) < 0.6 and abs(p[1][2] - b.maxs[2]) < 0.6
                            and abs(p[2][2] - b.maxs[2]) < 0.6), sorted(tex)[0] if tex else CAULK)
            rest = hull.difference(C)
            poly_prisms(rest, b.mins[2], b.maxs[2], top_tex)
            cut += 1
            continue
        keep.append(text)
    # the road where the deck was
    road = box(-2176, -1024, -768, -768).difference(C)
    poly_prisms(road, 0, 4, "q3r_dirt_grass/dirt02road04f")
    # bed and banks: a triangulated height field inside the river polygon, widened up to the rock foot
    # on the far side (the corridor round the river is a little wider than the river itself)
    from scipy.spatial import Delaunay
    from shapely.prepared import prep
    T = C
    if free is not None and floors is not None:
        old = unary_union(floors).difference(C)
        T = unary_union([C, C.buffer(40).intersection(free).difference(old.buffer(1))]).buffer(0)
        if hasattr(T, "geoms"):
            T = max(T.geoms, key=lambda g: g.area)
    C = T
    pts = []
    x0, y0, x1, y1 = C.bounds
    pc = prep(C)
    road_ford = prep(ROAD[0].union(box(-2176, -1024, -768, -768)).buffer(-1))
    for x in np.arange(x0, x1 + 24, 24):
        for y in np.arange(y0, y1 + 24, 24):
            if pc.contains(Point(x, y)):
                pts.append((x, y))
    for ring in [C.exterior] + list(C.interiors):
        line = LineString(ring.coords)
        for t in np.arange(0, line.length, 16):
            pts.append(line.interpolate(t).coords[0])
    pts = np.array(pts)
    tri = Delaunay(pts)
    zs = np.array([river.z(x, y) for x, y in pts])
    nb = 0
    for simp in tri.simplices:
        cpt = pts[simp].mean(0)
        if not pc.contains(Point(*cpt)):
            continue
        t3 = [(pts[k][0], pts[k][1], zs[k]) for k in simp]
        tex = "textures/q3r_dirt_grass/dirt02road04f" if road_ford.contains(Point(*cpt)) \
            else BED if np.mean(zs[simp]) < -14 else SHORE
        nb += prism_brush(t3, -140, tex[len("textures/"):])
    # the water: thin slabs over the whole river polygon (no straight ends or overlaps at the bends)
    import shapely
    nw = 0
    for t in shapely.constrained_delaunay_triangles(C.simplify(3)).geoms:
        if t.area < 4:
            continue
        q = list(t.exterior.coords)[:3]
        nw += water_brush([(x, y, z) for x, y in q for z in (WATER_Z - 2, WATER_Z)])
    REPORT["river"] = {"floor_brushes_cut": cut, "bed_prisms": nb, "water_brushes": nw,
                       "length": round(river.end_s), "ford_at": [round(v) for v in river.ford_pt]}
    return keep


def water_brush(points):
    from scipy.spatial import ConvexHull
    P = np.asarray(points, float)
    try:
        h = ConvexHull(P)
    except Exception:
        return False
    planes = []
    for eq in h.equations:
        n, d = eq[:3], -eq[3]
        if any(np.allclose(n, q[0], atol=1e-5) and abs(d - q[1]) < 0.02 for q in planes):
            continue
        planes.append((n, d))
    faces = [face_text(plane_points(n, d), WATER[len("textures/"):] if n[2] > 0.9 else "common/nodraw", scale=0.5)
             for n, d in planes]
    BRUSHES.append("{\n" + "\n".join(faces) + "\n}")
    return True


def river_lip(river, mesh_for, rng):
    """A low rock edge between the road and the river (not at the ford): clip plus a rough rock skin."""
    n = 0
    from shapely.prepared import prep
    keep_off = prep(ROAD[0].union(box(-2176, -1024, -768, -768)).buffer(-2))
    rows = ((-0.04, -10.0), (0.0, 30.0), (0.05, 40.0), (0.12, 44.0), (0.18, 34.0), (0.21, 2.0))
    prev = None
    for i in range(0, len(river.c), 3):
        sd = river.side[i]
        c, nrm, hw = river.c[i], river.nor[i] * sd, river.hw[i]
        if sd == 0 or keep_off.contains(Point(*(c + nrm * hw * 1.2))) or (river.ford_area is not None and river.ford_area.distance(Point(*(c + nrm * hw * 1.1))) < 150):
            prev = None
            continue
        col = []
        for k, (dd, z) in enumerate(rows):
            off = hw + dd * hw + (6 * (vnoise(c[0], c[1], 40, 71 + k) - 0.5) if 0 < k < 5 else 0)
            zz = z + (8 * (vnoise(c[0] + 5, c[1], 50, 81) - 0.5) if 0 < k < 5 else 0)
            col.append(np.array((c[0] + nrm[0] * off, c[1] + nrm[1] * off, zz)))
        if prev is not None:
            pc, pcol, pn, phw = prev
            mesh = mesh_for(c)
            for r in range(len(rows) - 1):
                a, b, cc, d = pcol[r], col[r], col[r + 1], pcol[r + 1]
                for p, q, rr in ((a, b, cc), (a, cc, d)):
                    nn = np.cross(q - p, rr - p)
                    if np.linalg.norm(nn) < 1e-3:
                        continue
                    fc = (p + q + rr) / 3
                    ax = np.array((c[0] + nrm[0] * hw * 1.12, c[1] + nrm[1] * hw * 1.12, 0.0))
                    if np.dot(nn, fc - ax) < 0:
                        q, rr = rr, q
                    uv = uv_dominant((p, q, rr), nn / np.linalg.norm(nn), UV)
                    mesh.add_tri(ROCK, tuple(p), tuple(q), tuple(rr), *uv)
            # collision: a box between the two columns from the river edge to the lip top
            a0 = pc + pn * (phw - 6)
            a1 = pc + pn * (phw * 1.2)
            b0 = c + nrm * (hw - 6)
            b1 = c + nrm * (hw * 1.2)
            pts = [(x, y, z) for x, y in (a0, a1, b0, b1) for z in (-20.0, 48.0)]
            n += hull_brush(pts, CLIP, detail=True)
        prev = (c, col, nrm, hw)
    REPORT.setdefault("river", {})["lip_clips"] = n


def icosphere(level):
    t = (1 + 5 ** 0.5) / 2
    V = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
         (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    V = [np.array(v, float) / np.linalg.norm(v) for v in V]
    F = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6),
         (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10),
         (8, 6, 7), (9, 8, 1)]
    for _ in range(level):
        cache, nf = {}, []
        def mid(a, b):
            k = (min(a, b), max(a, b))
            if k not in cache:
                m = V[a] + V[b]
                V.append(m / np.linalg.norm(m))
                cache[k] = len(V) - 1
            return cache[k]
        for a, b, c in F:
            ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
            nf += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        F = nf
    return np.array(V), F


def boulder_mesh(mesh_for, ctr, u, v, ru, rv, zb, zt, seed=0):
    """A rounded, lumpy stone sitting on the river bed and standing out of the water."""
    V, F = icosphere(2)
    rz = (zt - zb) / 2
    cz = (zt + zb) / 2
    P = []
    for p in V:
        lump = 1 + 0.18 * (fbm(p[0] * 40 + seed * 13, p[1] * 40 + p[2] * 30, 25, 201 + seed, 2) - 0.5)
        q = ctr + u * p[0] * ru * lump + v * p[1] * rv * lump
        z = cz + p[2] * rz * lump
        P.append(np.array((q[0], q[1], z)))
    mesh = mesh_for(ctr)
    for a, b, c in F:
        pa, pb, pc = P[a], P[b], P[c]
        nn = np.cross(pb - pa, pc - pa)
        if np.linalg.norm(nn) < 1e-3:
            continue
        if np.dot(nn, (pa + pb + pc) / 3 - np.array((ctr[0], ctr[1], cz))) < 0:
            pb, pc = pc, pb
        uv = uv_dominant((pa, pb, pc), nn / np.linalg.norm(nn), 160.0)
        mesh.add_tri(ROCK, tuple(pa), tuple(pb), tuple(pc), *uv)


def ford_stones(river):
    """Stones across the river on both sides of the ford, 150 units off the road, sitting on the bed and
    standing out of the water; a low clip along each line: you cross, you do not drive up the river."""
    STONES_FROM[0] = len(BLOCKS)
    rs = random.Random(SEED + 9)
    if river.ford_area is None:
        return
    C = river.poly.buffer(-6)
    road = ROAD[0].union(box(-2176, -1024, -768, -768)).buffer(60)
    ring = river.ford_area.buffer(150, join_style=1).exterior
    lines = ring.intersection(C).difference(road)
    for line in getattr(lines, "geoms", [lines]):
        if line.length < 20:
            continue
        strip = line.buffer(14, cap_style=2).intersection(river.poly)
        clip_poly(strip, -90.0, 16.0)
        t = 6.0
        while t < line.length - 6:
            size = rs.uniform(30, 46)
            p0 = np.array(line.interpolate(t).coords[0])
            p1 = np.array(line.interpolate(min(line.length, t + 1)).coords[0])
            along = (p1 - p0) / (np.linalg.norm(p1 - p0) + 1e-9)
            ang = math.atan2(along[1], along[0]) + rs.uniform(-0.5, 0.5)
            u = np.array((math.cos(ang), math.sin(ang))); v = np.array((-u[1], u[0]))
            wv = size * rs.uniform(0.38, 0.5)
            gz = river.z(*p0)
            zb, zt = gz - 8, WATER_Z + rs.uniform(12, 26)
            STONES.append((p0, u, v, size * 0.5, wv, zb, zt))
            t += size * 0.85 + rs.uniform(4, 12)


def clip_poly(poly, z0, z1):
    import shapely
    for g in getattr(poly, "geoms", [poly]):
        if g.geom_type != "Polygon" or g.area < 4:
            continue
        for t in shapely.constrained_delaunay_triangles(g).geoms:
            if t.area < 2:
                continue
            c = list(t.exterior.coords)[:3]
            hull_brush([(x, y, z) for x, y in c for z in (z0, z1)], CLIP, detail=True)


# ---------------------------------------------------------------- the old railway (stage 3)
# A disused ore railway runs through the inner rock at mid height: a tunnel portal in each wall of
# section 4, a half collapsed steel bridge across it, and on the far side of the block a portal and
# a gallery cut into the west wall of the leg from checkpoint 6 down to 7, with an old ore wagon.
RAIL_Z0, RAIL_Z1 = 326.0, 468.0          # floor (rails sit on it) and roof of the openings
RAIL_Y = 2560.0
PORTALS = {"west": ((-159.0, RAIL_Y), 74.0, 210.0), "east": ((197.0, RAIL_Y), 74.0, 210.0),
           "far": ((1461.0, RAIL_Y), 74.0, 210.0), "mine": ((1450.0, 2880.0), 66.0, 300.0)}
GALLERY = ((1461.0, RAIL_Y), (1448.0, 2940.0))      # along the wall north from the far portal
GALLERY_DEPTH = 96.0
RECESS_COLS: dict = {}
RUST, PLANKS, TIMBER = TEX + "rust", TEX + "planks", TEX + "timber"


def recess_at(x, y):
    for name, (pt, hw, depth) in PORTALS.items():
        if math.dist((x, y), pt) < hw:
            return (name, depth)
    a, b = np.array(GALLERY[0]), np.array(GALLERY[1])
    p = np.array((x, y))
    t = np.clip(np.dot(p - a, b - a) / np.dot(b - a, b - a), 0, 1)
    if np.linalg.norm(a + (b - a) * t - p) < 40 and t > 0.05:
        return ("gallery", GALLERY_DEPTH)
    return None


def box_faces(mesh, corners, mat, uvs=64.0):
    """Six faces of a box given its 8 corners (index bits: x, y, z), all facing out."""
    C = [np.asarray(c, float) for c in corners]
    ctr = sum(C) / 8
    quads = ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3))
    for q in quads:
        a, b, c, d = (C[k] for k in q)
        for p, q2, r in ((a, b, c), (a, c, d)):
            nn = np.cross(q2 - p, r - p)
            if np.linalg.norm(nn) < 1e-4:
                continue
            if np.dot(nn, (p + q2 + r) / 3 - ctr) < 0:
                q2, r = r, q2
                nn = -nn
            uvl = uv_dominant((p, q2, r), nn / np.linalg.norm(nn), uvs)
            mesh.add_tri(mat, tuple(p), tuple(q2), tuple(r), *uvl)


def beam(mesh, p0, p1, w, h, mat, up=(0, 0, 1), uvs=64.0):
    """A square beam from p0 to p1, w wide and h high."""
    p0, p1 = np.asarray(p0, float), np.asarray(p1, float)
    d = p1 - p0
    L = np.linalg.norm(d)
    if L < 1e-3:
        return
    d /= L
    upv = np.asarray(up, float)
    side = np.cross(d, upv)
    if np.linalg.norm(side) < 1e-3:
        side = np.cross(d, (1, 0, 0))
    side /= np.linalg.norm(side)
    upn = np.cross(side, d)
    corners = []
    for k in range(8):
        e = p1 if k & 1 else p0
        sx = (1 if k & 2 else -1) * w / 2
        sz = (1 if k & 4 else -1) * h / 2
        corners.append(e + side * sx + upn * sz)
    box_faces(mesh, corners, mat, uvs)


def track(mesh, a, b, z, rng, broken=None):
    """Sleepers and two rails from a to b at floor height z; broken=(t0, t1) leaves a gap."""
    a, b = np.array(a, float), np.array(b, float)
    d = b - a
    L = np.linalg.norm(d)
    d /= L
    side = np.array((-d[1], d[0]))
    t = 10.0
    while t < L - 8:
        if not broken or not (broken[0] * L < t < broken[1] * L):
            c = a + d * t
            jitter = rng.uniform(-3, 3)
            p0 = np.r_[c + side * 44 + d * jitter * 0.3, z + 2]
            p1 = np.r_[c - side * 44 - d * jitter * 0.3, z + 2]
            beam(mesh, p0, p1, 9, 4, PLANKS, uvs=48.0)
        t += rng.uniform(20, 26)
    for sgn in (-1, 1):
        segs = [(0.0, 1.0)] if not broken else [(0.0, broken[0]), (broken[1], 1.0)]
        for t0, t1 in segs:
            p0 = np.r_[a + d * L * t0 + side * 27 * sgn, z + 7]
            p1 = np.r_[a + d * L * t1 + side * 27 * sgn, z + 7]
            beam(mesh, p0, p1, 3, 6, RUST, uvs=32.0)


def portal_frame(mesh, name, rng):
    """Timber posts and lintel at a portal, the boards that close the tunnel, the rails inside."""
    cols = RECESS_COLS.get(name)
    if not cols:
        return
    (px, py), hw, depth = PORTALS[name]
    m = np.mean([c[3] for c in cols], axis=0)
    m /= np.linalg.norm(m)                       # into the rock
    t = np.array((-m[1], m[0]))                  # along the wall
    c0 = np.array((px, py))
    for sgn in (-1, 1):
        base = c0 + t * sgn * (hw - 18) - m * 4
        beam(mesh, (*base, RAIL_Z0 - 4), (*base, RAIL_Z1 + 18), 20, 20, TIMBER)
        beam(mesh, (*(base + m * 60), RAIL_Z0 - 4), (*(base + m * 60), RAIL_Z1 + 6), 16, 16, TIMBER)
    l0, l1 = c0 - t * (hw + 6) - m * 4, c0 + t * (hw + 6) - m * 4
    beam(mesh, (*l0, RAIL_Z1 + 12), (*l1, RAIL_Z1 + 12), 22, 20, TIMBER)
    # boards across the back, a few missing
    back = c0 + m * (depth - 12)
    z = RAIL_Z0
    while z < RAIL_Z1 - 4:
        if rng.random() > 0.15:
            b0, b1 = back - t * (hw - 4), back + t * (hw - 4)
            jit = rng.uniform(-4, 4)
            beam(mesh, (*b0, z + 7 + jit * 0.2), (*b1, z + 7 - jit * 0.2), 4, 13, PLANKS, uvs=96.0)
        z += 15
    track(mesh, c0 - m * 2, back - m * 4, RAIL_Z0, rng)


def bridge(mesh, rng):
    """A steel truss bridge across section 4 between the two portals, its middle fallen in."""
    a = np.array(PORTALS["west"][0]) + np.array((-60.0, 0))
    b = np.array(PORTALS["east"][0]) + np.array((60.0, 0))
    L = np.linalg.norm(b - a)
    d = (b - a) / L
    side = np.array((-d[1], d[0]))
    gap = (0.46, 0.62)
    zt = RAIL_Z0
    for t0, t1 in ((0.0, gap[0]), (gap[1], 1.0)):
        for sgn in (-1, 1):
            g0, g1 = a + d * L * t0 + side * 40 * sgn, a + d * L * t1 + side * 40 * sgn
            beam(mesh, (*g0, zt - 22), (*g1, zt - 22), 10, 36, RUST, uvs=96.0)           # girder
            beam(mesh, (*(g0 + side * 14 * sgn), zt + 74), (*(g1 + side * 14 * sgn), zt + 74), 8, 8, RUST)  # top chord
            n = max(2, int((t1 - t0) * L / 56))
            for k in range(n + 1):
                tt = t0 + (t1 - t0) * k / n
                q = a + d * L * tt + side * 54 * sgn
                beam(mesh, (*q, zt - 4), (*q, zt + 74), 6, 6, RUST)
                if k < n:
                    q2 = a + d * L * (t0 + (t1 - t0) * (k + 1) / n) + side * 54 * sgn
                    beam(mesh, (*q, zt - 4), (*q2, zt + 74), 4, 4, RUST)
    # the piece that broke off: hanging from the west part, tipped down
    pivot = a + d * L * gap[0]
    ang = math.radians(38)
    for sgn in (-1, 1):
        p0 = np.r_[pivot + side * 40 * sgn, zt - 22]
        p1 = p0 + np.r_[d * math.cos(ang) * L * 0.16, -math.sin(ang) * L * 0.16]
        beam(mesh, p0, p1, 10, 36, RUST, uvs=96.0)
    track(mesh, a - d * 4, b + d * 4, zt, rng, broken=gap)


def gallery(mesh, rng):
    """Rails along the gallery cut into the wall, a wagon left standing on them."""
    cols = RECESS_COLS.get("gallery", [])
    if not cols:
        return
    cols = sorted(cols, key=lambda c: c[2])
    pts = [np.array((c[1], c[2])) + c[3] * (GALLERY_DEPTH * 0.5) for c in cols]
    start = np.array(PORTALS["far"][0]) + np.array((-40.0, 0))
    line = [start] + pts
    for p, q in zip(line[:-1], line[1:]):
        track(mesh, p, q, RAIL_Z0, rng)
    # a few rocks lie beside the track near the adit
    end = line[-1]
    for k in range(2):
        ctr = end + np.array((rng.uniform(-20, 20), rng.uniform(-50, 10)))
        u = np.array((1.0, 0.0)); v = np.array((0.0, 1.0))
        STONES.append((ctr, u, v, rng.uniform(16, 30), rng.uniform(14, 26), RAIL_Z0 - 4, RAIL_Z0 + rng.uniform(16, 40)))
    # the ore wagon
    k = len(line) // 2
    c = line[k]
    d = line[min(k + 1, len(line) - 1)] - line[max(k - 1, 0)]
    d /= np.linalg.norm(d)
    side = np.array((-d[1], d[0]))
    z0 = RAIL_Z0 + 16
    body = []
    for kk in range(8):
        ex = (1 if kk & 1 else -1) * 52 * (1.0 if kk & 4 else 0.82)
        ey = (1 if kk & 2 else -1) * 32 * (1.0 if kk & 4 else 0.85)
        ez = z0 + (44 if kk & 4 else 6)
        body.append(np.r_[c + d * ex + side * ey, ez])
    box_faces(mesh, body, RUST, 48.0)
    for ex in (-30, 30):
        for ey in (-27, 27):
            w = c + d * ex + side * ey
            beam(mesh, (*(w - side * 3), RAIL_Z0 + 16), (*(w + side * 3), RAIL_Z0 + 16), 18, 18, RUST)


def railway(mesh_for, rng):
    for name in PORTALS:
        cols = RECESS_COLS.get(name)
        if cols:
            portal_frame(mesh_for(cols[0][1:3]), name, rng)
    bridge(mesh_for(PORTALS["east"][0]), rng)
    gallery(mesh_for(PORTALS["far"][0]), rng)
    REPORT["railway"] = {k: len(v) for k, v in RECESS_COLS.items()}

# ---------------------------------------------------------------- the natural arch (stage 4)
ARCH_X = 900.0


def natural_arch(mesh_for, free):
    """A sandstone arch across the top straight (section 5), high above the road."""
    line = LineString([(ARCH_X, 2600), (ARCH_X, 4000)]).intersection(free)
    segs = [g for g in getattr(line, "geoms", [line]) if g.length > 100]
    if not segs:
        return
    seg = max(segs, key=lambda g: g.length)
    y0, y1 = sorted(c[1] for c in seg.coords)
    yS, yN = y0 - 230, y1 + 230
    n = 30
    rings = []
    for k in range(n + 1):
        t = k / n
        y = yS + (yN - yS) * t
        x = ARCH_X + 22 * math.sin(2.6 * t + 0.4)
        span = smoothstep(0.0, 1.0, min(1.0, max(0.0, (y - y0 + 60) / (y1 - y0 + 120))))
        zb = 440 + 150 * math.sin(math.pi * span)
        zt = 720 + 30 * (vnoise(x, y, 200, 301) - 0.5)
        w = 92 - 34 * math.sin(math.pi * span)
        ring = []
        for a in np.linspace(0, 2 * math.pi, 14, endpoint=False):
            ca, sa = math.cos(a), math.sin(a)
            # a rounded box: flat-ish top, round underside
            ex = math.copysign(abs(ca) ** 0.6, ca)
            ez = math.copysign(abs(sa) ** 0.8, sa)
            lump = 1 + 0.12 * (vnoise(x + 40 * ca, y + 37 * sa, 45, 311) - 0.5)
            px = x + ex * w * lump
            pz = (zb + zt) / 2 + ez * (zt - zb) / 2 * lump
            ring.append(np.array((px, y, pz)))
        rings.append(ring)
    mesh = mesh_for((ARCH_X, (y0 + y1) / 2))
    m = len(rings[0])
    for k in range(n):
        A, B = rings[k], rings[k + 1]
        ctr = (sum(A) + sum(B)) / (2 * m)
        for i in range(m):
            i2 = (i + 1) % m
            for p, q, r in ((A[i], B[i], B[i2]), (A[i], B[i2], A[i2])):
                nn = np.cross(q - p, r - p)
                if np.linalg.norm(nn) < 1e-3:
                    continue
                fc = (p + q + r) / 3
                axis = np.array((ctr[0], fc[1], ctr[2]))
                if np.dot(nn, fc - axis) < 0:
                    q, r = r, q
                    nn = -nn
                nrm = nn / np.linalg.norm(nn)
                mat = LEDGE if nrm[2] > 0.62 else ROCK
                mesh.add_tri(mat, tuple(p), tuple(q), tuple(r), *uv_dominant((p, q, r), nrm, UV))
    REPORT["arch"] = {"x": ARCH_X, "span": [round(y0), round(y1)]}

# ---------------------------------------------------------------- hoodoos (stage 4)
HOODOO_AT = (-1044.0, 2200.0)      # above the roundabout


def hoodoos(mesh_for, rings, prof, rng):
    """Three hoodoos on the rim above the roundabout: pillars of soft rock under a hard cap."""
    pts = []
    for P, N, L in rings:
        for p, n in zip(P, N):
            d = math.dist(p, HOODOO_AT)
            if d < 520:
                pts.append((d, p, n))
    pts.sort(key=lambda t: t[0])
    chosen = []
    for d, p, n in pts:
        if all(math.dist(p, q) > 300 for _, q, _ in chosen):
            chosen.append((d, p, n))
        if len(chosen) == 3:
            break
    for k, (d, p, n) in enumerate(chosen):
        x, y = p
        top = rim_height(x, y)
        off = prof.offset(x, y, top, 0)
        base = p + n * (off + 75)
        z0 = top - 30
        H = rng.uniform(430, 560)
        lean = np.array((rng.uniform(-0.06, 0.06), rng.uniform(-0.06, 0.06)))
        # radius profile: (height fraction, radius) - wide foot, banded column, thin neck, cap
        prof_r = [(0.0, 82), (0.08, 70), (0.16, 56), (0.22, 62), (0.33, 46), (0.40, 52), (0.52, 38),
                  (0.60, 44), (0.70, 32), (0.78, 26), (0.82, 54), (0.88, 62), (0.95, 58), (1.0, 30)]
        seg = 16
        rings_h = []
        for f, r in prof_r:
            z = z0 + H * f
            c = base + lean * (z - z0)
            ring = []
            for a in np.linspace(0, 2 * math.pi, seg, endpoint=False):
                rr = 1.3 * r * (1 + 0.16 * (vnoise(c[0] + 50 * math.cos(a), c[1] + 50 * math.sin(a) + z, 40, 401 + k) - 0.5))
                ring.append(np.array((c[0] + rr * math.cos(a), c[1] + rr * math.sin(a), z)))
            rings_h.append((c, z, ring))
        mesh = mesh_for(base)
        for (c0, za, A), (c1, zb, B) in zip(rings_h[:-1], rings_h[1:]):
            for i in range(seg):
                i2 = (i + 1) % seg
                for a, b, c in ((A[i], B[i], B[i2]), (A[i], B[i2], A[i2])):
                    nn = np.cross(b - a, c - a)
                    if np.linalg.norm(nn) < 1e-3:
                        continue
                    fc = (a + b + c) / 3
                    axis = np.array((c0[0], c0[1], fc[2]))
                    if np.dot(nn, fc - axis) < 0:
                        b, c = c, b
                        nn = -nn
                    nrm = nn / np.linalg.norm(nn)
                    mat = LEDGE if nrm[2] > 0.62 else ROCK
                    mesh.add_tri(mat, tuple(a), tuple(b), tuple(c), *uv_dominant((a, b, c), nrm, UV))
        # the top of the cap
        c1, zt, T = rings_h[-1]
        apex = np.array((c1[0], c1[1], zt + 10))
        for i in range(seg):
            a, b = T[i], T[(i + 1) % seg]
            nn = np.cross(b - a, apex - a)
            if nn[2] < 0:
                a, b = b, a
            mesh.add_tri(LEDGE, tuple(a), tuple(b), tuple(apex), *uv_dominant((a, b, apex), np.array((0, 0, 1.0)), UV))
    REPORT["hoodoos"] = len(chosen)

# ---------------------------------------------------------------- mine, dry wash, mesas (stage 5)
def headframe(mesh_for, rings, prof, rng):
    """The mine above the gallery: a timber headframe with its sheave wheel on the rim, an ore bin."""
    best = None
    for P, N, L in rings:
        for p, n in zip(P, N):
            d = math.dist(p, (1450.0, 2880.0))
            if best is None or d < best[0]:
                best = (d, p, n)
    _, p, n = best
    x, y = p
    top = rim_height(x, y)
    off = prof.offset(x, y, top, 0)
    c = p + n * (off + 150)
    z0, H, hb, ht = top - 40, 360.0, 78.0, 34.0
    t = np.array((-n[1], n[0]))
    mesh = mesh_for(c)
    corners = [(sx, sy) for sx in (-1, 1) for sy in (-1, 1)]
    legs = []
    for sx, sy in corners:
        b = c + n * sx * hb + t * sy * hb
        tp = c + n * sx * ht + t * sy * ht
        legs.append((b, tp))
        beam(mesh, (*b, z0), (*tp, z0 + H), 18, 18, TIMBER)
    for f in (0.28, 0.52, 0.76, 0.98):
        pts = [b + (tp - b) * f for b, tp in legs]
        z = z0 + H * f
        for i, j in ((0, 1), (1, 3), (3, 2), (2, 0)):
            beam(mesh, (*pts[i], z), (*pts[j], z), 12, 12, TIMBER)
    for f0, f1 in ((0.0, 0.28), (0.28, 0.52), (0.52, 0.76)):
        for i, j in ((0, 1), (2, 3)):
            a0 = legs[i][0] + (legs[i][1] - legs[i][0]) * f0
            b1 = legs[j][0] + (legs[j][1] - legs[j][0]) * f1
            beam(mesh, (*a0, z0 + H * f0), (*b1, z0 + H * f1), 8, 8, TIMBER)
    # sheave wheel on top, in the plane across the wall
    wc = np.r_[c, z0 + H + 44]
    R = 40
    seg = 14
    ring = [wc + np.r_[t * math.cos(a) * R, math.sin(a) * R] for a in np.linspace(0, 2 * math.pi, seg, endpoint=False)]
    for i in range(seg):
        beam(mesh, ring[i], ring[(i + 1) % seg], 6, 8, RUST, up=(n[0], n[1], 0))
        if i % 2 == 0:
            beam(mesh, wc, ring[i], 3, 3, RUST, up=(n[0], n[1], 0))
    beam(mesh, wc - np.r_[n * 22, 0], wc + np.r_[n * 22, 0], 8, 8, RUST)
    # the back strut down to the plateau
    beam(mesh, (*(c + n * 40), z0 + H * 0.9), (*(c + n * 300), z0 - 10), 16, 16, TIMBER)
    # an ore bin at the edge
    ob = c - n * 40 + t * 170
    body = [np.r_[ob + n * sx * 60 + t * sy * 50, z0 + (120 if sz else 30)] for sz in (0, 1) for sy in (-1, 1) for sx in (-1, 1)]
    body = [body[k] for k in (0, 1, 2, 3, 4, 5, 6, 7)]
    box_faces(mesh, [np.r_[ob + n * (60 if k & 1 else -60) + t * (50 if k & 2 else -50), z0 + (130 if k & 4 else 20)] for k in range(8)], PLANKS, 96.0)
    for sx in (-1, 1):
        for sy in (-1, 1):
            q = ob + n * sx * 56 + t * sy * 46
            beam(mesh, (*q, z0 - 20), (*q, z0 + 30), 12, 12, TIMBER)
    REPORT["mine"] = [round(v) for v in c]


def bpd_route(path):
    A, H = [], []
    for l in open(path):
        q = l.replace(":", " ").split()
        if len(q) >= 7:
            A.append(list(map(float, q[1:4]))); H.append(list(map(float, q[4:7])))
    A, H = np.array(A), np.array(H)
    t = np.linspace(0, 1, 30)[:, None]
    out = []
    for i in range(len(A)):
        j = (i + 1) % len(A)
        out.append((1 - t) ** 3 * A[i] + 3 * (1 - t) ** 2 * t * (A[i] + H[i]) + 3 * (1 - t) * t * t * (A[j] - H[j]) + t ** 3 * A[j])
    return np.vstack(out)[:, :2]


def dry_wash(kept, free, river, rng):
    """The valley (track length 1): sand and gravel instead of grass, cacti beside the line."""
    def swap(text):
        if "q3r_dirt_grass/grass08" not in text:
            return text
        b = Brush(text)
        if b.mins is None or (b.mins[0] + b.maxs[0]) / 2 > -4380:
            return text
        return text.replace(" q3r_dirt_grass/grass08 ", " " + WASH[len("textures/"):] + " ")
    kept[:] = [swap(t) for t in kept]
    BRUSHES[:] = [swap(t) for t in BRUSHES]
    from scipy.spatial import cKDTree
    route = []
    for f in ("q3r_sk1_tl0.bpd", "q3r_sk1_tl1.bpd"):
        pth = ROOT / "baseq3r" / "maps" / f
        if pth.exists():
            route.append(bpd_route(pth))
    tree = cKDTree(np.vstack(route)) if route else None
    inner = free.buffer(-50)
    wet = river.poly.buffer(60)
    placed = []
    tries = 0
    while len(placed) < 16 and tries < 4000:
        tries += 1
        p = (rng.uniform(-5000, -4480), rng.uniform(-700, 2950))
        q = Point(*p)
        if not inner.contains(q) or wet.contains(q):
            continue
        if tree is not None and tree.query(p)[0] < 190:
            continue
        if any(math.dist(p, o) < 160 for o in placed):
            continue
        placed.append(p)
        ENTITIES.append({"classname": "misc_model", "model": "models/mapobjects/cactus/cactus.md3",
                         "origin": "%d %d 4" % p, "angle": "%d" % rng.uniform(0, 360),
                         "modelscale": "%.2f" % rng.uniform(0.8, 1.5)})
    REPORT["wash_cacti"] = len(placed)


MESAS = [(-5700, 4700, 700, 1750), (-6000, 300, 520, 1500), (-5400, -2600, 650, 1650), (1800, 5000, 600, 1600),
         (4300, 4300, 560, 1900), (4500, -2500, 700, 1700), (-1500, -2700, 500, 1450)]


def mesas(mesh_for, free, rng):
    """Table mountains in the haze round the canyon: talus, a sheer cliff, a flat cap."""
    n = 0
    for k, (cx, cy, R, top) in enumerate(MESAS):
        if free.distance(Point(cx, cy)) < R + 300:
            continue
        base = rim_height(cx, cy) - 60
        seg = 22
        radii = [1 + 0.22 * (vnoise(cx + 300 * math.cos(a), cy + 300 * math.sin(a), 420, 501 + k) - 0.5)
                 for a in np.linspace(0, 2 * math.pi, seg, endpoint=False)]
        tiers = [(base, 1.28), (base + 0.22 * (top - base), 1.05), (base + 0.25 * (top - base), 0.98),
                 (top - 140, 0.94), (top - 120, 0.86), (top, 0.84)]
        rings = []
        for z, f in tiers:
            ring = []
            for a, r in zip(np.linspace(0, 2 * math.pi, seg, endpoint=False), radii):
                rr = R * r * f
                ring.append(np.array((cx + rr * math.cos(a), cy + rr * math.sin(a), z)))
            rings.append(ring)
        mesh = mesh_for((cx, cy))
        for A, B in zip(rings[:-1], rings[1:]):
            for i in range(seg):
                i2 = (i + 1) % seg
                for a, b, c in ((A[i], A[i2], B[i2]), (A[i], B[i2], B[i])):
                    nn = np.cross(b - a, c - a)
                    if np.linalg.norm(nn) < 1e-3:
                        continue
                    if np.dot(nn[:2], ((a + b + c) / 3)[:2] - (cx, cy)) < 0:
                        b, c = c, b
                        nn = -nn
                    nrm = nn / np.linalg.norm(nn)
                    mesh.add_tri(LEDGE if nrm[2] > 0.62 else FAR, tuple(a), tuple(b), tuple(c), *uv_dominant((a, b, c), nrm, 512.0))
        T = rings[-1]
        ap = np.array((cx, cy, top + 6))
        for i in range(seg):
            a, b = T[i], T[(i + 1) % seg]
            if np.cross(b - a, ap - a)[2] < 0:
                a, b = b, a
            mesh.add_tri(TOP, tuple(a), tuple(b), tuple(ap), *uv_dominant((a, b, ap), np.array((0, 0, 1.0)), 512.0))
        n += 1
    REPORT["mesas"] = n

# ---------------------------------------------------------------- textures

def periodic_noise(h, w, sy, sx, seed, beta=2.0):
    """Tileable noise by spectral synthesis; sx, sy stretch the features (bigger = longer)."""
    r = np.random.default_rng(seed)
    fy = np.fft.fftfreq(h)[:, None] * sy
    fx = np.fft.fftfreq(w)[None, :] * sx
    f = np.sqrt(fx * fx + fy * fy)
    f[0, 0] = 1
    spec = (r.normal(size=(h, w)) + 1j * r.normal(size=(h, w))) / f ** (beta / 2)
    spec[0, 0] = 0
    a = np.real(np.fft.ifft2(spec))
    return (a - a.mean()) / (a.std() + 1e-9)


def write_textures():
    TEXDIR.mkdir(parents=True, exist_ok=True)
    S = 512
    yy = np.arange(S)[:, None] * np.ones((1, S))
    # sandstone detail: sharp laminae (warped, horizontal; cross-bedded in some bands), grain, pits
    xx = np.arange(S)[None, :] * np.ones((S, 1))
    warp = periodic_noise(S, S, 1, 4, 1) * 4.0
    def lines(v, period, width):
        f = (v / period) % 1.0
        return np.exp(-((f - 0.5) / width) ** 2)
    lam = 0.55 * lines(yy + warp, 16.0, 0.16) + 0.45 * lines(yy + warp * 1.6 + 3, 42.67, 0.07)
    cross_bed = 0.6 * lines(yy + 0.5 * xx + warp, 16.0, 0.14)
    band_mask = (periodic_noise(S, S, 4, 1, 2) > 0.5).astype(float)
    band_mask = np.array(Image.fromarray((band_mask * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(5))) / 255
    lam = lam * (1 - band_mask) + cross_bed * band_mask
    lam *= 0.6 + 0.4 * (periodic_noise(S, S, 1, 3, 12, beta=2.0) > -0.3)
    grain = periodic_noise(S, S, 1, 1, 3, beta=0.3)
    blotch = periodic_noise(S, S, 1, 1, 4, beta=3.0)
    pits = periodic_noise(S, S, 2, 1, 14, beta=1.6)
    pit = np.clip((pits - 2.0) / 0.6, 0, 1)
    rim = np.clip((pits - 1.6) / 0.4, 0, 1) - pit
    crack = np.abs(periodic_noise(S, S, 1, 6, 5, beta=2.6))
    crack = np.clip(1 - crack / 0.05, 0, 1) * (periodic_noise(S, S, 1, 1, 6, beta=3) > 0.7)
    L = 0.72 - 0.24 * lam + 0.07 * grain + 0.035 * blotch - 0.30 * pit + 0.06 * rim - 0.28 * crack
    base = np.array([222, 158, 112]) / 255.0
    img = np.clip(L[..., None] * base[None, None, :] * 1.22, 0, 1)
    photo = PHOTOS / "Rock029_Color.jpg"
    if photo.exists():
        # the photo (ambientCG Rock029, CC0) with the horizontal bedding laid over it
        ph = np.asarray(Image.open(photo).convert("RGB").resize((S, S), Image.LANCZOS), float) / 255.0
        grey = ph.mean(2, keepdims=True)
        ph = grey + (ph - grey) * 0.8
        ph *= 0.40 / ph.mean()
        shade = 1.0 - 0.30 * lam - 0.22 * pit - 0.2 * crack + 0.04 * grain
        img = np.clip(ph * shade[..., None], 0, 1)
    Image.fromarray((img * 255).astype(np.uint8)).save(TEXDIR / "sandstone.jpg", quality=92)
    # ledge: sand and gravel on the shelves
    g1 = periodic_noise(S, S, 1, 1, 7, beta=0.2)
    g2 = periodic_noise(S, S, 1, 1, 8, beta=2.4)
    peb = (periodic_noise(S, S, 1, 1, 9, beta=1.2) > 1.6).astype(float)
    peb = np.array(Image.fromarray((peb * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2))) / 255
    L2 = 0.72 + 0.05 * g1 + 0.07 * g2 - 0.18 * peb
    sand = np.array([206, 158, 112]) / 255.0
    img2 = np.clip(L2[..., None] * sand[None, None, :] * 1.2, 0, 1)
    photo = PHOTOS / "Ground088_Color.jpg"
    if photo.exists():
        # sand and grit on the shelves: ambientCG Ground088 (CC0), a little warmer
        ph = np.asarray(Image.open(photo).convert("RGB").resize((S, S), Image.LANCZOS), float) / 255.0
        img2 = np.clip(ph * np.array([1.08, 0.97, 0.9]) * (0.62 / ph.mean()), 0, 1)
    Image.fromarray((img2 * 255).astype(np.uint8)).save(TEXDIR / "ledge.jpg", quality=92)
    # the river bed: the same grit, wet and darker, with a few pebbles
    peb2 = (periodic_noise(S, S, 1, 1, 19, beta=1.1) > 1.5).astype(float)
    peb2 = np.array(Image.fromarray((peb2 * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.5))) / 255
    bed = np.clip(img2 * np.array([0.55, 0.52, 0.5]) * (1 - 0.25 * peb2[..., None]) + 0.08 * peb2[..., None], 0, 1)
    Image.fromarray((bed * 255).astype(np.uint8)).save(TEXDIR / "riverbed.jpg", quality=92)
    for name, src, mul in (("rust", "Rust009_Color.jpg", 0.85), ("planks", "Planks039_Color.jpg", 0.55),
                           ("timber", "Wood035_Color.jpg", 0.9)):
        ph = PHOTOS / src
        if ph.exists():
            im = np.asarray(Image.open(ph).convert("RGB").resize((S, S), Image.LANCZOS), float) / 255.0
            Image.fromarray((np.clip(im * mul, 0, 1) * 255).astype(np.uint8)).save(TEXDIR / (name + ".jpg"), quality=90)
    wash = img2 * np.array([0.62, 0.6, 0.58]) * (1 - 0.22 * peb2[..., None]) + 0.07 * peb2[..., None]
    wash = 0.7 * wash + 0.3 * wash.mean(axis=2, keepdims=True)     # sun-bleached gravel, a little greyer
    Image.fromarray((np.clip(wash, 0, 1) * 255).astype(np.uint8)).save(TEXDIR / "wash.jpg", quality=90)
    shore = np.clip(img2 * np.array([0.6, 0.56, 0.52]), 0, 1)
    Image.fromarray((shore * 255).astype(np.uint8)).save(TEXDIR / "shore.jpg", quality=92)
    Image.fromarray((img2 * 255).astype(np.uint8)).resize((256, 256)).save(TEXDIR / "plateau.jpg", quality=90)


def write_macro(layers):
    """Strata colours by height (v = z / 1280) with desert varnish hanging from the hard layers.
    Mid grey is neutral (the stage doubles it)."""
    W, H = 256, 512
    zpp = 1280.0 / H
    palette = [(156, 112, 96), (140, 104, 92), (150, 118, 100), (150, 126, 106), (168, 146, 124),
               (124, 100, 94), (160, 124, 100), (176, 160, 140)]
    rng = random.Random(SEED + 5)
    img = np.zeros((H, W, 3))
    zrow = (H - 1 - np.arange(H)) * zpp          # image row 0 is the top (v=0 -> z=0 at the bottom with flipped v)
    zrow = np.arange(H) * zpp
    colors = []
    for zb, zt, hard in layers:
        c = np.array(rng.choice(palette), float) + rng.uniform(-6, 6)
        if hard >= 0.45:
            c *= 1.05
        colors.append((zb, zt, c))
    for i, z in enumerate(zrow):
        for zb, zt, c in colors:
            if zb <= z < zt:
                img[i, :] = c
                break
    # soft vertical blending of the band edges
    img = np.array(Image.fromarray(img.astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2)), float)
    # varnish: dark streaks hanging down from the top of some hard layers, sparse and soft-edged
    xs = np.arange(W)
    for zb, zt, hard in layers:
        if hard < 0.55:
            continue
        r0 = int(zt / zpp)
        for _ in range(rng.randint(2, 6)):
            cx, wid = rng.uniform(0, W), rng.uniform(3, 14)
            dx = np.minimum(np.abs(xs - cx), W - np.abs(xs - cx))
            prof = np.exp(-(dx / wid) ** 2)
            length = int(rng.uniform(50, 240) / zpp)
            strength = rng.uniform(0.25, 0.5)
            for k in range(length):
                r = r0 - k
                if 0 <= r < H:
                    fade = (1 - k / length) ** 1.2
                    img[r, :] *= (1 - strength * prof * fade)[:, None]
    noise = periodic_noise(H, W, 1, 1, 33, beta=2.5)
    img *= (1 + 0.05 * noise)[..., None]
    img = np.clip(img, 0, 255).astype(np.uint8)
    Image.fromarray(img[::-1]).save(TEXDIR / "strata.jpg", quality=92)


SHADER_HEAD = """// q3r_sk1 "Canyon Cruise": sandstone. Written by tools/maptools/make_canyoncruise.py.
// The rock is OBJ models (models/mapobjects/q3r_canyoncruise), baked into the BSP as lightmapped meta surfaces.
"""


def write_shaders():
    rock = f"""
{ROCK}
{{
	qer_editorimage {ROCK}.jpg
	q3map_forceMeta
	q3map_lightmapMergable
	q3map_lightmapSampleSize 16
	q3map_shadeAngle 65
	surfaceparm nonsolid
	surfaceparm nomarks
	{{
		map $lightmap
		rgbGen identity
	}}
	{{
		map {ROCK}.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}}
	{{
		map {TEX}strata.jpg
		blendFunc GL_DST_COLOR GL_SRC_COLOR
		tcMod scale 0.1875 0.3
		rgbGen identity
	}}
}}
"""
    ledge = f"""
{LEDGE}
{{
	qer_editorimage {LEDGE}.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 16
	q3map_shadeAngle 65
	surfaceparm nonsolid
	{{
		map $lightmap
		rgbGen identity
	}}
	{{
		map {LEDGE}.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}}
}}
"""
    top = f"""
{TOP}
{{
	qer_editorimage {TOP}.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 64
	q3map_shadeAngle 80
	surfaceparm nonsolid
	{{
		map $lightmap
		rgbGen identity
	}}
	{{
		map {TOP}.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}}
}}
"""
    block = f"""
{BLOCK}
{{
	qer_editorimage {ROCK}.jpg
	q3map_lightmapSampleSize 16
	{{
		map $lightmap
		rgbGen identity
	}}
	{{
		map {ROCK}.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}}
}}
"""
    ground = ""
    for name, img in ((BED, TEX + "riverbed"), (SHORE, TEX + "shore")):
        ground += f"""
{name}
{{
	qer_editorimage {img}.jpg
	q3map_nonplanar
	q3map_shadeAngle 60
	q3map_lightmapSampleSize 16
	{{
		map $lightmap
		rgbGen identity
	}}
	{{
		map {img}.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}}
}}
"""
    water = f"""
{WATER}
{{
	// the river: q3r_liquids/q3r_water_pool, muddy and darker, no surface light
	qer_editorimage textures/liquids/pool3d_4b.tga
	q3map_globaltexture
	qer_trans .8
	surfaceparm trans
	surfaceparm nonsolid
	surfaceparm SURF_WET
	surfaceparm nolightmap
	cull disable
	q3r_water textures/q3r_liquids/water_normal.tga 256 0.03 0.04
	q3r_waterColor 0.34 0.26 0.16 0.7
	q3r_waterFresnel 0.1 4
	q3r_waterSpecular 0.4
	{{
		map textures/liquids/pool3d_5c2.tga
		blendFunc GL_dst_color GL_zero
		rgbgen const ( 0.7 0.6 0.45 )
		tcmod scale .5 .5
		tcmod scroll -.06 .002
	}}
	{{
		map textures/liquids/pool3d_3c2.tga
		blendFunc GL_dst_color GL_zero
		rgbgen identity
		tcmod scale .25 .5
		tcmod scroll .001 .03
	}}
}}

{FALLS}
{{
	// q3r_liquids/q3r_waterfall, dimmed for the storm light in the canyon
	qer_editorimage textures/q3r_liquids/waterfall_body.jpg
	qer_trans 0.7
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nomarks
	surfaceparm nolightmap
	cull disable
	{{
		map textures/q3r_liquids/waterfall_body.jpg
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen const ( 0.62 0.6 0.55 )
		alphaGen const 0.68
		tcMod turb 0 0.012 0 0.6
		tcMod scroll 0 -1.1
	}}
	{{
		map textures/q3r_liquids/waterfall_streaks.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen const ( 0.4 0.4 0.38 )
		tcMod scroll 0 -2.4
	}}
	{{
		map textures/q3r_liquids/waterfall_streaks.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen const ( 0.3 0.33 0.36 )
		tcMod scale 1.3 0.8
		tcMod scroll 0.06 -1.7
	}}
}}
"""
    props = ""
    for name in (RUST, PLANKS, TIMBER):
        props += f"""
{name}
{{
	qer_editorimage {name}.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 8
	surfaceparm nonsolid
	{{
		map $lightmap
		rgbGen identity
	}}
	{{
		map {name}.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}}
}}
"""
    wash = f"""
{WASH}
{{
	qer_editorimage {TEX}wash.jpg
	surfaceparm SURF_DIRT
	surfaceparm dust
	q3map_lightmapSampleSize 16
	{{
		map $lightmap
		rgbGen identity
	}}
	{{
		map {TEX}wash.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}}
}}

{FAR}
{{
	qer_editorimage {ROCK}.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 64
	q3map_shadeAngle 70
	surfaceparm nonsolid
	{{
		map $lightmap
		rgbGen identity
	}}
	{{
		map {ROCK}.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}}
	{{
		map {TEX}strata.jpg
		blendFunc GL_DST_COLOR GL_SRC_COLOR
		tcMod scale 0.75 0.3
		rgbGen identity
	}}
}}
"""
    SHADER.write_text(SHADER_HEAD + rock + ledge + top + block + ground + water + props + wash)
    lst = ROOT / "baseq3r" / "scripts" / "shaderlist.txt"
    names = lst.read_text().split()
    if "q3r_canyoncruise" not in names:
        lst.write_text(lst.read_text().rstrip("\n") + "\nq3r_canyoncruise\n")


# ---------------------------------------------------------------- checks, output

def validate(free, rings, candidates_kept):
    """Rock and clip never come in front of the old drivable space less a margin; report how far
    the new foot line moved from the old wall line."""
    bnd = free.boundary
    inside, outside = [], []
    for P, N, L in rings:
        for p in P:
            d = bnd.distance(Point(p))
            (inside if free.contains(Point(p)) else outside).append(d)
    REPORT["foot_vs_old_wall"] = {"max_in_front": round(max(inside), 1), "max_behind": round(max(outside), 1),
                                  "in_front_over_16": sum(d > 16 for d in inside)}


def write_map(kv, kept, others):
    lines = ["// Canyon Cruise by SystemKrash & insellium; sandstone rebuild: tools/maptools/make_canyoncruise.py "
             "(source tools/maptools/src/q3r_sk1_orig.map)", "{"]
    for k, v in kv.items():
        lines.append(f'"{k}" "{v}"')
    lines += kept + BRUSHES
    lines.append("}")
    for kv2, brs in others:
        lines.append("{")
        for k, v in kv2.items():
            lines.append(f'"{k}" "{v}"')
        for b in brs:
            lines.append(b.strip())
        lines.append("}")
    for e in ENTITIES:
        lines.append("{")
        for k, v in e.items():
            lines.append(f'"{k}" "{v}"')
        lines.append("}")
    target = ROOT / "baseq3r" / "maps" / f"{NAME}.map"
    target.write_text("\n".join(lines) + "\n", encoding="latin1")
    return target


def overview(free, rings):
    S = 0.12
    x0, y0, x1, y1 = WORLD
    im = Image.new("RGB", (int((x1 - x0) * S), int((y1 - y0) * S)), (120, 84, 60))
    d = ImageDraw.Draw(im)
    T = lambda c: [((x - x0) * S, (y1 - y) * S) for x, y in c]  # noqa: E731
    d.polygon(T(free.exterior.coords), fill=(70, 70, 70))
    for r in free.interiors:
        d.polygon(T(r.coords), fill=(120, 84, 60))
    for P, N, L in rings:
        d.line(T(list(P) + [P[0]]), fill=(255, 220, 120), width=2)
    for z, c in ((SLOT, (80, 160, 255)), (OVERHANG, (255, 90, 90))):
        d.rectangle(T([(z[0], z[3]), (z[2], z[1])]), outline=c, width=3)
    DOCS.mkdir(parents=True, exist_ok=True)
    im.save(DOCS / "overview.png")


def build():
    rng = random.Random(SEED)
    kv, kept, candidates, others, floors, walls, stats = read_original()
    free = canyon(floors, walls)
    REPORT["original"] = stats
    REPORT["_road"] = ROAD[0]
    # low blocks: keep those that stand in the canyon, drop the bits of the old shortcut block
    inner = free.buffer(-4, join_style=2)
    for text, b, hull in candidates:
        if inner.contains(hull.centroid):
            # the old wooden blocks on the road keep their collision (clip) and get a rough rock skin
            kept.append(text.strip().replace(" " + WALL + " ", " " + CLIP + " "))
            BLOCKS.append(b.verts)
            stats["obstacles"] += 1
    REPORT["canyon_area"] = round(free.area)
    # the old lamp in the shortcut tunnel is inside the rock now
    others = [(k, b) for k, b in others if not (k.get("classname") == "light" and
              not free.contains(Point(*map(float, k["origin"].split()[:2]))))]
    # sound: the rain comes from the weather system now (only when it rains); the old map looped rain
    # through 21 speakers and the music key all the time. A few of them become a soft canyon wind.
    kv = {k: v for k, v in kv.items() if k != "music"}
    speakers, rest = [], []
    for k, b in others:
        (speakers if k.get("classname") == "target_speaker" and "rain" in k.get("noise", "") else rest).append((k, b))
    for i, (k, b) in enumerate(speakers):
        if i % 3 == 0:
            k = dict(k, noise="sound/world/wind%d" % (1 + (i // 3) % 2))
            rest.append((k, b))
    others = rest
    REPORT["wind_speakers"] = sum(1 for k, b in others if k.get("classname") == "target_speaker")
    # stage 2: the river widens the canyon where it runs
    river = River(free)
    free = clean_corridor(free.union(river.poly))
    kept = river_floor(river, kept, free, floors)
    near = river.poly.buffer(80)
    drop = [k for k, v in enumerate(BLOCKS) if near.intersects(MultiPoint([tuple(p[:2]) for p in v]).convex_hull)]
    for k in sorted(drop, reverse=True):
        verts = BLOCKS.pop(k)
        lo, hi = verts.min(0), verts.max(0)
        kept = [t for t in kept if not (CLIP in t and (lambda b: b.mins is not None and np.allclose(b.mins, lo, atol=0.6)
                                                        and np.allclose(b.maxs, hi, atol=0.6))(Brush(t)))]
    REPORT.setdefault("river", {})["blocks_removed"] = len(drop)
    ford_stones(river)
    wx, wy = WATERFALL
    pool = river.c[0] + 40 * (river.c[0] - np.array(WATERFALL)) / np.linalg.norm(river.c[0] - np.array(WATERFALL))
    others.append(({"classname": "rally_fx_spray", "origin": "%d %d %d" % (pool[0], pool[1], WATER_Z),
                    "radius": "90", "height": "220", "size": "110", "rate": "34", "droplets": "60"}, []))
    others.append(({"classname": "target_speaker", "origin": "%d %d %d" % (pool[0], pool[1], 60),
                    "noise": "sound/world/waterfall", "spawnflags": "1"}, []))
    rings = foot_rings(free)
    REPORT["rings"] = [round(L) for P, N, L in rings]
    clip_prisms(rings)
    layers = strata(rng)
    prof = Profile(layers)
    meshes = {}

    def mesh_for(p):
        key = (int((p[0] - WORLD[0]) // 1536), int((p[1] - WORLD[1]) // 1536))
        return meshes.setdefault(key, Mesh())
    for i, (P, N, L) in enumerate(rings):
        rock_ring(mesh_for, P, N, L, prof, rng, f"ring{i}")
    river_lip(river, mesh_for, rng)
    railway(mesh_for, random.Random(SEED + 31))
    natural_arch(mesh_for, free)
    hoodoos(mesh_for, rings, prof, random.Random(SEED + 41))
    headframe(mesh_for, rings, prof, random.Random(SEED + 51))
    mesas(mesh_for, free, random.Random(SEED + 61))
    dry_wash(kept, free, river, random.Random(SEED + 71))
    for k, st in enumerate(STONES):
        boulder_mesh(mesh_for, *st, seed=k)
    plateau(free, mesh_for)
    for k, verts in enumerate(BLOCKS):
        rock_block(mesh_for, verts, k, 2.2 if k >= STONES_FROM[0] else 1.0)
    REPORT["rock_blocks"] = len(BLOCKS)
    occluders(free, rings)
    sky()
    MODELDIR.mkdir(parents=True, exist_ok=True)
    for f in MODELDIR.glob("rock_*.*"):
        f.unlink()
    tris = 0
    for (i, j), m in sorted(meshes.items()):
        name = f"rock_{i:02d}_{j:02d}.obj"
        tris += m.write(MODELDIR / name)
        REPORT["verts"] = REPORT.get("verts", 0) + m.nverts
        ENTITIES.append({"classname": "misc_model", "model": MODELPATH + name, "origin": "0 0 0",
                         "spawnflags": "4"})
    REPORT["models"] = len(meshes)
    REPORT["triangles"] = tris
    validate(free, rings, None)
    return kv, kept, others, free, rings, layers


def main():
    kv, kept, others, free, rings, layers = build()
    write_textures()
    write_macro(layers)
    write_shaders()
    target = write_map(kv, kept, others)
    overview(free, rings)
    report = {k: v for k, v in REPORT.items() if not k.startswith("_")}
    (DOCS / "validation.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))
    print("wrote", target)


if __name__ == "__main__":
    main()
