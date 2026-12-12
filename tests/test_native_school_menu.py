"""The driving school's menu pages fit every window the game supports.

The school page (lessons and game modes) and the first-start offer have no
WebUI twin to measure against, so this checks the native layout for what
goes wrong first when a window gets small or wide: everything stays inside
the page, nothing overlaps, and the parts sit in the order the design shows.
"""
import json
import pathlib
import tempfile

from test_native_gfxloading import ROOT, compile_harness, run

SIZES = [(800, 600), (1024, 768), (1280, 720), (1280, 1024), (1366, 768), (1600, 900),
         (1680, 1050), (1920, 1080), (2560, 1440), (3840, 2160)]


def layouts(tab):
    with tempfile.TemporaryDirectory(dir=ROOT / 'tests') as directory:
        exe = compile_harness(pathlib.Path(directory))
        return [json.loads(line) for line in run(exe, [f'school {w} {h} {tab}' for w, h in SIZES])]


def inside(inner, outer, slack=0.5):
    return (inner[0] >= outer[0] - slack and inner[1] >= outer[1] - slack and
            inner[0] + inner[2] <= outer[0] + outer[2] + slack and inner[1] + inner[3] <= outer[1] + outer[3] + slack)


def apart(a, b):
    return (a[0] + a[2] <= b[0] + 0.5 or b[0] + b[2] <= a[0] + 0.5 or
            a[1] + a[3] <= b[1] + 0.5 or b[1] + b[3] <= a[1] + 0.5)


def test_the_lessons_tab_fits_every_size():
    for (width, height), l in zip(SIZES, layouts(0)):
        size = f'{width}x{height}'
        page = [0, 0, width, l['page']]
        for name in ('back', 'tab0', 'tab1', 'left', 'right', 'start'):
            assert inside(l[name], page), (size, name)
        rows = l['rows']
        for row in rows:
            assert inside(row, l['left']), (size, row)
        for a, b in zip(rows, rows[1:]):
            assert b[1] >= a[1] + a[3], (size, 'rows overlap')
        assert inside(l['start'], l['right']), size
        if l['shot'][3] > 0:
            assert inside(l['shot'], l['right']), size
            assert l['learnY'] > l['shot'][1] + l['shot'][3], size
        assert l['marks'][0] >= l['right'][0] and l['marks'][0] < l['right'][0] + l['right'][2], size
        assert l['learnLines'] >= 1 and l['learnW'] > 100, size
        # the start button under the text and the medals
        assert l['start'][1] > l['learnY'] and l['start'][1] > l['marks'][1], size
        assert l['tab0'][0] + l['tab0'][2] < l['tab1'][0], size


def test_the_game_modes_tab_fits_every_size():
    for (width, height), l in zip(SIZES, layouts(1)):
        size = f'{width}x{height}'
        page = [0, 0, width, l['page']]
        cards = l['cards']
        for card in cards:
            assert inside(card, page), (size, card)
            assert card[2] > 150 and card[3] > 60, (size, card)
        for i, a in enumerate(cards):
            for b in cards[i + 1:]:
                assert apart(a, b), (size, a, b)
        assert inside(l['play'], page), size
        assert all(apart(l['play'], card) for card in cards), size


def test_the_offer_fits_every_size():
    for (width, height), o in zip(SIZES, layouts(2)):
        size = f'{width}x{height}'
        assert inside(o['box'], [0, 0, width, height]), size
        for tile in o['tiles']:
            assert inside(tile, o['box']), (size, tile)
        tiles = o['tiles']
        for i, a in enumerate(tiles):
            for b in tiles[i + 1:]:
                assert apart(a, b), (size, a, b)
        for name in ('go', 'later', 'never'):
            assert inside(o[name], o['box']), (size, name)
            assert all(o[name][1] > tile[1] + tile[3] for tile in tiles), (size, name)
        assert apart(o['go'], o['later']) and apart(o['later'], o['never']), size
        assert o['noteY'] > o['go'][1] + o['go'][3], size
        assert o['textLines'] >= 2, size
