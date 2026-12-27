"""A Paintshop achievement sticker: baseq3r/gfx/paintshop/stickers/ach_<key>.png.

python3 tools/ui_webstyle/hud_design/build_achievement_sticker.py hotpotato "BOMB PASSES"

The achievement stickers are a large orange hexagon with the category's glyph and a name plate under
it (418 x 512). This takes the frame of ach_ghost.png, clears its glyph and label and draws the
glyph from achievements.py (24-unit box, 9.2 px a unit, 1.8 stroke, centred at 209/204) and the name
in Barlow Condensed Bold (launcher/assets/fonts), at most 66 px and no wider than 350 px. Run on
"ghost" "GHOST BEATEN" it draws the original sticker again, up to antialiasing.
"""
import pathlib
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import achievements as ACH  # noqa: E402

ROOT = HERE.parents[2]
STICKERS = ROOT / 'baseq3r' / 'gfx' / 'paintshop' / 'stickers'
FONT = ROOT / 'launcher' / 'assets' / 'fonts' / 'BarlowCondensed-Bold.ttf'
UNIT, STROKE, CX, CY = 9.2, 1.8, 209, 204


def build(key, label, out):
    tpl = np.array(Image.open(STICKERS / 'ach_ghost.png').convert('RGBA'))
    r, g, b, a = (tpl[..., i].astype(int) for i in range(4))
    grey = (abs(r - g) < 14) & (abs(g - b) < 14) & (r > 24) & (a > 0)
    area = np.zeros(grey.shape, bool)
    area[95:320, 95:323] = True        # the glyph on the dark field
    area[420:496, 18:400] = True       # the label in its plate
    tpl[grey & area] = (20, 20, 20, 255)
    im = Image.fromarray(tpl)

    w, h = im.size
    svg = (f'<svg width="{w}" height="{w}" viewBox="0 0 {w} {w}" xmlns="http://www.w3.org/2000/svg">'
           f'<g transform="translate({CX - 12 * UNIT} {CY - 12 * UNIT}) scale({UNIT})">'
           f'{ACH.glyph(key, "#ffffff", STROKE)}</g></svg>')
    with tempfile.TemporaryDirectory() as tmp:
        src, png = pathlib.Path(tmp) / 'g.svg', pathlib.Path(tmp) / 'g.png'
        src.write_text(svg)
        subprocess.run(['rsvg-convert', '-o', str(png), str(src)], check=True)
        layer = Image.new('RGBA', im.size, (0, 0, 0, 0))
        layer.paste(Image.open(png).convert('RGBA'), (0, 0))
    im.alpha_composite(layer)

    size = 66
    while True:
        font = ImageFont.truetype(str(FONT), size)
        box = font.getbbox(label)
        if box[2] - box[0] <= 350 or size <= 30:
            break
        size -= 1
    ImageDraw.Draw(im).text((CX - (box[0] + box[2]) / 2, 459 - (box[1] + box[3]) / 2), label,
                            font=font, fill=(255, 255, 255, 255))
    im.save(out)


if __name__ == '__main__':
    key, label = sys.argv[1], sys.argv[2]
    out = sys.argv[3] if len(sys.argv) > 3 else STICKERS / f'ach_{key}.png'
    build(key, label, out)
    print(out)
