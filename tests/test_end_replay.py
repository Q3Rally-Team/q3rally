"""End-screen replay (g_replay.c, cg_replay.c): its events, flags and hooks."""
import os
import re
import subprocess

import pytest

ROOT = os.path.join(os.path.dirname(__file__), '..')


def read(*parts):
    return open(os.path.join(ROOT, *parts), encoding='latin-1').read()


NAMES = ['EV_GIB_PLAYER', 'EV_EXPLOSION', 'EV_MISSILE_HIT', 'EV_PAIN', 'EV_FIRE_WEAPON', 'EV_BREAK_GLASS',
         'EV_OBITUARY', 'EV_SCOREPLUM', 'EV_GLOBAL_SOUND', 'EV_GLOBAL_ANNOUNCER_SOUND',
         'EV_ITEM_PICKUP', 'EV_TAUNT', 'EV_POWERUP_QUAD', 'EV_NONE']


def function(src, head):
    i = src.index(head)
    return src[i:src.index('\n}\n', i) + 3]


@pytest.fixture(scope='module')
def events(tmp_path_factory):
    """G_Replay_Event and BG_ReplayEvent compiled on their own."""
    pub = read('engine', 'code', 'game', 'bg_public.h')
    start = pub.index('EV_NONE')
    enum = pub[pub.rindex('typedef enum', 0, start):pub.index('} entity_event_t;', start)] + '} entity_event_t;'
    prog = '\n'.join([
        '#include <stdio.h>',
        '#include <stdlib.h>',
        'typedef int qboolean;',
        '#define qtrue 1',
        '#define qfalse 0',
        '#define EV_EVENT_BIT1 0x00000100',
        '#define EV_EVENT_BIT2 0x00000200',
        '#define EV_EVENT_BITS (EV_EVENT_BIT1|EV_EVENT_BIT2)',
        enum,
        'typedef struct { int lastEvent, event, sequence; } replayCopy_t;',
        function(read('engine', 'code', 'game', 'bg_misc.c'), 'qboolean BG_ReplayEvent( int event ) {'),
        'qboolean BG_ReplayEvent( int event );',
        function(read('engine', 'code', 'game', 'g_replay.c'),
                 'static int G_Replay_Event( replayCopy_t *c, int event, qboolean first ) {'),
        r'''
int main( int argc, char **argv ) {
	replayCopy_t c = { 0, 0, 0 };
	int i;
	if ( argc > 1 && argv[1][0] == 'n' ) {
''' + ''.join('\t\tprintf( "%%d\\n", %s );\n' % n for n in NAMES) + r'''		return 0;
	}
	if ( argc > 1 && argv[1][0] == 'w' ) {
		for ( i = 2; i < argc; i++ ) printf( "%d\n", BG_ReplayEvent( atoi( argv[i] ) ) );
		return 0;
	}
	/* pairs: event value, first */
	for ( i = 1; i + 1 < argc; i += 2 )
		printf( "%d\n", G_Replay_Event( &c, atoi( argv[i] ), atoi( argv[i + 1] ) ) );
	return 0;
}
''',
    ])
    d = tmp_path_factory.mktemp('replay')
    (d / 'r.c').write_text(prog)
    subprocess.run(['gcc', '-Wall', '-Werror', '-Wno-unused-function', '-o', str(d / 'r'), str(d / 'r.c')], check=True)
    number = dict(zip(NAMES, [int(v) for v in subprocess.run(
        [str(d / 'r'), 'n'], capture_output=True, text=True).stdout.split()]))

    def run(*args):
        out = subprocess.run([str(d / 'r')] + [str(a) for a in args], capture_output=True, text=True).stdout
        return [int(v) for v in out.split()]
    return run, number


def test_whitelist(events):
    run, ev = events
    seen = ['EV_GIB_PLAYER', 'EV_EXPLOSION', 'EV_MISSILE_HIT', 'EV_PAIN', 'EV_FIRE_WEAPON', 'EV_BREAK_GLASS']
    hidden = ['EV_OBITUARY', 'EV_SCOREPLUM', 'EV_GLOBAL_SOUND', 'EV_GLOBAL_ANNOUNCER_SOUND',
              'EV_ITEM_PICKUP', 'EV_TAUNT', 'EV_POWERUP_QUAD', 'EV_NONE']
    assert run('w', *[ev[n] for n in seen]) == [1] * len(seen)
    assert run('w', *[ev[n] for n in hidden]) == [0] * len(hidden)


def test_events_once_a_run(events):
    run, ev = events
    gib, pain, obit = ev['EV_GIB_PLAYER'], ev['EV_PAIN'], ev['EV_OBITUARY']
    out = run(
        gib | 0x100, 1,      # an event from before the window: not again
        gib | 0x100, 0,      # unchanged: nothing new
        pain | 0x200, 0,     # a new one: fires, with the copy's own sequence
        pain | 0x200, 0,     # held
        obit | 0x300, 0,     # not on the track: the last one stays
        gib | 0x100, 1,      # the next run starts clean
        pain | 0x200, 0)     # the same value as last run: fires again, new bits
    assert out[0] == 0 and out[1] == 0
    assert out[2] & ~0x300 == pain and out[3] == out[2]
    assert out[4] == out[2]
    assert out[5] == 0
    assert out[6] & ~0x300 == pain and out[6] != out[2]


def test_flag_and_configstring():
    shared = read('engine', 'code', 'qcommon', 'q_shared.h')
    flags = {n: int(v, 16) for n, v in re.findall(r'#define\s+(EF_[A-Z_]+)\s+0x([0-9A-Fa-f]+)', shared)}
    assert flags['EF_REPLAY'] < 1 << 19, 'eFlags go out in 19 bits (msg.c)'
    others = [v for n, v in flags.items() if n != 'EF_REPLAY']
    assert not any(v & flags['EF_REPLAY'] for v in others)
    assert '{ NETF(eFlags), 19 }' in read('engine', 'code', 'qcommon', 'msg.c')
    pub = read('engine', 'code', 'game', 'bg_public.h')
    assert '#define CS_REPLAY                               (CS_WEATHERGRID+4)' in pub
    assert '#define CS_MAX                                  (CS_WEATHERGRID+5)' in pub


def test_hooks():
    main = read('engine', 'code', 'game', 'g_main.c')
    assert 'if ( !ent->inuse || ent->replayCopy ) {' in main      # copies run no game code
    assert main.index('G_Replay_Begin();') < main.index('level.intermissiontime = level.time;')
    assert main.index('G_Replay_Frame();') < main.index('CheckExitRules();\n\n\t// update to team status')
    assert 'G_Replay_Init();' in main and '"g_endReplay", "1"' in main
    assert 'if ( check->replayCopy ) {' in read('engine', 'code', 'game', 'g_mover.c')
    event = read('engine', 'code', 'cgame', 'cg_event.c')
    assert '( es->eFlags & EF_REPLAY ) && !BG_ReplayEvent( event )' in event
    make = read('engine', 'Makefile')
    assert '$(B)/$(BASEGAME)/game/g_replay.o' in make and '$(B)/$(BASEGAME)/cgame/cg_replay.o' in make


def test_copy_state():
    src = read('engine', 'code', 'game', 'g_replay.c')
    play = function(src, 'static void G_Replay_Play( void ) {')
    assert 'out.eFlags |= EF_REPLAY;' in play
    assert 'out.solid = 0;' in play              # cgame's camera traces see through them
    assert 'SVF_BROADCAST' in play               # wherever the intermission camera stands
    # trajectories on the clock move to the time they are shown
    assert 'out.pos.trTime += shift;' in play and 'out.apos.trTime += shift;' in play
