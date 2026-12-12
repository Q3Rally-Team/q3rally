"""Driving school, lesson 6 "Terrain and lights" (q3r_school_06): headlights, ground and a crest; afternoon.

python3 tools/maptools/make_school_06.py   writes baseq3r/maps/q3r_school_06.map, scripts/q3r_school_06.arena,
                                           the ground (textures/q3r_school/s_*.jpg, scripts/q3r_school.shader)
                                           and the boards

Part 1, the tunnel: lights on at the gate before it (or back to the start),
then about 240 m of an S-bending tunnel without lamps. The map is lit by the
sky only (no minimum light), so the tunnel is dark.
Part 2, ground and air: an asphalt straight over a tabletop crest (80 units
high), then a corner and a straight on gravel, a corner and a straight on
sand, a wet pad with two corners, asphalt to the finish. Grip from
bg_physics.h: asphalt 1.5, gravel 1.22, wet asphalt 1.13, sand 0.75.
Medal by time (first guesses).

The look: a concrete test tunnel (no lamps: the lesson needs it dark), the
roads on asphalt with edge lines, the crest in asphalt, sprinkler posts
along the wet pad; the site's buildings on the horizon. The map has no
minimum light (site() drops it), so the tunnel stays dark.
"""
from school_lib import School, nearest, board_textures, surface_textures, OWN

s = School('q3r_school_06', stations=2, message='Terrain and lights', light={'_minlight': '35', '_ambient': '0'})
DONE, RETRY = 1, 2
HALF = 260
END = 11800
surface_textures()
board_textures(['board_lights', 'board_crest', 'board_gravel', 'board_sand', 'board_wet'])


def board(road, x, y, label):
    """A board on the right of the road, at the sample nearest x, y, facing the drivers."""
    rx, ry, tx, ty = road[nearest(road, x, y)]
    s.board(rx + ty * (HALF + 140), ry - tx * (HALF + 140), (tx, ty), label)


# part 1: the tunnel
P1 = [(-1300, 0), (3000, 0), (6000, 1800), (9000, 0), (END, 0)]
part1 = s.road(P1, half=HALF, radii=[1500, 1500, 1500])
s.start(part1, nearest(part1, -700, 0))
s.gate('rally_start', part1, nearest(part1, 0, 0), HALF, target='start')
s.spot('at1', part1, nearest(part1, 400, 0), 1)
s.obox(-1290, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
s.obox(END - 16, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
s.tunnel(part1, nearest(part1, 2600, 0), nearest(part1, 10200, 0), HALF, mat='q3r_building/concrete01')
s.trigger('trigger_multiple', -500, 0, (1, 0), 300, HALF - 10, {'target': 'st1', 'wait': '-1'})
s.card('st1', 1, 'Lights', 'Switch on the headlights with {headlights} before the tunnel.')
s.card('st1dark', 1, 'Lights', 'The lights are off. Press {headlights} before the tunnel.', RETRY,
       status='Back to the start', spot='at1', checkpoint=1)
s.card('st1lit', 1, 'Lights', 'Lights on. The tunnel bends: keep to the middle, you see only as far as the '
       'lights reach.')
s.card('st1done', 1, 'Lights', '{headlights} switches the headlights on and off.|In the dark, drive only as fast '
       'as you can see.', DONE, status='Gravel, sand, a wet pad and a crest', spot='at2', checkpoint=2,
       target='st2')
s.trigger('trigger_tutorial', 1800, 0, (1, 0), 32, HALF - 10, {'target': 'st1lit', 'target2': 'st1dark',
                                                             'spawnflags': '2'})
s.paint(1800, 0, (1, 0), 8, HALF - 20)
board(part1, 1700, 0, 'board_lights')
s.trigger('trigger_multiple', 10900, 0, (1, 0), 32, HALF - 10, {'target': 'st1done', 'wait': '-1'})
s.gate('rally_checkpoint', part1, nearest(part1, 11200, 0), HALF, number=1, target='cp1')

# part 2: ground and air
P2 = [(0, 4000), (7000, 4000), (7000, 8500), (2000, 8500), (2000, 6000), (4800, 6000)]
part2 = s.road(P2, half=HALF, radii=[900, 700, 600, 600])
s.spot('at2', part2, 14, 2)
s.card('st2', 2, 'Ground and air', 'Gravel, sand and a wet pad: less grip, so brake earlier and steer softer. Over '
       'the crest: straight, and off the throttle before you land.')
n = len(part2)
# the ground, by stretches of the road
cuts = [0, nearest(part2, 5800, 4000), nearest(part2, 7000, 6600), nearest(part2, 3600, 8500),
        nearest(part2, 2700, 6000), n - 1]
for (i0, i1), name in zip(zip(cuts, cuts[1:]), ('asphalt', 'gravel', 'sand', 'wet', 'asphalt')):
    if name == 'asphalt':
        s.paved(part2, HALF, i0, i1)
    else:
        s.surface(part2, i0, i1, HALF, f'q3r_school/s_{name}')
# sprinkler posts along the wet pad
for i in range(cuts[3] + 4, cuts[4] - 4, 10):
    x, y, tx, ty = part2[i]
    for side in (-1, 1):
        s.cylinder(x - ty * side * (HALF + 70), y + tx * side * (HALF + 70), 5, 0, 54, 'q3r_building/plate01', sides=6)
board(part2, 5300, 4000, 'board_gravel')
board(part2, 7000, 6100, 'board_sand')
board(part2, 4100, 8500, 'board_wet')
# the tabletop crest: up 640, flat 512, down 768
CX = 3000
s.wedge(CX, 4000, (1, 0), 640, HALF + 8, 80, 'q3r_school/asphalt')
s.obox(CX + 640 + 256, 4000, (1, 0), 256, HALF + 8, -8, 80, 'q3r_school/asphalt')
s.wedge(CX + 1152, 4000, (1, 0), 768, HALF + 8, 80, 'q3r_school/asphalt', down=True)
board(part2, CX - 500, 4000, 'board_crest')
s.gate('rally_checkpoint', part2, nearest(part2, 7000, 7000), HALF, number=2, target='cp2')
s.gate('rally_checkpoint', part2, nearest(part2, 2000, 7300), HALF, number=3, target='cp3')
s.gate('rally_finish', part2, n - 30, HALF, target='finish')

s.paved(part1, HALF)
s.hut(-200, -700)
s.site(-2500, -2500, 12800, 10000, 'afternoon')
s.tower(16500, 5000)
s.hangar(17800, 9200, axis=1)
s.hangar(17800, 800, axis=1)
s.tanks(4000, 14000)
s.water_tower(-6500, 7000)
s.mast(7500, -6800)
s.write(arena={
    'longname': 'Terrain and lights', 'lesson': 6, 'place': 'Dry Lake Proving Ground \xb7 the tunnel and the pads',
    'learn': 'Headlights in the dark, and how the ground changes the grip: gravel, sand, a wet pad. Over a crest: '
             'straight and off the throttle.',
    'task': 'Lights on through a dark tunnel, then gravel, sand, a wet pad and a crest. The time gives the medal.',
    'medal': 'time', 'gold': '38', 'silver': '44', 'nextmap': 'q3r_school_07'})
