"""q3r_mapgen: the shared building blocks of the Q3Rally map generators.

The make_*.py scripts in tools/maptools grew one map at a time, each with its
own copy of the same helpers. This package holds one copy of them, so new
maps (and the track generator, see docs/maps/mapgen.md) build on code that
the existing maps have already proven.

Modules:

- geometry: planes, brush faces, numbers as .map writes them, texture fitting,
  easing and keyframes (pure functions)
- mapdata:  MapBuilder, the brushes, groups, entities and solids of a map
- terrain:  HeightField, the ground grid with its triangulated cells
- course:   Course, a road centre line sampled every SAMPLE units with its
            tangent, normal, curvature and height profile, and spatial lookups
- race:     Race, start/finish/checkpoint triggers, the start grid, the bot
            route (.bpd) and the intro camera flight
- shaders:  ShaderKit, the shader text blocks the generators write

The code is moved, not rewritten: a map built with the package must come out
byte for byte the same as before (tests/test_mapgen.py checks Riviera and
Timber Run). A script that differs from the shared behaviour keeps its own
function and hands it to the objects (Course.bank, Course.half_width).
"""

from .geometry import (BASE_AXES, DETAIL, cross, fitted, keyed, num, plane, polytope, runs,
                       smooth)
from .mapdata import MapBuilder
from .terrain import HeightField
from .course import Course, strip
from .race import Race
from .shaders import ShaderKit

VERSION = "1"

__all__ = ["BASE_AXES", "DETAIL", "Course", "HeightField", "MapBuilder", "Race", "ShaderKit", "VERSION",
           "cross", "fitted", "keyed", "num", "plane", "polytope", "runs", "smooth", "strip"]
