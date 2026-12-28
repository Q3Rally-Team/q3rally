"""The main menu's countdown to Q3Rally v1.0 on its 25th birthday (2 March 2027).

ui_rally_countdown.c is pure date arithmetic; it is compiled here on its own.
"""
import os
import subprocess
import tempfile

ROOT = os.path.join(os.path.dirname(__file__), '..')
UI = os.path.join(ROOT, 'engine', 'code', 'q3_ui')

HARNESS = r'''
#include <stdio.h>
#include "ui_rally_countdown.h"
int main(void) {
    int y, mo, d, h, mi, s, left;
    while (scanf("%d %d %d %d %d %d", &y, &mo, &d, &h, &mi, &s) == 6) {
        countdownState_t state = UI_Countdown(y, mo, d, h, mi, s, &left);
        printf("%d %d\n", (int)state, left);
    }
    return 0;
}
'''

CASES = [
    # (date and time) -> (state, seconds left); 0 none, 1 running, 2 birthday
    ((2026, 12, 28, 9, 13, 47), (1, 63 * 86400 + 14 * 3600 + 46 * 60 + 13)),
    ((2027, 3, 1, 23, 59, 59), (1, 1)),
    ((2027, 2, 28, 0, 0, 0), (1, 2 * 86400)),
    ((2027, 1, 1, 0, 0, 0), (1, (31 + 28 + 1) * 86400)),
    ((2027, 3, 2, 0, 0, 0), (2, 0)),
    ((2027, 3, 31, 23, 59, 59), (2, 0)),      # the 29th day after
    ((2027, 4, 1, 0, 0, 0), (0, 0)),          # after the party
    ((2026, 3, 2, 12, 0, 0), (1, 365 * 86400 - 12 * 3600)),
    ((2025, 12, 31, 0, 0, 0), (0, 0)),        # a wrong clock: more than a year ahead
    ((2031, 6, 1, 0, 0, 0), (0, 0)),
    ((1970, 1, 1, 0, 0, 0), (0, 0)),
    ((2026, 13, 1, 0, 0, 0), (0, 0)),
]


def test_countdown_arithmetic():
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, 'harness.c')
        exe = os.path.join(tmp, 'harness')
        open(src, 'w').write(HARNESS)
        subprocess.run(['gcc', '-std=c89', '-Wall', '-Werror', '-I', UI, src,
                        os.path.join(UI, 'ui_rally_countdown.c'), '-o', exe], check=True)
        out = subprocess.run([exe], input=''.join('%d %d %d %d %d %d\n' % c for c, _ in CASES),
                             capture_output=True, text=True, check=True).stdout.split('\n')
    for (when, expected), line in zip(CASES, out):
        state, left = map(int, line.split())
        assert (state, left) == expected, when


def test_main_menu_draws_it():
    menu = open(os.path.join(UI, 'ui_menu.c'), encoding='latin-1').read()
    assert '#include "ui_rally_countdown.h"' in menu
    draw = menu[menu.index('static void Main_MenuDraw( void ) {'):]
    assert 'MainMenu_DrawCountdown( &l->page, now );' in draw
    countdown = menu[menu.index('static void MainMenu_DrawCountdown('):]
    countdown = countdown[:countdown.index('\n}\n')]
    for part in ('ui_countdown', 'UI_Countdown(', 'page->statusY != page->pad', '"Q3RALLY V1.0 / COUNTDOWN"',
                 '"HAPPY"', '" BIRTHDAY."', '25 YEARS OF Q3RALLY'):
        assert part in countdown, part
    main = open(os.path.join(UI, 'ui_main.c'), encoding='latin-1').read()
    assert '{ &ui_countdown, "ui_countdown", "1", CVAR_ARCHIVE },' in main
    makefile = open(os.path.join(ROOT, 'engine', 'Makefile'), encoding='latin-1').read()
    assert '$(B)/$(BASEGAME)/ui/ui_rally_countdown.o' in makefile
    header = open(os.path.join(UI, 'ui_rally_countdown.h'), encoding='latin-1').read()
    for line in ('#define Q3R_BIRTHDAY_YEAR\t\t2027', '#define Q3R_BIRTHDAY_MONTH\t\t3', '#define Q3R_BIRTHDAY_DAY\t\t2'):
        assert line in header


def test_showroom_birthday_decoration():
    menu = open(os.path.join(UI, 'ui_menu.c'), encoding='latin-1').read()
    pick = menu[menu.index('static showroomHoliday_t MainMenu_ShowroomHoliday('):]
    pick = pick[:pick.index('\n}\n')]
    assert '"birthday" ) ) return SHOWROOM_ANNIVERSARY;' in pick
    # the other holidays come first, then the countdown's own dates
    assert pick.index('return SHOWROOM_EASTER;\n        }') < pick.index('UI_Countdown(')
    assert 'trap_Cvar_VariableValue( "ui_countdown" )' in pick
    # not during the countdown: only from the day itself
    assert ') == COUNTDOWN_BIRTHDAY )' in pick and '!= COUNTDOWN_NONE' not in pick
    players = open(os.path.join(UI, 'ui_players.c'), encoding='latin-1').read()
    assert 'case SHOWROOM_ANNIVERSARY:' in players
    models = os.path.join(ROOT, 'baseq3r', 'models', 'showroom')
    for name in ('birthday_25', 'birthday_gifts', 'birthday_cake', 'birthday_balloons'):
        assert '"models/showroom/%s.md3"' % name in players, name
        assert os.path.getsize(os.path.join(models, name + '.md3')) > 1000, name
    assert os.path.exists(os.path.join(models, 'confetti.png'))
    shaders = open(os.path.join(ROOT, 'baseq3r', 'scripts', 'q3r_showroom_holidays.shader')).read()
    assert 'models/showroom/confetti\n{' in shaders
