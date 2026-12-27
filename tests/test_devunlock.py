"""The developer unlock (engine/code/client/cl_devunlock.c, tools/devunlock.py)
and the profile rank locks of the Paintshop and the rims."""
import os
import re
import subprocess
import sys

import pytest

ROOT = os.path.join(os.path.dirname(__file__), '..')
SOURCE = os.path.join(ROOT, 'engine', 'code', 'client', 'cl_devunlock.c')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import devunlock  # noqa: E402

PRELUDE = r'''
#include <stdio.h>
#include <string.h>
typedef enum { qfalse, qtrue } qboolean;
static void Q_strncpyz( char *d, const char *s, int n ) { strncpy( d, s, n - 1 ); d[n - 1] = 0; }
'''
MAIN = r'''
int main( int argc, char **argv ) {
	static char text[4096];
	char name[64];
	size_t n = fread( text, 1, sizeof( text ) - 1, stdin );
	text[n] = 0;
	if ( CL_DevUnlockCheck( text, name, sizeof( name ) ) ) { printf( "ok %s\n", name ); return 0; }
	printf( "no\n" );
	return 1;
}
'''


@pytest.fixture(scope='module')
def checker(tmp_path_factory):
    from nacl.signing import SigningKey
    key = SigningKey.generate()
    src = open(SOURCE).read()
    body = src[src.index('#define DEVUNLOCK_FILE'):src.index('/* CL_Init: sets the read-only cvar')]
    public = ', '.join('0x%02x' % b for b in key.verify_key.encode())
    body = re.sub(r'devUnlockKey\[32\] = \{[^}]*\}', 'devUnlockKey[32] = { %s }' % public, body)
    d = tmp_path_factory.mktemp('devunlock')
    c = d / 'check.c'
    c.write_text(PRELUDE + body + MAIN)
    exe = d / 'check'
    subprocess.run(['gcc', '-O1', '-Wall', '-Werror', '-o', str(exe), str(c)], check=True)

    def run(text):
        r = subprocess.run([str(exe)], input=text.encode(), capture_output=True)
        return r.stdout.decode().strip()

    def sign(name):
        return key.sign(devunlock.MESSAGE + name.encode()).signature.hex()
    return run, sign


def test_valid_file(checker):
    run, sign = checker
    assert run('// Q3Rally developer unlock\nPer\n%s\n' % sign('Per')) == 'ok Per'
    # Windows line ends, blank lines, spaces round the lines
    assert run('\r\n  Per Test \r\n\r\n %s \r\n' % sign('Per Test')) == 'ok Per Test'


def test_forged_files(checker):
    run, sign = checker
    good = sign('Per')
    assert run('Someone\n%s\n' % good) == 'no'  # the signature is for another name
    bad = ('0' if good[0] != '0' else '1') + good[1:]
    assert run('Per\n%s\n' % bad) == 'no'
    assert run('Per\n%s\n' % good[:-2]) == 'no'
    assert run('Per\n%s\n' % ('zz' + good[2:])) == 'no'
    assert run('Per\n') == 'no'
    assert run('') == 'no'


def test_cvar_is_read_only():
    src = open(SOURCE).read()
    assert 'Cvar_Get( "cl_devUnlock", name, CVAR_ROM )' in src
    main = open(os.path.join(ROOT, 'engine', 'code', 'client', 'cl_main.c')).read()
    assert 'CL_DevUnlockInit();' in main
    # the UI opens every rank only for that cvar
    ui = open(os.path.join(ROOT, 'engine', 'code', 'q3_ui', 'ui_rally_profiles.c')).read()
    assert 'trap_Cvar_VariableStringBuffer( "cl_devUnlock"' in ui


def test_tool_reads_the_code_key():
    assert len(devunlock.code_public_key()) == 32


def test_locked_rims_exist():
    header = open(os.path.join(ROOT, 'engine', 'code', 'game', 'garage_unlocks.h')).read()
    labels = open(os.path.join(ROOT, 'engine', 'code', 'q3_ui', 'ui_rally_garage_labels.h')).read()
    rims = re.findall(r'ENTRY\( "(\w+)", (\d+) \)', header[header.index('GARAGE_RIM_UNLOCKS'):])
    assert rims
    for key, rank in rims:
        assert 'ENTRY( "%s",' % key in labels, key
        assert 1 <= int(rank) <= 14
