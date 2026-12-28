"""Riviera Run (q3r_riviera): backdrop to the horizon and a light frame."""
import os
import re

ROOT = os.path.join(os.path.dirname(__file__), '..')


def read(*parts, enc='latin-1'):
    return open(os.path.join(ROOT, *parts), encoding=enc).read()


def test_trees_are_a_few_cluster_models():
    """460 single trees were 3000 draw surfaces; the cells' cluster models
    are a few dozen, stored at 1/4 size within the MD3 range."""
    m = read('baseq3r', 'maps', 'q3r_riviera.map')
    models = [p for p in re.findall(r'"model" "([^"]+)"', m) if 'tree' in p or 'palm' in p]
    assert models and all(p.startswith('models/mapobjects/q3r_riviera/trees_') for p in models)
    assert len(models) < 80
    assert all(os.path.exists(os.path.join(ROOT, 'baseq3r', p)) for p in models)
    assert m.count('"modelscale" "4"') == len(models)


def test_sea_reaches_the_horizon():
    """The sea and the sky walls lie far beyond the play area; nothing out
    there is solid; the sky box has a sea below the horizon."""
    gen = read('tools', 'maptools', 'make_riviera.py')
    s, n, we = (int(v) for v in re.search(r'OUT_S, OUT_N, OUT_WE = (\d+), (\d+), (\d+)', gen).groups())
    assert s >= 10000 and n >= 8000 and we >= 8000
    assert 'common/nodrawnonsolid' in gen and '"\\tsurfaceparm nonsolid"' in gen
    shader = read('baseq3r', 'scripts', 'q3r_riviera.shader')
    assert 'skyparms env/q3r_riviera/sunset - -' in shader
    for side in ('ft', 'bk', 'lf', 'rt', 'up', 'dn'):
        assert os.path.exists(os.path.join(ROOT, 'baseq3r', 'env', 'q3r_riviera', f'sunset_{side}.tga'))
    for name in ('bd_grass', 'bd_rock', 'bd_sand', 'bd_seabed'):
        block = shader[shader.index(f'textures/q3r_riviera/{name}\n'):]
        block = block[:block.index('\n}\n')]
        assert 'surfaceparm nonsolid' in block and 'surfaceparm nolightmap' in block


def test_sky_box_has_no_dark_lower_half():
    from PIL import Image
    im = Image.open(os.path.join(ROOT, 'baseq3r', 'env', 'q3r_riviera', 'sunset_ft.tga')).convert('RGB')
    below = [im.getpixel((x, y)) for x in range(0, 512, 64) for y in (270, 330, 450)]
    assert min(sum(p) / 3 for p in below) > 60       # the original is 37/37/42 there


def test_reflections_hold_the_map_only_so_far():
    """Water reflection and car reflection cube map draw the map up to a
    distance (the sky beyond), no decals; the water reflection no dynamic
    lights, lamp shadows or polys, and no models beyond half the distance."""
    world = read('engine', 'code', 'renderergl2', 'tr_world.c')
    add = world[world.index('static void R_AddWorldSurface'):]
    add = add[:add.index('\n}\n')]
    assert 'r_waterReflectDistance->value' in add and 'r_carReflectionDistance->value' in add
    assert '!surf->shader->isSky' in add and 'surf->shader->polygonOffset' in add
    main = read('engine', 'code', 'renderergl2', 'tr_main.c')
    mirror = main[main.index('qboolean R_MirrorViewBySurface'):]
    mirror = mirror[:mirror.index('\n}\n')]
    for count in ('num_dlights', 'spotMask', 'numLampShadows', 'numPolys'):
        assert f'tr.refdef.{count} = 0;' in mirror
    ents = main[main.index('void R_AddEntitySurfaces'):]
    ents = ents[:ents.index('\n}\n')]
    assert 'VPF_WATERREFLECTION' in ents and 'r_waterReflectDistance->value * 0.5f' in ents
    init = read('engine', 'code', 'renderergl2', 'tr_init.c')
    assert '"r_waterReflectDistance", "6000"' in init and '"r_carReflectionDistance", "4000"' in init
