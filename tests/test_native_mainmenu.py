"""The native main menu has to look like the WebUI's screen 2.

tests/fixtures/webui_main_layout.json holds what Chrome reports for the
WebUI's main menu (tools/ui_webstyle/measure_webui_main.cjs: viewports from
800x600 to 3840x2160, with a profile, without one and with the quit dialog
open). The native layout and text measurement run here against it, through
the harness of the loading screen test.

The native menu has one button the WebUI does not: DRIVING SCHOOL after
Downloads. It is as high as the others, so everything after it moves down by
one button and its gap; the right column grows with it when the buttons are the
taller column (or moves down by as much when the page is one column).
"""
import json
import pathlib
import tempfile

from test_native_gfxloading import ROOT, compile_harness, run, close, font_of

FIXTURE = json.loads((ROOT / 'tests/fixtures/webui_main_layout.json').read_text())


def summary_of(data):
    return next(text for text in data['texts'] if text['family'] == 'Barlow' and text['size'] == 13.6)


SCHOOL = 7     # MAIN_NAV_SCHOOL: after Downloads, before the profile


def with_school_button(els):
    """The WebUI's measurements with the native DRIVING SCHOOL button added."""
    els = json.loads(json.dumps(els))
    buttons = els['buttons']
    delta = buttons[1][1] - buttons[0][1]
    school = [buttons[0][0], buttons[SCHOOL][1], buttons[0][2], buttons[0][3]]
    els['buttons'] = buttons[:SCHOOL] + [school] + [[b[0], b[1] + delta, b[2], b[3]] for b in buttons[SCHOOL:]]
    els['summary'] = [els['summary'][0], els['summary'][1] + delta] + els['summary'][2:]
    if els['right'][1] > els['nav'][1] + 1:
        # one column: the showroom sits under the buttons
        for name in ('right', 'car', 'garage', 'vehicle', 'statusText'):
            els[name][1] += delta
        els['delta'] = delta
    else:
        # one row as high as the taller column
        last = buttons[-1]
        row = max(els['right'][3], last[1] + last[3] - buttons[0][1] + delta)
        els['delta'] = row - els['right'][3]
        els['right'][3] = row
    return els


def test_native_main_menu_matches_the_webui_at_every_size():
    keys = sorted(FIXTURE)
    with tempfile.TemporaryDirectory(dir=ROOT / 'tests') as directory:
        exe = compile_harness(pathlib.Path(directory))
        commands = []
        for key in keys:
            width, height = key.split('_')[0].split('x')
            commands.append(f'main {width} {height} {summary_of(FIXTURE[key])["text"]}')
        output = [json.loads(line) for line in run(exe, commands)]
    assert len(keys) >= 9
    for key, mine in zip(keys, output):
        chrome = with_school_button(FIXTURE[key]['els'])
        problems = []

        def check(name, value, reference):
            if not close(value, reference):
                problems.append((name, value, reference))

        for index, button in enumerate(chrome['buttons']):
            check(f'button {index}', mine['buttons'][index], button)
        for name in ('right', 'car', 'garage'):
            check(name, mine[name], chrome[name])
        check('h1', [mine['h1']], [chrome['h1'][1]])
        check('status', mine['status'], chrome['status'][:2])
        check('vehicle', [mine['vehicle']], [chrome['vehicle'][1]])
        check('statusText', [mine['statusText']], [chrome['statusText'][1]])
        check('summary', mine['summary'], chrome['summary'][:2])
        check('page', [mine['page']], [FIXTURE[key]['height'] + chrome['delta']])
        if key.endswith('quit'):
            for name in ('dialog', 'accept', 'cancel'):
                check(name, mine[name], chrome[name])
            check('dialog text', mine['dialogText'],
                  [chrome['dialogLabel'][0], chrome['dialogLabel'][1], chrome['dialogTitle'][1], chrome['dialogText'][1]])
        lines = {(text['text'], text['family']): len(text['lines']) for text in FIXTURE[key]['texts']}
        assert mine['lines'][0] == len(summary_of(FIXTURE[key])['lines']), key
        assert mine['lines'][1] == lines[('Alpine', 'Barlow Condensed')], key
        if key.endswith('quit'):
            assert mine['lines'][2] == lines[('Exit game?', 'Barlow Condensed')], key
        assert not problems, (key, problems)


def test_main_menu_texts_measure_like_chrome():
    runs = {}
    for data in FIXTURE.values():
        for text in data['texts']:
            if len(text['lines']) == 1:
                runs[(font_of(text), text['size'], text['spacing'], text['uppercase'], text['text'])] = text['lines'][0][2]
    keys = sorted(runs)
    with tempfile.TemporaryDirectory(dir=ROOT / 'tests') as directory:
        exe = compile_harness(pathlib.Path(directory))
        widths = run(exe, [f'width {f} {s} {sp} {int(u)} {t}' for f, s, sp, u, t in keys])
    for key, width in zip(keys, widths):
        assert abs(float(width) - runs[key]) < 0.1, (key, width, runs[key])


def test_main_menu_labels_and_ranks():
    layout = (ROOT / 'engine/code/q3_ui/ui_rally_mainlayout.c').read_text()
    for label in ('Offline', 'Online', 'Garage', 'Config', 'Rivals', 'Demos', 'Downloads', 'Driving school', 'Driver profile', 'Quit',
                  'Q3RALLY / FINISH YOUR SESSION', 'Exit game?', 'Thanks for racing with us.',
                  'Show credits and exit', 'Keep racing'):
        assert f'"{label}"' in layout, label
    menu = (ROOT / 'engine/code/q3_ui/ui_menu.c').read_text()
    assert 'PROFILE_RANK_TABLE( MAIN_RANK_NAME )' in menu
