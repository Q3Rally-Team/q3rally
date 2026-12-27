#!/usr/bin/env python3
"""Levels of detail for the car bodies.

    python3 tools/carbuild/lod.py [car ...]        (no car: every car)

Writes models/players/<car>/body_1.md3 and body_2.md3 next to body.md3. The
renderer loads them by itself and picks one by the car's size on the screen
(R_ComputeLOD; r_lodbias shifts it), so at the chase camera and in the garage
a car is always body.md3.

The whole body is simplified as one mesh with meshoptimizer: vertices of
different surfaces at the same spot count as one, so the seams between body,
glass, lights and trim stay closed, and every surface keeps its name and
shaders (the skins still fit). The simplifier only drops vertices, it does
not move them, so the kept ones keep their texture coordinates and normals.
Cars under MIN_TRIS triangles get no LODs: there is little to win.

Needs: pip install meshoptimizer numpy
"""
import os
import sys

import ctypes
import re

import numpy as np
import meshoptimizer.simplifier as _mos

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import md3  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baseq3r', 'models', 'players')

_lib = _mos.lib
_P = ctypes.c_void_p
_lib.meshopt_simplifyWithAttributes.argtypes = [
    _P, _P, ctypes.c_size_t, _P, ctypes.c_size_t, ctypes.c_size_t, _P, ctypes.c_size_t, _P, ctypes.c_size_t,
    _P, ctypes.c_size_t, ctypes.c_float, ctypes.c_uint, _P]
_lib.meshopt_simplifyWithAttributes.restype = ctypes.c_size_t


LIGHTS = re.compile(r'light|lite|lamp', re.I)
PRUNE = 8  # meshopt_SimplifyPrune: drop small loose parts


def simplify_with_attributes(dest, idx, pos, att, weights, lock, target, error, options):
    return _lib.meshopt_simplifyWithAttributes(
        dest.ctypes.data, idx.ctypes.data, len(idx), pos.ctypes.data, len(pos), pos.strides[0],
        att.ctypes.data, att.strides[0], weights.ctypes.data, len(weights), lock.ctypes.data,
        target, error, options, None)


MIN_TRIS = 4000
# (share of the triangles to aim for, the largest error allowed relative to
# the size of the car): whichever comes first
# and whether small loose parts (bolts, badges) may go
LODS = ((0.40, 0.004, False), (0.15, 0.015, True))
# keep at least this many triangles of a surface (small lights, badges)
MIN_SURF_TRIS = 12


def decode_normals(frame):
    n = np.array([v[3] for v in frame], dtype=np.float64)
    lat = ((n.astype(np.int64) >> 8) & 255) * (2 * np.pi / 255)
    lng = (n.astype(np.int64) & 255) * (2 * np.pi / 255)
    return np.stack([np.cos(lat) * np.sin(lng), np.sin(lat) * np.sin(lng), np.cos(lng)], 1)


def reduce(model, only, share, error, options):
    """The triangles of the surfaces in `only`, simplified: one list per
    surface, of vertex numbers counted over the whole model."""
    # Doubled triangles (a back side, an overlay surface on top of the body)
    # would make the mesh non-manifold and stop the simplifier: simplify the
    # first copy only and lay the copies again over what is left of it.
    starts = np.cumsum([0] + [len(s.st) for s in model.surfs])
    weld = {}
    wid = [weld.setdefault(tuple(v[:3]), len(weld)) for s in model.surfs for v in s.frames[0]]
    first, keep = {}, []
    vmap, flip = {}, {}  # (surface, copy's surface) -> {vertex: copy's vertex}, reversed
    for si, s in enumerate(model.surfs):
        if si not in only:
            continue
        for t in s.tris:
            g = [int(starts[si]) + k for k in t]
            key = frozenset(wid[k] for k in g)
            if len(key) < 3:
                continue  # degenerate
            if key not in first:
                first[key] = g
                keep.append(g)
                continue
            src = first[key]
            pair = (int(np.searchsorted(starts, src[0], side='right') - 1), si)
            m = vmap.setdefault(pair, {})
            by_pos = {wid[k]: k for k in g}
            for k in src:
                m.setdefault(k, by_pos[wid[k]])
            a = [wid[k] for k in src]
            flip[pair] = [wid[k] for k in g] not in (a, a[1:] + a[:1], a[2:] + a[:2])
    pos = np.ascontiguousarray(np.vstack([np.array([v[:3] for v in s.frames[0]], dtype=np.float32)
                                          for s in model.surfs]))
    att = np.ascontiguousarray(np.vstack([np.hstack([np.array(s.st, dtype=np.float32),
                                                     decode_normals(s.frames[0]).astype(np.float32)])
                                          for s in model.surfs]))
    idx = np.ascontiguousarray(np.array(keep, dtype=np.uint32).reshape(-1))
    # every surface keeps a few triangles: lock the vertices of tiny surfaces
    lock = np.zeros(len(pos), dtype=np.uint8)
    for si, s in enumerate(model.surfs):
        if len(s.tris) <= MIN_SURF_TRIS:
            lock[starts[si]:starts[si + 1]] = 1
    # only the vertices of the first copies: the simplifier treats any other
    # vertex at the same spot as a seam it must not move
    used = np.unique(idx)
    local = np.zeros(len(pos), dtype=np.uint32)
    local[used] = np.arange(len(used), dtype=np.uint32)
    idx = np.ascontiguousarray(local[idx])
    pos, att, lock = (np.ascontiguousarray(x[used]) for x in (pos, att, lock))
    dest = np.zeros(len(idx), dtype=np.uint32)
    target = int(len(idx) * share) // 3 * 3
    weights = np.array([0.6, 0.6, 0.3, 0.3, 0.3], dtype=np.float32)
    n = simplify_with_attributes(dest, idx, pos, att, weights, lock, target, error, options)
    tris = used[dest[:n]].reshape(-1, 3).astype(np.int64)
    # hand the triangles back to their surfaces (a collapse never crosses
    # surfaces: a vertex only moves onto a neighbour in its own triangles)
    surf_of = np.searchsorted(starts, tris, side='right') - 1
    assert (surf_of == surf_of[:, :1]).all(), 'a triangle across surfaces'
    surf_of = surf_of[:, 0]
    per = [tris[surf_of == si].tolist() for si in range(len(model.surfs))]
    for (a, b), m in vmap.items():
        for t in list(per[a]):
            if all(k in m for k in t):
                c = [m[k] for k in t]
                per[b].append(c[::-1] if flip[(a, b)] else c)
    return per


def simplify(model, share, error, prune):
    lights = {i for i, s in enumerate(model.surfs) if LIGHTS.search(s.name)}
    rest = set(range(len(model.surfs))) - lights
    if prune and lights:
        # small loose parts may go, but not the lamps: they glow
        per = reduce(model, rest, share, error, PRUNE)
        for si, t in enumerate(reduce(model, lights, share, error, 0)):
            per[si] += t
    else:
        per = reduce(model, rest | lights, share, error, PRUNE if prune else 0)
    starts = np.cumsum([0] + [len(s.st) for s in model.surfs])
    out = md3.Model()
    out.name, out.flags, out.frames, out.tags = model.name, model.flags, model.frames, model.tags
    out.surfs = []
    for si, s in enumerate(model.surfs):
        t = np.array(per[si], dtype=np.int64).reshape(-1, 3) - starts[si]
        assert t.size == 0 or (t.min() >= 0 and t.max() < len(s.st)), s.name
        if t.size == 0:  # keep the surface (its name and shaders), as it was
            t = np.array(s.tris, dtype=np.int64)
        used = np.unique(t)
        remap = np.full(len(s.st), -1, dtype=np.int64)
        remap[used] = np.arange(len(used))
        ns = md3.Surf()
        ns.name, ns.flags, ns.shaders = s.name, s.flags, s.shaders
        ns.st = [s.st[i] for i in used]
        ns.frames = [[f[i] for i in used] for f in s.frames]
        ns.tris = remap[t].tolist()
        out.surfs.append(ns)
    return out


def tri_count(model):
    return sum(len(s.tris) for s in model.surfs)


def build(car):
    path = os.path.join(ROOT, car, 'body.md3')
    if not os.path.exists(path):
        return
    model = md3.load(path)
    total = tri_count(model)
    lods = [os.path.join(ROOT, car, 'body_%d.md3' % i) for i in (1, 2)]
    if total < MIN_TRIS:
        for p in lods:
            if os.path.exists(p):
                os.remove(p)
        print('%-12s %6d  (no LODs)' % (car, total))
        return
    counts = []
    for (share, error, prune), p in zip(LODS, lods):
        lod = simplify(model, share, error, prune)
        md3.save(lod, p)
        counts.append(tri_count(lod))
    print('%-12s %6d -> %6d -> %6d' % (car, total, counts[0], counts[1]))


def main():
    cars = sys.argv[1:] or sorted(d for d in os.listdir(ROOT) if os.path.isdir(os.path.join(ROOT, d)))
    for car in cars:
        build(car)


if __name__ == '__main__':
    main()
