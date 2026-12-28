"""Build the holiday showroom models and their textures."""
from pathlib import Path
import math
import random

from PIL import Image, ImageDraw

from prim import Mesh

OUTPUT = Path(__file__).resolve().parents[2] / 'baseq3r/models/showroom'
SHADER = 'models/showroom/'
PALETTE = {
    'wood': (104, 60, 33), 'pine': (32, 99, 62), 'pine_tip': (58, 140, 81),
    'pine_dark': (21, 65, 47), 'red': (196, 39, 49), 'gold': (253, 193, 72),
    'cream': (255, 232, 179), 'blue': (45, 114, 173), 'mint': (83, 189, 146),
    'hot': (255, 148, 29), 'pink': (247, 139, 158), 'ice': (157, 211, 255),
    'fur': (173, 132, 93), 'ivory': (237, 218, 183), 'black': (41, 28, 27),
    'egg_rose': (211, 85, 130), 'egg_mint': (74, 175, 151),
    'egg_blue': (108, 146, 227), 'egg_gold': (241, 179, 68),
    'wax': (211, 169, 120), 'violet': (164, 112, 207),
    # the 25th birthday (appended: the cells above keep their places)
    'q3r': (255, 85, 0), 'white': (238, 236, 230), 'charcoal': (40, 40, 44),
    'foil_gold': (226, 168, 58), 'foil_orange': (255, 104, 18),
    'sponge': (206, 150, 88), 'frosting': (250, 243, 232), 'checker': (236, 236, 236),
    'silver': (184, 189, 198), 'latex_gold': (244, 186, 64),
}
ATLAS = 256
TILE = 40
CELLS = {name: ((i % 6) * TILE / ATLAS, (i // 6) * TILE / ATLAS, TILE / ATLAS)
         for i, name in enumerate(PALETTE)}


def textures():
    rng = random.Random(391)
    party = random.Random(2502)     # the birthday's own noise: the older textures stay as they were
    atlas = Image.new('RGB', (ATLAS, ATLAS))
    for name, color in PALETTE.items():
        u, v, _ = CELLS[name]
        x0, y0 = round(u * ATLAS), round(v * ATLAS)
        noise = party if list(PALETTE).index(name) >= list(PALETTE).index('q3r') else rng
        for y in range(TILE):
            for x in range(TILE):
                shade = noise.gauss(0, 3.2)
                if name.startswith('pine'):
                    shade += 9 * math.cos(.77 * x + .24 * y)
                if name == 'checker' and (x // 5 + y // 5) % 2:
                    shade -= 205
                if name.startswith('foil_') or name.startswith('latex') or name in ('q3r', 'white', 'charcoal'):
                    # a sheen band round the loft (u) and towards the top (v):
                    # balloons and the foil numbers catch the light on one side
                    band = math.exp(-((x - 13) / 5.5) ** 2) * math.exp(-((y - 12) / 9.0) ** 2)
                    shade += (95 if name.startswith('foil_') else 70) * band
                if name.startswith('egg_'):
                    if (y + 3 * math.sin(x * .6)) % 15 < 2.8:
                        shade += 54
                    if ((x + (y // 10) * 4) % 8 - 4) ** 2 + (y % 10 - 5) ** 2 < 3:
                        shade += 45
                atlas.putpixel((x0 + x, y0 + y), tuple(max(0, min(255, round(c + shade))) for c in color))
    atlas.save(OUTPUT / 'holiday_palette.png')

    pumpkin = Image.new('RGBA', (256, 256))
    for y in range(256):
        for x in range(256):
            groove = math.cos((x / 256 - .5) * math.tau * 10)
            shade = rng.gauss(0, 2.2) + 10 * groove - 30 * abs(y / 128 - 1)
            pumpkin.putpixel((x, y), (round(199 + shade), round(75 + .85 * shade), round(23 + .36 * shade), 255))
    draw = ImageDraw.Draw(pumpkin)
    for shape in (
        [(98, 124), (108, 91), (121, 119)],
        [(135, 119), (148, 91), (158, 124)],
        [(124, 132), (131, 118), (137, 136)],
        [(94, 139), (105, 150), (115, 150), (115, 143), (123, 145),
         (124, 157), (136, 158), (136, 147), (143, 145), (145, 153), (159, 146),
         (164, 137), (162, 162), (151, 175), (136, 180), (135, 170),
         (128, 170), (128, 181), (111, 176), (100, 163)],
    ):
        draw.polygon(shape, fill=(47, 21, 7, 0))
    pumpkin.save(OUTPUT / 'pumpkin.png')

    # confetti on the floor round the birthday props: soft at the edge
    confetti = Image.new('RGBA', (256, 256), (0, 0, 0, 0))
    draw = ImageDraw.Draw(confetti)
    colors = [PALETTE[n] for n in ('q3r', 'white', 'latex_gold', 'charcoal', 'q3r', 'white')]
    for _ in range(330):
        r = 124 * math.sqrt(party.random()) ** 1.25
        a = party.random() * math.tau
        cx, cy = 128 + r * math.cos(a), 128 + r * math.sin(a)
        w, h, t = party.uniform(2.2, 4.4), party.uniform(1.2, 2.2), party.random() * math.pi
        corners = [(cx + dx * math.cos(t) - dy * math.sin(t), cy + dx * math.sin(t) + dy * math.cos(t))
                   for dx, dy in ((-w, -h), (w, -h), (w, h), (-w, h))]
        fade = max(0.0, 1 - (r / 124) ** 3)
        draw.polygon(corners, fill=party.choice(colors) + (round(255 * fade),))
    confetti.save(OUTPUT / 'confetti.png')


def ellipsoid(mesh, center, size, material, segments=16, bands=10, *, lean=(0, 0),
              taper=0, ribs=0):
    """Loft horizontal rings with optional egg taper, lean or pumpkin ribs."""
    rings = []
    for row in range(bands + 1):
        angle = math.pi * (.012 + .976 * row / bands)
        z = -math.cos(angle)
        ring = []
        for i in range(segments):
            yaw = math.tau * (i / segments - .5)
            r = math.sin(angle) * (1 - taper * z)
            if ribs:
                r *= 1 + .105 * math.cos(ribs * yaw)
            ring.append((center[0] + size[0] * r * math.cos(yaw) + lean[0] * z,
                         center[1] + size[1] * r * math.sin(yaw) + lean[1] * z,
                         center[2] + size[2] * z))
        rings.append(ring)
    mesh.loft(rings, material)


def gift(mesh, x, y, z, width, depth, height, paper, ribbon):
    top = z + height
    mesh.box((x-width/2, y-depth/2, z), (x+width/2, y+depth/2, top), paper)
    # The strips wrap the sides, so the boxes still read as gifts while orbiting.
    mesh.box((x-width/2-.07, y-.72, z+.02), (x+width/2+.07, y+.72, top+.08), ribbon)
    mesh.box((x-.72, y-depth/2-.07, z+.02), (x+.72, y+depth/2+.07, top+.12), ribbon)
    for side in (-1, 1):
        ellipsoid(mesh, (x, y+side*1.25, top+.8), (.85, 1.65, .48), ribbon,
                  segments=8, bands=5)
    ellipsoid(mesh, (x, y, top+.58), (.72, .67, .65), ribbon, segments=8, bands=5)


def christmas():
    mesh = Mesh(CELLS, ATLAS, .9)
    rng = random.Random(93)
    mesh.surf('tree_and_gifts', SHADER + 'holiday_prop')
    mesh.cyl((0, 0, 0), (0, 0, 26), 3.5, 2.1, mat='wood')
    for tier in range(6):
        base = 13 + 7.8 * tier
        radius = 23 - 3.35 * tier
        rings = []
        for z, width in ((0, .48), (1.7, 1), (6.2, .75), (13.7, .27), (18.2, .06)):
            ring = []
            for j in range(32):
                angle = math.tau * j / 32 + tier * .51
                tip = 1.12 if j % 4 == 0 else .86
                r = radius * width * tip * rng.uniform(.93, 1.06)
                ring.append((r * math.cos(angle), r * math.sin(angle),
                             base + z + rng.uniform(-1.3, 1.0)))
            rings.append(ring)
        mesh.loft(rings, ('pine_dark', 'pine', 'pine_tip')[min(2, tier // 2)])
    for item in ((17, -8, 0, 12, 12, 9, 'red', 'gold'),
                 (16, 10, 0, 10, 9, 7, 'blue', 'cream'),
                 (17, -8, 9.2, 8, 6, 5, 'mint', 'cream'),
                 (5, 16, 0, 13, 9, 11, 'red', 'cream'),
                 (-12, -9, 0, 11, 12, 7, 'gold', 'red')):
        gift(mesh, *item)
    spiral = []
    for i in range(129):
        fraction = i / 128
        angle = .2 + math.tau * 4.65 * fraction
        z = 16 + 44 * fraction - .8 * math.sin(angle * 2)
        r = 22 - 19 * fraction + 1.65 * math.sin(angle * 5)
        spiral.append((r * math.cos(angle), r * math.sin(angle), z))
    mesh.smooth_tube(spiral, .24, 'gold', segs=5)
    for i, p in enumerate(spiral[3::7]):
        ellipsoid(mesh, (p[0], p[1], p[2]-1.25), (.93, .93, 1.07),
                  ('red', 'gold', 'ice')[i % 3], segments=8, bands=5)

    for offset, shader in enumerate(('holiday_lights', 'holiday_lights_alt')):
        mesh.surf('garland_' + str(offset), SHADER + shader)
        for i, p in enumerate(spiral[offset*2::4]):
            ellipsoid(mesh, p, (.8, .8, .94), ('cream', 'pink', 'ice', 'gold')[i % 4],
                      segments=7, bands=5)
    mesh.surf('star', SHADER + 'holiday_lights')
    # A thick five-point star facing the opening camera.
    star = [(r * math.sin(i * math.pi / 5), 72 + r * math.cos(i * math.pi / 5))
            for i, r in enumerate((5.7, 2.45) * 5)]
    for i, (y, z) in enumerate(star):
        ny, nz = star[(i+1) % 10]
        for side in (-1, 1):
            mesh.poly2([(side * 1.75, 0, 72), (side, y, z), (side, ny, nz)], (side, 0, 0), 'gold')
        mesh.poly2([(-1, y, z), (1, y, z), (1, ny, nz), (-1, ny, nz)],
                   (0, z - nz, ny - y), 'gold')
    mesh.save(OUTPUT / 'christmas.md3', 'christmas')


def halloween():
    mesh = Mesh(CELLS, ATLAS, 1.6)
    mesh.surf('pumpkin_skin', SHADER + 'pumpkin_skin')
    mesh.cells['pumpkin'] = (0, 0, 1)
    ellipsoid(mesh, (0, 0, 8.3), (10.4, 10.1, 8.3), 'pumpkin', segments=60, bands=22, ribs=10)
    mesh.surf('pumpkin_stem', SHADER + 'holiday_prop')
    mesh.smooth_tube([(0, 0, 15.3), (-.7, .1, 17.4), (-2.0, .45, 19.0)], 1.55, 'wood', segs=8, cap1=True)
    mesh.surf('pumpkin_glow', SHADER + 'holiday_fire')
    ellipsoid(mesh, (0, 0, 8.35), (8.0, 7.7, 6.4), 'cream')
    mesh.save(OUTPUT / 'pumpkin.md3', 'pumpkin')

    mesh = Mesh(CELLS, ATLAS, 1.55)
    mesh.surf('wax', SHADER + 'holiday_prop')
    mesh.cyl((0, 0, 0), (0, 0, .7), 3, 2.8, mat='wood', segs=16)
    mesh.cyl((0, 0, .6), (0, 0, 6.2), 1.6, 1.35, mat='wax', segs=16)
    ellipsoid(mesh, (1.18, -.4, 4.7), (.32, .42, 1.18), 'cream', segments=8, bands=5)
    mesh.cyl((0, 0, 6.2), (0, 0, 7.05), .20, mat='black', segs=6)
    mesh.surf('flame', SHADER + 'holiday_fire')
    ellipsoid(mesh, (.10, 0, 8.6), (.70, .69, 1.6), 'hot',
              segments=9, bands=8, taper=.25, lean=(.26, 0))
    ellipsoid(mesh, (.10, 0, 7.9), (.55, .55, .96), 'cream', segments=9, bands=8)
    mesh.save(OUTPUT / 'candle.md3', 'candle')


def easter():
    for coat in ('fur', 'ivory'):
        mesh = Mesh(CELLS, ATLAS, 1.4)
        mesh.surf('rabbit', SHADER + 'holiday_prop')
        ellipsoid(mesh, (-1.9, 0, 5.2), (5.4, 4.55, 5.2), coat)
        ellipsoid(mesh, (1.1, 0, 7.7), (3.4, 3.45, 4.65), coat)
        ellipsoid(mesh, (2.1, 0, 12.2), (3.28, 3.05, 3.48), coat)
        ellipsoid(mesh, (-6.6, 0, 4.1), (1.82, 1.72, 1.67), 'cream')
        for side in (-1, 1):
            ellipsoid(mesh, (2.8, side*2.35, 1.16), (2.8, 1.24, 1.13), coat)
            ellipsoid(mesh, (-.3, side*1.47, 18.1), (1.13, 1.06, 4.61), coat,
                      lean=(-1.1, side*.75))
            ellipsoid(mesh, (.28, side*1.53, 18.53), (.65, .70, 3.62), 'pink',
                      lean=(-1.11, side*.73))
            ellipsoid(mesh, (3.3, side*2.50, 13), (.47, .47, .58), 'black')
            ellipsoid(mesh, (3.51, side*2.75, 13.23), (.14, .14, .14), 'cream',
                      segments=7, bands=5)
            ellipsoid(mesh, (4.39, side*.88, 10.96), (1.22, 1.24, .93), 'ivory')
        ellipsoid(mesh, (5.43, 0, 11.63), (.50, .64, .48), 'pink')
        mesh.save(OUTPUT / f'rabbit_{coat}.md3', 'rabbit_' + coat)

    for color in ('rose', 'mint', 'blue', 'gold'):
        mesh = Mesh(CELLS, ATLAS)
        mesh.surf('egg', SHADER + 'holiday_prop')
        ellipsoid(mesh, (0, 0, 2.64), (1.94, 1.94, 2.64), 'egg_' + color,
                  segments=16, bands=14, taper=.17, lean=(.47, .10))
        mesh.save(OUTPUT / f'egg_{color}.md3', 'egg_' + color)


def digit_path(digit, height):
    """The middle line of a balloon digit, (right, up) from its bottom centre."""
    k = height / 18
    pts = []
    if digit == '2':
        for i in range(13):
            a = math.radians(158 - 196 * i / 12)
            pts.append((5.1 * math.cos(a), 12.9 + 5.1 * math.sin(a)))
        pts += [(-1.4, 5.2), (-5.2, 0), (0, 0), (5.4, 0)]
    else:
        pts += [(5.0, 18), (0, 18), (-4.2, 18), (-4.5, 14.2), (-4.7, 10.4)]
        for i in range(16):
            a = math.radians(128 - 272 * i / 15)
            pts.append((0.4 + 5.9 * math.cos(a), 6.2 + 5.9 * math.sin(a)))
    return [(x * k, y * k) for x, y in pts]


def digit(mesh, char, x, y, z, height, radius, mat, segs=10, lean=0):
    """A puffy digit in the y-z plane (it faces +x): foil balloons, candles."""
    pts = []
    for right, up in digit_path(char, height):
        pts.append((x - lean * up, y + right, z + up))
    mesh.smooth_tube(pts, radius, mat, segs=segs, cap0=True, cap1=True)
    return pts


def balloon(mesh, top, size, color, anchor):
    """A latex balloon whose knot hangs at top, its string down to anchor."""
    x, y, z = top
    ellipsoid(mesh, (x, y, z + size * 1.18), (size, size, size * 1.18), color,
              segments=14, bands=10, taper=-.13)
    mesh.cyl((x, y, z + .35), (x, y, z - .55), size * .1, size * .2, mat=color, segs=6)
    string = []
    for i in range(9):
        f = i / 8
        string.append((x + (anchor[0] - x) * f + .9 * math.sin(f * 5.2),
                       y + (anchor[1] - y) * f,
                       z - .5 + (anchor[2] - z + .5) * f))
    mesh.smooth_tube(string, .1, 'white', segs=3)


def checkered_flag(mesh, foot, height, toward):
    """A pole with a small chequered flag, waving towards `toward` (y). The
    cloth gets its own texture coordinates: six by four checks."""
    x, y, z = foot
    top = (x, y + toward * .12 * height, z + height)
    mesh.cyl((x, y, z), top, .24, .2, mat='silver', segs=6)
    ellipsoid(mesh, (top[0], top[1], top[2] + .3), (.45, .45, .45), 'latex_gold', segments=6, bands=4)
    cu0, cv0, size = mesh.cells['checker']
    width, drop, cols = 9.5, 6.4, 6
    for side in (-1, 1):
        rows = []
        for i in range(cols + 1):
            f = i / cols
            wave = 1.1 * math.sin(f * 3.6)
            p0 = (top[0] + side * .05 + wave, top[1] + toward * width * f, top[2] - .2 - 1.3 * f)
            rows.append((p0, (p0[0], p0[1], p0[2] - drop), cu0 + size * (.125 + .75 * f)))
        idx = [(mesh.vert(a, (side, 0, 0), 'checker', (u, cv0 + size * .25)),
                mesh.vert(b, (side, 0, 0), 'checker', (u, cv0 + size * .75))) for a, b, u in rows]
        for (a0, b0), (a1, b1) in zip(idx, idx[1:]):
            if side * toward > 0:
                mesh.tri(a0, a1, b1)
                mesh.tri(a0, b1, b0)
            else:
                mesh.tri(a0, b1, a1)
                mesh.tri(a0, b0, b1)


def birthday():
    # "25": two gold-and-orange foil numbers on strings over a gift stack
    mesh = Mesh(CELLS, ATLAS, 1.2)
    mesh.surf('numbers', SHADER + 'holiday_prop')
    two = digit(mesh, '2', 0, -6.4, 33, 20, 2.35, 'foil_orange', segs=12, lean=.08)
    five = digit(mesh, '5', 0, 6.4, 34.5, 20, 2.35, 'foil_gold', segs=12, lean=.08)
    for low in (min(two, key=lambda p: p[2]), min(five, key=lambda p: p[2])):
        string = [(low[0] + .5 * math.sin(f * 4.4), low[1] * (1 - .8 * f), low[2] - 2.2 - (low[2] - 16.5) * f)
                  for f in (i / 8 for i in range(9))]
        mesh.smooth_tube(string, .1, 'white', segs=3)
    mesh.save(OUTPUT / 'birthday_25.md3', 'birthday_25')

    mesh = Mesh(CELLS, ATLAS, 2.4)
    mesh.surf('gifts', SHADER + 'holiday_prop')
    for item in ((0, 0, 0, 13, 13, 9, 'checker', 'q3r'),
                 (0, 0, 9.2, 9, 8, 6.5, 'q3r', 'white'),
                 (2, 13, 0, 9, 10, 7, 'charcoal', 'q3r'),
                 (-3, -12.5, 0, 10, 8, 6, 'white', 'q3r')):
        gift(mesh, *item)
    mesh.save(OUTPUT / 'birthday_gifts.md3', 'birthday_gifts')

    # a bunch of balloons in the team colours, tied to a weight with two flags
    mesh = Mesh(CELLS, ATLAS, 1.4)
    mesh.surf('bunch', SHADER + 'holiday_prop')
    rng = random.Random(25)
    anchor = (0, 0, 5.4)
    mesh.cyl((0, 0, 0), (0, 0, 4.2), 3.1, 2.4, mat='charcoal', segs=12)
    ellipsoid(mesh, (0, 0, 4.6), (1.2, 1.2, .9), 'q3r', segments=8, bands=4)
    for i, color in enumerate(('q3r', 'white', 'charcoal', 'latex_gold', 'q3r', 'white', 'q3r')):
        a = i * 2.39996 + .4
        r = 3.5 + 3.4 * math.sqrt(i / 6)
        balloon(mesh, (r * math.cos(a) * .85, r * math.sin(a), 29 + 9.5 * (i % 3) / 2 + rng.uniform(-1.6, 1.6)),
                3.7 + rng.uniform(-.3, .4), color, anchor)
    for side in (-1, 1):
        checkered_flag(mesh, (.5, side * 1.1, 3.6), 13.5, side)
    mesh.save(OUTPUT / 'birthday_balloons.md3', 'birthday_balloons')

    # the cake: two frosted tiers with orange drips and a chequered band on a
    # stand, number candles "2" and "5" on top
    mesh = Mesh(CELLS, ATLAS, 1.6)
    mesh.surf('cake', SHADER + 'holiday_prop')
    mesh.cyl((0, 0, 0), (0, 0, .8), 5.2, 4.8, mat='silver', segs=20)
    mesh.cyl((0, 0, .8), (0, 0, 7.4), 1.25, .9, mat='silver', segs=12)
    mesh.cyl((0, 0, 7.4), (0, 0, 8.1), 10.6, 10.9, mat='silver', segs=28)
    tiers = ((8.6, 8.1, 6.2), (5.9, 14.3, 4.6))
    for radius, base, height in tiers:
        mesh.cyl((0, 0, base), (0, 0, base + height), radius, mat='frosting', segs=28)
        mesh.cyl((0, 0, base + .35), (0, 0, base + 1.6), radius + .14, mat='checker', segs=28, cap0=False, cap1=False)
        count = int(radius * 2.6)
        for j in range(count):
            a = math.tau * (j + .5) / count
            drop = 1.2 + 1.3 * (.5 + .5 * math.sin(j * 2.7))
            ellipsoid(mesh, ((radius + .05) * math.cos(a), (radius + .05) * math.sin(a), base + height - drop * .5),
                      (.62, .62, drop * .55), 'q3r', segments=6, bands=4)
        mesh.cyl((0, 0, base + height - .02), (0, 0, base + height + .3), radius + .12, radius - .2,
                 mat='q3r', segs=28)
    top = tiers[-1][1] + tiers[-1][2] + .3
    flames = []
    for char, y in (('2', -2.2), ('5', 2.2)):
        pts = digit(mesh, char, 0, y, top, 4.6, .55, 'q3r' if char == '2' else 'latex_gold', segs=7)
        high = max(pts, key=lambda p: p[2] - .2 * abs(p[1] - y))
        mesh.cyl((high[0], high[1], high[2] + .4), (high[0], high[1], high[2] + 1.2), .1, mat='black', segs=5)
        flames.append((high[0], high[1], high[2] + 2.3))
    for i in range(18):
        a = i * 2.39996
        r = 4.8 * math.sqrt((i + .5) / 18)
        ellipsoid(mesh, (r * math.cos(a), r * math.sin(a), top - .05), (.34, .34, .2),
                  ('latex_gold', 'white', 'charcoal')[i % 3], segments=5, bands=3)
    mesh.surf('flames', SHADER + 'holiday_fire')
    for x, y, z in flames:
        ellipsoid(mesh, (x, y, z), (.5, .5, 1.1), 'hot', segments=8, bands=6, taper=.25)
        ellipsoid(mesh, (x, y, z - .45), (.36, .36, .62), 'cream', segments=8, bands=6)
    mesh.save(OUTPUT / 'birthday_cake.md3', 'birthday_cake')


if __name__ == '__main__':
    OUTPUT.mkdir(parents=True, exist_ok=True)
    textures()
    christmas()
    halloween()
    easter()
    birthday()
