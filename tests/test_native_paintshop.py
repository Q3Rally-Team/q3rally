import pathlib
import re
import shutil
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
CLIENT = ROOT / "engine/code/client"


def test_paintshop_templates_match_the_stock_skins_and_icons():
    table = (CLIENT / "cl_paintshop_vehicles.h").read_text()
    entries = re.findall(r'\{ "([a-z0-9]+)", "([a-z0-9]+)",\s*\{ ([^{}]+) \}', table)
    assert len(entries) == 22
    assets = ROOT / "baseq3r"
    for vehicle, paint, layers in entries:
        folder = assets / "models/players" / vehicle
        skin = (folder / f"{paint}.skin").read_text().lower()
        assert (folder / f"icon_{paint}.tga").is_file()
        for layer in re.findall(r'"([^"]+)"', layers):
            assert (assets / layer).is_file()
            assert f",{layer}\n" in skin


def test_paintshop_color_stripes_and_panels_preserve_the_factory_details():
    source = (CLIENT / "cl_paintshop.c").read_text()
    mask_start = source.index("static void CL_PaintshopPanelMask(")
    mask_end = source.index("static void CL_PaintshopFindExtras(", mask_start)
    start = source.index("static qboolean CL_PaintshopStripeAt(")
    end = source.index("static void CL_PaintshopDrawNumber(", start)
    definitions = source[source.index("typedef enum"):source.index("#include \"cl_paintshop_vehicles.h\"")]
    harness = r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "../qcommon/paintshop.h"
typedef unsigned char byte;
typedef int qboolean;
#define qtrue 1
#define qfalse 0
#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))
#define Com_Memcpy memcpy
#define Com_Memset memset
#define PAINTSHOP_PANEL_VERTICES 24
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
static float Com_Clamp(float low, float high, float value) {
    return value < low ? low : value > high ? high : value;
}
static byte mask[PAINTSHOP_SIZE * PAINTSHOP_SIZE];
static byte stock[PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];
static byte painted[PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];
""" + definitions + '#include "cl_paintshop_vehicles.h"\n' + source[mask_start:mask_end] + source[start:end] + r"""
static int pixel(int x, int y) { return (y * PAINTSHOP_SIZE + x) * 4; }
int main(void) {
    const paintshopVehicle_t *alpine = &paintshopVehicles[0];
    const paintshopVehicle_t *mini = &paintshopVehicles[11];
    const paintshopVehicle_t *slingshot = &paintshopVehicles[20];
    const paintshopPanel_t partial = {PAINTSHOP_ROOF, 0, 234, qfalse, 4,
                                     {{3.25, 4}, {12, 4}, {12, 8}, {3.25, 8}}};
    paintshopRecipe_t recipe = {{0xff681f, 0xffffff, PAINTSHOP_FACTORY_COLOR}, PAINTSHOP_NO_STRIPES};
    const int center = pixel(92, 323);
    const int twin = pixel(92, 316);
    const int glass = pixel(80, 320);
    const int transparent = pixel(81, 320);
    for (int i = 0; i < sizeof(stock); i += 4) {
        stock[i] = 15; stock[i+1] = 28; stock[i+2] = 169; stock[i+3] = 255;
    }
    stock[glass] = stock[glass+1] = stock[glass+2] = 61;
    stock[transparent+3] = 0;
    recipe.stripes = PAINTSHOP_NO_STRIPES;
    CL_PaintshopTint(alpine, stock, PAINTSHOP_SIZE, 0, &recipe, NULL);
    assert(painted[center] == 255 && painted[center+1] == 104 && painted[center+2] == 31);
    assert(!memcmp(painted + glass, stock + glass, 4));
    assert(!memcmp(painted + transparent, stock + transparent, 4));
    recipe.stripes = PAINTSHOP_TWIN_STRIPES;
    CL_PaintshopTint(alpine, stock, PAINTSHOP_SIZE, 0, &recipe, NULL);
    assert(painted[center+2] == 31 && painted[twin+2] == 255);
    recipe.stripes = PAINTSHOP_SINGLE_STRIPE;
    CL_PaintshopTint(alpine, stock, PAINTSHOP_SIZE, 0, &recipe, NULL);
    assert(painted[center+2] == 255);
    recipe.stripes = PAINTSHOP_NO_STRIPES;
    CL_PaintshopTint(alpine, stock, PAINTSHOP_SIZE, 0, &recipe, NULL);
    assert(painted[center+2] == 31);

    CL_PaintshopPanelMask(&partial, mask);
    assert(mask[pixel(3, 5) / 4] == 191 && mask[pixel(4, 5) / 4] == 255);
    assert(mask[pixel(2, 5) / 4] == 0 && mask[pixel(3, 9) / 4] == 0);

    const int roof = pixel(275, 324);
    stock[roof] = stock[roof+1] = stock[roof+2] = 234;
    recipe.color[PAINTSHOP_PANEL_COLOR] = 0x36a15f;
    CL_PaintshopPanelMask(&alpine->panel, mask);
    CL_PaintshopTint(alpine, stock, PAINTSHOP_SIZE, 0, &recipe, mask);
    assert(painted[roof] == 0x36 && painted[roof+1] == 0xa1 && painted[roof+2] == 0x5f);
    assert(painted[center+2] == 31);
    CL_PaintshopTint(alpine, stock, PAINTSHOP_SIZE, 0, &recipe, NULL);
    assert(!memcmp(painted + roof, stock + roof, 4));

    assert(!strcmp(mini->vehicle, "mini") && mini->panel.layer == 1);
    memset(mask, 255, sizeof(mask));
    CL_PaintshopTint(mini, stock, PAINTSHOP_SIZE, 1, &recipe, mask);
    assert(painted[roof+1] > painted[roof+2]);
    assert(!strcmp(slingshot->vehicle, "slingshot") && slingshot->panel.preserveWindow);
    CL_PaintshopTint(slingshot, stock, PAINTSHOP_SIZE, 1, &recipe, mask);
    assert(!memcmp(painted + glass, stock + glass, 4));
}
"""
    run_harness(harness)


def test_moving_a_number_rebuilds_both_atlas_layers_from_stock():
    source = (CLIENT / "cl_paintshop.c").read_text()
    definitions = source[source.index("typedef enum"):source.index("#include \"cl_paintshop_vehicles.h\"")]
    glyphs = source[source.index("#define PAINTSHOP_GLYPH_SIZE"):source.index("static qboolean CL_PaintshopLoadNumberGlyphs(")]
    tint_and_roundel = source[source.index("static qboolean CL_PaintshopStripeAt("):source.index("static qboolean CL_PaintshopWrite(")]
    harness = r"""
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../qcommon/paintshop.h"
typedef unsigned char byte;
typedef int qboolean;
#define qtrue 1
#define qfalse 0
#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))
#define Com_Memcpy memcpy
#define Com_Memset memset
#define PAINTSHOP_PANEL_VERTICES 24
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
static float Com_Clamp(float low, float high, float value) {
    return value < low ? low : value > high ? high : value;
}
static byte sourcePanelMask[PAINTSHOP_SIZE * PAINTSHOP_SIZE];
static byte sourceLayers[PAINTSHOP_LAYERS][PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];
static byte painted[PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];
static byte before[PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];
static void CL_DecalsDraw(byte *rgba, int layer, const paintshopRecipe_t *recipe) {
    assert(!"number tests must not have stickers");
}
""" + definitions + '#include "cl_paintshop_vehicles.h"\n' + glyphs + tint_and_roundel + r"""
static int pixel(int x, int y) { return (y * PAINTSHOP_SIZE + x) * 4; }
int main(void) {
    const paintshopVehicle_t *alpine = &paintshopVehicles[0];
    const paintshopVehicle_t *mini = &paintshopVehicles[11];
    const int hood = pixel(92, 322), roof = pixel(274, 323);
    paintshopRecipe_t recipe = {{0xff681f, 0x25242a, PAINTSHOP_FACTORY_COLOR}, PAINTSHOP_TWIN_STRIPES};
    memset(sourceLayers, 255, sizeof(sourceLayers));
    for (int digit = 0; digit < 10; digit++) {
        memset(numberGlyphs[digit].alpha, 255, sizeof(numberGlyphs[digit].alpha));
        numberGlyphs[digit].width = 45;
    }

    CL_PaintshopTintLayer(alpine, 0, &recipe);
    memcpy(before, painted, sizeof(before));
    strcpy(recipe.number, "007");
    recipe.numberPosition = PAINTSHOP_NUMBER_ROOF;
    CL_PaintshopTintLayer(alpine, 0, &recipe);
    assert(memcmp(before + roof, painted + roof, 4));
    assert(!memcmp(before + hood, painted + hood, 4));

    recipe.numberPosition = PAINTSHOP_NUMBER_HOOD;
    CL_PaintshopTintLayer(alpine, 0, &recipe);
    assert(memcmp(before + hood, painted + hood, 4));
    assert(!memcmp(before + roof, painted + roof, 4));
    recipe.number[0] = 0;
    CL_PaintshopTintLayer(alpine, 0, &recipe);
    assert(!memcmp(before, painted, sizeof(before)));

    CL_PaintshopTintLayer(mini, 0, &recipe);
    memcpy(before, painted, sizeof(before));
    strcpy(recipe.number, "8");
    recipe.numberPosition = PAINTSHOP_NUMBER_ROOF;
    CL_PaintshopTintLayer(mini, 0, &recipe);
    assert(!memcmp(before, painted, sizeof(before)));
    CL_PaintshopTintLayer(mini, 1, &recipe);
    assert(memcmp(sourceLayers[1] + pixel(252, 264), painted + pixel(252, 264), 4));
}
"""
    run_harness(harness)


def test_paintshop_reads_legacy_recipes_and_round_trips_numbers():
    editor = ROOT / "engine/code/q3_ui/ui_rally_paintshop.c"
    source = editor.read_text()
    start = source.index("static int Paintshop_HexDigit(")
    end = source.index("#define PAINTSHOP_NAMES_FILE", start)
    # the design-name store between the number and colour parsers is file I/O
    recipe_start = source.index("qboolean UI_PaintshopRecipe(", end)
    recipe_end = source.index("static void Paintshop_Color(", recipe_start)
    engine = (CLIENT / "cl_paintshop.c").read_text()
    key_start = engine.index("static void CL_PaintshopRaceKey(")
    key_end = engine.index("static const paintshopVehicle_t *CL_PaintshopVehicle(", key_start)
    harness = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../qcommon/paintshop.h"
typedef int qboolean;
#define qtrue 1
#define qfalse 0
#define Q_strncmp strncmp
#define Com_sprintf snprintf
""" + source[start:end] + source[recipe_start:recipe_end] + engine[key_start:key_end] + r"""
int main(void) {
    paintshopRecipe_t recipe, readback;
    char key[PAINTSHOP_KEY_SIZE];
    assert(UI_PaintshopRecipe("paintshop_ff681f25242a2", &recipe));
    assert(recipe.color[PAINTSHOP_BODY_COLOR] == 0xff681f);
    assert(recipe.color[PAINTSHOP_STRIPE_COLOR] == 0x25242a);
    assert(recipe.color[PAINTSHOP_PANEL_COLOR] == PAINTSHOP_FACTORY_COLOR);
    assert(recipe.stripes == PAINTSHOP_TWIN_STRIPES);
    assert(UI_PaintshopRecipe("livery_ff681f25242a0000002", &recipe));
    assert(recipe.color[PAINTSHOP_PANEL_COLOR] == 0);
    assert(!UI_PaintshopRecipe("livery_ff681f25242aqqqqqq2", &recipe));
    assert(!UI_PaintshopRecipe("livery_ff681f25242a36a15f9", &recipe));
    /* the stripes digit also holds the finish: stripes + 3 * finish */
    assert(UI_PaintshopRecipe("livery_ff681f25242a36a15f8", &readback));
    assert(readback.stripes == PAINTSHOP_TWIN_STRIPES && readback.finish == PAINTSHOP_FINISH_PEARL);
    assert(UI_PaintshopRecipe("paintshop_ff681f25242a3", &readback));
    assert(readback.stripes == PAINTSHOP_NO_STRIPES && readback.finish == PAINTSHOP_FINISH_METALLIC);
    assert(UI_PaintshopRecipe("paintshop_ff681f25242a2", &readback) && readback.finish == PAINTSHOP_FINISH_SOLID);
    assert(UI_PaintshopRecipe("livery_ff681f25242a0000002", &recipe));
    assert(!UI_PaintshopRecipe("livery_ff681f25242a2", &recipe));
    assert(sizeof("models/players/murcielago/icon_livery_ff681f25242a0000002.tga") <= 64);
    assert(!recipe.number[0]);
    strcpy(recipe.number, "007");
    recipe.numberPosition = PAINTSHOP_NUMBER_REAR;
    CL_PaintshopRaceKey(&recipe, key);
    assert(UI_PaintshopRecipe(key, &readback));
    assert(!strcmp(readback.number, "007"));
    assert(readback.numberPosition == PAINTSHOP_NUMBER_REAR);
    assert(readback.stripes == PAINTSHOP_TWIN_STRIPES);
    assert(readback.color[PAINTSHOP_PANEL_COLOR] == 0);
    assert(readback.color[PAINTSHOP_BODY_COLOR] == 0xff681f);
    assert(readback.color[PAINTSHOP_STRIPE_COLOR] == 0x25242a);
    assert(strlen(key) + sizeof("models/players/murcielago/icon_.tga") <= 64);
    recipe.color[PAINTSHOP_PANEL_COLOR] = PAINTSHOP_FACTORY_COLOR;
    CL_PaintshopRaceKey(&recipe, key);
    assert(UI_PaintshopRecipe(key, &readback) && readback.color[PAINTSHOP_PANEL_COLOR] == PAINTSHOP_FACTORY_COLOR);
    recipe.finish = PAINTSHOP_FINISH_METALLIC;
    CL_PaintshopRaceKey(&recipe, key);
    assert(UI_PaintshopRecipe(key, &readback) && readback.finish == PAINTSHOP_FINISH_METALLIC);
    assert(readback.stripes == PAINTSHOP_TWIN_STRIPES && !strcmp(readback.number, "007"));
    recipe.finish = PAINTSHOP_FINISH_SOLID;
    key[strlen(key) - 1] = 'x';
    assert(!UI_PaintshopRecipe(key, &readback));
}
"""
    run_harness(harness)


def test_sticker_catalog_contains_every_icon_and_safe_paths():
    table = (ROOT / "engine/code/qcommon/paintshop_stickers.h").read_text()
    entries = re.findall(r'\{ "([a-z0-9_]+)", "[^"]+", (\d+), ([\d.]+)f \}', table)
    assert len(entries) == 399
    assert len({name for name, _, _ in entries}) == len(entries)
    assert {int(category) for _, category, _ in entries} == set(range(14))
    for name, _, aspect in entries:
        path = f"gfx/paintshop/stickers/{name}.png"
        assert len(path) < 64 and float(aspect) > 0
        assert (ROOT / "baseq3r" / path).read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"


def test_sticker_picking_and_copying_respect_front_surfaces_and_artwork_orientation():
    source = (CLIENT / "cl_paintshop_decals.c").read_text()
    start = source.index("qboolean CL_DecalsPick(")
    end = source.index("static qboolean CL_DecalsTexture(", start)
    project = source.index("static void CL_DecalsTriangle(")
    composite = source.index("void CL_DecalsDraw(", project)
    harness = r"""
#include <assert.h>
#include <math.h>
#include <string.h>
#include "../qcommon/paintshop.h"
typedef unsigned char byte;
typedef int qboolean;
typedef float vec3_t[3];
#define qtrue 1
#define qfalse 0
#define DECAL_TEXTURE_SIZE 128
#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))
#define Com_Memset memset
#define Com_Memcpy memcpy
#include "../qcommon/paintshop_stickers.h"
static const char *CL_DecalsStickerId(int item) { return item == 7 ? "logo" : 0; }
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define DotProduct(a,b) ((a)[0]*(b)[0]+(a)[1]*(b)[1]+(a)[2]*(b)[2])
#define VectorSet(a,x,y,z) ((a)[0]=(x),(a)[1]=(y),(a)[2]=(z))
#define VectorSubtract(a,b,c) VectorSet(c, (a)[0]-(b)[0], (a)[1]-(b)[1], (a)[2]-(b)[2])
#define VectorCopy(a,b) VectorSet(b, (a)[0], (a)[1], (a)[2])
#define CrossProduct(a,b,c) VectorSet(c, (a)[1]*(b)[2]-(a)[2]*(b)[1], (a)[2]*(b)[0]-(a)[0]*(b)[2], (a)[0]*(b)[1]-(a)[1]*(b)[0])
#define DEG2RAD(a) ((a) * (3.14159265358979323846 / 180))
#define RAD2DEG(a) ((a) * (180 / 3.14159265358979323846))
static void VectorScale(const vec3_t a, float b, vec3_t c) {
    for (int i = 0; i < 3; i++) c[i] = a[i] * b;
}
static void VectorMA(const vec3_t a, float s, const vec3_t b, vec3_t c) {
    for (int i = 0; i < 3; i++) c[i] = a[i] + s * b[i];
}
static void VectorNormalize(vec3_t a) {
    VectorScale(a, 1 / sqrt(DotProduct(a, a)), a);
}
typedef struct {
    vec3_t xyz[3], normal;
    float uv[3][2];
    int layer;
} paintshopTriangle_t;
static paintshopTriangle_t triangles[3];
static int triangleCount;
static byte applied[PAINTSHOP_SIZE * PAINTSHOP_SIZE];
static byte layer[PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];
static byte image[DECAL_TEXTURE_SIZE * DECAL_TEXTURE_SIZE * 4];
static float Com_Clamp(float low, float high, float value) {
    return value < low ? low : value > high ? high : value;
}
""" + source[start:end] + source[project:composite] + r"""
int main(void) {
    const paintshopTriangle_t body = {{{0,0,0},{1,0,0},{0,1,0}}, {0,0,1}, {{0,0},{1,0},{0,1}}, 0};
    paintshopPick_t pick = {{0.25, 0.25, 2},{0,0,-1}};
    paintshopSticker_t sticker = {0};
    const vec3_t origin = {0.25,0.25,0}, right = {3,0,0}, up = {0,3,0};
    int target = (128 * PAINTSHOP_SIZE + 128) * 4;

    triangles[0] = body;
    triangleCount = 1;
    assert(CL_DecalsPick(&pick, &sticker));
    assert(sticker.triangle == 0 && sticker.u == 16383 && sticker.v == 16383);
    triangles[1] = body;
    triangles[1].layer = -1;
    for (int i = 0; i < 3; i++) triangles[1].xyz[i][2] = 0.5;
    triangleCount = 2;
    assert(!CL_DecalsPick(&pick, &sticker));
    assert(!CL_DecalsCopyOpposite(&sticker));

    triangles[0] = (paintshopTriangle_t){{{0,20,0},{1,20,0},{0,20,1}}, {0,1,0}, {{0,0},{1,0},{0,1}}, 0};
    triangles[1] = (paintshopTriangle_t){{{0,-21,0},{1,-21,0},{0,-21,1}}, {0,-1,0}, {{0,0},{1,0},{0,1}}, 1};
    sticker = (paintshopSticker_t){7, 0, 16383, 16383, 120, 35};
    assert(CL_DecalsCopyOpposite(&sticker) == -1);
    assert(sticker.triangle == 1 && sticker.u == 16383 && sticker.v == 16383);
    assert(sticker.item == 7 && sticker.size == 120 && sticker.rotation == -35);
    assert(CL_DecalsCopyOpposite(&sticker) == 1 && sticker.triangle == 0 && sticker.rotation == 35);
    triangles[1].layer = 0;
    assert(CL_DecalsCopyOpposite(&sticker) == PAINTSHOP_OPPOSITE_SHARED_ATLAS);
    assert(sticker.triangle == 0 && sticker.rotation == 35);
    triangles[1].layer = 1;
    triangles[2] = triangles[1];
    triangles[2].layer = -1;
    for (int i = 0; i < 3; i++) triangles[2].xyz[i][1] = -22;
    triangleCount = 3;
    assert(!CL_DecalsCopyOpposite(&sticker) && sticker.triangle == 0);

    memset(layer, 255, sizeof(layer));
    memset(applied, 0, sizeof(applied));
    memset(image, 0, sizeof(image));
    for (int i = 3; i < sizeof(image); i += 4) image[i] = 128;
    CL_DecalsTriangle(layer, image, &body, origin, body.normal, right, up, 1, qfalse);
    assert(layer[target] == 127 && layer[target + 3] == 255);
    CL_DecalsTriangle(layer, image, &body, origin, body.normal, right, up, 1, qfalse);
    assert(layer[target] == 127);
    assert(layer[(500 * PAINTSHOP_SIZE + 500) * 4] == 255);

    memset(image, 0, sizeof(image));
    for (int y = 0; y < DECAL_TEXTURE_SIZE; y++)
        for (int x = 0; x < DECAL_TEXTURE_SIZE / 2; x++)
            image[(y * DECAL_TEXTURE_SIZE + x) * 4 + 3] = 255;
    memset(layer, 255, sizeof(layer));
    memset(applied, 0, sizeof(applied));
    CL_DecalsTriangle(layer, image, &body, origin, body.normal, right, up, 1, qfalse);
    assert(layer[target - 64 * 4] == 0 && layer[target + 64 * 4] == 255);
    memset(layer, 255, sizeof(layer));
    memset(applied, 0, sizeof(applied));
    CL_DecalsTriangle(layer, image, &body, origin, body.normal, right, up, 1, qtrue);
    assert(layer[target - 64 * 4] == 255 && layer[target + 64 * 4] == 0);
}
"""
    run_harness(harness)


def test_livery_keeps_legacy_data_and_round_trips_mirrored_artwork():
    source = (CLIENT / "cl_paintshop.c").read_text()
    start = source.index("static int CL_PaintshopDesignText(")
    end = source.index("qboolean CL_PaintshopEncodeGallery(", start)
    harness = r"""
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../qcommon/paintshop.h"
#include "../qcommon/paintshop_gallery.h"
typedef unsigned char byte;
typedef int qboolean;
#define qtrue 1
#define qfalse 0
#define Com_sprintf snprintf
#define Com_Memset memset
#define Q_strncpyz(out, in, size) snprintf(out, size, "%s", in)
static const char *CL_DecalsStickerId(int item) { return item == 0 ? "logo" : "arrow"; }
static int CL_DecalsFindSticker(const char *id) {
    if (!strcmp(id, "logo")) return 0;
    return !strcmp(id, "arrow") ? 1 : -1;
}
static char *COM_Parse(char **cursor) {
    char *start = *cursor + strspn(*cursor, " \n");
    char *end = start + strcspn(start, " \n");
    *cursor = *end ? end + 1 : end;
    *end = 0;
    return start;
}
""" + source[start:end] + r"""
int main(void) {
    char legacy[] = "paintshop1 1 2 -1 0 0 - 2\nlogo 5 0 0 100 40\narrow 6 0 0 100 -40\n";
    char output[256];
    char invalid[] = "paintshop2 1 2 -1 0 0 - 2 4\nlogo 5 0 0 100 40\narrow 6 0 0 100 -40\n";
    char plain[] = "paintshop1 1 2 -1 2 1 007 0";
    paintshopRecipe_t recipe, saved;
    assert(CL_PaintshopParseDesign(legacy, &recipe));
    assert(!recipe.flippedStickers && recipe.stickers[1].rotation == -40);
    assert(CL_PaintshopDesignText(&recipe, output, sizeof(output)));
    assert(!strcmp(output, "paintshop1 1 2 -1 0 0 - 2\nlogo 5 0 0 100 40\narrow 6 0 0 100 -40\n"));
    recipe.flippedStickers = 2;
    assert(CL_PaintshopDesignText(&recipe, output, sizeof(output)));
    assert(CL_PaintshopParseDesign(output, &saved));
    assert(saved.flippedStickers == 2 && saved.stickers[1].item == 1);
    assert(!CL_PaintshopParseDesign(invalid, &saved));
    assert(CL_PaintshopParseDesign(plain, &saved));
    assert(saved.stickerCount == 0 && !strcmp(saved.number, "007") && saved.numberPosition == 1);
    /* paintshop3: the mask always, then the finish; a solid paint keeps the old text */
    recipe.flippedStickers = 0;
    recipe.finish = PAINTSHOP_FINISH_PEARL;
    assert(CL_PaintshopDesignText(&recipe, output, sizeof(output)));
    assert(!strncmp(output, "paintshop3 1 2 -1 0 0 - 2 0 2\n", 30));
    assert(CL_PaintshopParseDesign(output, &saved) && saved.finish == PAINTSHOP_FINISH_PEARL && !saved.flippedStickers);
    {
        char badFinish[] = "paintshop3 1 2 -1 0 0 - 0 0 3";
        char solidV3[] = "paintshop3 1 2 -1 0 0 - 0 0 0";
        assert(!CL_PaintshopParseDesign(badFinish, &saved));
        assert(!CL_PaintshopParseDesign(solidV3, &saved));
    }
    /* QVM structures have word-aligned strides, including gallery rows. */
    assert(sizeof(galleryEntry_t) % 4 == 0 && sizeof(galleryPage_t) % 4 == 0);
}
"""
    run_harness(harness)


def run_harness(harness):
    compiler = shutil.which("gcc") or "C:/msys64/mingw64/bin/gcc.exe"
    with tempfile.TemporaryDirectory(dir=ROOT / "tests") as directory:
        source_path = pathlib.Path(directory) / "paint.c"
        binary = pathlib.Path(directory) / "paint.exe"
        source_path.write_text(harness)
        subprocess.run([compiler, "-I" + str(CLIENT), str(source_path), "-o", str(binary), "-lm"], check=True)
        subprocess.run([str(binary)], check=True, timeout=5)
