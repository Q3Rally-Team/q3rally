"""q3r_mapgen (tools/maptools/q3r_mapgen): the shared map building blocks.

The gate of phase 1 of the track generator (docs/maps/mapgen.md): the map
scripts moved onto the package must write the same files as before, byte for
byte. Each script runs in a scratch root that mirrors the repository with
symlinks, except the folders it writes to, so the repository is never touched.
"""
import os
import pathlib
import subprocess
import sys

import pytest

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAPTOOLS = ROOT / "tools" / "maptools"
sys.path.insert(0, str(MAPTOOLS))

import q3r_mapgen  # noqa: E402

# per script: the folders it writes to, the files compared with the repository
SCRIPTS = {
    "riviera": {
        "writes": ["baseq3r/maps", "baseq3r/scripts", "baseq3r/intro_routes", "baseq3r/textures/q3r_riviera",
                   "baseq3r/models/mapobjects/q3r_riviera", "baseq3r/env/q3r_riviera", "docs/maps/riviera"],
        "compare": ["baseq3r/maps/q3r_riviera.map", "baseq3r/maps/q3r_riviera.bpd",
                    "baseq3r/maps/q3r_riviera_index.pcx", "baseq3r/scripts/q3r_riviera.shader",
                    "baseq3r/scripts/q3r_riviera.arena",
                    "baseq3r/intro_routes/q3r_riviera_tl1_rev0.route", "docs/maps/riviera/validation.json",
                    "baseq3r/models/mapobjects/q3r_riviera/trees_-1_-1_0.md3",
                    "baseq3r/env/q3r_riviera/sunset_bk.tga"],
    },
    "timberrun": {
        "writes": ["baseq3r/maps", "baseq3r/scripts", "baseq3r/intro_routes", "baseq3r/textures/q3r_timberrun",
                   "baseq3r/models/mapobjects/q3r_timberrun", "baseq3r/env/q3r_timberrun", "docs/maps/timberrun"],
        "compare": ["baseq3r/maps/q3r_timberrun.map", "baseq3r/maps/q3r_timberrun.bpd",
                    "baseq3r/maps/q3r_timberrun_index.pcx", "baseq3r/scripts/q3r_timberrun.shader",
                    "baseq3r/intro_routes/q3r_timberrun_tl1_rev0.route", "docs/maps/timberrun/validation.json",
                    "baseq3r/models/mapobjects/q3r_timberrun/gantry_start.md3",
                    "baseq3r/models/mapobjects/q3r_timberrun/cross_spruce.md3"],
    },
}


def mirror(scratch, writes):
    """scratch mirrors ROOT: every entry a symlink, except the folders on the
    way to a written folder (real folders) and the written folders (empty)."""
    real = {pathlib.PurePosixPath(w) for w in writes}
    for w in list(real):
        real.update(w.parents)
    real.discard(pathlib.PurePosixPath("."))
    empty = {pathlib.PurePosixPath(w) for w in writes}

    def fill(rel):
        src, dst = ROOT / rel, scratch / rel
        dst.mkdir(parents=True, exist_ok=True)
        if rel in empty:
            return
        for entry in src.iterdir():
            child = rel / entry.name
            if entry.name == ".git":
                continue
            if child in real:
                fill(child)
            else:
                (scratch / child).symlink_to(entry)

    fill(pathlib.PurePosixPath("."))
    # the scripts themselves and the package: copies, so __file__ points into the scratch root
    tools = scratch / "tools"
    if tools.is_symlink():
        tools.unlink()
        tools.mkdir()
        for entry in (ROOT / "tools").iterdir():
            if entry.name != "maptools":
                (tools / entry.name).symlink_to(entry)
        (tools / "maptools").mkdir()
        for entry in MAPTOOLS.iterdir():
            if entry.name != "__pycache__":
                (tools / "maptools" / entry.name).symlink_to(entry)


@pytest.mark.parametrize("name", sorted(SCRIPTS))
def test_ported_script_writes_the_same_files(tmp_path, name):
    spec = SCRIPTS[name]
    mirror(tmp_path, ["tools/maptools/__pycache__"] + spec["writes"])
    script = tmp_path / "tools" / "maptools" / f"make_{name}.py"
    # run the real file through a copy, so its ROOT is the scratch root
    copy = script.with_suffix(".copy.py")
    copy.write_text(script.read_text())
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
    result = subprocess.run([sys.executable, str(copy)], cwd=tmp_path, env=env, capture_output=True, text=True,
                            timeout=600)
    assert result.returncode == 0, result.stderr[-2000:]
    for rel in spec["compare"]:
        assert (tmp_path / rel).read_bytes() == (ROOT / rel).read_bytes(), rel


def test_scripts_use_the_package():
    for name in SCRIPTS:
        text = (MAPTOOLS / f"make_{name}.py").read_text()
        assert "from q3r_mapgen import" in text
        for shared in ("def face(", "def convex(", "def build_path(", "def plan_checkpoints(", "def trigger("):
            assert shared not in text, (name, shared)


def test_geometry_basics():
    assert q3r_mapgen.num(1.0) == "1" and q3r_mapgen.num(-0.00001) == "0" and q3r_mapgen.num(2.123456) == "2.1235"
    assert q3r_mapgen.cross((1, 0, 0), (0, 1, 0)) == (0, 0, 1)
    corners = q3r_mapgen.polytope([((1, 0, 0), (1, 0, 0)), ((-1, 0, 0), (-1, 0, 0)), ((0, 1, 0), (0, 1, 0)),
                                   ((0, -1, 0), (0, -1, 0)), ((0, 0, 1), (0, 0, 1)), ((0, 0, -1), (0, 0, -1))])
    assert sorted(set(corners)) == sorted({(x, y, z) for x in (-1.0, 1.0) for y in (-1.0, 1.0) for z in (-1.0, 1.0)})
    assert q3r_mapgen.keyed([(0, 10), (1, 20)], 0.5) == 15
    assert q3r_mapgen.runs([1, 2, 3, 7, 8, 10]) == [[1, 3], [7, 8], [10, 10]]


def test_course_samples_a_straight_line():
    course = q3r_mapgen.Course([(0, 0, 0), (1000, 0, 0), (2000, 0, 0)], 32)
    course.build_path()
    course.ztab.extend(0.0 for _ in course.path)
    assert course.length() == (len(course.path) - 1) * 32
    assert all(abs(t[0] - 1) < 1e-9 and abs(t[1]) < 1e-9 for t in course.tan)
    assert course.nor[0] == (-0.0, 1.0)              # left of the driving direction
    course.hash_path()
    assert course.nearest(500, 40)[1] == course.sample_at(500, 40)
    x, y, z = course.road_point(10, 50)
    assert (round(y), z) == (50, 0.0)


def test_builder_writes_a_box():
    builder = q3r_mapgen.MapBuilder()
    builder.box((0, 0, 0), (64, 64, 64), "common/caulk")
    assert builder.brushes[0].count("common/caulk") == 6
    assert builder.solids == [((0, 0, 0), (64, 64, 64))]
