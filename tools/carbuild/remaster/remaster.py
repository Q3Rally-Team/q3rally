#!/usr/bin/env python3
"""
Q3Rally: more detail for the low-poly car bodies, without remodelling them.

  1. smooth: every triangle is split in four, twice. A new point on an edge
     sits on the curve that the faces' normals describe (PN triangles), so
     rounded panels get rounder. Edges where the faces meet at an angle
     (CREASE degrees or more, a spoiler's edge, a sill) and open edges are
     split on the straight line and stay crisp. Shading normals are worked
     out again from the faces, within the same angle.
  2. round wheel arches: around each wheel (tag_wheel*) the outer side of the
     body is cut along a true circle that takes in the old, polygonal opening,
     and the arch liner (the well) is built again as a round tube from the
     cut edge inwards, closed by a wall on the inside.

Positions, texture coordinates and normals on the cut come from the old
triangles, so the skins, the Paintshop liveries and the dirt still fit.
Tags stay as they are.

usage: python3 remaster.py <car> [<car> ...]     (writes models/players/<car>/body.md3,
                                                  the original goes to /tmp/<car>_body_orig.md3
                                                  unless --out DIR is given)
       python3 remaster.py --in body.md3 --out out.md3 --car <car>
"""
import math
import os
import shutil
import sys

import numpy as np
import shapely
from shapely.geometry import Polygon

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, HERE)
import md3  # noqa: E402
import parts  # noqa: E402

ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
CARS = os.path.join(ROOT, "baseq3r", "models", "players")
XYZ = 1.0 / 64

CREASE = 40.0            # degrees: faces meeting at this angle or more keep a hard edge
PASSES = 2
ARC_SEGMENTS = 72        # segments of a full arch circle
NOT_BODY = ("int", "glass", "window", "lite", "plate", "driver", "under", "well", "recess", "light", "mirror")
# what the arch cut leaves alone (the underbody's outer sides are cut too)
NOT_CUT = ("int", "glass", "window", "lite", "plate", "driver", "well", "recess", "light", "mirror", "liner",
           "exhaust", "steer")
LINER = "b_liner"
LEGACY = {"alpine"}
# wider track: the wheels' distance from the middle (tag_wheel* y). Only the
# look: the physics put every car's wheels at WHEEL_RIGHT (bg_physics.h)
TRACK = {"gremlin": 17.6}
# arches left as they are: wheels standing free of the body (reaper), or
# openings whose shape is the design (sidepipe's and raptor's flares,
# macdaddy's half moons); these only get the smoothing and the parts
NO_ARCHES = {"reaper", "sidepipe", "raptor", "macdaddy"}
# single axles left as they are: the gravelord's rear wheels sit behind skirts
NO_ARCHES_AXLE = {("gravelord", "r")}
# made before the opening search also looked level from the hub and before
# the later clean-ups round the arch (PR #1694); kept that way so they
# rebuild the same
NO_SCAN = {"mini", "viper", "murcielago", "roadster"}


# ---------------------------------------------------------------- model io
class Surf:
    def __init__(self, name, flags, shaders, P, N, st, tris):
        self.name, self.flags, self.shaders = name, flags, shaders
        self.P = np.asarray(P, float).reshape(-1, 3)
        self.N = np.asarray(N, float).reshape(-1, 3)
        self.st = np.asarray(st, float).reshape(-1, 2)
        self.tris = np.asarray(tris, np.int64).reshape(-1, 3)


def load(path):
    m = md3.load(path)
    if len(m.frames) != 1:
        raise SystemExit("%s: %d frames, only one is supported" % (path, len(m.frames)))
    surfs = []
    for s in m.surfs:
        fr = np.array(s.frames[0], dtype=np.int64).reshape(-1, 4)
        N = np.array([md3.dec_normal(int(n)) for n in fr[:, 3]]).reshape(-1, 3)
        surfs.append(Surf(s.name, s.flags, s.shaders, fr[:, :3] * XYZ, N, s.st, s.tris))
    return m, surfs


def save(m, surfs, path):
    out = []
    for s in surfs:
        q = md3.Surf()
        q.name, q.flags, q.shaders = s.name, s.flags, s.shaders
        q.tris = [list(map(int, t)) for t in s.tris]
        q.st = [[float(a), float(b)] for a, b in s.st]
        P = np.clip(np.round(s.P / XYZ), -32768, 32767).astype(int)
        q.frames = [[[int(p[0]), int(p[1]), int(p[2]), md3.enc_normal(*n)] for p, n in zip(P, s.N)]]
        out.append(q)
    m.surfs = out
    allP = np.concatenate([s.P for s in surfs])
    fr = m.frames[0]
    fr[0:3] = list(allP.min(0))
    fr[3:6] = list(allP.max(0))
    fr[9] = float(np.max(np.linalg.norm(allP - np.array(fr[6:9]), axis=1)))
    md3.save(m, path)


def face_normals(P, T):
    # md3 triangles are clockwise seen from outside
    n = np.cross(P[T[:, 2]] - P[T[:, 0]], P[T[:, 1]] - P[T[:, 0]])
    a = np.linalg.norm(n, axis=1)
    return n / np.maximum(a, 1e-12)[:, None], a * 0.5


# ---------------------------------------------------------------- smoothing
def weld_keys(surfs):
    """one integer id per distinct position over the whole model"""
    allP = np.concatenate([s.P for s in surfs])
    q = np.round(allP / (XYZ * 0.5)).astype(np.int64)
    _, ids = np.unique(q, axis=0, return_inverse=True)
    ids = ids.ravel()
    out, o = [], 0
    for s in surfs:
        out.append(ids[o:o + len(s.P)])
        o += len(s.P)
    return out


def corner_normals(surfs, keys):
    """shading normal per triangle corner: the faces around the point that are
    within CREASE degrees of this face, area weighted"""
    cosc = math.cos(math.radians(CREASE))
    F, A, K = [], [], []
    for s, k in zip(surfs, keys):
        n, a = face_normals(s.P, s.tris)
        F.append(n)
        A.append(a)
        K.append(k[s.tris])
    F, A, K = np.concatenate(F), np.concatenate(A), np.concatenate(K)
    around = {}
    for f in range(len(K)):
        for c in range(3):
            around.setdefault(int(K[f, c]), []).append(f)
    CN = np.zeros((len(K), 3, 3))
    for f in range(len(K)):
        for c in range(3):
            fs = np.array(around[int(K[f, c])])
            ok = fs[(F[fs] @ F[f]) >= cosc]
            v = (F[ok] * A[ok][:, None]).sum(0)
            l = np.linalg.norm(v)
            CN[f, c] = v / l if l > 1e-12 else F[f]
    return F, K, CN


def smooth_pass(surfs):
    keys = weld_keys(surfs)
    F, K, CN = corner_normals(surfs, keys)
    cosc = math.cos(math.radians(CREASE))
    # every edge of the model: the faces on it and the corner normals at its ends
    edges = {}
    for f in range(len(K)):
        for c in range(3):
            a, b = int(K[f, c]), int(K[f, (c + 1) % 3])
            if a == b:
                continue
            key = (a, b) if a < b else (b, a)
            na, nb = (CN[f, c], CN[f, (c + 1) % 3]) if a < b else (CN[f, (c + 1) % 3], CN[f, c])
            edges.setdefault(key, []).append((f, na, nb))
    pos = {}
    for s, k in zip(surfs, keys):
        for i, kk in enumerate(k):
            pos[int(kk)] = s.P[i]
    mid = {}
    for key, occ in edges.items():
        p1, p2 = pos[key[0]], pos[key[1]]
        m = (p1 + p2) * 0.5
        if len(occ) == 2 and F[occ[0][0]] @ F[occ[1][0]] >= cosc:
            n1 = occ[0][1] + occ[1][1]
            n2 = occ[0][2] + occ[1][2]
            n1 /= max(np.linalg.norm(n1), 1e-12)
            n2 /= max(np.linalg.norm(n2), 1e-12)
            w12 = (p2 - p1) @ n1
            w21 = (p1 - p2) @ n2
            m = m - (w12 * n1 + w21 * n2) / 8.0
        mid[key] = m
    out = []
    for s, k in zip(surfs, keys):
        P, st = list(s.P), list(s.st)
        local = {}
        tris = []
        for t in s.tris:
            ids = []
            for a, b in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])):
                e = (min(a, b), max(a, b))
                if e not in local:
                    ka, kb = int(k[a]), int(k[b])
                    key = (ka, kb) if ka < kb else (kb, ka)
                    local[e] = len(P)
                    P.append(mid[key] if ka != kb else s.P[a])
                    st.append((s.st[a] + s.st[b]) * 0.5)
                ids.append(local[e])
            m01, m12, m20 = ids
            v0, v1, v2 = t
            tris += [[v0, m01, m20], [m01, v1, m12], [m20, m12, v2], [m01, m12, m20]]
        out.append(Surf(s.name, s.flags, s.shaders, P, np.zeros((len(P), 3)), st, tris))
    return out


def reshade(surfs):
    """vertex normals from the faces (within CREASE); a vertex used by corners
    with different normals is split"""
    keys = weld_keys(surfs)
    F, K, CN = corner_normals(surfs, keys)
    out, o = [], 0
    for s in surfs:
        cn = CN[o:o + len(s.tris)]
        o += len(s.tris)
        P, N, st, tris, seen = [], [], [], [], {}
        for f, t in enumerate(s.tris):
            nt = []
            for c in range(3):
                v = int(t[c])
                n = cn[f, c]
                key = (v, tuple(np.round(n * 64).astype(int)))
                if key not in seen:
                    seen[key] = len(P)
                    P.append(s.P[v])
                    N.append(n)
                    st.append(s.st[v])
                nt.append(seen[key])
            tris.append(nt)
        out.append(Surf(s.name, s.flags, s.shaders, P, N, st, tris))
    return out


# ---------------------------------------------------------------- arches
def is_body(s):
    return not any(w in s.name.lower() for w in NOT_BODY)


def is_cut(s, legacy):
    if legacy:                      # how the Alpine was made (PR #1693): keep it reproducible
        return is_body(s)
    return not any(w in s.name.lower() for w in NOT_CUT)


def opening(surfs, cx, cz, side, y_split, r, legacy, scan=True):
    """points on the edge of the old wheel opening, seen from the side: rays
    from the hub to the first bit of outer body side they meet"""
    from PIL import Image, ImageDraw
    k = 12.0                                         # pixels per unit
    w = 2.0 * r
    img = Image.new("L", (int(2 * w * k) + 1, int(2 * w * k) + 1), 0)
    d = ImageDraw.Draw(img)
    covered_z = []
    for s in surfs:
        if not is_cut(s, legacy) or not len(s.tris):
            continue
        fn, _ = face_normals(s.P, s.tris)
        cen = s.P[s.tris].mean(1)
        sel = (cen[:, 1] * side > y_split) & (fn[:, 1] * side > 0.2)
        for t in s.tris[sel]:
            q = s.P[t][:, [0, 2]]
            if np.abs(q[:, 0] - cx).min() > 2 * w:
                continue
            d.polygon([((x - cx + w) * k, (cz + w - z) * k) for x, z in q], fill=255)
            covered_z.append(q[:, 1].min())
    if not covered_z:
        return np.zeros((0, 2))
    m = np.array(img) > 0
    rows = np.where(m.any(1))[0]
    z_low = cz + w - rows.max() / k                  # the lowest body side here
    pts = []
    for a in np.linspace(-0.3 * math.pi, 1.3 * math.pi, 160):
        for rad in np.arange(0.3 * r, 1.7 * r, 1 / k):
            x, z = cx + rad * math.cos(a), cz + rad * math.sin(a)
            if z < z_low:
                break
            i, j = int((cz + w - z) * k), int((x - cx + w) * k)
            if 0 <= i < m.shape[0] and 0 <= j < m.shape[1] and m[i, j]:
                pts.append((x, z))
                break
    # and level to both sides, from the sills up to the hub: the rays above
    # miss the lower corners of an opening that reaches down past the hub
    reach = max((abs(x - cx) for x, _ in pts), default=0.0) + 0.3 * r
    for z in np.linspace(z_low + 0.05, cz, 8):
        if not scan:
            break
        for sgn in (-1.0, 1.0):
            for rad in np.arange(0.3 * r, 1.7 * r, 1 / k):
                x = cx + sgn * rad
                i, j = int((cz + w - z) * k), int((x - cx + w) * k)
                if 0 <= i < m.shape[0] and 0 <= j < m.shape[1] and m[i, j]:
                    if rad <= reach:        # not a sill further along
                        pts.append((x, z))
                    break
    return np.array(pts).reshape(-1, 2)


def wheel_size(car, legacy=False):
    """tyre radius and half its width (wheel.md3: axle along x)"""
    w = md3.load(os.path.join(CARS, car, "wheel.md3"))
    V = np.concatenate([np.array(s.frames[0])[:, :3] for s in w.surfs]) * XYZ
    return float(V[:, 2].max()), float(V[:, 1 if legacy else 0].max())


def lift(tri3, st3, n3, pts2):
    """points (x, z) in the projection of a triangle -> 3D point, st, normal on it"""
    a, b, c = tri3[:, [0, 2]]
    M = np.array([b - a, c - a]).T
    uv = np.linalg.solve(M, (pts2 - a).T).T
    w = np.c_[1 - uv.sum(1), uv]
    P = w @ tri3
    st = w @ st3
    N = w @ n3
    N /= np.maximum(np.linalg.norm(N, axis=1), 1e-12)[:, None]
    return P, st, N


def round_arches(surfs, tags, car, log, legacy=False):
    r, half = wheel_size(car, legacy)
    wells = [s for s in surfs if "well" in s.name.lower()]
    if not wells and not legacy:
        wells = [Surf(LINER, 0, [("models/carparts/liner", 0)], np.zeros((0, 3)), np.zeros((0, 3)),
                      np.zeros((0, 2)), np.zeros((0, 3)))]
        surfs.append(wells[0])
    made = [s for s in wells if s.name == LINER]
    ring = np.linspace(0, 2 * math.pi, ARC_SEGMENTS, endpoint=False)
    for tname, origin in tags:
        if not tname.startswith("tag_wheel") or car in NO_ARCHES or (car, tname[9:10]) in NO_ARCHES_AXLE:
            continue
        cx, cy, cz = origin
        side = 1.0 if cy > 0 else -1.0
        y_split = abs(cy) - half * 0.6
        if not legacy:
            # the outer skin next to the wheel: only faces close to it count
            # as body side (some cars have a flat plate further in, behind
            # the wheel, that must stay)
            ys = []
            for s in surfs:
                if not is_cut(s, legacy) or not len(s.tris):
                    continue
                fn, _ = face_normals(s.P, s.tris)
                v = s.P[s.tris]
                c = v.mean(1)
                near = (np.abs(c[:, 0] - cx) < 1.6 * r) & (c[:, 2] > cz - r) & (c[:, 2] < cz + 1.6 * r) & (fn[:, 1] * side > 0.5)
                ys += list((v[near][:, :, 1] * side).max(1))
            if ys:
                y_split = max(y_split, float(np.percentile(ys, 90)) - max(1.5, half * 0.6))
        # the old opening: the outer ends of the old liner, or else the open
        # edges of the body side next to the wheel
        hole = []
        y_in = abs(cy) - half - 1.5
        for s in wells:
            near = (np.abs(s.P[:, 0] - cx) < 2.2 * r) & (s.P[:, 1] * side > 0)
            if near.any():
                yy = s.P[near, 1] * side
                y_in = float(yy.min())
                outer = near & (s.P[:, 1] * side > y_split)
                hole.append(s.P[outer])
        hole = np.concatenate(hole) if hole else np.zeros((0, 3))
        if len(hole):
            hx, hz = hole[:, 0], hole[:, 2]
        else:
            o = opening(surfs, cx, cz, side, y_split, r, legacy, scan=car not in NO_SCAN)
            if not len(o):
                log.append("%s: no opening found, left as it is" % tname)
                continue
            hx, hz = o[:, 0], o[:, 1]
        dx, dz = hx - cx, hz - cz
        best = None
        for d in np.linspace(0, 0.45 * r, 46):
            R = max(float(np.sqrt(dx ** 2 + (dz + d) ** 2).max()) + 0.02, r + 0.6 + d)
            if best is None or R < best[0] - 1e-6:
                best = (R, d)
        R, d = best
        ccz = cz - d
        circle = Polygon(np.c_[cx + R * np.cos(ring), ccz + R * np.sin(ring)])
        arc = []          # (angle key, 3D point) on the cut
        for s in surfs:
            if not is_cut(s, legacy) or not len(s.tris):
                continue
            fn, area = face_normals(s.P, s.tris)
            cen = s.P[s.tris].mean(1)
            P, N, st = list(s.P), list(s.N), list(s.st)
            if not legacy:
                # an old liner or wheel well inside the new arch goes: all of
                # it inside the circle, between the inner wall and the side
                inside = np.hypot(s.P[s.tris][:, :, 0] - cx, s.P[s.tris][:, :, 2] - ccz).max(1) < R - 0.02
                if car not in NO_SCAN:
                    # also the old liner's faces reaching out past the circle at the sills
                    cen2 = s.P[s.tris].mean(1)
                    # (not the body side itself, which the cut below trims)
                    skin = (cen2[:, 1] * side > y_split) & (fn[:, 1] * side > 0.2)
                    inside |= ((np.hypot(cen2[:, 0] - cx, cen2[:, 2] - ccz) < R - 0.02) & (cen2[:, 2] > ccz - 0.3 * R)
                               & ~skin)
                between = (s.P[s.tris][:, :, 1] * side).min(1) > y_in + 0.4
                if car not in NO_SCAN:
                    between = cen2[:, 1] * side > y_in + 0.4
                old = inside & between & (fn[:, 2] > -0.7)
                if old.any():
                    s.tris = s.tris[~old]
                    fn, cen, area = fn[~old], cen[~old], area[~old]
            keep, add = [], []
            for f, t in enumerate(s.tris):
                tri3 = s.P[t]
                lip = False
                if not (cen[f, 1] * side > y_split and fn[f, 1] * side > 0.2
                        and np.abs(tri3[:, 0] - cx).min() < R + 30 and tri3[:, 2].min() < ccz + R):
                    # the body side's lip turning in at the old opening (not
                    # facing out): it would stick out into the new arch
                    lip = (not legacy and car not in NO_SCAN and cen[f, 1] * side > y_split and fn[f, 1] * side > -0.5
                           and np.hypot(tri3[:, 0] - cx, tri3[:, 2] - ccz).min() < R)
                    if not lip:
                        keep.append(t)
                        continue
                tri2 = Polygon(tri3[:, [0, 2]])
                if lip and (not tri2.is_valid or tri2.area < 0.15 * area[f]):
                    if math.hypot(cen[f, 0] - cx, cen[f, 2] - ccz) >= R:
                        keep.append(t)
                    continue
                if not tri2.is_valid or tri2.area < 1e-9 or not tri2.intersects(circle):
                    keep.append(t)
                    continue
                rest = tri2.difference(circle)
                if rest.is_empty:
                    continue
                if rest.area > tri2.area * (1 - 1e-9):
                    keep.append(t)
                    continue
                for tr in shapely.constrained_delaunay_triangles(rest).geoms:
                    q = np.array(tr.exterior.coords)[:3]
                    if Polygon(q).area < 1e-7:
                        continue
                    p3, s3, n3 = lift(tri3, s.st[t], s.N[t], q)
                    base = len(P)
                    P += list(p3)
                    st += list(s3)
                    N += list(n3)
                    nt = [base, base + 1, base + 2]
                    # same winding as the face it came from
                    fnn = np.cross(p3[2] - p3[0], p3[1] - p3[0])
                    if fnn @ fn[f] < 0:
                        nt = [base, base + 2, base + 1]
                    add.append(nt)
                    for p in p3:
                        if abs(math.hypot(p[0] - cx, p[2] - ccz) - R) < 1e-3:
                            arc.append(p)
            s.P, s.N, s.st = np.array(P), np.array(N), np.array(st)
            s.tris = np.array(keep + add, np.int64).reshape(-1, 3)
            compact(s)
        if not arc:
            log.append("%s: nothing cut" % tname)
            continue
        # the arch, from the front end round the top to the rear end
        arc = np.array(arc)
        ang = (np.arctan2(arc[:, 2] - ccz, arc[:, 0] - cx) + math.pi / 2) % (2 * math.pi)
        arc = arc[np.argsort(ang)]
        q = np.round(arc / (XYZ * 0.5)).astype(np.int64)
        _, first = np.unique(q, axis=0, return_index=True)
        arc = arc[np.sort(first)]
        if not legacy and car not in NO_SCAN:
            # one edge round the arch: where the cut went through more than
            # one layer of body side, keep the outer one (points well inside
            # both their neighbours belong to a layer behind)
            while len(arc) > 2:
                y = arc[:, 1] * side
                hi = np.maximum(np.r_[y[0], y[:-1]], np.r_[y[1:], y[-1]])
                drop = y < hi - 0.6
                if not drop.any():
                    break
                arc = arc[~drop]
        liner(made[0] if made else wells[0], arc, cx, ccz, (y_in + 0.3) * side, side)
        # the old liner of this wheel goes
        for s in wells:
            if s.name == LINER or not len(s.tris):
                continue
            cen = s.P[s.tris].mean(1)
            gone = (np.abs(cen[:, 0] - cx) < R + 3) & (cen[:, 1] * side > 0) & (s.tris.max(1) < s.n_old)
            s.tris = s.tris[~gone]
            compact(s)
        log.append("%s: arch r %.2f (tyre %.2f), centre %.2f below the hub, %d points" % (tname, R, r, d, len(arc)))
    for s in wells:
        s.n_old = len(s.P)


def compact(s):
    used, inv = np.unique(s.tris, return_inverse=True)
    n_old = getattr(s, "n_old", len(s.P))
    s.n_old = int((used < n_old).sum())
    s.P, s.N, s.st = s.P[used], s.N[used], s.st[used]
    s.tris = inv.reshape(-1, 3)


def liner(s, arc, cx, ccz, y_in, side):
    """a round arch liner from the cut edge to y_in, and a wall closing it there"""
    st0 = s.st.mean(0) if len(s.st) else np.zeros(2)
    if not hasattr(s, "n_old"):
        s.n_old = len(s.P)
    n = len(arc)
    inner = arc.copy()
    inner[:, 1] = y_in
    towards = np.c_[cx - arc[:, 0], np.zeros(n), ccz - arc[:, 2]]
    towards /= np.maximum(np.linalg.norm(towards, axis=1), 1e-12)[:, None]
    base = len(s.P)
    P = np.concatenate([s.P, arc, inner])
    N = np.concatenate([s.N, towards, towards])
    tris = []
    for i in range(n - 1):
        a, b, c, d = base + i, base + i + 1, base + n + i, base + n + i + 1
        for t in ([a, b, c], [b, d, c]):
            fnn = np.cross(P[t[2]] - P[t[0]], P[t[1]] - P[t[0]])
            mid = P[t].mean(0)
            if fnn @ np.array([cx - mid[0], 0, ccz - mid[2]]) < 0:
                t = [t[0], t[2], t[1]]
            tris.append(t)
    # the wall: a fan over the inner edge, facing out of the car
    wall0 = len(P)
    centre = np.array([[cx, y_in, inner[:, 2].min()]])
    P = np.concatenate([P, inner, centre])
    N = np.concatenate([N, np.tile([0.0, side, 0.0], (n + 1, 1))])
    for i in range(n - 1):
        t = [wall0 + i, wall0 + i + 1, wall0 + n]
        fnn = np.cross(P[t[2]] - P[t[0]], P[t[1]] - P[t[0]])
        if fnn[1] * side < 0:
            t = [t[0], t[2], t[1]]
        tris.append(t)
    s.P, s.N = P, N
    s.st = np.concatenate([s.st, np.tile(st0, (len(P) - len(s.st), 1))])
    s.tris = np.concatenate([s.tris, np.array(tris, np.int64)])


# ---------------------------------------------------------------- main
def remaster(src, dst, car):
    m, surfs = load(src)
    names = {s.name for s in surfs}
    before = sum(len(s.tris) for s in surfs)
    for _ in range(PASSES):
        surfs = smooth_pass(surfs)
    surfs = reshade(surfs)
    log = []
    if car in TRACK:
        for fr in m.tags:
            for t in fr:
                if t[0].startswith("tag_wheel"):
                    t[1][1] = math.copysign(TRACK[car], t[1][1])
    tags = [(t[0], t[1]) for t in m.tags[0]]
    round_arches(surfs, tags, car, log, legacy=car in LEGACY)
    surfs = [s for s in surfs if len(s.tris) or s.name in names]
    surfs = parts.add_parts(surfs, car, Surf, log, tags)
    after = sum(len(s.tris) for s in surfs)
    for s in surfs:
        if len(s.P) > 9999 or len(s.tris) > 19999:
            raise SystemExit("%s: surface %s too big (%d verts, %d tris)" % (car, s.name, len(s.P), len(s.tris)))
    save(m, surfs, dst)
    print("%s: %d -> %d triangles" % (car, before, after))
    for line in log:
        print("   " + line)
    return {s.name: s.shaders[0][0] for s in surfs if s.name not in names}


def main():
    args = sys.argv[1:]
    if "--in" in args:
        remaster(args[args.index("--in") + 1], args[args.index("--out") + 1], args[args.index("--car") + 1])
        return
    for car in args:
        body = os.path.join(CARS, car, "body.md3")
        keep = "/tmp/%s_body_orig.md3" % car
        if not os.path.exists(keep):
            shutil.copy(body, keep)
        new = remaster(keep, body, car)
        n = parts.update_skins(os.path.join(CARS, car), new)
        if n:
            print("   new surfaces named in %d skins" % n)


if __name__ == "__main__":
    main()
