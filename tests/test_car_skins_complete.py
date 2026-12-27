"""Every surface of a car model has a shader: named in the paint's .skin or set in the md3.

A surface neither names draws with the default shader and floods the console with
"no shader for surface ... in skin ..." (developer 1), every frame. The Roadster and
Slingshot had two leftover helper planes (pPlane2/pPlane3) inside the rear panel.
"""
import glob
import os
import struct

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
PLAYERS = os.path.join(ROOT, 'baseq3r', 'models', 'players')


def surfaces(path):
    data = open(path, 'rb').read()
    if data[:4] != b'IDP3':
        return {}
    out = {}
    count = struct.unpack('<i', data[84:88])[0]
    ofs = struct.unpack('<i', data[100:104])[0]
    for _ in range(count):
        name = data[ofs + 4:ofs + 68].split(b'\0')[0].decode().lower()
        shaders = struct.unpack('<i', data[ofs + 76:ofs + 80])[0]
        out[name] = shaders > 0
        ofs += struct.unpack('<i', data[ofs + 104:ofs + 108])[0]
    return out


def test_no_car_surface_without_a_shader():
    missing = []
    for car in sorted(os.listdir(PLAYERS)):
        folder = os.path.join(PLAYERS, car)
        skins = glob.glob(os.path.join(folder, '*.skin'))
        if not os.path.isdir(folder) or not skins:
            continue
        surfs = {}
        for model in glob.glob(os.path.join(folder, 'body*.md3')):
            surfs.update(surfaces(model))
        for skin in skins:
            named = {line.split(',')[0].strip().lower()
                     for line in open(skin, encoding='latin-1') if ',' in line}
            for name, has_shader in surfs.items():
                if not name.startswith('tag_') and name not in named and not has_shader:
                    missing.append('%s/%s: %s' % (car, os.path.basename(skin), name))
    assert not missing, missing[:20]


def test_roadster_paints_name_the_second_body_layer():
    """b_main1 lies over b_main; without its own line it fell back to the md3's red paint."""
    for skin in glob.glob(os.path.join(PLAYERS, 'roadster', '*.skin')):
        lines = dict(l.strip().split(',', 1) for l in open(skin, encoding='latin-1') if ',' in l)
        assert lines.get('b_main1') == lines.get('b_main'), skin
