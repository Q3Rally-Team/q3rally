"""The tutorial's card has to look like its design.

tests/fixtures/hud_tutorial_layout.json and hud_tutorial_done_layout.json hold
what Chrome reports for the boards TutorialStates and TutorialDone of the HUD
design (tools/ui_webstyle/hud_design/gen.py tut_card, tut_complete,
tut_summary; measure_hud_design.py).
"""
import json
import pathlib
import tempfile

from test_native_gfxloading import ROOT, compile_harness, run, close

MID = '\xb7'
# the board's cards, in the harness's terms (gen.py writes the same): position, then the fields
CARDS = {
    'drive': ('/div:1/div:0', '40 40 520 0',
              f'Tutorial {MID} 1 / 8|1|8|Drive|[W] accelerates, [S] brakes and reverses, [A] [D] steer. '
              'Drive through the three gates.|||0||||||'),
    'weapons': ('/div:2/div:0', '40 300 520 0',
                f'Tutorial {MID} 6 / 8|6|8|Weapons|Pick up the machine gun and fire with [CTRL] at the barrels on the wagons.'
                '|Barrels|2|3||||||'),
    'nitro': ('/div:3/div:0', '600 40 520 0',
              f'Try again {MID} 4 / 8|4|8|Nitro|Too slow: 112 km/h at the signal. Hold [SHIFT] for nitro, you need 140.'
              '|||0|Back to the start of the straight||||'),
    'complete': ('/div:4', '600 330 600 1',
                 f'Tutorial {MID} 8 / 8|0|0|Tutorial complete|You know the basics: driving, nitro, weapons, checkpoints. '
                 'Pick a mode and a track in the main menu, or drive the tutorial again any time.|||0||Your time|5:12.40|'
                 f'Fire {MID} main menu|Esc {MID} stay'),
}


# the station done, on its own board, in the middle as in the game
DONE = ('/div:2', '0 0 0 1', f'Done {MID} 2 / 8|0|0|Brake|[S] brakes; once the car stands, it reverses.^'
        f'Brake before the corner, not in it.|||0||Next||Fire {MID} continue||1|Handbrake at the water tower')


# a driving school lesson done (gen.py school_result): the card at 680 x, 200 down, the medal before the title
RESULT = ('/div:3', '460 200 680 1', f'Lesson 2 / 8 {MID} Braking|0|0|Silver|Your time: 0:41.72, a new best. '
          f'Gold: 0:38.0, silver: 0:44.0.|||0||Next||Fire {MID} next lesson|Enter {MID} again|0|'
          f'Corners and the racing line|72')


def layouts():
    lines = []
    for name in CARDS:
        _, where, fields = CARDS[name]
        lines += [f'hudtut 1600 {where}', fields]
    lines += [f'hudtut 1600 {DONE[1]}', DONE[2]]
    lines += [f'hudtut 1600 {RESULT[1]}', RESULT[2]]
    with tempfile.TemporaryDirectory(dir=ROOT / 'tests') as directory:
        exe = compile_harness(pathlib.Path(directory))
        return dict(zip(list(CARDS) + ['done', 'result'], [json.loads(line) for line in run(exe, lines)]))


def test_tutorial_cards_match_the_design():
    els = json.loads((ROOT / 'tests/fixtures/hud_tutorial_layout.json').read_text())['els']
    mine = layouts()
    problems = []

    def check(card, what, value, path, fields=(0, 1, 2, 3)):
        reference = els[path]
        if not close([value[i] for i in fields], [reference[i] for i in fields]):
            problems.append((card, what, value, reference))

    for card, (root, _, _) in CARDS.items():
        m = mine[card]
        check(card, 'box', m['box'], root)
        if card == 'complete':
            check(card, 'label', m['label'], root + '/div:0', (0, 1, 3))
            check(card, 'title', m['title'], root + '/div:1', (0, 1, 3))
            check(card, 'body', m['body'], root + '/div:2')
            check(card, 'sep', m['sep'], root + '/div:3')
            check(card, 'time label', m['timeLabel'], root + '/div:4/div:0/div:0')
            check(card, 'time', m['time'], root + '/div:4/div:0/div:1')
            check(card, 'hint1', m['hint1'], root + '/div:4/div:1/div:0')
            check(card, 'hint2', m['hint2'], root + '/div:4/div:1/div:1')
            continue
        check(card, 'label', m['label'], root + '/div:0/div:0')
        for i, step in enumerate(m['steps']):
            check(card, f'step {i}', step, root + f'/div:0/div:1/div:{i}')
        check(card, 'title', m['title'], root + '/div:1', (0, 1, 3))
        check(card, 'body', m['body'], root + '/div:2')
        for i, key in enumerate(m['keys']):
            check(card, f'key {i}', key, root + f'/div:2/span:{i}')
        assert len(m['keys']) == sum(1 for k in els if k.startswith(root + '/div:2/span:') and k.count('/') == root.count('/') + 2)
        if card == 'weapons':
            check(card, 'count what', m['countWhat'], root + '/div:3/div:0')
            check(card, 'count', m['count'], root + '/div:3/div:1')
            for i, seg in enumerate(m['segs']):
                check(card, f'seg {i}', seg, root + f'/div:4/div:{i}')
        if card == 'nitro':
            check(card, 'status', m['status'], root + '/div:3', (0, 1, 3))
    assert not problems, '\n'.join(map(str, problems))


def test_station_done_card_matches_the_design():
    els = json.loads((ROOT / 'tests/fixtures/hud_tutorial_done_layout.json').read_text())['els']
    m = layouts()['done']
    root = DONE[0]
    problems = []

    def check(what, value, path, fields=(0, 1, 2, 3)):
        if not close([value[i] for i in fields], [els[path][i] for i in fields]):
            problems.append((what, value, els[path]))

    check('box', m['box'], root)
    check('label', m['label'], root + '/div:0', (0, 1, 3))
    check('title', m['title'], root + '/div:1', (0, 1, 3))
    check('body', m['body'], root + '/div:2')
    for i, tick in enumerate(m['ticks']):
        check(f'tick {i}', tick, root + f'/div:2/div:{i}/svg:0')
    check('key', m['keys'][0], root + '/div:2/div:0/div:1/span:0')
    check('sep', m['sep'], root + '/div:3')
    check('next label', m['timeLabel'], root + '/div:4/div:0/div:0')
    check('next', m['time'], root + '/div:4/div:0/div:1')
    check('hint', m['hint1'], root + '/div:4/div:1')
    assert len(m['ticks']) == 2
    assert not problems, '\n'.join(map(str, problems))


def test_lesson_result_card_matches_the_design():
    els = json.loads((ROOT / 'tests/fixtures/hud_school_result_layout.json').read_text())['els']
    m = layouts()['result']
    root = RESULT[0]
    problems = []

    def check(what, value, path, fields=(0, 1, 2, 3)):
        if not close([value[i] for i in fields], [els[path][i] for i in fields]):
            problems.append((what, value, els[path]))

    check('box', m['box'], root, (0, 1, 2))
    check('label', m['label'], root + '/div:0', (0, 1, 3))
    check('medal', m['icon'], root + '/div:1/svg:0')
    check('title', m['title'], root + '/div:1/div:1', (0, 1, 3))
    check('body', m['body'], root + '/div:2')
    check('sep', m['sep'], root + '/div:3')
    check('next label', m['timeLabel'], root + '/div:4/div:0/div:0')
    check('next', m['time'], root + '/div:4/div:0/div:1', (0, 1, 3))
    check('fire', m['hint1'], root + '/div:4/div:1/div:0')
    check('enter', m['hint2'], root + '/div:4/div:1/div:1')
    assert not problems, '\n'.join(map(str, problems))
