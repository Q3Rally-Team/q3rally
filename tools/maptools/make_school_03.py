"""Driving school, lesson 3 "Corners" (q3r_school_03): the racing line, at noon on the handling track.

python3 tools/maptools/make_school_03.py   writes baseq3r/maps/q3r_school_03.map and scripts/q3r_school_03.arena

Part 1, the line: three 90° corners (left, right, left; radius 700 on a 14.6 m
road) at the end of straights of 125-150 m. Each corner has three narrow gates
of cones on the classic line (school_lib.racing_line()): turn in from the
outside, the apex at the inside, out to the outside again. Nine gates; one
missed: back to the start.
Part 2, the handling track: a fast sweeper, a chicane, a long left, a tight
left and a right to the finish; a cone on the inside marks each apex.
Medal by time (first guesses).

The look: both parts on asphalt with edge lines, tyre stacks round the
outside of every corner, a small grandstand by the finish, a timing
container at the start; the site's buildings on the horizon.
"""
from school_lib import School, corner, nearest, racing_line

s = School('q3r_school_03', stations=2, message='Corners')
DONE, RETRY = 1, 2
HALF = 260
INSET = HALF - 130      # the gates' middles: 130 units inside the road's edge
GATE = 200

# part 1: three corners with the line in cones
P1 = [(-800, 0), (4500, 0), (4500, 4500), (9000, 4500), (9000, 8000)]
R1 = [700, 700, 700]
part1 = s.road(P1, half=HALF, radii=R1)
s.start(part1, 0)
s.gate('rally_start', part1, nearest(part1, 0, 0), HALF, target='start')
s.spot('at1', part1, nearest(part1, 400, 0), 1)
s.trigger('trigger_multiple', -500, 0, (1, 0), 300, HALF - 10, {'target': 'st1', 'wait': '-1'})
s.card('st1', 1, 'The racing line', 'Through all nine gates: turn in from the outside, the inside at the apex, '
       'let the car run out wide. Brake before the turn-in, in a straight line.', what='Gates', count=9,
       target='st1done')
s.card('st1retry', 1, 'The racing line', 'You missed a gate: outside, inside, outside. Turn in later and '
       'brake earlier.', RETRY, status='Back to the start', spot='at1', checkpoint=1)
s.card('st1done', 1, 'The racing line', 'Outside, inside, outside: the widest arc is the fastest.|Brake straight '
       'before the turn-in, open the steering and accelerate from the apex.', DONE,
       status='The handling track', spot='at2', checkpoint=2, target='st2')
for k in range(3):
    for x, y, tx, ty in racing_line(P1[k], P1[k + 1], P1[k + 2], R1[k], INSET):
        s.cone_gate(x, y, (tx, ty), GATE, 'st1', inner=50)
        s.paint(x, y, (tx, ty), 8, GATE / 2)
s.trigger('trigger_multiple', 9000, 6600, (0, 1), 32, HALF - 10, {'target': 'st1retry', 'wait': '2'})
s.gate('rally_checkpoint', part1, nearest(part1, 9000, 7100), HALF, number=1, target='cp1')

# part 2: the handling track
P2 = [(9000, 8000), (9000, 11500), (5600, 11500), (4600, 10700), (1000, 10700), (1000, 7000), (2800, 7000),
      (2800, 4900)]
R2 = [1400, 500, 500, 1300, 450, 500]
part2 = s.road(P2, half=HALF, radii=R2)
s.spot('at2', part2, 14, 2)
s.card('st2', 2, 'The handling track', 'Six corners to the finish; the cones mark the apexes. Use the whole road: '
       'outside, inside, outside.')
for k in range(len(R2)):
    c = corner(P2[k], P2[k + 1], P2[k + 2], R2[k])
    d = R2[k] - HALF - 16
    s.cone(c['c'][0] + c['m'][0] * d, c['c'][1] + c['m'][1] * d)
n = len(part2)
s.gate('rally_checkpoint', part2, nearest(part2, 7000, 11500), HALF, number=2, target='cp2')
s.gate('rally_checkpoint', part2, nearest(part2, 1000, 9000), HALF, number=3, target='cp3')
s.gate('rally_finish', part2, n - 30, HALF, target='finish')

# the look
s.paved(part1, HALF)
s.paved(part2, HALF)
for k in range(3):
    s.tyre_wall(corner(P1[k], P1[k + 1], P1[k + 2], R1[k]), HALF)
for k in range(len(R2)):
    s.tyre_wall(corner(P2[k], P2[k + 1], P2[k + 2], R2[k]), HALF, length=700 if R2[k] < 800 else 1100)
s.stand(3350, 5300, 3800, 6700)
s.hut(-200, -600)
s.site(-2500, -2500, 11500, 13500, 'noon')
s.tower(15500, 6000)
s.hangar(16800, 9800, axis=1)
s.hangar(16800, 2400, axis=1)
s.tanks(3000, 17000)
s.water_tower(-6000, 9500)
s.mast(6000, -6500)
s.write(arena={
    'longname': 'Corners', 'lesson': 3, 'place': 'Dry Lake Proving Ground \xb7 the handling track',
    'learn': 'The racing line: brake straight, turn in from the outside, the inside at the apex, run out wide.',
    'task': 'Nine gates of cones on the line through three corners, then a handling track of six corners. '
            'The time gives the medal.',
    'medal': 'time', 'gold': '35', 'silver': '40', 'nextmap': 'q3r_school_04'})
