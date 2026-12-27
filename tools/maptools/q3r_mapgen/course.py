"""Course: a road centre line through control points, sampled every SAMPLE units."""

import math


class Course:
    """The centre line of a road, built from control points (x, y, height)
    through a Catmull-Rom spline and resampled every `sample` units.

    Per sample: path (x, y), s (arc length), tan (unit direction), nor (unit
    normal, left of the driving direction), kappa (smoothed curvature) and
    ztab (road height, filled by the script's height profile). ctrl_s: the
    arc length of every control point.

    The script hands over what differs between maps:
      bank(i)        cross fall at a sample (default: from the curvature)
      half_width(s)  half the road width at arc length s (required by Race)"""

    def __init__(self, ctrl, sample, bucket=512):
        self.ctrl = ctrl
        self.sample = sample
        self.bucket = bucket
        self.path, self.s, self.tan, self.nor, self.kappa, self.ztab = [], [], [], [], [], []
        self.ctrl_s = []
        self.hash = {}
        self.bank = self.default_bank
        self.half_width = None

    # ------------------------------------------------------------ centre line

    def build_path(self):
        CTRL, SAMPLE = self.ctrl, self.sample
        PATH, S, TAN, NOR, KAPPA = self.path, self.s, self.tan, self.nor, self.kappa
        pts2 = [(p[0], p[1]) for p in CTRL]
        pts = [pts2[0]] + pts2 + [pts2[-1]]
        dense, marks = [], []
        for i in range(1, len(pts) - 2):
            p0, p1, p2, p3 = pts[i - 1], pts[i], pts[i + 1], pts[i + 2]
            marks.append(len(dense))
            n = max(4, int(math.dist(p1, p2) / 8))
            for k in range(n):
                t = k / n
                dense.append(tuple(0.5 * ((2 * p1[j]) + (-p0[j] + p2[j]) * t
                                          + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t * t
                                          + (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t ** 3)
                                   for j in range(2)))
        marks.append(len(dense))
        dense.append(pts2[-1])
        # arc length of the dense polyline, the control points' positions on it
        acc_d = [0.0]
        for a, b in zip(dense, dense[1:]):
            acc_d.append(acc_d[-1] + math.dist(a, b))
        self.ctrl_s.extend(acc_d[m] for m in marks)
        PATH.append(dense[0])
        acc = 0.0
        for a, b in zip(dense, dense[1:]):
            seg = math.dist(a, b)
            while acc + seg >= SAMPLE:
                t = (SAMPLE - acc) / seg
                a = (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)
                seg = math.dist(a, b)
                PATH.append(a)
                acc = 0.0
            acc += seg
        n = len(PATH)
        for i, p in enumerate(PATH):
            S.append(i * SAMPLE)
            q0, q1 = PATH[max(0, i - 1)], PATH[min(n - 1, i + 1)]
            d = math.dist(q0, q1)
            t = ((q1[0] - q0[0]) / d, (q1[1] - q0[1]) / d)
            TAN.append(t)
            NOR.append((-t[1], t[0]))                     # left of the driving direction
        heading = [math.atan2(t[1], t[0]) for t in TAN]
        raw = []
        for i in range(n):
            a, b = heading[max(0, i - 1)], heading[min(n - 1, i + 1)]
            db = (b - a + math.pi) % (2 * math.pi) - math.pi
            raw.append(db / (2 * SAMPLE))
        w = 8
        for i in range(n):
            part = raw[max(0, i - w): i + w + 1]
            KAPPA.append(sum(part) / len(part))

    def length(self):
        return self.s[-1]

    def road_z(self, s):
        n = len(self.path)
        u = min(n - 1.0, max(0.0, s / self.sample))
        i = min(n - 2, int(u))
        t = u - i
        return self.ztab[i] * (1 - t) + self.ztab[i + 1] * t

    def default_bank(self, i):
        return max(-0.08, min(0.08, -120 * self.kappa[i]))

    def idx(self, i):
        return max(0, min(len(self.path) - 1, i))

    def at(self, s):
        """The sample at arc length s."""
        return self.idx(int(round(s / self.sample)))

    def sample_at(self, x, y):
        """Nearest sample to a point (used to find the sections from the control points)."""
        PATH = self.path
        return min(range(len(PATH)), key=lambda i: (PATH[i][0] - x) ** 2 + (PATH[i][1] - y) ** 2)

    def heading_deg(self, i):
        return math.degrees(math.atan2(self.tan[i][1], self.tan[i][0])) % 360

    def road_point(self, i, lat=0.0):
        (px, py), n = self.path[i], self.nor[i]
        x, y = px + n[0] * lat, py + n[1] * lat
        return x, y, self.road_z(self.s[i]) + self.bank(i) * lat

    def local(self, i, x, y):
        """Continuous position along the course, signed lateral offset (left +).
        Beyond the ends the road ends in a round head."""
        PATH, TAN, NOR, S, SAMPLE = self.path, self.tan, self.nor, self.s, self.sample
        px, py = PATH[i]
        dx, dy = x - px, y - py
        along = dx * TAN[i][0] + dy * TAN[i][1]
        lat = dx * NOR[i][0] + dy * NOR[i][1]
        if (i == 0 and along < 0) or (i == len(PATH) - 1 and along > 0):
            return S[i], math.copysign(math.hypot(lat, along), lat or 1)
        s = S[i] + max(-SAMPLE / 2, min(SAMPLE / 2, along))
        return s, lat

    def speed_profile(self):
        """A car's speed per sample (units/s): limited by the bends, built up
        from the start and braked down before every bend."""
        PATH, KAPPA, ZTAB, SAMPLE = self.path, self.kappa, self.ztab, self.sample
        vmax, alat, acc, brake = 560.0, 900.0, 160.0, 450.0
        n = len(PATH)
        lim = [min(vmax, math.sqrt(alat / max(1e-6, abs(KAPPA[i])))) for i in range(n)]
        v = lim[:]
        v[0] = 0.0
        for i in range(1, n):
            g = (ZTAB[i] - ZTAB[i - 1]) / SAMPLE
            v[i] = min(lim[i], math.sqrt(max(0.0, v[i - 1] ** 2 + 2 * (acc - 800 * g) * SAMPLE)))
        for i in range(n - 2, -1, -1):
            v[i] = min(v[i], math.sqrt(v[i + 1] ** 2 + 2 * brake * SAMPLE))
        return v

    # ------------------------------------------------------------ spatial lookups

    def hash_path(self):
        BUCKET = self.bucket
        for i, (x, y) in enumerate(self.path):
            self.hash.setdefault((int(x // BUCKET), int(y // BUCKET)), []).append(i)

    def nearby(self, x, y, radius):
        BUCKET, HASH = self.bucket, self.hash
        r = int(radius // BUCKET) + 1
        bx, by = int(x // BUCKET), int(y // BUCKET)
        for gx in range(bx - r, bx + r + 1):
            for gy in range(by - r, by + r + 1):
                yield from HASH.get((gx, gy), ())

    def leg_nearest(self, x, y, radius):
        """The closest centre line sample of every part of the course in reach."""
        PATH = self.path
        cand = sorted(i for i in self.nearby(x, y, radius)
                      if abs(x - PATH[i][0]) <= radius and abs(y - PATH[i][1]) <= radius)
        groups, prev = [], -10
        for i in cand:
            if i - prev > 2:
                groups.append([])
            groups[-1].append(i)
            prev = i
        return [min(g, key=lambda i: (x - PATH[i][0]) ** 2 + (y - PATH[i][1]) ** 2) for g in groups]

    def nearest(self, x, y, radius=2000):
        PATH = self.path
        best, bi = 1e18, 0
        for i in self.nearby(x, y, radius):
            d = (x - PATH[i][0]) ** 2 + (y - PATH[i][1]) ** 2
            if d < best:
                best, bi = d, i
        return math.sqrt(best), bi


def strip(course, builder, i0, i1, lat0, lat1, z0, z1, mats, step=2, follow=True, solid=True, scale=0.5):
    """Blocks along the centre line from sample i0 to i1, lateral lat0..lat1
    (left +; either may be a function of the sample, so the block follows a
    changing road width). follow: heights relative to the road surface."""
    idx, road_z, bank = course.idx, course.road_z, course.bank
    PATH, NOR, S = course.path, course.nor, course.s
    for k in range(i0, i1, step):
        a, b = idx(k), idx(min(k + step, i1))
        if a == b:
            continue
        corners = []
        for j in (a, b):
            (px, py), n = PATH[j], NOR[j]
            l0 = lat0(j) if callable(lat0) else lat0
            l1 = lat1(j) if callable(lat1) else lat1
            for lat, z in ((l0, z0), (l1, z0), (l1, z1), (l0, z1)):
                zz = z + (road_z(S[j]) + bank(j) * lat if follow else 0)
                corners.append((px + n[0] * lat, py + n[1] * lat, zz))
        builder.hexa(corners, mats, solid=solid, scale=scale)
