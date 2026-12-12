"""Driving school, lesson 4 "Handbrake" (q3r_school_04): turning around with the handbrake, at noon.

python3 tools/maptools/make_school_04.py   writes baseq3r/maps/q3r_school_04.map and scripts/q3r_school_04.arena

Part 1, the U-turn: a 24 m road split by a low wall into two lanes. Out on
the right lane (above 60 km/h at the gate 10 m before the wall's end), turn
around the wall's end in the 25 m before the end wall (a handbrake U-turn at
80 km/h needs 25 m and 9 m to the side) and back on the left lane.
Part 2, the switchbacks: six legs of 84-130 m joined by five hairpins of
radius 290 (8 m) on a 12 m road, the legs 16 m apart.
Sizes from docs/maps/school/measurements.md; medal by time (first guesses).

The look: both parts on asphalt with edge lines, tyre barriers round the
outside of the hairpins, containers for the marshals; the site's buildings
on the horizon.
"""
from school_lib import School, corner, nearest, OWN

s = School('q3r_school_04', stations=2, message='Handbrake')
DONE, RETRY = 1, 2
HALF, LANE = 420, 210
END = 5200              # the end wall
WALL_END = END - 900    # the middle wall ends 25 m before it
TRAP = WALL_END - 360   # the speed gate, 10 m before the wall's end


def place(name, x, y, yaw, checkpoint):
    s.entity('target_position', (x, y, 48), targetname=name, checkpoint=checkpoint, angle=f'{yaw:.0f}')


# part 1: out, the U-turn around the wall's end, back
part1 = s.road([(-1300, 0), (END, 0)], half=HALF)
for cls in ('info_player_start', 'info_player_deathmatch'):
    s.entity(cls, (-700, -LANE, 48), angle='0')
s.entity('info_player_intermission', (-1100, -LANE, 500), angles='25 0 0')
s.gate('rally_start', part1, nearest(part1, 0, 0), HALF, target='start')
place('at1', 400, -LANE, 0, 1)
# the walls: across the west end, down the middle, across the east end
s.obox(-1290, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
s.obox((-1280 + WALL_END) / 2, 0, (1, 0), (WALL_END + 1280) / 2, 20, -8, 50, OWN + 'buffer')
s.cylinder(WALL_END, 0, 26, -8, 160, OWN + 'steel')
s.obox(END - 16, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
s.trigger('trigger_multiple', -500, -LANE, (1, 0), 300, LANE - 20, {'target': 'st1', 'wait': '-1'})
s.card('st1', 1, 'Handbrake turn', 'Out to the end at 60 km/h or more, turn around the end of the middle wall with '
       '{+button14} and come back on the other side.')
s.card('st1fast', 1, 'Handbrake turn', 'Fast enough. Brake, turn in with full lock and pull {+button14} short; let '
       'go once the car points back.')
s.card('st1slow', 1, 'Handbrake turn', 'Too slow: {speed} at the gate, you need {need}.', RETRY,
       status='Back to the start', spot='at1', checkpoint=1)
s.card('st1done', 1, 'Handbrake turn', '{+button14} locks the rear wheels: the car turns tight around its front.|'
       'Brake first, pull it short with full lock, then power out.', DONE,
       status='The switchbacks', spot='at2', checkpoint=2, target='st2')
s.trigger('trigger_tutorial', TRAP, -LANE, (1, 0), 32, LANE - 20,
          {'target': 'st1fast', 'target2': 'st1slow', 'minspeed': '60'})
s.paint(TRAP, -LANE, (1, 0), 8, LANE - 30)
s.trigger('trigger_multiple', WALL_END - 1200, LANE, (1, 0), 32, LANE - 20, {'target': 'st1done', 'wait': '-1'})
s.paint(WALL_END - 1200, LANE, (1, 0), 8, LANE - 30)
s.gate('rally_checkpoint', part1, nearest(part1, 2000, 0), HALF, number=1, target='cp1')

# part 2: the switchbacks
HALF2, R = 220, 290
P2 = [(0, 2000), (0, 6000)]
for k in range(5):
    x = 580 * (k + 1)
    y0, y1 = (6000, 3000) if k % 2 == 0 else (3000, 6000)
    P2 += [(x, y0), (x, y1)]
P2[-1] = (P2[-1][0], 1600)
part2 = s.road(P2, half=HALF2, radii=[R] * (len(P2) - 2), half0=HALF2)
s.spot('at2', part2, 14, 2)
s.card('st2', 2, 'The switchbacks', 'Five hairpins between long straights: brake hard and straight, a short pull '
       'on {+button14} with full lock, power out.')
n = len(part2)
s.gate('rally_checkpoint', part2, nearest(part2, 1160, 4500), HALF2, number=2, target='cp2')
s.gate('rally_checkpoint', part2, nearest(part2, 2320, 4500), HALF2, number=3, target='cp3')
s.gate('rally_finish', part2, n - 30, HALF2, target='finish')

# the look
s.paved(part1, HALF)
s.paved(part2, HALF2)
for k in range(len(P2) - 2):
    if abs(P2[k + 1][1] - 6000) < 1 or abs(P2[k + 1][1] - 3000) < 1:
        s.tyre_wall(corner(P2[k], P2[k + 1], P2[k + 2], R), HALF2, length=420, rows=1)
s.hut(3400, -900)
s.hut(1450, 7000, 300)
s.site(-2500, -2500, 7000, 8000, 'noon')
s.tower(11500, 2500)
s.hangar(12800, 6200, axis=1)
s.hangar(-6200, 4200, axis=1)
s.tanks(2500, 12000)
s.water_tower(-5600, -2000)
s.mast(4200, -6500)
s.write(arena={
    'longname': 'Handbrake', 'lesson': 4, 'place': 'Dry Lake Proving Ground \xb7 the switchbacks',
    'learn': 'The handbrake turns the car around its front: brake first, a short pull with full lock, then '
             'power out as soon as it points the right way.',
    'task': 'Out to the end and back: a U-turn around the middle wall, then five hairpins. The time gives the '
            'medal.',
    'medal': 'time', 'gold': '45', 'silver': '52', 'nextmap': 'q3r_school_05'})
