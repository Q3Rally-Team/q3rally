"""Driving school, lesson 8 "Race" (q3r_school_08): a race against two bots, at sunset on the test track.

python3 tools/maptools/make_school_08.py   writes baseq3r/maps/q3r_school_08.map, .bpd and scripts/q3r_school_08.arena

Everything together on about 1.1 km: a start grid for four, a long straight
into a 90° left (brake points), a hairpin, a gravel straight over a crest, a
fast right, a NOS straight and a last right to the finish. Two bots ("bots",
"botskill" in the arena) race along; the countdown starts with the briefing's
Start. The place gives the medal.

The bots drive the Bezier route of maps/q3r_school_08.bpd: one record per
checkpoint (its point and handle), each cubic between two checkpoints fitted to
the road's middle (fit_handles()). The AAS file comes from bspc:
  bspc -forcesidesvisible -optimize -bsp2aas baseq3r/maps/q3r_school_08.bsp

The look: the track on asphalt with edge lines (the gravel straight and its
crest as before), pit garages along the start straight, a grandstand
opposite, floodlight masts (lit, baked), tyre barriers round the corners,
the control tower close by; the sunset behind the start straight.
"""
import math

from school_lib import ROOT, School, corner, nearest, board_textures, OWN

s = School('q3r_school_08', stations=1, message='Race')
HALF = 320
P = [(-1600, 0), (8000, 0), (8000, 4000), (7100, 4000), (7100, 2000), (2000, 2000), (2000, 6000), (9500, 6000),
     (9500, 2400)]
R = [700, 450, 450, 600, 900, 1500, 700]     # the hairpin's legs 900 apart: their gates must not reach across
road = s.road(P, half=HALF, radii=R)
n = len(road)
board_textures(['board_gravel'])

# the start: the line at x 0, a grid of four behind it
i_start = nearest(road, 0, 0)
s.gate('rally_start', road, i_start, HALF, target='start')
for k, (x, y) in enumerate(((-260, -140), (-460, 140), (-660, -140), (-860, 140))):
    for cls in ('info_player_start', 'info_player_deathmatch'):
        s.entity(cls, (x, y, 48), angle='0')
s.entity('info_player_intermission', (-1400, 0, 500), angles='25 0 0')
s.obox(-1590, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')

# the checkpoints: before the first corner, after it, the hairpin's middle, after each corner
CP = [(6200, 0), (8000, 2300), (7550, 4000), (7100, 3000), (4800, 2000), (2000, 3700), (6000, 6000), (9500, 4300)]
cps = [nearest(road, x, y) for x, y in CP]
i_finish = n - 30


def bez(p0, h0, p1, h1, t):
    a, b, c, d = p0, (p0[0] + h0[0], p0[1] + h0[1]), (p1[0] - h1[0], p1[1] - h1[1]), p1
    u = 1 - t
    return tuple(u * u * u * a[k] + 3 * u * u * t * b[k] + 3 * u * t * t * c[k] + t * t * t * d[k] for k in range(2))


def seg_error(i0, h0, i1, h1):
    """How far the cubic from sample i0 to i1 strays from the road's middle (the worst sample)."""
    p0, p1 = road[i0][:2], road[i1][:2]
    curve = [bez(p0, h0, p1, h1, t / 40) for t in range(41)]
    return max(min(math.dist(q, c) for c in curve) for q in (r[:2] for r in road[i0:i1 + 1:2]))


def handle(i, length):
    return (road[i][2] * length, road[i][3] * length)


def fit_handles():
    """One handle length per checkpoint (it serves both of its cubics): coordinate descent on the worst error.
    The start and the finish have no handle (the game uses none for them)."""
    nodes = [i_start] + cps + [i_finish]
    lengths = [0.0] + [800.0] * len(cps) + [0.0]
    choices = [150, 250, 400, 550, 700, 900, 1100, 1400, 1700, 2000, 2400]

    def err(k, length):
        e = 0.0
        if k > 0:
            e = max(e, seg_error(nodes[k - 1], handle(nodes[k - 1], lengths[k - 1]), nodes[k], handle(nodes[k], length)))
        if k < len(nodes) - 1:
            e = max(e, seg_error(nodes[k], handle(nodes[k], length), nodes[k + 1], handle(nodes[k + 1], lengths[k + 1])))
        return e

    for _ in range(4):
        for k in range(1, len(nodes) - 1):
            lengths[k] = min(choices, key=lambda c: err(k, c))
    worst = max(seg_error(nodes[k], handle(nodes[k], lengths[k]), nodes[k + 1], handle(nodes[k + 1], lengths[k + 1]))
                for k in range(len(nodes) - 1))
    return lengths[1:-1], worst


lengths, worst = fit_handles()
print(f'bpd: {len(cps)} checkpoints, worst distance from the road\'s middle {worst:.0f} units (half width {HALF})')
lines = []
for k, (i, length) in enumerate(zip(cps, lengths), 1):
    x, y = road[i][:2]
    hx, hy = handle(i, length)
    lines.append(f'{k} : {x:.3f} {y:.3f} 0.000 : {hx:.3f} {hy:.3f} 0.000')
    s.gate('rally_checkpoint', road, i, HALF, number=k, target=f'cp{k}')
(ROOT / 'baseq3r' / 'maps' / 'q3r_school_08.bpd').write_text('\n'.join(lines) + '\n', encoding='ascii')
s.gate('rally_finish', road, i_finish, HALF, target='finish')

# the gravel straight with its crest, NOS on the long straight
g0, g1 = nearest(road, 6300, 2000), nearest(road, 3100, 2000)
s.surface(road, g0, g1, HALF, 'q3r_school/s_gravel')
s.board(6550, 2000 + HALF + 140, (-1, 0), 'board_gravel')
CX = 5000
s.wedge(CX, 2000, (-1, 0), 640, HALF + 8, 64, 'q3r_school/s_gravel')
s.obox(CX - 640 - 200, 2000, (1, 0), 200, HALF + 8, -8, 64, 'q3r_school/s_gravel')
s.wedge(CX - 1040, 2000, (-1, 0), 768, HALF + 8, 64, 'q3r_school/s_gravel', down=True)
for x, y in ((3600, 5880), (3600, 6120), (4400, 6000)):
    s.entity('rally_item_turbo', (x, y, 24), wait='2', count='3000')

# every car passes it (the bots too): wait, not once
s.trigger('trigger_multiple', 500, 0, (1, 0), 32, HALF - 10, {'target': 'st1', 'wait': '2'})
s.card('st1', 1, 'The race', 'Two cars against you, everything you learned on one track: brake points, the line, '
       'the hairpin, gravel and NOS. Your place gives the medal.')

# the look
s.paved(road, HALF, 0, g0 + 2)
s.paved(road, HALF, g1 - 2, n - 1)
s.garages(-1400, -900, 8, facing=1)
s.stand(0, 700, 2400, 1250, axis=0)
for x, y in ((500, -650), (3500, -650), (6500, -650), (8700, 1800), (1300, 4000), (5800, 6700), (10200, 4200)):
    s.floodlight(x, y)
for k in range(len(R)):
    s.tyre_wall(corner(P[k], P[k + 1], P[k + 2], R[k]), HALF, length=700 if R[k] < 800 else 1000, rows=1)
s.site(-3000, -2000, 11000, 7500, 'sunset')
s.tower(3500, -3400)
s.hangar(14500, 2200, axis=1)
s.hangar(-6000, 3000, axis=1)
s.tanks(5000, 11000)
s.water_tower(13500, 8000)
s.mast(-5000, -5000)
s.write(arena={
    'longname': 'Race', 'lesson': 8, 'place': 'Dry Lake Proving Ground \xb7 the test track',
    'learn': 'Everything together against two cars: the start, brake points, the line, the hairpin, gravel and '
             'NOS.',
    'task': 'Race two bots over a kilometre. The place gives the medal: first for gold, second for silver.',
    'medal': 'place', 'gold': '1', 'silver': '2', 'bots': 'Emma Dean', 'botskill': '4'})
