#!/usr/bin/env python3
"""Generate q3r_floodlight (Floodlight Speedway), stage 1: playable blockout.

A speedway under floodlights that is three maps in one:

- 4-team CTF on the oval: a rounded square with four banked turns (16
  degrees), raised on an embankment. Each team's base sits outside one
  turn (blue NE, red NW, green SW, yellow SE) with a pit lane onto each of
  the two neighbouring straights and a tunnel under its turn into the
  infield. In the infield stands the crane hall (the old Flag Frenzy
  blockout); ramps lead down from the middle of every straight.
- Racing / Racing DM on three lengths that share the start/finish on the
  south straight:
    short  (g_trackLength 0)  the oval
    medium (g_trackLength 1)  off the east straight, round the paddock
                              (NE), back onto the north straight
    long   (g_trackLength 2)  off the east straight, once round the whole
                              site, back onto the south straight
  All lengths can be raced in reverse (worldspawn "reversable").

What belongs to which mode is decided by entity keys (g_spawn.c):
"gametype" (CTF4 barriers close the outer ring, racing barriers close the
pits and the infield), "onlyTrackLength" (checkpoints, barriers across the
roads a length does not use). Barriers are func_static, see
docs/bpd-track-lengths.md.

Stage 1 is geometry and entities with plain textures. Floodlight masts,
grandstands, the paddock and the details come in the next stages.
Run with Python 3 + Pillow; uses tools/maptools/q3r_mapgen.
"""
from __future__ import annotations

import json
import math
from pathlib import Path

from q3r_mapgen import Course, MapBuilder, ShaderKit, cross, fitted, plane, smooth

ROOT = Path(__file__).resolve().parents[2]
NAME = "q3r_floodlight"
TEX = "q3r_floodlight/"
DOCS = ROOT / "docs" / "maps" / "floodlight"

SAMPLE = 32
TRACK_Z = 256                  # oval surface on the straights (inner edge everywhere)
HS = 2400                      # half length of a straight
R = 1400                       # turn radius of the centre line
HW = 512                       # half width of the oval
Y = HS + R                     # centre line of a straight (3800)
BANK = math.tan(math.radians(16))
OUT_WALL, IN_WALL = 48, 32     # oval walls (outer catch wall, inner wall)
TUNNEL = math.radians(15)      # half angle of the tunnel under each turn apex
SIDE_WALL = 32                 # walls of the other roads
GUARDRAIL_ROADS = ("ring", "link", "lane", "access")   # guardrails instead of concrete walls
PAD = (4800, 7000)             # base yard, local NE frame (x and y)
FLAG = 6250
HALF = 10240                   # half size of the sky box (trees stand beyond the ring)
SKY_TOP = 4096
RACING = "racing racing_dm team_racing team_racing_dm elimination"
RACING_DM = "racing_dm team_racing_dm elimination"
TEAMS = ("blue", "red", "green", "yellow")      # rotation 0..3: NE, NW, SW, SE
COLORS = {"red": (0.80, 0.18, 0.14), "blue": (0.16, 0.34, 0.82), "green": (0.20, 0.60, 0.24),
          "yellow": (0.94, 0.74, 0.10)}

MAP = MapBuilder(floor=-64)
CONVEX = []                    # (planes, solid?) of every brush, for the validation
ROADS = []
BRUSH_ENTITIES = []
REPORT = {}


BLOCK = 1024                   # worldspawn _blocksize: q3map2 splits the world there


def snap(v):
    """A corner closer than 2 units to a block line goes onto it: a sliver of
    a brush beyond the line is not filtered into that leaf (a hole)."""
    g = round(v / BLOCK) * BLOCK
    return g if abs(v - g) < 2 else v


def rot(x, y, k):
    for _ in range(k % 4):
        x, y = -y, x
    return x, y


# ---------------------------------------------------------------- brushes

def hexa_planes(corners, mats):
    """(normal, point, material) of a convex 8-corner block (as MapBuilder.hexa)."""
    c = [sum(p[i] for p in corners) / 8 for i in range(3)]
    quads = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    out = []
    for k, q in enumerate(quads):
        p0, p1, p2 = corners[q[0]], corners[q[1]], corners[q[2]]
        n = cross(tuple(b - a for a, b in zip(p0, p1)), tuple(b - a for a, b in zip(p0, p2)))
        ln = math.sqrt(sum(v * v for v in n))
        if ln < 1e-9:
            p2 = corners[q[3]]
            n = cross(tuple(b - a for a, b in zip(p0, p1)), tuple(b - a for a, b in zip(p0, p2)))
            ln = math.sqrt(sum(v * v for v in n))
        n = tuple(v / ln for v in n)
        if sum(nc * (pc - cc) for nc, pc, cc in zip(n, p0, c)) < 0:
            n = tuple(-v for v in n)
        m = mats.get(k, mats.get("default")) if isinstance(mats, dict) else mats
        out.append((n, p0, m))
    return out


def solid(planes, collide=True, scale=0.5):
    MAP.brush([MAP.face(plane(n, p), m, scale=scale) for n, p, m in planes])
    CONVEX.append((planes, collide))


def tri_prism(top, bot, mats):
    """Brush with a triangular top (always flat, so neighbours share their
    edges exactly), a triangular bottom and three upright sides."""
    def nrm(p0, p1, p2):
        n = cross(tuple(b - a for a, b in zip(p0, p1)), tuple(b - a for a, b in zip(p0, p2)))
        ln = math.sqrt(sum(v * v for v in n))
        return tuple(v / ln for v in n)
    nt = nrm(*top)
    if nt[2] < 0:
        nt = tuple(-v for v in nt)
    nb = nrm(*bot)
    if nb[2] > 0:
        nb = tuple(-v for v in nb)
    planes = [(nt, top[0], mats["top"]), (nb, bot[0], mats["bottom"])]
    sides = mats.get("sides") or (mats["side"],) * 3
    for k in range(3):
        p, q, r = top[k], top[(k + 1) % 3], top[(k + 2) % 3]
        dx, dy = q[0] - p[0], q[1] - p[1]
        ln = math.hypot(dx, dy)
        n = (dy / ln, -dx / ln, 0.0)
        if n[0] * (r[0] - p[0]) + n[1] * (r[1] - p[1]) > 0:
            n = (-n[0], -n[1], 0.0)
        planes.append((n, p, sides[k]))
    solid(planes)


DECAL_SIDE = "common/nodraw"  # hidden faces of paint and decal blocks (nonsolid, like the paint)
PROXY = False                  # --aasproxy: plain blocks instead of triangle strips, for bspc


def surface(road, a, b, l0, l1, zb, zt, mats, ends=(True, True)):
    """The road between samples a and b as triangle prisms. Sides inside the
    road (between the strips, the diagonals, and the ends where the next
    block of the same kind follows; ends[0] at a, ends[1] at b say whether
    those can be seen) are caulk: they were about 10,000 surfaces that
    nobody sees."""
    if PROXY:
        solid(hexa_planes(corners(road, a, b, l0, l1, zb, zt),
                          {0: mats["side"], 1: mats["side"], 2: mats["bottom"], 3: mats["side"], 4: mats["top"],
                           5: mats["side"]}))
        return
    def pt(j, lat, f):
        x, y, _ = road.point(j, lat)
        return (x, y, f(j, lat))
    # where the cross fall changes along the road (the bank build-up) the
    # quad is twisted; narrow strips keep the triangles close to it. Every
    # block of a road has the same strips, so neighbours share all corners
    # (no T-junctions).
    strips = 6 if road.kind == "oval" else 2
    edges = [l0 + (l1 - l0) * k / strips for k in range(strips + 1)]
    hidden = "common/caulk"
    side = mats["side"]
    for m0, m1 in zip(edges, edges[1:]):
        out0, out1 = m0 == edges[0], m1 == edges[-1]
        # edge order as in tri_prism: (0, 1), (1, 2), (2, 0)
        tri1 = (((a, m0), (a, m1), (b, m1)), (side if ends[0] else hidden, side if out1 else hidden, hidden))
        tri2 = (((a, m0), (b, m1), (b, m0)), (hidden, side if ends[1] else hidden, side if out0 else hidden))
        for tri, sides in (tri1, tri2):
            tri_prism([pt(j, lat, zt) for j, lat in tri], [pt(j, lat, zb) for j, lat in tri],
                      dict(mats, sides=sides))


def box(lo, hi, mat, faces=None, collide=True, scale=0.5):
    """Axis box; faces: per side a material or (material, texture fit)."""
    (x1, y1, z1), (x2, y2, z2) = lo, hi
    faces = faces or {}
    planes = [((0, 0, -1), (x1, y1, z1), faces.get("bot", mat)), ((0, 0, 1), (x2, y2, z2), faces.get("top", mat)),
              ((-1, 0, 0), (x1, y1, z1), faces.get("-x", mat)), ((1, 0, 0), (x2, y2, z2), faces.get("+x", mat)),
              ((0, -1, 0), (x1, y1, z1), faces.get("-y", mat)), ((0, 1, 0), (x2, y2, z2), faces.get("+y", mat))]
    MAP.brush([MAP.face(plane(n, p), m[0], scale=scale, tex=m[1]) if isinstance(m, tuple)
               else MAP.face(plane(n, p), m, scale=scale) for n, p, m in planes])
    CONVEX.append(([(n, p, m[0] if isinstance(m, tuple) else m) for n, p, m in planes], collide))


def rbox(k, lo, hi, z0, z1, mat, faces=None, collide=True):
    """Axis box given in the local NE frame, turned to quadrant k."""
    xs, ys = [], []
    for x, y in ((lo[0], lo[1]), (hi[0], hi[1])):
        rx, ry = rot(x, y, k)
        xs.append(rx)
        ys.append(ry)
    box((min(xs), min(ys), z0), (max(xs), max(ys), z1), mat, faces, collide)


def rfaces(k, faces):
    """Face keys of an rbox given in the local NE frame, turned to quadrant k."""
    out = {}
    for key, mat in faces.items():
        if key in ("top", "bot"):
            out[key] = mat
            continue
        v = {"+x": (1, 0), "-x": (-1, 0), "+y": (0, 1), "-y": (0, -1)}[key]
        rx, ry = rot(v[0], v[1], k)
        out[("+" if rx + ry > 0 else "-") + ("x" if rx else "y")] = mat
    return out


def brush_entity(keys, planes):
    body = "\n".join(MAP.face(plane(n, p), m, detail=False) for n, p, m in planes)
    BRUSH_ENTITIES.append("{\n" + "\n".join(f'"{k}" "{v}"' for k, v in keys.items()) + "\n{\n" + body + "\n}\n}")


def entity(classname, x, y, z, **keys):
    return MAP.entity(classname, x, y, z, **{k: str(v) for k, v in keys.items()})


# ---------------------------------------------------------------- roads

class Road:
    """A road: centre line samples (path, tan, nor), surface height and cross
    fall per sample, half width; the walls on both sides."""

    def __init__(self, name, course, hw, kind):
        self.name, self.course, self.hw, self.kind = name, course, hw, kind
        self.n = len(course.path)

    def z(self, i, lat=0.0):
        return self.course.ztab[i] + self.course.bank(i) * lat

    def point(self, i, lat=0.0):
        (px, py), nrm = self.course.path[i], self.course.nor[i]
        return snap(px + nrm[0] * lat), snap(py + nrm[1] * lat), self.z(i, lat)

    def inside(self, x, y, z, margin=8):
        """Is (x, y) on this road's surface, at about height z?"""
        c = self.course
        d, i = c.nearest(x, y, self.hw + 900)
        if d > self.hw + 900:
            return False
        s, lat = c.local(i, x, y)
        if abs(lat) >= self.hw - margin:
            return False
        return abs(c.road_z(s) + c.bank(i) * lat - z) < 120

    def heading(self, i):
        t = self.course.tan[i]
        return math.atan2(t[1], t[0])


class Oval(Road):
    def inside(self, x, y, z, margin=8):
        lat = oval_lat(x, y)
        if abs(lat) >= HW - margin:
            return False
        return abs(oval_z(x, y, lat) - z) < 120


def sq_dist(x, y):
    """Distance from the square [-HS, HS]^2 (the oval is its offset by R)."""
    dx, dy = max(0.0, abs(x) - HS), max(0.0, abs(y) - HS)
    return math.hypot(dx, dy)


def oval_lat(x, y):
    """Lateral offset from the oval centre line, inwards positive."""
    return R - sq_dist(x, y)


def oval_weight(x, y):
    """Bank weight at a point: 1 in the turns, eased in from 400 units before to 900 in."""
    ax, ay = abs(x), abs(y)
    if ax > HS and ay > HS:
        ang = math.atan2(ay - HS, ax - HS)               # 0 .. pi/2 inside the turn
        depth = R * min(ang, math.pi / 2 - ang)
    else:
        depth = -(HS - min(ax, ay))
    return smooth(-400, 900, depth)


def oval_z(x, y, lat):
    w = oval_weight(x, y)
    return TRACK_Z + BANK * w * (HW - lat)


def build_oval():
    """The oval as a Course: south straight middle, counter-clockwise."""
    pieces = [("line", (0, -Y), (HS, -Y)), ("arc", (HS, -HS), -90), ("line", (Y, -HS), (Y, HS)),
              ("arc", (HS, HS), 0), ("line", (HS, Y), (-HS, Y)), ("arc", (-HS, HS), 90),
              ("line", (-Y, HS), (-Y, -HS)), ("arc", (-HS, -HS), 180), ("line", (-HS, -Y), (0, -Y))]
    lens = [math.dist(p[1], p[2]) if p[0] == "line" else R * math.pi / 2 for p in pieces]
    total = sum(lens)
    n = round(total / SAMPLE)
    c = Course([], total / n)
    for k in range(n + 1):
        s = k * total / n
        for p, ln in zip(pieces, lens):
            if s <= ln + 1e-6:
                break
            s -= ln
        if p[0] == "line":
            (x0, y0), (x1, y1) = p[1], p[2]
            t = ((x1 - x0) / ln, (y1 - y0) / ln)
            x, y, kap = x0 + t[0] * s, y0 + t[1] * s, 0.0
        else:
            a = math.radians(p[2]) + s / R
            x, y = p[1][0] + R * math.cos(a), p[1][1] + R * math.sin(a)
            t, kap = (-math.sin(a), math.cos(a)), 1 / R
        c.path.append((x, y))
        c.s.append(k * total / n)
        c.tan.append(t)
        c.nor.append((-t[1], t[0]))
        c.kappa.append(kap)
    weights = [oval_weight(x, y) for x, y in c.path]
    c.ztab.extend(TRACK_Z + BANK * HW * w for w in weights)
    c.bank = lambda i: -BANK * weights[i]
    c.half_width = lambda s: HW
    c.hash_path()
    road = Oval("oval", c, HW, "oval")
    road.weights = weights
    return road


def spline_road(name, ctrl, hw, zfun, kind):
    c = Course([(x, y, 0) for x, y in ctrl], SAMPLE)
    c.build_path()
    c.ztab.extend(zfun(x, y, i, len(c.path)) for i, (x, y) in enumerate(c.path))
    c.bank = lambda i: 0.0
    c.half_width = lambda s: hw
    c.hash_path()
    return Road(name, c, hw, kind)


BRIDGE_X, BRIDGE_H = -2600, 288      # the outer ring crosses the access road on a bridge (north)


def bridge_lift(x, y):
    """Crest of the ring over the access road: flat top 600 wide, ramps of 1800."""
    if y < 7400:
        return 0.0
    return BRIDGE_H * (1 - smooth(300, 2100, abs(x - BRIDGE_X)))


def on_bridge(road, i):
    x, y = road.course.path[i]
    return road.name == "ring" and y > 7400 and abs(x - BRIDGE_X) < 460


def ring_z(x, y, i, n):
    return ramp_to_oval(x, y, i, n) + bridge_lift(x, y)


def ramp_to_oval(x, y, i, n, near=250, far=1650):
    """Road height that climbs onto the oval: 256 on and beside it, 4 far away."""
    d = abs(oval_lat(x, y)) - HW
    return 4 + (TRACK_Z - 4) * (1 - smooth(near, far, d))


def infield_ramp(x, y, i, n):
    d = (Y - HW - IN_WALL) - max(abs(x), abs(y))   # distance into the infield (ramps lie on the axes)
    return 4 + (TRACK_Z - 4) * (1 - smooth(0, 1300, d))


def tunnel_z(x, y, i, n):
    d = (x + y) / math.sqrt(2)                  # along the diagonal (local NE frame)
    portal = math.dist((HS, HS), (0, 0)) + R + HW + OUT_WALL
    return 4 + (TRACK_Z - 4) * smooth(portal + 150, PAD[0] * math.sqrt(2), d)


def build_roads():
    oval = build_oval()
    ROADS.append(oval)
    ring = [(3800, -1100), (4100, -500), (4600, 150), (5400, 700), (6500, 950), (7500, 1350), (8050, 2200),
            (8100, 3100), (7600, 3800), (7600, 4600), (8150, 5300), (8150, 6300), (7950, 7300), (7300, 7950),
            (6300, 8150), (4800, 8150), (3200, 8050), (1900, 8050), (600, 8150), (-1000, 8150), (-2600, 8050),
            (-4200, 8150), (-5800, 8150), (-7200, 7800), (-8050, 6800), (-8150, 5400), (-7500, 4500),
            (-7500, 3200), (-8150, 2300), (-8150, 800), (-7500, -100), (-7500, -1400), (-8150, -2300),
            (-8150, -3900), (-8050, -5600), (-7800, -7000), (-7000, -7900), (-5600, -8150), (-4000, -8150),
            (-2700, -8100), (-1800, -7800), (-1250, -7100), (-1000, -6100), (-950, -5100), (-850, -4500),
            (-500, -4050), (100, -3830), (300, -3800)]
    ROADS.append(spline_road("ring", ring, 384, ring_z, "ring"))
    access = [(BRIDGE_X, 10000), (BRIDGE_X, 9000), (BRIDGE_X, 8000), (BRIDGE_X, 7000), (BRIDGE_X, 6250)]
    ROADS.append(spline_road("access", access, 224, lambda x, y, i, n: 4, "access"))
    link = [(3200, 8050), (1900, 8000), (1000, 7300), (500, 6300), (250, 5200), (0, 4500), (-500, 4000),
            (-1300, 3800)]
    ROADS.append(spline_road("link", link, 384, ramp_to_oval, "link"))
    north_lane = [(4880, 5456), (4400, 5456), (3300, 5440), (2500, 5150), (1900, 4750), (1600, 4300),
                  (1300, 3950)]
    for k, team in enumerate(TEAMS):
        flat = lambda x, y, i, n: TRACK_Z
        for tag, pts in (("a", north_lane), ("b", [(p[1], p[0]) for p in north_lane])):
            ROADS.append(spline_road(f"lane_{team}_{tag}", [rot(x, y, k) for x, y in pts], 224, flat, "lane"))
        pts = [rot(x, y, k) for x, y in ((2700, 2700), (3800, 3800), (4850, 4850))]
        zf = (lambda kk: lambda x, y, i, n: tunnel_z(*rot(x, y, -kk), i, n))(k)
        ROADS.append(spline_road(f"tunnel_{team}", pts, 256, zf, "tunnel"))
        pts = [rot(x, y, k) for x, y in ((3700, 0), (3100, 0), (1700, 0))]
        ROADS.append(spline_road(f"infield_{k}", pts, 256, infield_ramp, "infield"))
    return oval


def other_road_at(x, y, z, me):
    for r in ROADS:
        if r is not me and r.inside(x, y, z):
            return r
    return None


def breakpoints(road, fine=lambda i: False):
    """Sample indices where the road's blocks start and end: every second
    sample in bends and slopes, up to 512 units on straight level road."""
    c, n = road.course, road.n
    out, i = [0], 0
    while i < n - 1:
        j = min(i + 2, n - 1)
        while j + 2 <= n - 1 and j + 2 - i <= 16 and not fine(j):
            k = j + 2
            dh = abs((road.heading(k) - road.heading(i) + math.pi) % (2 * math.pi) - math.pi)
            if dh > math.radians(0.6):
                break
            zs = [c.ztab[m] for m in range(i, k + 1)]
            bs = [c.bank(m) for m in range(i, k + 1)]
            lin = all(abs(zs[m] - (zs[0] + (zs[-1] - zs[0]) * m / (k - i))) < 1.5 for m in range(len(zs)))
            if not lin or max(bs) - min(bs) > 1e-4:
                break
            j = k
        out.append(j)
        i = j
    return out


def corners(road, a, b, l0, l1, zb, zt):
    """8 corners between samples a and b, lateral l0..l1; zb, zt: (sample, lat) -> z."""
    out = []
    for j in (a, b):
        for lat, f in ((l0, zb), (l1, zb), (l1, zt), (l0, zt)):
            x, y, _ = road.point(j, lat)
            out.append((x, y, f(j, lat)))
    return out


def deck_zone(road, i):
    """Oval samples over a tunnel: within TUNNEL of a turn apex."""
    x, y = road.course.path[i]
    if abs(x) <= HS or abs(y) <= HS:
        return False
    ang = math.atan2(abs(y) - HS, abs(x) - HS)
    return abs(ang - math.pi / 4) <= TUNNEL


def runs_by(keys):
    """[(start, end, key)] runs of equal keys over consecutive pieces."""
    out = []
    for a, b, k in keys:
        if out and out[-1][2] == k and out[-1][1] == a:
            out[-1] = (out[-1][0], b, k)
        else:
            out.append((a, b, k))
    return out


OPENINGS = []        # (road, side, a, b, cause)


def piece_ends(decks, i):
    """Whether the ends of road block i can be seen: at the first and the last
    block, and where a bridge deck (thin) meets a block down to the ground."""
    return (i == 0 or decks[i - 1] != decks[i], i == len(decks) - 1 or decks[i + 1] != decks[i])


def build_road(road):
    asphalt, conc, caulk = TEX + "asphalt", TEX + "concrete", "common/caulk"
    if road.kind == "oval":
        lo, hi = -HW - OUT_WALL, HW + IN_WALL
        bps = breakpoints(road, fine=lambda i: deck_zone(road, i) != deck_zone(road, max(0, i - 2)))
        decks = [deck_zone(road, a) and deck_zone(road, b) for a, b in zip(bps, bps[1:])]
        for i, (a, b) in enumerate(zip(bps, bps[1:])):
            top = lambda j, lat: road.z(j, lat)
            deck = decks[i]
            bot = (lambda j, lat: road.z(j, lat) - 32) if deck else (lambda j, lat: -16)
            surface(road, a, b, lo, hi, bot, top, {"top": asphalt, "bottom": conc if deck else caulk, "side": conc},
                    ends=piece_ends(decks, i))
        walls = ((-1, HW, HW + OUT_WALL, 176, 640), (1, HW, HW + IN_WALL, 96, 0))
    else:
        hw = road.hw
        bps = breakpoints(road, fine=lambda i: on_bridge(road, i) != on_bridge(road, max(0, i - 2)))
        decks = [on_bridge(road, a) and on_bridge(road, b) for a, b in zip(bps, bps[1:])]
        for i, (a, b) in enumerate(zip(bps, bps[1:])):
            deck = decks[i]
            bot = (lambda j, lat: road.z(j, lat) - 32) if deck else (lambda j, lat: -16)
            surface(road, a, b, -hw - SIDE_WALL, hw + SIDE_WALL, bot,
                    lambda j, lat: road.z(j, lat), {"top": asphalt, "bottom": conc if deck else caulk, "side": conc},
                    ends=piece_ends(decks, i))
        walls = ((-1, hw, hw + SIDE_WALL, 128, 0), (1, hw, hw + SIDE_WALL, 128, 0))
    # walls, open where another road's surface reaches them
    pieces = []
    for a, b in zip(bps, bps[1:]):
        m = a
        while m < b:
            pieces.append((m, min(m + 2, b)))
            m += 2
    for side, w0, w1, height, clip in walls:
        mid = side * (w0 + w1) / 2
        keyed = []
        for a, b in pieces:
            # a wall piece goes where any part of it would stand on another road
            cause = None
            for j in (a, (a + b) // 2, b):
                for lat in (side * w0, mid, side * w1):
                    x, y, _ = road.point(j, lat)
                    cause = cause or other_road_at(x, y, road.z(j, side * w0), road)
            keyed.append((a, b, cause.name if cause else None))
        for a, b, cause in runs_by(keyed):
            if cause:
                OPENINGS.append((road, side, a, b, cause))
                continue
            # split the run at the road's breakpoints so the blocks stay flat
            cuts = [a] + [p for p in bps if a < p < b] + [b]
            for c0, c1 in zip(cuts, cuts[1:]):
                l0, l1 = sorted((side * w0, side * w1))
                edge = side * w0
                zt = (lambda h: lambda j, lat: road.z(j, edge) + h)(height)
                zb = lambda j, lat: road.z(j, edge) - 8
                if road.kind in GUARDRAIL_ROADS:
                    # guardrail: the wall stays as an invisible solid (nobody flies over
                    # the crest), in front of it a W-beam rail on the road edge
                    solid(hexa_planes(corners(road, c0, c1, l0, l1, zb, zt), TEX + "invisible"))
                    g0, g1 = sorted((side * (w0 + 2), side * (w0 + 8)))
                    if not PROXY:
                        DETAIL.block(corners(road, c0, c1, g0, g1, lambda j, lat: road.z(j, edge) + 12,
                                             lambda j, lat: road.z(j, edge) + 32), TEX + "armco", 40, 20)
                elif road.kind == "oval":
                    # light concrete panels on the track side, a red band along the wall
                    face = 3 if side < 0 else 5
                    solid(hexa_planes(corners(road, c0, c1, l0, l1, zb, zt), {"default": conc, face: TEX + "wall"}),
                          scale=1)
                    b0, b1 = sorted((side * (w0 - 1.5), side * w0))
                    zb0, zb1 = (110, 134) if side < 0 else (56, 72)
                    if not PROXY:
                        solid(hexa_planes(corners(road, c0, c1, b0, b1, lambda j, lat: road.z(j, edge) + zb0,
                                                  lambda j, lat: road.z(j, edge) + zb1),
                                          {"default": DECAL_SIDE, face: TEX + "wallband"}),
                              collide=False)
                else:
                    solid(hexa_planes(corners(road, c0, c1, l0, l1, zb, zt), conc))
                if clip:
                    zc = (lambda h: lambda j, lat: road.z(j, edge) + h)(clip)
                    solid(hexa_planes(corners(road, c0, c1, l0, l1, zt, zc), "common/clip"), collide=True)
                    # catch fence on the wall, inside the clip (no collision of its own)
                    f0, f1 = sorted((side * (w0 + 22), side * (w0 + 24)))
                    zf = (lambda j, lat: road.z(j, edge) + clip - 40)
                    solid(hexa_planes(corners(road, c0, c1, f0, f1, zt, zf), TEX + "fence"), collide=False,
                          scale=0.125)
                    # top rail
                    r0, r1 = sorted((side * (w0 + 20), side * (w0 + 26)))
                    if not PROXY:
                        DETAIL.block(corners(road, c0, c1, r0, r1, lambda j, lat: zf(j, lat) - 6, zf),
                                     TEX + "fencesteel", 128, 128)
            if road.kind in GUARDRAIL_ROADS and not PROXY:
                # guardrail posts behind the rail, about every 128 units and at both ends
                for j in list(range(a, b, 4)) + [b]:
                    x, y, _ = road.point(j, side * (w0 + 12))
                    t = road.course.tan[j]
                    z0 = road.z(j, side * w0)
                    DETAIL.post(x, y, t, 3, 4, z0 - 4, z0 + 30, TEX + "armcopost", 64)
            if clip and not PROXY:
                # fence posts: every 8 samples (about 256 units) and at both ends of the run
                posts = list(range(a, b, 8)) + [b]
                for j in posts:
                    x, y, _ = road.point(j, side * (w0 + 23))
                    t = road.course.tan[j]
                    zp0, zp1 = road.z(j, side * w0) + height, road.z(j, side * w0) + clip - 34
                    DETAIL.post(x, y, t, 5, 5, zp0, zp1, TEX + "fencesteel", 128)


# ---------------------------------------------------------------- the rest of the site

def ground():
    box((-HALF + 64, -HALF + 64, -64), (HALF - 64, HALF - 64, 0), TEX + "grass", faces={"bot": "common/caulk"},
        scale=1)
    # infield: stadium lawn, concrete paths from the hall gates to the ramps
    e = Y - HW - IN_WALL
    box((-e, -e, 0), (e, e, 0.5), DECAL_SIDE, faces={"top": TEX + "lawn"}, collide=False, scale=1)
    for k in range(4):
        rbox(k, (896, -256), (1960, 256), -8, 2, TEX + "concrete")


def hall():
    """The crane hall from the old blockout, larger: 1792 square, gates on the axes."""
    wall, roof = TEX + "hallmetal", TEX + "roof"
    h, top, gate, gate_h = 896, 640, 288, 352
    for k in range(4):
        # wall along local +x side (x = h), with a gate at y = 0
        rbox(k, (h - 32, -h), (h, -gate), 0, top, wall)
        rbox(k, (h - 32, gate), (h, h), 0, top, wall)
        rbox(k, (h - 32, -gate), (h, gate), gate_h, top, wall)
        # crane pillars on concrete feet
        rbox(k, (520, 520), (600, 600), 0, 40, TEX + "concrete")
        rbox(k, (536, 536), (584, 584), 40, 480, TEX + "steel")
    box((-h, -h, top), (h, h, top + 32), roof)
    box((-h, -h, -8), (h, h, 2), TEX + "concrete")          # concrete floor (no lawn inside)
    # crane rails and the bridge with its trolley and container
    for sx in (-1, 1):
        box((sx * 584 - 48 if sx > 0 else -584, -600, 480), (584 if sx > 0 else -536, 600, 512), TEX + "steel")
    box((-584, 80, 512), (584, 176, 560), TEX + "crane")
    box((-80, 64, 440), (80, 192, 512), TEX + "steel")
    box((-128, 64, 300), (128, 192, 380), TEX + "container")
    # cover: container stacks in two corners (rotationally placed)
    for k in range(4):
        rbox(k, (-560, 300), (-300, 420), 0, 128, TEX + "container")
        rbox(k, (300, -760), (560, -640), 0, 128, TEX + "container")


def base(k, team):
    paint = TEX + team
    x0, x1 = PAD
    rbox(k, (x0, x0), (x1, x1), -16, TRACK_Z, TEX + "concrete", faces={"top": TEX + "asphalt"})
    # perimeter walls, open at the pit lanes and the tunnel ramp
    for edge in range(4):
        for m in range(int((x1 - x0) / 64)):
            u0, u1 = x0 + m * 64, x0 + (m + 1) * 64
            if edge == 0:
                lo, hi = (u0, x0), (u1, x0 + 32)
            elif edge == 1:
                lo, hi = (u0, x1 - 32), (u1, x1)
            elif edge == 2:
                lo, hi = (x0, u0), (x0 + 32, u1)
            else:
                lo, hi = (x1 - 32, u0), (x1, u1)
            cx, cy = rot((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, k)
            if any(r.kind in ("lane", "tunnel") and r.inside(cx, cy, TRACK_Z, margin=-40) for r in ROADS):
                continue
            rbox(k, lo, hi, TRACK_Z, TRACK_Z + 128, paint, faces={"top": TEX + "concrete"})
    # L-shaped team hall in the outer corner, canopy over the flag
    # pit building: garages facing the yard, the team colour as a band, a canopy over the doors
    rbox(k, (5500, 6720), (x1, x1), TRACK_Z, TRACK_Z + 384, TEX + "hallwall",
         faces=rfaces(k, {"top": TEX + "roof", "-y": TEX + "garage"}))
    rbox(k, (6720, 5500), (x1, 6720), TRACK_Z, TRACK_Z + 384, TEX + "hallwall",
         faces=rfaces(k, {"top": TEX + "roof", "-x": TEX + "garage"}))
    rbox(k, (5500, 6712), (x1, 6720), TRACK_Z + 288, TRACK_Z + 328, paint, collide=False)
    rbox(k, (6712, 5500), (6720, 6712), TRACK_Z + 288, TRACK_Z + 328, paint, collide=False)
    rbox(k, (5500, 6560), (x1, 6712), TRACK_Z + 336, TRACK_Z + 352, TEX + "steel")
    rbox(k, (6560, 5500), (6712, 6560), TRACK_Z + 336, TRACK_Z + 352, TEX + "steel")
    rbox(k, (FLAG - 200, FLAG - 200), (FLAG + 200, FLAG + 200), TRACK_Z + 300, TRACK_Z + 320, paint)
    for px, py in ((FLAG - 190, FLAG - 190), (FLAG - 190, FLAG + 170), (FLAG + 170, FLAG - 190)):
        rbox(k, (px, py), (px + 20, py + 20), TRACK_Z, TRACK_Z + 300, TEX + "steel")
    rbox(k, (FLAG - 160, FLAG - 160), (FLAG + 160, FLAG + 160), TRACK_Z, TRACK_Z + 2, paint, collide=False)
    # cover on the yard
    rbox(k, (5300, 6000), (5560, 6120), TRACK_Z, TRACK_Z + 128, TEX + "container")
    rbox(k, (6000, 5300), (6120, 5560), TRACK_Z, TRACK_Z + 128, TEX + "container")
    # team paint on the pad edge facing the track
    rbox(k, (x0 - 4, x0 + 600), (x0, x1 - 600), 64, TRACK_Z - 16, paint, collide=False)
    rbox(k, (x0 + 600, x0 - 4), (x1 - 600, x0), 64, TRACK_Z - 16, paint, collide=False)

    def ent(cls, x, y, z=TRACK_Z + 24, **keys):
        rx, ry = rot(x, y, k)
        return entity(cls, rx, ry, z, **keys)

    ang = (225 + 90 * k) % 360
    ent(f"team_CTF_{team}flag", FLAG, FLAG)
    for u in (-140, 140):
        ent(f"team_CTF_{team}player", FLAG - 380 + u, FLAG - 380 - u, TRACK_Z + 48, angle=ang)
    for x, y in ((5200, 5900), (5900, 5200), (5500, 5500), (5150, 5150)):
        ent(f"team_CTF_{team}spawn", x, y, TRACK_Z + 48, angle=ang)
    ent("info_player_deathmatch", 5350, 5650, TRACK_Z + 48, angle=ang)
    for cls, x, y in (("weapon_rocketlauncher", 5700, 6350), ("ammo_rockets", 6350, 5700),
                      ("item_health_large", 5900, 6500), ("item_fuelcan", 6500, 5900),
                      ("rally_item_turbo", 5050, 5050), ("weapon_grenadelauncher", 6500, 6500),
                      ("ammo_grenades", 6600, 6400)):
        ent(cls, x, y, gametype="ctf4")
    # in the tunnel under the turn: shotgun and shells
    for cls, d in (("weapon_shotgun", 4500), ("ammo_shells", 4900)):
        x, y = d / math.sqrt(2) + 70, d / math.sqrt(2) - 70
        ent(cls, x, y, 28, gametype="ctf4")


def ctf_items():
    entity("item_quad", 0, 0, 28, gametype="ctf4")
    for k in range(4):
        def ent(cls, x, y, z=28):
            rx, ry = rot(x, y, k)
            entity(cls, rx, ry, z, gametype="ctf4")
        ent("weapon_railgun", 0, 560)
        ent("ammo_slugs", 120, 640)
        ent("item_armor_yellow", 640, 120)
        ent("item_health", 1500, 300)
        ent("weapon_plasmagun", 1500, -300)
        ent("ammo_cells", 1500, -420)
        # NOS on the middle of every straight, beside the line
        ent("rally_item_turbo", Y + 200, 0, TRACK_Z + 24)


# ---------------------------------------------------------------- barriers

def barrier_across(road, i, keys, lat0=None, lat1=None):
    """func_static wall across a road at sample i."""
    lat0 = -road.hw - (OUT_WALL if road.kind == "oval" else SIDE_WALL) if lat0 is None else lat0
    lat1 = road.hw + (IN_WALL if road.kind == "oval" else SIDE_WALL) if lat1 is None else lat1
    c = road.course
    (px, py), t, nrm = c.path[i], c.tan[i], c.nor[i]
    pts = []
    for along in (-24, 24):
        for lat, up in ((lat0, False), (lat1, False), (lat1, True), (lat0, True)):
            z = road.z(i, lat)
            pts.append((px + t[0] * along + nrm[0] * lat, py + t[1] * along + nrm[1] * lat,
                        z + 256 if up else z - 16))
    brush_entity({"classname": "func_static", **keys}, hexa_planes(pts, TEX + "barrier"))


def barrier_along(road, side, a, b, keys):
    """func_static wall in a wall opening (the wall line from sample a to b)."""
    w0, w1 = (HW, HW + OUT_WALL) if (road.kind == "oval" and side < 0) else \
        ((HW, HW + IN_WALL) if road.kind == "oval" else (road.hw, road.hw + SIDE_WALL))
    l0, l1 = sorted((side * w0, side * w1))
    edge = side * w0
    pts = corners(road, a, b, l0, l1, lambda j, lat: road.z(j, edge) - 16, lambda j, lat: road.z(j, edge) + 256)
    brush_entity({"classname": "func_static", **keys}, hexa_planes(pts, TEX + "barrier"))


def nearest_sample(road, x, y):
    return road.course.nearest(x, y, 3000)[1]


def barriers(oval):
    count = {"ctf4": 0, "racing": 0}
    for road, side, a, b, cause in OPENINGS:
        # split long openings into pieces of up to 8 samples (flat enough for one brush)
        pieces = [(m, min(m + 8, b)) for m in range(a, b, 8)]
        if road.kind == "oval":
            kind = cause.split("_")[0]
            if side < 0 and cause in ("ring", "link"):
                # which mouth: the exit (start of the ring), the long merge (its end), the link
                x, y = road.course.path[(a + b) // 2]
                if cause == "link":
                    length = "02"
                elif y < 0 and abs(x) < HS:
                    length = "01"           # long merge on the south straight
                else:
                    length = "0"            # exit on the east straight
                for p0, p1 in pieces:
                    barrier_along(road, side, p0, p1, {"gametype": "ctf4"})
                    barrier_along(road, side, p0, p1, {"gametype": RACING, "onlyTrackLength": length})
                count["ctf4"] += 1
                count["racing"] += 1
            elif kind in ("lane", "infield"):
                for p0, p1 in pieces:
                    barrier_along(road, side, p0, p1, {"gametype": RACING})
                count["racing"] += 1
        elif road.name == "ring" and cause == "link":
            for p0, p1 in pieces:
                barrier_along(road, side, p0, p1, {"gametype": RACING, "onlyTrackLength": "2"})
    # across the oval: what medium and long do not drive
    barrier_across(oval, nearest_sample(oval, Y, 700), {"gametype": RACING, "onlyTrackLength": "12"})
    barrier_across(oval, nearest_sample(oval, 400, Y), {"gametype": RACING, "onlyTrackLength": "1"})
    barrier_across(oval, nearest_sample(oval, -1150, -Y), {"gametype": RACING, "onlyTrackLength": "2"})
    # across the ring after the link has left it: medium turns off here
    ring = road_by("ring")
    barrier_across(ring, nearest_sample(ring, 600, 8150), {"gametype": RACING, "onlyTrackLength": "1"})
    REPORT["barrier_brushes"] = len(BRUSH_ENTITIES)


def road_by(name):
    return next(r for r in ROADS if r.name == name)


# ---------------------------------------------------------------- race

SF = (900, -Y)


class Route:
    """One track length: a list of (road, sample) along the driving line."""

    def __init__(self, length, legs):
        self.length = length
        self.pts = []
        for road, i0, i1 in legs:
            step = 1 if i1 >= i0 else -1
            for i in range(i0, i1, step):
                self.pts.append((road, i))
        self.s = [0.0]
        for (r0, i0), (r1, i1) in zip(self.pts, self.pts[1:]):
            self.s.append(self.s[-1] + math.dist(r0.course.path[i0], r1.course.path[i1]))
        last = self.pts[-1][0].course.path[self.pts[-1][1]]
        first = self.pts[0][0].course.path[self.pts[0][1]]
        self.total = self.s[-1] + math.dist(last, first)

    def xy(self, k):
        r, i = self.pts[k]
        return r.course.path[i]


def oval_index(oval, x, y):
    return nearest_sample(oval, x, y)


def build_routes(oval):
    n = oval.n - 1                                  # sample n == sample 0
    i_sf = oval_index(oval, *SF)
    ring, link = road_by("ring"), road_by("link")
    i_exit = oval_index(oval, *ring.course.path[0])
    i_merge = oval_index(oval, *ring.course.path[-1])
    i_link = oval_index(oval, *link.course.path[-1])
    j_split = nearest_sample(ring, *link.course.path[0])
    short = Route(0, [(oval, i_sf, n), (oval, 0, i_sf)])
    medium = Route(1, [(oval, i_sf, i_exit), (ring, 0, j_split), (link, 0, link.n - 1),
                       (oval, i_link, n), (oval, 0, i_sf)])
    long_ = Route(2, [(oval, i_sf, i_exit), (ring, 0, ring.n - 1), (oval, i_merge, i_sf)])
    return [short, medium, long_]


def curvature(route):
    """Signed heading change per unit along the route (smoothed over 64 units)."""
    hd = []
    for k in range(len(route.pts)):
        a, b = route.xy(max(0, k - 2)), route.xy(min(len(route.pts) - 1, k + 2))
        hd.append(math.atan2(b[1] - a[1], b[0] - a[0]))
    out = []
    for k in range(len(hd)):
        a, b = hd[max(0, k - 1)], hd[min(len(hd) - 1, k + 1)]
        db = (b - a + math.pi) % (2 * math.pi) - math.pi
        ds = max(1.0, route.s[min(len(hd) - 1, k + 1)] - route.s[max(0, k - 1)])
        out.append(db / ds)
    return out


def bends(route):
    """[(start k, end k, turned degrees)] of every bend (radius under 4500)."""
    kap = curvature(route)
    out, cur = [], None
    for k, v in enumerate(kap):
        on = abs(v) > 1 / 4500
        sign = 1 if v > 0 else -1
        if on and cur and cur[2] == sign and k - cur[1] <= 4:
            cur[1] = k
        elif on:
            if cur:
                out.append(cur)
            cur = [k, k, sign]
        elif cur and k - cur[1] > 4:
            out.append(cur)
            cur = None
    if cur:
        out.append(cur)
    res = []
    for a, b, sign in out:
        turned = abs(sum(kap[m] * (route.s[min(m + 1, len(kap) - 1)] - route.s[m]) for m in range(a, b + 1)))
        if math.degrees(turned) >= 20:
            res.append((a, b, math.degrees(turned)))
    return res


def trigger_clear(route, k):
    """A checkpoint trigger at route point k must only cross its own road."""
    road, i = route.pts[k]
    reach = road.hw + 40
    c = road.course
    (px, py), t, nrm = c.path[i], c.tan[i], c.nor[i]
    z = road.z(i)
    for lat in range(-int(reach), int(reach) + 1, 64):
        x, y = px + nrm[0] * lat, py + nrm[1] * lat
        if road.inside(x, y, road.z(i, lat), margin=-60):
            continue                    # another road lying on our own surface (a mouth) is fine
        for r in ROADS:
            if r is not road and r.inside(x, y, road.z(i, lat), margin=-60):
                return False
    # nothing at another height within the trigger's 450 units (bridges, tunnels)
    for lat in range(-int(reach), int(reach) + 1, 64):
        x, y = px + nrm[0] * lat, py + nrm[1] * lat
        for r in ROADS:
            if r is road or r.kind != "tunnel":
                continue
            if r.inside(x, y, z - 200, margin=-60) or r.inside(x, y, z - 100, margin=-60):
                return False
    return True


ANCHORS = [(Y, -1450)]        # forced checkpoints (shared by all lengths)


def plan_checkpoints(route):
    """One checkpoint ~350 units before every bend, more on long straights;
    at least 850 apart, never where the trigger would reach another road."""
    S = route.s
    wants = [S[a] - 350 for a, b, _deg in bends(route)]
    for ax, ay in ANCHORS:
        k = min(range(len(S)), key=lambda m: math.dist(route.xy(m), (ax, ay)))
        if math.dist(route.xy(k), (ax, ay)) < 64:
            # the anchor stands in for a bend checkpoint close to it
            wants = [w for w in wants if abs(w - S[k]) > 400] + [S[k]]
    out = []
    last = 0.0                                       # the start/finish line
    for want in sorted(wants) + [route.total]:
        if want < last + 850:
            continue
        gap = want - last
        parts = math.ceil(gap / 2600)
        for p in range(1, parts):
            out.append(last + gap * p / parts)
        if want < route.total:
            out.append(want)
        last = want
    # to route indices, shifted back off junctions
    ks = []
    for s in out:
        k = min(range(len(S)), key=lambda m: abs(S[m] - s))
        tries = 0
        while not trigger_clear(route, k) and tries < 40:
            k -= 4
            tries += 1
        if ks and S[k] - S[ks[-1]] < 850:
            continue
        if S[k] < 850 or route.total - S[k] < 600:
            continue
        ks.append(k)
    return ks


def trigger(road, i, keys, target):
    c = road.course
    (px, py), t, nrm = c.path[i], c.tan[i], c.nor[i]
    if road.kind == "oval":
        l0, l1 = -HW - OUT_WALL, HW + IN_WALL
    else:
        l0, l1 = -road.hw - SIDE_WALL, road.hw + SIDE_WALL
    tex = "common/checkpoint" if keys["classname"] == "rally_checkpoint" else "common/startfinish"
    pts = []
    for along in (-24, 24):
        for lat, up in ((l0, False), (l1, False), (l1, True), (l0, True)):
            z = road.z(i, lat)
            pts.append((px + t[0] * along + nrm[0] * lat, py + t[1] * along + nrm[1] * lat, z + 360 if up else z - 90))
    keys = dict(keys)
    keys["target"] = target
    keys["gametype"] = RACING
    brush_entity(keys, hexa_planes(pts, tex))
    x, y, z = road.point(i)
    entity("info_notnull", x, y, z + 40, targetname=target, angle=f"{math.degrees(road.heading(i)):.0f}")


def bpd_lines(route, ks):
    """Draft bot route: one cubic per checkpoint segment, handles fitted to the road."""
    P = [route.pts[k][0].point(route.pts[k][1]) for k in ks]
    T = [route.pts[k][0].course.tan[route.pts[k][1]] for k in ks]
    m = len(ks)

    def poly(a):
        k0, k1 = ks[a], ks[(a + 1) % m]
        idx = list(range(k0, k1 + 1)) if k1 > k0 else list(range(k0, len(route.pts))) + list(range(0, k1 + 1))
        return [route.xy(k) for k in idx[::2]]

    polys = [poly(a) for a in range(m)]

    def err(a, la, lb):
        b = (a + 1) % m
        p0, p3 = P[a][:2], P[b][:2]
        c1 = (p0[0] + T[a][0] * la, p0[1] + T[a][1] * la)
        c2 = (p3[0] - T[b][0] * lb, p3[1] - T[b][1] * lb)
        line = polys[a]
        worst = 0.0
        curve = []
        for q in range(25):
            t = q / 24
            u = 1 - t
            curve.append((u ** 3 * p0[0] + 3 * t * u * u * c1[0] + 3 * t * t * u * c2[0] + t ** 3 * p3[0],
                          u ** 3 * p0[1] + 3 * t * u * u * c1[1] + 3 * t * t * u * c2[1] + t ** 3 * p3[1]))
        for p in curve:
            worst = max(worst, min(math.dist(p, q) for q in line))
        for q in line[::3]:
            worst = max(worst, min(math.dist(p, q) for p in curve))
        return worst

    chord = [math.dist(P[a][:2], P[(a + 1) % m][:2]) for a in range(m)]
    L = [0.35 * min(chord[a], chord[a - 1]) for a in range(m)]
    for _ in range(3):
        for a in range(m):
            best = None
            for f in (0.12, 0.2, 0.28, 0.36, 0.45, 0.55, 0.65):
                cand = f * min(chord[a], chord[a - 1])
                e = max(err(a, cand, L[(a + 1) % m]), err((a - 1) % m, L[a - 1], cand))
                if best is None or e < best[0]:
                    best = (e, cand)
            L[a] = best[1]
    errors = [err(a, L[a], L[(a + 1) % m]) for a in range(m)]

    # Height handles: the race intro camera and the bots follow the curve in 3D,
    # so it has to stay on the road through the banking and the ramps. For
    # every sample of the fitted curve the height of the nearest road point is
    # the target; the handle heights are fitted point by point (coordinate
    # descent on the worst error of both neighbouring segments).
    def zpoly(a):
        k0, k1 = ks[a], ks[(a + 1) % m]
        idx = list(range(k0, k1 + 1)) if k1 > k0 else list(range(k0, len(route.pts))) + list(range(0, k1 + 1))
        return [(route.xy(k), route.pts[k][0].point(route.pts[k][1])[2]) for k in idx]

    targets = []
    for a in range(m):
        b = (a + 1) % m
        p0, p3 = P[a][:2], P[b][:2]
        c1 = (p0[0] + T[a][0] * L[a], p0[1] + T[a][1] * L[a])
        c2 = (p3[0] - T[b][0] * L[b], p3[1] - T[b][1] * L[b])
        zp = zpoly(a)
        row = []
        for q in range(1, 32):
            t = q / 32
            u = 1 - t
            x = u ** 3 * p0[0] + 3 * t * u * u * c1[0] + 3 * t * t * u * c2[0] + t ** 3 * p3[0]
            y = u ** 3 * p0[1] + 3 * t * u * u * c1[1] + 3 * t * t * u * c2[1] + t ** 3 * p3[1]
            row.append((t, min(zp, key=lambda e: math.dist(e[0], (x, y)))[1]))
        targets.append(row)

    def zerr(a, ha, hb):
        b = (a + 1) % m
        z0, z3 = P[a][2], P[b][2]
        return max(abs(((1 - t) ** 3 * z0 + 3 * t * (1 - t) ** 2 * (z0 + ha) + 3 * t * t * (1 - t) * (z3 - hb)
                        + t ** 3 * z3) - zt) for t, zt in targets[a])

    H = [0.0] * m
    for _ in range(6):
        for a in range(m):
            cands = [H[a] + d for d in range(-160, 161, 4)]
            H[a] = min(cands, key=lambda h: max(zerr(a, h, H[(a + 1) % m]), zerr((a - 1) % m, H[a - 1], h)))
    zworst = max(zerr(a, H[a], H[(a + 1) % m]) for a in range(m))
    lines = [f"{a + 1} : {P[a][0]:.3f} {P[a][1]:.3f} {P[a][2] + 40:.3f} : "
             f"{T[a][0] * L[a]:.3f} {T[a][1] * L[a]:.3f} {H[a]:.3f}" for a in range(m)]
    return lines, max(errors), zworst


def race(oval):
    routes = build_routes(oval)
    i_sf = oval_index(oval, *SF)
    trigger(oval, i_sf, {"classname": "rally_startfinish", "laps": "3"}, "sf")
    plans = {}
    for route in routes:
        ks = plan_checkpoints(route)
        plans[route.length] = [(route.pts[k], k) for k in ks]
        route.ks = ks
    # one entity per (place, number); shared by the lengths that agree
    placed = {}
    for route in routes:
        for num_, ((road, i), k) in enumerate(plans[route.length], 1):
            placed.setdefault((road.name, i, num_), []).append(route.length)
    rows = []
    for (rname, i, num_), lens in placed.items():
        road = road_by(rname)
        keys = {"classname": "rally_checkpoint", "number": str(num_), "spawnflags": "4"}
        if len(lens) < 3:
            keys["onlyTrackLength"] = "".join(str(v) for v in sorted(lens))
        trigger(road, i, keys, f"cp{''.join(map(str, sorted(lens)))}_{num_}")
        x, y = road.course.path[i]
        rows.append({"number": num_, "lengths": sorted(lens), "road": rname, "x": round(x), "y": round(y)})
    REPORT["checkpoints"] = sorted(rows, key=lambda r: (r["lengths"][0], r["number"]))
    # start grid: 8 numbered places behind the line, two abreast, staggered
    for row in range(4):
        for col, lat in enumerate((110, -110)):
            num_ = row * 2 + col + 1
            j = (i_sf - round((200 + row * 200 + col * 100) / oval.course.sample)) % (oval.n - 1)
            x, y, z = oval.point(j, lat)
            entity("info_player_start", x, y, z + 48, angle="0", number=num_, gametype=RACING)
    # chequered line on the asphalt
    c = oval.course
    (px, py) = c.path[i_sf]
    box((px - 24, py - HW, TRACK_Z), (px + 24, py + HW, TRACK_Z + 1), TEX + "checker", collide=False)
    # bot routes (drafts, to be refined in the RallyRoute editor)
    REPORT["laps"] = {}
    for route in routes:
        lines, worst, zworst = bpd_lines(route, route.ks)
        (ROOT / "baseq3r" / "maps" / f"{NAME}_tl{route.length}.bpd").write_text("\n".join(lines) + "\n",
                                                                                    encoding="ascii")
        REPORT["laps"][("short", "medium", "long")[route.length]] = {
            "length_units": round(route.total), "checkpoints": len(route.ks), "bpd_max_error": round(worst),
            "bpd_max_height_error": round(zworst)}
    return routes


def race_items(routes):
    """Pickups along the racing lines (Racing DM weapons, NOS/fuel/health for all races)."""
    plan = [  # (route length, fraction of its lap, lateral, class, racing dm only)
        (0, 0.15, 0, "rally_item_turbo", False), (0, 0.27, -160, "weapon_rocketlauncher", True),
        (0, 0.27, 160, "ammo_rockets", True), (0, 0.52, 0, "item_health", False),
        (0, 0.58, -150, "weapon_shotgun", True), (0, 0.58, 150, "ammo_shells", True),
        (0, 0.78, 0, "rally_weapon_mine", True), (0, 0.84, 0, "rally_item_turbo", False),
        (2, 0.22, -110, "weapon_plasmagun", True), (2, 0.22, 110, "ammo_cells", True),
        (2, 0.30, 0, "rally_weapon_oil", True), (2, 0.36, 0, "rally_item_turbo", False),
        (2, 0.43, 0, "item_armor_yellow", False), (2, 0.52, -110, "weapon_grenadelauncher", True),
        (2, 0.52, 110, "ammo_grenades", True), (2, 0.60, 0, "item_fuelcan", False),
        (2, 0.66, -110, "weapon_flamethrower", True), (2, 0.66, 110, "ammo_flame", True),
        (2, 0.74, 0, "rally_weapon_smoke", True), (2, 0.80, 0, "item_health_large", False),
        (2, 0.86, 0, "rally_item_turbo", False), (1, 0.45, 0, "rally_weapon_bio", True),
        (1, 0.50, -110, "item_armor_green", False), (1, 0.50, 110, "item_health", False),
    ]
    count = 0
    for length, f, lat, cls, dm in plan:
        route = routes[length]
        target = f * route.total
        k = min(range(len(route.s)), key=lambda m: abs(route.s[m] - target))
        road, i = route.pts[k]
        x, y, z = road.point(i, lat)
        entity(cls, x, y, z + 24, gametype=RACING_DM if dm else RACING)
        count += 1
    REPORT["race_pickups"] = count


LANTERNS = "models/mapobjects/q3r_lanterns/"
MAST_R = R + HW + OUT_WALL + 320        # oval masts: distance from the turn centre
# (angle in the turn, aim: "straight" = down the next straight, "turn" = the
# racing line at that angle, light value, cone radius at the target)
OVAL_MASTS = ((8, "straight", 60000, 1400), (30, "turn", 40000, 900),
              (60, "turn", 40000, 900), (82, "straight", 60000, 1400))
LIGHT_SCALE = 1.0                        # all lamp values, for tuning in one place
SHADOW_RANGE_K = 1.6                     # mast shadow range: this times the distance to the target ...
SHADOW_RANGE_MIN = 3000                  # ... but at least this
_spots = [0]


def floodmast(x, y, z0, aim, scale, light, radius, team=None, shaft=False, color="1 0.97 0.9"):
    """A floodlight mast (misc_model) aimed at `aim` with a spotlight at its heads."""
    yaw = math.atan2(aim[1] - y, aim[0] - x)
    model = LANTERNS + ("floodmast_" + team if team else "floodmast") + ".md3"
    entity("misc_model", x, y, z0, model=model, modelscale=f"{scale:g}", angle=f"{math.degrees(yaw):.0f}")
    _spots[0] += 1
    name = f"flood{_spots[0]}"
    entity("info_null", aim[0], aim[1], aim[2], targetname=name)
    hx, hy = x + math.cos(yaw) * 80 * scale, y + math.sin(yaw) * 80 * scale
    hz = z0 + 455 * scale
    # lamp shadows (OpenGL2) only up to a bit beyond the target: the light
    # value alone would give the shadow view a range of about 17,600 units,
    # the whole map in every depth map of a mast
    reach = math.dist((hx, hy, hz), aim)
    shadow_range = round(max(SHADOW_RANGE_MIN, SHADOW_RANGE_K * reach), -2)
    REPORT.setdefault("mast_shadow_ranges", []).append(int(shadow_range))
    entity("light", hx, hy, hz, light=f"{light * LIGHT_SCALE:.0f}", target=name,
           radius=str(radius), _color=color, _q3r_shadowrange=f"{shadow_range:.0f}")
    if shaft:
        h = 14 * scale
        box((x - h, y - h, z0), (x + h, y + h, z0 + 470 * scale), TEX + "invisible")


def lamp_spot(road, i, side):
    """Where a street lamp beside sample i stands: (lat, base z), or None if
    another road is there (junctions). Raised road (pit lanes, ramps, the
    bridge): on the road block behind the guardrail, at road height (the
    wall there is invisible since the guardrails); on the ground: behind
    the wall on the grass."""
    if road.kind == "lane" or road.z(i) > 40:
        lat = side * (road.hw + 20)
        z0 = road.z(i, lat)
    else:
        lat, z0 = side * (road.hw + SIDE_WALL + 70), -8
    for f in (1.0, 1.25):                            # the foot and a little beyond
        x, y, _ = road.point(i, lat * f)
        if any(o is not road and o.inside(x, y, z, margin=-80) for o in ROADS for z in (z0, road.z(i))):
            return None
    return lat, z0


def streetlamp(road, i, side):
    """Sodium street lamp beside the road on one side, the arm over the road.
    Near a junction it moves along the road to the next free spot."""
    for di in (0, 4, -4, 8, -8, 12, -12):
        j = i + di
        if 0 <= j < road.n and (spot := lamp_spot(road, j, side)):
            break
    else:
        REPORT.setdefault("lamps_skipped", []).append(f"{road.name}:{i}")
        return
    i, (lat, z0) = j, spot
    x, y, z = road.point(i, lat)
    nrm = road.course.nor[i]
    ax, ay = -side * nrm[0], -side * nrm[1]          # towards the road
    entity("misc_model", x, y, z0, model=LANTERNS + "streetlamp.md3",
           angle=f"{math.degrees(math.atan2(ay, ax)):.0f}")
    entity("light", x + ax * 88, y + ay * 88, z0 + 290, light=f"{1300 * LIGHT_SCALE:.0f}", _color="1 0.72 0.38")


def lights_and_misc(oval):
    """Floodlight masts round the oval and at the bases, street lamps on the
    outer ring, lamps in the tunnels and the hall; observer spots."""
    for k in range(4):
        cx, cy = rot(HS, HS, k)
        base_ang = math.radians(90 * k)
        for deg, kind, light, radius in OVAL_MASTS:
            a = base_ang + math.radians(deg)
            x, y = cx + MAST_R * math.cos(a), cy + MAST_R * math.sin(a)
            if kind == "turn":
                ax, ay = cx + R * math.cos(a), cy + R * math.sin(a)
                lat = 0.0
            else:
                # down the straight that the turn opens onto at this end
                if deg < 45:
                    ax, ay = rot(Y, HS - 2200, k)
                else:
                    ax, ay = rot(HS - 2200, Y, k)
                lat = 0.0
            floodmast(x, y, 0, (ax, ay, oval_z(ax, ay, lat)), 2.0, light, radius)
    for k, team in enumerate(TEAMS):
        fx, fy = rot(FLAG, FLAG, k)
        for lx, ly in ((4950, 6850), (6850, 4950)):
            x, y = rot(lx, ly, k)
            floodmast(x, y, TRACK_Z, (fx, fy, TRACK_Z), 1.4, 60000, 1300, team=team, shaft=True,
                      color={"red": "1 0.8 0.75", "blue": "0.8 0.88 1", "green": "0.82 1 0.84",
                             "yellow": "1 0.95 0.75"}[team])
    for r in ROADS:
        if r.kind in ("ring", "link"):
            side = 1
            for m in range(20, r.n - 20, 30):          # about every 960 units, sides alternating
                x, y = r.course.path[m]
                if abs(oval_lat(x, y)) < HW + 900:
                    continue                            # not over the ramps by the oval
                streetlamp(r, m, side)
                side = -side
        if r.kind == "tunnel":
            for m in range(0, r.n, 12):
                x, y, z = r.point(m)
                entity("light", x, y, z + 150, light="900", _color="1 0.9 0.7")
    for x, y in ((500, 500), (-500, 500), (-500, -500), (500, -500)):
        entity("light", x, y, 560, light="2600", _color="1 0.95 0.85")
    # infield: a mast by each hall corner, aimed at the ramp coming down to its right
    for k in range(4):
        x, y = rot(1500, 1500, k)
        ax, ay = rot(2100, 0, k)
        floodmast(x, y, 0, (ax, ay, 0), 1.2, 30000, 1100, shaft=True)
    # pit lanes: two street lamps each
    for r in ROADS:
        if r.kind == "lane":
            for m in (r.n // 3, 2 * r.n // 3):
                streetlamp(r, m, 1)
    entity("info_player_intermission", 820, -5300, 1350, angles="16 90 0")
    for k in range(4):
        x, y = rot(5200, 0, k)
        entity("info_observer_spot", x, y, 1400, angles=f"25 {180 + 90 * k} 0", spawnflags="1")
    entity("info_observer_spot", 0, -2600, 1200, angles="30 90 0", spawnflags="1")


def stand(k, along0, along1, front, depth, z_front, rise, roof=False):
    """Grandstand in the local frame of the east straight (x across, y along),
    turned to quadrant k. depth > 0: outward (outside the oval), < 0: into the
    infield. A solid wedge of seats with the crowd on top, a back wall, a row
    of people standing at the front; optionally a roof on columns."""
    back = front + depth
    z_back = z_front + rise

    def P(x, y, z):
        rx, ry = rot(x, y, k)
        return (rx, ry, z)
    out = 1 if depth > 0 else -1
    pts = [P(front, along0, 0), P(back, along0, 0), P(back, along0, z_back), P(front, along0, z_front),
           P(front, along1, 0), P(back, along1, 0), P(back, along1, z_back), P(front, along1, z_front)]
    conc = TEX + "concrete"
    solid(hexa_planes(pts, {0: conc, 1: conc, 2: "common/caulk", 3: TEX + "hallwall", 4: TEX + "crowd", 5: conc}))
    # back wall
    bw = [P(back, along0, 0), P(back + out * 32, along0, 0), P(back + out * 32, along0, z_back + 260),
          P(back, along0, z_back + 260), P(back, along1, 0), P(back + out * 32, along1, 0),
          P(back + out * 32, along1, z_back + 260), P(back, along1, z_back + 260)]
    solid(hexa_planes(bw, TEX + "hallwall"))
    # people standing at the front rail (cut-outs, not solid)
    pr = [P(front - out * 12, along0, z_front), P(front - out * 10, along0, z_front),
          P(front - out * 10, along0, z_front + 64), P(front - out * 12, along0, z_front + 64),
          P(front - out * 12, along1, z_front), P(front - out * 10, along1, z_front),
          P(front - out * 10, along1, z_front + 64), P(front - out * 12, along1, z_front + 64)]
    solid(hexa_planes(pr, TEX + "crowdrow"), collide=False)
    if roof:
        zr_back, zr_front = z_back + 270, z_back + 170
        rf = [P(front - out * 80, along0 - 40, zr_front), P(back + out * 32, along0 - 40, zr_back),
              P(back + out * 32, along0 - 40, zr_back + 16), P(front - out * 80, along0 - 40, zr_front + 16),
              P(front - out * 80, along1 + 40, zr_front), P(back + out * 32, along1 + 40, zr_back),
              P(back + out * 32, along1 + 40, zr_back + 16), P(front - out * 80, along1 + 40, zr_front + 16)]
        solid(hexa_planes(rf, {"default": TEX + "roof", 2: TEX + "steel"}))
        n = max(2, round((along1 - along0) / 320))
        for m in range(n + 1):
            yy = along0 + (along1 - along0) * m / n
            c = [P(front - out * 8, yy - 8, z_front), P(front + out * 8, yy - 8, z_front),
                 P(front + out * 8, yy - 8, zr_front + 8), P(front - out * 8, yy - 8, zr_front + 8),
                 P(front - out * 8, yy + 8, z_front), P(front + out * 8, yy + 8, z_front),
                 P(front + out * 8, yy + 8, zr_front + 8), P(front - out * 8, yy + 8, zr_front + 8)]
            solid(hexa_planes(c, TEX + "steel"))
    return z_back


def grandstands():
    outside = Y + HW + OUT_WALL + 40
    # main grandstand at the start/finish (south), roofed, race control on top
    zb = stand(3, 330, 1300, outside, 768, 340, 420, roof=True)
    rc0, rc1 = rot(outside + 320, 950, 3), rot(outside + 700, 1290, 3)
    box((min(rc0[0], rc1[0]), min(rc0[1], rc1[1]), zb + 286), (max(rc0[0], rc1[0]), max(rc0[1], rc1[1]), zb + 486),
        TEX + "glass", faces={"top": TEX + "roof", "bot": TEX + "steel"})
    # back straight (west), open
    stand(2, -1250, 1250, outside, 768, 340, 420)
    # small stands on the infield side of every straight (the same for every team)
    inside = Y - HW - IN_WALL - 40
    for k in range(4):
        stand(k, 600, 2100, inside, -512, 60, 300)
    REPORT["grandstands"] = 6


def start_gantry(oval):
    """Portal over the start/finish line with the start lights and a banner."""
    x = SF[0]
    y_out, y_in = -(Y + HW + OUT_WALL - 8), -(Y - HW - IN_WALL + 8)
    for y0, y1 in ((y_out - 32, y_out), (y_in, y_in + 32)):
        box((x - 16, y0, TRACK_Z), (x + 16, y1, TRACK_Z + 540), TEX + "steel")
    b0, b1, zb0, zb1 = y_out - 32, y_in + 32, TRACK_Z + 470, TRACK_Z + 540
    width = b1 - b0
    west = fitted((-1, 0, 0), (x - 20, b1), zb1, width, zb1 - zb0, 512, 64)
    east = fitted((1, 0, 0), (x + 20, b0), zb1, width, zb1 - zb0, 512, 64)
    box((x - 20, b0, zb0), (x + 20, b1, zb1), TEX + "steel", faces={"-x": (TEX + "startbanner", west),
                                                                    "+x": (TEX + "startbanner", east)})
    for ly in (-170, 170):
        entity("misc_model", x - 32, -Y + ly, zb0 - 30, model="models/mapobjects/startlight/startlight.md3",
               angle="180", _cs="1")
        entity("rally_startlight", x - 32, -Y + ly, zb0 - 30, angle="180", gametype=RACING)


FIG8 = "models/mapobjects/q3r_figure8/"
CARS = ("models/mapobjects/carmodels/raptor/raptor_mapmodel.md3",
        "models/mapobjects/carmodels/raptor2/raptor2_mapmodel.md3",
        "models/mapobjects/carmodels/sidepipe/sidepipe_mapmodel.md3",
        "models/mapobjects/carmodels/reaper/body.md3")


def model(path, x, y, z, angle=0, scale=None):
    keys = {"model": path, "angle": f"{angle:.0f}"}
    if scale:
        keys["modelscale"] = f"{scale:g}"
    entity("misc_model", x, y, z, **keys)


def slab(x0, y0, x1, y1, mat, z=4):
    box((x0, y0, -16), (x1, y1, z), TEX + "concrete", faces={"top": mat})


def paddock():
    """Paddock inside the ring's north-east chicane: race transporters with
    awnings, cars, tyre stacks."""
    slab(5950, 1900, 7050, 4500, TEX + "concrete")
    for m, y in enumerate((2250, 2950, 3650)):
        # transporter: 40ft trailer (model) and a cab (brushes), awning on the -x side
        model(FIG8 + ("container40_red.md3" if m % 2 else "container40_blue.md3"), 6700, y, 4, angle=90, scale=1.5)
        box((6640, y + 225, 4), (6760, y + 345, 150), TEX + "truckcab", faces={"top": TEX + "steel"})
        box((6400, y - 200, 150), (6655, y + 200, 160), TEX + "awning")
        for py in (y - 190, y + 180):
            box((6402, py, 4), (6412, py + 10, 150), TEX + "steel")
        for k, (dx, dy, a) in enumerate(((6250, y - 120, 180), (6250, y + 110, 0))):
            model(CARS[(m + k) % len(CARS)], dx, dy, 20, angle=a)
        model(FIG8 + "tyre_stack5.md3", 6480, y - 150, 4, scale=1.5)
        model(FIG8 + "tyre_stack3.md3", 6480, y + 150, 4, scale=1.5)
    for y in (2000, 4350):
        model(FIG8 + "tyre_wall.md3", 6500, y, 4, scale=1.5)
    entity("light", 6300, 2900, 320, light="2500", _color="1 0.9 0.75")
    entity("light", 6300, 3900, 320, light="2500", _color="1 0.9 0.75")


def car_park():
    """Spectators' car park between the back straight grandstand and the ring (west)."""
    x0, x1, y0, y1 = -6900, -5450, -2200, 2200
    slab(x0, y0, x1, y1, TEX + "lot")
    rows = (-6600, -6150, -5750)
    n = 0
    for r, x in enumerate(rows):
        facing = 0 if r % 2 else 180
        y = y0 + 120
        while y < y1 - 100:
            # painted bay lines, a car in most bays
            box((x - 70, y - 3, 4), (x + 70, y + 3, 5), TEX + "line", collide=False)
            if (n * 7) % 10 < 3:
                model(CARS[n % len(CARS)], x, y + 40, 20, angle=facing + (n % 3 - 1) * 4)
            n += 1
            y += 85
    for x, y in ((-6450, -1100), (-6450, 1100), (-5800, 0)):
        model(LANTERNS + "streetlamp.md3", x, y, -8, angle=0)
        entity("light", x + 88, y, 282, light="1300", _color="1 0.72 0.38")
    REPORT["parked_cars"] = sum(1 for k in range(n) if (k * 7) % 10 < 3)


def service_area():
    """Fuel station with a shop and a workshop inside the ring's south-west bend."""
    x0, x1, y0, y1 = -4600, -2300, -7600, -5900
    slab(x0, y0, x1, y1, TEX + "concrete")
    # canopy on four posts over two islands of pumps
    cx0, cx1, cy0, cy1 = -3900, -3000, -7100, -6450
    box((cx0, cy0, 300), (cx1, cy1, 340), TEX + "canopy", faces={"bot": TEX + "canopylight"})
    for px, py in ((cx0 + 40, cy0 + 40), (cx1 - 60, cy0 + 40), (cx0 + 40, cy1 - 60), (cx1 - 60, cy1 - 60)):
        box((px, py, 4), (px + 20, py + 20, 300), TEX + "steel")
    for ix in (-3650, -3250):
        box((ix - 40, cy0 + 120, 4), (ix + 40, cy1 - 120, 16), TEX + "concrete")
        for py in (cy0 + 220, cy1 - 220):
            model(FIG8 + "fuelpump.md3", ix, py, 16, angle=0, scale=2)
    entity("light", -3450, -6775, 280, light="3500", _color="1 1 0.95")
    # shop with a glass front, workshop with a garage door
    box((-4500, -7500, 4), (-4100, -6900, 260), TEX + "hallwall", faces={"+x": TEX + "glass", "top": TEX + "roof"})
    box((-2900, -7500, 4), (-2400, -6950, 300), TEX + "hallwall", faces={"-x": TEX + "garage", "top": TEX + "roof"})
    model(FIG8 + "tyre_stack5.md3", -2600, -6800, 4, scale=1.5)
    model(FIG8 + "tyre_stack3.md3", -2500, -6800, 4, scale=1.5)
    model(CARS[1], -3450, -6300, 20, angle=90)
    entity("light", -2650, -7000, 260, light="1500", _color="1 0.85 0.6")


def marshal_post():
    """Where the access road under the bridge ends: a small marshals' yard."""
    slab(BRIDGE_X - 500, 5750, BRIDGE_X + 500, 6450, TEX + "concrete")
    box((BRIDGE_X - 450, 5800, 4), (BRIDGE_X - 150, 6050, 220), TEX + "hallwall", faces={"top": TEX + "roof"})
    model(CARS[2], BRIDGE_X + 200, 6000, 20, angle=90)
    model(CARS[0], BRIDGE_X + 350, 6000, 20, angle=90)
    model(LANTERNS + "streetlamp.md3", BRIDGE_X - 300, 6350, -8, angle=0)
    entity("light", BRIDGE_X - 212, 6350, 282, light="1300", _color="1 0.72 0.38")


def trees():
    """A belt of trees beyond the ring, dark against the night sky."""
    import random
    rnd = random.Random(7)
    kinds = ("cross_oak.md3", "cross_beech_g.md3", "cross_spruce.md3", "cross_beech_y.md3", "cross_spruce.md3")
    count = 0
    for side in range(4):
        u = -9800.0
        while u < 9800:
            for depth in (9000, 9650):
                d = depth + rnd.uniform(-200, 200)
                x, y = rot(d, u + rnd.uniform(-120, 120), side)
                # keep the access road clear
                if abs(x - BRIDGE_X) < 400 and y > 8600:
                    continue
                kind = kinds[rnd.randrange(len(kinds))]
                model("models/mapobjects/q3r_timberrun/" + kind, x, y, 0, angle=rnd.uniform(0, 360),
                      scale=round(rnd.uniform(2.6, 3.6), 2))
                count += 1
            u += rnd.uniform(380, 520)
    REPORT["trees"] = count


class DetailMesh:
    """Guardrails, their posts and the fence's posts and top rail as model
    geometry (OBJ files that q3map2 bakes into the BSP via misc_model): all
    pieces of one material within a 2048-unit cell become one surface.
    As brushes, every face was a surface of its own: about 14,500 surfaces
    that every view and every shadow map had to draw. They stand inside the
    invisible walls and the clip, so they need no collision of their own."""

    CELL = 2048
    MAX_VERTS = 900            # per surface, well below the engine's limits

    def __init__(self):
        self.files = {}        # (cx, cy) -> list of {material: (verts, faces)}

    def _mesh(self, center, material, nverts):
        key = (math.floor(center[0] / self.CELL), math.floor(center[1] / self.CELL))
        chunks = self.files.setdefault(key, [{}])
        verts, faces = chunks[-1].setdefault(material, ([], []))
        if len(verts) + nverts > self.MAX_VERTS:
            chunks.append({})
            verts, faces = chunks[-1].setdefault(material, ([], []))
        return verts, faces

    def quads(self, quads, material):
        """quads: [(4 points, 4 (s, t))]; one flat-shaded face each."""
        pts = [p for q, _ in quads for p in q]
        center = [sum(p[i] for p in pts) / len(pts) for i in range(3)]
        verts, faces = self._mesh(center, material, 4 * len(quads))
        for q, st in quads:
            n = cross(tuple(b - a for a, b in zip(q[0], q[1])), tuple(b - a for a, b in zip(q[0], q[2])))
            ln = math.sqrt(sum(v * v for v in n)) or 1.0
            n = tuple(v / ln for v in n)
            base = len(verts)
            verts.extend((p, uv, n) for p, uv in zip(q, st))
            faces.append((base, base + 1, base + 2, base + 3))

    def block(self, c, material, u_size, v_size, seg=128):
        """A rail piece between two road samples (8 corners as corners()):
        the four long sides, cut every `seg` units for the vertex lighting,
        and the two ends."""
        def lerp(p, q, f):
            return tuple(a + (b - a) * f for a, b in zip(p, q))
        length = math.dist(c[0], c[4])
        n = max(1, math.ceil(length / seg))
        quads = []
        # (corner indices at one end, with the same at the other end + 4), outward order
        for i0, i1, kind in ((0, 1, "bot"), (1, 2, "side"), (2, 3, "top"), (3, 0, "side")):
            for k in range(n):
                f0, f1 = k / n, (k + 1) / n
                a0, b0 = lerp(c[i0], c[i0 + 4], f0), lerp(c[i1], c[i1 + 4], f0)
                a1, b1 = lerp(c[i0], c[i0 + 4], f1), lerp(c[i1], c[i1 + 4], f1)
                s0, s1 = f0 * length / u_size, f1 * length / u_size
                if kind == "side":
                    ta, tb = (a0[2] - c[0][2]) / v_size, (b0[2] - c[0][2]) / v_size
                else:
                    ta, tb = 0.0, math.dist(a0, b0) / v_size
                quads.append(((a0, a1, b1, b0), ((s0, ta), (s1, ta), (s1, tb), (s0, tb))))
        for e in (0, 4):
            q = [c[e], c[e + 1], c[e + 2], c[e + 3]]
            quads.append((q if e else q[::-1], ((0, 0), (1, 0), (1, 1), (0, 1))))
        # make every face point away from the block's centre
        mid = [sum(p[i] for p in c) / 8 for i in range(3)]
        fixed = []
        for q, st in quads:
            n = cross(tuple(b - a for a, b in zip(q[0], q[1])), tuple(b - a for a, b in zip(q[0], q[2])))
            fc = [sum(p[i] for p in q) / 4 for i in range(3)]
            if sum(nc * (f - m) for nc, f, m in zip(n, fc, mid)) < 0:
                q, st = q[::-1], st[::-1]
            fixed.append((q, st))
        self.quads(fixed, material)

    def post(self, cx, cy, t, along, across, z0, z1, material, tex_size):
        """Upright box turned to the direction t, without its bottom."""
        nx, ny = -t[1], t[0]
        ring = [(cx + t[0] * a + nx * b, cy + t[1] * a + ny * b)
                for a, b in ((-along, -across), (along, -across), (along, across), (-along, across))]
        quads = []
        for i in range(4):
            (x0, y0), (x1, y1) = ring[i], ring[(i + 1) % 4]
            w = math.hypot(x1 - x0, y1 - y0) / tex_size
            quads.append((((x0, y0, z0), (x1, y1, z0), (x1, y1, z1), (x0, y0, z1)),
                          ((0, z0 / tex_size), (w, z0 / tex_size), (w, z1 / tex_size), (0, z1 / tex_size))))
        quads.append(([(x, y, z1) for x, y in ring], tuple((x / tex_size, y / tex_size) for x, y in ring)))
        self.quads(quads, material)

    def write(self):
        """One OBJ per cell and chunk (build input only, not committed) and a
        misc_model for each."""
        folder = ROOT / "baseq3r" / DETAIL_DIR
        if folder.exists():
            for old in folder.glob("*.obj"):
                old.unlink()
        folder.mkdir(parents=True, exist_ok=True)
        surfaces = 0
        materials = sorted({m for chunks in self.files.values() for chunk in chunks for m in chunk})
        (folder / "detail.mtl").write_text("".join(f"newmtl textures/{m}\nKd 1 1 1\n" for m in materials),
                                           encoding="ascii")
        for (cx, cy), chunks in sorted(self.files.items()):
            for k, chunk in enumerate(chunks):
                name = f"c{cx}_{cy}_{k}.obj".replace("-", "m")
                lines = ["# Written by tools/maptools/make_floodlight.py (q3map2 input, not shipped)",
                         "mtllib detail.mtl"]
                vi = 1
                for material, (verts, faces) in sorted(chunk.items()):
                    lines += [f"o {material.replace('/', '_')}", f"usemtl textures/{material}"]
                    # q3map2 reads OBJ as y-up and turns it to z-up: (x, y, z) -> (x, -z, y)
                    lines += [f"v {p[0]:.3f} {p[2]:.3f} {-p[1]:.3f}" for p, _, _ in verts]
                    lines += [f"vt {uv[0]:.4f} {uv[1]:.4f}" for _, uv, _ in verts]
                    lines += [f"vn {n[0]:.4f} {n[2]:.4f} {-n[1]:.4f}" for _, _, n in verts]
                    lines += ["f " + " ".join(f"{vi + i}/{vi + i}/{vi + i}" for i in f) for f in faces]
                    vi += len(verts)
                    surfaces += 1
                (folder / name).write_text("\n".join(lines) + "\n", encoding="ascii")
                entity("misc_model", 0, 0, 0, model=f"{DETAIL_DIR}/{name}")
        REPORT["detail_model_surfaces"] = surfaces


DETAIL_DIR = "models/mapgen/q3r_floodlight"
DETAIL = DetailMesh()


def vlit(name, image, extra=()):
    """Shader of a vertex-lit surface (the model geometry of DetailMesh)."""
    return [f"textures/{TEX}{name}", "{", f"\tqer_editorimage {image}", "\tsurfaceparm nolightmap", *extra, "\t{", f"\t\tmap {image}", "\t\trgbGen vertex", "\t}", "}", ""]


def decal_strip(road, a, b, l0, l1, mat, lift=2.0):
    """Paint on a road between samples a and b, laterally l0..l1 (not solid)."""
    pts = corners(road, a, b, l0, l1, lambda j, lat: road.z(j, lat) + lift,
                  lambda j, lat: road.z(j, lat) + lift + 1)
    # only the top is drawn: the 1-unit edges added four surfaces per strip
    # that nobody sees but every view and shadow map had to sort
    solid(hexa_planes(pts, {"default": DECAL_SIDE, 4: mat}), collide=False)


def markings(oval):
    """White edge lines, red and white kerbs on the inside of the turns, the
    grid boxes, lines in the pit lanes, an outline round every flag."""
    if PROXY:
        return
    line = TEX + "line"
    bps = breakpoints(oval)
    for a, b in zip(bps, bps[1:]):
        decal_strip(oval, a, b, -(HW - 20), -(HW - 32), line)
        decal_strip(oval, a, b, HW - 128, HW - 116, line)
    # kerbs: blocks of 64 along the inside of the turns, alternating colours
    n = oval.n - 1
    k = 0
    for i in range(0, n, 2):
        if oval.weights[i] > 0.02 or oval.weights[min(n, i + 2)] > 0.02:
            decal_strip(oval, i, min(n, i + 2), HW - 96, HW - 16, TEX + ("curbred" if k % 2 else "curbwhite"))
            k += 1
    REPORT["kerb_blocks"] = k
    # pit lanes and the other roads: edge lines
    for r in ROADS:
        if r.kind in ("lane", "ring", "link", "access"):
            rb = breakpoints(r)
            for a, b in zip(rb, rb[1:]):
                for sgn in (-1, 1):
                    l0, l1 = sorted((sgn * (r.hw - 28), sgn * (r.hw - 16)))
                    decal_strip(r, a, b, l0, l1, line)
    # flag zones: a white square round the team paint
    for k in range(4):
        f0, f1 = FLAG - 190, FLAG + 190
        for lo, hi in (((f0, f0), (f1, f0 + 10)), ((f0, f1 - 10), (f1, f1)), ((f0, f0), (f0 + 10, f1)),
                       ((f1 - 10, f0), (f1, f1))):
            rbox(k, lo, hi, TRACK_Z, TRACK_Z + 2.5, DECAL_SIDE, faces={"top": line}, collide=False)


def grid_boxes(oval):
    """Painted boxes for the eight grid places: a front bar and a side bar."""
    if PROXY:
        return
    i_sf = oval_index(oval, *SF)
    for row in range(4):
        for col, lat in enumerate((110, -110)):
            n = oval.n - 1
            j = (i_sf - round((200 + row * 200 + col * 100) / oval.course.sample)) % n
            decal_strip(oval, (j - 1) % n, j if j else n, lat - 70, lat + 70, TEX + "line", lift=2.5)   # front bar
            side = lat + (70 if lat > 0 else -70)
            l0, l1 = sorted((side, side - (8 if lat > 0 else -8)))
            b = j if j else n
            decal_strip(oval, b - 4, b, l0, l1, TEX + "line", lift=2.5)


def shell():
    sky = TEX + "sky"
    m = 64
    for lo, hi in (((-HALF, -HALF, -128), (HALF, HALF, -64)), ((-HALF, -HALF, -64), (-HALF + m, HALF, SKY_TOP)),
                   ((HALF - m, -HALF, -64), (HALF, HALF, SKY_TOP)), ((-HALF + m, -HALF, -64), (HALF - m, -HALF + m, SKY_TOP)),
                   ((-HALF + m, HALF - m, -64), (HALF - m, HALF, SKY_TOP)), ((-HALF, -HALF, SKY_TOP), (HALF, HALF, SKY_TOP + m))):
        mat = "common/caulk" if lo[2] == -128 else sky
        (ax, ay, az), (bx, by, bz) = lo, hi
        MAP.brush([MAP.face(plane(nrm, pt), mat, detail=False) for nrm, pt in
                   (((0, 0, -1), (ax, ay, az)), ((0, 0, 1), (bx, by, bz)), ((-1, 0, 0), (ax, ay, az)),
                    ((1, 0, 0), (bx, by, bz)), ((0, -1, 0), (ax, ay, az)), ((0, 1, 0), (bx, by, bz)))])
    # out of bounds: clip just inside the sky, so nobody drives off over the grass
    e = 8640
    for lo, hi in (((-e, -e, 0), (-e + 32, e, SKY_TOP)), ((e - 32, -e, 0), (e, e, SKY_TOP)),
                   ((-e, -e, 0), (e, -e + 32, SKY_TOP)), ((-e, e - 32, 0), (e, e, SKY_TOP))):
        box(lo, hi, "common/clip")


# ---------------------------------------------------------------- files

# ---------------------------------------------------------------- stage 3b: score tower, ads, floor paint

BRANDS = ROOT / "baseq3r" / "gfx" / "paintshop" / "stickers"      # the Paintshop's Q3Rally world logos
BOARD_BRANDS = ("night_city", "gravel_king", "desert_dragway", "nitro", "mesa_radio", "q3rally",
                "canyon_cruise", "midnight_diner", "ladder", "dustbowl", "ladder_season", "q3rally_v09")
HALL_BRANDS = ("q3rally", "night_city", "gravel_king", "mesa_radio")
AD_SIZE = (1024, 256)
USED_ADS = set()
FLOOR_PAINT = {}          # texture name -> (text, color, rotation)
TOWER_SCALE = 3.2         # the stadium scoreboard model (338 x 338 x 389) on the hall roof


def score_tower():
    """The stadium scoreboard (as in the Autoball maps) on four legs over the
    crane hall: live score in CTF4 and the team modes, the leader's lap and
    race time in the races (rally_scoreboard, cgame)."""
    s = TOWER_SCALE
    roof = 640 + 32
    origin_z = round(roof + 360 + 99 * s)
    for k in range(4):
        rbox(k, (230, 230), (290, 290), roof, origin_z - 99 * s + 8, TEX + "steel")
    rbox(0, (-300, -300), (300, 300), origin_z - 99 * s - 8, origin_z - 99 * s + 8, TEX + "steel")
    entity("misc_model", 0, 0, origin_z, model="models/mapobjects/q3r_scoreboard/scoreboard.md3",
           modelscale=f"{s:g}", angle="0",
           _remap=f"models/mapobjects/q3r_scoreboard/scoreboard;textures/{TEX}scoreboard")
    entity("rally_scoreboard", 0, 0, origin_z, angle="0", sides="4", dist=f"{161 * s:.0f}",
           width=f"{272 * s:.0f}", height=f"{105 * s:.0f}", range="16000")
    entity("light", 0, 0, origin_z - 99 * s - 60, light="1800", _color="0.85 0.9 1")
    REPORT["score_tower_z"] = origin_z


def ad_face(k, lo, hi, z0, z1, local_face, brand):
    """A flat advertising board (rbox in the local frame of quadrant k) whose
    face local_face ("-x", "+x", ...) shows the brand."""
    USED_ADS.add(brand)
    nl = {"-x": (-1, 0), "+x": (1, 0), "-y": (0, -1), "+y": (0, 1)}[local_face]
    n = rot(nl[0], nl[1], k)
    face_x = lo[0] if local_face in ("-x",) else hi[0] if local_face == "+x" else None
    face_y = lo[1] if local_face == "-y" else hi[1] if local_face == "+y" else None
    if face_x is not None:
        ends = [rot(face_x, lo[1], k), rot(face_x, hi[1], k)]
    else:
        ends = [rot(lo[0], face_y, k), rot(hi[0], face_y, k)]
    right = (-n[1], n[0])
    left = ends[0] if (ends[1][0] - ends[0][0]) * right[0] + (ends[1][1] - ends[0][1]) * right[1] > 0 else ends[1]
    width = math.dist(ends[0], ends[1])
    fit = fitted((n[0], n[1], 0.0), left, z1, width, z1 - z0, *AD_SIZE)
    rbox(k, lo, hi, z0, z1, DECAL_SIDE, faces=rfaces(k, {local_face: (TEX + "ad_" + brand, fit)}), collide=False)


def advertising():
    """LED boards on the oval's outer wall along the straights (between the
    wall panels' foot and the red band), a big billboard over every hall gate."""
    length, height, gap = 360, 90, 24
    oval = next(r for r in ROADS if r.kind == "oval")
    blocked = []
    for road, side, a, b, cause in OPENINGS:
        if road is oval and side < 0:
            blocked += [road.point(j, -HW)[:2] for j in range(a, b + 1)]
    count = 0
    for k in range(4):
        along = -2000.0
        while along + length <= 2000:
            a0, a1 = along, along + length
            p0, p1 = rot(Y + HW, a0, k), rot(Y + HW, a1, k)
            # no board across an opening of the wall (pit lanes, ring, link),
            # none at the start gantry's legs: slide on to the next free spot
            mid = rot(Y + HW, (a0 + a1) / 2, k)
            if (any(math.dist(q, rot(Y + HW, a0 + f * length, k)) < 60 for q in blocked for f in (0, .25, .5, .75, 1))
                    or (k == 3 and abs(mid[0] - SF[0]) < length / 2 + 40)):
                along += 32
                continue
            along += length + gap
            z = max(oval_z(p0[0], p0[1], -HW), oval_z(p1[0], p1[1], -HW))
            ad_face(k, (Y + HW - 1, a0), (Y + HW, a1), z + 18, z + 18 + height, "-x",
                    BOARD_BRANDS[count % len(BOARD_BRANDS)])
            count += 1
    # over the hall gates (walls at local x = 896, gates 576 wide and 352 high)
    for k in range(4):
        ad_face(k, (896, -560), (900, 560), 372, 652, "+x", HALL_BRANDS[k])
    REPORT["ad_boards"] = count


def floor_paint(name, text, color, center, up, size):
    """Painted letters on the floor: up is the axis direction the letters'
    tops point to (away from the reader), size (along the text, height)."""
    k = {(0, 1): 0, (-1, 0): 1, (0, -1): 2, (1, 0): 3}[up]
    FLOOR_PAINT[name] = (text, color, k)
    w, h = size if k % 2 == 0 else size[::-1]
    x0, y0, x1, y1 = center[0] - w / 2, center[1] - h / 2, center[0] + w / 2, center[1] + h / 2
    img_w, img_h = (1024, 256) if k % 2 == 0 else (256, 1024)
    ss, ts = (x1 - x0) / img_w, (y1 - y0) / img_h
    tex = ((-x0 / ss) % img_w, (y1 / ts) % img_h, ss, ts)
    z = center[2]
    box((x0, y0, z + 2), (x1, y1, z + 3), DECAL_SIDE, faces={"top": (TEX + name, tex)}, collide=False)


def floor_lettering():
    """PIT on every pit lane near its base, the team's name on every yard."""
    for r in ROADS:
        if r.kind != "lane":
            continue
        i = int(r.n * 0.12)
        x, y, z = r.point(i)
        t = r.course.tan[i]
        up = (-round(t[0]), -round(t[1]))          # towards the base: read when driving in
        floor_paint(f"paint_pit_{ {(0, 1): 0, (-1, 0): 1, (0, -1): 2, (1, 0): 3}[up] }", "PIT", (255, 255, 255),
                    (x, y, z), up, (400, 180))
    for k, team in enumerate(TEAMS):
        cx, cy = rot(6300, 5050, k)
        rgb = tuple(round(255 * min(1.0, c * 1.15)) for c in COLORS[team])
        floor_paint(f"paint_{team}", team.upper(), rgb, (cx, cy, TRACK_Z), rot(0, 1, k), (1000, 250))


def write_textures():
    """Own textures: concrete wall panels for the oval (light, with joints)."""
    import random
    from PIL import Image, ImageDraw
    out = ROOT / "baseq3r" / "textures" / "q3r_floodlight"
    out.mkdir(parents=True, exist_ok=True)
    rnd = random.Random(3)
    im = Image.new("RGB", (256, 256))
    px = im.load()
    for y in range(256):
        for x in range(256):
            v = 208 + rnd.randint(-10, 10) + (6 if (x // 8 + y // 8) % 2 else 0) // 3
            px[x, y] = (v, v, v - 4)
    dr = ImageDraw.Draw(im)
    for x in (0, 128):                          # panel joints
        dr.line([(x, 0), (x, 255)], fill=(120, 120, 118), width=3)
    dr.line([(0, 250), (255, 250)], fill=(150, 150, 146), width=4)
    im.save(out / "wall.jpg", quality=92)
    # advertising boards: the Paintshop's logos on a dark LED panel
    from PIL import ImageFont
    for brand in sorted(USED_ADS):
        logo = Image.open(BRANDS / f"world_{brand}.png").convert("RGBA")
        board = Image.new("RGBA", AD_SIZE, (14, 14, 16, 255))
        scale = min(AD_SIZE[0] * 0.92 / logo.width, AD_SIZE[1] * 0.86 / logo.height)
        logo = logo.resize((round(logo.width * scale), round(logo.height * scale)), Image.Resampling.LANCZOS)
        board.alpha_composite(logo, ((AD_SIZE[0] - logo.width) // 2, (AD_SIZE[1] - logo.height) // 2))
        # LED rows
        px = board.load()
        for y in range(0, AD_SIZE[1], 4):
            for x in range(AD_SIZE[0]):
                r, g, b, a = px[x, y]
                px[x, y] = (r * 3 // 4, g * 3 // 4, b * 3 // 4, a)
        board.convert("RGB").save(out / f"ad_{brand}.jpg", quality=92)
    font = ImageFont.truetype(str(ROOT / "launcher/assets/fonts/BarlowCondensed-Bold.ttf"), 230)
    for name, (text, color, k) in sorted(FLOOR_PAINT.items()):
        im = Image.new("RGBA", (1024, 256), (0, 0, 0, 0))
        dr = ImageDraw.Draw(im)
        bb = dr.textbbox((0, 0), text, font=font)
        x = (1024 - (bb[2] - bb[0])) / 2 - bb[0]
        y = (256 - (bb[3] - bb[1])) / 2 - bb[1]
        if color != (255, 255, 255):
            dr.text((x, y), text, font=font, fill=(240, 240, 240, 255), stroke_width=10, stroke_fill=(240, 240, 240, 255))
        dr.text((x, y), text, font=font, fill=color + (255,))
        im.rotate(90 * k, expand=True).save(out / f"{name}.png", optimize=True)
    # the score tower's screens say SPEEDWAY instead of AUTOBALL (the model's
    # texture is upside down: the line is drawn flipped)
    import numpy as np
    font = ImageFont.truetype(str(ROOT / "launcher/assets/fonts/BarlowCondensed-Bold.ttf"), 40)
    for src in ("scoreboard.jpg", "scoreboard_glow.jpg"):
        board = Image.open(ROOT / "baseq3r/models/mapobjects/q3r_scoreboard" / src).convert("RGB")
        a = np.asarray(board).copy()
        text = a[344:370, 418:606].reshape(-1, 3)
        ink = tuple(int(v) for v in text[text.sum(axis=1) > 350].mean(axis=0))
        for y in range(338, 376):
            a[y, 404:620] = a[y, 380]
        board = Image.fromarray(a)
        line = Image.new("RGBA", (400, 60), (0, 0, 0, 0))
        dl = ImageDraw.Draw(line)
        bb = dl.textbbox((0, 0), "SPEEDWAY", font=font)
        dl.text(((400 - (bb[2] - bb[0])) / 2 - bb[0], (60 - (bb[3] - bb[1])) / 2 - bb[1]), "SPEEDWAY", font=font,
                fill=ink + (255,))
        line = line.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        board.paste(line, (512 - 200, 357 - 30), line)
        board.save(out / src, quality=92)


def write_shader():
    kit = ShaderKit(TEX)
    out = ["// Floodlight Speedway - speedway under floodlights at night.",
           "// Written by tools/maptools/make_floodlight.py. Compile with -custinfoparms.", ""]
    out += [f"textures/{TEX}sky", "{", "\tqer_editorimage env/ely_darkcity/darkcity_ft.tga", "\tsurfaceparm noimpact",
            "\tsurfaceparm nolightmap", "\tsurfaceparm sky", "\tq3map_globaltexture",
            "\tq3map_sun 0.55 0.6 0.9 14 230 40", "\tq3map_skylight 14 3",
            "\tskyparms env/ely_darkcity/darkcity - -",
            "\tq3r_haze 0.05 0.06 0.11 12000\t// Q3Rally: night over the speedway",
            "\tq3r_colorLut gfx/luts/night", "}", ""]
    out += [f"textures/{TEX}invisible", "{", "\tqer_trans 0.15",
            "\t// invisible but solid: the shafts of the masts in reach of cars",
            "\tsurfaceparm nodraw", "\tsurfaceparm nolightmap", "\tsurfaceparm trans", "\tsurfaceparm nomarks",
            "\tsurfaceparm detail", "}", ""]
    out += kit.lit("asphalt", "textures/q3r_road/asph02.jpg", ("\tsurfaceparm SURF_ASPHALT",
                                                               "\tq3map_lightmapSampleSize 64"))
    out += kit.lit("concrete", "textures/q3r_road/concrete.jpg", ("\tq3map_lightmapSampleSize 64",))
    out += kit.lit("grass", "textures/q3r_dirt_grass/grass07.tga", ("\tsurfaceparm SURF_GRASS",
                                                                   "\tq3map_lightmapSampleSize 128"))
    out += kit.lit("hallwall", "textures/q3r_building/concrete02.jpg", ("\tq3map_lightmapSampleSize 64",))
    out += kit.lit("hallmetal", "textures/q3r_building/wellblech.jpg", ("\tsurfaceparm SURF_METAL",
                                                                        "\tq3map_lightmapSampleSize 64"))
    out += kit.lit("roof", "textures/base_trim/tin.jpg", ("\tsurfaceparm SURF_METAL", "\tq3map_lightmapSampleSize 128"))
    out += kit.lit("steel", "textures/base_trim/tin.jpg", ("\tsurfaceparm SURF_METAL",))
    out += kit.tinted("crane", "textures/base_trim/tin.jpg", (0.95, 0.75, 0.15), ("\tsurfaceparm SURF_METAL",))
    out += kit.lit("lawn", "textures/q3r_dirt_grass/lawn01.tga", ("\tsurfaceparm nonsolid", "\tsurfaceparm nomarks",
                                                                 "\tpolygonOffset", "\tq3map_lightmapSampleSize 128"))
    out += kit.lit("wall", f"textures/{TEX}wall.jpg", ("\tq3map_lightmapSampleSize 32",))
    for name, rgb in (("curbred", (0.82, 0.12, 0.10)), ("curbwhite", (0.92, 0.92, 0.92)), ("wallband", (0.80, 0.12, 0.10))):
        out += [f"textures/{TEX}{name}", "{", f"\tqer_editorimage textures/{TEX}wall.jpg", "\tsurfaceparm nonsolid",
                "\tsurfaceparm nomarks", "\tpolygonOffset", "\t{", f"\t\tmap textures/{TEX}wall.jpg",
                f"\t\trgbGen const ( {rgb[0]} {rgb[1]} {rgb[2]} )", "\t}", "\t{", "\t\tmap $lightmap",
                "\t\tblendFunc GL_DST_COLOR GL_ZERO", "\t\trgbGen identity", "\t}", "}", ""]
    out += kit.tinted("container", "textures/q3r_layout/white.jpg", (0.72, 0.36, 0.14), ("\tsurfaceparm SURF_METAL",))
    out += kit.lit("barrier", "textures/q3r_road/cement_redwhite.tga")
    out += kit.lit("garage", "textures/q3r_building/garage_np.jpg")
    # guardrails, their posts, the fence's posts and top rail: model geometry
    # (DetailMesh), lit per vertex by q3map2
    out += vlit("armco", "models/mapobjects/q3r_figure8/armco.jpg", ("\tsurfaceparm SURF_METAL",))
    out += vlit("armcopost", "models/mapobjects/q3r_figure8/armco_post.jpg", ("\tsurfaceparm SURF_METAL",))
    out += vlit("fencesteel", "textures/base_trim/tin.jpg", ("\tsurfaceparm SURF_METAL",))
    out += kit.lit("glass", "textures/q3r_building/windows21A.jpg", ("\tsurfaceparm SURF_METAL",))
    out += kit.lit("crowd", "textures/q3r_people/crowd01.jpg", ("\tq3map_lightmapSampleSize 64",))
    out += kit.lit("startbanner", "textures/q3r_signage/q3rstart.jpg")
    out += kit.lit("lot", "textures/q3r_road/asph02.jpg", ("\tsurfaceparm SURF_ASPHALT", "\tq3map_lightmapSampleSize 64"))
    out += kit.tinted("truckcab", "textures/q3r_layout/white.jpg", (0.85, 0.85, 0.88), ("\tsurfaceparm SURF_METAL",))
    out += kit.tinted("awning", "textures/q3r_layout/white.jpg", (0.75, 0.12, 0.10))
    out += kit.tinted("canopy", "textures/q3r_layout/white.jpg", (0.92, 0.92, 0.94), ("\tsurfaceparm SURF_METAL",))
    out += kit.glow("canopylight", (1.0, 1.0, 0.95), 600)
    out += [f"textures/{TEX}line", "{", "\tqer_editorimage textures/q3r_layout/white.jpg", "\tsurfaceparm nonsolid",
            "\tsurfaceparm nomarks", "\tsurfaceparm trans", "\tpolygonOffset", "\t{",
            "\t\tmap textures/q3r_layout/white.jpg", "\t\trgbGen identity", "\t}", "\t{", "\t\tmap $lightmap",
            "\t\tblendFunc GL_DST_COLOR GL_ZERO", "\t\trgbGen identity", "\t}", "}", ""]
    for name, image, extra in (("crowdrow", "textures/q3r_people/peeprow01.tga", ()),
                               ("fence", "textures/base_trim/proto_fence.tga", ("\tsurfaceparm nolightmap",))):
        out += [f"textures/{TEX}{name}", "{", f"\tqer_editorimage {image}", "\tsurfaceparm nonsolid",
                "\tsurfaceparm trans", "\tsurfaceparm nomarks", "\tsurfaceparm alphashadow", *extra, "\tcull none",
                "\t{", f"\t\tmap {image}", "\t\talphaFunc GE128", "\t\tdepthWrite",
                "\t\trgbGen vertex" if not extra else "\t\trgbGen identityLighting", "\t}", "}", ""]
    out += kit.lit("checker", "textures/q3r_dirt_grass/checker01.tga", ("\tsurfaceparm nonsolid",
                                                                        "\tsurfaceparm nomarks", "\tpolygonOffset"))
    for team, rgb in COLORS.items():
        out += kit.tinted(team, "textures/q3r_layout/white.jpg", rgb)
    # stage 3b: the score tower's screens (as autoball.shader, SPEEDWAY on them),
    # LED advertising boards (lightmap plus their own glow), floor paint
    out += [f"textures/{TEX}scoreboard", "{", f"\tqer_editorimage textures/{TEX}scoreboard.jpg",
            "\tcull none", "\t{", f"\t\tmap textures/{TEX}scoreboard.jpg", "\t\trgbGen const ( 0.5 0.5 0.5 )",
            "\t}", "\t{", f"\t\tmap textures/{TEX}scoreboard_glow.jpg", "\t\tblendFunc GL_ONE GL_ONE",
            "\t\trgbGen identity", "\t}", "}", ""]
    for brand in sorted(USED_ADS):
        img = f"textures/{TEX}ad_{brand}.jpg"
        out += [f"textures/{TEX}ad_{brand}", "{", f"\tqer_editorimage {img}", "\tsurfaceparm nonsolid",
                "\tsurfaceparm nomarks", "\tpolygonOffset", "\tq3map_lightmapSampleSize 32",
                "\t{", f"\t\tmap {img}", "\t\trgbGen identity", "\t}",
                "\t{", "\t\tmap $lightmap", "\t\tblendFunc GL_DST_COLOR GL_ZERO", "\t\trgbGen identity", "\t}",
                "\t{", f"\t\tmap {img}", "\t\tblendFunc GL_ONE GL_ONE", "\t\trgbGen const ( 0.42 0.42 0.42 )", "\t}",
                "}", ""]
    for name in sorted(FLOOR_PAINT):
        img = f"textures/{TEX}{name}.png"
        out += [f"textures/{TEX}{name}", "{", f"\tqer_editorimage {img}", "\tsurfaceparm nonsolid",
                "\tsurfaceparm nomarks", "\tsurfaceparm trans", "\tpolygonOffset",
                "\t{", f"\t\tmap {img}", "\t\talphaFunc GE128", "\t\tdepthWrite", "\t\trgbGen identity", "\t}",
                "\t{", "\t\tmap $lightmap", "\t\tblendFunc GL_DST_COLOR GL_ZERO", "\t\trgbGen identity",
                "\t\tdepthFunc equal", "\t}", "}", ""]
    path = ROOT / "baseq3r" / "scripts" / f"{NAME}.shader"
    path.write_text("\n".join(out) + "\n", encoding="ascii")
    lst = ROOT / "baseq3r" / "scripts" / "shaderlist.txt"
    names = lst.read_text(encoding="utf-8").splitlines()
    if NAME not in names:
        names.append(NAME)
        lst.write_text("\n".join(names) + "\n", encoding="utf-8")


def write_map():
    fields = {"classname": "worldspawn", "message": "Floodlight Speedway", "_ambient": "6", "_minlight": "12",
              "gridsize": "128 128 256", "_blocksize": "1024 1024 4096",
              "reversable": "1", "allowShortTrack": "1", "allowMediumTrack": "1", "allowLongTrack": "1"}
    if not PROXY:
        # rain showers about 55 % of the time (g_weather 1); g_weather 0 keeps it dry
        fields.update({"weather": "rain", "weatherChance": "55"})
    text = ["// Generated by tools/maptools/make_floodlight.py (stage 1 blockout). Q3 brush format.", "{"]
    text += [f'"{k}" "{v}"' for k, v in fields.items()]
    text += MAP.brushes
    text.append("}")
    text += BRUSH_ENTITIES
    for ent in MAP.entities:
        text.append("{\n" + "\n".join(f'"{k}" "{v}"' for k, v in ent.items()) + "\n}")
    suffix = "_aasproxy" if PROXY else ""
    target = ROOT / "baseq3r" / "maps" / f"{NAME}{suffix}.map"
    target.write_text("\n".join(text) + "\n", encoding="ascii")
    if PROXY:
        return target
    laps = REPORT["laps"]
    arena = ROOT / "baseq3r" / "scripts" / f"{NAME}.arena"
    arena.write_text(
        "{\n"
        f'\tmap "{NAME}"\n'
        '\tlongname "Floodlight Speedway"\n'
        '\tauthor "P3rlE"\n'
        '\ttype "q3r_ctf4 q3r_racing q3r_team_racing q3r_racing_dm q3r_team_racing_dm q3r_elimination"\n'
        '\tbots "Carter Chloe Samuel Alexandra Zack Bobby Sam"\n'
        '\tstarts "8"\n'
        '\tlaps "3"\n'
        '\tlaptime "0:26 / 0:40 / 0:53"\n'
        f'\tcheckpoints "{laps["short"]["checkpoints"]} / {laps["medium"]["checkpoints"]} / '
        f'{laps["long"]["checkpoints"]}"\n'
        '\tobserverspots "5"\n'
        '\tweapons "SG,GL,RL,RG,PG,FT"\n'
        '\tpowerups "1"\n'
        '\treversable "1"\n'
        '\ttracklengths "0 1 2"\n'
        '\tbotsupport "Good"\n'
        '\tteams "4"\n'
        "}\n", encoding="ascii")
    return target


# ---------------------------------------------------------------- checks and overview

def inside_solid(p, pad=12):
    for planes, collide in CONVEX:
        if not collide:
            continue
        if all(sum(nc * (pc - qc) for nc, pc, qc in zip(n, p, q)) < -pad for n, q, _m in planes):
            return True
    return False


def validate():
    bad = []
    for e in MAP.entities:
        cls = e["classname"]
        if cls.startswith(("info_player", "team_CTF", "weapon_", "ammo_", "item_", "rally_")):
            x, y, z = map(float, e["origin"].split())
            if inside_solid((x, y, z)):
                bad.append(f"{cls} at {e['origin']}")
    REPORT["entities_in_solid"] = bad
    REPORT["brushes"] = len(MAP.brushes)
    REPORT["brush_entities"] = len(BRUSH_ENTITIES)
    REPORT["openings"] = sorted({(o[0].name, o[4]) for o in OPENINGS})
    REPORT["openings"] = [f"{a} <- {b}" for a, b in REPORT["openings"]]


def overview(routes):
    from PIL import Image, ImageDraw
    size, span = 1400, 2 * 8800
    im = Image.new("RGB", (size, size), (46, 70, 44))
    dr = ImageDraw.Draw(im)

    def px(x, y):
        return ((x + 8800) / span * size, (8800 - y) / span * size)

    for r in ROADS:
        col = {"oval": (120, 120, 128), "ring": (98, 98, 104), "link": (98, 98, 104), "lane": (150, 140, 120),
               "tunnel": (90, 80, 70), "infield": (150, 140, 120), "access": (90, 90, 90)}[r.kind]
        w = max(2, r.hw * 2 / span * size)
        dr.line([px(*p) for p in r.course.path], fill=col, width=int(w))
    for k, team in enumerate(TEAMS):
        a, b = rot(PAD[0], PAD[0], k), rot(PAD[1], PAD[1], k)
        x0, x1 = sorted((a[0], b[0]))
        y0, y1 = sorted((a[1], b[1]))
        rgb = tuple(int(v * 255) for v in COLORS[team])
        dr.rectangle([px(x0, y1), px(x1, y0)], outline=rgb, width=4)
        fx, fy = rot(FLAG, FLAG, k)
        dr.ellipse([px(fx - 120, fy + 120), px(fx + 120, fy - 120)], fill=rgb)
    dr.rectangle([px(-896, 896), px(896, -896)], outline=(200, 200, 200), width=3)
    cols = [(240, 240, 240), (60, 200, 160), (230, 110, 60)]
    for route in routes:
        for k in route.ks:
            x, y = route.xy(k)
            off = route.length * 70
            dr.ellipse([px(x - 90 + off, y + 90), px(x + 90 + off, y - 90)], fill=cols[route.length])
    x, y = SF
    dr.line([px(x, y - HW), px(x, y + HW)], fill=(255, 255, 255), width=5)
    path = DOCS / "floodlight_layout.png"
    DOCS.mkdir(parents=True, exist_ok=True)
    im.save(path)
    return path


def main():
    """With --aasproxy: write maps/q3r_floodlight_aasproxy.map only (the road
    surfaces as one block per piece; bspc cannot take the triangle strips,
    see docs/maps/aas_proxy.md)."""
    global PROXY
    import sys
    PROXY = "--aasproxy" in sys.argv
    oval = build_roads()
    ground()
    for r in ROADS:
        build_road(r)
    hall()
    for k, team in enumerate(TEAMS):
        base(k, team)
    ctf_items()
    barriers(oval)
    routes = race(oval)
    race_items(routes)
    lights_and_misc(oval)
    grandstands()
    start_gantry(oval)
    markings(oval)
    grid_boxes(oval)
    paddock()
    car_park()
    service_area()
    marshal_post()
    trees()
    shell()
    if not PROXY:
        score_tower()
        advertising()
        floor_lettering()
        DETAIL.write()
    validate()
    if PROXY:
        print("Wrote", write_map())
        return
    write_textures()
    write_shader()
    target = write_map()
    overview(routes)
    DOCS.mkdir(parents=True, exist_ok=True)
    (DOCS / "validation.json").write_text(json.dumps(REPORT, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in REPORT.items() if k != "checkpoints"}, indent=2))
    print("Wrote", target)


if __name__ == "__main__":
    main()
