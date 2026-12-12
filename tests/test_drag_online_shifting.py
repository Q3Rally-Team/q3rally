'''Verify dedicated Drag Race shifts have a separate, bounded command rate.'''
from pathlib import Path
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]


def test_dedicated_drag_shifts_do_not_share_the_general_command_cooldown():
    source = (ROOT / 'engine/code/server/sv_client.c').read_text()
    start = source.index('static qboolean SV_AllowClientGameCommand(')
    end = source.index('\n/*\n===============\nSV_ClientCommand', start)
    assert 'SV_ExecuteClientCommand( cl, s, SV_AllowClientGameCommand( cl, s ) );' in source

    harness = r'''
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

typedef enum { qfalse, qtrue } qboolean;
enum { CS_PRIMED, CS_ACTIVE, GT_DRAG = 9 };
typedef struct { int integer; } cvar_t;
typedef struct { int state, nextReliableTime, nextDragGearTime; } client_t;
static cvar_t clientRunning, floodProtect = { 1 }, gameType = { GT_DRAG };
static cvar_t *com_cl_running = &clientRunning, *sv_floodProtect = &floodProtect, *sv_gametype = &gameType;
static struct { int time; } svs;
static char token[128];

static void Cmd_TokenizeString(const char *text) {
    sscanf(text, "%127s", token);
}

static const char *Cmd_Argv(int index) {
    assert(index == 0);
    return token;
}

static int Q_stricmp(const char *a, const char *b) {
    while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        ++a;
        ++b;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}
''' + source[start:end] + r'''
int main(void) {
    client_t client = { .state = CS_ACTIVE };
    client_t other = { .state = CS_ACTIVE };
    svs.time = 1000;
    assert(SV_AllowClientGameCommand(&client, "say hello"));
    assert(SV_AllowClientGameCommand(&client, "gearUp 986"));
    assert(!SV_AllowClientGameCommand(&client, "gearDown 990"));
    assert(SV_AllowClientGameCommand(&other, "gearUp 990"));

    svs.time = 1049;
    assert(!SV_AllowClientGameCommand(&client, "gearUp 1049"));
    svs.time = 1050;
    assert(SV_AllowClientGameCommand(&client, "GeArDoWn 1041"));
    assert(!SV_AllowClientGameCommand(&client, "say still limited"));

    svs.time = 1700;
    assert(SV_AllowClientGameCommand(&client, "gearUp 1690"));
    assert(!SV_AllowClientGameCommand(&client, "gearUppercut 1691"));
    assert(client.nextReliableTime == 2700);

    svs.time = 2700;
    assert(SV_AllowClientGameCommand(&client, "say ready"));
    assert(SV_AllowClientGameCommand(&client, "gearUp 2690"));
    assert(client.nextReliableTime == 3700);

    gameType.integer = 0;
    svs.time = 2800;
    assert(!SV_AllowClientGameCommand(&client, "gearUp"));
    clientRunning.integer = 1;
    assert(SV_AllowClientGameCommand(&client, "gearUp"));

    clientRunning.integer = 0;
    client.state = CS_PRIMED;
    assert(SV_AllowClientGameCommand(&client, "gearUp"));
    client.state = CS_ACTIVE;
    floodProtect.integer = 0;
    assert(SV_AllowClientGameCommand(&client, "gearUp"));
    return 0;
}
'''
    compiler = shutil.which('gcc') or 'C:/msys64/mingw64/bin/gcc.exe'
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)
        c_file = path / 'drag_online_shifting.c'
        binary = path / 'drag_online_shifting.exe'
        c_file.write_text(harness)
        subprocess.run([compiler, '-std=c99', '-Wall', '-Wextra', str(c_file), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True, timeout=5)
