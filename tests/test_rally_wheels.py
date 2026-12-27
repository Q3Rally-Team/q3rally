import pathlib
import shutil
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
HEADER = ROOT / "engine/code/qcommon/rally_wheels.h"


def rim_string_code():
    """The rim string code of rally_wheels.h (parse, compose, factory sizes),
    without the parts that need the renderer."""
    source = HEADER.read_text()
    defines = source[source.index("#define RALLY_TYRE_MODEL"):source.index("/* the models and shaders of one player's wheels */")]
    code = source[source.index("static const char *const rallyOldRims"):source.index("/* splits a rim string into the design name")]
    return defines, code


def run(main):
    defines, code = rim_string_code()
    harness = r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
typedef int qboolean;
#define qtrue 1
#define qfalse 0
#define MAX_QPATH 64
#define Q_stricmp strcasecmp
#define Q_stricmpn strncasecmp
#define Com_sprintf snprintf
static void Q_strncpyz( char *d, const char *s, int n ) { strncpy( d, s, n - 1 ); d[n - 1] = 0; }
""" + defines + code + "int main(void) {\n" + main + "\nreturn 0;\n}\n"
    compiler = shutil.which("gcc") or "C:/msys64/mingw64/bin/gcc.exe"
    with tempfile.TemporaryDirectory(dir=ROOT / "tests") as directory:
        source_path = pathlib.Path(directory) / "wheels.c"
        binary = pathlib.Path(directory) / "wheels.exe"
        source_path.write_text(harness)
        subprocess.run([compiler, str(source_path), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True, timeout=5)


def test_wheel_size_round_trips_and_old_strings_stay_factory_sized():
    run(r"""
    rallyRim_t r, back;
    char s[MAX_QPATH];
    /* old strings: no size, the car's own */
    Rally_ParseRimEx( "f421:1c1d20:-:-:bg", &r );
    assert( r.size == 0 && r.finish == RALLY_FINISH_BRUSHED && r.tyre == RALLY_TYRE_GRAVEL );
    Rally_ParseRimEx( "star5", &r );
    assert( r.size == 0 );
    /* a size needs the tyre letter in front, even a road tyre's */
    Rally_ParseRimEx( "star5", &r );
    r.size = 20;
    Rally_ComposeRimEx( &r, s, sizeof( s ) );
    assert( !strcmp( s, "star5:c0c2c6:-:-:gr20" ) );
    Rally_ParseRimEx( s, &back );
    assert( Rally_SameRimEx( &r, &back ) && back.size == 20 && back.tyre == RALLY_TYRE_ROAD );
    /* sizes outside 17..20 are ignored */
    Rally_ParseRimEx( "star5:c0c2c6:-:-:gr21", &r );
    assert( r.size == 0 );
    Rally_ParseRimEx( "star5:c0c2c6:-:-:gr16", &r );
    assert( r.size == 0 );
    /* another design keeps the size */
    Rally_RimWithDesign( "f421:1c1d20:-:-:cs17", "megadish", s, sizeof( s ) );
    assert( !strcmp( s, "megadish:1c1d20:-:-:cs17" ) );
    /* factory sizes: by model name, with or without the skin */
    assert( Rally_FactoryRimSize( "gremlin" ) == 17 );
    assert( Rally_FactoryRimSize( "gtr/red" ) == 20 );
    assert( Rally_FactoryRimSize( "skyline" ) == RALLY_RIM_SIZE_BASE );
    assert( Rally_FactoryRimSize( NULL ) == RALLY_RIM_SIZE_BASE );
    assert( Rally_FactoryRimSize( "gt" ) == RALLY_RIM_SIZE_BASE );
""")


def test_tyre_models_exist_for_every_size():
    rims = ROOT / "baseq3r/models/rims"
    for kind in ("tyre", "tyre_gravel", "tyre_slick", "tyre_white"):
        for size in (17, 18, 19, 20):
            name = kind if size == 18 else f"{kind}{size}"
            for lod in ("", "_1", "_2"):
                assert (rims / f"{name}{lod}.md3").is_file(), f"{name}{lod}.md3"
