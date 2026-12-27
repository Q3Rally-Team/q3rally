"""Bake two MD3 frames for the main-menu snow cover. Run after changing a car body."""
from pathlib import Path

import numpy as np

import md3


PLAYERS = Path(__file__).resolve().parents[2] / 'baseq3r/models/players'
# These meshes include cockpit detail in the painted body itself.
OPEN_COCKPITS = {'roadster': (-20, 23, 18.5), 'cobra': (-26, 2, 17.5)}


def exterior(name):
    name = name.lower().removeprefix('b_')
    return (name.startswith(('body', 'main', 'hood', 'roof', 'door', 'bumper', 'spoiler'))
            or name in ('fbumper', 'rbumper', 'spoil', 'ldoor', 'rdoor'))


def top_surface(body, xs, ys):
    """First vertical hit including glass and interior as blockers."""
    triangles = []
    eligible = []
    for surface in body.surfs:
        xyz = np.asarray(surface.frames[0])[:, :3] / 64
        triangles.extend(xyz[np.asarray(surface.tris)])
        eligible.extend([exterior(surface.name)] * len(surface.tris))
    tri = np.asarray(triangles)
    ab, ac = tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]
    normal = np.cross(ab, ac)
    nz = normal[:, 2]
    # Snow stays on surfaces flatter than about 35 degrees; on the steep nose
    # and bumpers it slid off and the cap overhung the paint.
    allowed = np.asarray(eligible) & (abs(nz) > 0.82 * np.linalg.norm(normal, axis=1))
    xmin, xmax = tri[:, :, 0].min(axis=1), tri[:, :, 0].max(axis=1)
    height = np.full((len(xs), len(ys)), np.nan)
    for i, x in enumerate(xs):
        ids = np.flatnonzero((xmin <= x) & (x <= xmax) & (abs(nz) > 1e-8))
        if not len(ids):
            continue
        dx = x - tri[ids, 0, 0, None]
        dy = ys - tri[ids, 0, 1, None]
        u = (dx * ac[ids, 1, None] - dy * ac[ids, 0, None]) / nz[ids, None]
        v = (dy * ab[ids, 0, None] - dx * ab[ids, 1, None]) / nz[ids, None]
        z = tri[ids, 0, 2, None] + u * ab[ids, 2, None] + v * ac[ids, 2, None]
        z[(u < 0) | (v < 0) | (u + v > 1)] = -np.inf
        hit = z.argmax(axis=0)
        highest = z[hit, np.arange(len(ys))]
        keep = allowed[ids[hit]] & np.isfinite(highest)
        height[i, keep] = highest[keep]
    return height


def bake(path):
    body = md3.load(path)
    lo, hi = np.array(body.frames[0][:6]).reshape(2, 3)
    pitch = (hi[0] - lo[0]) / 84
    xs, ys = [np.arange(a + pitch * .31, b, pitch) for a, b in zip(lo[:2], hi[:2])]
    z = top_surface(body, xs, ys)
    # Nothing on the lower part of the body (bumpers, sills): only the top.
    z[z < hi[2] - .55 * (hi[2] - lo[2])] = np.nan
    if path.parent.name in OPEN_COCKPITS:
        rear, front, width = OPEN_COCKPITS[path.parent.name]
        z[(xs[:, None] > rear) & (xs[:, None] < front) & (abs(ys) < width)] = np.nan

    # Drop cells across gaps and near-vertical steps (spoilers, glass, wheel wells).
    cells = []
    for i in range(len(xs) - 1):
        for j in range(len(ys) - 1):
            a, b, c, d = (i, j), (i, j+1), (i+1, j+1), (i+1, j)
            for face in ((a, b, c), (a, c, d)):
                heights = [z[p] for p in face]
                if np.isfinite(heights).all() and np.ptp(heights) < pitch * 1.8:
                    cells.append(face)

    points = sorted({p for face in cells for p in face})
    index = {p: k for k, p in enumerate(points)}
    faces = np.array([[index[p] for p in face] for face in cells])
    xyz = np.array([[xs[i], ys[j], z[i, j] + .08] for i, j in points])
    edges, counts = np.unique(np.sort(faces[:, [0, 1, 1, 2, 2, 0]].reshape(-1, 2), axis=1),
                              axis=0, return_counts=True)
    # Ease the edge back onto the paint over six cells. A steep rim gets no
    # powder (alphaGen snow fades out on steep faces) and, inside the faded
    # edge band, looked transparent from the side once the cap was thick.
    distance = np.full(len(points), 6.)
    distance[edges[counts == 1]] = 0
    a, b = edges.T
    for _ in range(6):
        np.minimum.at(distance, a, distance[b] + 1)
        np.minimum.at(distance, b, distance[a] + 1)
    t = np.minimum(1, distance / 6)
    x, y = xyz[:, :2].T
    # Thinner on slopes: the flatness of the paint under each point.
    gx, gy = np.gradient(np.where(np.isfinite(z), z, np.nanmean(z)), pitch)
    flat = 1 / np.sqrt(1 + gx ** 2 + gy ** 2)
    flatness = np.clip((np.array([flat[i, j] for i, j in points]) - .82) / .13, .2, 1)
    depth = pitch * (3.6 + .40 * np.sin(.15 * x + .09 * y) + .25 * np.cos(.21 * y)) * flatness
    raised = xyz.copy()
    raised[:, 2] += (.06 + .94 * t * t * (3 - 2 * t)) * depth

    snow = md3.Model()
    snow.name, snow.flags, snow.tags, snow.frames = 'snow', 0, [[], []], []
    surface = md3.Surf()
    surface.name, surface.flags = 'snow', 0
    surface.shaders = [('menu/ui/winter_powder', 0)]
    # The base layer samples an opacity ramp across the outer grid cell.
    # The powder layer projects its grain directly from model coordinates.
    # Only the outermost cell fades onto the paint; the rest of the rim is opaque.
    surface.st = [(max(0, 1 - d), .5) for d in distance]
    surface.tris, surface.frames = faces, []
    for positions in (xyz, raised):
        vertices = positions[faces]
        normals = np.cross(vertices[:, 2]-vertices[:, 0], vertices[:, 1]-vertices[:, 0])
        smooth = np.zeros_like(positions)
        for corner in faces.T:
            np.add.at(smooth, corner, normals)
        surface.frames.append([(*np.rint(p * 64).astype(int), md3.enc_normal(*n))
                               for p, n in zip(positions, smooth)])
        snow.frames.append([*positions.min(axis=0), *positions.max(axis=0),
                            0, 0, 0, np.linalg.norm(positions, axis=1).max(), b'snow'])
    snow.surfs = [surface]
    md3.save(snow, path.with_name('showroom_snow.md3'))


if __name__ == '__main__':
    for body_path in sorted(PLAYERS.glob('*/body.md3')):
        bake(body_path)
