"""Match replays (client/cl_replays.c): every match recorded, the last few kept."""
import os
import subprocess

import pytest

ROOT = os.path.join(os.path.dirname(__file__), '..')


def read(*parts):
    return open(os.path.join(ROOT, *parts), encoding='latin-1').read()


def function(src, head):
    i = src.index(head)
    return src[i:src.index('\n}\n', i) + 3]


@pytest.fixture(scope='module')
def names(tmp_path_factory):
    """CL_Replays_KeptPath and CL_Replays_InfoPath compiled on their own."""
    src = read('engine', 'code', 'client', 'cl_replays.c')
    prog = '\n'.join([
        '#include <stdio.h>', '#include <string.h>', '#include <strings.h>', '#include <stdarg.h>',
        'typedef int qboolean;', '#define qtrue 1', '#define qfalse 0', '#define MAX_OSPATH 256',
        '#define REPLAY_PREFIX "replay_"',
        'static char *COM_SkipPath( char *p ) { char *s = strrchr( p, \'/\' ); return s ? s + 1 : p; }',
        'static int Q_stricmpn( const char *a, const char *b, int n ) { return strncasecmp( a, b, n ); }',
        'static void Com_sprintf( char *o, int n, const char *f, ... ) { va_list v; va_start( v, f ); vsnprintf( o, n, f, v ); va_end( v ); }',
        'static void COM_StripExtension( const char *in, char *out, int n ) { const char *d = strrchr( in, \'.\' );'
        ' snprintf( out, n, "%.*s", d ? (int)( d - in ) : (int)strlen( in ), in ); }',
        'static void Q_strcat( char *d, int n, const char *s ) { strncat( d, s, n - strlen( d ) - 1 ); }',
        function(src, 'static void CL_Replays_InfoPath( const char *demo, char *out, int size ) {'),
        function(src, 'static qboolean CL_Replays_KeptPath( const char *demo, char *out, int size ) {'),
        r'''
int main( int argc, char **argv ) {
	char out[MAX_OSPATH];
	if ( argv[1][0] == 'i' ) { CL_Replays_InfoPath( argv[2], out, sizeof( out ) ); puts( out ); return 0; }
	puts( CL_Replays_KeptPath( argv[2], out, sizeof( out ) ) ? out : "-" );
	return 0;
}
'''])
    d = tmp_path_factory.mktemp('replays')
    (d / 'n.c').write_text(prog)
    subprocess.run(['gcc', '-Wall', '-Werror', '-o', str(d / 'n'), str(d / 'n.c')], check=True)
    return lambda mode, path: subprocess.run([str(d / 'n'), mode, path], capture_output=True, text=True).stdout.strip()


def test_names(names):
    assert names('k', 'demos/replay_20261227_184012_q3r_floodlight.dm_71') == 'demos/20261227_184012_q3r_floodlight.dm_71'
    assert names('k', 'demos/demo0001.dm_71') == '-'          # the player's own: not touched
    assert names('i', 'demos/replay_20261227_184012_q3r_floodlight.dm_71') == 'demos/replay_20261227_184012_q3r_floodlight.txt'


def test_client_hooks():
    main = read('engine', 'code', 'client', 'cl_main.c')
    assert 'CL_Replays_Frame();' in main and 'CL_Replays_Init();' in main
    assert 'if ( !CL_Replays_Stopped() )' in main               # every stop finishes a replay
    assert 'if ( CL_Replays_Recording() )\n\t\tCL_StopRecord_f();\n\tCL_RecordDemo(' in main   # record ends it
    assert 'CL_Replays_NewMap();' in read('engine', 'code', 'client', 'cl_parse.c')
    assert 'CL_Replays_Recording()' in read('engine', 'code', 'client', 'cl_scrn.c')      # no REC label
    src = read('engine', 'code', 'client', 'cl_replays.c')
    assert 'Cvar_Get( "cl_matchReplays", "5", CVAR_ARCHIVE )' in src
    assert 'Cmd_AddCommand( "savereplay"' in src and 'Cmd_AddCommand( "demokeep"' in src
    assert '$(B)/client/cl_replays.o' in read('engine', 'Makefile')
    # the label goes along when a stopped recording is renamed
    assert 'if (FS_FileExists(fromInfo) && !FS_FileExists(toInfo)) FS_Rename(fromInfo, toInfo);' in main


def test_end_screen_key():
    keys = read('engine', 'code', 'client', 'cl_keys.c')
    assert 'VM_Call( cgvm, CG_KEY_EVENT, key, qtrue, qtrue )' in keys    # cgame may take any key first
    assert '( CG_TrunkKeyEvent( arg0 ) || CG_Replay_KeyEvent( arg0 ) )' in read('engine', 'code', 'cgame', 'cg_main.c')
    hud = read('engine', 'code', 'cgame', 'cg_hud_modern.c')
    assert '"SAVE REPLAY"' in hud and '"REPLAY SAVED"' in hud
    assert 'CG_Replay_NoteResult( e->title, e->pos, e->of );' in hud
    assert '#define MH_END_KEYS			4' in read('engine', 'code', 'cgame', 'cg_hud_modernlayout.h')


def test_archive():
    ui = read('engine', 'code', 'q3_ui', 'ui_demo2.c')
    assert 'demokeep' in ui and 'Demos_SortList();' in ui
    layout = read('engine', 'code', 'q3_ui', 'ui_rally_demoslayout.c')
    assert 'if ( l->keepShown ) {' in layout     # off: the archive lays out as before
