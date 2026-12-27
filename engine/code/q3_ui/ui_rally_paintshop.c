/*
 * Local Q3Rally Paintshop. Distributed under GPL-2.0-or-later.
 */

#include "ui_local.h"
#include "../qcommon/paintshop.h"
#include "../game/garage_unlocks.h"
#include "../qcommon/paintshop_stickers.h"
#include "ui_rally_frontpage.h"
#include "ui_rally_library.h"
#include "ui_rally_paintshop.h"
#include "ui_rally_paintshop_gallery.h"
#include "../qcommon/paintshop_gallery.h"

static const int palette[] = {
	0xe7e4dc, 0x777a84, 0x25242a, 0x9a6d4e, 0xffc333, 0xff681f,
	0xcc253b, 0xa54280, 0x6546c2, 0x305fdb, 0x1b9ca1, 0x36a15f
};
/* rim paints: the metal tones first */
static const int rimPalette[] = {
	0xc0c2c6, 0x8c9096, 0x4a4d52, 0x1c1d20, 0xe9e7e1, 0xb8862a,
	0x8a5a32, 0xb01818, 0xff681f, 0xe0b020, 0x2e7d4f, 0x1f4fb0
};
static const char *const stripeNames[] = { "Off", "Single", "Twin" };
static const char *const toolNames[] = { "Body", "Stripes" };
static const char *const panelStyles[] = { "Factory color", "Custom color" };
static const char *const finishNames[] = { "Solid", "Metallic", "Pearl" };	/* paintshopFinish_t */
static const char *const positionNames[] = { "Hood", "Roof", "Rear" };
static const char copyOppositeLabel[] = "Copy to opposite side";
static const char mirrorArtworkLabel[] = "Mirror artwork";

enum { PAINTSHOP_TOOL_NUMBER = PAINTSHOP_COLOR_COUNT, PAINTSHOP_TOOL_STICKERS, PAINTSHOP_TOOL_RIMS, PAINTSHOP_TOOL_TYRES, PAINTSHOP_TOOL_COUNT };
/* what the rim tool paints */
enum { PAINTSHOP_RIM_SPOKES, PAINTSHOP_RIM_LIP, PAINTSHOP_RIM_CALIPER, PAINTSHOP_RIM_PART_COUNT };
static const char *const rimPartNames[PAINTSHOP_RIM_PART_COUNT] = { "Rim", "Lip", "Calipers" };
#define PAINTSHOP_POLISHED_LIP	0xd8d9dc	/* how an unpainted lip shows in the color field */
#define PAINTSHOP_STICKER_PAGE_SIZE 8
#define PAINTSHOP_UNDO 32
#define PAINTSHOP_MOVE_MSEC 40		/* a dragged sticker is repainted at most this often */

/* changes of one kind in a row become one undo step */
enum { PAINTSHOP_STEP_NONE, PAINTSHOP_STEP_SIZE, PAINTSHOP_STEP_ROTATION, PAINTSHOP_STEP_NUMBER };

typedef struct {
	wsRect_t previous, next;
	float textX, textY;
} paintshopStepRow_t;

typedef struct {
	int category, page, pages;
	int pending, selected;
	int items[PAINTSHOP_STICKER_PAGE_SIZE];
	wsRect_t thumbnails[PAINTSHOP_STICKER_PAGE_SIZE], remove, reset, copyOpposite, mirrorArtwork;
	paintshopStepRow_t categoryControl, pageControl, stickerControl, sizeControl, rotationControl;
} paintshopStickerUI_t;

static struct {
	menuframework_s menu;
	profile_favorite_car_t setup;
	paintshopSave_t save;
	playerInfo_t car;
	char label[24], vehicleName[64], saveLabel[24], status[96], hex[7];
	paintshopRecipe_t recipe;
	paintshopPanelType_t panel;
	int tool, numberPositions;
	int lastPanelColor, hexLength;
	qboolean editing, replaceNumber, repaint, ready, dragging;
	float yaw, elevation, distance, pointerX, pointerY;
	float downX, downY;		/* where the left button went down on the car */
	qboolean moved;			/* ... and whether it was dragged since (a drag turns the view, a click places) */
	paintshopRecipe_t initial;	/* the design as it was opened or last saved */
	qboolean confirm;		/* the unsaved-changes question is open */
	libraryDialog_t dialog;
	/* a sticker dragged on the car: the grab point's offset from its anchor on the screen */
	qboolean grab;
	float grabDX, grabDY, movedX, movedY;
	int movedTime, hover;
	float hoverX, hoverY;
	/* undo: what the design was before each change */
	paintshopRecipe_t undo[PAINTSHOP_UNDO], redo[PAINTSHOP_UNDO], committed;
	int undoCount, redoCount, step, lastStep, stepTime;
	wsRect_t undoButton, redoButton;
	wsRect_t sticky;		/* the Save row pinned to the bottom of the screen, when it is */
	/* the color picker: saturation/value square, hue bar, pipette */
	float hue, sat, val;
	int hsvColor, pickDrag, pickTime;
	qboolean pipette;
	wsRect_t svBox, hueBar, sample, pipetteButton;
	/* the design's own name, kept with the paint key when it is saved */
	char designName[GALLERY_NAME_SIZE], initialName[GALLERY_NAME_SIZE];
	qboolean editingName;
	wsRect_t nameField;
	float scroll, maxScroll;
	wsRect_t back, image, tools[PAINTSHOP_TOOL_COUNT], styles[4], swatch[ARRAY_LEN( palette )], field, commit;
	wsRect_t positions[PAINTSHOP_NUMBER_POSITION_COUNT], clearNumber, publish;
	paintshopStickerUI_t stickers;
	/* the rims: the design comes from the bay, the Paintshop paints it and picks
	 * its finish, lip and caliper colours and the tyres (rally_wheels.h); none of
	 * that is part of the paint key, it goes into the bay's rim string */
	rallyRim_t rim, initialRim, committedRim;
	rallyRim_t undoRim[PAINTSHOP_UNDO], redoRim[PAINTSHOP_UNDO];
	int rimPart;
	wsRect_t rimParts[PAINTSHOP_RIM_PART_COUNT], rimFactory;
	wsRect_t rimSizes[RALLY_RIM_SIZE_COUNT];	/* the tyres tool: 17" to 20" */
	char lockNote[160];		/* what opening reset to the factory setting, shown once the paint is in */
} shop;

static qboolean Paintshop_PlaceSticker( float x, float y );
static qboolean Paintshop_Dirty( void );
static qboolean Paintshop_SameRecipe( const paintshopRecipe_t *a, const paintshopRecipe_t *b );
static void Paintshop_Commit( void );

/* the color the current tool edits */
static int Paintshop_ToolColor( void ) {
	if ( shop.tool == PAINTSHOP_TOOL_RIMS ) {
		if ( shop.rimPart == PAINTSHOP_RIM_LIP ) return shop.rim.lip >= 0 ? shop.rim.lip : PAINTSHOP_POLISHED_LIP;
		if ( shop.rimPart == PAINTSHOP_RIM_CALIPER ) return shop.rim.caliper >= 0 ? shop.rim.caliper : RALLY_DEFAULT_CALIPER;
		return shop.rim.color;
	}
	return shop.recipe.color[shop.tool];
}

static int Paintshop_PaletteColor( int i ) {
	return shop.tool == PAINTSHOP_TOOL_RIMS ? rimPalette[i] : palette[i];
}

/* the profile rank locks (garage_unlocks.h): qtrue and a note in the status
 * line when the profile has not reached the rank yet */
static qboolean Paintshop_Locked( int rank, const char *what ) {
	if ( UI_RankUnlocked( rank ) ) return qfalse;
	Q_strncpyz( shop.status, va( "%s at %s.", what, UI_Profile_RankName( rank ) ), sizeof( shop.status ) );
	return qtrue;
}

static int Paintshop_PartRank( int part ) {
	return part == PAINTSHOP_RIM_LIP ? GARAGE_RANK_LIP_COLOR : part == PAINTSHOP_RIM_CALIPER ? GARAGE_RANK_CALIPER_COLOR : 0;
}

/* the car in the booth shows the rims at once, no repaint needed */
static void Paintshop_ShowRims( void ) {
	char rim[MAX_QPATH];
	rallyWheel_t wheel;

	Rally_ComposeRimEx( &shop.rim, rim, sizeof( rim ) );
	if ( Rally_RegisterWheel( rim, shop.setup.model, &wheel ) ) shop.car.wheel3d = wheel;
}

static int Paintshop_HexDigit( int c ) {
	if ( c >= '0' && c <= '9' ) return c - '0';
	if ( c >= 'a' && c <= 'f' ) return c - 'a' + 10;
	if ( c >= 'A' && c <= 'F' ) return c - 'A' + 10;
	return -1;
}

static qboolean Paintshop_ReadNumberRecipe( const char *key, paintshopRecipe_t *recipe ) {
	int color, i, value, digit;
	size_t length = strlen( key );
	const int header = PAINTSHOP_COLOR_COUNT * PAINTSHOP_COLOR_KEY_DIGITS + 2;

	if ( length <= header || length > header + PAINTSHOP_NUMBER_DIGITS ) return qfalse;
	for ( color = 0; color < PAINTSHOP_COLOR_COUNT; color++ ) {
		value = 0;
		for ( i = 0; i < PAINTSHOP_COLOR_KEY_DIGITS; i++, key++ ) {
			if ( *key >= '0' && *key <= '9' ) digit = *key - '0';
			else if ( *key >= 'a' && *key <= 'z' ) digit = *key - 'a' + 10;
			else return qfalse;
			value = value * 36 + digit;
		}
		if ( value > 0xffffff ) {
			if ( color != PAINTSHOP_PANEL_COLOR || value != PAINTSHOP_COLOR_KEY_FACTORY ) return qfalse;
			value = PAINTSHOP_FACTORY_COLOR;
		}
		recipe->color[color] = value;
	}
	/* the stripes digit also holds the finish */
	recipe->stripes = *key - '0';
	recipe->finish = recipe->stripes / PAINTSHOP_STRIPE_STYLES;
	recipe->stripes -= recipe->finish * PAINTSHOP_STRIPE_STYLES;
	key++;
	recipe->numberPosition = *key++ - '0';
	if ( recipe->stripes < PAINTSHOP_NO_STRIPES || recipe->stripes > PAINTSHOP_TWIN_STRIPES ||
	     recipe->finish < PAINTSHOP_FINISH_SOLID || recipe->finish >= PAINTSHOP_FINISH_COUNT ||
	     recipe->numberPosition < 0 || recipe->numberPosition >= PAINTSHOP_NUMBER_POSITION_COUNT ) return qfalse;
	for ( i = 0; key[i]; i++ ) {
		if ( key[i] < '0' || key[i] > '9' ) return qfalse;
		recipe->number[i] = key[i];
	}
	recipe->number[i] = '\0';
	return qtrue;
}

/* -------------------------------------------------------------------------
   Design names: paintshop/names.txt, "vehicle/paint<TAB>name" per line
   ------------------------------------------------------------------------- */

#define PAINTSHOP_NAMES_FILE "paintshop/names.txt"
#define PAINTSHOP_MAX_NAMES 256

static struct {
	qboolean loaded;
	int count;
	struct {
		char id[MAX_QPATH];
		char name[GALLERY_NAME_SIZE];
	} entry[PAINTSHOP_MAX_NAMES];
} designNames;

static void Paintshop_LoadNames( void ) {
	static char text[PAINTSHOP_MAX_NAMES * ( MAX_QPATH + GALLERY_NAME_SIZE + 2 )];
	fileHandle_t file;
	char *line, *next;
	int length;

	if ( designNames.loaded ) return;
	designNames.loaded = qtrue;
	designNames.count = 0;
	length = trap_FS_FOpenFile( PAINTSHOP_NAMES_FILE, &file, FS_READ );
	if ( length <= 0 ) {
		if ( length == 0 ) trap_FS_FCloseFile( file );
		return;
	}
	if ( length >= sizeof( text ) ) length = sizeof( text ) - 1;
	trap_FS_Read( text, length, file );
	trap_FS_FCloseFile( file );
	text[length] = '\0';
	for ( line = text; *line && designNames.count < PAINTSHOP_MAX_NAMES; line = next ) {
		char *tab, *end = strchr( line, '\n' );
		next = end ? end + 1 : line + strlen( line );
		if ( end ) *end = '\0';
		if ( end && end > line && end[-1] == '\r' ) end[-1] = '\0';
		tab = strchr( line, '\t' );
		if ( !tab || tab == line || !tab[1] ) continue;
		*tab = '\0';
		Q_strncpyz( designNames.entry[designNames.count].id, line, MAX_QPATH );
		Q_strncpyz( designNames.entry[designNames.count].name, tab + 1, GALLERY_NAME_SIZE );
		designNames.count++;
	}
}

static int Paintshop_FindName( const char *id ) {
	int i;
	for ( i = 0; i < designNames.count; i++ ) {
		if ( !Q_stricmp( designNames.entry[i].id, id ) ) return i;
	}
	return -1;
}

const char *UI_PaintshopDesignName( const char *vehicle, const char *paint ) {
	int i;

	if ( !vehicle || !paint ) return NULL;
	Paintshop_LoadNames();
	i = Paintshop_FindName( va( "%s/%s", vehicle, paint ) );
	return i >= 0 ? designNames.entry[i].name : NULL;
}

void UI_PaintshopSetDesignName( const char *vehicle, const char *paint, const char *name ) {
	char id[MAX_QPATH], clean[GALLERY_NAME_SIZE];
	fileHandle_t file;
	int i, length = 0;

	if ( !vehicle || !paint || !paint[0] ) return;
	Paintshop_LoadNames();
	/* one line each: no tabs or line breaks, no spaces at the ends */
	for ( ; name && *name && length < GALLERY_NAME_SIZE - 1; name++ ) {
		if ( (unsigned char)*name < ' ' || *name == 127 ) continue;
		if ( *name == ' ' && !length ) continue;
		clean[length++] = *name;
	}
	while ( length && clean[length - 1] == ' ' ) length--;
	clean[length] = '\0';
	Com_sprintf( id, sizeof( id ), "%s/%s", vehicle, paint );
	i = Paintshop_FindName( id );
	if ( i >= 0 && !strcmp( designNames.entry[i].name, clean ) ) return;
	if ( !clean[0] ) {
		if ( i < 0 ) return;
		designNames.entry[i] = designNames.entry[--designNames.count];
	} else {
		if ( i < 0 ) {
			if ( designNames.count >= PAINTSHOP_MAX_NAMES ) return;
			i = designNames.count++;
			Q_strncpyz( designNames.entry[i].id, id, MAX_QPATH );
		}
		Q_strncpyz( designNames.entry[i].name, clean, GALLERY_NAME_SIZE );
	}
	if ( trap_FS_FOpenFile( PAINTSHOP_NAMES_FILE, &file, FS_WRITE ) < 0 ) return;
	for ( i = 0; i < designNames.count; i++ ) {
		const char *line = va( "%s\t%s\n", designNames.entry[i].id, designNames.entry[i].name );
		trap_FS_Write( line, strlen( line ), file );
	}
	trap_FS_FCloseFile( file );
}

/* a paint the Paintshop made (a recipe key or a design with stickers) */
qboolean UI_PaintshopCustomPaint( const char *paint ) {
	paintshopRecipe_t recipe;
	return UI_PaintshopRecipe( paint, &recipe ) ||
	       !Q_strncmp( paint, PAINTSHOP_DESIGN_KEY_PREFIX, sizeof( PAINTSHOP_DESIGN_KEY_PREFIX ) - 1 );
}

qboolean UI_PaintshopRecipe( const char *paint, paintshopRecipe_t *recipe ) {
	paintshopRecipe_t parsed;
	int prefix = sizeof( PAINTSHOP_KEY_PREFIX ) - 1;
	int colors = PAINTSHOP_PANEL_COLOR;
	int color, i, digit;
	const int numberPrefix = sizeof( PAINTSHOP_NUMBER_KEY_PREFIX ) - 1;

	memset( &parsed, 0, sizeof( parsed ) );
	if ( !Q_strncmp( paint, PAINTSHOP_NUMBER_KEY_PREFIX, numberPrefix ) ) {
		if ( !Paintshop_ReadNumberRecipe( paint + numberPrefix, &parsed ) ) return qfalse;
		*recipe = parsed;
		return qtrue;
	}
	if ( Q_strncmp( paint, PAINTSHOP_KEY_PREFIX, prefix ) ) {
		prefix = sizeof( PAINTSHOP_PANEL_KEY_PREFIX ) - 1;
		if ( Q_strncmp( paint, PAINTSHOP_PANEL_KEY_PREFIX, prefix ) ) return qfalse;
		colors = PAINTSHOP_COLOR_COUNT;
	}
	paint += prefix;
	if ( strlen( paint ) != colors * 6 + 1 ) return qfalse;
	parsed.color[PAINTSHOP_PANEL_COLOR] = PAINTSHOP_FACTORY_COLOR;
	for ( color = 0; color < colors; color++ ) {
		int rgb = 0;
		for ( i = 0; i < 6; i++ ) {
			digit = Paintshop_HexDigit( *paint++ );
			if ( digit < 0 ) return qfalse;
			rgb = rgb * 16 + digit;
		}
		parsed.color[color] = rgb;
	}
	/* the stripes digit also holds the finish */
	parsed.stripes = *paint - '0';
	if ( parsed.stripes < 0 || parsed.stripes >= PAINTSHOP_STRIPE_STYLES * PAINTSHOP_FINISH_COUNT ) return qfalse;
	parsed.finish = parsed.stripes / PAINTSHOP_STRIPE_STYLES;
	parsed.stripes -= parsed.finish * PAINTSHOP_STRIPE_STYLES;
	*recipe = parsed;
	return qtrue;
}

static void Paintshop_Color( int hex, vec4_t color ) {
	color[0] = ( ( hex >> 16 ) & 255 ) / 255.0f;
	color[1] = ( ( hex >> 8 ) & 255 ) / 255.0f;
	color[2] = ( hex & 255 ) / 255.0f;
	color[3] = 1.0f;
}

/* -------------------------------------------------------------------------
   The color picker
   ------------------------------------------------------------------------- */

enum { PAINTSHOP_PICK_NONE, PAINTSHOP_PICK_SQUARE, PAINTSHOP_PICK_HUE };

static void Paintshop_ToHSV( int rgb, float *h, float *s, float *v ) {
	float r = ( ( rgb >> 16 ) & 255 ) / 255.0f, g = ( ( rgb >> 8 ) & 255 ) / 255.0f, b = ( rgb & 255 ) / 255.0f;
	float max = MAX( r, MAX( g, b ) ), min = MIN( r, MIN( g, b ) ), d = max - min;

	*v = max;
	*s = max > 0.0f ? d / max : 0.0f;
	if ( d <= 0.0f ) return;		/* grey: the hue stays where it was */
	if ( max == r ) *h = ( g - b ) / d / 6.0f;
	else if ( max == g ) *h = ( ( b - r ) / d + 2.0f ) / 6.0f;
	else *h = ( ( r - g ) / d + 4.0f ) / 6.0f;
	if ( *h < 0.0f ) *h += 1.0f;
}

static int Paintshop_FromHSV( float h, float s, float v ) {
	float f, p, q, t, r, g, b;
	int i;

	h = ( h >= 1.0f ? 0.0f : h ) * 6.0f;
	i = (int)h;
	f = h - i;
	p = v * ( 1.0f - s );
	q = v * ( 1.0f - s * f );
	t = v * ( 1.0f - s * ( 1.0f - f ) );
	switch ( i ) {
	case 0: r = v; g = t; b = p; break;
	case 1: r = q; g = v; b = p; break;
	case 2: r = p; g = v; b = t; break;
	case 3: r = p; g = q; b = v; break;
	case 4: r = t; g = p; b = v; break;
	default: r = v; g = p; b = q; break;
	}
	return ( (int)( r * 255.0f + 0.5f ) << 16 ) | ( (int)( g * 255.0f + 0.5f ) << 8 ) | (int)( b * 255.0f + 0.5f );
}

static void Paintshop_Outline( float x, float y, float w, float h, float thickness, const float *color ) {
	WS_FillRect( x, y, w, thickness, color );
	WS_FillRect( x, y + h - thickness, w, thickness, color );
	WS_FillRect( x, y + thickness, thickness, h - 2.0f * thickness, color );
	WS_FillRect( x + w - thickness, y + thickness, thickness, h - 2.0f * thickness, color );
}

static void Paintshop_DrawPicker( void ) {
	static const vec4_t black = { 0.0f, 0.0f, 0.0f, 1.0f }, dark = { 0.0f, 0.0f, 0.0f, 0.75f };
	const wsRect_t *sv = &shop.svBox, *bar = &shop.hueBar;
	qhandle_t rampH = trap_R_RegisterShaderNoMip( "menu/ui/web_ramp_h" );
	qhandle_t rampV = trap_R_RegisterShaderNoMip( "menu/ui/web_ramp_v" );
	qhandle_t hueArt = trap_R_RegisterShaderNoMip( "menu/ui/web_hue" );
	const float inset = 0.5f / 256.0f;
	vec4_t pure, current;
	float mx, my;

	/* the square: the pure hue, white over it to the left, black to the bottom */
	Paintshop_Color( Paintshop_FromHSV( shop.hue, 1.0f, 1.0f ), pure );
	Paintshop_Outline( sv->x - 1.0f, sv->y - 1.0f, sv->w + 2.0f, sv->h + 2.0f, 1.0f, wsLine );
	WS_FillRect( sv->x, sv->y, sv->w, sv->h, pure );
	trap_R_SetColor( NULL );
	trap_R_DrawStretchPic( sv->x, sv->y, sv->w, sv->h, inset, 0.0f, 1.0f - inset, 1.0f, rampH );
	trap_R_SetColor( black );
	trap_R_DrawStretchPic( sv->x, sv->y, sv->w, sv->h, 0.0f, inset, 1.0f, 1.0f - inset, rampV );
	trap_R_SetColor( NULL );
	mx = sv->x + shop.sat * sv->w;
	my = sv->y + ( 1.0f - shop.val ) * sv->h;
	Paintshop_Outline( mx - 7.0f, my - 7.0f, 14.0f, 14.0f, 1.0f, dark );
	Paintshop_Outline( mx - 6.0f, my - 6.0f, 12.0f, 12.0f, 2.0f, wsWhite );

	Paintshop_Outline( bar->x - 1.0f, bar->y - 1.0f, bar->w + 2.0f, bar->h + 2.0f, 1.0f, wsLine );
	trap_R_DrawStretchPic( bar->x, bar->y, bar->w, bar->h, inset, 0.0f, 1.0f - inset, 1.0f, hueArt );
	mx = bar->x + shop.hue * bar->w;
	Paintshop_Outline( mx - 3.0f, bar->y - 4.0f, 6.0f, bar->h + 8.0f, 1.0f, dark );
	Paintshop_Outline( mx - 2.0f, bar->y - 3.0f, 4.0f, bar->h + 6.0f, 2.0f, wsWhite );

	Paintshop_Color( Paintshop_ToolColor(), current );
	Paintshop_Outline( shop.sample.x, shop.sample.y, shop.sample.w, shop.sample.h, 1.0f, wsLine );
	WS_FillRect( shop.sample.x + 1.0f, shop.sample.y + 1.0f, shop.sample.w - 2.0f, shop.sample.h - 2.0f, current );
	WS_DrawButton( &shop.pipetteButton, "Pipette", !shop.pipette, qfalse );
}

static void Paintshop_ChooseColor( int color );

/* the square or the bar under the mouse sets the color; while dragging the
 * car is repainted at most every 40 ms, the last position always */
static void Paintshop_PickerMove( float x, float y, qboolean last ) {
	int color;

	if ( shop.pickDrag == PAINTSHOP_PICK_SQUARE ) {
		shop.sat = WS_Clamp( 0.0f, ( x - shop.svBox.x ) / shop.svBox.w, 1.0f );
		shop.val = WS_Clamp( 0.0f, 1.0f - ( y - shop.svBox.y ) / shop.svBox.h, 1.0f );
	} else if ( shop.pickDrag == PAINTSHOP_PICK_HUE ) {
		shop.hue = WS_Clamp( 0.0f, ( x - shop.hueBar.x ) / shop.hueBar.w, 0.999f );
	} else return;
	color = Paintshop_FromHSV( shop.hue, shop.sat, shop.val );
	shop.hsvColor = color;
	if ( color == Paintshop_ToolColor() || ( !last && uis.realtime - shop.pickTime < 40 ) ) return;
	shop.pickTime = uis.realtime;
	Paintshop_ChooseColor( color );
	shop.hsvColor = color;
}

static void Paintshop_PickerDrag( void ) {
	float x, y;

	if ( !shop.pickDrag ) return;
	Library_Cursor( &x, &y );
	Paintshop_PickerMove( x, y, !trap_Key_IsDown( K_MOUSE1 ) );
	if ( !trap_Key_IsDown( K_MOUSE1 ) ) {
		shop.pickDrag = PAINTSHOP_PICK_NONE;
		Paintshop_Commit();
	}
}

/* the pipette: the color of the car under the mouse */
static void Paintshop_Pipette( float x, float y ) {
	paintshopPick_t pick;
	int color = -1;

	if ( UI_PickVehicleView( shop.image.x, shop.image.y, shop.image.w, shop.image.h, &shop.car,
	                         shop.yaw, shop.elevation, shop.distance, x, y, &pick ) ) {
		color = trap_PaintshopSticker( PAINTSHOP_PAINT_AT, shop.setup.model, &pick, &shop.recipe, 0, NULL );
	}
	if ( color < 0 ) {
		Q_strncpyz( shop.status, "The pipette found no paint there. Click the car.", sizeof( shop.status ) );
		return;
	}
	Paintshop_ChooseColor( color );
	shop.pipette = qfalse;
	shop.status[0] = '\0';
}

static void Paintshop_Refresh( void ) {
	qhandle_t skin;

	if ( !shop.repaint ) return;
	shop.repaint = qfalse;
	skin = trap_Paintshop( PAINTSHOP_PREVIEW, shop.setup.model, &shop.recipe, NULL );
	shop.ready = skin != 0 && shop.car.bodyModel != 0;
	if ( shop.ready ) {
		shop.car.bodySkin = skin;
		Q_strncpyz( shop.status, shop.lockNote, sizeof( shop.status ) );
		shop.lockNote[0] = '\0';
	} else {
		Q_strncpyz( shop.status, "The paint preview could not be loaded.", sizeof( shop.status ) );
	}
}

static void Paintshop_Rect( wsRect_t *rect, float x, float y, float w, float h ) {
	rect->x = x;
	rect->y = y;
	rect->w = w;
	rect->h = h;
}

static void Paintshop_Drag( void ) {
	float x, y;

	if ( !shop.dragging ) return;
	Library_Cursor( &x, &y );
	if ( !trap_Key_IsDown( K_MOUSE1 ) ) {
		shop.dragging = qfalse;
		if ( shop.grab ) {
			/* a dragged sticker lands where it was let go */
			shop.grab = qfalse;
			if ( shop.moved && ( x != shop.movedX || y != shop.movedY ) ) Paintshop_PlaceSticker( x + shop.grabDX, y + shop.grabDY );
			Paintshop_Commit();
			return;
		}
		/* a click without a drag on the car places (or moves) the sticker */
		if ( !shop.moved && shop.tool == PAINTSHOP_TOOL_STICKERS ) Paintshop_PlaceSticker( shop.downX, shop.downY );
		Paintshop_Commit();
		return;
	}
	if ( fabs( x - shop.downX ) > 4.0f || fabs( y - shop.downY ) > 4.0f ) shop.moved = qtrue;
	if ( !shop.moved ) return;
	if ( shop.grab ) {
		if ( ( x != shop.movedX || y != shop.movedY ) && uis.realtime - shop.movedTime >= PAINTSHOP_MOVE_MSEC ) {
			shop.movedX = x;
			shop.movedY = y;
			shop.movedTime = uis.realtime;
			Paintshop_PlaceSticker( x + shop.grabDX, y + shop.grabDY );
		}
		return;
	}
	shop.yaw = AngleNormalize360( shop.yaw + ( x - shop.pointerX ) * 360.0f / shop.image.h );
	shop.elevation = WS_Clamp( WS_VIEW_MIN_ELEVATION, shop.elevation + ( y - shop.pointerY ) * 360.0f / shop.image.h,
	                           WS_VIEW_MAX_ELEVATION );
	shop.pointerX = x;
	shop.pointerY = y;
}

static const char *Paintshop_PanelLabel( void ) {
	return shop.panel == PAINTSHOP_HOOD ? "Hood" : "Roof";
}

static const char *Paintshop_ToolLabel( int tool ) {
	if ( tool == PAINTSHOP_TOOL_RIMS ) return "Rims";
	if ( tool == PAINTSHOP_TOOL_TYRES ) return "Tyres";
	if ( tool == PAINTSHOP_TOOL_NUMBER ) return "Number";
	if ( tool == PAINTSHOP_TOOL_STICKERS ) return "Stickers";
	if ( tool == PAINTSHOP_PANEL_COLOR ) return Paintshop_PanelLabel();
	return toolNames[tool];
}

static void Paintshop_StepRow( paintshopStepRow_t *row, float x, float y, float width ) {
	float h = WS_BUTTON_HEIGHT - 6.0f;

	Paintshop_Rect( &row->previous, x, y, h, h );
	Paintshop_Rect( &row->next, x + width - h, y, h, h );
	row->textX = x + h + 8.0f;
	row->textY = y + ( h - WS_BODY_LINE ) * 0.5f;
}

static float Paintshop_LayoutStickers( float x, float y, float width ) {
	paintshopStickerUI_t *ui = &shop.stickers;
	float gap = 8.0f, rowHeight = WS_BUTTON_HEIGHT + 2.0f;
	float tile = MIN( 120.0f, ( width - 3.0f * gap ) / 4.0f );
	int i, count = 0, visible = 0;

	Paintshop_StepRow( &ui->categoryControl, x, y, width );
	y += rowHeight;
	for ( i = 0; i < ARRAY_LEN( ui->items ); i++ ) ui->items[i] = -1;
	for ( i = 0; i < ARRAY_LEN( paintshopStickers ); i++ ) {
		if ( paintshopStickers[i].category != ui->category ) continue;
		if ( count / PAINTSHOP_STICKER_PAGE_SIZE == ui->page ) ui->items[visible++] = i;
		count++;
	}
	ui->pages = ( count + PAINTSHOP_STICKER_PAGE_SIZE - 1 ) / PAINTSHOP_STICKER_PAGE_SIZE;
	for ( i = 0; i < visible; i++ ) {
		Paintshop_Rect( &ui->thumbnails[i], x + ( i % 4 ) * ( tile + gap ), y + ( i / 4 ) * ( tile + gap ), tile, tile );
	}
	y += ( ( visible + 3 ) / 4 ) * ( tile + gap );
	memset( &ui->pageControl, 0, sizeof( ui->pageControl ) );
	if ( ui->pages > 1 ) {
		Paintshop_StepRow( &ui->pageControl, x, y, width );
		y += rowHeight;
	}
	ui->stickerControl.previous.w = ui->stickerControl.next.w = 0.0f;
	memset( &ui->reset, 0, sizeof( ui->reset ) );
	memset( &ui->remove, 0, sizeof( ui->remove ) );
	memset( &ui->copyOpposite, 0, sizeof( ui->copyOpposite ) );
	memset( &ui->mirrorArtwork, 0, sizeof( ui->mirrorArtwork ) );
	if ( shop.recipe.stickerCount ) {
		Paintshop_StepRow( &ui->stickerControl, x, y, width );
		y += rowHeight;
	}
	if ( ui->selected >= 0 ) {
		Paintshop_StepRow( &ui->sizeControl, x, y, width );
		y += rowHeight;
		Paintshop_StepRow( &ui->rotationControl, x, y, width );
		y += rowHeight;
		Paintshop_Rect( &ui->copyOpposite, x, y, WS_ButtonWidth( copyOppositeLabel ), WS_BUTTON_HEIGHT );
		y += WS_BUTTON_HEIGHT + gap;
		Paintshop_Rect( &ui->reset, x, y, WS_ButtonWidth( "Reset" ), WS_BUTTON_HEIGHT );
		Paintshop_Rect( &ui->remove, x + ui->reset.w + gap, y, WS_ButtonWidth( "Remove" ), WS_BUTTON_HEIGHT );
		if ( ui->reset.w + ui->remove.w + WS_ButtonWidth( mirrorArtworkLabel ) + 2.0f * gap <= width ) {
			Paintshop_Rect( &ui->mirrorArtwork, ui->remove.x + ui->remove.w + gap, y,
			                WS_ButtonWidth( mirrorArtworkLabel ), WS_BUTTON_HEIGHT );
		} else {
			y += WS_BUTTON_HEIGHT + gap;
			Paintshop_Rect( &ui->mirrorArtwork, x, y, WS_ButtonWidth( mirrorArtworkLabel ), WS_BUTTON_HEIGHT );
		}
		y += WS_BUTTON_HEIGHT + 12.0f;
	}
	return y;
}

/* a square button with ‹ or › (the body faces' glyphs, as in the garage) */
static void Paintshop_DrawArrow( const wsRect_t *r, const char *glyph, qboolean disabled ) {
	wsTextStyle_t arrow = { WS_BODY_BOLD, 1.6f * WS_REM, 0.0f, 1.6f * WS_REM, qfalse };
	vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

	Library_DrawButton( r, "", qtrue, disabled );
	if ( disabled ) color[3] = 0.45f;
	WS_DrawText( &arrow, r->x + ( r->w - WS_TextWidth( &arrow, glyph, 1 ) ) * 0.5f, r->y + ( r->h - arrow.lineHeight ) * 0.5f,
	             glyph, 1, color );
}

static void Paintshop_DrawStep( paintshopStepRow_t *row, const wsTextStyle_t *body, float dy, const char *label,
                                qboolean first, qboolean last ) {
	if ( !row->previous.w ) return;
	row->previous.y += dy;
	row->next.y += dy;
	Paintshop_DrawArrow( &row->previous, "\x9c", first );
	Paintshop_DrawArrow( &row->next, "\x9d", last );
	WS_DrawText( body, row->textX, row->textY + dy, label, strlen( label ), wsWhite );
}

static void Paintshop_DrawStickers( const wsTextStyle_t *body, float dy ) {
	paintshopStickerUI_t *ui = &shop.stickers;
	int i;

	Paintshop_DrawStep( &ui->categoryControl, body, dy, paintshopStickerCategories[ui->category], qfalse, qfalse );
	for ( i = 0; i < ARRAY_LEN( ui->items ) && ui->items[i] >= 0; i++ ) {
		int item = ui->items[i];
		const paintshopStickerInfo_t *sticker = &paintshopStickers[item];
		wsRect_t *tile = &ui->thumbnails[i];
		float w = tile->w - 8.0f, h = tile->h - 8.0f;
		qhandle_t shader;
		tile->y += dy;
		{
			static const vec4_t hoverLine = { 0x8a / 255.0f, 0x8a / 255.0f, 0x8a / 255.0f, 1.0f };
			float mx, my;
			Library_Cursor( &mx, &my );
			WS_FillRect( tile->x, tile->y, tile->w, tile->h, item == ui->pending ? wsAccent :
			             Library_Inside( tile, mx, my ) ? hoverLine : wsLine );
		}
		WS_FillRect( tile->x + 1, tile->y + 1, tile->w - 2, tile->h - 2, wsSurface );
		shader = trap_R_RegisterShaderNoMip( va( PAINTSHOP_STICKER_PATH "%s.png", sticker->id ) );
		if ( sticker->aspect >= 1.0f ) h /= sticker->aspect;
		else w *= sticker->aspect;
		if ( shader ) {
			trap_R_SetColor( NULL );
			trap_R_DrawStretchPic( tile->x + ( tile->w - w ) * 0.5f, tile->y + ( tile->h - h ) * 0.5f, w, h, 0, 0, 1, 1, shader );
		}
	}
	Paintshop_DrawStep( &ui->pageControl, body, dy, va( "Page %d / %d", ui->page + 1, ui->pages ),
	                    ui->page == 0, ui->page + 1 >= ui->pages );
	Paintshop_DrawStep( &ui->stickerControl, body, dy,
	                    ui->selected >= 0 ? va( "Sticker %d / %d", ui->selected + 1, shop.recipe.stickerCount ) :
	                    va( "%d placed", shop.recipe.stickerCount ), qfalse, qfalse );
	if ( ui->selected >= 0 ) {
		const paintshopSticker_t *sticker = &shop.recipe.stickers[ui->selected];
		Paintshop_DrawStep( &ui->sizeControl, body, dy, va( "Size  %d%%", sticker->size ),
		                    sticker->size <= PAINTSHOP_STICKER_MIN_SIZE, sticker->size >= PAINTSHOP_STICKER_MAX_SIZE );
		Paintshop_DrawStep( &ui->rotationControl, body, dy, va( "Rotation  %d\xb0", sticker->rotation ),
		                    sticker->rotation <= -180, sticker->rotation >= 180 );
		ui->reset.y += dy;
		ui->remove.y += dy;
		ui->copyOpposite.y += dy;
		ui->mirrorArtwork.y += dy;
		Library_DrawButton( &ui->copyOpposite, copyOppositeLabel, qtrue, shop.recipe.stickerCount >= PAINTSHOP_MAX_STICKERS );
		WS_DrawButton( &ui->reset, "Reset", qtrue, qfalse );
		WS_DrawButton( &ui->remove, "Remove", qtrue, qfalse );
		WS_DrawButton( &ui->mirrorArtwork, mirrorArtworkLabel, !( shop.recipe.flippedStickers & ( 1u << ui->selected ) ), qfalse );
	}
}

static qboolean Paintshop_PlaceSticker( float x, float y ) {
	paintshopStickerUI_t *ui = &shop.stickers;
	paintshopPick_t pick;
	paintshopSticker_t sticker;

	if ( ui->pending >= 0 ) {
		if ( shop.recipe.stickerCount >= PAINTSHOP_MAX_STICKERS ) {
			Q_strncpyz( shop.status, "This design already has 16 stickers.", sizeof( shop.status ) );
			return qfalse;
		}
		memset( &sticker, 0, sizeof( sticker ) );
		sticker.item = ui->pending;
		sticker.size = PAINTSHOP_STICKER_DEFAULT_SIZE;
	} else if ( ui->selected >= 0 ) {
		sticker = shop.recipe.stickers[ui->selected];
	} else {
		Q_strncpyz( shop.status, "Choose a sticker first.", sizeof( shop.status ) );
		return qfalse;
	}
	if ( !UI_PickVehicleView( shop.image.x, shop.image.y, shop.image.w, shop.image.h, &shop.car,
	                         shop.yaw, shop.elevation, shop.distance, x, y, &pick ) ||
	     !trap_PaintshopPick( shop.setup.model, &pick, &sticker ) ) {
		/* a dragged sticker just stays where it last fit */
		if ( !shop.grab ) Q_strncpyz( shop.status, "Click a painted panel on the car.", sizeof( shop.status ) );
		return qfalse;
	}
	if ( ui->pending >= 0 ) {
		ui->selected = shop.recipe.stickerCount++;
		ui->pending = -1;
	}
	shop.recipe.stickers[ui->selected] = sticker;
	shop.status[0] = '\0';
	shop.repaint = qtrue;
	return qtrue;
}

/* the sticker of the design under a point of the view, -1 for none */
static int Paintshop_StickerAt( float x, float y ) {
	paintshopPick_t pick;

	if ( !shop.recipe.stickerCount || !Library_Inside( &shop.image, x, y ) ||
	     !UI_PickVehicleView( shop.image.x, shop.image.y, shop.image.w, shop.image.h, &shop.car,
	                          shop.yaw, shop.elevation, shop.distance, x, y, &pick ) ) return -1;
	return trap_PaintshopSticker( PAINTSHOP_STICKER_AT, shop.setup.model, &pick, &shop.recipe, 0, NULL );
}

/* where a sticker's anchor is on the screen */
static qboolean Paintshop_StickerScreen( int index, float *x, float *y ) {
	paintshopStickerFrame_t frame;

	return trap_PaintshopSticker( PAINTSHOP_STICKER_FRAME, shop.setup.model, NULL, &shop.recipe, index, &frame ) &&
	       UI_ProjectVehicleView( shop.image.x, shop.image.y, shop.image.w, shop.image.h, &shop.car,
	                              shop.yaw, shop.elevation, shop.distance, frame.origin, x, y, NULL );
}

static void Paintshop_Dots( float x0, float y0, float x1, float y1, const float *color ) {
	float length = sqrt( ( x1 - x0 ) * ( x1 - x0 ) + ( y1 - y0 ) * ( y1 - y0 ) ), t;

	for ( t = 0.0f; t <= length; t += 6.0f ) {
		float x = x0 + ( x1 - x0 ) * t / ( length > 0.0f ? length : 1.0f );
		float y = y0 + ( y1 - y0 ) * t / ( length > 0.0f ? length : 1.0f );
		if ( !Library_Inside( &shop.image, x, y ) ) continue;
		WS_FillRect( x - 1.5f, y - 1.5f, 3.0f, 3.0f, color );
	}
}

/* a dotted box around a sticker on the car, if it faces the camera */
static void Paintshop_DrawStickerBox( int index, const float *color ) {
	paintshopStickerFrame_t frame;
	vec3_t eye, toEye, corner;
	float sx[4], sy[4];
	int i;

	if ( !trap_PaintshopSticker( PAINTSHOP_STICKER_FRAME, shop.setup.model, NULL, &shop.recipe, index, &frame ) ) return;
	for ( i = 0; i < 4; i++ ) {
		float r = i == 0 || i == 3 ? -1.0f : 1.0f, u = i < 2 ? 1.0f : -1.0f;
		VectorMA( frame.origin, r * 1.08f, frame.right, corner );
		VectorMA( corner, u * 1.08f, frame.up, corner );
		if ( !UI_ProjectVehicleView( shop.image.x, shop.image.y, shop.image.w, shop.image.h, &shop.car,
		                             shop.yaw, shop.elevation, shop.distance, corner, &sx[i], &sy[i], eye ) ) return;
	}
	VectorSubtract( eye, frame.origin, toEye );
	if ( DotProduct( toEye, frame.normal ) <= 0.0f ) return;
	for ( i = 0; i < 4; i++ ) Paintshop_Dots( sx[i], sy[i], sx[( i + 1 ) & 3], sy[( i + 1 ) & 3], color );
}

static void Paintshop_CopyOpposite( void ) {
	paintshopStickerUI_t *ui = &shop.stickers;
	paintshopSticker_t copy = shop.recipe.stickers[ui->selected];
	int side;

	if ( shop.recipe.stickerCount >= PAINTSHOP_MAX_STICKERS ) {
		Q_strncpyz( shop.status, "This design already has 16 stickers.", sizeof( shop.status ) );
		return;
	}
	side = trap_PaintshopCopyOpposite( shop.setup.model, &copy );
	if ( side == PAINTSHOP_OPPOSITE_SHARED_ATLAS ) {
		Q_strncpyz( shop.status, "These panels share a texture. Try a different area.", sizeof( shop.status ) );
		return;
	}
	if ( !side ) {
		Q_strncpyz( shop.status, "No matching painted area on the opposite side.", sizeof( shop.status ) );
		return;
	}
	ui->selected = shop.recipe.stickerCount++;
	shop.recipe.stickers[ui->selected] = copy;
	shop.yaw = AngleNormalize360( side * WS_Clamp( 30.0f, fabs( AngleNormalize180( shop.yaw ) ), 150.0f ) );
	shop.repaint = qtrue;
}

static void Paintshop_RemoveSticker( void ) {
	paintshopStickerUI_t *ui = &shop.stickers;
	unsigned lower = ( 1u << ui->selected ) - 1u;
	unsigned mask = shop.recipe.flippedStickers;
	int i;

	if ( ui->selected < 0 || ui->selected >= shop.recipe.stickerCount ) return;
	shop.recipe.flippedStickers = ( mask & lower ) | ( ( mask >> 1 ) & ~lower );
	shop.recipe.stickerCount--;
	for ( i = ui->selected; i < shop.recipe.stickerCount; i++ ) shop.recipe.stickers[i] = shop.recipe.stickers[i + 1];
	if ( ui->selected >= shop.recipe.stickerCount ) ui->selected = shop.recipe.stickerCount - 1;
	shop.repaint = qtrue;
}

/* the whole row of a stepper, its buttons and its text */
static qboolean Paintshop_InStepRow( const paintshopStepRow_t *row, float x, float y ) {
	return row->previous.w > 0.0f && x >= row->previous.x && x < row->next.x + row->next.w &&
	       y >= row->previous.y && y < row->previous.y + row->previous.h;
}

static int Paintshop_StepAt( const paintshopStepRow_t *row, float x, float y ) {
	if ( Library_Inside( &row->previous, x, y ) ) return -1;
	if ( Library_Inside( &row->next, x, y ) ) return 1;
	return 0;
}

static qboolean Paintshop_ClickStickers( float x, float y ) {
	paintshopStickerUI_t *ui = &shop.stickers;
	int i, step;

	step = Paintshop_StepAt( &ui->categoryControl, x, y );
	if ( step ) {
		ui->category = ( ui->category + step + ARRAY_LEN( paintshopStickerCategories ) ) % ARRAY_LEN( paintshopStickerCategories );
		ui->page = 0;
		return qtrue;
	}
	step = Paintshop_StepAt( &ui->pageControl, x, y );
	if ( step ) {
		ui->page = Com_Clamp( 0, ui->page + step, ui->pages - 1 );
		return qtrue;
	}
	for ( i = 0; i < ARRAY_LEN( ui->items ) && ui->items[i] >= 0; i++ ) {
		if ( Library_Inside( &ui->thumbnails[i], x, y ) ) {
			ui->pending = ui->items[i];
			ui->selected = -1;
			shop.status[0] = '\0';
			return qtrue;
		}
	}
	step = Paintshop_StepAt( &ui->stickerControl, x, y );
	if ( step && shop.recipe.stickerCount ) {
		int count = shop.recipe.stickerCount;
		ui->selected = ( ui->selected + step + count + ( ui->selected < 0 && step < 0 ) ) % count;
		ui->pending = -1;
		shop.status[0] = '\0';
		return qtrue;
	}
	if ( ui->selected >= 0 ) {
		paintshopSticker_t *sticker = &shop.recipe.stickers[ui->selected];
		step = Paintshop_StepAt( &ui->sizeControl, x, y );
		if ( step ) {
			sticker->size = Com_Clamp( PAINTSHOP_STICKER_MIN_SIZE, sticker->size + step * 5, PAINTSHOP_STICKER_MAX_SIZE );
			shop.step = PAINTSHOP_STEP_SIZE;
		} else if ( ( step = Paintshop_StepAt( &ui->rotationControl, x, y ) ) != 0 ) {
			sticker->rotation = Com_Clamp( -180, sticker->rotation + step * 5, 180 );
			shop.step = PAINTSHOP_STEP_ROTATION;
		} else if ( Library_Inside( &ui->copyOpposite, x, y ) ) {
			Paintshop_CopyOpposite();
			return qtrue;
		} else if ( Library_Inside( &ui->mirrorArtwork, x, y ) ) {
			shop.recipe.flippedStickers ^= 1u << ui->selected;
		} else if ( Library_Inside( &ui->reset, x, y ) ) {
			sticker->size = PAINTSHOP_STICKER_DEFAULT_SIZE;
			sticker->rotation = 0;
			shop.recipe.flippedStickers &= ~( 1u << ui->selected );
		} else if ( Library_Inside( &ui->remove, x, y ) ) {
			Paintshop_RemoveSticker();
		} else return qfalse;
		shop.repaint = qtrue;
		return qtrue;
	}
	return qfalse;
}

static void Paintshop_Draw( void ) {
	wsFrontPage_t page;
	wsTextStyle_t body, title;
	wsRect_t preview, panel, viewport, thumb;
	wsLines_t statusLines;
	float width = WS_ViewportWidth(), height = WS_ViewportHeight();
	float top, wide, x, y, boxWidth, gap = 8.0f;
	float panelBottom, bottom, dy, size, paletteStep, numberLabelY = 0.0f, positionsY = 0.0f, statusY;
	int i, columns, rows, selected, toolCount, toolIndex = 0, available = 0;
	qboolean hasPanel = shop.panel >= PAINTSHOP_ROOF;
	qboolean numberTool = shop.tool == PAINTSHOP_TOOL_NUMBER;
	qboolean stickerTool = shop.tool == PAINTSHOP_TOOL_STICKERS;
	int styleCount = shop.tool == PAINTSHOP_STRIPE_COLOR ? ARRAY_LEN( stripeNames ) :
	                 shop.tool == PAINTSHOP_PANEL_COLOR ? ARRAY_LEN( panelStyles ) :
	                 shop.tool == PAINTSHOP_BODY_COLOR ? ARRAY_LEN( finishNames ) :
	                 shop.tool == PAINTSHOP_TOOL_RIMS ? RALLY_FINISH_COUNT :
	                 shop.tool == PAINTSHOP_TOOL_TYRES ? RALLY_TYRE_COUNT : 0;
	qboolean customPanel = shop.recipe.color[PAINTSHOP_PANEL_COLOR] != PAINTSHOP_FACTORY_COLOR;
	qboolean stacked = width < 760.0f;
	qboolean showPalette = shop.tool == PAINTSHOP_BODY_COLOR || shop.tool == PAINTSHOP_TOOL_RIMS ||
	                       ( shop.tool == PAINTSHOP_STRIPE_COLOR && shop.recipe.stripes != PAINTSHOP_NO_STRIPES ) ||
	                       ( shop.tool == PAINTSHOP_PANEL_COLOR && customPanel );
	char value[18];
	const char *viewHint = "Drag to rotate. Scroll to zoom.";

	Paintshop_Drag();
	Paintshop_PickerDrag();
	Paintshop_Refresh();
	WS_BodyStyle( &body );
	title = body;
	title.font = WS_CONDENSED;
	title.size = title.lineHeight = 32.0f;
	WS_FrontPageLabeled( &page, width, height, shop.label, "Paint", "shop.", "" );
	top = WS_PlaceHeaderButton( &page, "Back to bay", &shop.back );
	wide = stacked ? page.contentW : ( page.contentW - 16.0f ) * 0.64f;
	/* beside the panel the car takes the screen's height down to the page margin */
	Paintshop_Rect( &preview, page.contentX, top, wide, stacked ? 80.0f + WS_Clamp( 250.0f, height * 0.42f, 520.0f ) :
	                WS_Clamp( 330.0f, height - top - page.pad, 80.0f + 0.85f * wide ) );
	Paintshop_Rect( &panel, stacked ? preview.x : preview.x + preview.w + 16.0f,
	                stacked ? preview.y + preview.h + 16.0f : top, stacked ? page.contentW : page.contentW - wide - 16.0f, 0.0f );
	x = panel.x + page.sectionPad;
	y = panel.y + page.sectionPad;
	boxWidth = panel.w - page.sectionPad * 2.0f;
	toolCount = 5 + hasPanel + ( shop.numberPositions != 0 );
	columns = boxWidth < 250.0f ? 2 : boxWidth < 400.0f && toolCount > 3 ? 3 : toolCount;
	{
		/* fewer columns until the longest label fits its button (as WS_DrawButton sets it) */
		wsTextStyle_t style = { WS_BODY_BOLD, WS_REM, 0.0f, 24.0f, qfalse };
		float need = 0.0f;
		for ( i = 0; i < PAINTSHOP_TOOL_COUNT; i++ ) {
			const char *label = Paintshop_ToolLabel( i );
			float w = WS_TextWidth( &style, label, strlen( label ) ) + 2.0f * 0.85f * WS_REM + 4.0f;
			if ( w > need ) need = w;
		}
		while ( columns > 2 && ( boxWidth - ( columns - 1 ) * gap ) / columns < need ) columns--;
		/* even rows look tidier: 6 tools as 3 + 3, not 4 + 2 or 5 + 1 */
		rows = ( toolCount + columns - 1 ) / columns;
		columns = ( toolCount + rows - 1 ) / rows;
	}
	rows = ( toolCount + columns - 1 ) / columns;
	size = ( boxWidth - ( columns - 1 ) * gap ) / columns;
	memset( &shop.tools, 0, sizeof( shop.tools ) );
	for ( i = 0; i < ARRAY_LEN( shop.tools ); i++ ) {
		if ( ( i == PAINTSHOP_PANEL_COLOR && !hasPanel ) || ( i == PAINTSHOP_TOOL_NUMBER && !shop.numberPositions ) ) continue;
		Paintshop_Rect( &shop.tools[i], x + ( toolIndex % columns ) * ( size + gap ),
		                y + ( toolIndex / columns ) * ( WS_BUTTON_HEIGHT + gap ), size, WS_BUTTON_HEIGHT );
		toolIndex++;
	}
	y += rows * WS_BUTTON_HEIGHT + ( rows - 1 ) * gap + 20.0f;
	memset( &shop.styles, 0, sizeof( shop.styles ) );
	if ( styleCount ) {
		size = ( boxWidth - ( styleCount - 1 ) * gap ) / styleCount;
		for ( i = 0; i < styleCount; i++ ) {
			Paintshop_Rect( &shop.styles[i], x + i * ( size + gap ), y, size, WS_BUTTON_HEIGHT );
		}
		y += WS_BUTTON_HEIGHT + 16.0f;
	}
	memset( &shop.rimParts, 0, sizeof( shop.rimParts ) );
	memset( &shop.rimFactory, 0, sizeof( shop.rimFactory ) );
	if ( shop.tool == PAINTSHOP_TOOL_RIMS ) {
		/* what the palette paints: the rim, its lip or the calipers */
		size = ( boxWidth - ( PAINTSHOP_RIM_PART_COUNT - 1 ) * gap ) / PAINTSHOP_RIM_PART_COUNT;
		for ( i = 0; i < PAINTSHOP_RIM_PART_COUNT; i++ ) {
			Paintshop_Rect( &shop.rimParts[i], x + i * ( size + gap ), y, size, WS_BUTTON_HEIGHT );
		}
		y += WS_BUTTON_HEIGHT + 16.0f;
	}
	memset( &shop.rimSizes, 0, sizeof( shop.rimSizes ) );
	if ( shop.tool == PAINTSHOP_TOOL_TYRES ) {
		/* the wheel size: the tyre stays as tall, the rim grows */
		y += WS_BODY_LINE + gap;
		size = ( boxWidth - ( RALLY_RIM_SIZE_COUNT - 1 ) * gap ) / RALLY_RIM_SIZE_COUNT;
		for ( i = 0; i < RALLY_RIM_SIZE_COUNT; i++ ) {
			Paintshop_Rect( &shop.rimSizes[i], x + i * ( size + gap ), y, size, WS_BUTTON_HEIGHT );
		}
		y += WS_BUTTON_HEIGHT + 16.0f;
	}
	memset( &shop.swatch, 0, sizeof( shop.swatch ) );
	memset( &shop.field, 0, sizeof( shop.field ) );
	if ( showPalette ) {
		y += WS_BODY_LINE + gap;
		columns = boxWidth >= 260.0f ? 6 : 4;
		rows = ( ARRAY_LEN( palette ) + columns - 1 ) / columns;
		size = ( boxWidth - ( columns - 1 ) * gap ) / columns;
		if ( size > 46.0f ) size = 46.0f;
		paletteStep = size + gap;
		for ( i = 0; i < ARRAY_LEN( palette ); i++ ) {
			Paintshop_Rect( &shop.swatch[i], x + ( i % columns ) * paletteStep,
			                y + ( i / columns ) * paletteStep, size, size );
		}
		y += rows * paletteStep + 6.0f;
		Paintshop_Rect( &shop.svBox, x, y, boxWidth, WS_Round( WS_Clamp( 110.0f, boxWidth * 0.42f, 170.0f ) ) );
		y += shop.svBox.h + 12.0f;
		Paintshop_Rect( &shop.hueBar, x, y, boxWidth, 16.0f );
		y += shop.hueBar.h + 14.0f;
		Paintshop_Rect( &shop.sample, x, y, WS_BUTTON_HEIGHT, WS_BUTTON_HEIGHT );
		Paintshop_Rect( &shop.field, x + WS_BUTTON_HEIGHT + gap, y, WS_ButtonWidth( "#FFFFFF" ) + 16.0f, WS_BUTTON_HEIGHT );
		Paintshop_Rect( &shop.pipetteButton, shop.field.x + shop.field.w + gap, y, WS_ButtonWidth( "Pipette" ), WS_BUTTON_HEIGHT );
		if ( shop.tool == PAINTSHOP_TOOL_RIMS && shop.rimPart != PAINTSHOP_RIM_SPOKES ) {
			/* back to the polished lip or the plain calipers */
			const char *label = shop.rimPart == PAINTSHOP_RIM_LIP ? "Polished" : "Plain";
			float right = shop.pipetteButton.x + shop.pipetteButton.w + gap;
			if ( right + WS_ButtonWidth( label ) <= x + boxWidth ) {
				Paintshop_Rect( &shop.rimFactory, right, y, WS_ButtonWidth( label ), WS_BUTTON_HEIGHT );
			} else {
				y += WS_BUTTON_HEIGHT + gap;
				Paintshop_Rect( &shop.rimFactory, x, y, WS_ButtonWidth( label ), WS_BUTTON_HEIGHT );
			}
		}
		y += WS_BUTTON_HEIGHT + 18.0f;
	} else {
		memset( &shop.svBox, 0, sizeof( shop.svBox ) );
		memset( &shop.hueBar, 0, sizeof( shop.hueBar ) );
		memset( &shop.sample, 0, sizeof( shop.sample ) );
		memset( &shop.pipetteButton, 0, sizeof( shop.pipetteButton ) );
		shop.pipette = qfalse;
	}
	memset( &shop.positions, 0, sizeof( shop.positions ) );
	memset( &shop.clearNumber, 0, sizeof( shop.clearNumber ) );
	if ( numberTool ) {
		numberLabelY = y;
		y += WS_BODY_LINE + gap;
		size = WS_ButtonWidth( "000_" ) + 16.0f;
		Paintshop_Rect( &shop.field, x, y, size, WS_BUTTON_HEIGHT );
		Paintshop_Rect( &shop.clearNumber, x + size + gap, y, WS_ButtonWidth( "Clear" ), WS_BUTTON_HEIGHT );
		y += WS_BUTTON_HEIGHT + 16.0f;
		positionsY = y;
		y += WS_BODY_LINE + gap;
		for ( i = 0; i < PAINTSHOP_NUMBER_POSITION_COUNT; i++ ) {
			if ( shop.numberPositions & ( 1 << i ) ) available++;
		}
		if ( available ) {
			int entry = 0;
			size = ( boxWidth - ( available - 1 ) * gap ) / available;
			for ( i = 0; i < PAINTSHOP_NUMBER_POSITION_COUNT; i++ ) {
				if ( !( shop.numberPositions & ( 1 << i ) ) ) continue;
				Paintshop_Rect( &shop.positions[i], x + entry * ( size + gap ), y, size, WS_BUTTON_HEIGHT );
				entry++;
			}
			y += WS_BUTTON_HEIGHT + 18.0f;
		}
	}
	if ( shop.pipette ) viewHint = shop.status[0] ? shop.status : "Pipette: click the car to take a color. Esc cancels.";
	if ( stickerTool ) {
		y = Paintshop_LayoutStickers( x, y, boxWidth );
		if ( shop.status[0] ) viewHint = shop.status;
		else if ( shop.stickers.pending >= 0 ) viewHint = va( "Click the car to place %s.", paintshopStickers[shop.stickers.pending].label );
		else if ( shop.stickers.selected >= 0 ) {
			viewHint = "Drag a sticker to move it. Shift + wheel: size, Ctrl + wheel: rotation.";
		} else if ( shop.recipe.stickerCount ) viewHint = "Click a sticker on the car to select it.";
		else viewHint = "Choose a sticker, then click the car.";
	}
	Paintshop_Rect( &shop.commit, x, y, WS_ButtonWidth( shop.saveLabel ), WS_BUTTON_HEIGHT );
	size = WS_ButtonWidth( "Publish design" );
	if ( shop.commit.w + size + gap > boxWidth ) {
		y += WS_BUTTON_HEIGHT + gap;
		Paintshop_Rect( &shop.publish, x, y, size, WS_BUTTON_HEIGHT );
	} else {
		Paintshop_Rect( &shop.publish, x + shop.commit.w + gap, y, size, WS_BUTTON_HEIGHT );
	}
	y += WS_BUTTON_HEIGHT;
	WS_Wrap( &body, shop.status, boxWidth, &statusLines );
	panelBottom = y + ( statusLines.count ? 12.0f + statusLines.count * WS_BODY_LINE : 0.0f ) + page.sectionPad;
	panel.h = panelBottom - panel.y;
	bottom = ( panelBottom > preview.y + preview.h ? panelBottom : preview.y + preview.h ) + page.pad;
	shop.maxScroll = bottom > height ? bottom - height : 0.0f;
	shop.scroll = WS_Clamp( 0.0f, shop.scroll, shop.maxScroll );
	dy = -shop.scroll;
	page.headerY += dy;
	page.h1Y += dy;
	shop.back.y += dy;
	preview.y += dy;
	/* the car stays in view while the panel scrolls */
	if ( !stacked && shop.scroll > 0.0f && preview.y < page.sectionPad ) preview.y = page.sectionPad;
	panel.y += dy;
	shop.commit.y += dy;
	shop.publish.y += dy;
	shop.field.y += dy;
	statusY = shop.commit.y + shop.commit.h + 12.0f;
	/* the Save row stays on screen: pinned to the bottom while the panel goes on below */
	memset( &shop.sticky, 0, sizeof( shop.sticky ) );
	{
		float rowTop = MIN( shop.commit.y, shop.publish.y ), lift = shop.publish.y + WS_BUTTON_HEIGHT - ( height - 14.0f );
		if ( lift > 0.0f && rowTop - lift - 14.0f > panel.y + 80.0f ) {
			shop.commit.y -= lift;
			shop.publish.y -= lift;
			Paintshop_Rect( &shop.sticky, panel.x + 1.0f, rowTop - lift - 14.0f, panel.w - 2.0f, height - ( rowTop - lift - 14.0f ) );
		}
	}

	WS_DrawBackground( page.pageWidth, bottom );
	WS_DrawFrontHeader( &page, "Paint", "shop.", "" );
	WS_DrawButton( &shop.back, "Back to bay", qtrue, qfalse );
	WS_DrawSection( &preview, qtrue );
	/* the booth fills the whole section; the header and the hint lie over it
	 * on dark bands */
	Paintshop_Rect( &shop.image, preview.x + 1.0f, preview.y + 1.0f, preview.w - 2.0f, preview.h - 2.0f );
	UI_DrawVehicleStage( shop.image.x, shop.image.y, shop.image.w, shop.image.h, &shop.car,
	                     uis.realtime, shop.yaw, shop.elevation, shop.distance, VEHICLE_STAGE_STUDIO );
	if ( stickerTool && shop.ready ) {
		float cx, cy;
		static const vec4_t hoverColor = { 1.0f, 1.0f, 1.0f, 0.55f };
		Library_Cursor( &cx, &cy );
		shop.hover = !shop.dragging && !shop.confirm && shop.stickers.pending < 0 ? Paintshop_StickerAt( cx, cy ) : -1;
		if ( shop.hover >= 0 && shop.hover != shop.stickers.selected ) Paintshop_DrawStickerBox( shop.hover, hoverColor );
		if ( shop.stickers.selected >= 0 ) Paintshop_DrawStickerBox( shop.stickers.selected, wsAccent );
	}
	{
		static const vec4_t band = { 0.04f, 0.04f, 0.045f, 0.72f };
		float headerH = page.sectionPad + WS_BUTTON_HEIGHT + 4.0f;
		WS_FillRect( shop.image.x, shop.image.y, shop.image.w, headerH, band );
		WS_FillRect( shop.image.x, preview.y + preview.h - 44.0f, shop.image.w, 43.0f, band );
	}
	WS_DrawText( &title, preview.x + page.sectionPad, preview.y + page.sectionPad,
	             shop.vehicleName, strlen( shop.vehicleName ), wsWhite );
	Paintshop_Rect( &shop.redoButton, 0.0f, preview.y + page.sectionPad - 6.0f, WS_ButtonWidth( "Redo" ), WS_BUTTON_HEIGHT );
	shop.redoButton.x = preview.x + preview.w - page.sectionPad - shop.redoButton.w;
	Paintshop_Rect( &shop.undoButton, shop.redoButton.x - gap - WS_ButtonWidth( "Undo" ), shop.redoButton.y,
	                WS_ButtonWidth( "Undo" ), WS_BUTTON_HEIGHT );
	{
		/* the design's name, between the vehicle and Undo */
		float left = preview.x + page.sectionPad + WS_TextWidth( &title, shop.vehicleName, strlen( shop.vehicleName ) ) + WS_REM;
		float right = shop.undoButton.x - 1.5f * WS_REM;
		memset( &shop.nameField, 0, sizeof( shop.nameField ) );
		if ( right - left >= 9.0f * WS_REM ) {
			const char *shown = shop.designName[0] || shop.editingName ? va( "%s%s", shop.designName, shop.editingName ? "_" : "" ) :
			                    "Name this design";
			float textW;
			Paintshop_Rect( &shop.nameField, left, shop.undoButton.y, MIN( right - left, 22.0f * WS_REM ), WS_BUTTON_HEIGHT );
			WS_DrawInputBox( &shop.nameField, shop.editingName );
			textW = WS_TextWidth( &body, shown, strlen( shown ) );
			WS_SetClipX( shop.nameField.x + 8.0f, shop.nameField.x + shop.nameField.w - 8.0f );
			/* the end of a long name stays visible while typing */
			WS_DrawText( &body, shop.nameField.x + 0.75f * WS_REM - MAX( 0.0f, textW - ( shop.nameField.w - 1.5f * WS_REM ) ),
			             shop.nameField.y + ( WS_BUTTON_HEIGHT - WS_BODY_LINE ) * 0.5f, shown, strlen( shown ),
			             shop.designName[0] || shop.editingName ? wsWhite : wsMuted );
			WS_SetClipX( 0.0f, 0.0f );
		}
	}
	Library_DrawButton( &shop.undoButton, "Undo", qtrue, !shop.undoCount && Paintshop_SameRecipe( &shop.recipe, &shop.committed ) &&
	                    Rally_SameRimEx( &shop.rim, &shop.committedRim ) );
	Library_DrawButton( &shop.redoButton, "Redo", qtrue, !shop.redoCount );
	WS_DrawText( &body, preview.x + page.sectionPad, preview.y + preview.h - 34.0f, viewHint, strlen( viewHint ), wsWhite );
	WS_DrawSection( &panel, qfalse );
	for ( i = 0; i < ARRAY_LEN( shop.tools ); i++ ) {
		if ( !shop.tools[i].w ) continue;
		shop.tools[i].y += dy;
		WS_DrawButton( &shop.tools[i], Paintshop_ToolLabel( i ), i != shop.tool, qfalse );
	}
	for ( i = 0; i < styleCount; i++ ) {
		qboolean stripes = shop.tool == PAINTSHOP_STRIPE_COLOR, finish = shop.tool == PAINTSHOP_BODY_COLOR;
		qboolean rims = shop.tool == PAINTSHOP_TOOL_RIMS, tyres = shop.tool == PAINTSHOP_TOOL_TYRES;
		const char *label = stripes ? stripeNames[i] : finish ? finishNames[i] : rims ? Rally_FinishName( i ) :
		                    tyres ? Rally_TyreName( i ) : panelStyles[i];
		int current = stripes ? shop.recipe.stripes : finish ? shop.recipe.finish : rims ? shop.rim.finish :
		              tyres ? shop.rim.tyre : customPanel;
		int rank = finish ? UI_PaintFinishRank( i ) : rims ? UI_RimFinishRank( i ) : 0;
		shop.styles[i].y += dy;
		if ( !UI_RankUnlocked( rank ) ) {
			Library_DrawButton( &shop.styles[i], label, qtrue, qtrue );	/* locked, like the cars */
		} else {
			WS_DrawButton( &shop.styles[i], label, i != current, qfalse );
		}
	}
	for ( i = 0; i < PAINTSHOP_RIM_PART_COUNT; i++ ) {
		if ( !shop.rimParts[i].w ) continue;
		shop.rimParts[i].y += dy;
		if ( ( i == PAINTSHOP_RIM_LIP && !shop.car.wheel3d.lip ) || !UI_RankUnlocked( Paintshop_PartRank( i ) ) ) {
			/* this design has no metal lip, or the profile rank is not there yet */
			Library_DrawButton( &shop.rimParts[i], rimPartNames[i], qtrue, qtrue );
		} else {
			WS_DrawButton( &shop.rimParts[i], rimPartNames[i], i != shop.rimPart, qfalse );
		}
	}
	if ( shop.rimSizes[0].w ) {
		int factory = Rally_FactoryRimSize( shop.setup.model );
		int current = shop.rim.size ? shop.rim.size : factory;
		const char *label = va( "Wheel size (factory %d\")", factory );
		WS_DrawText( &body, x, shop.rimSizes[0].y + dy - WS_BODY_LINE - gap, label, strlen( label ), wsWhite );
		for ( i = 0; i < RALLY_RIM_SIZE_COUNT; i++ ) {
			shop.rimSizes[i].y += dy;
			if ( RALLY_RIM_SIZE_MIN + i != factory && !UI_RankUnlocked( GARAGE_RANK_WHEEL_SIZE ) ) {
				Library_DrawButton( &shop.rimSizes[i], va( "%d\"", RALLY_RIM_SIZE_MIN + i ), qtrue, qtrue );
			} else {
				WS_DrawButton( &shop.rimSizes[i], va( "%d\"", RALLY_RIM_SIZE_MIN + i ), RALLY_RIM_SIZE_MIN + i != current, qfalse );
			}
		}
	}
	if ( showPalette ) {
		const char *label = shop.tool == PAINTSHOP_TOOL_RIMS ? ( shop.rimPart == PAINTSHOP_RIM_LIP ? "Lip color" :
		                                                         shop.rimPart == PAINTSHOP_RIM_CALIPER ? "Caliper color" : "Rim color" ) :
		                    shop.tool == PAINTSHOP_BODY_COLOR ? "Body color" :
		                    shop.tool == PAINTSHOP_STRIPE_COLOR ? "Stripe color" :
		                    shop.panel == PAINTSHOP_HOOD ? "Hood color" : "Roof color";
		WS_DrawText( &body, x, shop.swatch[0].y + dy - WS_BODY_LINE - gap, label, strlen( label ), wsWhite );
		for ( i = 0; i < ARRAY_LEN( palette ); i++ ) {
			wsRect_t *swatch = &shop.swatch[i];
			vec4_t color;
			swatch->y += dy;
			Paintshop_Color( Paintshop_PaletteColor( i ), color );
			selected = Paintshop_ToolColor() == Paintshop_PaletteColor( i );
			{
				static const vec4_t hoverLine = { 0x8a / 255.0f, 0x8a / 255.0f, 0x8a / 255.0f, 1.0f };
				float mx, my;
				Library_Cursor( &mx, &my );
				WS_FillRect( swatch->x, swatch->y, swatch->w, swatch->h, selected ? wsWhite :
				             Library_Inside( swatch, mx, my ) ? hoverLine : wsLine );
			}
			WS_FillRect( swatch->x + 2.0f, swatch->y + 2.0f, swatch->w - 4.0f, swatch->h - 4.0f, color );
		}
		if ( shop.editing ) Com_sprintf( value, sizeof( value ), "#%s_", shop.hex );
		else Com_sprintf( value, sizeof( value ), "#%06X", Paintshop_ToolColor() );
		WS_DrawButton( &shop.field, value, qtrue, qfalse );
		if ( !shop.pickDrag && Paintshop_ToolColor() != shop.hsvColor ) {
			Paintshop_ToHSV( Paintshop_ToolColor(), &shop.hue, &shop.sat, &shop.val );
			shop.hsvColor = Paintshop_ToolColor();
		}
		shop.svBox.y += dy;
		shop.hueBar.y += dy;
		shop.sample.y += dy;
		shop.pipetteButton.y += dy;
		Paintshop_DrawPicker();
		if ( shop.rimFactory.w ) {
			qboolean factory = shop.rimPart == PAINTSHOP_RIM_LIP ? shop.rim.lip < 0 : shop.rim.caliper < 0;
			shop.rimFactory.y += dy;
			Library_DrawButton( &shop.rimFactory, shop.rimPart == PAINTSHOP_RIM_LIP ? "Polished" : "Plain", qtrue, factory );
		}
	}
	if ( numberTool ) {
		const char *numberLabel = "Start number (up to 3 digits)";
		WS_DrawText( &body, x, numberLabelY + dy, numberLabel, strlen( numberLabel ), wsWhite );
		Com_sprintf( value, sizeof( value ), shop.editing ? "%s_" : "%s",
		             shop.recipe.number[0] || shop.editing ? shop.recipe.number : "None" );
		WS_DrawButton( &shop.field, value, !shop.editing, qfalse );
		shop.clearNumber.y += dy;
		Library_DrawButton( &shop.clearNumber, "Clear", qtrue, !shop.recipe.number[0] );
		WS_DrawText( &body, x, positionsY + dy, "Position", 8, wsWhite );
		for ( i = 0; i < PAINTSHOP_NUMBER_POSITION_COUNT; i++ ) {
			if ( !shop.positions[i].w ) continue;
			shop.positions[i].y += dy;
			WS_DrawButton( &shop.positions[i], positionNames[i], i != shop.recipe.numberPosition, qfalse );
		}
	}
	if ( stickerTool ) Paintshop_DrawStickers( &body, dy );
	WS_DrawLines( &body, x, statusY, shop.status, &statusLines, wsWhite );
	if ( shop.sticky.w > 0.0f ) {
		WS_FillRect( shop.sticky.x, shop.sticky.y, shop.sticky.w, shop.sticky.h, wsSurface );
		WS_FillRect( shop.sticky.x, shop.sticky.y, shop.sticky.w, 1.0f, wsLine );
	}
	Library_DrawButton( &shop.commit, shop.saveLabel, qfalse, !shop.ready );
	Library_DrawButton( &shop.publish, "Publish design", qtrue, !shop.ready );
	if ( !shop.status[0] && Paintshop_Dirty() ) {
		static const char unsaved[] = "Unsaved changes";
		float right = shop.publish.x + shop.publish.w + gap;
		if ( right + WS_TextWidth( &body, unsaved, strlen( unsaved ) ) <= x + boxWidth ) {
			WS_DrawText( &body, right, shop.publish.y + ( WS_BUTTON_HEIGHT - WS_BODY_LINE ) * 0.5f, unsaved, strlen( unsaved ), wsAccent );
		}
	}
	if ( shop.maxScroll > 0.0f ) {
		Paintshop_Rect( &viewport, 0.0f, 0.0f, width, height );
		WS_ScrollThumb( &viewport, bottom, shop.scroll, &thumb );
		WS_DrawScrollbar( &viewport, &thumb );
	}
	if ( shop.confirm ) {
		const char *buttons[3];
		buttons[0] = shop.saveLabel;
		buttons[1] = "Discard";
		buttons[2] = "Keep editing";
		Library_DrawDialog( &shop.dialog, shop.label, "Unsaved changes",
		                    va( "Your paint for the %s is not saved yet. Save it to the bay or discard it?", shop.vehicleName ),
		                    buttons, 3, shop.ready ? 0u : 1u );
	}
}

static void Paintshop_ChooseColor( int color ) {
	if ( shop.tool == PAINTSHOP_TOOL_RIMS ) {
		if ( shop.rimPart == PAINTSHOP_RIM_LIP ) shop.rim.lip = color;
		else if ( shop.rimPart == PAINTSHOP_RIM_CALIPER ) shop.rim.caliper = color;
		else shop.rim.color = color;
		Paintshop_ShowRims();
		shop.editing = qfalse;
		return;
	}
	shop.recipe.color[shop.tool] = color;
	if ( shop.tool == PAINTSHOP_PANEL_COLOR ) shop.lastPanelColor = color;
	shop.repaint = qtrue;
	shop.editing = qfalse;
}

static void Paintshop_Save( void );

/* two designs that paint the same car */
static qboolean Paintshop_SameRecipe( const paintshopRecipe_t *a, const paintshopRecipe_t *b ) {
	int i;
	unsigned used;

	for ( i = 0; i < PAINTSHOP_COLOR_COUNT; i++ ) if ( a->color[i] != b->color[i] ) return qfalse;
	if ( a->stripes != b->stripes || a->finish != b->finish || strcmp( a->number, b->number ) || a->stickerCount != b->stickerCount ) return qfalse;
	if ( a->number[0] && a->numberPosition != b->numberPosition ) return qfalse;
	for ( i = 0; i < a->stickerCount; i++ ) {
		if ( memcmp( &a->stickers[i], &b->stickers[i], sizeof( a->stickers[i] ) ) ) return qfalse;
	}
	used = a->stickerCount >= 32 ? ~0u : ( 1u << a->stickerCount ) - 1u;
	return ( a->flippedStickers & used ) == ( b->flippedStickers & used );
}

static qboolean Paintshop_Dirty( void ) {
	return !Paintshop_SameRecipe( &shop.recipe, &shop.initial ) || strcmp( shop.designName, shop.initialName ) ||
	       !Rally_SameRimEx( &shop.rim, &shop.initialRim );
}

/* one undo step for what changed since the last one; changes of one kind
 * in a row (size, rotation, typing the number) make a single step */
static void Paintshop_Commit( void ) {
	int step = shop.step;

	shop.step = PAINTSHOP_STEP_NONE;
	if ( Paintshop_SameRecipe( &shop.recipe, &shop.committed ) && Rally_SameRimEx( &shop.rim, &shop.committedRim ) ) return;
	if ( !( step != PAINTSHOP_STEP_NONE && step == shop.lastStep && uis.realtime - shop.stepTime < 1500 && shop.undoCount ) ) {
		if ( shop.undoCount == PAINTSHOP_UNDO ) {
			memmove( shop.undo, shop.undo + 1, sizeof( shop.undo[0] ) * ( PAINTSHOP_UNDO - 1 ) );
			memmove( shop.undoRim, shop.undoRim + 1, sizeof( shop.undoRim[0] ) * ( PAINTSHOP_UNDO - 1 ) );
			shop.undoCount--;
		}
		shop.undoRim[shop.undoCount] = shop.committedRim;
		shop.undo[shop.undoCount++] = shop.committed;
	}
	shop.redoCount = 0;
	shop.committed = shop.recipe;
	shop.committedRim = shop.rim;
	shop.lastStep = step;
	shop.stepTime = uis.realtime;
}

static void Paintshop_Undo( qboolean redo ) {
	paintshopRecipe_t *from = redo ? shop.redo : shop.undo, *to = redo ? shop.undo : shop.redo;
	rallyRim_t *fromRim = redo ? shop.redoRim : shop.undoRim, *toRim = redo ? shop.undoRim : shop.redoRim;
	int *fromCount = redo ? &shop.redoCount : &shop.undoCount, *toCount = redo ? &shop.undoCount : &shop.redoCount;

	Paintshop_Commit();
	if ( !*fromCount ) return;
	if ( *toCount == PAINTSHOP_UNDO ) {
		memmove( to, to + 1, sizeof( to[0] ) * ( PAINTSHOP_UNDO - 1 ) );
		memmove( toRim, toRim + 1, sizeof( toRim[0] ) * ( PAINTSHOP_UNDO - 1 ) );
		( *toCount )--;
	}
	toRim[*toCount] = shop.rim;
	to[( *toCount )++] = shop.recipe;
	--*fromCount;
	shop.rim = shop.committedRim = fromRim[*fromCount];
	Paintshop_ShowRims();
	shop.recipe = shop.committed = from[*fromCount];
	shop.lastStep = PAINTSHOP_STEP_NONE;
	if ( shop.stickers.selected >= shop.recipe.stickerCount ) shop.stickers.selected = shop.recipe.stickerCount - 1;
	shop.editing = qfalse;
	shop.status[0] = '\0';
	shop.repaint = qtrue;
}

/* "Back to bay", Esc: ask first when the design is not saved */
static void Paintshop_Back( void ) {
	if ( Paintshop_Dirty() ) shop.confirm = qtrue;
	else UI_PopMenu();
}

static void Paintshop_Save( void ) {
	profile_favorite_car_t saved = shop.setup;
	char paint[PAINTSHOP_KEY_SIZE];

	if ( !shop.ready ) return;
	Rally_ComposeRimEx( &shop.rim, saved.rim, sizeof( saved.rim ) );
	if ( Paintshop_SameRecipe( &shop.recipe, &shop.initial ) && !strcmp( shop.designName, shop.initialName ) ) {
		/* only the rims were painted: the paint stays as it was (a factory paint stays one) */
		if ( shop.save( &saved ) ) {
			UI_PopMenu();
			return;
		}
	} else if ( trap_Paintshop( PAINTSHOP_SAVE, saved.model, &shop.recipe, paint ) ) {
		Q_strncpyz( saved.skin, paint, sizeof( saved.skin ) );
		UI_PaintshopSetDesignName( saved.model, paint, shop.designName );
		if ( shop.save( &saved ) ) {
			UI_PopMenu();
			return;
		}
	}
	Q_strncpyz( shop.status, "Could not save this paint to the bay. Check the active driver profile.", sizeof( shop.status ) );
}

static void Paintshop_Click( float x, float y ) {
	int i;

	shop.editing = shop.editingName = qfalse;
	if ( Library_Inside( &shop.nameField, x, y ) ) { shop.editingName = qtrue; return; }
	if ( Library_Inside( &shop.back, x, y ) ) { Paintshop_Back(); return; }
	if ( Library_Inside( &shop.undoButton, x, y ) ) { Paintshop_Undo( qfalse ); return; }
	if ( Library_Inside( &shop.redoButton, x, y ) ) { Paintshop_Undo( qtrue ); return; }
	if ( Library_Inside( &shop.commit, x, y ) ) { Paintshop_Save(); return; }
	if ( shop.sticky.w > 0.0f && Library_Inside( &shop.sticky, x, y ) && !Library_Inside( &shop.publish, x, y ) ) return;
	if ( Library_Inside( &shop.publish, x, y ) ) {
		if ( shop.ready ) {
			shop.repaint = qtrue;
			UI_RallyGalleryPublish( shop.setup.model, &shop.recipe, shop.designName );
		}
		return;
	}
	if ( Library_Inside( &shop.pipetteButton, x, y ) ) {
		shop.pipette = !shop.pipette;
		shop.status[0] = '\0';
		return;
	}
	if ( Library_Inside( &shop.svBox, x, y ) || Library_Inside( &shop.hueBar, x, y ) ) {
		shop.pickDrag = Library_Inside( &shop.svBox, x, y ) ? PAINTSHOP_PICK_SQUARE : PAINTSHOP_PICK_HUE;
		shop.pickTime = 0;
		Paintshop_PickerMove( x, y, qtrue );
		return;
	}
	if ( shop.pipette && ( shop.tool < PAINTSHOP_COLOR_COUNT || shop.tool == PAINTSHOP_TOOL_RIMS ) &&
	     Library_Inside( &shop.image, x, y ) ) {
		Paintshop_Pipette( x, y );
		return;
	}
	if ( Library_Inside( &shop.field, x, y ) ) {
		shop.editing = qtrue;
		shop.replaceNumber = shop.tool == PAINTSHOP_TOOL_NUMBER;
		shop.hexLength = 0;
		shop.hex[0] = '\0';
		return;
	}
	for ( i = 0; i < ARRAY_LEN( shop.tools ); i++ ) {
		if ( Library_Inside( &shop.tools[i], x, y ) ) { shop.tool = i; shop.pipette = qfalse; shop.status[0] = '\0'; return; }
	}
	for ( i = 0; i < ARRAY_LEN( shop.styles ); i++ ) {
		if ( Library_Inside( &shop.styles[i], x, y ) ) {
			if ( shop.tool == PAINTSHOP_TOOL_RIMS &&
			     Paintshop_Locked( UI_RimFinishRank( i ), va( "%s rims unlock", Rally_FinishName( i ) ) ) ) return;
			if ( shop.tool == PAINTSHOP_BODY_COLOR &&
			     Paintshop_Locked( UI_PaintFinishRank( i ), va( "%s paint unlocks", finishNames[i] ) ) ) return;
			if ( shop.tool == PAINTSHOP_TOOL_RIMS || shop.tool == PAINTSHOP_TOOL_TYRES ) {
				if ( shop.tool == PAINTSHOP_TOOL_RIMS ) shop.rim.finish = i;
				else shop.rim.tyre = i;
				Paintshop_ShowRims();
				return;
			}
			if ( shop.tool == PAINTSHOP_STRIPE_COLOR ) shop.recipe.stripes = i;
			else if ( shop.tool == PAINTSHOP_BODY_COLOR ) shop.recipe.finish = i;
			else shop.recipe.color[PAINTSHOP_PANEL_COLOR] = i ? shop.lastPanelColor : PAINTSHOP_FACTORY_COLOR;
			shop.repaint = qtrue;
			return;
		}
	}
	for ( i = 0; i < PAINTSHOP_RIM_PART_COUNT; i++ ) {
		if ( Library_Inside( &shop.rimParts[i], x, y ) ) {
			if ( Paintshop_Locked( Paintshop_PartRank( i ), i == PAINTSHOP_RIM_LIP ? "Lip colors unlock" : "Caliper colors unlock" ) ) return;
			if ( i != PAINTSHOP_RIM_LIP || shop.car.wheel3d.lip ) {
				shop.rimPart = i;
				shop.editing = qfalse;
			}
			return;
		}
	}
	for ( i = 0; i < RALLY_RIM_SIZE_COUNT; i++ ) {
		if ( Library_Inside( &shop.rimSizes[i], x, y ) ) {
			/* the car's own size is stored as "factory", so it follows the car */
			int inches = RALLY_RIM_SIZE_MIN + i;
			if ( inches != Rally_FactoryRimSize( shop.setup.model ) &&
			     Paintshop_Locked( GARAGE_RANK_WHEEL_SIZE, "Other wheel sizes unlock" ) ) return;
			shop.rim.size = inches == Rally_FactoryRimSize( shop.setup.model ) ? 0 : inches;
			Paintshop_ShowRims();
			return;
		}
	}
	if ( Library_Inside( &shop.rimFactory, x, y ) ) {
		if ( shop.rimPart == PAINTSHOP_RIM_LIP ) shop.rim.lip = -1;
		else shop.rim.caliper = -1;
		Paintshop_ShowRims();
		return;
	}
	if ( Library_Inside( &shop.clearNumber, x, y ) ) {
		shop.recipe.number[0] = '\0';
		shop.repaint = qtrue;
		return;
	}
	for ( i = 0; i < ARRAY_LEN( shop.positions ); i++ ) {
		if ( Library_Inside( &shop.positions[i], x, y ) ) {
			shop.recipe.numberPosition = i;
			shop.repaint = qtrue;
			return;
		}
	}
	for ( i = 0; i < ARRAY_LEN( shop.swatch ); i++ ) {
		if ( Library_Inside( &shop.swatch[i], x, y ) ) { Paintshop_ChooseColor( Paintshop_PaletteColor( i ) ); return; }
	}
	if ( shop.tool == PAINTSHOP_TOOL_STICKERS && Paintshop_ClickStickers( x, y ) ) return;
	if ( Library_Inside( &shop.image, x, y ) ) {
		shop.dragging = qtrue;
		shop.moved = qfalse;
		shop.grab = qfalse;
		shop.pointerX = shop.downX = x;
		shop.pointerY = shop.downY = y;
		/* on a sticker: select it, and a drag moves it */
		if ( shop.tool == PAINTSHOP_TOOL_STICKERS && shop.stickers.pending < 0 ) {
			int hit = Paintshop_StickerAt( x, y );
			float anchorX, anchorY;
			if ( hit >= 0 ) {
				shop.stickers.selected = hit;
				shop.status[0] = '\0';
				if ( Paintshop_StickerScreen( hit, &anchorX, &anchorY ) ) {
					shop.grab = qtrue;
					shop.grabDX = anchorX - x;
					shop.grabDY = anchorY - y;
					shop.movedX = x;
					shop.movedY = y;
					shop.movedTime = 0;
				}
			}
		}
	}
}

static sfxHandle_t Paintshop_Key( int key ) {
	float x, y;

	if ( shop.confirm ) {
		if ( key & K_CHAR_FLAG ) return 0;
		Library_Cursor( &x, &y );
		switch ( key == K_MOUSE1 ? Library_DialogButton( &shop.dialog, x, y ) :
		         key == K_ENTER || key == K_KP_ENTER ? 0 :
		         key == K_ESCAPE || key == K_PAD0_B || key == K_MOUSE2 ? 2 : -1 ) {
		case 0:
			shop.confirm = qfalse;
			Paintshop_Save();
			break;
		case 1:
			UI_PopMenu();
			break;
		case 2:
			shop.confirm = qfalse;
			break;
		}
		return 0;
	}
	if ( shop.editingName ) {
		/* typing the design's name */
		int length = strlen( shop.designName );
		if ( key & K_CHAR_FLAG ) {
			int c = key & ~K_CHAR_FLAG;
			if ( length + 1 < sizeof( shop.designName ) && c >= ' ' && c < 127 && ( c != ' ' || length ) ) {
				shop.designName[length] = c;
				shop.designName[length + 1] = '\0';
			}
			return 0;
		}
		if ( key == K_BACKSPACE ) {
			if ( length ) shop.designName[length - 1] = '\0';
			return 0;
		}
		if ( key == K_ENTER || key == K_KP_ENTER || key == K_ESCAPE || key == K_TAB ) {
			shop.editingName = qfalse;
			return 0;
		}
		if ( key != K_MOUSE1 && key != K_MWHEELUP && key != K_MWHEELDOWN ) return 0;
	}
	if ( key & K_CHAR_FLAG ) {
		int c = key & ~K_CHAR_FLAG;
		if ( shop.editing && shop.tool == PAINTSHOP_TOOL_NUMBER ) {
			if ( c >= '0' && c <= '9' ) {
				int length = shop.replaceNumber ? 0 : strlen( shop.recipe.number );
				if ( length < PAINTSHOP_NUMBER_DIGITS ) {
					shop.recipe.number[length] = c;
					shop.recipe.number[length + 1] = '\0';
					shop.replaceNumber = qfalse;
					shop.repaint = qtrue;
					shop.step = PAINTSHOP_STEP_NUMBER;
					Paintshop_Commit();
				}
			}
			return 0;
		}
		if ( shop.editing && shop.hexLength < 6 && Paintshop_HexDigit( c ) >= 0 ) {
			shop.hex[shop.hexLength++] = c;
			shop.hex[shop.hexLength] = '\0';
			if ( shop.hexLength == 6 ) {
				int i, color = 0;
				for ( i = 0; i < 6; i++ ) color = color * 16 + Paintshop_HexDigit( shop.hex[i] );
				Paintshop_ChooseColor( color );
				Paintshop_Commit();
			}
		}
		return 0;
	}
	if ( !shop.editing && !shop.editingName && trap_Key_IsDown( K_CTRL ) && ( key == 'z' || key == 'y' ) ) {
		Paintshop_Undo( key == 'y' || trap_Key_IsDown( K_SHIFT ) );
		return 0;
	}
	if ( !shop.editing && ( key == K_DEL || key == K_BACKSPACE ) &&
	     shop.tool == PAINTSHOP_TOOL_STICKERS && shop.stickers.selected >= 0 && !shop.dragging ) {
		Paintshop_RemoveSticker();
		Paintshop_Commit();
		return 0;
	}
	if ( key == K_MOUSE2 ) {
		/* right-click on the car still places a sticker (as before); it never
		 * leaves the Paintshop, a near miss used to throw the design away */
		Library_Cursor( &x, &y );
		if ( shop.tool == PAINTSHOP_TOOL_STICKERS && Library_Inside( &shop.image, x, y ) ) Paintshop_PlaceSticker( x, y );
		return 0;
	}
	if ( key == K_ESCAPE || key == K_PAD0_B ) {
		if ( shop.editing ) shop.editing = qfalse;
		else if ( shop.pipette ) {
			shop.pipette = qfalse;
			shop.status[0] = '\0';
		} else Paintshop_Back();
		return 0;
	}
	if ( shop.editing && key == K_ENTER ) shop.editing = qfalse;
	if ( shop.editing && key == K_BACKSPACE ) {
		if ( shop.tool == PAINTSHOP_TOOL_NUMBER ) {
			int length = strlen( shop.recipe.number );
			if ( length ) {
				shop.recipe.number[shop.replaceNumber ? 0 : length - 1] = '\0';
				shop.repaint = qtrue;
				shop.step = PAINTSHOP_STEP_NUMBER;
			}
			shop.replaceNumber = qfalse;
		} else if ( shop.hexLength > 0 ) {
			shop.hex[--shop.hexLength] = '\0';
		}
	}
	Library_Cursor( &x, &y );
	if ( key == K_MOUSE1 ) Paintshop_Click( x, y );
	if ( key == K_MWHEELUP || key == K_MWHEELDOWN ) {
		paintshopStickerUI_t *ui = &shop.stickers;
		int direction = key == K_MWHEELUP ? 1 : -1;
		qboolean onCar = Library_Inside( &shop.image, x, y );
		qboolean sticker = shop.tool == PAINTSHOP_TOOL_STICKERS && ui->selected >= 0 && !shop.grab;

		if ( sticker && ( ( onCar && trap_Key_IsDown( K_SHIFT ) ) || Paintshop_InStepRow( &ui->sizeControl, x, y ) ) ) {
			paintshopSticker_t *s = &shop.recipe.stickers[ui->selected];
			s->size = Com_Clamp( PAINTSHOP_STICKER_MIN_SIZE, s->size + direction * 5, PAINTSHOP_STICKER_MAX_SIZE );
			shop.step = PAINTSHOP_STEP_SIZE;
			shop.repaint = qtrue;
		} else if ( sticker && ( ( onCar && trap_Key_IsDown( K_CTRL ) ) || Paintshop_InStepRow( &ui->rotationControl, x, y ) ) ) {
			paintshopSticker_t *s = &shop.recipe.stickers[ui->selected];
			/* the wheel turns all the way round */
			s->rotation = ( ( s->rotation + 180 + direction * 5 ) % 360 + 360 ) % 360 - 180;
			shop.step = PAINTSHOP_STEP_ROTATION;
			shop.repaint = qtrue;
		} else if ( onCar ) {
			shop.distance = WS_Clamp( WS_VIEW_MIN_DISTANCE, shop.distance - direction * 0.15f, WS_VIEW_MAX_DISTANCE );
		} else {
			shop.scroll -= direction * 100.0f;
		}
	}
	if ( key == K_PGUP || key == K_PGDN ) shop.scroll += ( key == K_PGUP ? -0.85f : 0.85f ) * WS_ViewportHeight();
	if ( !shop.dragging && !shop.pickDrag ) Paintshop_Commit();
	return 0;
}

void UI_RallyPaintshopMenu( int bay, const char *vehicleName, const profile_favorite_car_t *setup, paintshopSave_t save ) {
	char model[MAX_QPATH], design[PAINTSHOP_KEY_SIZE];
	int position;

	memset( &shop, 0, sizeof( shop ) );
	shop.setup = *setup;
	shop.save = save;
	shop.panel = trap_Paintshop( PAINTSHOP_AVAILABLE, setup->model, NULL, NULL );
	shop.numberPositions = trap_Paintshop( PAINTSHOP_NUMBER_POSITIONS, setup->model, NULL, NULL );
	shop.recipe.color[PAINTSHOP_BODY_COLOR] = 0x305fdb;
	shop.recipe.color[PAINTSHOP_STRIPE_COLOR] = 0xe7e4dc;
	shop.recipe.color[PAINTSHOP_PANEL_COLOR] = PAINTSHOP_FACTORY_COLOR;
	if ( !UI_PaintshopRecipe( setup->skin, &shop.recipe ) &&
	     Q_strncmp( setup->skin, PAINTSHOP_DESIGN_KEY_PREFIX, sizeof( PAINTSHOP_DESIGN_KEY_PREFIX ) - 1 ) ) {
		/* a factory paint: start from its body color, not a fixed blue (needs
		 * a client that knows PAINTSHOP_FACTORY_BODY; older ones keep blue) */
		Q_strncpyz( design, setup->skin, sizeof( design ) );
		trap_Paintshop( PAINTSHOP_FACTORY_BODY, setup->model, &shop.recipe, design );
	}
	Q_strncpyz( design, setup->skin, sizeof( design ) );
	if ( !Q_strncmp( design, PAINTSHOP_DESIGN_KEY_PREFIX, sizeof( PAINTSHOP_DESIGN_KEY_PREFIX ) - 1 ) ) {
		trap_Paintshop( PAINTSHOP_LOAD_DESIGN, setup->model, &shop.recipe, design );
	}
	shop.stickers.category = 4;
	shop.stickers.pending = -1;
	shop.stickers.selected = shop.recipe.stickerCount ? 0 : -1;
	if ( !( shop.numberPositions & ( 1 << shop.recipe.numberPosition ) ) ) {
		for ( position = 0; position < PAINTSHOP_NUMBER_POSITION_COUNT; position++ ) {
			if ( shop.numberPositions & ( 1 << position ) ) {
				shop.recipe.numberPosition = position;
				break;
			}
		}
	}
	shop.lastPanelColor = shop.recipe.color[PAINTSHOP_PANEL_COLOR] == PAINTSHOP_FACTORY_COLOR ?
	                      0xe7e4dc : shop.recipe.color[PAINTSHOP_PANEL_COLOR];
	shop.initial = shop.committed = shop.recipe;
	Rally_ParseRimEx( setup->rim, &shop.rim );
	if ( !shop.rim.design[0] ) Q_strncpyz( shop.rim.design, RALLY_DEFAULT_RIM3D, sizeof( shop.rim.design ) );
	shop.initialRim = shop.committedRim = shop.rim;
	shop.rimPart = PAINTSHOP_RIM_SPOKES;
	{
		/* a finish, colour or size set before its rank (older profiles) goes
		 * back to the factory one; the design is the garage's to lock */
		char design[MAX_QPATH];
		const char *dropped;
		int rank = 0;

		Q_strncpyz( design, shop.rim.design, sizeof( design ) );
		Q_strncpyz( shop.rim.design, RALLY_DEFAULT_RIM3D, sizeof( shop.rim.design ) );
		dropped = UI_UnlockRim( &shop.rim, &rank );
		Q_strncpyz( shop.rim.design, design, sizeof( shop.rim.design ) );
		if ( !UI_RankUnlocked( UI_PaintFinishRank( shop.recipe.finish ) ) ) {
			if ( !dropped ) {
				rank = UI_PaintFinishRank( shop.recipe.finish );
				dropped = va( "%s paint unlocks", finishNames[shop.recipe.finish] );
			}
			shop.recipe.finish = PAINTSHOP_FINISH_SOLID;
		}
		shop.committed = shop.recipe;
		shop.committedRim = shop.rim;
		shop.lockNote[0] = '\0';
		if ( dropped ) {
			Com_sprintf( shop.lockNote, sizeof( shop.lockNote ), "%s at %s: back to the factory setting.",
			             dropped, UI_Profile_RankName( rank ) );
		}
	}
	if ( UI_PaintshopCustomPaint( setup->skin ) && UI_PaintshopDesignName( setup->model, setup->skin ) ) {
		Q_strncpyz( shop.designName, UI_PaintshopDesignName( setup->model, setup->skin ), sizeof( shop.designName ) );
	}
	Q_strncpyz( shop.initialName, shop.designName, sizeof( shop.initialName ) );
	shop.hover = -1;
	shop.hsvColor = -2;		/* the picker reads the first color it shows */
	shop.yaw = WS_VIEW_AZIMUTH;
	shop.elevation = WS_VIEW_ELEVATION;
	shop.distance = 2.8f;	/* the booth round the car in view */
	shop.repaint = qtrue;
	shop.menu.draw = Paintshop_Draw;
	shop.menu.key = Paintshop_Key;
	shop.menu.fullscreen = qtrue;
	Q_strncpyz( shop.vehicleName, vehicleName, sizeof( shop.vehicleName ) );
	Com_sprintf( shop.label, sizeof( shop.label ), "Q3RALLY / BAY %d", bay + 1 );
	Com_sprintf( shop.saveLabel, sizeof( shop.saveLabel ), "Save to Bay %d", bay + 1 );
	Com_sprintf( model, sizeof( model ), "%s/%s", setup->model, setup->skin );
	UI_PlayerInfo_SetModel( &shop.car, model, setup->rim, setup->head, setup->plate );
	Paintshop_ShowRims();
	UI_PushMenu( &shop.menu );
}
