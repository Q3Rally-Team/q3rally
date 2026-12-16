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
}
ATLAS = 256
TILE = 40
CELLS = {name: ((i % 6) * TILE / ATLAS, (i // 6) * TILE / ATLAS, TILE / ATLAS)
         for i, name in enumerate(PALETTE)}


def textures():
    rng = random.Random(391)
    atlas = Image.new('RGB', (ATLAS, ATLAS))
    for name, color in PALETTE.items():
        u, v, _ = CELLS[name]
        x0, y0 = round(u * ATLAS), round(v * ATLAS)
        for y in range(TILE):
            for x in range(TILE):
                shade = rng.gauss(0, 3.2)
                if name.startswith('pine'):
                    shade += 9 * math.cos(.77 * x + .24 * y)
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


if __name__ == '__main__':
    OUTPUT.mkdir(parents=True, exist_ok=True)
    textures()
    christmas()
    halloween()
    easter()
