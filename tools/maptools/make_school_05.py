"""Driving school, lesson 5 "NOS" (q3r_school_05): nitro, and shifting up in time; in the afternoon.

python3 tools/maptools/make_school_05.py   writes baseq3r/maps/q3r_school_05.map, scripts/q3r_school_05.arena
                                           and textures/q3r_school/board_165.jpg

Part 1, the speed trap: a standing start, two NOS bottles in the first 25 m,
a gate at 200 m (7,130 units): 165 km/h or more, which takes NOS (without it
the car makes about 135 km/h there, with it about 185 km/h).
Part 2, the fast loop: five left-handers between straights of 45-250 m, NOS
bottles at the start of the long straights; NOS pays on the straights, not in
the corners.
Sizes from docs/maps/school/measurements.md; medal by time (first guesses).

The look: both parts on asphalt with edge lines, a steel portal over the
speed trap (the light barrier), a NOS depot by the start (a container and
drums), tyre barriers round the loop's corners; the site's buildings on the
horizon.
"""
from school_lib import School, corner, nearest, board_textures, OWN

s = School('q3r_school_05', stations=2, message='NOS')
DONE, RETRY = 1, 2
HALF = 320
START_X = -700
TRAP = START_X + 7130   # 200 m from the start
NEED = 165
END = 10500
BOTTLE = '5000'         # ms of NOS a bottle gives


def bottle(x, y):
    s.entity('rally_item_turbo', (x, y, 24), wait='2', count=BOTTLE)


# part 1: the speed trap
part1 = s.road([(-1300, 0), (END, 0)], half=HALF)
s.start(part1, nearest(part1, START_X, 0))
s.gate('rally_start', part1, nearest(part1, 0, 0), HALF, target='start')
s.entity('target_position', (START_X, 0, 48), targetname='at1', checkpoint=1, angle='0')
s.obox(-1290, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
s.obox(END - 16, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
for x in (START_X + 400, START_X + 900):
    bottle(x, 0)
s.trigger('trigger_multiple', START_X + 200, 0, (1, 0), 150, HALF - 10, {'target': 'st1', 'wait': '-1'})
s.card('st1', 1, 'Speed trap', f'Pick up both NOS bottles, then press and hold {{+speed}}: pass the gate at {NEED} '
       'km/h or faster. Without NOS the car makes about 135 km/h there.')
s.card('st1slow', 1, 'Speed trap', 'Too slow: {speed} at the gate, you need {need}. NOS fires when you press '
       '{+speed} with NOS in the tank: pick up first, then press, early.', RETRY, status='Back to the start', spot='at1',
       checkpoint=1)
s.card('st1done', 1, 'Speed trap', '{+speed} burns NOS while you hold it; let go to save the rest. The bar '
       'under the speed shows what is left.|With manual gears, shift up with {+moveup} at the red line: NOS '
       'makes each gear shorter.', DONE,
       status='The fast loop', spot='at2', checkpoint=2, target='st2')
# deep enough that a car at 190 km/h cannot step over it between two frames
s.trigger('trigger_tutorial', TRAP + 160, 0, (1, 0), 160, HALF - 10,
          {'target': 'st1done', 'target2': 'st1slow', 'minspeed': str(NEED)})
s.paint(TRAP, 0, (1, 0), 8, HALF - 20)
board_textures(['board_165'])
for side in (-1, 1):
    s.board(TRAP, side * (HALF + 140), (1, 0), 'board_165')
s.gate('rally_checkpoint', part1, nearest(part1, TRAP + 800, 0), HALF, number=1, target='cp1')

# part 2: the fast loop
P2 = [(0, 2600), (9000, 2600), (9000, 8600), (1500, 8600), (1500, 5200), (4500, 5200), (4500, 7500)]
part2 = s.road(P2, half=HALF, radii=[1600, 1200, 900, 700, 700])
s.spot('at2', part2, 14, 2)
s.card('st2', 2, 'The fast loop', 'Five left-handers. NOS bottles wait at the start of the long straights: burn '
       'NOS on the straights, not in the corners.')
for x, y in ((1200, 2600), (2200, 2600), (7600, 8600), (6600, 8600)):
    bottle(x, y)
n = len(part2)
s.gate('rally_checkpoint', part2, nearest(part2, 9000, 5600), HALF, number=2, target='cp2')
s.gate('rally_checkpoint', part2, nearest(part2, 1500, 6900), HALF, number=3, target='cp3')
s.gate('rally_finish', part2, n - 30, HALF, target='finish')

# the look
s.paved(part1, HALF)
s.paved(part2, HALF)
s.portal(TRAP, 0, (1, 0), HALF)
s.hut(START_X + 300, -900, 420, 170)
s.barrels(START_X + 700, -980)
for k in range(5):
    s.tyre_wall(corner(P2[k], P2[k + 1], P2[k + 2], [1600, 1200, 900, 700, 700][k]), HALF, length=1000)
s.site(-2500, -2500, 11500, 10500, 'afternoon')
s.tower(15500, 4500)
s.hangar(16800, 8800, axis=1)
s.hangar(16800, 200, axis=1)
s.tanks(3500, 14500)
s.water_tower(-6500, 6000)
s.mast(6000, -7000)
s.write(arena={
    'longname': 'NOS', 'lesson': 5, 'place': 'Dry Lake Proving Ground \xb7 the high-speed bowl',
    'learn': 'Nitro: pick up the bottles, burn NOS on the straights and from low speeds, and shift up in time '
             'with manual gears.',
    'task': f'A speed trap at 200 m: {NEED} km/h with NOS. Then a fast loop with bottles on the straights. The '
            'time gives the medal.',
    'medal': 'time', 'gold': '36', 'silver': '41', 'nextmap': 'q3r_school_06'})
