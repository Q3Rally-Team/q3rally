/*
 * Local Q3Rally Paintshop. Distributed under GPL-2.0-or-later.
 */
#ifndef Q3RALLY_PAINTSHOP_H
#define Q3RALLY_PAINTSHOP_H

#define PAINTSHOP_SIZE 512
#define PAINTSHOP_DESIGN_BYTES 2048
#define PAINTSHOP_LAYERS 4
#define PAINTSHOP_PREVIEW_IMAGE "menu/paintshop/live_%d.tga"
#define PAINTSHOP_KEY_SIZE 32
#define PAINTSHOP_KEY_PREFIX "paintshop_"
#define PAINTSHOP_PANEL_KEY_PREFIX "livery_"
#define PAINTSHOP_NUMBER_KEY_PREFIX "race_"
#define PAINTSHOP_DESIGN_KEY_PREFIX "design_"
#define PAINTSHOP_MAX_STICKERS 16
#define PAINTSHOP_STICKER_BARY_MAX 65535
#define PAINTSHOP_STICKER_DEFAULT_SIZE 100
#define PAINTSHOP_STICKER_MIN_SIZE 25
#define PAINTSHOP_STICKER_MAX_SIZE 200
#define PAINTSHOP_NUMBER_DIGITS 3
#define PAINTSHOP_COLOR_KEY_DIGITS 5
#define PAINTSHOP_COLOR_KEY_FACTORY 0x1000000
#define PAINTSHOP_FACTORY_COLOR (-1)

typedef enum {
    PAINTSHOP_AVAILABLE,
    PAINTSHOP_PREVIEW,
    PAINTSHOP_SAVE,
    PAINTSHOP_NUMBER_POSITIONS,
    PAINTSHOP_LOAD_DESIGN,
    PAINTSHOP_FACTORY_BODY	/* paint = a factory paint: its body color into recipe->color[PAINTSHOP_BODY_COLOR] */
} paintshopAction_t;

typedef enum {
    PAINTSHOP_NO_STRIPES,
    PAINTSHOP_SINGLE_STRIPE,
    PAINTSHOP_TWIN_STRIPES
} paintshopStripes_t;

/* the finish of the paint (OpenGL2 draws the flakes, RB_CarFlakesPass). It
 * rides in the keys' stripes digit (stripes + 3 * finish), so the keys of a
 * solid paint stay as they were */
typedef enum {
    PAINTSHOP_FINISH_SOLID,
    PAINTSHOP_FINISH_METALLIC,
    PAINTSHOP_FINISH_PEARL,
    PAINTSHOP_FINISH_COUNT
} paintshopFinish_t;

#define PAINTSHOP_STRIPE_STYLES 3	/* stripes digit = stripes + PAINTSHOP_STRIPE_STYLES * finish */

typedef enum {
    PAINTSHOP_UNAVAILABLE,
    PAINTSHOP_BODY_ONLY,
    PAINTSHOP_ROOF,
    PAINTSHOP_HOOD
} paintshopPanelType_t;

typedef enum {
    PAINTSHOP_BODY_COLOR,
    PAINTSHOP_STRIPE_COLOR,
    PAINTSHOP_PANEL_COLOR,
    PAINTSHOP_COLOR_COUNT
} paintshopColor_t;

typedef enum {
    PAINTSHOP_NUMBER_HOOD,
    PAINTSHOP_NUMBER_ROOF,
    PAINTSHOP_NUMBER_REAR,
    PAINTSHOP_NUMBER_POSITION_COUNT
} paintshopNumberPosition_t;

typedef struct {
    int item, triangle, u, v;
    int size, rotation;
} paintshopSticker_t;

typedef enum {
    PAINTSHOP_OPPOSITE_NEGATIVE = -1,
    PAINTSHOP_OPPOSITE_NONE,
    PAINTSHOP_OPPOSITE_POSITIVE,
    PAINTSHOP_OPPOSITE_SHARED_ATLAS
} paintshopOppositeResult_t;

typedef struct {
    float origin[3], direction[3];
} paintshopPick_t;

/* trap_PaintshopSticker: which sticker of a design is under the cursor, and
 * where a sticker sits on the car (for the selection outline) */
typedef enum {
    PAINTSHOP_STICKER_AT,		/* returns the topmost sticker under pick, or -1 */
    PAINTSHOP_STICKER_FRAME,	/* fills frame for recipe->stickers[index], returns 1 */
    PAINTSHOP_PAINT_AT			/* the pipette: the color under pick as 0xRRGGBB (the recipe's color
                                   where its paint is, else the texel), -1 for none */
} paintshopStickerQuery_t;

typedef struct {
    float origin[3], normal[3];
    float right[3], up[3];		/* half the sticker's width and height, in model units */
} paintshopStickerFrame_t;

typedef struct {
    int color[PAINTSHOP_COLOR_COUNT];
    int stripes;
    char number[PAINTSHOP_NUMBER_DIGITS + 1];
    int numberPosition;
    int stickerCount;
    paintshopSticker_t stickers[PAINTSHOP_MAX_STICKERS];
    unsigned flippedStickers;
    int finish;					/* paintshopFinish_t */
} paintshopRecipe_t;

#endif
