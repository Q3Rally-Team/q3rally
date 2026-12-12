"""Building blocks for the driving school's lessons (q3r_school_*).

A School collects the brushes and entities of one lesson map and writes it with its arena:

    s = School('q3r_school_01', stations=2)
    road = s.road([(0, 0), (4000, 0), ...], half=400)     # a spline with curbs
    s.gate('rally_start', road, i)                         # start, checkpoint, finish across the road
    s.cone_gate(x, y, t, width, target='st1')              # two cones and a counting trigger_tutorial
    s.card('st1', 1, 'Title', 'Text', what='Gates', count=10, target='st1done')
    s.site(x0, y0, x1, y1, 'morning')                     # Dry Lake Proving Ground (else s.hall(): grey)
    s.write(arena={...})

The look (Dry Lake Proving Ground): site() puts the lesson on a dry lake that runs out to the haze under
the sky of its time of day (TIMES; the skies from make_school_sky.py), with a safety berm and an
invisible wall round the course; paved() lays asphalt with edge lines under a road; tower(), hangar(),
hut(), water_tower(), tanks() and mast() are the site's buildings. The ground keeps the grip the grey
lessons had (no surfaceparm: dry asphalt), so the medal marks stay.

Sizes come from docs/maps/school/measurements.md (1 m = 35.66 units).
"""
from __future__ import annotations

import math
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
DETAIL = 134217728
OWN = 'q3r_tutorial/'
GREY_FLOOR, GREY_WALL, SKY = 'q3r_dirt_grass/darkdirt01', 'q3r_dirt_grass/dirt01road03', 'skies/hellsky'
M = 35.66


def num(v):
    s = f'{v:.4f}'.rstrip('0').rstrip('.')
    return s if s not in ('', '-0') else '0'


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def plane(normal, point):
    up = (1, 0, 0) if abs(normal[0]) < 1e-9 and abs(normal[1]) < 1e-9 else (0, 0, 1)
    t1 = cross(up, normal)
    t2 = cross(normal, t1)
    size = max(abs(c) for c in t1 + t2)
    return (point, tuple(p + c * 128 / size for p, c in zip(point, t2)),
            tuple(p + c * 128 / size for p, c in zip(point, t1)))


def face(points, material, scale=0.5, detail=True):
    p = ' '.join('( %s )' % ' '.join(num(v) for v in xyz) for xyz in points)
    return f'{p} {material} 0 0 0 {num(scale)} {num(scale)} {DETAIL if detail else 0} 0 0'


def face_fit(n, p, material, x0, x1, z0, z1, tw=512, th=128):
    """A vertical face whose texture spans x0..x1 (left to right seen from outside) and z0..z1 once."""
    pts = plane(n, p)
    xmajor = abs(n[0]) >= abs(n[1])
    a, b = (x0[1], x1[1]) if xmajor else (x0[0], x1[0])
    ss, st = (b - a) / tw, (z1 - z0) / th
    q = ' '.join('( %s )' % ' '.join(num(v) for v in xyz) for xyz in pts)
    return f'{q} {material} {num((-a / ss) % tw)} {num((z1 / st) % th)} 0 {num(ss)} {num(st)} {DETAIL} 0 0'


def catmull(points, step=32.0):
    """Samples every `step` units along a Catmull-Rom spline: (x, y, tx, ty)."""
    pts = [points[0]] + list(points) + [points[-1]]
    dense = []
    for k in range(1, len(pts) - 2):
        p0, p1, p2, p3 = pts[k - 1], pts[k], pts[k + 1], pts[k + 2]
        n = max(2, int(math.dist(p1, p2) / 8))
        for j in range(n):
            t = j / n
            t2, t3 = t * t, t * t * t
            dense.append(tuple(0.5 * (2 * p1[i] + (-p0[i] + p2[i]) * t + (2 * p0[i] - 5 * p1[i] + 4 * p2[i] - p3[i]) * t2
                                      + (-p0[i] + 3 * p1[i] - 3 * p2[i] + p3[i]) * t3) for i in range(2)))
    dense.append(tuple(pts[-2]))
    out, acc = [dense[0]], 0.0
    for a, b in zip(dense, dense[1:]):
        acc += math.dist(a, b)
        if acc >= step:
            out.append(b)
            acc = 0.0
    res = []
    for i, (x, y) in enumerate(out):
        a, b = out[max(0, i - 2)], out[min(len(out) - 1, i + 2)]
        L = math.dist(a, b) or 1.0
        res.append((x, y, (b[0] - a[0]) / L, (b[1] - a[1]) / L))
    return res


def fillet(points, radii, step=32.0):
    """A polyline with round corners: straights and true arcs (radius radii[k] at the inner point k+1),
    sampled every `step` units: (x, y, tx, ty). Unlike catmull() there is no overshoot when the
    points are far apart; a hairpin is two 90 degree corners with no straight between them."""
    pts = [tuple(map(float, p)) for p in points]
    path = [pts[0]]
    for k in range(1, len(pts) - 1):
        p0, p1, p2 = pts[k - 1], pts[k], pts[k + 1]
        u = ((p1[0] - p0[0]) / math.dist(p0, p1), (p1[1] - p0[1]) / math.dist(p0, p1))
        v = ((p2[0] - p1[0]) / math.dist(p1, p2), (p2[1] - p1[1]) / math.dist(p1, p2))
        turn = math.atan2(u[0] * v[1] - u[1] * v[0], u[0] * v[0] + u[1] * v[1])
        r = radii[k - 1]
        L = r * math.tan(abs(turn) / 2)
        e = (p1[0] - u[0] * L, p1[1] - u[1] * L)
        side = 1 if turn > 0 else -1
        c = (e[0] - u[1] * side * r, e[1] + u[0] * side * r)
        a0 = math.atan2(e[1] - c[1], e[0] - c[0])
        path.append(e)
        n = max(2, int(abs(turn) * r / 8))
        for j in range(1, n + 1):
            a = a0 + turn * j / n
            path.append((c[0] + math.cos(a) * r, c[1] + math.sin(a) * r))
    path.append(pts[-1])
    dense = [path[0]]
    for a, b in zip(path, path[1:]):
        n = max(1, int(math.dist(a, b) / 8))
        dense += [(a[0] + (b[0] - a[0]) * j / n, a[1] + (b[1] - a[1]) * j / n) for j in range(1, n + 1)]
    out, acc = [dense[0]], 0.0
    for a, b in zip(dense, dense[1:]):
        acc += math.dist(a, b)
        if acc >= step:
            out.append(b)
            acc = 0.0
    res = []
    for i, (x, y) in enumerate(out):
        a, b = out[max(0, i - 1)], out[min(len(out) - 1, i + 1)]
        L = math.dist(a, b) or 1.0
        res.append((x, y, (b[0] - a[0]) / L, (b[1] - a[1]) / L))
    return res


def corner(p0, p1, p2, r):
    """A fillet corner at p1 (radius r): the arc's start and end, its centre, the ways in and out,
    the side it turns to (1: left, -1: right) and the unit vector from the centre to the arc's middle."""
    u = ((p1[0] - p0[0]) / math.dist(p0, p1), (p1[1] - p0[1]) / math.dist(p0, p1))
    v = ((p2[0] - p1[0]) / math.dist(p1, p2), (p2[1] - p1[1]) / math.dist(p1, p2))
    turn = math.atan2(u[0] * v[1] - u[1] * v[0], u[0] * v[0] + u[1] * v[1])
    side = 1 if turn > 0 else -1
    L = r * math.tan(abs(turn) / 2)
    e, x = (p1[0] - u[0] * L, p1[1] - u[1] * L), (p1[0] + v[0] * L, p1[1] + v[1] * L)
    c = (e[0] - u[1] * side * r, e[1] + u[0] * side * r)
    d = math.dist(c, p1)
    m = ((p1[0] - c[0]) / d, (p1[1] - c[1]) / d)
    return {'in': e, 'out': x, 'c': c, 'r': r, 'u': u, 'v': v, 'side': side, 'm': m}


def racing_line(p0, p1, p2, r, inset):
    """The classic line through a fillet corner: the widest circle that runs from the outside of the way
    in (`inset` from the centre line) past the inside at the arc's middle to the outside of the way out.
    Returns turn-in, apex and exit as (x, y, tx, ty)."""
    k = corner(p0, p1, p2, r)
    u, v, m, c, side = k['u'], k['v'], k['m'], k['c'], k['side']
    n_in = (-u[1] * side, u[0] * side)
    n_out = (-v[1] * side, v[0] * side)
    a = (c[0] + m[0] * (r - inset), c[1] + m[1] * (r - inset))
    e = k['in']
    rho = ((a[0] - e[0]) * n_in[0] + (a[1] - e[1]) * n_in[1] + inset) / (1 + m[0] * n_in[0] + m[1] * n_in[1])
    q = (a[0] - m[0] * rho, a[1] - m[1] * rho)
    t_in = (q[0] - n_in[0] * rho, q[1] - n_in[1] * rho)
    t_out = (q[0] - n_out[0] * rho, q[1] - n_out[1] * rho)
    w = (u[0] + v[0], u[1] + v[1])
    lw = math.hypot(*w)
    return [(t_in[0], t_in[1], u[0], u[1]), (a[0], a[1], w[0] / lw, w[1] / lw), (t_out[0], t_out[1], v[0], v[1])]


def nearest(road, x, y):
    """The index of the road sample nearest to x, y."""
    return min(range(len(road)), key=lambda i: (road[i][0] - x) ** 2 + (road[i][1] - y) ** 2)


class School:
    def __init__(self, mapname, stations, message='', light=None):
        """light: worldspawn keys over the grey default (_minlight 110, _ambient 20), e.g. for a dark tunnel."""
        self.map, self.stations, self.message = mapname, stations, message
        self.world, self.ents, self.cards = [], [], 0
        self.light = {'_minlight': '110', '_ambient': '20', **(light or {})}

    # ------------------------------------------------------------ brushes
    def brush(self, faces):
        self.world.append('{\n' + '\n'.join(faces) + '\n}')

    def convex(self, planes, into=None, detail=True):
        text = '{\n' + '\n'.join(face(plane(n, p), m, detail=detail) for n, p, m in planes) + '\n}'
        (into if into is not None else self.world).append(text)

    def box(self, lo, hi, mat, top=None, into=None, detail=True):
        (ax, ay, az), (bx, by, bz) = lo, hi
        self.convex([((0, 0, -1), (ax, ay, az), mat), ((0, 0, 1), (bx, by, bz), top or mat),
                     ((-1, 0, 0), (ax, ay, az), mat), ((1, 0, 0), (bx, by, bz), mat),
                     ((0, -1, 0), (ax, ay, az), mat), ((0, 1, 0), (bx, by, bz), mat)], into, detail)

    def obox(self, cx, cy, t, along, across, z0, z1, mat, into=None):
        n = (-t[1], t[0])
        self.convex([((t[0], t[1], 0), (cx + t[0] * along, cy + t[1] * along, z0), mat),
                     ((-t[0], -t[1], 0), (cx - t[0] * along, cy - t[1] * along, z0), mat),
                     ((n[0], n[1], 0), (cx + n[0] * across, cy + n[1] * across, z0), mat),
                     ((-n[0], -n[1], 0), (cx - n[0] * across, cy - n[1] * across, z0), mat),
                     ((0, 0, 1), (cx, cy, z1), mat), ((0, 0, -1), (cx, cy, z0), mat)], into)

    def cylinder(self, x, y, r, z0, z1, mat, sides=8, taper=0.0, into=None):
        planes = [((0, 0, -1), (x, y, z0), mat), ((0, 0, 1), (x, y, z1), mat)]
        for k in range(sides):
            a = 2 * math.pi * (k + 0.5) / sides
            planes.append(((math.cos(a), math.sin(a), taper), (x + r * math.cos(a), y + r * math.sin(a), z0), mat))
        self.convex(planes, into)

    def barrel(self, x, y, target=None, health=20):
        """A barrel that bursts when shot (func_breakable, an explosion); fires `target` (a card that counts)."""
        body = []
        self.cylinder(x, y, 30, -8, 92, OWN + 'barrel', sides=10, into=body)
        keys = {'health': str(health), 'spawnflags': '8192'}
        if target:
            keys['target'] = target
        self.entity('func_breakable', None, body[0], **keys)

    def hall(self, x0, y0, x1, y1, h=1536):
        """The grey ground: a flat floor, walls, a sky lid."""
        m = 64
        for lo, hi, mat in (((x0 - m, y0 - m, -64), (x1 + m, y1 + m, 0), GREY_FLOOR),
                            ((x0 - m, y0 - m, h), (x1 + m, y1 + m, h + m), SKY),
                            ((x0 - m, y0 - m, 0), (x0, y1 + m, h), GREY_WALL), ((x1, y0 - m, 0), (x1 + m, y1 + m, h), GREY_WALL),
                            ((x0, y0 - m, 0), (x1, y0, h), GREY_WALL), ((x0, y1, 0), (x1, y1 + m, h), GREY_WALL)):
            self.box(lo, hi, mat, detail=False)

    def site(self, x0, y0, x1, y1, time, margin=24000, berm=110):
        """Dry Lake Proving Ground instead of the grey hall: the dry lake's floor out to the haze, the sky of
        that time of day (TIMES) all round, and a safety berm along x0..x1, y0..y1 with an invisible wall
        on it (the course stays inside)."""
        self.time = time
        self.light = {'_lightmapscale': '4', 'gridsize': '256 256 256', '_blocksize': '0', **{k: v for k, v in self.light.items()
                                                                          if k not in ('_minlight', '_ambient')}}
        sky = 'q3r_school/sky_' + time
        X0, Y0, X1, Y1, H, m = x0 - margin, y0 - margin, x1 + margin, y1 + margin, 8000, 64
        self.box((X0, Y0, -64), (X1, Y1, 0), 'common/caulk', top='q3r_school/playa', detail=False)
        for lo, hi in (((X0 - m, Y0 - m, -64 - m), (X1 + m, Y1 + m, -64)), ((X0 - m, Y0 - m, H), (X1 + m, Y1 + m, H + m)),
                       ((X0 - m, Y0 - m, -64), (X0, Y1 + m, H)), ((X1, Y0 - m, -64), (X1 + m, Y1 + m, H)),
                       ((X0, Y0 - m, -64), (X1, Y0, H)), ((X0, Y1, -64), (X1, Y1 + m, H))):
            self.box(lo, hi, sky, detail=False)
        # the berm: a long mound of earth, 3 m high, the clip on its crest
        w, top = 300, 60
        for (ax, ay), (bx, by) in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))):
            L = math.hypot(bx - ax, by - ay)
            t = ((bx - ax) / L, (by - ay) / L)
            n = (t[1], -t[0])                                   # outwards (the corners run counter-clockwise)
            cx, cy = (ax + bx) / 2, (ay + by) / 2
            ext = L / 2 + w
            self.convex([((t[0], t[1], 0), (cx + t[0] * ext, cy + t[1] * ext, 0), 'q3r_school/berm'),
                         ((-t[0], -t[1], 0), (cx - t[0] * ext, cy - t[1] * ext, 0), 'q3r_school/berm'),
                         ((0, 0, -1), (cx, cy, -8), 'q3r_school/berm'), ((0, 0, 1), (cx, cy, berm), 'q3r_school/berm'),
                         ((n[0] * berm, n[1] * berm, w - top), (cx + n[0] * w, cy + n[1] * w, 0), 'q3r_school/berm'),
                         ((-n[0] * berm, -n[1] * berm, w - top), (cx - n[0] * w, cy - n[1] * w, 0), 'q3r_school/berm')])
            self.obox(cx, cy, t, L / 2 + 64, 32, berm, berm + 1200, 'common/clip')

    def tower(self, x, y, h=1000):
        """The control tower: a concrete shaft, a glazed cab, a flat roof with a mast."""
        self.box((x - 200, y - 200, 0), (x + 200, y + 200, h), 'q3r_building/concrete01')
        self.box((x - 330, y - 330, h), (x + 330, y + 330, h + 40), 'q3r_building/concrete02')
        self.box((x - 300, y - 300, h + 40), (x + 300, y + 300, h + 260), 'q3r_building/ind-windows-1')
        self.box((x - 360, y - 360, h + 260), (x + 360, y + 360, h + 300), 'q3r_building/concrete02')
        self.box((x - 8, y - 8, h + 300), (x + 8, y + 8, h + 700), 'q3r_building/plate01')

    def hangar(self, x, y, along=1800, across=1300, h=700, axis=0):
        """A hangar of corrugated steel, the gable as two sloped roof halves."""
        ax, ay = (along / 2, across / 2) if axis == 0 else (across / 2, along / 2)
        self.box((x - ax, y - ay, 0), (x + ax, y + ay, h), 'q3r_building/wellblech')
        ridge = 260
        for sgn in (-1, 1):
            if axis == 0:
                nrm = (0, sgn * ridge, ay)
                self.convex([((0, 0, -1), (x, y, h), 'q3r_building/roof'), ((-1, 0, 0), (x - ax - 40, y, h), 'q3r_building/roof'),
                             ((1, 0, 0), (x + ax + 40, y, h), 'q3r_building/roof'), ((0, -sgn, 0), (x, y, h), 'q3r_building/roof'),
                             (nrm, (x, y + sgn * (ay + 40), h), 'q3r_building/roof')])
            else:
                nrm = (sgn * ridge, 0, ax)
                self.convex([((0, 0, -1), (x, y, h), 'q3r_building/roof'), ((0, -1, 0), (x, y - ay - 40, h), 'q3r_building/roof'),
                             ((0, 1, 0), (x, y + ay + 40, h), 'q3r_building/roof'), ((-sgn, 0, 0), (x, y, h), 'q3r_building/roof'),
                             (nrm, (x + sgn * (ax + 40), y, h), 'q3r_building/roof')])

    def hut(self, x, y, along=420, across=170, h=180, axis=0):
        """A site container: corrugated walls, a band of windows, a flat roof (timing, marshals, a workshop)."""
        ax, ay = (along / 2, across / 2) if axis == 0 else (across / 2, along / 2)
        self.box((x - ax, y - ay, 0), (x + ax, y + ay, h * 0.5), 'q3r_building/wellblech')
        self.box((x - ax, y - ay, h * 0.5), (x + ax, y + ay, h * 0.85), 'q3r_building/ind-windows-1')
        self.box((x - ax - 12, y - ay - 12, h * 0.85), (x + ax + 12, y + ay + 12, h), 'q3r_building/concrete02')

    def stripe(self, x, y, t, length, width=24):
        """A painted white stripe on the asphalt, `length` along t (flat, not solid)."""
        self.obox(x, y, t, length / 2, width / 2, 1, 1.5, 'q3r_redrock/paint_white')

    def decal(self, x0, y0, x1, y1, label, tw=512, th=256):
        """A painted texture on the ground (q3r_school/<label>, alpha tested, see decal_texture()) over the
        rectangle x0..x1, y0..y1, once: image right along +X, image down along -Y."""
        ss, st = (x1 - x0) / tw, (y1 - y0) / th
        planes = [face(plane((0, 0, -1), (x0, y0, 1)), 'common/nodraw'),
                  face(plane((-1, 0, 0), (x0, y0, 1)), 'common/nodraw'), face(plane((1, 0, 0), (x1, y0, 1)), 'common/nodraw'),
                  face(plane((0, -1, 0), (x0, y0, 1)), 'common/nodraw'), face(plane((0, 1, 0), (x0, y1, 1)), 'common/nodraw')]
        pts = plane((0, 0, 1), (x0, y0, 1.5))
        q = ' '.join('( %s )' % ' '.join(num(v) for v in xyz) for xyz in pts)
        planes.append(f'{q} q3r_school/{label} {num((-x0 / ss) % tw)} {num((y1 / st) % th)} 0 {num(ss)} {num(st)} {DETAIL} 0 0')
        self.brush(planes)

    def windsock(self, x, y, a=40.0):
        """A windsock on a pole, blowing towards the angle a (degrees)."""
        self.box((x - 6, y - 6, 0), (x + 6, y + 6, 420), 'q3r_building/plate01')
        t = (math.cos(math.radians(a)), math.sin(math.radians(a)))
        self.obox(x + t[0] * 70, y + t[1] * 70, t, 64, 14, 380, 408, 'q3r_drag/windsock')

    def tyres(self, x, y, h=3):
        """A stack of old tyres (h of them, 16 units each), r 18."""
        self.cylinder(x, y, 18, 0, h * 16, 'q3r_school/tyres', sides=8)

    def tyre_wall(self, c, half, gap=110, length=900, rows=2):
        """A tyre barrier round the outside of a corner (corner() of the road's points): stacks side by side
        along the arc, `gap` beyond the road's edge, `length` long, `rows` deep."""
        cx, cy = c['c']
        a0 = math.atan2(c['m'][1], c['m'][0])
        for row in range(rows):
            r = c['r'] + half + gap + row * 34
            n = max(2, int(length / 38))
            for k in range(n):
                a = a0 + (k - (n - 1) / 2) * 38 / r + row * 19 / r
                self.tyres(cx + math.cos(a) * r, cy + math.sin(a) * r, 3 if row else 2)

    def stand(self, x0, y0, x1, y1, rows=4, axis=1):
        """A small grandstand: concrete steps rising away from the course (axis 1: they rise towards +X)."""
        step = (x1 - x0) / rows if axis == 1 else (y1 - y0) / rows
        for k in range(rows):
            if axis == 1:
                self.box((x0 + k * step, y0, 0), (x1, y1, 40 + 36 * (k + 1)), 'q3r_building/concrete02')
            else:
                self.box((x0, y0 + k * step, 0), (x1, y1, 40 + 36 * (k + 1)), 'q3r_building/concrete02')
        if axis == 1:
            self.box((x1 - 20, y0, 0), (x1, y1, 340), 'q3r_building/concrete01')
            self.box((x0 + step, y0, 320), (x1, y1, 340), 'q3r_building/wellblech')
        else:
            self.box((x0, y1 - 20, 0), (x1, y1, 340), 'q3r_building/concrete01')
            self.box((x0, y0 + step, 320), (x1, y1, 340), 'q3r_building/wellblech')

    def portal(self, x, y, t, half, h=360, mat='q3r_building/plate01'):
        """A steel portal across the road at (x, y), the road running along t: two posts and a beam
        (a light barrier, timing, a speed trap)."""
        n = (-t[1], t[0])
        for sgn in (-1, 1):
            px, py = x + n[0] * sgn * (half + 60), y + n[1] * sgn * (half + 60)
            self.box((px - 14, py - 14, 0), (px + 14, py + 14, h), mat)
        self.obox(x, y, t, 16, half + 74, h, h + 40, mat)

    def barrels(self, x, y, n=6):
        """A stack of drums by a depot (not breakable): a row of n on the ground."""
        for k in range(n):
            self.cylinder(x + (k % 3) * 64, y + (k // 3) * 64, 30, 0, 100, OWN + 'barrel', sides=10)

    def mound(self, cx, cy, t, length, h=130, w=260, top=50):
        """A long mound of earth along t (a backstop on the range, a berm): base 2w wide, top 2*top."""
        n = (-t[1], t[0])
        m = 'q3r_school/berm'
        self.convex([((t[0], t[1], 0), (cx + t[0] * length, cy + t[1] * length, 0), m),
                     ((-t[0], -t[1], 0), (cx - t[0] * length, cy - t[1] * length, 0), m),
                     ((0, 0, -1), (cx, cy, -8), m), ((0, 0, 1), (cx, cy, h), m),
                     ((n[0] * h, n[1] * h, w - top), (cx + n[0] * w, cy + n[1] * w, 0), m),
                     ((-n[0] * h, -n[1] * h, w - top), (cx - n[0] * w, cy - n[1] * w, 0), m)])

    def bunker(self, x, y, along=520, across=360, h=170):
        """A low concrete bunker with a dark slit towards -y (the range)."""
        self.box((x - along / 2, y - across / 2, 0), (x + along / 2, y + across / 2, h), 'q3r_building/concrete01')
        self.box((x - along / 2 + 60, y - across / 2 - 2, h * 0.55), (x + along / 2 - 60, y - across / 2, h * 0.7),
                 'q3r_building/ind-windows-1')
        self.box((x - along / 2 - 30, y - across / 2 - 30, h), (x + along / 2 + 30, y + across / 2 + 30, h + 30),
                 'q3r_building/concrete02')

    def crate(self, x, y, size=48):
        self.box((x - size / 2, y - size / 2, 0), (x + size / 2, y + size / 2, size * 0.8), OWN + 'planks')

    def garages(self, x0, y, n, w=480, depth=420, h=260, facing=1):
        """A row of n pit garages along +X from x0, their doors towards the road (facing +1: towards +y)."""
        y0, y1 = (y - depth, y) if facing > 0 else (y, y + depth)
        door = y1 if facing > 0 else y0
        for k in range(n):
            x = x0 + k * w
            self.box((x, y0, 0), (x + w - 20, y1, h), 'q3r_building/wellblech')
            self.box((x + 40, door - (4 if facing > 0 else -4) - 2, 0), (x + w - 60, door + 2, h * 0.8),
                     'q3r_building/garage_np')
        self.box((x0 - 20, y0 - 20, h), (x0 + n * w, y1 + 40, h + 30), 'q3r_building/concrete02')

    def floodlight(self, x, y, h=720, light='4500'):
        """A floodlight mast with a lamp head, and the light itself (baked)."""
        self.box((x - 16, y - 16, 0), (x + 16, y + 16, h), 'q3r_building/plate01')
        self.box((x - 90, y - 26, h), (x + 90, y + 26, h + 70), 'q3r_drag/lamp')
        self.entity('light', (x, y, h - 40), light=light, _color='1 0.92 0.78')

    def water_tower(self, x, y):
        for dx, dy in ((-180, -180), (180, -180), (-180, 180), (180, 180)):
            self.box((x + dx - 14, y + dy - 14, 0), (x + dx + 14, y + dy + 14, 760), 'q3r_building/plate01')
        self.cylinder(x, y, 280, 760, 1080, 'q3r_building/stucco01', sides=16)
        self.cylinder(x, y, 280, 1080, 1180, 'q3r_building/plate01', sides=16, taper=1.6)

    def tanks(self, x, y, n=3):
        for k in range(n):
            self.cylinder(x + k * 640, y, 260, 0, 420, 'q3r_building/stucco01', sides=16)

    def mast(self, x, y, h=2600):
        self.box((x - 20, y - 20, 0), (x + 20, y + 20, h), 'q3r_building/plate01')

    def paved(self, road, half, i0=0, i1=None, lines=True, mat='q3r_school/asphalt', ext=600):
        """Asphalt under the road from sample i0 to i1, with white edge lines; at the road's own ends the
        asphalt runs on `ext` units (a car that starts on the first sample stands on it, not on its edge)."""
        i1 = len(road) - 1 if i1 is None else i1
        self.band(road, i0, i1, -half - 8, half + 8, -8, 1, mat)
        for i, sgn in ((0, -1), (len(road) - 1, 1)):
            if ext and (i == i0 or i == i1):
                x, y, tx, ty = road[i]
                self.obox(x + sgn * tx * ext / 2, y + sgn * ty * ext / 2, (tx, ty), ext / 2 + 4, half + 8, -8, 1, mat)
        if lines:
            for side in (-1, 1):
                self.band(road, i0, i1, side * (half - 44), side * (half - 28), 1, 1.5, 'q3r_redrock/paint_white')

    # ------------------------------------------------------------ the course
    def road(self, points, half, curbs=True, radii=None, half0=None, taper=0.0):
        """A road along a spline (samples every 32 units); low red/white curbs on both edges.
        With radii: a polyline with round corners (fillet()), the curbs follow each edge one by one
        (also around tight corners); half0 and taper: the width goes from half0 to half over the
        first `taper` units."""
        if radii is not None:
            road = fillet(points, radii)
            if curbs:
                self.edge_curbs(road, half, half0 if half0 is not None else half, taper)
            return road
        road = catmull(points)
        if curbs:
            for i in range(0, len(road) - 4, 4):
                x, y, tx, ty = road[i + 2]
                for side in (-1, 1):
                    cx, cy = x - ty * side * (half + 16), y + tx * side * (half + 16)
                    self.obox(cx, cy, (tx, ty), 70, 16, -8, 22, OWN + 'buffer')
        return road

    def band(self, road, i0, i1, a, b, z0, z1, mat, step=4):
        """Brushes along the road from sample i0 to i1, between the offsets a and b across it (negative:
        right of the way, positive: left), from z0 to z1: quads that follow the curve without gaps."""
        def at(i, off):
            x, y, tx, ty = road[i]
            return (x - ty * off, y + tx * off)
        i1 = min(i1, len(road) - 1)
        for j in range(i0, i1, step):
            k = min(j + step, i1)
            q = [at(j, a), at(k, a), at(k, b), at(j, b)]
            area = sum(q[m][0] * q[(m + 1) % 4][1] - q[(m + 1) % 4][0] * q[m][1] for m in range(4))
            if area < 0:
                q.reverse()
            planes = [((0, 0, 1), (q[0][0], q[0][1], z1), mat), ((0, 0, -1), (q[0][0], q[0][1], z0), mat)]
            for m in range(4):
                p0, p1 = q[m], q[(m + 1) % 4]
                ex, ey = p1[0] - p0[0], p1[1] - p0[1]
                L = math.hypot(ex, ey) or 1.0
                planes.append(((ey / L, -ex / L, 0), (p0[0], p0[1], z0), mat))
            self.convex(planes)

    def surface(self, road, i0, i1, half, mat):
        """The road's own ground from sample i0 to i1: a band 1 unit above the floor with another shader
        (gravel, sand, a wet pad: their grip comes from the shader's surfaceparm)."""
        self.band(road, i0, i1, -half - 8, half + 8, -8, 1, mat)

    def tunnel(self, road, i0, i1, half, height=288, mat=GREY_WALL):
        """Walls and a roof over the road from sample i0 to i1."""
        for side in (-1, 1):
            self.band(road, i0, i1, side * (half + 40), side * (half + 72), 0, height, mat)
        self.band(road, i0, i1, -(half + 72), half + 72, height, height + 32, mat)

    def wedge(self, x, y, t, length, across, h, mat, down=False):
        """A ramp from the ground up to h over `length` along t (down: from h to the ground)."""
        n = (-t[1], t[0])
        s = h / length
        x1, y1 = x + t[0] * length, y + t[1] * length
        lo, hi = ((x, y), (x1, y1))
        planes = [((0, 0, -1), (x, y, -8), mat),
                  ((n[0], n[1], 0), (x + n[0] * across, y + n[1] * across, 0), mat),
                  ((-n[0], -n[1], 0), (x - n[0] * across, y - n[1] * across, 0), mat)]
        if not down:
            planes += [((t[0], t[1], 0), (x1, y1, 0), mat),
                       ((-t[0] * s, -t[1] * s, 1), (lo[0], lo[1], 0), mat)]
        else:
            planes += [((-t[0], -t[1], 0), (x, y, 0), mat),
                       ((t[0] * s, t[1] * s, 1), (hi[0], hi[1], 0), mat)]
        self.convex(planes)

    def edge_curbs(self, road, half, half0, taper, length=140.0):
        """Curbs end to end along both edges of a road: one every `length` units of that edge."""
        for side in (-1, 1):
            edge, dist = [], 0.0
            for i, (x, y, tx, ty) in enumerate(road):
                if i:
                    dist += math.dist(road[i - 1][:2], (x, y))
                h = half if dist >= taper else half0 + (half - half0) * dist / taper
                edge.append((x - ty * side * (h + 16), y + tx * side * (h + 16)))
            acc, start = 0.0, edge[0]
            for a, b in zip(edge, edge[1:]):
                acc += math.dist(a, b)
                if acc >= length:
                    d = math.dist(start, b) or 1.0
                    t = ((b[0] - start[0]) / d, (b[1] - start[1]) / d)
                    self.obox((start[0] + b[0]) / 2, (start[1] + b[1]) / 2, t, d / 2, 16, -8, 22, OWN + 'buffer')
                    start, acc = b, 0.0

    def cone(self, x, y):
        self.cylinder(x, y, 14, -4, 40, OWN + 'cone', sides=8, taper=0.3)

    def trigger(self, classname, cx, cy, t, along, across, keys, z1=400, tex='common/trigger'):
        body = []
        self.obox(cx, cy, t, along, across, -64, z1, tex, into=body)
        self.entity(classname, None, body[0], **keys)

    def gate(self, classname, road, i, half, depth=128, **keys):
        """A rally gate (start, checkpoint, finish) across the road from sample i on, with a banner."""
        x, y, tx, ty = road[i]
        tex = 'common/checkpoint' if classname == 'rally_checkpoint' else 'common/startfinish'
        self.trigger(classname, x + tx * depth / 2, y + ty * depth / 2, (tx, ty), depth / 2, half + 120, keys, tex=tex)
        name = keys.get('target')
        if name:
            self.entity('info_notnull', (x - tx * 96, y - ty * 96, 64), targetname=name,
                        angle=f'{math.degrees(math.atan2(ty, tx)):.0f}')
        label = {'rally_start': 'start', 'rally_finish': 'finish'}.get(classname, f"cp{keys.get('number', 1)}")
        self.gantry(x + tx * 64, y + ty * 64, (tx, ty), half + 40, label)

    def gantry(self, cx, cy, t, reach, label):
        n = (-t[1], t[0])
        for sgn in (-1, 1):
            self.cylinder(cx + n[0] * sgn * reach, cy + n[1] * sgn * reach, 12, -10, 380, OWN + 'steel')
        faces = []
        for sgn in (1, -1):
            nn = (t[0] * sgn, t[1] * sgn, 0)
            right = (-nn[1], nn[0])
            faces.append(face_fit(nn, (cx + nn[0] * 6, cy + nn[1] * 6, 300), OWN + 'banner_' + label,
                                  (cx - right[0] * (reach + 12), cy - right[1] * (reach + 12)),
                                  (cx + right[0] * (reach + 12), cy + right[1] * (reach + 12)), 300, 375))
        for sgn in (1, -1):
            faces.append(face(plane((n[0] * sgn, n[1] * sgn, 0), (cx + n[0] * sgn * (reach + 12), cy + n[1] * sgn * (reach + 12), 300)),
                              OWN + 'steel'))
        faces.append(face(plane((0, 0, 1), (cx, cy, 375)), OWN + 'steel'))
        faces.append(face(plane((0, 0, -1), (cx, cy, 300)), OWN + 'steel'))
        self.brush(faces)

    def board(self, x, y, t, label, w=110, z0=60, z1=170):
        """A board on a post beside the road, facing along -t (the drivers coming along t): a texture
        q3r_school/<label> (256 x 128) on both broad sides."""
        n = (-t[1], t[0])
        self.cylinder(x, y, 6, -10, z0 + 4, OWN + 'steel')
        faces = []
        for sgn in (-1, 1):
            nn = (t[0] * sgn, t[1] * sgn, 0)
            right = (-nn[1], nn[0])
            faces.append(face_fit(nn, (x + nn[0] * 4, y + nn[1] * 4, z0), 'q3r_school/' + label,
                                  (x - right[0] * w, y - right[1] * w), (x + right[0] * w, y + right[1] * w), z0, z1,
                                  tw=256, th=128))
        for sgn in (-1, 1):
            faces.append(face(plane((n[0] * sgn, n[1] * sgn, 0), (x + n[0] * sgn * w, y + n[1] * sgn * w, z0)), OWN + 'steel'))
        faces.append(face(plane((0, 0, 1), (x, y, z1)), OWN + 'steel'))
        faces.append(face(plane((0, 0, -1), (x, y, z0)), OWN + 'steel'))
        self.brush(faces)

    def paint(self, x, y, t, along, across):
        """A white line on the ground (no collision)."""
        self.obox(x, y, t, along, across, -6, 1.5, OWN + 'paint')

    def cone_gate(self, x, y, t, width, target, inner=0):
        """Two cones `width` apart across t, and a trigger_tutorial between them that counts on its card;
        `inner` narrows the trigger on both sides (the car's own width: its middle must pass the gate)."""
        n = (-t[1], t[0])
        for sgn in (-1, 1):
            self.cone(x + n[0] * sgn * (width / 2 + 14), y + n[1] * sgn * (width / 2 + 14))
        self.trigger('trigger_tutorial', x, y, t, 24, width / 2 - inner, {'target': target})

    def spot(self, name, road, i, checkpoint):
        x, y, tx, ty = road[i]
        self.entity('target_position', (x, y, 48), targetname=name, checkpoint=checkpoint,
                    angle=f'{math.degrees(math.atan2(ty, tx)):.0f}')

    def card(self, name, station, title, text, flags=0, **keys):
        self.cards += 1
        if flags:
            keys['spawnflags'] = flags
        self.entity('target_tutorial', (64 + 32 * self.cards, 64, 700), targetname=name, station=station, title=title,
                    text=text, **keys)

    # ------------------------------------------------------------ entities
    def entity(self, classname, origin=None, brush=None, **keys):
        kv = {'classname': classname}
        if origin is not None:
            kv['origin'] = ' '.join(str(round(c)) for c in origin)
        kv.update({k: str(v) for k, v in keys.items()})
        self.ents.append('{\n' + '\n'.join(f'"{k}" "{v}"' for k, v in kv.items()) + ('\n' + brush if brush else '') + '\n}')

    def start(self, road, i):
        x, y, tx, ty = road[i]
        a = f'{math.degrees(math.atan2(ty, tx)):.0f}'
        for cls in ('info_player_start', 'info_player_deathmatch'):
            self.entity(cls, (x, y, 48), angle=a)
        self.entity('info_player_intermission', (x - tx * 600, y - ty * 600 + 300, 500), angles=f'25 {a} 0')

    def write(self, arena):
        head = f'// Generated by tools/maptools/{Path(__import__("sys").argv[0]).name}: a driving school lesson (grey)\n'
        world = {'classname': 'worldspawn', 'message': self.message, 'tutorialStations': str(self.stations),
                 **self.light}
        text = '{\n' + '\n'.join(f'"{k}" "{v}"' for k, v in world.items()) + '\n' + '\n'.join(self.world) + '\n}'
        (ROOT / 'baseq3r' / 'maps' / f'{self.map}.map').write_text(head + text + '\n' + '\n'.join(self.ents) + '\n',
                                                                    encoding='ascii')
        lines = ['{', f'\tmap "{self.map}"', '\tauthor "Q3Rally Team"', '\ttype "school"']
        lines += [f'\t{k} "{v}"' for k, v in arena.items()] + ['}', '']
        (ROOT / 'baseq3r' / 'scripts' / f'{self.map}.arena').write_text('\n'.join(lines), encoding='latin-1')


def board_textures(labels):
    """textures/q3r_school/<label>.jpg: white boards with a big black number and a red frame (256 x 128)."""
    from PIL import Image, ImageDraw, ImageFont
    out = ROOT / 'baseq3r' / 'textures' / 'q3r_school'
    out.mkdir(parents=True, exist_ok=True)
    path = str(ROOT / 'launcher' / 'assets' / 'fonts' / 'BarlowCondensed-Bold.ttf')
    for label in labels:
        im = Image.new('RGB', (256, 128), (236, 234, 228))
        d = ImageDraw.Draw(im)
        d.rectangle((0, 0, 255, 127), outline=(200, 30, 25), width=10)
        text = label.split('_')[-1].upper()
        size = 104
        while size > 40 and d.textlength(text, font=ImageFont.truetype(path, size)) > 216:
            size -= 4
        d.text((128, 66), text, font=ImageFont.truetype(path, size), fill=(20, 20, 20), anchor='mm')
        im.save(out / f'{label}.jpg', quality=92)


SURFACES = {
    # name: surfaceparm, base colour, speckle colours (the grey lessons' ground; grip from bg_physics.h)
    'asphalt': ('SURF_ASPHALT', (58, 58, 60), [(40, 40, 42), (80, 80, 82)]),
    'gravel': ('SURF_GRAVEL', (128, 118, 102), [(90, 84, 74), (170, 160, 140), (110, 100, 86)]),
    'sand': ('SURF_SAND', (214, 186, 132), [(196, 166, 114), (228, 204, 156)]),
    'wet': ('SURF_WET', (34, 38, 44), [(24, 28, 34), (70, 80, 92)]),
}


def surface_textures():
    """textures/q3r_school/s_<name>.jpg (speckled noise, 256 x 256) and their shaders in
    scripts/q3r_school.shader: asphalt, gravel, sand and a wet pad with their surfaceparms."""
    import random
    from PIL import Image, ImageFilter
    out = ROOT / 'baseq3r' / 'textures' / 'q3r_school'
    out.mkdir(parents=True, exist_ok=True)
    rng = random.Random(6)
    shaders = ['// Generated by tools/maptools/school_lib.py (surface_textures): the driving school\'s ground', '']
    for name, (parm, base, specks) in SURFACES.items():
        im = Image.new('RGB', (256, 256), base)
        px = im.load()
        for _ in range(9000 if name != 'wet' else 3000):
            x, y = rng.randrange(256), rng.randrange(256)
            c = rng.choice(specks)
            for dx, dy in ((0, 0), (1, 0), (0, 1)) if name == 'gravel' else ((0, 0),):
                px[(x + dx) % 256, (y + dy) % 256] = c
        im = im.filter(ImageFilter.SMOOTH)
        im.save(out / f's_{name}.jpg', quality=90)
        shaders += [f'textures/q3r_school/s_{name}', '{', f'\tqer_editorimage textures/q3r_school/s_{name}.jpg',
                    f'\tsurfaceparm {parm}', '\t{', f'\t\tmap textures/q3r_school/s_{name}.jpg', '\t\trgbGen identity',
                    '\t}', '\t{', '\t\tmap $lightmap', '\t\tblendFunc GL_DST_COLOR GL_ZERO', '\t\trgbGen identity',
                    '\t}', '}', '']
    shaders += look_textures()
    (ROOT / 'baseq3r' / 'scripts' / 'q3r_school.shader').write_text('\n'.join(shaders), encoding='ascii')


# Dry Lake Proving Ground: one day, a lesson a little later than the one before (make_school_sky.py has the
# skies; the sun here is the same). haze: q3r_haze, a ground haze only (a thin haze would cover the
# sky's lowest 20 degrees and the mountains); lut: the colour grading.
TIMES = {
    'morning': dict(sun='1 0.96 0.88 200 160 32', sky='110 4', haze='0.80 0.80 0.78 0 26000 0 900', lut='neutral'),
    'noon': dict(sun='1 1 0.95 230 120 66', sky='100 4', haze='0.86 0.86 0.84 0 22000 0 900', lut='vivid'),
    'afternoon': dict(sun='1 0.86 0.64 200 -60 24', sky='110 4', haze='0.88 0.80 0.66 0 24000 0 900', lut='warm'),
    'sunset': dict(sun='1 0.66 0.40 210 195 4', sky='150 3', haze='0.92 0.66 0.46 0 24000 0 900', lut='warm'),
}


def crack_texture(size, cells, seed, base, crack, rim, mottle=0.08):
    """A tiling dry-lake floor: polygons of dry clay with thin cracks, lighter curled edges and a soft
    mottling across the tile."""
    import numpy as np
    from scipy.spatial import cKDTree
    rng = np.random.default_rng(seed)
    pts = rng.random((cells, 2)) * size
    pts = np.concatenate([pts + (dx * size, dy * size) for dx in (-1, 0, 1) for dy in (-1, 0, 1)])
    yy, xx = np.mgrid[0:size, 0:size].astype(float)
    d, _ = cKDTree(pts).query(np.stack([xx.ravel(), yy.ravel()], -1), k=2)
    edge = (d[:, 1] - d[:, 0]).reshape(size, size)
    grain = rng.random((size, size))
    low = rng.random((8, 8))
    k = np.kron(low, np.ones((size // 8, size // 8)))
    for _ in range(3):                                   # soften the mottling (it tiles: roll, not pad)
        k = (k + np.roll(k, size // 16, 0) + np.roll(k, -size // 16, 0) + np.roll(k, size // 16, 1)
             + np.roll(k, -size // 16, 1)) / 5
    shade = (0.96 + 0.04 * grain) * (1 - mottle + 2 * mottle * k)
    img = np.array(base, float) * shade[..., None]
    rim_w = np.clip(1 - np.abs(edge - 3.0) / 2.0, 0, 1)[..., None]
    img = img * (1 - rim_w * 0.5) + np.array(rim, float) * rim_w * 0.5
    crack_w = np.clip(1 - edge / 1.3, 0, 1)[..., None]
    img = img * (1 - crack_w) + np.array(crack, float) * crack_w
    return np.clip(img, 0, 255).astype('uint8')


def asphalt_texture(size, seed):
    """Light grey asphalt with aggregate (the school's own; the grey lessons' s_asphalt was nearly black)."""
    import numpy as np
    rng = np.random.default_rng(seed)
    img = np.full((size, size, 3), 104.0) * (0.92 + 0.08 * rng.random((size, size)))[..., None]
    n = size * size // 6
    xs, ys = rng.integers(0, size, n), rng.integers(0, size, n)
    tone = rng.choice([62, 78, 132, 150, 168], n)
    img[ys, xs] = tone[:, None] * np.array([1.0, 1.0, 1.02])
    img = (img + np.roll(img, 1, 0) + np.roll(img, 1, 1)) / 3
    return np.clip(img, 0, 255).astype('uint8')


def target_texture(path):
    """A target board for the range (256 x 128): two sets of rings, red and black on white."""
    from PIL import Image, ImageDraw
    im = Image.new('RGB', (256, 128), (236, 234, 228))
    d = ImageDraw.Draw(im)
    for cx in (64, 192):
        for k, r in enumerate((54, 42, 30, 18, 7)):
            d.ellipse((cx - r, 64 - r, cx + r, 64 + r), fill=((200, 30, 25) if k % 2 else (24, 24, 24)) if k < 4
                      else (200, 30, 25), outline=(236, 234, 228), width=3)
    d.rectangle((0, 0, 255, 127), outline=(60, 60, 60), width=6)
    im.save(path, quality=92)


def tyre_texture(size):
    """Old tyres stacked: dark rubber bands (one tyre every 32 pixels), the treads lighter at the middle."""
    rng = np.random.default_rng(5)
    v = (np.arange(size) % 32) / 31.0
    profile = 0.55 + 0.45 * np.sin(np.pi * v) ** 0.6           # round sidewalls, dark seams between tyres
    img = np.full((size, size, 3), 74.0) * profile[:, None, None]
    img *= (0.9 + 0.1 * rng.random((size, size)))[..., None]
    tread = ((np.arange(size)[None, :] // 6) % 2) * (np.abs(v - 0.5) < 0.18)[:, None]
    img -= tread[..., None] * 8
    return np.clip(img, 0, 255).astype('uint8')


def normal_map(height, depth):
    """A tangent-space normal map from a grey image (dark = low), `depth` its relief."""
    gx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / 255 * depth
    gy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) / 255 * depth
    n = np.stack([-gx, gy, np.ones_like(gx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return ((n * 0.5 + 0.5) * 255 + 0.5).astype('uint8')


DECALS = {'rwy_09': '09'}      # painted on the ground: label -> text


def decal_texture(label, txt):
    """textures/q3r_school/<label>.tga: white painted characters with alpha, turned so that they read upright
    for a driver going +X over a decal() (image right = +X): 512 x 256."""
    from PIL import Image, ImageDraw, ImageFont
    path = str(ROOT / 'launcher' / 'assets' / 'fonts' / 'BarlowCondensed-Bold.ttf')
    im = Image.new('RGBA', (256, 512), (235, 235, 232, 0))
    d = ImageDraw.Draw(im)
    size = 400
    while size > 60 and d.textlength(txt, font=ImageFont.truetype(path, size)) > 236:
        size -= 8
    d.text((128, 256), txt, font=ImageFont.truetype(path, size), fill=(235, 235, 232, 255), anchor='mm')
    im.rotate(-90, expand=True).save(ROOT / 'baseq3r' / 'textures' / 'q3r_school' / f'{label}.tga')


def look_textures():
    """The dry lake's own textures and shaders: the floor (playa), the safety berms (berm), and a sky
    shader per time of day (sky_<time>, with the sun, haze and colour grading of TIMES)."""
    from PIL import Image
    out = ROOT / 'baseq3r' / 'textures' / 'q3r_school'
    Image.fromarray(crack_texture(1024, 2600, 3, (212, 196, 170), (172, 154, 130), (224, 210, 186))).save(
        out / 'playa.jpg', quality=90)
    Image.fromarray(crack_texture(256, 600, 9, (184, 164, 136), (150, 132, 110), (196, 178, 152), 0.15)).save(
        out / 'berm.jpg', quality=90)
    Image.fromarray(asphalt_texture(512, 4)).save(out / 'asphalt.jpg', quality=90)
    Image.fromarray(tyre_texture(256)).save(out / 'tyres.jpg', quality=90)
    target_texture(out / 'board_target.jpg')
    # own normal maps, nearly flat: the renderer's made ones turn the cracks into deep cobbles
    for name, depth in (('playa', 0.35), ('berm', 0.8), ('asphalt', 0.25), ('tyres', 1.2)):
        Image.fromarray(normal_map(np.asarray(Image.open(out / f'{name}.jpg').convert('L'), float), depth)).save(
            out / f'{name}_n.jpg', quality=92)
    shaders = []
    for label, txt in DECALS.items():
        decal_texture(label, txt)
        shaders += [f'textures/q3r_school/{label}', '{', f'\tqer_editorimage textures/q3r_school/{label}.tga',
                    '\tsurfaceparm nonsolid', '\tsurfaceparm nomarks', '\tsurfaceparm trans', '\tpolygonOffset', '\t{',
                    f'\t\tmap textures/q3r_school/{label}.tga', '\t\talphaFunc GE128', '\t\trgbGen identity', '\t}', '\t{',
                    '\t\tmap $lightmap', '\t\tblendFunc GL_DST_COLOR GL_ZERO', '\t\trgbGen identity', '\t\tdepthFunc equal',
                    '\t}', '}', '']
    for name in ('playa', 'berm', 'asphalt', 'tyres'):
        shaders += [f'textures/q3r_school/{name}', '{', f'\tqer_editorimage textures/q3r_school/{name}.jpg', '\t{',
                    f'\t\tmap textures/q3r_school/{name}.jpg', '\t\trgbGen identity', '\t}', '\t{',
                    '\t\tmap $lightmap', '\t\tblendFunc GL_DST_COLOR GL_ZERO', '\t\trgbGen identity', '\t}', '}', '']
    for name, t in TIMES.items():
        shaders += [f'textures/q3r_school/sky_{name}', '{', f'\tqer_editorimage env/q3r_school/{name}_ft.jpg',
                    '\tsurfaceparm sky', '\tsurfaceparm noimpact', '\tsurfaceparm nolightmap', '\tq3map_globaltexture',
                    f'\tq3map_sun {t["sun"]}', f'\tq3map_skylight {t["sky"]}',
                    f'\tq3gl2_sun {t["sun"]} 0.5', f'\tskyparms env/q3r_school/{name} - -',
                    f'\tq3r_haze {t["haze"]}', f'\tq3r_colorLut gfx/luts/{t["lut"]}', '}', '']
    return shaders

