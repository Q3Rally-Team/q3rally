"""The benchmark (engine/code/client/cl_benchmark.c, ui_rally_benchmark.c).

The statistics run as C on made-up frame times; the rest checks the wiring:
the shipped recording, the demo stepping and the settings page.
"""
import re
import pathlib
import re
import shutil
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
CLIENT = ROOT / "engine/code/client/cl_benchmark.c"


def section(source, start, end):
    return source[source.index(start):source.index(end, source.index(start))]


def run_c(harness):
    with tempfile.TemporaryDirectory(dir=ROOT / "tests") as directory:
        c = pathlib.Path(directory) / "bench.c"
        exe = c.with_suffix(".exe")
        c.write_text(harness)
        subprocess.run([shutil.which("gcc") or "C:/msys64/mingw64/bin/gcc.exe", str(c), "-o", str(exe)], check=True)
        return subprocess.run([str(exe)], check=True, timeout=5, capture_output=True, text=True).stdout


def test_benchmark_statistics_average_and_lows():
    source = CLIENT.read_text()
    code = section(source, "typedef struct {\n\tint\t\tframes;", "qboolean CL_BenchmarkActive(")
    harness = r"""
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
""" + code + r"""
static int close_to(double a, double b) { return fabs(a - b) < 0.01; }
int main(void) {
    static int usec[2000];
    benchStats_t s;
    int i;
    /* 1980 frames of 10 ms, 20 of 40 ms: the slowest 1% are the 40 ms ones */
    for (i = 0; i < 2000; i++) usec[i] = i % 100 == 7 ? 40000 : 10000;
    CL_BenchmarkStats(usec, 2000, &s);
    assert(s.frames == 2000);
    assert(close_to(s.seconds, 20.6));
    assert(close_to(s.average, 2000 / 20.6));
    assert(close_to(s.low1, 25.0));
    assert(close_to(s.low01, 25.0));
    assert(close_to(s.worstMsec, 40.0));
    /* one hitch of 200 ms among 999 frames of 5 ms: it alone is the 0.1% low
       (one frame), and it is diluted in the 1% low (ten frames) */
    for (i = 0; i < 1000; i++) usec[i] = 5000;
    usec[500] = 200000;
    CL_BenchmarkStats(usec, 1000, &s);
    assert(close_to(s.low01, 5.0));
    assert(close_to(s.low1, 10 * 1000000.0 / 245000));
    assert(s.low1 > s.low01);
    /* fewer than 100 frames: the slowest single frame */
    for (i = 0; i < 10; i++) usec[i] = 1000 * (i + 1);
    CL_BenchmarkStats(usec, 10, &s);
    assert(close_to(s.low1, 100.0) && close_to(s.low01, 100.0));
    CL_BenchmarkStats(usec, 0, &s);
    assert(s.frames == 0 && s.average == 0.0);
    puts("ok");
    return 0;
}
"""
    assert run_c(harness).strip() == "ok"


def test_benchmark_steps_the_demo_at_60_hz_and_plain_timedemo_at_50_ms():
    source = CLIENT.read_text()
    assert "#define BENCH_STEP_NUM\t\t50" in source and "#define BENCH_STEP_DEN\t\t3" in source
    assert "return frames * 50;" in source
    cgame = (ROOT / "engine/code/client/cl_cgame.c").read_text()
    assert "cl.serverTime = clc.timeDemoBaseTime + CL_BenchmarkDemoTime( clc.timeDemoFrames );" in cgame


def test_benchmark_recordings_ship_and_are_listed():
    source = CLIENT.read_text()
    assert 'Cvar_Get( "cl_benchmarkDemo", "benchmark benchmark_sun", 0 )' in source
    inventory = (ROOT / "docs/assets/lizenz_dateien.csv").read_text()
    for name in ("benchmark", "benchmark_sun"):
        demo = ROOT / f"baseq3r/demos/{name}.dm_71"
        assert demo.is_file() and demo.stat().st_size > 30000
        assert f"demos/{name}.dm_71,{demo.stat().st_size}," in inventory


def test_benchmark_reports_snapshot_frames_and_writes_every_frame():
    source = CLIENT.read_text()
    assert "bench.snapshot[bench.measured] = message != bench.lastMessage;" in source
    assert 'FS_FOpenFileWrite( "benchmark_frames.csv" )' in source
    assert '"recording,frame,usec,snapshot\\n"' in source


def test_gpu_timers_tell_the_views_apart():
    backend = (ROOT / "engine/code/renderergl2/tr_backend.c").read_text()
    assert '"car reflection", "water", "cube maps", "main view", "rear view", "minimap", "post"' in backend
    assert "view->or.axis[0][2] < -0.9f ? GT_MINIMAP : GT_REAR" in backend


def test_benchmark_page_is_on_the_graphics_settings():
    graphics = (ROOT / "engine/code/q3_ui/ui_advanced_graphics.c").read_text()
    assert '{ "Benchmark", UI_BenchmarkMenu, qfalse }' in graphics
    setup = (ROOT / "engine/code/q3_ui/ui_setup.c").read_text()
    assert "*page = CONFIG_PAGE_BENCHMARK" in setup
    assert "UI_WebBenchmarkDescription()" in setup
    config = (ROOT / "engine/code/q3_ui/ui_rally_config.c").read_text()
    header = (ROOT / "engine/code/q3_ui/ui_local.h").read_text()
    pages = dict(re.findall(r"^#define\s+(CONFIG_PAGE_\w+)\s+(\d+)", header, re.M))
    last_page = re.search(r"^#define\s+CONFIG_LAST_PAGE\s+(CONFIG_PAGE_\w+)", config, re.M).group(1)
    assert int(pages["CONFIG_PAGE_BENCHMARK"]) <= int(pages[last_page])
    page = (ROOT / "engine/code/q3_ui/ui_rally_benchmark.c").read_text()
    # the presets run with VSync off and the settings come back afterwards
    assert 'trap_Cvar_Set( "r_swapInterval", "0" );' in page
    assert '"writeconfig " BENCH_RESTORE_CFG' in page and '"exec " BENCH_RESTORE_CFG' in page
