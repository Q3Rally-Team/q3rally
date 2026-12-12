"""Paintshop paint finishes: solid, metallic and pearl (RB_CarFlakesPass).

The Paintshop writes a flake mask and a skin line that keeps the stock paint
shader ("stock|from|to...|$finish|n|$flakes|mask"); OpenGL2 reads both in
R_FindShaderSubstitute and draws the flakes after the clear coat.
"""
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[1]
CODE = ROOT / "engine/code"


def read(path):
    return (CODE / path).read_text(encoding="latin-1")


def test_recipe_and_keys_carry_the_finish():
    header = read("qcommon/paintshop.h")
    assert "PAINTSHOP_FINISH_METALLIC" in header and "PAINTSHOP_FINISH_PEARL" in header
    assert "int finish;" in header
    engine = read("client/cl_paintshop.c")
    # the stripes digit holds the finish, so solid keys stay as they were
    assert engine.count("recipe->stripes + PAINTSHOP_STRIPE_STYLES * recipe->finish") == 3
    assert 'recipe->finish ? 3 : recipe->flippedStickers ? 2 : 1' in engine
    assert "recipe->finish < PAINTSHOP_FINISH_SOLID || recipe->finish >= PAINTSHOP_FINISH_COUNT" in engine


def test_skin_keeps_the_stock_paint_shader_and_names_the_mask():
    engine = read("client/cl_paintshop.c")
    skin = engine[engine.index("static qboolean CL_PaintshopSkin("):engine.index("static qboolean CL_PaintshopValidNumber(")]
    assert 'va( "|$finish|%d|$flakes|%s", finish, flakes[layer] )' in skin
    # the paint layers no longer replace the stock image (which lost the shader)
    assert "image = images[layer];" not in skin
    assert '"paintshop/preview3_%s_%d.skin"' in engine
    assert "CL_PaintshopWriteFlakeMask( path )" in engine
    # mask paths fit MAX_QPATH for the longest car and key
    longest = "models/players/bountyhunter/" + "livery_" + "f" * 18 + "8" + "_4f.tga"
    assert len(longest) < 64


def test_renderer_reads_the_finish_and_draws_the_flakes():
    shader = read("renderergl2/tr_shader.c")
    assert "#define SUBSTITUTE_PAIRS\t6" in shader
    assert '!Q_stricmp( from[k], "$finish" )' in shader and '!Q_stricmp( from[k], "$flakes" )' in shader
    shade = read("renderergl2/tr_shade.c")
    order = shade.index("RB_CarFlakesPass( input );"), shade.index("RB_CarDirtPass( input );\n\n\t// Q3Rally: wet ground")
    assert order[0] < order[1]
    assert "GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA | GLS_DEPTHFUNC_EQUAL" in shade
    glsl = read("renderergl2/tr_glsl.c")
    table = glsl[glsl.index("static uniformInfo_t uniformsInfo[] ="):]
    entries = re.findall(r'\{\s*"(u_\w+)"', table[:table.index("};")])
    fragment = read("renderergl2/glsl/carflakes_fp.glsl")
    for uniform in re.findall(r"^uniform\s+\w+\s+(u_\w+);", fragment, re.M):
        assert uniform in entries, uniform
    makefile = (ROOT / "engine/Makefile").read_text()
    assert "$(B)/renderergl2/glsl/carflakes_fp.o" in makefile and "$(B)/renderergl2/glsl/carflakes_vp.o" in makefile
    # the preview's flake masks: OpenGL2 keeps them, OpenGL1 accepts and ignores them
    assert "layer >= 2 * PAINTSHOP_LAYERS" in read("renderergl2/tr_image.c")
    assert "layer >= PAINTSHOP_LAYERS && layer < 2 * PAINTSHOP_LAYERS ) return qtrue;" in read("renderergl1/tr_image.c")


def test_paintshop_menu_and_presets():
    ui = read("q3_ui/ui_rally_paintshop.c")
    assert 'finishNames[] = { "Solid", "Metallic", "Pearl" }' in ui
    assert "shop.recipe.finish = i;" in ui
    assert "a->finish != b->finish" in ui
    gfx = read("q3_ui/ui_advanced_graphics.c")
    assert '{ "r_carPaintFinish",\t\t\t\t\t{ "0", "1", "1", "1" } },' in gfx
    assert '{ "Paint flakes", gfx_onoff, paintfinish_sets, GFXROW_GL2 },' in gfx
    assert 'r_carPaintFinish = ri.Cvar_Get( "r_carPaintFinish", "1", CVAR_ARCHIVE );' in read("renderergl2/tr_init.c")
