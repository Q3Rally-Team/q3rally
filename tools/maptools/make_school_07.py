"""Driving school, lesson 7 "Weapons" (q3r_school_07): the front gun, rear weapons, shooting on the move;
late afternoon on the range.

python3 tools/maptools/make_school_07.py   writes baseq3r/maps/q3r_school_07.map and scripts/q3r_school_07.arena
                                           and the boards

Part 1, the front gun: a machine gun on the road, six barrels at the edges of a
straight of 200 m; all six, or back to the start.
Part 2, rear weapons: mines on the road, three painted boxes: drop a mine in
each (trigger_tutorial REAR, G_Tutorial_RearFire); all three, or back.
Part 3, shoot and drive: a rocket launcher, then five corners with a barrel
on the inside of each, where the line runs: shoot it, then take the line.
Medal by time (first guesses).

The look: the roads on asphalt with edge lines, earth backstops beside the
barrel straight with target boards on them, a concrete bunker and ammo
crates by the start, tyre barriers round the corners of part 3; the site's
buildings on the horizon.
"""
from school_lib import School, corner, nearest, board_textures, OWN

s = School('q3r_school_07', stations=3, message='Weapons')
DONE, RETRY = 1, 2
HALF = 300
board_textures(['board_mines'])

# part 1: the front gun
part1 = s.road([(-1300, 0), (10000, 0)], half=HALF)
s.start(part1, nearest(part1, -700, 0))
s.gate('rally_start', part1, nearest(part1, 0, 0), HALF, target='start')
s.spot('at1', part1, nearest(part1, 400, 0), 1)
s.obox(-1290, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
s.obox(9984, 0, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
s.entity('weapon_machinegun', (900, 0, 24), count=150)     # 40 by default: not enough for six
s.trigger('trigger_multiple', -500, 0, (1, 0), 300, HALF - 10, {'target': 'st1', 'wait': '-1'})
s.card('st1', 1, 'Front gun', 'Drive over the machine gun to pick it up, then hit all six barrels with {+attack}: '
       'aim with the car.', what='Barrels', count=6, target='st1done')
s.card('st1retry', 1, 'Front gun', 'Hit all six barrels first. {+attack} fires forward: point the car at the '
       'barrel, slow down if you must.', RETRY, status='Back to the start', spot='at1', checkpoint=1)
s.card('st1done', 1, 'Front gun', 'Drive over a weapon to pick it up; {+attack} fires it forward.|The gun points '
       'where the car points: aim with the steering.', DONE, status='Rear weapons', spot='at2', checkpoint=2,
       target='st2')
for k, x in enumerate(range(2200, 7800, 1100)):
    # on the road, at its edge: behind the curbs the low curbs would catch the bullets
    s.barrel(x, (1 if k % 2 else -1) * (HALF - 60), target='st1')
s.trigger('trigger_multiple', 8200, 0, (1, 0), 32, HALF - 10, {'target': 'st1retry', 'wait': '2'})
s.gate('rally_checkpoint', part1, nearest(part1, 8600, 0), HALF, number=1, target='cp1')

# part 2: rear weapons
Y2 = 2600
part2 = s.road([(-1300, Y2), (10000, Y2)], half=HALF)
s.spot('at2', part2, nearest(part2, -700, Y2), 2)
s.obox(-1290, Y2, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
s.obox(9984, Y2, (1, 0), 16, HALF + 32, -8, 70, OWN + 'buffer')
for x in (300, 900):
    s.entity('rally_weapon_mine', (x, Y2, 24), count=10)
s.card('st2', 2, 'Rear weapons', 'Pick up the mines. In each of the three painted boxes, drop one with '
       '{+button12}.', what='Boxes', count=3, target='st2done')
s.card('st2retry', 2, 'Rear weapons', 'A box without a mine: {+button12} drops one behind the car, while you are '
       'in the box.', RETRY, status='Back to the start', spot='at2', checkpoint=2)
s.card('st2done', 2, 'Rear weapons', '{+button12} fires the rear weapon: mines, oil, smoke and flames are left '
       'behind for the cars after you.|{dropWeapon} drops a weapon you do not want.', DONE,
       status='Shoot and drive', spot='at3', checkpoint=3, target='st3')
s.trigger('trigger_multiple', -300, Y2, (1, 0), 200, HALF - 10, {'target': 'st2', 'wait': '-1'})
for x in (2600, 4600, 6600):
    s.trigger('trigger_tutorial', x, Y2, (1, 0), 300, HALF - 10, {'target': 'st2', 'spawnflags': '8'})
    for dx in (-300, 300):
        s.paint(x + dx, Y2, (1, 0), 8, HALF - 20)
    for side in (-1, 1):
        s.paint(x, Y2 + side * (HALF - 24), (1, 0), 300, 8)
s.board(1800, Y2 - HALF - 140, (1, 0), 'board_mines')
s.trigger('trigger_multiple', 7800, Y2, (1, 0), 32, HALF - 10, {'target': 'st2retry', 'wait': '2'})
s.gate('rally_checkpoint', part2, nearest(part2, 8400, Y2), HALF, number=2, target='cp2')

# part 3: shoot and drive
P3 = [(0, 5200), (6800, 5200), (6800, 9400), (1800, 9400), (1800, 7200), (4800, 7200), (4800, 8800)]
R3 = [900, 800, 700, 600, 600]
part3 = s.road(P3, half=HALF, radii=R3)
s.spot('at3', part3, 14, 3)
s.entity('weapon_rocketlauncher', (1100, 5200, 24), count=20)
s.card('st3', 3, 'Shoot and drive', 'Take the rocket launcher. A barrel stands on the inside of every corner, '
       'where the line runs: shoot it on the way in, then take the line.')
for k in range(len(R3)):
    c = corner(P3[k], P3[k + 1], P3[k + 2], R3[k])
    d = R3[k] - HALF + 70
    s.barrel(c['c'][0] + c['m'][0] * d, c['c'][1] + c['m'][1] * d)
n = len(part3)
s.gate('rally_checkpoint', part3, nearest(part3, 6800, 7300), HALF, number=3, target='cp3')
s.gate('rally_checkpoint', part3, nearest(part3, 1800, 8300), HALF, number=4, target='cp4')
s.gate('rally_finish', part3, n - 30, HALF, target='finish')

# the look
s.paved(part1, HALF)
s.paved(part2, HALF)
s.paved(part3, HALF)
for side in (-1, 1):                                   # backstops beside the barrel straight
    s.mound(5000, side * (HALF + 520), (1, 0), 3200, w=200 if side > 0 else 260)
for x in (2700, 4900, 7100):
    s.board(x, -(HALF + 760), (0, 1), 'board_target', w=120, z0=130, z1=250)
s.bunker(-400, -1000)
for k in range(4):
    s.crate(300 + k * 70, -(HALF + 120))
for k in range(len(R3)):
    s.tyre_wall(corner(P3[k], P3[k + 1], P3[k + 2], R3[k]), HALF, length=800)
s.site(-2500, -2500, 11000, 10500, 'afternoon')
s.tower(15000, 5200)
s.hangar(16300, 9200, axis=1)
s.hangar(16300, 1200, axis=1)
s.tanks(3500, 14500)
s.water_tower(-6200, 8000)
s.mast(6500, -6800)
s.write(arena={
    'longname': 'Weapons', 'lesson': 7, 'place': 'Dry Lake Proving Ground \xb7 the range',
    'learn': 'Weapons: pick up by driving over them, the front gun aims where the car points, rear weapons stay '
             'behind for the cars after you.',
    'task': 'Six barrels with the machine gun, three mines in the boxes, then five corners with a barrel in the '
            'way. The time gives the medal.',
    'medal': 'time', 'gold': '50', 'silver': '58', 'nextmap': 'q3r_school_08'})
