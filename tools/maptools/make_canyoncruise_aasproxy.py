#!/usr/bin/env python3
"""Stand-in map for the bot AAS of Canyon Cruise (q3r_sk1).

The generated map is too heavy for bspc: the rock is made of large meshes, and the
river bed is made of about 9000 triangle prisms. bspc segfaults on it. Bots only need
the drivable ground and the walls, so this script writes a lighter copy:

  * all misc_model entities are dropped (the rock meshes are nonsolid; the walls
    the cars hit are the clip prisms, and those stay),
  * the triangle prisms of the river bed, the banks and the ford are rasterised on a
    GRID raster and rebuilt as axis-aligned boxes; heights are rounded up to STEP units,
    which is far below the bot step height.

Steps (paths relative to the repository root):

  python tools/maptools/make_canyoncruise_aasproxy.py
  q3map2 -game quake3 -fs_basepath . -fs_game baseq3r -bsp -meta -custinfoparms baseq3r/maps/q3r_sk1_aasproxy.map
  bspc -forcesidesvisible -optimize -bsp2aas baseq3r/maps/q3r_sk1_aasproxy.bsp
  python tools/maptools/make_aas_proxy.py --checksum baseq3r/maps/q3r_sk1_aasproxy.aas baseq3r/maps/q3r_sk1.bsp

The proxy files are build intermediates and are not committed.
"""
import math
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "baseq3r" / "maps" / "q3r_sk1.map"
DST = ROOT / "baseq3r" / "maps" / "q3r_sk1_aasproxy.map"
GRID = 32
STEP = 4
TERRAIN = ("q3r_canyoncruise/riverbed", "q3r_canyoncruise/shore", "q3r_dirt_grass/dirt02road04f")
POINT = re.compile(r"\(\s*([-\d.e]+)\s+([-\d.e]+)\s+([-\d.e]+)\s*\)")


def entities(text):
    out, buf, depth = [], [], 0
    for line in text.splitlines(True):
        t = line.strip()
        if t == "{":
            depth += 1
        buf.append(line)
        if t == "}":
            depth -= 1
            if depth == 0:
                out.append("".join(buf))
                buf = []
    return out


def split_brushes(ent):
    """(head text, [brush texts]) of an entity; brush texts include their braces."""
    lines = ent.splitlines(True)
    head, brushes, cur, depth = [], [], None, 0
    for line in lines:
        t = line.strip()
        if t == "{":
            depth += 1
            if depth == 2:
                cur = [line]
                continue
        if t == "}":
            depth -= 1
            if depth == 1 and cur is not None:
                cur.append(line)
                brushes.append("".join(cur))
                cur = None
                continue
        if cur is not None:
            cur.append(line)
        else:
            head.append(line)
    return head, brushes


def terrain_prism(brush):
    """Footprint triangle and top plane of a river terrain prism, or None."""
    faces = [l for l in brush.splitlines() if l.strip().startswith("(")]
    if len(faces) != 5 or any(f.count(")") < 3 for f in faces):
        return None
    top, foot = None, []
    for f in faces:
        tex = f.split(")")[3].split()[0]
        p = [tuple(map(float, m)) for m in POINT.findall(f)]
        if tex in TERRAIN:
            top = p
        elif tex == "common/caulk" and abs(p[1][0] - p[2][0]) < 1e-6 and abs(p[1][1] - p[2][1]) < 1e-6:
            foot.append((p[0][0], p[0][1]))
    if top is None or len(foot) != 3:
        return None
    a, b, c = top
    u = [b[i] - a[i] for i in range(3)]
    v = [c[i] - a[i] for i in range(3)]
    n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    if abs(n[2]) < 1e-6:
        return None
    zb = min(float(m[2]) for f in faces for m in POINT.findall(f))
    return foot, (n, a), zb


def inside(p, tri):
    (x1, y1), (x2, y2), (x3, y3) = tri
    d1 = (p[0] - x2) * (y1 - y2) - (x1 - x2) * (p[1] - y2)
    d2 = (p[0] - x3) * (y2 - y3) - (x2 - x3) * (p[1] - y3)
    d3 = (p[0] - x1) * (y3 - y1) - (x3 - x1) * (p[1] - y1)
    neg = d1 < -1e-6 or d2 < -1e-6 or d3 < -1e-6
    pos = d1 > 1e-6 or d2 > 1e-6 or d3 > 1e-6
    return not (neg and pos)


def box(x0, y0, x1, y1, z0, z1, tex):
    f = []
    f.append(f"( {x0} {y0} {z1} ) ( {x0} {y1} {z1} ) ( {x1} {y1} {z1} ) {tex} 0 0 0 0.5 0.5 0 0 0")
    f.append(f"( {x0} {y1} {z0} ) ( {x0} {y0} {z0} ) ( {x1} {y0} {z0} ) common/caulk 0 0 0 0.5 0.5 0 0 0")
    f.append(f"( {x0} {y0} {z1} ) ( {x0} {y0} {z0} ) ( {x0} {y1} {z0} ) common/caulk 0 0 0 0.5 0.5 0 0 0")
    f.append(f"( {x1} {y1} {z1} ) ( {x1} {y1} {z0} ) ( {x1} {y0} {z0} ) common/caulk 0 0 0 0.5 0.5 0 0 0")
    f.append(f"( {x1} {y0} {z1} ) ( {x1} {y0} {z0} ) ( {x0} {y0} {z0} ) common/caulk 0 0 0 0.5 0.5 0 0 0")
    f.append(f"( {x0} {y1} {z1} ) ( {x0} {y1} {z0} ) ( {x1} {y1} {z0} ) common/caulk 0 0 0 0.5 0.5 0 0 0")
    return "{\n" + "\n".join(f) + "\n}\n"


def rebuild(prisms):
    cells = {}
    zbot = math.floor(min(p[2] for p in prisms) / 8) * 8
    for foot, (n, a), _ in prisms:
        xs = [p[0] for p in foot]
        ys = [p[1] for p in foot]
        for i in range(math.floor(min(xs) / GRID), math.ceil(max(xs) / GRID)):
            for j in range(math.floor(min(ys) / GRID), math.ceil(max(ys) / GRID)):
                c = ((i + 0.5) * GRID, (j + 0.5) * GRID)
                if not inside(c, foot):
                    continue
                z = a[2] - (n[0] * (c[0] - a[0]) + n[1] * (c[1] - a[1])) / n[2]
                z = math.ceil(z / STEP) * STEP
                if cells.get((i, j), -1e9) < z:
                    cells[(i, j)] = z
    # runs along x, then merge identical runs along y
    runs = defaultdict(list)
    for j in sorted({j for _, j in cells}):
        row = sorted(i for i, jj in cells if jj == j)
        k = 0
        while k < len(row):
            i0, z = row[k], cells[(row[k], j)]
            k2 = k
            while k2 + 1 < len(row) and row[k2 + 1] == row[k2] + 1 and cells[(row[k2 + 1], j)] == z:
                k2 += 1
            runs[(i0, row[k2], z)].append(j)
            k = k2 + 1
    out = []
    for (i0, i1, z), js in runs.items():
        js.sort()
        s = 0
        while s < len(js):
            e = s
            while e + 1 < len(js) and js[e + 1] == js[e] + 1:
                e += 1
            out.append(box(i0 * GRID, js[s] * GRID, (i1 + 1) * GRID, (js[e] + 1) * GRID, zbot, z,
                           "q3r_canyoncruise/riverbed"))
            s = e + 1
    return out, len(cells)


def main():
    ents = entities(SRC.read_text())
    keep = [e for e in ents if '"misc_model"' not in e]
    head, brushes = split_brushes(keep[0])
    prisms, rest = [], []
    for b in brushes:
        t = terrain_prism(b)
        if t:
            prisms.append(t)
        else:
            rest.append(b)
    boxes, ncells = rebuild(prisms)
    head_txt = "".join(head).rstrip()
    assert head_txt.endswith("}")
    world = head_txt[:-1] + "".join(rest) + "".join(boxes) + "}\n"
    DST.write_text(world + "".join(keep[1:]))
    print(f"{len(ents) - len(keep)} models dropped, {len(prisms)} terrain prisms -> {len(boxes)} boxes ({ncells} cells)")


if __name__ == "__main__":
    sys.exit(main())
