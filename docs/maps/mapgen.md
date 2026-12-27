# q3r_mapgen: shared building blocks of the map generators

`tools/maptools/q3r_mapgen` holds one copy of the helpers that the `make_*.py`
map scripts used to carry each on their own. It is phase 1 of the track
generator (concept "Q3Rally Streckengenerator", MAP-01 in the masterplan):
new maps, the track generator, Q3RallyRadiant and the MCP companion all build
on code that the existing maps have proven.

## Modules

| Module | Holds |
| --- | --- |
| `geometry` | `cross`, `plane`, `num` (numbers as a .map writes them), `polytope`, `fitted` (texture fit on upright faces), `smooth`, `keyed`, `runs`, `DETAIL`, `BASE_AXES` |
| `mapdata.MapBuilder` | brushes, groups (func_group), point entities, trigger brush entities, solids; `face`, `brush`, `prism`, `convex`, `obox`, `hexa`, `box`, `boulder`, `entity` |
| `terrain.HeightField` | the ground grid (`grid`, `mat`, `leaves`, `leafof`, `tris`, `bounds`); `cell_height`, `ground`, `index_map` |
| `course.Course` | the road centre line: Catmull-Rom through the control points, resampled every `sample` units with `path`, `s`, `tan`, `nor`, `kappa`, `ztab`, `ctrl_s`; `road_z`, `road_point`, `local`, `heading_deg`, `speed_profile`, spatial hash (`nearby`, `nearest`, `leg_nearest`); `strip()` for blocks along the road |
| `race.Race` | start, checkpoint and finish triggers, the start grid, the checkpoint plan for the bot route, `.bpd`, the intro camera route |
| `shaders.ShaderKit` | shader text blocks: `lit`, `tinted`, `glow`, `tail`, ground `stage` and `tcgen` |

## How a script uses it

The objects own their lists and dicts; the script binds its old global names
to them, so the rest of its code fills them as before:

```python
BOUNDS = {}
COURSE = Course(CTRL, SAMPLE)
MAP = MapBuilder(floor=FLOOR, detail=DETAIL)
TERRAIN = HeightField(STEP, BOUNDS)
PATH, S, TAN, NOR, KAPPA, ZTAB = COURSE.path, COURSE.s, COURSE.tan, COURSE.nor, COURSE.kappa, COURSE.ztab
face, brush, convex = MAP.face, MAP.brush, MAP.convex
...
COURSE.bank = bank              # what differs between maps stays in the script
COURSE.half_width = half_width
RACE = Race(COURSE, MAP, NAME, ROOT, START_AT, FINISH_AT, route_tol=ROUTE_TOL, route_span=ROUTE_SPAN,
            handle_max=HANDLE_MAX, bounds=BOUNDS)
```

Script-specific steps (`build_profile`, `build_terrain`, the buildings, the
textures, `write_map`, `validate`, `overview`) stay in the script.

## The gate: byte for byte

Moving a script onto the package must not change the map. `tests/test_mapgen.py`
runs each ported script in a scratch root (a symlink mirror of the repository
with empty output folders) and compares its files with the committed ones.

| Script | Status |
| --- | --- |
| `make_riviera.py` | on the package, identical output |
| `make_timberrun.py` | on the package, identical output |
| `make_floodlight.py` | new, built on the package (Course, MapBuilder, ShaderKit) |
| other `make_*.py` | still on their own copies; next |

Found on the way: `q3r_riviera.arena` and `q3r_timberrun.arena` in the
repository were edited after generation (bot list, `weapons "None"`); running
the scripts writes the older form. The scripts should learn the edited form
before they are run for a release.
