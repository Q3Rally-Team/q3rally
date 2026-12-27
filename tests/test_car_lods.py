"""The levels of detail of the car bodies (tools/carbuild/lod.py)."""
import os
import sys

import pytest

ROOT = os.path.join(os.path.dirname(__file__), '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'carbuild'))
import md3  # noqa: E402

PLAYERS = os.path.join(ROOT, 'baseq3r', 'models', 'players')
MIN_TRIS = 4000  # as in lod.py
CARS = sorted(c for c in os.listdir(PLAYERS) if os.path.exists(os.path.join(PLAYERS, c, 'body.md3')))


def tris(model):
    return sum(len(s.tris) for s in model.surfs)


@pytest.mark.parametrize('car', CARS)
def test_lods_fit_the_body(car):
    body = md3.load(os.path.join(PLAYERS, car, 'body.md3'))
    paths = [os.path.join(PLAYERS, car, 'body_%d.md3' % i) for i in (1, 2)]
    if tris(body) < MIN_TRIS:
        assert not any(os.path.exists(p) for p in paths)
        return
    points = {tuple(v[:3]) for s in body.surfs for v in s.frames[0]}
    last = tris(body)
    for p in paths:
        lod = md3.load(p)
        # the skins go by the surface names, cgame by the tags
        assert [(s.name, s.shaders) for s in lod.surfs] == [(s.name, s.shaders) for s in body.surfs]
        assert lod.tags == body.tags
        assert tris(lod) < last
        last = tris(lod)
        # the simplifier only drops vertices: a LOD whose vertices are not
        # the body's is out of date (run tools/carbuild/lod.py <car>)
        assert all(tuple(v[:3]) in points for s in lod.surfs for v in s.frames[0]), p
