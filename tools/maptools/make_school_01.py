"""Driving school, lesson 1 "Driving" (q3r_school_01): steering at speed, in the morning on the dry lake.

python3 tools/maptools/make_school_01.py   writes baseq3r/maps/q3r_school_01.map and scripts/q3r_school_01.arena

Part 1, the slalom: ten gates of cones on the open flat, each counted; they
come closer (35 to 26 m) and narrower (5.6 to 3.8 m) and swing further out
(4.2 to 6 m off the line). Missing one sends the car back to the start of the
slalom. Part 2, the winding road: about 30,000 units of bends (radius 55 to
85 m, 100 to 125 km/h) with three checkpoints to the finish. Sizes from
docs/maps/school/measurements.md; the medal marks (time) from Per's first runs (1:03 with a mistake).
"""
from school_lib import School, nearest

s = School('q3r_school_01', stations=2, message='Driving')
DONE, RETRY = 1, 2

# part 1: the slalom on a wide straight
gates, x = [], 2600.0
for k in range(10):
    gates.append((x, (-1) ** k * (150 + 7 * k), 200 - 7 * k))
    x += 1250 - 35 * k
last = gates[-1][0]
xe = last + 1100
part1 = s.road([(-600, 0), (xe, 0)], half=700)
s.start(part1, 0)
i_start = nearest(part1, 700, 0)
s.gate('rally_start', part1, i_start, 700, target='start')
s.trigger('trigger_multiple', -300, 0, (1, 0), 300, 690, {'target': 'st1', 'wait': '-1'})
s.card('st1', 1, 'Slalom', 'Steer with {+left} {+right} through all ten gates of cones. They come closer and '
       'narrower.', what='Gates', count=10, target='st1done')
s.card('st1retry', 1, 'Slalom', 'You missed a gate: every one counts. Look at the next gate, not at the car.', RETRY,
       status='Back to the start of the slalom', spot='at1', checkpoint=1)
s.card('st1done', 1, 'Slalom', 'Look at the next gate, not at the car.|Steer early and smoothly: small inputs at '
       'speed.', DONE, status='The winding road', spot='at2', checkpoint=2, target='st2')
s.spot('at1', part1, nearest(part1, 1100, 0), 1)
for gx, off, width in gates:
    s.cone_gate(gx, off, (1, 0), width, 'st1')
s.trigger('trigger_multiple', last + 600, 0, (1, 0), 32, 690, {'target': 'st1retry', 'wait': '2'})
i_cp1 = nearest(part1, last + 800, 0)
s.gate('rally_checkpoint', part1, i_cp1, 700, number=1, target='cp1')

# part 2: the winding road back
part2 = s.road([(xe, 0), (xe + 2500, 0), (xe + 5000, 1500), (xe + 5500, 4500), (xe + 3500, 6500), (xe + 500, 6000),
                (xe - 2500, 8000), (xe - 5500, 6500), (xe - 8500, 8500), (xe - 11500, 7000), (xe - 13000, 4500),
                (xe - 13500, 2500)], half=420)
s.spot('at2', part2, 14, 2)
s.card('st2', 2, 'The winding road', 'Keep it on the road through the bends to the finish: brake a little before a '
       'tight bend, then accelerate out of it.')
n = len(part2)
for k, frac in enumerate((0.3, 0.55, 0.8)):
    s.gate('rally_checkpoint', part2, int(n * frac), 420, number=k + 2, target=f'cp{k + 2}')
s.gate('rally_finish', part2, n - 20, 420, target='finish')

s.paved(part1, 700)
# the cone field's markings: a dashed middle line and a cross line every 2000 units
for k in range(int((xe + 400) / 600)):
    s.stripe(-300 + k * 600 + 150, 0, (1, 0), 300)
for k in range(1, int(xe / 2000) + 1):
    s.stripe(k * 2000, 0, (0, 1), 1300, 32)
s.hut(-200, -1050)                                 # timing at the start
s.hut(xe - 200, 1050, 300)                         # marshals at the end of the slalom
s.paved(part2, 420)
s.site(-2500, -2500, xe + 7000, 10500, 'morning')
# the proving ground's buildings, out beyond the berm
s.tower(xe + 10500, 1500)
s.hangar(xe + 12500, -1800)
s.hangar(xe + 12500, 4600)
s.tanks(xe + 9800, 9200)
s.water_tower(-5200, 9000)
s.mast(6000, 14500)
s.write(arena={
    'longname': 'Driving', 'lesson': 1, 'place': 'Dry Lake Proving Ground \xb7 the cone field',
    'learn': 'Steering at speed: look where you want to go, steer early and smoothly.',
    'task': 'Ten gates of cones, then a winding road to the finish. The time gives the medal.',
    'medal': 'time', 'gold': '50', 'silver': '57', 'nextmap': 'q3r_school_02'})
