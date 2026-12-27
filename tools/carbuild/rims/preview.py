#!/usr/bin/env python3
"""Quick software preview of a rim on the tyre (for designing, and the menu
icons). usage: preview.py <design> <out.png> [size] [yaw_deg] [rgb hex]"""
import math
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, ".."))
import md3  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
RIMS = os.path.join(ROOT, "baseq3r", "models", "rims")

BASE = {"tread": (0.16, 0.16, 0.17), "sidewall": (0.15, 0.15, 0.16), "paint": None,
        "machined": (0.86, 0.86, 0.88), "chrome": (0.95, 0.95, 0.97), "dish": (0.97, 0.97, 0.99), "dark": (0.20, 0.20, 0.21),
        "brake": (0.42, 0.41, 0.40)}
SPEC = {"paint": 0.45, "machined": 0.6, "chrome": 0.9, "dish": 0.95, "dark": 0.05, "brake": 0.1, "tread": 0.02, "sidewall": 0.05}


def load(path):
    m = md3.load(path)
    out = []
    for s in m.surfs:
        V = np.array([v[:3] for v in s.frames[0]], float) / 64
        N = np.array([md3.dec_normal(v[3]) for v in s.frames[0]])
        out.append((s.shaders[0][0].split("/")[-1], V, N, np.array(s.tris)))
    return out


def surfaces(design, parts=("", "_paint", "_lip"), tyre=True):
    """The surfaces of a rim: its models (base, paint, lip) and the tyre."""
    out = load(os.path.join(RIMS, "tyre.md3")) if tyre else []
    for part in parts:
        path = os.path.join(RIMS, "parts" if part else "", design + part + ".md3")
        if os.path.exists(path):
            out += load(path)
    return out


def raster(surfs, W, yaw=0.0, paint=(0.75, 0.76, 0.78), bg=(0, 0, 0, 0), scale=70.0):
    """Orthographic view of the outer face (+x) turned by yaw around z:
    an RGBA image and a label per pixel (-1 nothing, 0 other, 1 rim paint)."""
    a = math.radians(yaw)
    rot = np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]])
    light = np.array([-0.7, -0.3, 0.6])
    light /= np.linalg.norm(light)
    zbuf = np.full((W, W), -1e9)
    img = np.zeros((W, W, 4))
    img[:] = bg
    lab = np.full((W, W), -1, int)
    sc = W / 2 / scale
    for name, V, N, T in surfs:
        Vr = V @ rot.T
        Nr = N @ rot.T
        col = np.array(paint if name == "paint" else BASE.get(name, (1, 0, 1)))
        lam = np.clip(Nr @ -light, 0, 1)
        refl = np.clip(Nr[:, 2] * -0.5 + 0.5, 0, 1)           # sky above (z down)
        spec = SPEC.get(name, 0.1)
        shade = (0.25 + 0.75 * lam)[:, None] * col * (1 - spec * 0.5) + spec * (0.15 + 0.6 * refl ** 3)[:, None]
        sx = W / 2 + Vr[:, 1] * sc
        sy = W / 2 + Vr[:, 2] * sc
        depth = Vr[:, 0]
        is_paint = 1 if name == "paint" else 0
        for t in T:
            # md3 triangles are clockwise seen from outside: cull the back faces like the game
            if np.cross(Vr[t[1]] - Vr[t[0]], Vr[t[2]] - Vr[t[0]])[0] > 0:
                continue
            xs, ys = sx[t], sy[t]
            x0, x1 = int(max(0, xs.min())), int(min(W - 1, xs.max() + 1))
            y0, y1 = int(max(0, ys.min())), int(min(W - 1, ys.max() + 1))
            if x1 < x0 or y1 < y0:
                continue
            gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
            d = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
            if abs(d) < 1e-9:
                continue
            w0 = ((ys[1] - ys[2]) * (gx - xs[2]) + (xs[2] - xs[1]) * (gy - ys[2])) / d
            w1 = ((ys[2] - ys[0]) * (gx - xs[2]) + (xs[0] - xs[2]) * (gy - ys[2])) / d
            w2 = 1 - w0 - w1
            inside = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
            if not inside.any():
                continue
            z = w0 * depth[t[0]] + w1 * depth[t[1]] + w2 * depth[t[2]]
            sub = zbuf[y0:y1 + 1, x0:x1 + 1]
            m = inside & (z > sub)
            if not m.any():
                continue
            c = w0[..., None] * shade[t[0]] + w1[..., None] * shade[t[1]] + w2[..., None] * shade[t[2]]
            sub[m] = z[m]
            img[y0:y1 + 1, x0:x1 + 1][m] = np.concatenate([np.clip(c[m], 0, 1), np.ones((m.sum(), 1))], 1)
            lab[y0:y1 + 1, x0:x1 + 1][m] = is_paint
    return img, lab


def render(design, size=384, yaw=28.0, paint=(0.75, 0.76, 0.78), bg=(0, 0, 0, 0)):
    img, _ = raster(surfaces(design), size * 2, yaw, paint, bg)
    im = Image.fromarray((img * 255).astype(np.uint8), "RGBA")
    return im.resize((size, size), Image.LANCZOS)


if __name__ == "__main__":
    design, out = sys.argv[1], sys.argv[2]
    size = int(sys.argv[3]) if len(sys.argv) > 3 else 384
    yaw = float(sys.argv[4]) if len(sys.argv) > 4 else 28.0
    rgb = sys.argv[5] if len(sys.argv) > 5 else "c0c2c6"
    paint = tuple(int(rgb[i:i + 2], 16) / 255 for i in (0, 2, 4))
    render(design, size, yaw, paint).save(out)
