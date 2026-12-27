#!/usr/bin/env python3
"""
Q3Rally: body panels that fly off when a car explodes, and the burnt-out wreck
that stays behind (cgame: CG_CarWreck in cg_effects.c).

For every car in baseq3r/models/players/<car>/body.md3 it writes, in
<car>/wreck/:

  hood.md3, boot.md3, bumper_f.md3, bumper_r.md3, door_l.md3, door_r.md3
      the panels, cut out of the body by where their triangles are (model
      space: x forward, y left, z up). They keep the body's surface names,
      so the car's skin (its livery, the Paintshop paint) goes on them. Each
      is centred on itself; its tag_origin says where it sat on the car.
  wreck.md3
      the body without those panels (also with the body's surface names)
  wreck_inner.md3
      the removed panels again, pushed into the car and with one shader
      (models/wrecks/charred): what shows where a panel is gone, thinned
      to a few thousand triangles

and the texture of that shader, models/wrecks/charred.png.

Surfaces that are not body work (interior, glass, lights, underbody, the
driver, the plate) never become panels. Rerun after a car's body changes.

usage: python3 make_wrecks.py [car ...]
"""
import math
import os
import struct
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
CARS = os.path.join(ROOT, "baseq3r", "models", "players")
CHARRED = "models/wrecks/charred"
NOT_PANELS = ("int", "under", "driver", "wells", "glass", "light", "lite", "plate", "recess", "tlites", "hlites")
MD3_XYZ_SCALE = 1.0 / 64


# ---------------------------------------------------------------- md3

class Surface:
    def __init__(self, name, flags, shaders, tris, st, xyz, nrm):
        self.name, self.flags, self.shaders = name, flags, shaders
        self.tris, self.st, self.xyz, self.nrm = tris, st, xyz, nrm      # xyz/nrm: frames x verts x 3


def read_md3(path):
    f = open(path, "rb").read()
    (ident, ver, name, flags, nframes, ntags, nsurf, nskins,
     ofs_frames, ofs_tags, ofs_surf, ofs_end) = struct.unpack("<4si64siiiiiiiii", f[:108])
    frames = [f[ofs_frames + i * 56: ofs_frames + (i + 1) * 56] for i in range(nframes)]
    tags = [f[ofs_tags + i * 112: ofs_tags + (i + 1) * 112] for i in range(ntags * nframes)]
    surfs = []
    o = ofs_surf
    for _ in range(nsurf):
        (sid, sname, sflags, snf, nsh, nv, nt, ot, osh, ost, ox, oe) = struct.unpack("<4s64siiiiiiiiii", f[o:o + 108])
        shaders = [f[o + osh + i * 68: o + osh + i * 68 + 64].split(b"\0")[0].decode() for i in range(nsh)]
        tris = np.frombuffer(f, "<i4", nt * 3, o + ot).reshape(-1, 3).copy()
        st = np.frombuffer(f, "<f4", nv * 2, o + ost).reshape(-1, 2).copy()
        raw = np.frombuffer(f, "<i2", snf * nv * 4, o + ox).reshape(snf, nv, 4)
        xyz = raw[:, :, :3].astype(float) * MD3_XYZ_SCALE
        lat = (raw[:, :, 3].astype(np.uint16) >> 8) * (2 * math.pi / 255)
        lng = (raw[:, :, 3].astype(np.uint16) & 255) * (2 * math.pi / 255)
        nrm = np.stack([np.cos(lat) * np.sin(lng), np.sin(lat) * np.sin(lng), np.cos(lng)], -1)
        surfs.append(Surface(sname.split(b"\0")[0].decode(), sflags, shaders, tris, st, xyz, nrm))
        o += oe
    return frames, tags, ntags, surfs


def encode_normal(n):
    lat = (np.round(np.arctan2(n[..., 1], n[..., 0]) * 255 / (2 * math.pi)).astype(int)) & 255
    lng = (np.round(np.arccos(np.clip(n[..., 2], -1, 1)) * 255 / (2 * math.pi)).astype(int)) & 255
    return (lat << 8) | lng


def frame_bytes(mins, maxs, name="wreck"):
    org = (np.array(mins) + np.array(maxs)) / 2
    radius = float(np.linalg.norm(np.array(maxs) - org))
    return struct.pack("<3f3f3ff16s", *mins, *maxs, *org, radius, name.encode()[:15])


def tag_bytes(name, origin):
    return struct.pack("<64s3f9f", name.encode()[:63], *origin, 1, 0, 0, 0, 1, 0, 0, 0, 1)


def write_md3(path, surfs, tags=()):
    """surfs: list of Surface (one frame); tags: list of (name, origin)."""
    allv = np.concatenate([s.xyz[0] for s in surfs]) if surfs else np.zeros((1, 3))
    frames = frame_bytes(allv.min(0), allv.max(0))
    tagdata = b"".join(tag_bytes(n, o) for n, o in tags)
    sdata = b""
    for s in surfs:
        nv, nt = len(s.st), len(s.tris)
        shaders = b"".join(struct.pack("<64si", sh.encode()[:63], 0) for sh in s.shaders)
        tri = s.tris.astype("<i4").tobytes()
        st = s.st.astype("<f4").tobytes()
        q = np.clip(np.round(s.xyz[0] / MD3_XYZ_SCALE), -32768, 32767).astype("<i2")
        xyz = np.concatenate([q, encode_normal(s.nrm[0]).astype("<u2").view("<i2")[:, None]], 1).astype("<i2").tobytes()
        ot = 108
        osh = ot + len(tri)
        ost = osh + len(shaders)
        ox = ost + len(st)
        oe = ox + len(xyz)
        head = struct.pack("<4s64siiiiiiiiii", b"IDP3", s.name.encode()[:63], s.flags, 1, len(s.shaders), nv, nt,
                           ot, osh, ost, ox, oe)
        sdata += head + tri + shaders + st + xyz
    ofs_frames = 108
    ofs_tags = ofs_frames + len(frames)
    ofs_surf = ofs_tags + len(tagdata)
    ofs_end = ofs_surf + len(sdata)
    head = struct.pack("<4si64siiiiiiiii", b"IDP3", 15, os.path.basename(path).encode()[:63], 0, 1, len(tags),
                       len(surfs), 0, ofs_frames, ofs_tags, ofs_surf, ofs_end)
    with open(path, "wb") as f:
        f.write(head + frames + tagdata + sdata)


def subset(s, keep, offset=(0, 0, 0), push=0.0, shader=None, name=None):
    """the triangles keep of a surface as a surface of its own"""
    tris = s.tris[keep]
    used, inv = np.unique(tris, return_inverse=True)
    xyz = s.xyz[0][used] - np.array(offset) - s.nrm[0][used] * push
    return Surface(name or s.name, s.flags, [shader] if shader else s.shaders, inv.reshape(-1, 3).astype(np.int32),
                   s.st[used], xyz[None], s.nrm[0][used][None])


INNER_TRIS = 3000          # the charred inner panels are only seen through the holes


def thin(s, target):
    """fewer triangles for a surface without a texture: vertices clustered on a
    grid, as coarse as it takes to get under target triangles"""
    if len(s.tris) <= target:
        return s
    V = s.xyz[0]
    lo, hi = V.min(0), V.max(0)
    cell = float(np.max(hi - lo)) / 200.0
    for _ in range(40):
        key = np.floor((V - lo) / cell).astype(np.int64)
        _, cluster = np.unique(key, axis=0, return_inverse=True)
        cluster = cluster.ravel()
        F = cluster[s.tris]
        F = F[(F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2])]
        F = np.unique(np.sort(F, axis=1), axis=0, return_index=True)[1]
        F = cluster[s.tris][np.sort(F)] if False else F
        if len(F) <= target:
            break
        cell *= 1.25
    # the triangles that survive, in their original winding
    T = cluster[s.tris]
    T = T[(T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2])]
    _, first = np.unique(np.sort(T, axis=1), axis=0, return_index=True)
    T = T[np.sort(first)]
    n = cluster.max() + 1
    Vc = np.zeros((n, 3))
    cnt = np.zeros(n)
    np.add.at(Vc, cluster, V)
    np.add.at(cnt, cluster, 1)
    Vc /= np.maximum(cnt, 1)[:, None]
    used, inv = np.unique(T, return_inverse=True)
    Vc, T = Vc[used], inv.reshape(-1, 3).astype(np.int32)
    fn = np.cross(Vc[T[:, 2]] - Vc[T[:, 0]], Vc[T[:, 1]] - Vc[T[:, 0]])
    vn = np.zeros_like(Vc)
    for i in range(3):
        np.add.at(vn, T[:, i], fn)
    vn /= np.maximum(np.linalg.norm(vn, axis=1), 1e-9)[:, None]
    return Surface(s.name, s.flags, s.shaders, T, np.zeros((len(Vc), 2)), Vc[None], vn[None])


# ---------------------------------------------------------------- panels

def classify(surfs):
    """for every surface, a panel name per triangle ('' = stays on the car)"""
    allv = np.concatenate([s.xyz[0] for s in surfs])
    lo, hi = allv.min(0), allv.max(0)
    size = np.maximum(hi - lo, 1e-3)
    mid = (lo + hi) / 2
    out = []
    for s in surfs:
        lab = np.array([""] * len(s.tris), dtype=object)
        if any(k in s.name.lower() for k in NOT_PANELS) or not len(s.tris):
            out.append(lab)
            continue
        v = s.xyz[0][s.tris]
        c = v.mean(1)
        n = np.cross(v[:, 2] - v[:, 0], v[:, 1] - v[:, 0])       # md3 triangles are clockwise from outside
        ln = np.linalg.norm(n, axis=1)
        n = n / np.maximum(ln, 1e-9)[:, None]
        rel = (c - lo) / size
        side = (c[:, 1] - mid[1]) / size[1]          # -0.5 .. 0.5, + is left
        up = n[:, 2]
        lab[(rel[:, 0] > 0.91) & (rel[:, 2] < 0.55)] = "bumper_f"
        lab[(rel[:, 0] < 0.07) & (rel[:, 2] < 0.55)] = "bumper_r"
        lab[(rel[:, 0] > 0.64) & (rel[:, 0] <= 0.93) & (up > 0.5) & (rel[:, 2] > 0.4) & (np.abs(side) < 0.42)] = "hood"
        lab[(rel[:, 0] < 0.24) & (rel[:, 0] >= 0.05) & (up > 0.5) & (rel[:, 2] > 0.4) & (np.abs(side) < 0.42)] = "boot"
        door = (rel[:, 0] > 0.37) & (rel[:, 0] < 0.63) & (rel[:, 2] > 0.16) & (rel[:, 2] < 0.62) & (np.abs(up) < 0.6)
        lab[door & (side > 0.3) & (n[:, 1] > 0.45)] = "door_l"
        lab[door & (side < -0.3) & (n[:, 1] < -0.45)] = "door_r"
        out.append(lab)
    return out, size


PANELS = ("hood", "boot", "bumper_f", "bumper_r", "door_l", "door_r")


def make(car):
    path = os.path.join(CARS, car, "body.md3")
    frames, tags, ntags, surfs = read_md3(path)
    labels, size = classify(surfs)
    folder = os.path.join(CARS, car, "wreck")
    os.makedirs(folder, exist_ok=True)
    push = 0.025 * float(size[0])                     # how far into the car the charred inner panels sit
    report = []
    # the panels
    for panel in PANELS:
        pieces = [(s, lab == panel) for s, lab in zip(surfs, labels) if (lab == panel).any()]
        out = os.path.join(folder, panel + ".md3")
        if not pieces or sum(k.sum() for _, k in pieces) < 2:
            if os.path.exists(out):
                os.remove(out)
            continue
        pts = np.concatenate([s.xyz[0][s.tris[k]].reshape(-1, 3) for s, k in pieces])
        centre = (pts.min(0) + pts.max(0)) / 2
        write_md3(out, [subset(s, k, centre) for s, k in pieces], [("tag_origin", centre)])
        report.append("%s %d" % (panel, sum(int(k.sum()) for _, k in pieces)))
    # the wreck: the body without the panels; the charred inner panels
    keep = [subset(s, lab == "") for s, lab in zip(surfs, labels) if (lab == "").any()]
    write_md3(os.path.join(folder, "wreck.md3"), keep)
    inner = [subset(s, lab != "", push=push, shader=CHARRED, name="charred") for s, lab in zip(surfs, labels)
             if (lab != "").any()]
    if inner:
        merged = inner[0]
        for s in inner[1:]:
            base = len(merged.st)
            merged = Surface("charred", 0, [CHARRED], np.concatenate([merged.tris, s.tris + base]),
                             np.concatenate([merged.st, s.st]), np.concatenate([merged.xyz, s.xyz], 1),
                             np.concatenate([merged.nrm, s.nrm], 1))
        write_md3(os.path.join(folder, "wreck_inner.md3"), [thin(merged, INNER_TRIS)])
    print("%-12s %s" % (car, ", ".join(report) or "no panels"))


def charred_texture():
    """models/wrecks/charred.png: soot, a little brown"""
    from PIL import Image, ImageFilter
    n = np.random.default_rng(7).normal(0, 1, (64, 64))
    im = Image.fromarray(np.clip(40 + 14 * n, 0, 255).astype("uint8")).filter(ImageFilter.GaussianBlur(1.2))
    a = np.array(im).astype(float)
    out = os.path.join(ROOT, "baseq3r", "models", "wrecks", "charred.png")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    Image.fromarray(np.stack([a, a * 0.9, a * 0.8], -1).astype("uint8")).save(out)


def main():
    charred_texture()
    cars = sys.argv[1:] or sorted(c for c in os.listdir(CARS) if os.path.exists(os.path.join(CARS, c, "body.md3")))
    for car in cars:
        make(car)


if __name__ == "__main__":
    main()
