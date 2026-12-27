#!/usr/bin/env python3
"""3D tyres and rims for Q3Rally.

Every car draws the same tyre model and the rim the player picked. Both are
built for a wheel of radius 64 and width 64 (x -32..32), centred on the axle,
in the wheel model space of the cars: +x out of the car, y forward, z down.
cgame and q3_ui scale them to the size of the car's own wheel.md3 (its bounds),
see engine/code/qcommon/rally_wheels.h. The rim paint takes the colour the
player picked (rgbGen entity), the polished and machined parts do not.

Writes:
  baseq3r/models/rims/tyre.md3            the tyres: road; tyre_gravel, tyre_slick, tyre_white
  baseq3r/models/rims/<design>.md3        one rim per design (DESIGNS), in parts:
      <design>.md3                everything that keeps its own finish
      parts/<design>_paint.md3    the rim paint (the player's colour and finish)
      parts/<design>_lip.md3      a polished lip (the player can paint it)
      parts/<design>_cal.md3      the brake caliper (does not turn with the wheel)
      parts/<design>_blur.md3     the blurred face shown when the wheel turns fast
  baseq3r/models/rims/*.tga               tread, sidewall, metal, brake textures; blur/*.tga
  baseq3r/scripts/rims.shader

usage: python tools/carbuild/rims/make_wheels.py [design ...]
"""
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "mapobjects"))
import meshlib  # noqa: E402

OUT = os.path.join(ROOT, "baseq3r", "models", "rims")
PARTS_DIR = os.path.join(OUT, "parts")         # rim parts, calipers, blur discs (not listed as rims)
BLUR_DIR = os.path.join(OUT, "blur")           # blur textures
SHADER_FILE = os.path.join(ROOT, "baseq3r", "scripts", "rims.shader")

R = 64.0            # tyre radius
HW = 32.0           # half the tyre width
RB = 0.72 * R       # bead: where tyre and rim meet
RI = RB - 3.0       # inside of the rim barrel, where the spokes end

TREAD = "models/rims/tread"
SIDEWALL = "models/rims/sidewall"
TYRES = {  # kind: (file, tread shader, sidewall shader)
    "road": ("tyre", TREAD, SIDEWALL),
    "gravel": ("tyre_gravel", "models/rims/tread_gravel", SIDEWALL),
    "slick": ("tyre_slick", "models/rims/tread_slick", SIDEWALL),
    "white": ("tyre_white", TREAD, "models/rims/sidewall_white"),
}
# wheel sizes (inches; rally_wheels.h): the tyre keeps its outside diameter,
# the bead sits at RB * size / 18; the rims are built at 18" and scaled in
# the game. tyre<kind><size>.md3, 18" is the plain tyre<kind>.md3
RIM_SIZES = (17, 18, 19, 20)
RIM_SIZE_BASE = 18
LIP_TAG = "lip|"                     # marks lip surfaces: they go into <design>_lip.md3
PAINT = "models/rims/paint"          # takes the player's rim colour
MACHINED = "models/rims/machined"    # diamond-cut faces, bare metal
CHROME = "models/rims/chrome"        # polished lip, cap
DISH = "models/rims/dish"            # polished deep dish: shines even where the light does not reach
DARK = "models/rims/dark"            # barrel, back, nuts
BRAKE = "models/rims/brake"


# ---------------------------------------------------------------- geometry helpers

def to3(x, r, a):
    return (x, r * math.cos(a), r * math.sin(a))


def lathe_x(mesh, shader, prof, segs, phase=0.0, uv=None, prefer=(1.0, 0.25)):
    """Turn a (x, r) polyline around the x axis. Each band faces the side of
    the profile that points along prefer (x, r): (1, 0.25) = towards the
    viewer outside the car, (0, -1) = towards the axle (inside a barrel)."""
    pts = list(prof)
    for (x0, r0), (x1, r1) in zip(pts, pts[1:]):
        # one band per segment: flat shading across the profile keeps edges crisp
        dx, dr = x1 - x0, r1 - r0
        ln = math.hypot(dx, dr) or 1.0
        nx, nr = dr / ln, -dx / ln
        if nx * prefer[0] + nr * prefer[1] < 0:
            nx, nr = -nx, -nr
        verts, norms, sts, tris = [], [], [], []
        for s in range(segs + 1):
            a = phase + 2 * math.pi * s / segs
            for (x, r) in ((x0, r0), (x1, r1)):
                verts.append(to3(x, r, a))
                norms.append((nx, nr * math.cos(a), nr * math.sin(a)))
                if uv:
                    sts.append(uv(x, r, a))
                else:
                    sts.append((r * math.cos(a) / 128 + 0.5, r * math.sin(a) / 128 + 0.5))
        for s in range(segs):
            a, b, c, d = 2 * s, 2 * s + 1, 2 * s + 2, 2 * s + 3
            tris += [(a, b, d), (a, d, c)]
        mesh.add(shader, verts, norms, sts, tris)


def lathe_smooth(mesh, shader, prof, segs, uv=None):
    """Turn a (x, r) polyline with smooth normals (tyre)."""
    pts = list(prof)
    n = len(pts)
    seg_n = []
    for (x0, r0), (x1, r1) in zip(pts, pts[1:]):
        dx, dr = x1 - x0, r1 - r0
        ln = math.hypot(dx, dr) or 1.0
        seg_n.append((dr / ln, -dx / ln))
    vn = []
    for i in range(n):
        ns = [seg_n[j] for j in (i - 1, i) if 0 <= j < len(seg_n)]
        nx, nr = sum(q[0] for q in ns), sum(q[1] for q in ns)
        ln = math.hypot(nx, nr) or 1.0
        vn.append((nx / ln, nr / ln))
    verts, norms, sts, tris = [], [], [], []
    for s in range(segs + 1):
        a = 2 * math.pi * s / segs
        for i, (x, r) in enumerate(pts):
            verts.append(to3(x, r, a))
            nx, nr = vn[i]
            norms.append((nx, nr * math.cos(a), nr * math.sin(a)))
            sts.append(uv(x, r, a, i))
    for s in range(segs):
        for i in range(n - 1):
            a = s * n + i
            b, c, d = a + 1, a + n, a + n + 1
            tris += [(a, b, d), (a, d, c)]
    mesh.add(shader, verts, norms, sts, tris)


def quad(mesh, shader, p, nrm=None, uv_scale=1 / 64.0):
    """Flat quad/polygon (convex, ordered); normal from the points unless given."""
    P = np.array(p, float)
    n = np.cross(P[1] - P[0], P[2] - P[0])
    if nrm is not None:
        n = np.array(nrm, float)
    ln = np.linalg.norm(n)
    if ln < 1e-9:
        return
    n = n / ln
    sts = [(q[1] * uv_scale + 0.5, q[2] * uv_scale + 0.5) for q in P]
    tris = [(0, i, i + 1) for i in range(1, len(P) - 1)]
    mesh.add(shader, [tuple(q) for q in P], [tuple(n)] * len(P), sts, tris)


def loft(mesh, sections, shaders, closed=True):
    """Join cross sections (lists of 3D points, same count) with flat quads.
    shaders[k]: shader of the band between point k and k+1 of each section."""
    m = len(sections[0])
    for i in range(len(sections) - 1):
        A, B = sections[i], sections[i + 1]
        for k in range(m if closed else m - 1):
            k2 = (k + 1) % m
            p = [A[k], A[k2], B[k2], B[k]]
            sh = shaders[k]
            if sh is None:
                continue
            # outward normal: away from the section's centre
            c = np.mean(np.array(A), axis=0)
            P = np.array(p, float)
            n = np.cross(P[1] - P[0], P[3] - P[0])
            if np.linalg.norm(n) < 1e-9:
                n = np.cross(P[2] - P[1], P[3] - P[1])
            if np.dot(n, P.mean(axis=0) - c) < 0:
                n = -n
            quad(mesh, sh, p, nrm=n)


# ---------------------------------------------------------------- tyre

DETAIL = 1.0        # level of detail while building: 1, 0.5 (LOD 1), 0.25 (LOD 2)


def seg(n, lo=8):
    """A segment count scaled by the level of detail."""
    return max(lo, int(round(n * DETAIL)))


def tyre(kind="road", inches=RIM_SIZE_BASE):
    mesh = meshlib.Mesh()
    _, tread_sh, side_sh = TYRES[kind]
    # half profile from the bead over the sidewall to the middle of the tread
    side = [(26.5, RB + 0.5), (28.8, RB + 3.0), (30.6, RB + 7.0), (31.6, 0.80 * R), (31.8, 0.86 * R),
            (31.2, 0.92 * R), (29.6, 0.965 * R), (27.4, 0.99 * R)]
    # another wheel size: the sidewall from the new bead to the same shoulder
    rb = RB * inches / RIM_SIZE_BASE
    top = 0.99 * R
    side = [(x, rb + (r - RB) * (top - rb) / (top - RB)) for x, r in side]
    tread = [(27.4, 0.99 * R), (24.0, R), (12.0, R + 0.2), (0.0, R + 0.3)]
    knobs = kind == "gravel" and DETAIL > 0.4
    if knobs:
        # the knobs stand on a lower carcass and reach the road radius
        tread = [(27.4, 0.99 * R), (24.0, R - 1.3), (12.0, R - 1.2), (0.0, R - 1.1)]
    if DETAIL < 0.4:
        side = side[::2] + [side[-1]]
        tread = [tread[0], tread[1], tread[-1]]

    def side_uv(x, r, a, i):
        return (a / (2 * math.pi) * 8, (r - rb) / (R - rb))

    def tread_uv(x, r, a, i):
        return (a / math.pi * 6, 0.5 - x / 64.0)

    n = seg(64, 16)
    for sgn in (1, -1):
        sp = [(sgn * x, r) for x, r in side]
        tp = [(sgn * x, r) for x, r in tread]
        if sgn < 0:
            sp, tp = sp[::-1], tp[::-1]
        lathe_smooth(mesh, side_sh, sp, n, side_uv)
        lathe_smooth(mesh, tread_sh, tp, n, tread_uv)
    if knobs:
        gravel_knobs(mesh, tread_sh)
    return mesh


def gravel_knobs(mesh, shader):
    """Blocks of a gravel tyre: three staggered rows round the tread."""
    count = seg(30, 10)
    pitch = 2 * math.pi / count
    r0, r1 = R - 1.6, R + 0.2
    for row, (xc, hw, shift) in enumerate(((-18.0, 6.5, 0.0), (0.0, 5.5, 0.5), (18.0, 6.5, 0.0))):
        for k in range(count):
            ac = (k + shift) * pitch
            half = 0.3 * pitch
            # the outer rows lean a little, like a directional tread
            lean = 0.06 * (1 if xc > 0 else -1 if xc < 0 else 0)
            corners = []
            for x, da in ((xc - hw, -half - lean), (xc - hw, half - lean), (xc + hw, half + lean), (xc + hw, -half + lean)):
                corners.append((x, ac + da))
            top = [to3(x, r1, a) for x, a in corners]
            bot = [to3(x, r0, a) for x, a in corners]
            quad(mesh, shader, top, nrm=to3(0.0, 1.0, ac))
            for i in range(4):
                j = (i + 1) % 4
                p = [bot[i], bot[j], top[j], top[i]]
                mid = np.mean(np.array(p), axis=0)
                c = np.array(to3(xc, 0.5 * (r0 + r1), ac))
                quad(mesh, shader, p, nrm=tuple(mid - c))


# ---------------------------------------------------------------- rim parts

def finish(name):
    if name.startswith("lip:"):
        return lip_finish(name[4:])
    return {"chrome": CHROME, "dish": DISH, "paint": PAINT, "machined": MACHINED, "dark": DARK, "brake": BRAKE}[name]


def lip_finish(name):
    """A metal lip goes into <design>_lip.md3, where the player can paint it;
    a painted lip is part of the rim paint."""
    f = finish(name)
    return f if f == PAINT else LIP_TAG + f


def face_r(d):
    """Radius where the spokes meet the barrel: RI, or the dish wall of a stepped lip."""
    return d["step"]["r"] if d.get("step") else RI


def lip_and_barrel(mesh, d):
    """Rim flange, lip down to the face, barrel, back closure."""
    lip = lip_finish(d.get("lip", "chrome"))
    xf = d["face_x"]                                   # where the spokes meet the barrel
    prof = [(27.0, RB + 2.6), (28.6, RB + 1.6), (28.9, RB + 0.2), (28.2, RB - 1.2), (26.8, RB - 2.2),
            (26.0, RB - 2.9)]
    if DETAIL < 0.4:
        prof = [prof[0], prof[2], prof[4], prof[5]]
    lathe_x(mesh, lip, prof, seg(64, 16))
    if d.get("step"):
        # stepped deep dish: the lip drops to a flat ring at x_s, then a second,
        # narrower dish wall goes down to the face (radius r_s)
        xs, rs = d["step"]["x"], d["step"]["r"]
        lathe_x(mesh, lip, [(26.0, RI), (xs + 0.8, RI)], seg(64, 16), prefer=(0.0, -1.0))
        lathe_x(mesh, lip, [(xs + 0.8, RI), (xs, RI - 0.8), (xs, rs + 0.9), (xs - 0.9, rs)], seg(64, 16))
        lathe_x(mesh, lip, [(xs - 0.9, rs), (xf + 1.0, rs)], seg(64, 16), prefer=(0.0, -1.0))
        lathe_x(mesh, DARK, [(-27.0, rs), (xf + 1.0, rs)], seg(48, 12), prefer=(0.0, -1.0))
        lathe_x(mesh, DARK, [(-28.0, RB + 1.5), (-27.0, rs)], seg(48, 12), prefer=(1.0, -0.5))
        lathe_x(mesh, DARK, [(-26.0, 0.0), (-26.0, rs)], seg(32, 8))
        return
    # step down the lip to the face (deep lip designs show a polished band)
    lathe_x(mesh, lip if d.get("deep_lip") else DARK, [(26.0, RI), (xf + 1.0, RI)], seg(64, 16), prefer=(0.0, -1.0))
    # barrel inside, seen through the spokes: normals point to the axle
    lathe_x(mesh, DARK, [(-27.0, RI), (xf + 1.0, RI)], seg(48, 12), prefer=(0.0, -1.0))
    lathe_x(mesh, DARK, [(-28.0, RB + 1.5), (-27.0, RI)], seg(48, 12), prefer=(1.0, -0.5))
    # back plate closing the wheel on the car side
    lathe_x(mesh, DARK, [(-26.0, 0.0), (-26.0, RI)], seg(32, 8))


def brake(mesh, d):
    rd = 0.84 * face_r(d)
    xb = d.get("brake_x", -4.0)
    lathe_x(mesh, BRAKE, [(xb, 14.0), (xb, rd), (xb - 6.0, rd)], seg(48, 12), prefer=(1.0, 1.0),
            uv=lambda x, r, a: (0.5 + r * math.cos(a) / (2 * rd), 0.5 + r * math.sin(a) / (2 * rd)))
    # hub hat
    lathe_x(mesh, DARK, [(xb, 14.0), (d["face_x"] - d["concave"] - 3.0, 12.0)], seg(24, 8), prefer=(0.0, 1.0))


def hub(mesh, d):
    xh = d["face_x"] - d["concave"]                   # face height at the hub
    rh = d.get("hub_r", 13.0)
    shader = finish(d.get("hub", "machined" if d.get("machined") else "paint"))
    lathe_x(mesh, shader, [(xh - 1.5, rh), (xh, rh - 0.6), (xh + 0.3, rh - 2.0), (xh + 0.3, 7.5)], seg(40, 10))
    # centre cap
    cap = finish(d.get("cap", "chrome"))
    lathe_x(mesh, cap, [(xh + 0.3, 7.5), (xh + 1.6, 6.8), (xh + 2.3, 4.5), (xh + 2.5, 0.0)], seg(32, 8))
    if DETAIL < 0.4:
        return
    # lug nuts
    n = d.get("lugs", 5)
    rl = 0.68 * rh + 1.0
    for k in range(n):
        a0 = 2 * math.pi * (k + 0.5) / n + d.get("phase", 0.0)
        cy, cz = rl * math.cos(a0), rl * math.sin(a0)
        hexa = [(cy + 1.25 * math.cos(j * math.pi / 3), cz + 1.25 * math.sin(j * math.pi / 3)) for j in range(6)]
        top = [(xh + 1.6, y, z) for y, z in hexa]
        bot = [(xh - 0.5, y, z) for y, z in hexa]
        loft(mesh, [bot, top], [DARK] * 6)
        quad(mesh, DARK, top[::-1], nrm=(1, 0, 0))


def section(r, ac, hw, xt, thick, ch, k, kb=1):
    """Cross section of a spoke at radius r: centre angle ac, half width hw
    (measured along the circle, so wide spokes follow it), top at x = xt,
    chamfer ch, top split into k pieces."""
    def p(s, x):
        a = ac + s / r
        return (x, r * math.cos(a), r * math.sin(a))
    ch = min(ch, hw * 0.45)
    top = [p(-hw + ch + (2 * hw - 2 * ch) * i / k, xt) for i in range(k + 1)]
    # the back: one flat piece for spokes, following the circle for discs (seen through the windows)
    bot = [p(hw - 2 * hw * i / kb, xt - thick) for i in range(kb + 1)]
    return [p(-hw, xt - ch)] + top + [p(hw, xt - ch)] + bot


def face_x(d, r):
    """Height of the face at radius r: concave towards the hub."""
    r0, r1 = d.get("hub_r", 13.0), face_r(d)
    f = min(1.0, max(0.0, (r - r0) / (r1 - r0)))
    return d["face_x"] - d["concave"] * (1 - f) ** d.get("curve", 1.6)


def smoothstep(a, b, x):
    t = min(1.0, max(0.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def window_gap(win, r):
    """Width (along the circle) of a window at radius r. shape: "round"
    (a circle of radius rr round rc), "tear" (wider towards the rim),
    "slot" (a long slot with round ends), "bean" (soft sine)."""
    t = (r - win["rc"]) / win["rr"]
    if abs(t) >= 1.0:
        return 0.0
    shape = win.get("shape", "round")
    if shape == "round":
        return 2.0 * win["rr"] * math.sqrt(1 - t * t) * win.get("squash", 1.0)
    if shape == "tear":
        return win["w"] * math.sqrt(1 - t * t) * (0.45 + 0.55 * (t + 1) / 2) ** 1.2
    if shape == "slot":
        end = win.get("end", 0.25)
        e = max(0.0, (abs(t) - (1 - end)) / end)
        return win["w"] * math.sqrt(max(0.0, 1 - e * e))
    return win["w"] * math.sin(math.pi * (t + 1) / 2) ** win.get("pow", 0.7)


def spokes(mesh, d):
    """Spoke families. A family: n spokes with width w0 at the hub and w1 at
    the rim, twist (radians over the length), split (Y spokes: angle of each
    arm at the rim), bulge (extra width in the middle, negative = waist),
    phase, lift, thick, chamfer. With "win" the family is a disc: each spoke
    fills its share of the circle except for a window (see window_gap)."""
    top_default = "machined" if d.get("machined") else "paint"
    r0, r1 = d.get("hub_r", 13.0) - 1.5, face_r(d) + 1.2
    for fam in d["spokes"]:
        steps = max(3, int(round(fam.get("steps", d.get("steps", 8 if (fam.get("win") or fam.get("wins")) else 12))
                                 * DETAIL)))
        top_shader = finish(fam.get("top", top_default))
        side_shader = finish(fam.get("side", "paint"))
        n = fam["n"]
        wins = fam.get("wins") or ([fam["win"]] if fam.get("win") else [])
        win = bool(wins)
        arms = [0.0] if not fam.get("split") else [-1.0, 1.0]
        if win:
            wmax = 2 * math.pi * r1 / n
        else:
            wmax = max(fam["w0"], fam["w1"]) + max(0.0, fam.get("bulge", 0.0))
        splits = max(1, int(math.ceil(wmax / (6.0 / max(DETAIL, 0.25)))))
        for j in range(n):
            a0 = 2 * math.pi * j / n + fam.get("phase", 0.0)
            fs = [i / steps for i in range(steps + 1)]
            for wd in wins:
                # more rings round each window so the holes stay round
                k = max(3, int(round(8 * DETAIL)))
                lo, hi = wd["rc"] - wd["rr"], wd["rc"] + wd["rr"]
                fs += [((lo + (hi - lo) * q / k) - r0) / (r1 - r0) for q in range(k + 1)]
            fs = sorted(set(round(min(1.0, max(0.0, f)), 4) for f in fs))
            for arm in arms:
                secs = []
                for f in fs:
                    if fam.get("straight"):
                        # a straight bar from the hub to a point twist further round the rim
                        p0 = (r0 * math.cos(a0), r0 * math.sin(a0))
                        a1 = a0 + fam["twist"]
                        p1 = (r1 * math.cos(a1), r1 * math.sin(a1))
                        q = (p0[0] + (p1[0] - p0[0]) * f, p0[1] + (p1[1] - p0[1]) * f)
                        r = math.hypot(*q)
                        ac = math.atan2(q[1], q[0])
                    else:
                        r = r0 + (r1 - r0) * f
                        ac = a0 + fam.get("twist", 0.0) * f ** fam.get("twist_pow", 1.0)
                    ch = fam.get("chamfer", 1.0)
                    if win:
                        gap = sum(window_gap(wd, r) for wd in wins)
                        w = 2 * math.pi * r / n - gap
                        ch = ch * min(1.0, gap / 1.5)   # no groove where neighbours meet
                    else:
                        w = fam["w0"] + (fam["w1"] - fam["w0"]) * f
                        w += fam.get("bulge", 0.0) * math.sin(math.pi * f)
                        if arm:
                            # twin: two parallel bars "gap" apart; y: one bar that forks at split_at
                            sa = fam.get("split_at", 0.0)
                            g = smoothstep(sa - 0.12, sa + 0.18, f) if sa > 0 else 1.0
                            half = (fam["split"] * (0.5 + 0.5 * f) * g) / 2.0 + w * fam.get("arm_w", 0.45) / 2.0 * g
                            ac += arm * half / r
                            w *= 1.0 - (1.0 - fam.get("arm_w", 0.45)) * g
                    w = max(w, 0.4)
                    xt = face_x(d, r) + fam.get("lift", 0.0)
                    secs.append(section(r, ac, w / 2, xt, fam.get("thick", 5.0), ch, splits, splits if win else 1))
                # bands: chamfer, top pieces, chamfer, side, bottom pieces, side
                roles = [side_shader] + [top_shader] * splits + [side_shader] * 2 + [DARK] * (splits if win else 1) + \
                    [side_shader]
                loft(mesh, secs, roles)


def ring(mesh, d, r_in, r_out, x_top=None, thick=4.0, fin=None):
    """A ring on the face (outer ring of mesh rims, the middle ring of ring10);
    x_top None: on the face height there."""
    shader = finish(fin or ("machined" if d.get("machined") else "paint"))
    if x_top is None:
        x_top = face_x(d, 0.5 * (r_in + r_out)) + 0.3
    lathe_x(mesh, shader, [(x_top - thick, r_out), (x_top, r_out - 0.6), (x_top, r_in + 0.6)], seg(64, 16))
    lathe_x(mesh, shader, [(x_top, r_in + 0.6), (x_top - thick, r_in)], seg(64, 16), prefer=(0.3, -1.0))


def rivets(mesh, d):
    """Bolts round the rim of two-piece designs."""
    if DETAIL < 0.6 or not d.get("rivets"):
        return
    n, rr = d["rivets"], RI - 1.6
    x0 = d["face_x"] + 0.3
    if d.get("step"):
        # on the flat ring of a stepped lip
        rr, x0 = 0.5 * (RI - 0.8 + d["step"]["r"] + 0.9), d["step"]["x"]
    for j in range(n):
        a = 2 * math.pi * (j + 0.5) / n
        cy, cz = rr * math.cos(a), rr * math.sin(a)
        rs = d.get("rivet_size", 0.7)
        poly = [(cy + rs * math.cos(q * math.pi / 3), cz + rs * math.sin(q * math.pi / 3)) for q in range(6)]
        top = [(x0 + 0.8, y, z) for y, z in poly]
        bot = [(x0 - 0.6, y, z) for y, z in poly]
        loft(mesh, [bot, top], [CHROME] * 6)
        quad(mesh, CHROME, top[::-1], nrm=(1, 0, 0))


def spinner(mesh, d):
    """Knock-off spinner of a wire wheel: three chrome wings on the cap."""
    if not d.get("spinner"):
        return
    xh = d["face_x"] - d["concave"] + 2.6
    for j in range(3):
        a = 2 * math.pi * j / 3 + 0.3
        secs = []
        for r in (2.0, 10.5):
            w = 1.6 if r < 5 else 1.0
            secs.append(section(r, a, w, xh + (1.6 if r < 5 else 0.6), 1.6, 0.3, 1))
        loft(mesh, secs, [CHROME] * 6)


# ---------------------------------------------------------------- rims modelled elsewhere

SOURCE = os.path.join(HERE, "source")
_obj_cache = {}


def load_obj(name):
    """Groups of an OBJ in rim space: {group: (points, triangles)}."""
    if name not in _obj_cache:
        P, groups, cur = [], {}, None
        with open(os.path.join(SOURCE, name), encoding="utf-8") as f:
            for line in f:
                t = line.split()
                if not t:
                    continue
                if t[0] == "v":
                    P.append([float(c) for c in t[1:4]])
                elif t[0] == "g":
                    cur = groups.setdefault(t[1], [])
                elif t[0] == "f":
                    idx = [int(c.split("/")[0]) - 1 for c in t[1:]]
                    cur += [(idx[0], idx[i], idx[i + 1]) for i in range(1, len(idx) - 1)]
        P = np.array(P)
        out = {}
        for g, tris in groups.items():
            T = np.array(tris)
            used, inv = np.unique(T, return_inverse=True)
            out[g] = (P[used], inv.reshape(-1, 3))
        _obj_cache[name] = out
    return _obj_cache[name]


def add_smooth(mesh, shader, V, T, crease=35.0):
    """Triangles with vertex normals averaged over faces that meet at less
    than crease degrees; the winding (counter-clockwise from outside) gives
    the face normals."""
    FN = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    ln = np.linalg.norm(FN, axis=1)
    keep = ln > 1e-9
    T, FN = T[keep], FN[keep] / ln[keep][:, None]
    faces_of = [[] for _ in range(len(V))]
    for fi, tri in enumerate(T):
        for v in tri:
            faces_of[v].append(fi)
    cos_c = math.cos(math.radians(crease))
    corner = []                              # (vertex, normal) per triangle corner
    for fi, tri in enumerate(T):
        for v in tri:
            near = [g for g in faces_of[v] if FN[g] @ FN[fi] >= cos_c]
            n = FN[near].sum(axis=0)
            corner.append((v, n / max(np.linalg.norm(n), 1e-9)))
    # md3 surfaces hold < 1000 vertices: add the triangles in pieces, sharing
    # vertices with the same normal inside a piece
    tri_i = 0
    while tri_i < len(T):
        key, verts, norms, tris = {}, [], [], []
        while tri_i < len(T) and len(verts) < 990 - 3 and len(tris) < 1990:
            idx = []
            for c in range(3):
                v, n = corner[3 * tri_i + c]
                k = (v, tuple(np.round(n, 3)))
                if k not in key:
                    key[k] = len(verts)
                    verts.append(V[v])
                    norms.append(n)
                idx.append(key[k])
            tris.append(tuple(idx))
            tri_i += 1
        sts = [(0.5 + q[1] / 64.0, 0.5 + q[2] / 64.0) for q in verts]
        mesh.add(shader, verts, norms, sts, tris)


def source_rim(d):
    """A rim modelled in a 3D program: d["source"] names one OBJ per LOD in
    source/ (rim space, one group per part, already decimated), d["groups"]
    gives each group's shader. Adds the brake disc and a back plate."""
    mesh = meshlib.Mesh()
    lod = 0 if DETAIL > 0.75 else 1 if DETAIL > 0.4 else 2
    for group, (V, T) in load_obj(d["source"] % lod).items():
        add_smooth(mesh, finish(d["groups"][group]), V, T)
    brake(mesh, d)
    xb, rb = d["back"]
    lathe_x(mesh, DARK, [(xb, 0.0), (xb, rb)], seg(32, 8))
    return mesh


def rim(d):
    if d.get("source"):
        return source_rim(d)
    mesh = meshlib.Mesh()
    lip_and_barrel(mesh, d)
    brake(mesh, d)
    hub(mesh, d)
    spokes(mesh, d)
    for rr in d.get("rings", []):
        ring(mesh, d, *rr)
    rivets(mesh, d)
    spinner(mesh, d)
    return mesh


# ---------------------------------------------------------------- caliper, blur

def caliper(d):
    """The brake caliper over the top of the disc: it stays put while the
    wheel turns (drawn on the wheel's axes without the spin) and takes the
    caliper colour (the paint shader's rgbGen entity)."""
    mesh = meshlib.Mesh()
    xb = d.get("brake_x", -4.0)
    rd = 0.84 * face_r(d)
    xf, xr = xb + 2.2, max(xb - 8.2, -25.5)
    ri, ro = rd - 8.0, rd + 2.2
    half, steps = 0.42, 6
    ac = -math.pi / 2                       # z points down: the top of the wheel
    secs = []
    for i in range(steps + 1):
        a = ac - half + 2 * half * i / steps
        secs.append([to3(xf, ri, a), to3(xf, ro, a), to3(xr, ro, a), to3(xr, ri, a)])
    loft(mesh, secs, [PAINT] * 4)
    for sec, sgn in ((secs[0], -1.0), (secs[-1], 1.0)):
        a = ac + sgn * half
        quad(mesh, PAINT, sec, nrm=(0.0, -sgn * math.sin(a), sgn * math.cos(a)))
    return mesh


BLUR = {}            # design: (x, radius) of its blur disc, from building LOD 0
BLUR_BINS = 64


def blur_geometry(d, mesh):
    """Where the blur disc goes: just in front of the spokes, as wide as they reach."""
    pts = []
    for shader in (PAINT, MACHINED):
        for V, N, S, T in mesh.parts.get(shader, []):
            pts.append(V)
    P = np.concatenate(pts) if pts else np.zeros((0, 3))
    r = np.hypot(P[:, 1], P[:, 2])
    rb = face_r(d) + 1.2 if not d.get("source") else float(r.max()) if len(r) else RI
    inner = P[r < rb - 0.5]
    xb = float(inner[:, 0].max()) + 0.3 if len(inner) else d["face_x"] + 0.3
    return xb, rb


def blur(name):
    """A face seen while it turns fast: the front view averaged round the axle.
    Two radial textures: blur_<design> (what is not rim paint, and what shows
    through the gaps) and blur_<design>_p (how much rim paint, its shading:
    coloured in the game by the rim colour). The disc model carries both."""
    sys.path.insert(0, HERE)
    import preview
    xb, rb = BLUR[name]
    W, scale = 512, 70.0
    img, lab = preview.raster(preview.surfaces(name, ("", "_paint"), tyre=False), W, 0.0, (1.0, 1.0, 1.0),
                              bg=(0.03, 0.03, 0.03, 1.0), scale=scale)
    sc = W / 2 / scale
    yy, xx = np.mgrid[0:W, 0:W] + 0.5 - W / 2
    rr = np.hypot(xx, yy) / sc
    k = np.clip((rr / rb * BLUR_BINS).astype(int), 0, BLUR_BINS)
    base = np.zeros((BLUR_BINS, 4))
    paint = np.zeros((BLUR_BINS, 4))
    for i in range(BLUR_BINS):
        m = k == i
        n = m.sum()
        if not n:
            continue
        other = m & (lab != 1)
        pm = m & (lab == 1)
        base[i, :3] = img[other][:, :3].mean(axis=0) if other.any() else 0.5
        base[i, 3] = 1.0
        shade = img[pm][:, :3].mean() if pm.any() else 0.5
        paint[i] = (shade, shade, shade, pm.sum() / n)
    for tex, arr in (("blur_%s.tga" % name, base), ("blur_%s_p.tga" % name, paint)):
        out = np.repeat(arr[None, :, :], 4, axis=0)
        meshlib.write_tga(os.path.join(BLUR_DIR, tex), (np.clip(out, 0, 1) * 255).astype(np.uint8))
    mesh = meshlib.Mesh()
    rings, segs = 4, 24
    for shader, x in (("models/rims/blur_%s" % name, xb), ("models/rims/blur_%s_p" % name, xb + 0.05)):
        verts, norms, sts, tris = [], [], [], []
        for ring in range(rings + 1):
            r = rb * ring / rings
            u = (r / rb) * (BLUR_BINS - 1) / BLUR_BINS + 0.5 / BLUR_BINS
            for sgm in range(segs if ring else 1):
                a = 2 * math.pi * sgm / segs
                verts.append(to3(x, r, a))
                norms.append((1.0, 0.0, 0.0))
                sts.append((u, 0.5))
        for ring in range(rings):
            for sgm in range(segs):
                b = sgm + 1 if ring == 0 else 1 + (ring - 1) * segs + sgm
                c = 1 + ring * segs + sgm
                c2 = 1 + ring * segs + (sgm + 1) % segs
                if ring == 0:
                    tris.append((0, c, c2))
                else:
                    b2 = 1 + (ring - 1) * segs + (sgm + 1) % segs
                    tris += [(b, c, c2), (b, c2, b2)]
        mesh.add(shader, verts, norms, sts, tris)
    meshlib.write_md3(os.path.join(PARTS_DIR, name + "_blur.md3"), name + "_blur", mesh)


# ---------------------------------------------------------------- designs
# Modelled on the best of the old flat rim pictures (numbers: their place in
# the old alphabetical list), as generic designs without makers' names.

TAU = 2 * math.pi


def disc(n):
    """Width of a spoke that fills 1/n of the circle at the hub / at the rim."""
    return dict(w0=TAU * 11.5 / n, w1=TAU * (RI + 1.2) / n)


DESIGNS = {
    # classic five-spoke star (old 0, 9, 30)
    "star5": dict(label="Star 5", face_x=24.0, concave=5.0, hub_r=13.0,
                  spokes=[dict(n=5, w0=19.0, w1=15.0, bulge=-3.0, thick=5.5, chamfer=1.8)]),
    # five twin spokes (old 35, 36, 55)
    "split5": dict(label="Split 5", face_x=24.0, concave=6.0, hub_r=12.5, machined=True,
                   spokes=[dict(n=5, w0=16.0, w1=15.0, split=3.0, arm_w=0.42, thick=5.0, chamfer=1.0)]),
    # deep polished dish with five spokes (old 80, 81)
    "deep5": dict(label="Deep Dish 5", lip="dish", face_x=15.0, concave=3.0, hub_r=13.0, deep_lip=True, rivets=20,
                  spokes=[dict(n=5, w0=17.0, w1=12.0, thick=4.5, chamfer=1.4)]),
    # concave curved five spokes (old 52, 68, 96)
    "curve5": dict(label="Curve 5", face_x=24.5, concave=9.0, curve=1.2, hub_r=12.5,
                   spokes=[dict(n=5, w0=17.0, w1=14.0, bulge=-3.0, twist=0.32, twist_pow=1.5, thick=5.0, chamfer=1.6)]),
    # strongly twisted blades (old 17)
    "twist5": dict(label="Twister", face_x=24.0, concave=6.0, hub_r=12.0, machined=True,
                   spokes=[dict(n=5, w0=16.0, w1=19.0, bulge=-3.0, twist=0.85, twist_pow=1.2, thick=5.0, chamfer=1.0)]),
    # thin sharp five spokes, wide gaps (old 82)
    "blade5": dict(label="Blade 5", face_x=24.0, concave=8.0, hub_r=11.0,
                   spokes=[dict(n=5, w0=12.0, w1=6.0, thick=6.0, chamfer=1.6)]),
    # aero disc with five bean windows (old 4, 45, 46)
    "aero5": dict(label="Aero", face_x=24.5, concave=3.0, hub_r=13.5, machined=True, phase=math.pi / 5,
                  spokes=[dict(n=5, **disc(5), twist=0.25, thick=5.0, chamfer=1.2,
                               win=dict(shape="bean", rc=28.0, rr=11.0, w=16.0, pow=0.6))]),
    # dish with five teardrop windows (old 8, 116)
    "tear5": dict(label="Teardrop", face_x=23.0, concave=4.0, hub_r=13.0,
                  spokes=[dict(n=5, **disc(5), thick=5.0, chamfer=1.2,
                               win=dict(shape="tear", rc=29.0, rr=11.5, w=19.0))]),
    # flat disc with five round holes (old 73)
    "dial5": dict(label="Dial", face_x=25.0, concave=1.0, hub_r=12.0, machined=True,
                  spokes=[dict(n=5, **disc(5), thick=4.0, chamfer=1.0,
                               win=dict(shape="round", rc=28.0, rr=8.5))]),
    # disc with seven windows (old 47)
    "holes7": dict(label="Seven", face_x=23.5, concave=4.0, hub_r=13.0,
                   spokes=[dict(n=7, **disc(7), thick=5.0, chamfer=1.0,
                                win=dict(shape="slot", rc=29.0, rr=10.0, w=8.5, end=0.4))]),
    # turbine: many curved slits (old 92)
    "turbine": dict(label="Turbine", face_x=24.0, concave=4.0, hub_r=12.5, machined=True,
                    spokes=[dict(n=16, **disc(16), twist=0.55, thick=4.5, chamfer=0.6, steps=12,
                                 win=dict(shape="slot", rc=28.5, rr=11.5, w=3.4, end=0.35))]),
    # straight six spokes, motorsport (old 95)
    "six": dict(label="Rally 6", face_x=22.0, concave=6.0, curve=1.0, hub_r=13.0,
                spokes=[dict(n=6, w0=13.0, w1=12.0, thick=6.0, chamfer=1.4)]),
    # eight thick spokes on a flat face, white rally rim (old 91, 93)
    "rally8": dict(label="Rally 8", face_x=23.0, concave=2.0, hub_r=14.0, lip="paint",
                   spokes=[dict(n=8, w0=9.5, w1=12.0, thick=5.0, chamfer=1.2)]),
    # seven spokes (old 13)
    "star7": dict(label="Star 7", face_x=24.0, concave=5.0, hub_r=12.5,
                  spokes=[dict(n=7, w0=12.0, w1=10.0, bulge=-1.5, thick=5.0, chamfer=1.4)]),
    # ten straight spokes (old 22, 44)
    "spoke10": dict(label="Ten", face_x=24.0, concave=6.0, hub_r=12.0, machined=True,
                    spokes=[dict(n=10, w0=7.0, w1=6.0, thick=5.0, chamfer=1.0)]),
    # eight twin spokes (old 23, 24, 25)
    "split8": dict(label="Split 8", face_x=23.5, concave=6.0, hub_r=12.0,
                   spokes=[dict(n=8, w0=10.0, w1=10.0, split=2.2, arm_w=0.4, thick=4.5, chamfer=0.8)]),
    # twenty thin spokes (old 42, 114)
    "fan20": dict(label="Fan", face_x=24.0, concave=5.0, hub_r=13.5, steps=8,
                  spokes=[dict(n=20, w0=2.4, w1=2.6, thick=4.0, chamfer=0.5)],
                  rings=[(RI - 2.5, RI + 0.5, 23.7, 3.0)]),
    # cross-spoke mesh (old 20, 21, 28, 84)
    "mesh10": dict(label="Mesh", lip="dish", face_x=22.0, concave=7.0, hub_r=12.0, deep_lip=True, steps=10, rivets=20,
                   spokes=[dict(n=10, w0=4.2, w1=3.4, twist=0.62, straight=True, thick=4.0, chamfer=0.6),
                           dict(n=10, w0=4.2, w1=3.4, twist=-0.62, straight=True, thick=4.0, chamfer=0.6, lift=-0.3)],
                   rings=[(RI - 3.0, RI + 0.5, 21.6, 3.0)]),
    # extreme stepped deep dish: polished lip, rivet ring on the step, raised hub
    "megadish": dict(label="Mega Dish", lip="dish", face_x=-9.0, concave=-4.0, curve=1.3, hub_r=12.5, brake_x=-18.0,
                     step=dict(x=13.0, r=RI - 7.0), rivets=30, rivet_size=1.05,
                     spokes=[dict(n=6, w0=12.5, w1=9.0, bulge=-1.5, thick=5.5, chamfer=1.6)]),
    # Per's own rim, modelled in 3ds Max (source/f421_*.obj): ten spokes on
    # a deep polished lip, a ring of rivets
    "f421": dict(label="F421", source="f421_%d.obj", face_x=4.0, concave=0.0, brake_x=0.5, back=(-15.4, 41.0),
                 groups={"face": "paint", "lip": "lip:dish", "barrel": "lip:dish", "cap": "chrome", "emblem": "machined",
                         "nuts": "chrome", "rivets": "chrome"}),
    # Per's own rim, modelled in Blender (source/signature_*.obj): branching
    # concave spokes, a ring of rivets, a deep polished lip
    "signature": dict(label="Signature ONE", source="signature_%d.obj", face_x=7.3, concave=10.4, brake_x=-5.0,
                      back=(-14.0, 39.0),
                      groups={"face": "paint", "lip": "lip:dish", "cap": "chrome", "nuts": "chrome",
                              "rivets": "chrome"}),
    # cross-spoke mesh on a deep polished lip (old 51)
    "deepmesh": dict(label="Deep Mesh", lip="dish", face_x=14.0, concave=4.0, hub_r=12.0, deep_lip=True, steps=10, rivets=24,
                     spokes=[dict(n=8, w0=4.4, w1=3.8, twist=0.78, straight=True, thick=4.0, chamfer=0.6),
                             dict(n=8, w0=4.4, w1=3.8, twist=-0.78, straight=True, thick=4.0, chamfer=0.6, lift=-0.3)],
                     rings=[(RI - 3.0, RI + 0.5, 13.6, 3.0)]),
    # spider web: curved crossing spokes (old 40)
    "web": dict(label="Spider", face_x=23.5, concave=6.0, hub_r=12.0, machined=True, steps=12,
                spokes=[dict(n=7, w0=4.2, w1=3.4, twist=0.7, thick=4.5, chamfer=0.6),
                        dict(n=7, w0=4.2, w1=3.4, twist=-0.7, thick=4.5, chamfer=0.6, lift=-0.3)]),
    # six Y spokes (old 54, 61)
    "y6": dict(label="Y 6", face_x=24.0, concave=7.0, hub_r=12.0,
               spokes=[dict(n=6, w0=12.0, w1=12.0, split=3.0, split_at=0.45, arm_w=0.45, thick=5.0, chamfer=1.0)]),
    # five Y spokes (old bbs_rv, bor_type_s, fi_formula)
    "y5": dict(label="Y 5", face_x=24.0, concave=7.0, hub_r=12.5,
               spokes=[dict(n=5, w0=15.0, w1=14.0, split=2.5, split_at=0.5, arm_w=0.42, thick=5.0, chamfer=1.2)]),
    # six twin spokes (old fi_av3, mm_glide, q3r_rally13)
    "split6": dict(label="Split 6", face_x=24.0, concave=6.0, hub_r=12.5,
                   spokes=[dict(n=6, w0=13.0, w1=12.5, split=2.6, arm_w=0.42, thick=5.0, chamfer=1.0)]),
    # ten spokes held by a middle ring (old atp_7190, atp_spa, oz_nova)
    "ring10": dict(label="Ring 10", face_x=24.0, concave=6.0, hub_r=12.0, machined=True,
                   spokes=[dict(n=10, w0=6.0, w1=5.0, thick=5.0, chamfer=0.8)],
                   rings=[(25.0, 28.5, None, 4.0)]),
    # fifteen thin spokes (old brey_magic, carlsson_116, oz_superturismo)
    "spoke15": dict(label="Fifteen", face_x=24.0, concave=5.0, hub_r=13.0, steps=8,
                    spokes=[dict(n=15, w0=4.2, w1=4.0, thick=4.5, chamfer=0.6)]),
    # classic wire wheel with a knock-off spinner (old zagato_gtz)
    "wire": dict(label="Wire", lip="dish", face_x=20.0, concave=10.0, curve=1.0, hub_r=9.0, deep_lip=True, machined=True,
                 hub="chrome", steps=6,
                 spokes=[dict(n=24, w0=1.5, w1=1.3, twist=0.5, straight=True, thick=1.5, chamfer=0.3, top="chrome",
                              side="chrome"),
                         dict(n=24, w0=1.5, w1=1.3, twist=-0.5, straight=True, thick=1.5, chamfer=0.3, lift=-0.6,
                              top="chrome", side="chrome")],
                 spinner=True),
    # bottle cap: flat dish with ten small holes (old q3r_bastion)
    "cap10": dict(label="Bottle Cap", face_x=24.0, concave=3.0, curve=1.0, hub_r=13.0, lip="paint",
                  spokes=[dict(n=10, **disc(10), thick=4.0, chamfer=0.8,
                               win=dict(shape="round", rc=33.0, rr=3.8))]),
    # six spokes falling deep towards the hub (old q3r_stage6)
    "concave6": dict(label="Concave 6", face_x=25.5, concave=14.0, curve=0.8, hub_r=12.0,
                     spokes=[dict(n=6, w0=12.0, w1=11.0, thick=6.0, chamfer=1.4, steps=14)]),
    # eight bean windows like petals (old mm_daisy)
    "daisy8": dict(label="Daisy", face_x=24.0, concave=3.0, hub_r=13.0, cap="paint",
                   spokes=[dict(n=8, **disc(8), thick=4.5, chamfer=1.0,
                                win=dict(shape="bean", rc=27.0, rr=11.0, w=10.0, pow=0.8))]),
    # three wide spokes
    "tri3": dict(label="Tri", face_x=24.0, concave=6.0, hub_r=13.0, machined=True,
                 spokes=[dict(n=3, w0=22.0, w1=19.0, bulge=-4.0, twist=0.2, thick=5.5, chamfer=1.6)]),
    # four classic racing spokes
    "quad4": dict(label="Quad", face_x=23.5, concave=5.0, hub_r=13.5,
                  spokes=[dict(n=4, w0=17.0, w1=15.0, bulge=-2.0, thick=5.5, chamfer=1.6)]),
    # four twin spokes
    "cross4": dict(label="Cross 4", face_x=24.0, concave=6.0, hub_r=12.5, machined=True,
                   spokes=[dict(n=4, w0=16.0, w1=15.0, split=3.6, arm_w=0.42, thick=5.0, chamfer=1.0)]),
    # dish with two rings of eight holes
    "holes16": dict(label="Sixteen", face_x=23.5, concave=4.0, hub_r=12.5,
                    spokes=[dict(n=8, **disc(8), thick=4.5, chamfer=0.9,
                                 wins=[dict(shape="round", rc=21.5, rr=4.0), dict(shape="round", rc=34.0, rr=4.6)])]),
    # eight-window magnesium rally rim of the 60s
    "mini8": dict(label="Classic 8", lip="dish", face_x=23.0, concave=4.0, hub_r=13.5, deep_lip=True,
                  spokes=[dict(n=8, **disc(8), thick=5.0, chamfer=1.2,
                               win=dict(shape="tear", rc=28.5, rr=11.0, w=10.0))]),
    # snowflake: five spokes that fork early
    "snow5": dict(label="Flake", face_x=24.0, concave=6.0, hub_r=12.0, machined=True,
                  spokes=[dict(n=5, w0=14.0, w1=16.0, split=4.0, split_at=0.3, arm_w=0.4, thick=5.0, chamfer=1.0)]),
    # painted steel rally wheel with round holes (old 120)
    "steel": dict(label="Steelie", face_x=22.0, concave=6.0, curve=1.0, hub_r=14.0, lip="paint", hub="paint",
                  cap="dark",
                  spokes=[dict(n=8, **disc(8), thick=3.0, chamfer=0.8, steps=12,
                               win=dict(shape="round", rc=27.5, rr=5.4))]),
}


# ---------------------------------------------------------------- textures and shaders

def noise(size, cells, seed):
    return meshlib.noise(size, cells, seed)


def textures():
    for folder in (OUT, PARTS_DIR, BLUR_DIR):
        os.makedirs(folder, exist_ok=True)
    rng = np.random.default_rng(5)
    S = 256
    # sidewall: rubber, a little lighter on the bulge, subtle moulding rings
    v = np.linspace(0, 1, S)[:, None] * np.ones((1, S))
    base = 0.13 + 0.05 * np.sin(np.pi * v) + 0.02 * noise(S, 16, 3)
    base -= 0.03 * ((np.abs(v - 0.18) < 0.01) | (np.abs(v - 0.9) < 0.008))
    img = np.clip(np.stack([base, base, base * 1.02], -1), 0, 1)
    meshlib.write_tga(os.path.join(OUT, "sidewall.tga"), (img * 255).astype(np.uint8))
    # tread: blocks with a centre groove, two lateral grooves and sipes (u around, v across)
    W, H = 256, 128
    u = np.arange(W)[None, :] * np.ones((H, 1))
    vv = np.arange(H)[:, None] * np.ones((1, W)) / H
    g = np.full((H, W), 0.16)
    g -= 0.02 * noise(W, 16, 7)[:H, :W]
    grooves = (np.abs(vv - 0.5) < 0.03) | (np.abs(vv - 0.27) < 0.022) | (np.abs(vv - 0.73) < 0.022)
    g[grooves] = 0.05
    shoulder = (vv < 0.14) | (vv > 0.86)
    sipe = ((u + (vv * 40).astype(int)) % 32 < 3) & ~grooves
    g[sipe & ~shoulder] = 0.08
    g[((u % 32) < 4) & shoulder] = 0.06
    img = np.stack([g, g, g * 1.03], -1)
    meshlib.write_tga(os.path.join(OUT, "tread.tga"), (np.clip(img, 0, 1) * 255).astype(np.uint8))
    # metal: light grey, fine brushed noise; alpha = how much of the paint covers the reflection
    n = noise(S, 64, 11)
    m = 0.90 + 0.06 * n
    a = np.full((S, S), 0.85)
    img = np.dstack([m, m, m * 1.01, a])
    meshlib.write_tga(os.path.join(OUT, "metal.tga"), (np.clip(img, 0, 1) * 255).astype(np.uint8))
    # machined: brighter, concentric cutting rings (planar uv centred on the axle)
    yy, xx = np.mgrid[0:S, 0:S] / S - 0.5
    rr = np.hypot(xx, yy)
    m = 0.90 + 0.07 * np.sin(rr * 900) * 0.5 + 0.03 * n
    a = np.full((S, S), 0.7)
    img = np.dstack([m, m, m * 1.01, a])
    meshlib.write_tga(os.path.join(OUT, "machined.tga"), (np.clip(img, 0, 1) * 255).astype(np.uint8))
    # brake disc: dark steel, polished friction ring, slots
    ang = np.arctan2(yy, xx)
    d = 0.30 + 0.05 * n
    ring = (rr > 0.2) & (rr < 0.49)
    d[ring] = 0.48 + 0.08 * np.sin(rr[ring] * 600) + 0.04 * n[ring]
    slot = ring & (np.abs(((ang * 6 / np.pi + rr * 14) % 1.0) - 0.5) < 0.04)
    d[slot] = 0.2
    img = np.dstack([d, d * 0.98, d * 0.96])
    meshlib.write_tga(os.path.join(OUT, "brake.tga"), (np.clip(img, 0, 1) * 255).astype(np.uint8))
    # dark: barrel, nuts, back
    d = 0.22 + 0.04 * n
    meshlib.write_tga(os.path.join(OUT, "dark.tga"), (np.clip(np.dstack([d, d, d]), 0, 1) * 255).astype(np.uint8))
    # matte paint: no reflection, a fine grain
    m = 0.80 + 0.04 * n + 0.02 * noise(S, 128, 21)
    meshlib.write_tga(os.path.join(OUT, "matte.tga"), (np.clip(np.dstack([m, m, m]), 0, 1) * 255).astype(np.uint8))
    # brushed: concentric brushing round the axle (planar uv), streaks of uneven strength
    streak = noise(S, 128, 31)
    m = 0.84 + 0.08 * np.sin(rr * 2600 + 6 * streak) * (0.5 + 0.5 * noise(S, 8, 33)) + 0.03 * n
    a = np.full((S, S), 0.8)
    img = np.dstack([m, m, m * 1.01, a])
    meshlib.write_tga(os.path.join(OUT, "brushed.tga"), (np.clip(img, 0, 1) * 255).astype(np.uint8))
    # whitewall: a white band on the sidewall (v: bead 0 .. tread 1)
    base = 0.13 + 0.05 * np.sin(np.pi * v) + 0.02 * noise(S, 16, 3)
    band = (v > 0.24) & (v < 0.50)
    edge = np.clip(1.0 - np.minimum(np.abs(v - 0.24), np.abs(v - 0.50)) / 0.012, 0, 1) * band
    white = 0.90 + 0.03 * noise(S, 32, 41)
    w = np.where(band, white - 0.15 * edge, base)
    img = np.stack([w, w, w * 0.98], -1)
    meshlib.write_tga(os.path.join(OUT, "sidewall_white.tga"), (np.clip(img, 0, 1) * 255).astype(np.uint8))
    # slick: smooth rubber, a lighter scrubbed band in the middle
    W, H = 256, 128
    vv = np.arange(H)[:, None] * np.ones((1, W)) / H
    g = 0.13 + 0.03 * np.exp(-((vv - 0.5) / 0.25) ** 2) + 0.015 * noise(W, 64, 51)[:H, :W]
    img = np.stack([g, g, g * 1.02], -1)
    meshlib.write_tga(os.path.join(OUT, "tread_slick.tga"), (np.clip(img, 0, 1) * 255).astype(np.uint8))
    # gravel: the knobs are geometry; the carcass between them is dark and dusty
    g = 0.10 + 0.03 * noise(W, 32, 61)[:H, :W] + 0.02 * noise(W, 128, 62)[:H, :W]
    img = np.stack([g * 1.05, g, g * 0.95], -1)
    meshlib.write_tga(os.path.join(OUT, "tread_gravel.tga"), (np.clip(img, 0, 1) * 255).astype(np.uint8))


SHADERS = """// Generated by tools/carbuild/rims/make_wheels.py - do not edit.
// 3D tyres and rims. models/rims/paint takes the player's rim colour (rgbGen entity).

models/rims/tread
{
	{
		map models/rims/tread.tga
		rgbGen lightingDiffuse
	}
}

models/rims/sidewall
{
	{
		map models/rims/sidewall.tga
		rgbGen lightingDiffuse
	}
}

models/rims/paint
{
	{
		map $dynamicreflection
		tcGen environment
		rgbGen lightingDiffuse
	}
	{
		map models/rims/metal.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen lightingDiffuse
	}
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen entity
	}
}

models/rims/machined
{
	{
		map $dynamicreflection
		tcGen environment
		rgbGen lightingDiffuse
	}
	{
		map models/rims/machined.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen lightingDiffuse
	}
}

models/rims/dish
{
	{
		map $dynamicreflection
		tcGen environment
		rgbGen lightingDiffuse
	}
	{
		map $dynamicreflection
		tcGen environment
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.30 0.30 0.31 )
	}
	{
		map models/rims/machined.tga
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.20 0.20 0.21 )
	}
	{
		map models/rims/machined.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen lightingDiffuse
		alphaGen const 0.6
	}
}

models/rims/chrome
{
	{
		map $dynamicreflection
		tcGen environment
		rgbGen lightingDiffuse
	}
	{
		map models/rims/machined.tga
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.08 0.08 0.08 )
	}
}

models/rims/dark
{
	{
		map models/rims/dark.tga
		rgbGen lightingDiffuse
	}
}

models/rims/brake
{
	{
		map models/rims/brake.tga
		rgbGen lightingDiffuse
	}
}

// tyres other than the road tyre
models/rims/tread_gravel
{
	{
		map models/rims/tread_gravel.tga
		rgbGen lightingDiffuse
	}
}

models/rims/tread_slick
{
	{
		map models/rims/tread_slick.tga
		rgbGen lightingDiffuse
	}
}

models/rims/sidewall_white
{
	{
		map models/rims/sidewall_white.tga
		rgbGen lightingDiffuse
	}
}

// the rim finishes the player picks: drawn over <design>_paint.md3 (and a
// painted lip) as customShader; the colour is the entity colour
models/rims/paint_matte
{
	{
		map models/rims/matte.tga
		rgbGen lightingDiffuse
	}
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen entity
	}
}

models/rims/paint_brushed
{
	{
		map $dynamicreflection
		tcGen environment
		rgbGen lightingDiffuse
	}
	{
		map models/rims/brushed.tga
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen lightingDiffuse
	}
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen entity
	}
}

models/rims/paint_chrome
{
	{
		map $dynamicreflection
		tcGen environment
		rgbGen lightingDiffuse
	}
	{
		map $dynamicreflection
		tcGen environment
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.30 0.30 0.31 )
	}
	{
		map models/rims/machined.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen lightingDiffuse
		alphaGen const 0.5
	}
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen entity
	}
}

// blur discs (<design>_blur.md3): faded in with the wheel's speed (alphaGen entity)
"""


LABELS_H = os.path.join(ROOT, "engine", "code", "q3_ui", "ui_rally_garage_labels.h")


def write_labels():
    """The rim names for the menus: the UI_WHEEL_LABELS table."""
    with open(LABELS_H, encoding="utf-8") as f:
        text = f.read()
    a = text.index("#define UI_WHEEL_LABELS( ENTRY )")
    b = text.index("\n\n", a)
    rows = ["\tENTRY( \"%s\", \"%s\" )" % (k, DESIGNS[k]["label"]) for k in sorted(DESIGNS)]
    block = "#define UI_WHEEL_LABELS( ENTRY ) \\\n" + " \\\n".join(rows)
    text = text[:a] + block + text[b:]
    with open(LABELS_H, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


PARTS = ("", "_paint", "_lip")


def split_parts(mesh):
    """base (own finishes), paint (rim colour), lip (polished, can be painted)"""
    out = {part: meshlib.Mesh() for part in PARTS}
    for shader, pieces in mesh.parts.items():
        if shader == PAINT:
            out["_paint"].parts[shader] = pieces
        elif shader.startswith(LIP_TAG):
            out["_lip"].parts[shader[len(LIP_TAG):]] = pieces
        else:
            out[""].parts[shader] = pieces
    return out


def build(name, make, parts=False, design=None):
    """Writes name.md3 and its two LODs name_1.md3, name_2.md3; a rim in its
    parts (PARTS), its caliper and the geometry of its blur disc."""
    global DETAIL
    out = []
    for lod, detail in enumerate((1.0, 0.5, 0.25)):
        DETAIL = detail
        mesh = make()
        tris = 0
        for part, m in (split_parts(mesh).items() if parts else (("", mesh),)):
            path = os.path.join(PARTS_DIR if part else OUT, name + part + (".md3" if not lod else "_%d.md3" % lod))
            if not m.parts:
                if os.path.exists(path):
                    os.remove(path)
                continue
            tris += meshlib.write_md3(path, name + part, m)[2]
        out.append(tris)
        if parts and lod == 0:
            BLUR[name] = blur_geometry(design, mesh)
    DETAIL = 1.0
    if parts:
        meshlib.write_md3(os.path.join(PARTS_DIR, name + "_cal.md3"), name + "_cal", caliper(design))
    print("%-11s tris per LOD: %s" % (name, " / ".join(str(t) for t in out)))


def icons(names):
    sys.path.insert(0, HERE)
    import preview
    for name in names:
        img = preview.render(name, 128, 20.0)
        img.save(os.path.join(OUT, "icon_%s.tga" % name))


BLUR_SHADERS = """
models/rims/blur_@
{
	nopicmip
	sort 9
	{
		clampmap models/rims/blur/blur_@.tga
		blendFunc blend
		rgbGen lightingDiffuse
		alphaGen entity
	}
}

models/rims/blur_@_p
{
	nopicmip
	sort 10
	{
		clampmap models/rims/blur/blur_@_p.tga
		blendFunc blend
		rgbGen entity
		alphaGen entity
	}
}
"""


def shaders():
    """The shader file: the shared shaders and the two blur shaders of every design."""
    text = SHADERS
    for name in sorted(DESIGNS):
        text += BLUR_SHADERS.replace("@", name)
    return text


def main():
    names = sys.argv[1:] or sorted(DESIGNS)
    textures()
    with open(SHADER_FILE, "w", newline="\n") as f:
        f.write(shaders())
    for kind, (file, _, _) in TYRES.items():
        for inches in RIM_SIZES:
            build(file if inches == RIM_SIZE_BASE else "%s%d" % (file, inches), lambda: tyre(kind, inches))
    for name in names:
        build(name, lambda: rim(DESIGNS[name]), parts=True, design=DESIGNS[name])
        blur(name)
    write_labels()
    icons(names)


if __name__ == "__main__":
    main()
