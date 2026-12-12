"""The achievement medals: baseq3r/menu/achievements/medal_<name>_{locked,unlocked,t1..t8}.png.

python3 tools/ui_webstyle/hud_design/build_achievement_medals.py

Direction A of the design (achievements.py, medal_hex): a hexagonal plaque, its ring in the tier's
material (iron, steel, bronze, silver, gold, platinum, carbon, legend), the category's glyph and eight
pips for the tier. "locked" is the dark plaque, "unlocked" the category's badge (an accent ring).
256 x 256 with alpha, drawn from SVG with rsvg-convert. The names follow bg_achievements.c.
"""
import pathlib
import subprocess
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import achievements as ACH  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parents[3]
OUT = ROOT / 'baseq3r' / 'menu' / 'achievements'
NAMES = {'distance': 'driven'}       # the medals keep the old file names
SIZE = 256


def render(svg, path):
    with tempfile.NamedTemporaryFile('w', suffix='.svg', delete=False) as f:
        f.write(svg)
    subprocess.run(['rsvg-convert', '-w', str(SIZE), '-h', str(SIZE), '-o', str(path), f.name], check=True)
    pathlib.Path(f.name).unlink()


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    count = 0
    for key, title, glyph, *_ in ACH.CATEGORIES:
        name = NAMES.get(key, key)
        render(ACH.medal_hex(glyph, 0, SIZE), OUT / f'medal_{name}_locked.png')
        render(ACH.medal_hex(glyph, 0, SIZE, badge=True), OUT / f'medal_{name}_unlocked.png')
        for tier in range(1, 9):
            render(ACH.medal_hex(glyph, tier, SIZE), OUT / f'medal_{name}_t{tier}.png')
        count += 10
    print(count, 'medals in', OUT)


if __name__ == '__main__':
    main()
