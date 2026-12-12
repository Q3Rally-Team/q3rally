"""Dirt, wet paint and snow on the cars (cgame/cg_cardirt.c, RB_CarDirtPass).

Checks the wiring between cgame, the refEntity, the OpenGL2 pass and the
menu, and that the GLSL uniforms line up with the renderer's table.
"""
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[1]
CODE = ROOT / "engine/code"


def read(path):
    return (CODE / path).read_text(encoding="latin-1")


def test_refentity_carries_the_dirt():
    types = read("renderercommon/tr_types.h")
    struct = types[types.index("typedef struct {\n\trefEntityType_t"):types.index("} refEntity_t;")]
    assert "float\t\tdirt[4];" in struct
    assert "byte\t\tdirtColor[4];" in struct
    flags = {int(value, 16): name for name, value in re.findall(r"#define\s+(RF_\w+)\s+(0x[0-9a-fA-F]+)", types)}
    assert flags[0x0400] == "RF_CARDIRT"
    assert flags[0x0800] == "RF_CARDIRT_WHEEL"


def test_cgame_feeds_and_applies_the_dirt():
    players = read("cgame/cg_players.c")
    assert "CG_CarDirtContact( cent, tr.surfaceFlags, snowSurface, wetSurface, splash );" in players
    assert "CG_CarDirtUpdate( &cg_entities[clientNum], cent );" in players
    assert players.count("CG_CarDirtApply( cent2, &wheel_") == 4
    assert "CG_CarDirtApply( &cg_entities[clientNum], &body, qfalse );" in players
    # the per frame counts are reset with the other tyre counts
    reset = players[players.index("if ( cent->tyreSoundFrame != cg.clientFrame )"):]
    reset = reset[:reset.index("}")]
    for field in ("tyreSamples", "tyreDirtRate", "tyreDirtColor", "tyreWaterContacts", "tyreRoadContacts"):
        assert field in reset

    dirt = read("cgame/cg_cardirt.c")
    assert "EF_DEAD" in dirt
    assert "RF_CARDIRT | ( wheel ? RF_CARDIRT_WHEEL : 0 )" in dirt
    assert "ent->dirt[3] = Com_Clamp( 0.0f, 1.0f, rubber );" in dirt
    assert "$(B)/$(BASEGAME)/cgame/cg_cardirt.o" in (ROOT / "engine/Makefile").read_text()


def test_uniforms_line_up_with_the_table():
    local = read("renderergl2/tr_local.h")
    enum = local[local.index("UNIFORM_DIFFUSEMAP = 0,"):local.index("UNIFORM_COUNT")]
    names = re.findall(r"^\s*(UNIFORM_\w+)", enum, re.M)
    glsl = read("renderergl2/tr_glsl.c")
    table = glsl[glsl.index("static uniformInfo_t uniformsInfo[] ="):]
    table = table[:table.index("};")]
    entries = re.findall(r'\{\s*"(u_\w+)"', table)
    assert len(names) == len(entries)
    for enum_name, uniform in (("UNIFORM_CARDIRT", "u_CarDirt"), ("UNIFORM_CARDIRTCOLOR", "u_CarDirtColor"),
                               ("UNIFORM_CARBOUNDSMIN", "u_CarBoundsMin"), ("UNIFORM_CARBOUNDSMAX", "u_CarBoundsMax"),
                               ("UNIFORM_CARDIRTPART", "u_CarDirtPart")):
        assert entries[names.index(enum_name)] == uniform

    shader = read("renderergl2/glsl/cardirt_fp.glsl")
    for uniform in re.findall(r"^uniform\s+\w+\s+(u_\w+);", shader, re.M):
        assert uniform in entries, uniform
    makefile = (ROOT / "engine/Makefile").read_text()
    assert "$(B)/renderergl2/glsl/cardirt_fp.o" in makefile
    assert "$(B)/renderergl2/glsl/cardirt_vp.o" in makefile


def test_menu_and_presets():
    ui = read("q3_ui/ui_advanced_graphics.c")
    assert '{ "r_carDirt",\t\t\t\t\t\t\t{ "0", "1", "1", "1" } },' in ui
    assert '{ "Car dirt", gfx_onoff, cardirt_sets, GFXROW_GL2 },' in ui
    assert 'r_carDirt = ri.Cvar_Get( "r_carDirt", "1", CVAR_ARCHIVE );' in read("renderergl2/tr_init.c")


def test_windows_stay_free_of_snow():
    shader = read("renderergl2/tr_shader.c")
    assert 'strstr( lower, "glass" ) || strstr( lower, "window" )' in shader
    assert "input->shader->carGlass ? 2.0f : 0.0f" in read("renderergl2/tr_shade.c")
    glsl = read("renderergl2/glsl/cardirt_fp.glsl")
    assert "if (snow > 0.002 && !wheel && !glass)" in glsl
    assert "float rubber = glass ? 0.0 : u_CarDirt.w;" in glsl
