"""Bake the WebUI's CSS backgrounds and its progress bar into menu art.

The native screens draw what the WebUI gets from CSS (garage.css):
  web_stripes.png      body: repeating-linear-gradient(132deg, #0b0b0b 0 12px,
                       #171717 12px 13px), one 13px period over 64 texels;
                       scripts/q3r_webstyle.shader turns the pixel position into
                       the distance along the gradient line
  web_showroom.png     .showroom: radial-gradient(ellipse at center, #38302c,
                       #141414 75%) in box-relative coordinates
  showroom_clouds.png  horizontally repeating cloud bank with transparent edges
  showroom_lightning.png  forked lightning with a soft halo in alpha
  winter_flake.png     a snowflake (also the night's stars): a firm core, soft rim
  showroom_ripple.png  a raindrop's ring on the wet turntable
  showroom_pool.png    the headlights' pool of light, brighter towards the car
  showroom_beam.png    a headlight's cone in fog, seen from the side
  showroom_shaft.png   a shaft of sunlight, soft at the sides and both ends
  web_progress_*.png   Chrome's dark <progress>, as it paints it on a #171717
                       section: columns 0-3 left cap, 4 middle, 12-15 right cap
  web_scrollbar.png    Chrome's dark scrollbar, white with coverage in alpha:
                       rows 0-14 the up arrow button (flipped for down),
                       rows 15-19 and 20-24 the thumb's top and bottom caps,
                       rows 25-31 the dark <select>'s arrow (columns 0-9)
  web_ramp_h.png       the Paintshop's color picker: white, opaque on the left
                       and clear on the right (the square's saturation)
  web_ramp_v.png       white, clear at the top and opaque at the bottom; drawn
                       in black for the square's value
  web_hue.png          the hue bar, red - yellow - green - cyan - blue - magenta - red

The rooms of the garage and the Paintshop (scripts/q3r_garage_rooms.shader,
q3_ui/ui_players.c) lay these on the floor of their 3D scenes:
  web_softshadow.png   a car's contact shadow: white, alpha falling off from
                       the middle (drawn black)
  web_glow.png         a pool of light: white, alpha falling off (added)
  web_turntable.png    the showroom's turntable: a dark disc with fine rings
                       and an orange rim, clear outside
  winter_disc.png      powder with breaks over the metal rim
  winter_powder.png    tileable snow with deposition order in alpha
  web_grate.png        the paint booth's floor grate, one tile
  web_baynumbers.png   1 2 3 4 for the bays' floors, Barlow Condensed Bold
"""
from __future__ import annotations
import argparse
import math
import random
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / 'baseq3r/menu/ui'

DARK, LIGHT = 0x0b, 0x17
PERIOD, LIGHT_FROM = 13.0, 12.0

# Captured from Chrome (headless, color-scheme: dark) at 1920x1080, box left
# 222.3, right 554.9; rows top to bottom, columns left to right.
TRACK_LEFT = [  # empty bar, left cap
    [23, 35, 81, 116], [35, 115, 96, 71], [82, 96, 59, 59], [116, 71, 59, 59],
    [116, 71, 59, 59], [82, 96, 59, 59], [35, 115, 95, 71], [23, 35, 81, 116]]
TRACK_MIDDLE = [133, 59, 59, 59, 59, 59, 59, 133]
TRACK_RIGHT = [
    [116, 81, 35, 23], [71, 96, 115, 35], [59, 95, 83, 23], [71, 116, 23, 23],
    [71, 116, 23, 23], [59, 95, 83, 23], [71, 95, 115, 35], [116, 81, 35, 23]]
FILL_LEFT = [
    [(23, 23, 23), (99, 50, 26), (178, 97, 57), (156, 121, 104)],
    [(102, 50, 25), (160, 121, 102), (194, 109, 67), (235, 93, 22)],
    [(179, 98, 57), (194, 109, 67), (255, 85, 0), (255, 85, 0)],
    [(157, 122, 104), (235, 93, 22), (255, 85, 0), (255, 85, 0)],
    [(157, 122, 104), (235, 93, 22), (255, 85, 0), (255, 85, 0)],
    [(179, 98, 57), (194, 109, 67), (255, 85, 0), (255, 85, 0)],
    [(102, 50, 25), (160, 121, 102), (194, 108, 66), (235, 93, 22)],
    [(23, 23, 23), (99, 50, 26), (178, 97, 57), (156, 121, 104)]]
FILL_MIDDLE = [(133, 133, 133)] + [(255, 85, 0)] * 6 + [(133, 133, 133)]
FILL_RIGHT = [  # value at 100%
    [(156, 121, 104), (178, 97, 57), (99, 50, 26), (23, 23, 23)],
    [(235, 93, 22), (194, 109, 67), (160, 121, 102), (102, 50, 25)],
    [(255, 85, 0), (255, 85, 0), (194, 108, 66), (179, 98, 58)],
    [(255, 85, 0), (255, 85, 0), (235, 93, 22), (157, 122, 104)],
    [(255, 85, 0), (255, 85, 0), (235, 93, 22), (157, 122, 104)],
    [(255, 85, 0), (255, 85, 0), (194, 108, 66), (179, 98, 58)],
    [(235, 93, 22), (194, 108, 66), (160, 121, 102), (102, 50, 25)],
    [(156, 121, 104), (178, 97, 57), (99, 50, 26), (23, 23, 23)]]


def stripes() -> Image.Image:
    image = Image.new('RGB', (64, 1))
    for i in range(64):
        start, end = i * PERIOD / 64, (i + 1) * PERIOD / 64
        light = max(0.0, min(end, PERIOD) - max(start, LIGHT_FROM)) / (end - start)
        value = round(DARK + (LIGHT - DARK) * light)
        image.putpixel((i, 0), (value, value, value))
    return image


def showroom(size: int = 512) -> Image.Image:
    inner, outer = (0x38, 0x30, 0x2c), (0x14, 0x14, 0x14)
    image = Image.new('RGB', (size, size))
    pixels = image.load()
    for y in range(size):
        v = ((y + 0.5) / size - 0.5) / (0.5 * math.sqrt(2))
        for x in range(size):
            u = ((x + 0.5) / size - 0.5) / (0.5 * math.sqrt(2))
            t = min(1.0, math.hypot(u, v) / 0.75)
            pixels[x, y] = tuple(round(a + (b - a) * t) for a, b in zip(inner, outer))
    return image

# Captured from Chrome's dark classic scrollbar (track #2c2c2c, arrows and
# thumb #9f9f9f) as coverage 0-255 of the light color.
SCROLL_UP = [[0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 255, 255, 255, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 0, 0, 0, 0, 0], [0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0, 0], [0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]]
SCROLL_CAP_TOP = [[0, 7, 144, 217, 246, 217, 142, 7, 0], [53, 213, 255, 255, 255, 255, 255, 213, 49], [126, 255, 255, 255, 255, 255, 255, 255, 126], [213, 255, 255, 255, 255, 255, 255, 255, 197], [246, 255, 255, 255, 255, 255, 255, 255, 237]]      # 9 columns, at column 3 of the 15
SELECT_ARROW = [[0, 114, 24, 0, 0, 0, 0, 24, 111, 0], [105, 255, 219, 25, 0, 0, 25, 219, 255, 101], [24, 223, 255, 219, 24, 24, 219, 255, 219, 24], [0, 28, 220, 255, 222, 222, 255, 220, 25, 0], [0, 0, 29, 222, 255, 255, 220, 28, 0, 0], [0, 0, 0, 28, 226, 223, 28, 0, 0, 0], [0, 0, 0, 0, 32, 29, 0, 0, 0, 0]]   # 10 x 7, white on #111

SCROLL_CAP_BOTTOM = [[255, 255, 255, 255, 255, 255, 255, 255, 255], [213, 255, 255, 255, 255, 255, 255, 255, 197], [126, 255, 255, 255, 255, 255, 255, 255, 124], [4, 204, 255, 255, 255, 255, 255, 206, 4], [0, 7, 142, 217, 246, 217, 142, 7, 0]]


def scrollbar() -> Image.Image:
    image = Image.new('RGBA', (16, 32), (255, 255, 255, 0))
    for y, row in enumerate(SCROLL_UP):
        for x, value in enumerate(row):
            image.putpixel((x, y), (255, 255, 255, value))
    for top, cap in ((15, SCROLL_CAP_TOP), (20, SCROLL_CAP_BOTTOM)):
        for y, row in enumerate(cap):
            for x, value in enumerate(row):
                image.putpixel((3 + x, top + y), (255, 255, 255, value))
    for y, row in enumerate(SELECT_ARROW):
        for x, value in enumerate(row):
            image.putpixel((x, 25 + y), (255, 255, 255, value))
    return image


def progress(left, middle, right) -> Image.Image:
    def rgb(value):
        return value if isinstance(value, tuple) else (value, value, value)
    image = Image.new('RGB', (16, 8), (23, 23, 23))
    for y in range(8):
        for x in range(4):
            image.putpixel((x, y), rgb(left[y][x]))
            image.putpixel((12 + x, y), rgb(right[y][x]))
        for x in range(4, 12):
            image.putpixel((x, y), rgb(middle[y]))
    return image


def ramp(width: int, height: int, horizontal: bool) -> Image.Image:
    image = Image.new('RGBA', (width, height))
    for y in range(height):
        for x in range(width):
            t = x / (width - 1) if horizontal else y / (height - 1)
            alpha = round(255 * (1 - t)) if horizontal else round(255 * t)
            image.putpixel((x, y), (255, 255, 255, alpha))
    return image


def hue(width: int = 256, height: int = 4) -> Image.Image:
    import colorsys
    image = Image.new('RGB', (width, height))
    for x in range(width):
        r, g, b = colorsys.hsv_to_rgb(x / (width - 1), 1.0, 1.0)
        for y in range(height):
            image.putpixel((x, y), (round(r * 255), round(g * 255), round(b * 255)))
    return image


def radial(size: int, falloff) -> Image.Image:
    image = Image.new('RGBA', (size, size))
    half = (size - 1) / 2
    for y in range(size):
        for x in range(size):
            r = math.hypot(x - half, y - half) / half
            image.putpixel((x, y), (255, 255, 255, round(255 * max(0.0, min(1.0, falloff(r))))))
    return image


def soft_shadow(size: int = 128) -> Image.Image:
    # dense in the middle, gone at the edge (a smoothstep over the radius)
    def falloff(r):
        t = max(0.0, min(1.0, (r - 0.25) / 0.75))
        return 1.0 - t * t * (3 - 2 * t)
    return radial(size, falloff)


def glow(size: int = 128) -> Image.Image:
    return radial(size, lambda r: max(0.0, 1.0 - r) ** 2)


def turntable(size: int = 512) -> Image.Image:
    image = Image.new('RGBA', (size, size))
    half = (size - 1) / 2
    for y in range(size):
        for x in range(size):
            r = math.hypot(x - half, y - half) / half
            if r > 1.0:
                continue
            shade = 0x36 - 0x16 * r                      # lighter in the middle
            ring = (r * 9.0) % 1.0
            if ring < 0.035:
                shade += 7                               # fine machined rings
            color = (round(shade), round(shade * 0.95), round(shade * 0.92))
            if 0.955 < r <= 0.975:
                color = (255, 85, 0)                     # the orange rim
            elif r > 0.975:
                color = (0x30, 0x2d, 0x2b)               # the bevel
            alpha = 255 if r < 0.995 else round(255 * (1.0 - r) / 0.005)
            image.putpixel((x, y), color + (alpha,))
    return image


def winter_snow(output: Path, size: int = 512) -> None:
    """Bake a periodic, multiscale drift field in model space."""
    rng = random.Random(193)
    field = [0.0] * (size * size)
    for cells, weight in ((4, .31), (8, .25), (16, .2), (32, .16),
                          (64, .13), (128, .11), (256, .1), (512, .16)):
        grid = [rng.randrange(256) for _ in range(cells * cells)]
        # Wrap two samples on each side for seamless bicubic interpolation.
        tile = Image.new('L', (cells + 4, cells + 4))
        tile.putdata([grid[(y % cells) * cells + x % cells]
                      for y in range(-2, cells + 2) for x in range(-2, cells + 2)])
        layer = tile.resize((size, size), Image.Resampling.BICUBIC,
                            box=(2, 2, cells + 2, cells + 2))
        for i, value in enumerate(layer.getdata()):
            field[i] += (value - 128) * weight

    powder = Image.new('RGBA', (size, size))
    disc = Image.new('RGBA', (size, size))
    half = (size - 1) / 2
    for i, drift in enumerate(field):
        x, y = i % size, i // size
        shade = round(218 + drift * .24 + rng.gauss(0, 9))
        rgb = (shade - 13, shade, shade + 16)
        powder.putpixel((x, y), rgb + (round(151 + 1.65 * drift),))
        r = math.hypot(x - half, y - half) / half
        rim = max(0, 1 - abs(r - .965) * 40)
        opacity = min(255, 247 + drift * .8 - rim * 180)
        edge = max(0, min(1, (1 - r + drift * .00035) * 110))
        disc.putpixel((x, y), rgb + (round(opacity * edge),))
    powder.save(output / 'winter_powder.png')
    disc.save(output / 'winter_disc.png')


def showroom_seasons(output: Path, size: int = 512) -> None:
    """Make petals, leaves and dust, plus the three warm-season turntables."""
    rng = random.Random(273)

    petal = Image.new('RGBA', (128, 128))
    draw = ImageDraw.Draw(petal)
    draw.polygon([(34, 96), (26, 73), (30, 48), (47, 28), (65, 27),
                  (77, 35), (95, 31), (104, 49), (103, 70), (84, 89), (58, 100)],
                 fill='#df98b7')
    draw.polygon([(34, 96), (40, 65), (57, 48), (77, 35), (94, 34),
                  (100, 50), (96, 68), (79, 85), (55, 96)], fill='#ffe0e9')
    draw.line([(35, 95), (51, 82), (67, 69), (77, 53)], fill='#fff4f3', width=3)

    leaf = Image.new('RGBA', (128, 128))
    draw = ImageDraw.Draw(leaf)
    outline = [(57, 95), (39, 101), (37, 89), (17, 79), (27, 66), (15, 44),
               (45, 50), (42, 29), (54, 35), (67, 12), (78, 35), (88, 30),
               (84, 56), (112, 42), (101, 63), (110, 75), (91, 83), (88, 95), (70, 93)]
    draw.polygon(outline, fill='#d36a27')
    draw.polygon([(57, 95), (67, 12), *outline[10:]], fill='#f8b34e')
    draw.line([(60, 110), (63, 81), (67, 24)], fill='#7a442c', width=4)
    for tip in [(23, 50), (44, 71), (102, 51), (89, 73)]:
        draw.line([(63, 83), tip], fill='#b66a36', width=2)

    mote = radial(64, lambda r: max(0, 1 - r) ** 1.8)
    petal.resize((64, 64), Image.Resampling.LANCZOS).save(output / 'spring_petal.png')
    leaf.resize((64, 64), Image.Resampling.LANCZOS).save(output / 'autumn_leaf.png')
    mote.save(output / 'summer_mote.png')

    half = (size - 1) / 2
    for name, base, highlight in (
        ('spring', (37, 68, 51), (93, 126, 74)),
        ('summer', (89, 62, 40), (182, 135, 77)),
        ('autumn', (64, 42, 38), (116, 71, 45)),
    ):
        disc = Image.new('RGBA', (size, size))
        for y in range(size):
            v = y / half - 1
            for x in range(size):
                u = x / half - 1
                r = math.hypot(u, v)
                if r > 1:
                    continue
                # Light crossing the deck on the diagonal, with finer dappled highlights.
                light = math.exp(-((u + .55 * v + .2) / .56) ** 2)
                light *= .76 + .24 * math.cos(8 * v - 4 * u + math.sin(11 * u))
                grain = rng.gauss(0, 2.8)
                tint = tuple(round(a + light * (b - a) + grain) for a, b in zip(base, highlight))
                grooves = -6 if ((r * 11) % 1) < .045 else 0
                opacity = min(1, (1 - r) * 90)
                # Let the original orange rim and bevel through.
                if r > .936:
                    opacity *= max(0, (1 - r) / .064) ** 2
                disc.putpixel((x, y), tuple(c + grooves for c in tint) + (round(217 * opacity),))

        if name != 'summer':
            scatter = Image.new('RGBA', disc.size)
            source = petal if name == 'spring' else leaf
            count, scale = (125, 29) if name == 'spring' else (90, 43)
            for _ in range(count):
                angle = rng.uniform(0, math.tau)
                radius = half * rng.uniform(.26, .88)
                width = round(scale * rng.uniform(.45, 1.0))
                piece = source.rotate(rng.randrange(360), Image.Resampling.BICUBIC)
                piece = piece.resize((width, width), Image.Resampling.LANCZOS)
                x = round(half + radius * math.cos(angle) - width / 2)
                y = round(half + radius * math.sin(angle) - width / 2)
                scatter.alpha_composite(piece, (x, y))
            disc = Image.alpha_composite(disc, scatter)
        disc.save(output / f'{name}_disc.png')


def showroom_clouds(width: int = 1024, height: int = 256) -> Image.Image:
    """Build a seamless cloud bank with a soft silhouette and lit tops."""
    rng = random.Random(402)
    field = [0.0] * (width * height)
    for cols, rows, weight in ((5, 3, .50), (11, 5, .28), (23, 10, .15),
                               (47, 21, .08), (95, 43, .04), (191, 85, .022)):
        values = [rng.randrange(256) for _ in range(cols * rows)]
        tile = Image.new('L', (cols + 4, rows + 4))
        tile.putdata([values[(y % rows) * cols + x % cols]
                      for y in range(-2, rows + 2) for x in range(-2, cols + 2)])
        layer = tile.resize((width, height), Image.Resampling.BICUBIC,
                            box=(2, 2, cols + 2, rows + 2))
        for i, pixel in enumerate(layer.getdata()):
            field[i] += (pixel / 255 - .5) * weight

    def density(x: int, y: int) -> float:
        u, v = x / width, y / (height - 1)
        bank = .45 + .072 * math.sin(math.tau * u) + .032 * math.sin(math.tau * 3 * u)
        falloff = .24 - 1.53 * (v - bank) ** 2
        edge = max(0, min(1, v * 9, (1 - v) * 9))
        return max(0, min(1, (field[y * width + x] + falloff - .065) * 4)) * edge

    image = Image.new('RGBA', (width, height))
    for y in range(height):
        for x in range(width):
            coverage = density(x, y)
            shadeAbove = density((x + 7) % width, max(0, y - 10))
            rim = max(0, coverage - shadeAbove)
            shade = round(205 - 50 * coverage + 55 * rim + 12 * (1 - y / height))
            image.putpixel((x, y), (shade - 6, shade, shade + 7, round(255 * coverage)))
    return image


def showroom_lightning() -> Image.Image:
    """Draw a branched bolt with a narrow core and a diffuse halo."""
    core = Image.new('L', (256, 256))
    draw = ImageDraw.Draw(core)
    paths = (
        (5, 245, [(142, 8), (124, 45), (140, 62), (111, 101), (118, 119),
                  (98, 144), (104, 162), (80, 188), (83, 208), (66, 236), (68, 249)]),
        (3, 188, [(111, 101), (148, 112), (159, 134), (184, 145),
                  (178, 165), (207, 183), (216, 205)]),
        (3, 186, [(124, 45), (103, 55), (89, 73), (69, 74),
                  (62, 94), (41, 106)]),
        (2, 160, [(104, 162), (133, 178), (137, 199), (155, 221)]),
        (2, 153, [(159, 134), (171, 126), (190, 130), (201, 124)]),
    )
    for width, opacity, points in paths:
        for i, (start, end) in enumerate(zip(points, points[1:])):
            progress = i / max(1, len(points) - 2)
            strength = opacity * (1 - 0.62 * progress)
            draw.line((start, end), fill=round(strength),
                      width=max(1, round(width * (1 - 0.75 * progress))))
    halo = core.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(6))
    alpha = ImageChops.lighter(core, halo.point(lambda value: value // 2))
    image = Image.new('RGBA', core.size, (212, 231, 255))
    image.putalpha(alpha)
    return image


def showroom_weather_art(output: Path) -> None:
    """Sprites for the showroom's weather (q3_ui/ui_players.c)."""
    radial(64, lambda r: max(0.0, 1.0 - r / 0.42) ** 0.7 * 0.85
           + 0.15 * max(0.0, 1.0 - r) ** 2).save(output / 'winter_flake.png', optimize=True)
    radial(128, lambda r: 0.9 * math.exp(-((r - 0.80) / 0.07) ** 2)
           + 0.3 * math.exp(-((r - 0.55) / 0.06) ** 2)).save(output / 'showroom_ripple.png', optimize=True)

    pool = Image.new('RGBA', (128, 128))
    for y in range(128):
        for x in range(128):
            u, v = x / 127 * 2 - 1, y / 127 * 2 - 1
            r = min(1.0, math.hypot(u, v))
            near = 1 - 0.55 * (u + 1) / 2                  # s = 0 at the car
            pool.putpixel((x, y), (255, 255, 255, round(255 * (1 - r) ** 1.6 * near)))
    pool.save(output / 'showroom_pool.png', optimize=True)

    beam = Image.new('RGBA', (256, 128))
    for x in range(256):
        u = x / 255
        width = 0.16 + 0.84 * u                            # the cone opens
        along = (1 - u) ** 1.5 * min(1.0, u * 25)
        for y in range(128):
            n = abs(y / 127 - 0.5) / (0.5 * width)
            across = max(0.0, 1 - n * n) ** 1.6
            beam.putpixel((x, y), (255, 255, 255, round(255 * along * across)))
    beam.save(output / 'showroom_beam.png', optimize=True)

    shaft = Image.new('RGBA', (256, 64))
    for x in range(256):
        along = math.sin(math.pi * x / 255) ** 1.3
        for y in range(64):
            across = math.exp(-((y / 63 - 0.5) / 0.2) ** 2)
            shaft.putpixel((x, y), (255, 255, 255, round(255 * along * across)))
    shaft.save(output / 'showroom_shaft.png', optimize=True)


def grate(size: int = 64) -> Image.Image:
    image = Image.new('RGBA', (size, size), (0x1a, 0x1a, 0x1b, 255))
    for i in range(size):
        for w in range(2):
            image.putpixel((i, w), (0x2c, 0x2c, 0x2e, 255))
            image.putpixel((w, i), (0x2c, 0x2c, 0x2e, 255))
    return image


def bay_numbers(cell_w: int = 128, cell_h: int = 160) -> Image.Image:
    from PIL import ImageDraw, ImageFont
    font = ImageFont.truetype(str(ROOT / 'launcher/assets/fonts/BarlowCondensed-Bold.ttf'), 150)
    image = Image.new('RGBA', (cell_w * 4, cell_h), (255, 255, 255, 0))
    draw = ImageDraw.Draw(image)
    for i in range(4):
        text = str(i + 1)
        box = draw.textbbox((0, 0), text, font=font)
        x = i * cell_w + (cell_w - (box[2] - box[0])) / 2 - box[0]
        y = (cell_h - (box[3] - box[1])) / 2 - box[1]
        draw.text((x, y), text, font=font, fill=(255, 255, 255, 255))
    return image


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--output', type=Path, default=OUTPUT)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    stripes().save(args.output / 'web_stripes.png', optimize=True)
    showroom().save(args.output / 'web_showroom.png', optimize=True)
    progress(TRACK_LEFT, TRACK_MIDDLE, TRACK_RIGHT).save(args.output / 'web_progress_track.png', optimize=True)
    progress(FILL_LEFT, FILL_MIDDLE, FILL_RIGHT).save(args.output / 'web_progress_fill.png', optimize=True)
    scrollbar().save(args.output / 'web_scrollbar.png', optimize=True)
    ramp(256, 4, True).save(args.output / 'web_ramp_h.png', optimize=True)
    ramp(4, 256, False).save(args.output / 'web_ramp_v.png', optimize=True)
    hue().save(args.output / 'web_hue.png', optimize=True)
    soft_shadow().save(args.output / 'web_softshadow.png', optimize=True)
    glow().save(args.output / 'web_glow.png', optimize=True)
    turntable().save(args.output / 'web_turntable.png', optimize=True)
    winter_snow(args.output)
    showroom_seasons(args.output)
    showroom_clouds().save(args.output / 'showroom_clouds.png', optimize=True)
    showroom_lightning().save(args.output / 'showroom_lightning.png', optimize=True)
    showroom_weather_art(args.output)
    grate().save(args.output / 'web_grate.png', optimize=True)
    bay_numbers().save(args.output / 'web_baynumbers.png', optimize=True)


if __name__ == '__main__':
    main()
