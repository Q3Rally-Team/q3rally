"""MapBuilder: the brushes, entities and solids of a map as the generators build them."""

import math

from .geometry import DETAIL, cross, num, plane, polytope


class MapBuilder:
    """Collects the worldspawn brushes (or named groups of them, written as
    func_group), the point entities, the trigger brush entities and the
    collision boxes (solids, for the validation and the overview).

    floor: the height prisms reach down to (prism())."""

    def __init__(self, floor=0, detail=DETAIL):
        self.floor = floor
        self.detail = detail
        self.brushes = []
        self.groups = {}
        self.entities = []
        self.solids = []
        self.triggers = []

    def face(self, points, material, scale=0.5, detail=True, tex=None):
        """tex: (x offset, y offset, x scale, y scale) instead of the plain scale."""
        p = " ".join("( %s )" % " ".join(num(v) for v in xyz) for xyz in points)
        xo, yo, ss, ts = tex or (0, 0, scale, scale)
        return f"{p} {material} {num(xo)} {num(yo)} 0 {num(ss)} {num(ts)} {self.detail if detail else 0} 0 0"

    def brush(self, faces, group=None):
        text = "{\n" + "\n".join(faces) + "\n}"
        (self.brushes if group is None else self.groups.setdefault(group, [])).append(text)

    def prism(self, vertices, material, group=None):
        """A ground triangle down to the floor: textured top, caulk elsewhere."""
        face, floor = self.face, self.floor
        a, b, c = vertices
        faces = [face((a, c, b), material, scale=1),
                 face(plane((0, 0, -1), (0, 0, floor)), "common/caulk")]
        for p, q in ((a, b), (b, c), (c, a)):
            faces.append(face(((p[0], p[1], floor), p, q), "common/caulk"))
        self.brush(faces, group)

    def convex(self, planes, solid=True, scale=0.5, detail=True):
        """(outward normal, point, material[, texture fit]) planes."""
        self.brush([self.face(plane(q[0], q[1]), q[2], scale=scale, detail=detail, tex=q[3] if len(q) > 3 else None)
                    for q in planes])
        if solid:
            corners = polytope([(q[0], q[1]) for q in planes])
            if corners:
                self.solids.append((tuple(min(c[i] for c in corners) for i in range(3)),
                                    tuple(max(c[i] for c in corners) for i in range(3))))

    def obox(self, cx, cy, t, along, across, z0, z1, mat, side=None, solid=True, top=None, bottom=None, scale=0.5):
        """Box turned to the direction t (unit), centred on cx, cy."""
        n = (-t[1], t[0])
        side = side or mat
        self.convex([((t[0], t[1], 0), (cx + t[0] * along, cy + t[1] * along, z0), side),
                     ((-t[0], -t[1], 0), (cx - t[0] * along, cy - t[1] * along, z0), side),
                     ((n[0], n[1], 0), (cx + n[0] * across, cy + n[1] * across, z0), mat),
                     ((-n[0], -n[1], 0), (cx - n[0] * across, cy - n[1] * across, z0), mat),
                     ((0, 0, 1), (cx, cy, z1), top or side), ((0, 0, -1), (cx, cy, z0), bottom or side)],
                    solid=solid, scale=scale)

    def hexa(self, corners, mats, solid=True, scale=0.5, texfit=None):
        """Convex 8-corner block: corners 0-3 one end (ring order), 4-7 the other.
        mats: one material or a dict per face index (0 end a, 1 end b, 2-5 sides).
        texfit: face index -> (x offset, y offset, x scale, y scale)."""
        c = [sum(p[i] for p in corners) / 8 for i in range(3)]
        quads = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        planes = []
        for k, q in enumerate(quads):
            p0, p1, p2 = corners[q[0]], corners[q[1]], corners[q[2]]
            n = cross(tuple(b - a for a, b in zip(p0, p1)), tuple(b - a for a, b in zip(p0, p2)))
            if sum(nc * (pc - cc) for nc, pc, cc in zip(n, p0, c)) < 0:
                n = tuple(-v for v in n)
            m = mats.get(k, mats.get("default")) if isinstance(mats, dict) else mats
            planes.append((n, p0, m, (texfit or {}).get(k)))
        self.convex(planes, solid=solid, scale=scale)

    def boulder(self, ground, x, y, radius, tall, seed, mat):
        """A rough rock of 16 planes sitting on the ground (a function x, y -> z)."""
        z0 = min(ground(x + dx, y + dy) for dx in (-radius, 0, radius) for dy in (-radius, 0, radius))
        centre = (x, y, z0)
        planes = [((0, 0, -1), (x, y, z0 - 24), mat), ((0, 0, 1), (x, y, z0 + tall), mat)]
        rnd = abs(math.sin(seed * 12.9898) * 43758.5453) % 233280
        for k in range(14):
            rnd = (rnd * 9301 + 49297) % 233280
            jitter = rnd / 233280
            if k < 7:
                azimuth = (k + 0.4 * jitter) * 2 * math.pi / 7 + seed
                elevation = math.radians(4 + 10 * jitter)
                reach = radius * (0.85 + 0.25 * jitter)
            else:
                azimuth = (k - 7 + 0.5 * jitter) * 2 * math.pi / 7 + seed + 0.3
                elevation = math.radians(30 + 30 * ((k * 7 + int(seed * 3)) % 5) / 4)
                reach = radius * (0.7 + 0.25 * jitter)
            n = (math.cos(azimuth) * math.cos(elevation), math.sin(azimuth) * math.cos(elevation), math.sin(elevation))
            reach = reach * (1 - n[2]) + tall * 0.92 * n[2]
            planes.append((n, tuple(c + nc * reach for c, nc in zip(centre, n)), mat))
        self.convex(planes)

    def box(self, lo, hi, material, collision=True, faces=None, scale=0.5):
        """Axis aligned box; faces: per side ("bot", "top", "-x", "+x", "-y", "+y") material."""
        x1, y1, z1 = lo
        x2, y2, z2 = hi
        assert x2 > x1 and y2 > y1 and z2 > z1, (lo, hi)
        keys = ("bot", "top", "-x", "+x", "-y", "+y")
        normals = ((0, 0, -1), (0, 0, 1), (-1, 0, 0), (1, 0, 0), (0, -1, 0), (0, 1, 0))
        points = ((x1, y1, z1), (x2, y2, z2), (x1, y1, z1), (x2, y2, z2), (x1, y1, z1), (x2, y2, z2))
        self.brush([self.face(plane(n, p), (faces or {}).get(k, material), scale=scale)
                    for k, n, p in zip(keys, normals, points)])
        if collision:
            self.solids.append((lo, hi))

    def entity(self, classname, x, y, z, **keys):
        fields = {"classname": classname, "origin": f"{round(x)} {round(y)} {round(z)}", **keys}
        self.entities.append(fields)
        return fields
