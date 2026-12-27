"""Race: start, checkpoints and finish across the road, the start grid, the
bot route (.bpd, see g_rally_tools.c) and the intro camera flight."""

import math

from .geometry import plane


class Race:
    """course: the Course (with its half_width set); builder: the MapBuilder.

    start_at, finish_at: units from either end of the centre line.
    route_tol: how far the bot route (Bezier between checkpoints) may stray
    from the centre line; route_span: at most this many samples between two
    checkpoints; handle_max: longest Bezier handle (shared by the segments
    either side). bounds: the script's BOUNDS dict, gets i_start and i_finish.
    checkpoints: report rows per checkpoint; route: (sample, handle) per
    checkpoint for the .bpd."""

    def __init__(self, course, builder, name, root, start_at, finish_at, route_tol=64, route_span=110,
                 handle_max=900, bounds=None):
        self.course = course
        self.builder = builder
        self.name = name
        self.root = root
        self.start_at, self.finish_at = start_at, finish_at
        self.route_tol, self.route_span, self.handle_max = route_tol, route_span, handle_max
        self.bounds = {} if bounds is None else bounds
        self.checkpoints = []
        self.route = []

    # ------------------------------------------------------------ bot route

    def bez_point(self, i):
        x, y, z = self.course.road_point(i)
        return (x, y, z + 40)

    def bez_handle(self, i, length):
        """Handle along the road at sample i (3D: it follows the gradient)."""
        C = self.course
        j0, j1 = C.idx(i - 1), C.idx(i + 1)
        dz = (C.road_z(C.s[j1]) - C.road_z(C.s[j0])) / max(1.0, C.s[j1] - C.s[j0])
        return (C.tan[i][0] * length, C.tan[i][1] * length, dz * length)

    def bez_error(self, a, b, ha, hb):
        """Largest gap between the cubic a..b (handles ha out of a, hb into b, as
        g_race_route.c builds it) and the centre line between the two samples."""
        import numpy as np
        p0, p3 = np.array(self.bez_point(a)[:2]), np.array(self.bez_point(b)[:2])
        c1, c2 = p0 + np.array(ha[:2]), p3 - np.array(hb[:2])
        n = max(24, (b - a) * 2)
        t = np.linspace(0, 1, n)[:, None]
        curve = ((1 - t) ** 3) * p0 + 3 * t * (1 - t) ** 2 * c1 + 3 * t * t * (1 - t) * c2 + t ** 3 * p3
        line = np.array(self.course.path[a:b + 1])
        d = np.sqrt(((curve[:, None, :] - line[None, :, :]) ** 2).sum(-1))
        return max(d.min(1).max(), d.min(0).max())

    def plan_checkpoints(self, i0, i1):
        """Checkpoints where the bot route needs them: from the start line on, each
        one as far along as a single cubic (the BPD segment the bots drive) still
        follows the road within route_tol. Returns [(sample, handle length)] and
        keeps the handles for write_bpd()."""
        bez_point, bez_handle, bez_error = self.bez_point, self.bez_handle, self.bez_error
        ROUTE_SPAN, ROUTE_TOL, HANDLE_MAX = self.route_span, self.route_tol, self.handle_max

        def straight(a, b):
            pa, pb = bez_point(a), bez_point(b)
            return tuple((q - p) / 3 for p, q in zip(pa, pb))

        def candidates(prev, hprev):
            cands = []
            for j in range(prev + 6, min(i1 - 6, prev + ROUTE_SPAN) + 1, 2):
                chord = math.dist(bez_point(prev)[:2], bez_point(j)[:2])
                ho = straight(prev, j) if hprev is None else hprev
                for f in (0.15, 0.22, 0.3, 0.36, 0.42, 0.5, 0.6):
                    length_j = min(chord * f, HANDLE_MAX)
                    hj = bez_handle(j, length_j)
                    if bez_error(prev, j, ho, hj) <= ROUTE_TOL:
                        cands.append((j, length_j, hj))
                        break
            return sorted(cands, key=lambda c: -c[0])

        def finishes(prev, hprev):
            h_out = straight(prev, i1) if hprev is None else hprev
            return i1 - prev <= ROUTE_SPAN and bez_error(prev, i1, h_out, straight(prev, i1)) <= ROUTE_TOL

        # depth first, farthest checkpoint first; back up when a handle leaves no way on
        stack = [(i0, None, candidates(i0, None))]
        chosen = []
        while True:
            prev, hprev, cands = stack[-1]
            if finishes(prev, hprev):
                break
            if not cands:
                stack.pop()
                if not stack:
                    raise SystemExit("no checkpoint plan fits the road")
                chosen.pop()
                continue
            j, length_j, hj = cands.pop(0)
            chosen.append((j, length_j, hj))
            stack.append((j, hj, candidates(j, hj)))
        self.route.extend((j, hj) for j, _, hj in chosen)
        return [(j, length_j) for j, length_j, _ in chosen]

    # ------------------------------------------------------------ triggers and grid

    def trigger(self, classname, i, number=None, target=None):
        """Thin trigger across the road; it must not reach a neighbouring leg."""
        C, face = self.course, self.builder.face
        PATH, TAN, NOR, S, SAMPLE, half_width = C.path, C.tan, C.nor, C.s, C.sample, C.half_width
        (px, py), t, n = PATH[i], TAN[i], NOR[i]
        hw = half_width(S[i])
        z = C.road_z(S[i])
        reach = hw + 200
        for j in C.nearby(px, py, 1400):
            if abs(j - i) * SAMPLE > 1500:
                dlat = (PATH[j][0] - px) * n[0] + (PATH[j][1] - py) * n[1]
                dalong = (PATH[j][0] - px) * t[0] + (PATH[j][1] - py) * t[1]
                if abs(dalong) < half_width(S[j]) + 80:
                    reach = min(reach, abs(dlat) - half_width(S[j]) - 40)
        reach = max(reach, hw + 40)
        keys = {"classname": classname}
        if number is not None:
            keys["number"] = str(number)
        if target:
            keys["target"] = target
        tex = "common/checkpoint" if classname == "rally_checkpoint" else "common/startfinish"
        planes = [((t[0], t[1], 0), (px + t[0] * 24, py + t[1] * 24, z), tex),
                  ((-t[0], -t[1], 0), (px - t[0] * 24, py - t[1] * 24, z), tex),
                  ((n[0], n[1], 0), (px + n[0] * reach, py + n[1] * reach, z), tex),
                  ((-n[0], -n[1], 0), (px - n[0] * reach, py - n[1] * reach, z), tex),
                  ((0, 0, 1), (px, py, z + 400), tex),
                  ((0, 0, -1), (px, py, z - 100), tex)]
        body = "\n".join(face(plane(nn, p), m, detail=False) for nn, p, m in planes)
        self.builder.triggers.append("{\n" + "\n".join(f'"{k}" "{v}"' for k, v in keys.items()) + "\n{\n" + body + "\n}\n}")
        if target:
            x, y, zz = C.road_point(i)
            self.builder.entity("info_notnull", x, y, zz + 40, targetname=target, angle=f"{C.heading_deg(i):.0f}")
        return reach

    def build_course(self):
        """Start, checkpoints (one per section, more on long ones), finish, grid."""
        C, entity = self.course, self.builder.entity
        idx, road_point, heading_deg, SAMPLE = C.idx, C.road_point, C.heading_deg, C.sample
        L = C.length()
        i0, i1 = C.at(self.start_at), C.at(L - self.finish_at)
        self.bounds.update(i_start=i0, i_finish=i1)
        self.trigger("rally_start", i0, target="start")
        for k, (i, h) in enumerate(self.plan_checkpoints(i0, i1), 1):
            reach = self.trigger("rally_checkpoint", i, number=k, target=f"cp{k}")
            self.checkpoints.append({"number": k, "sample": i, "fraction": round(i / len(C.path), 3),
                                     "half_reach": round(reach), "handle": round(h)})
        self.trigger("rally_finish", i1, target="finish")
        # start grid: 4 rows of 2, staggered, behind the line
        for row in range(4):
            for col, lat in enumerate((-110, 110)):
                j = idx(i0 - int((170 + row * 180 + col * 90) / SAMPLE))
                x, y, z = road_point(j, lat)
                entity("info_player_start", x, y, z + 48, angle=f"{heading_deg(j):.0f}")
        j = idx(i0 - int(880 / SAMPLE))
        x, y, z = road_point(j)
        entity("info_player_deathmatch", x, y, z + 48, angle=f"{heading_deg(j):.0f}")

    # ------------------------------------------------------------ files

    def write_bpd(self):
        """maps/<name>.bpd: checkpoint number : point : handle (see g_rally_tools.c)."""
        lines = []
        for k, (i, h) in enumerate(self.route, 1):
            p = self.bez_point(i)
            lines.append(f"{k} : {p[0]:.3f} {p[1]:.3f} {p[2]:.3f} : {h[0]:.3f} {h[1]:.3f} {h[2]:.3f}")
        target = self.root / "baseq3r" / "maps" / f"{self.name}.bpd"
        target.write_text("\n".join(lines) + "\n", encoding="ascii")

    def write_route(self):
        """Intro camera flight along the course (same format as the recorded routes)."""
        C = self.course
        PATH, ZTAB, SAMPLE, idx = C.path, C.ztab, C.sample, C.idx
        n = len(PATH)
        v = C.speed_profile()
        lines = ["Q3RALLY_INTRO_ROUTE 1", f"map {self.name}", "track_length 1", "track_reversed 0"]
        frames, t = [], 0.0
        target = 20.0
        total = sum(SAMPLE / max(120.0, v[k]) for k in range(n))
        for k in range(0, n, 2):
            x, y, z = C.road_point(k)
            j = idx(k + 1)
            pitch = -math.degrees(math.atan2(ZTAB[j] - ZTAB[k], SAMPLE))
            frames.append(f"{round(t * 1000)} {x:.3f} {y:.3f} {z + 60:.3f} {pitch:.3f} {C.heading_deg(k):.3f} 0.000")
            t += sum(SAMPLE / max(120.0, v[idx(k + m)]) for m in range(2)) * target / total
        lines.append(f"frames {len(frames)}")
        out = self.root / "baseq3r" / "intro_routes"
        out.mkdir(parents=True, exist_ok=True)
        (out / f"{self.name}_tl1_rev0.route").write_text("\n".join(lines + frames) + "\n", encoding="ascii")
