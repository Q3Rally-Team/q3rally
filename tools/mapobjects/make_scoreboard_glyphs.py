"""Add letters to the stadium scoreboard's glyph atlas.

models/mapobjects/q3r_scoreboard/digits.tga holds 16 x 2 glyph cells of
64 x 128 (white, coverage in alpha, a soft glow). The first 22 glyphs
("0123456789:+-!ACFGIKLO", cgame/cg_autoball.c AB_GLYPHS) stay as they are;
this tool draws the extra ones into the free cells in the same style:
DejaVu Sans Condensed Bold, scaled to the cap height and stroke of the
existing "L", with the same glow.

usage: make_scoreboard_glyphs.py [--font DejaVuSansCondensed-Bold.ttf]
"""
from __future__ import annotations

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
ATLAS = ROOT / 'baseq3r/models/mapobjects/q3r_scoreboard/digits.tga'
OLD = "0123456789:+-!ACFGIKLO"
NEW = "PNERSTHD/Y"          # cells 22..31
CELL_W, CELL_H = 64, 128
TOP, BOTTOM = 23, 104        # cap height of the existing letters


def glyph(font: ImageFont.FreeTypeFont, ch: str, sx: float, sy: float) -> np.ndarray:
    big = Image.new('L', (400, 400), 0)
    draw = ImageDraw.Draw(big)
    draw.text((100, 50), ch, font=font, fill=255)
    box = big.getbbox()
    ref = Image.new('L', (400, 400), 0)
    ImageDraw.Draw(ref).text((100, 50), 'H', font=font, fill=255)
    cap = ref.getbbox()                                  # cap height of the font
    piece = big.crop((box[0], box[1], box[2], box[3]))
    w = max(1, round(piece.width * sx))
    h = max(1, round(piece.height * sy))
    piece = piece.resize((w, h), Image.Resampling.LANCZOS)
    cell = Image.new('L', (CELL_W, CELL_H), 0)
    y = TOP + round((box[1] - cap[1]) * sy)              # keep the glyph's place against the caps
    cell.paste(piece, ((CELL_W - w) // 2, y))
    core = np.asarray(cell, dtype=float)
    glow = np.asarray(cell.filter(ImageFilter.GaussianBlur(5)), dtype=float) * 0.75
    return np.maximum(core, glow)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--font', default='/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf')
    args = ap.parse_args()
    font = ImageFont.truetype(args.font, 200)
    probe = Image.new('L', (400, 400), 0)
    ImageDraw.Draw(probe).text((100, 50), 'L', font=font, fill=255)
    lb = probe.getbbox()
    sx = (57 - 13 + 1) / (lb[2] - lb[0])                 # the atlas' "L": x 13..57
    sy = (BOTTOM - TOP + 1) / (lb[3] - lb[1])
    atlas = Image.open(ATLAS).convert('RGBA')
    alpha = np.asarray(atlas.split()[3], dtype=float).copy()
    for i, ch in enumerate(NEW):
        k = len(OLD) + i
        r, c = divmod(k, 16)
        alpha[r * CELL_H:(r + 1) * CELL_H, c * CELL_W:(c + 1) * CELL_W] = glyph(font, ch, sx, sy)
    out = Image.new('RGBA', atlas.size, (255, 255, 255, 0))
    out.putalpha(Image.fromarray(np.clip(alpha, 0, 255).astype(np.uint8)))
    out.save(ATLAS)
    print('glyphs:', OLD + NEW)


if __name__ == '__main__':
    main()
