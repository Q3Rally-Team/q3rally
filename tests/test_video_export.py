"""Video export (client/cl_export.c), recording lengths, deleting, the archive's selection."""
import os
import re
import subprocess

import pytest

ROOT = os.path.join(os.path.dirname(__file__), '..')


def read(*parts):
    return open(os.path.join(ROOT, *parts), encoding='latin-1').read()


def function(src, head):
    i = src.index(head)
    return src[i:src.index('\n}\n', i) + 3]


@pytest.fixture(scope='module')
def quote(tmp_path_factory):
    """CL_Export_Arg (the shell's quoting) compiled on its own."""
    src = read('engine', 'code', 'client', 'cl_export.c')
    prog = '\n'.join([
        '#include <stdio.h>', '#include <string.h>', '#include <stdarg.h>',
        '#define MAX_OSPATH 256',
        'static void Com_sprintf( char *o, int n, const char *f, ... ) { va_list v; va_start( v, f ); vsnprintf( o, n, f, v ); va_end( v ); }',
        'static void Q_strcat( char *d, int n, const char *s ) { strncat( d, s, n - strlen( d ) - 1 ); }',
        function(src, 'static void CL_Export_Arg( char *line, int size, const char *arg ) {'),
        r'''
int main( int argc, char **argv ) {
	char line[4096] = "";
	int i;
	for ( i = 1; i < argc; i++ ) CL_Export_Arg( line, sizeof( line ), argv[i] );
	puts( line );
	return 0;
}
'''])
    d = tmp_path_factory.mktemp('export')
    (d / 'q.c').write_text(prog)
    subprocess.run(['gcc', '-Wall', '-Werror', '-Wno-unused-function', '-o', str(d / 'q'), str(d / 'q.c')], check=True)
    return lambda *args: subprocess.run([str(d / 'q')] + list(args), capture_output=True, text=True).stdout.strip()


def test_quoting_survives_the_shell(quote):
    tricky = ["/home/per/Q3 Rally/it's here", 'vflip,scale=trunc(iw/2)*2:trunc(ih/2)*2', '$(rm -rf x)']
    line = quote(*tricky)
    out = subprocess.run(['sh', '-c', 'printf "%s\\n" ' + line], capture_output=True, text=True).stdout
    assert out.splitlines() == tricky


def test_engine_hooks():
    scrn = read('engine', 'code', 'client', 'cl_scrn.c')
    # the frame is taken before the progress line is drawn: it stays out of the video
    assert scrn.index('CL_TakeVideoFrame();') < scrn.index('CL_Export_DrawOverlay();')
    main = read('engine', 'code', 'client', 'cl_main.c')
    assert 'if ( !CL_Export_Running() )\n\t\t\t\tCL_TakeVideoFrame( );' in main
    assert 'CL_Export_DemoCompleted();' in main and 'CL_Export_Init();' in main and 'CL_Export_Frame();' in main
    avi = read('engine', 'code', 'client', 'cl_avi.c')
    assert 'qboolean CL_OpenVideoSink(' in avi and 'CL_Export_SinkClosed( afd.numVideoFrames );' in avi
    for f in ('sys_unix.c', 'sys_win32.c'):
        sys = read('engine', 'code', 'sys', f)
        for fn in ('Sys_ProcessOpenWrite', 'Sys_ProcessWrite', 'Sys_ProcessClose', 'Sys_ProcessRun'):
            assert fn + '(' in sys, (f, fn)
    assert 'CREATE_NO_WINDOW' in read('engine', 'code', 'sys', 'sys_win32.c')   # no console window
    assert 'signal( SIGPIPE, SIG_IGN );' in read('engine', 'code', 'sys', 'sys_unix.c')
    exp = read('engine', 'code', 'client', 'cl_export.c')
    assert 'Cvar_Get( "cl_videoEncoder", "", CVAR_ARCHIVE | CVAR_PROTECTED )' in exp   # no server or VM sets it
    assert '"ffmpeg/" EXPORT_FFMPEG_EXE' in exp            # the bundled one, under tools/ in the install
    assert '$(B)/client/cl_export.o' in read('engine', 'Makefile')
    # GL2: the frame comes from the render FBO, resolved first with MSAA (a black video otherwise)
    tr = read('engine', 'code', 'renderergl2', 'tr_init.c')
    take = tr[tr.index('const void *RB_TakeVideoFrameCmd'):]
    assert take.index('FBO_FastBlit( tr.renderFbo, NULL, tr.msaaResolveFbo') < take.index('qglReadPixels(')
    assert 'GL_BindFramebuffer( GL_READ_FRAMEBUFFER, src->frameBuffer );' in take


def test_lengths_and_delete():
    rep = read('engine', 'code', 'client', 'cl_replays.c')
    assert 'Info_SetValueForKey( info, "length"' in rep
    assert 'CL_Replays_RecordStarted( name );' in read('engine', 'code', 'client', 'cl_main.c')
    assert 'Cmd_AddCommand( "demodelete", CL_Replays_Delete_f );' in rep
    ui = read('engine', 'code', 'q3_ui', 'ui_demo2.c')
    assert 'UI_ConfirmMenu( "DELETE RECORDING?", NULL, Demos_DeleteConfirmed );' in ui
    assert 'demoexport' in ui and '" / %s", Demos_Length(' in ui


def test_selection_outlives_the_ui():
    ui = read('engine', 'code', 'q3_ui', 'ui_demo2.c')
    init = function(ui, 'static void Demos_MenuInit( void ) {')
    assert 'trap_Cvar_VariableStringBuffer( "ui_demoSelected", chosen, sizeof( chosen ) );' in init
    assert init.index('Demos_SelectName( chosen );') > init.index('s_demos.list.curvalue = 0;')
    assert 'trap_Cvar_Set( "ui_demoSelected", s_demos.demolist[s_demos.list.curvalue] );' in ui


def test_bundled_ffmpeg_is_found_in_the_install_and_the_app_bundle():
    src = read('engine', 'code', 'client', 'cl_export.c')
    find = function(src, 'static qboolean CL_Export_FindEncoder( void ) {')
    # cl_videoEncoder first, then tools/ffmpeg beside baseq3r (fs_basepath, on
    # macOS also the app bundle: fs_apppath), then the PATH
    order = [find.index('cl_videoEncoder'), find.index('"fs_basepath"'), find.index('"fs_apppath"'), find.index('"ffmpeg"')]
    assert order == sorted(order)
    assert 'FS_BuildOSPath( root, "tools", "ffmpeg/" EXPORT_FFMPEG_EXE )' in src


def test_ffmpeg_build_script_has_what_the_export_uses():
    script = read('tools', 'ffmpeg', 'build_ffmpeg.sh')
    for commit in re.findall(r'^(?:FFMPEG|X264)_COMMIT=(\w+)$', script, re.M):
        assert re.fullmatch(r'[0-9a-f]{40}', commit)
    assert len(re.findall(r'^(?:FFMPEG|X264)_COMMIT=', script, re.M)) == 2
    # "-" reads from the pipe through the fd protocol in current FFmpeg
    assert '--enable-protocol=file,pipe,fd' in script
    for part in ('--enable-demuxer=rawvideo,wav,mov', '--enable-encoder=libx264,mpeg4,aac', '--enable-muxer=mp4',
                 'vflip,scale', '--enable-gpl --enable-libx264', '--disable-everything', '--disable-network'):
        assert part in script
    # what make_release.py requires from the build
    import make_release
    for name in make_release.FFMPEG_DOCUMENTS:
        assert name in script
    assert 'ffmpeg-source.tar.gz' in script


def test_release_workflow_packages_and_publishes_ffmpeg():
    workflow = read('.github', 'workflows', 'release-packages.yml')
    assert 'tools/ffmpeg/build_ffmpeg.sh ${{ matrix.target }} output/ffmpeg/tools-ffmpeg' in workflow
    assert '--ffmpeg ${{ matrix.target }}=output/ffmpeg/tools-ffmpeg' in workflow
    assert 'output/ffmpeg/ffmpeg-source.tar.gz' in workflow
    assert "hashFiles('tools/ffmpeg/build_ffmpeg.sh')" in workflow
