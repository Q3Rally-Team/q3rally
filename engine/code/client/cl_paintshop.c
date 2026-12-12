/*
 * Local Q3Rally Paintshop. Distributed under GPL-2.0-or-later.
 */

#include "client.h"
#include "../qcommon/paintshop.h"
#include "cl_paintshop_decals.h"

#define PAINTSHOP_ICON_SIZE 128
#define PAINTSHOP_PANEL_VERTICES 24

typedef enum { TINT_NONE, TINT_BLUE, TINT_GREEN } paintshopTint_t;

typedef struct {
	int start, end, center, vertical, layer;
} paintshopStripe_t;

typedef struct {
	paintshopPanelType_t type;
	int layer, neutral;
	qboolean preserveWindow;
	int points;
	float outline[PAINTSHOP_PANEL_VERTICES][2];
} paintshopPanel_t;

typedef struct {
	float x, y, radius, aspect;
	int quarterTurns, layer;
} paintshopNumber_t;

typedef struct {
	const char *vehicle, *stockPaint;
	const char *texture[PAINTSHOP_LAYERS];
	paintshopTint_t tint[PAINTSHOP_LAYERS];
	qboolean stripesCoverTrim, preserveViolet;
	paintshopStripe_t stripe[3];
	paintshopPanel_t panel;
	paintshopNumber_t numbers[PAINTSHOP_NUMBER_POSITION_COUNT];
} paintshopVehicle_t;

/* where a layer is paint (body, stripes, panel), for the flakes of a
 * metallic or pearl finish; numbers and stickers have none */
static byte flakeMask[PAINTSHOP_SIZE * PAINTSHOP_SIZE];
static byte undecorated[PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];

#include "cl_paintshop_vehicles.h"

static const paintshopVehicle_t *sourceVehicle;
static byte sourceLayers[PAINTSHOP_LAYERS][PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];
static byte sourcePanelMask[PAINTSHOP_SIZE * PAINTSHOP_SIZE];
static byte sourceIcon[PAINTSHOP_ICON_SIZE * PAINTSHOP_ICON_SIZE * 4];
static byte painted[PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];
/* small images of the stock paint besides its layers (the Alpine's
 * "bluehglass", "bluehlite": lamp rims in the paint's color); they take the
 * free layer slots after the vehicle's layers and get the body color */
static char extraImages[PAINTSHOP_LAYERS][MAX_QPATH];
static int extraCount;
static byte tga[18 + PAINTSHOP_SIZE * PAINTSHOP_SIZE * 4];

#define PAINTSHOP_GLYPH_SIZE 64
#define PAINTSHOP_GLYPH_GAP 5

typedef struct {
	byte alpha[PAINTSHOP_GLYPH_SIZE * PAINTSHOP_GLYPH_SIZE];
	int left, width;
} paintshopGlyph_t;

static paintshopGlyph_t numberGlyphs[10];
static qboolean numberGlyphsLoaded;

static qboolean CL_PaintshopLoadNumberGlyphs( void ) {
	static const char *const names[] = { "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine" };
	byte rgba[PAINTSHOP_GLYPH_SIZE * PAINTSHOP_GLYPH_SIZE * 4];
	int n, x, y;

	if ( numberGlyphsLoaded ) return qtrue;
	for ( n = 0; n < ARRAY_LEN( names ); n++ ) {
		char path[MAX_QPATH];
		paintshopGlyph_t *glyph = &numberGlyphs[n];
		int right = 0;
		glyph->left = PAINTSHOP_GLYPH_SIZE;
		Com_sprintf( path, sizeof( path ), "gfx/2d/numbers/%s_32b.tga", names[n] );
		if ( !re.ReadPaintshopTexture( path, PAINTSHOP_GLYPH_SIZE, rgba ) ) return qfalse;
		for ( y = 0; y < PAINTSHOP_GLYPH_SIZE; y++ ) {
			for ( x = 0; x < PAINTSHOP_GLYPH_SIZE; x++ ) {
				int pixel = y * PAINTSHOP_GLYPH_SIZE + x;
				/* Keep the glyph face and discard the HUD font's black outline. */
				byte alpha = rgba[pixel * 4] * rgba[pixel * 4 + 3] / 255;
				glyph->alpha[pixel] = alpha;
				if ( alpha ) {
					if ( x < glyph->left ) glyph->left = x;
					if ( x > right ) right = x;
				}
			}
		}
		if ( glyph->left > right ) return qfalse;
		glyph->width = right - glyph->left + 1;
	}
	numberGlyphsLoaded = qtrue;
	return qtrue;
}

static int CL_PaintshopNumberPositions( const paintshopVehicle_t *vehicle ) {
	int i, mask = 0;
	for ( i = 0; i < PAINTSHOP_NUMBER_POSITION_COUNT; i++ ) {
		if ( vehicle->numbers[i].radius > 0.0f ) mask |= 1 << i;
	}
	return mask;
}


static int CL_PaintshopLayerCount( const paintshopVehicle_t *vehicle ) {
	int count = 0;
	while ( count < PAINTSHOP_LAYERS && vehicle->texture[count] ) count++;
	return count;
}

/* Sub-pixel coverage along each scanline keeps the panel edges soft. */
static void CL_PaintshopPanelMask( const paintshopPanel_t *panel, byte *mask ) {
	int y;

	Com_Memset( mask, 0, PAINTSHOP_SIZE * PAINTSHOP_SIZE );
	for ( y = 0; y < PAINTSHOP_SIZE; y++ ) {
		float intersections[PAINTSHOP_PANEL_VERTICES], scan = y + 0.5f;
		int count = 0, i, j;

		for ( i = 0, j = panel->points - 1; i < panel->points; j = i++ ) {
			const float *a = panel->outline[j], *b = panel->outline[i];
			float x;
			int n;
			if ( ( a[1] > scan ) == ( b[1] > scan ) ) continue;
			x = a[0] + ( scan - a[1] ) * ( b[0] - a[0] ) / ( b[1] - a[1] );
			for ( n = count; n > 0 && intersections[n - 1] > x; n-- ) {
				intersections[n] = intersections[n - 1];
			}
			intersections[n] = x;
			count++;
		}
		for ( i = 0; i + 1 < count; i += 2 ) {
			float left = Com_Clamp( 0, PAINTSHOP_SIZE, intersections[i] );
			float right = Com_Clamp( 0, PAINTSHOP_SIZE, intersections[i + 1] );
			int x;
			for ( x = (int)left; x < right; x++ ) {
				float coverage = MIN( x + 1.0f, right ) - MAX( x, left );
				mask[y * PAINTSHOP_SIZE + x] = (byte)( coverage * 255.0f + 0.5f );
			}
		}
	}
}

static void CL_PaintshopFindExtras( const paintshopVehicle_t *vehicle ) {
	char *stock, prefix[MAX_QPATH];
	const char *line, *next;
	int count = CL_PaintshopLayerCount( vehicle ), layer;

	extraCount = 0;
	if ( vehicle->tint[0] == TINT_NONE ) return;
	if ( FS_ReadFile( va( "models/players/%s/%s.skin", vehicle->vehicle, vehicle->stockPaint ), (void **)&stock ) < 0 ) return;
	Com_sprintf( prefix, sizeof( prefix ), "models/players/%s/%s", vehicle->vehicle, vehicle->stockPaint );
	for ( line = stock; *line && count + extraCount < PAINTSHOP_LAYERS; line = next ) {
		const char *end = strchr( line, '\n' ), *comma;
		char image[MAX_QPATH];
		int length, i;
		next = end ? end + 1 : line + strlen( line );
		if ( !end ) end = next;
		if ( end > line && end[-1] == '\r' ) end--;
		comma = memchr( line, ',', end - line );
		if ( !comma || end - comma - 1 <= 0 || end - comma - 1 >= MAX_QPATH ) continue;
		length = end - comma - 1;
		Q_strncpyz( image, comma + 1, length + 1 );
		if ( Q_stricmpn( image, prefix, strlen( prefix ) ) || FS_ReadFile( image, NULL ) <= 0 ) continue;
		for ( layer = 0; layer < count && Q_stricmp( image, vehicle->texture[layer] ); layer++ ) ;
		if ( layer < count ) continue;
		for ( i = 0; i < extraCount && Q_stricmp( image, extraImages[i] ); i++ ) ;
		if ( i < extraCount ) continue;
		Q_strncpyz( extraImages[extraCount++], image, MAX_QPATH );
		/* the rim's see-through twin ("bluehglass_t"), which its shader maps too */
		if ( count + extraCount < PAINTSHOP_LAYERS ) {
			char twin[MAX_QPATH];
			COM_StripExtension( image, twin, sizeof( twin ) );
			Q_strcat( twin, sizeof( twin ), "_t.tga" );
			if ( FS_ReadFile( twin, NULL ) > 0 ) Q_strncpyz( extraImages[extraCount++], twin, MAX_QPATH );
		}
	}
	FS_FreeFile( stock );
}

/* an extra image in the body color, into painted */
static void CL_PaintshopTintExtra( const paintshopVehicle_t *vehicle, int slot, const paintshopRecipe_t *recipe ) {
	int primary = vehicle->tint[0] == TINT_GREEN ? 1 : 2, other = 3 - primary, i, c;
	float reference = vehicle->tint[0] == TINT_GREEN ? 85.0f : 169.0f;
	int body = recipe->color[PAINTSHOP_BODY_COLOR];

	Com_Memcpy( painted, sourceLayers[slot], sizeof( painted ) );
	for ( i = 0; i < PAINTSHOP_SIZE * PAINTSHOP_SIZE; i++ ) {
		byte *pixel = painted + i * 4;
		float mask = Com_Clamp( 0, 1, ( pixel[primary] - MAX( pixel[0], pixel[other] ) - 16 ) / 38.0f ), shade;
		if ( !pixel[3] || !mask ) continue;
		shade = pixel[primary] / reference;
		for ( c = 0; c < 3; c++ ) {
			float value = pixel[c] * ( 1 - mask ) + ( ( body >> ( ( 2 - c ) * 8 ) ) & 255 ) * shade * mask;
			pixel[c] = (byte)( Com_Clamp( 0, 255, value ) + 0.5f );
		}
	}
}

static qboolean CL_PaintshopLoad( const paintshopVehicle_t *vehicle ) {
	char path[MAX_QPATH];
	int layer, count = CL_PaintshopLayerCount( vehicle );

	if ( sourceVehicle == vehicle ) return qtrue;
	sourceVehicle = NULL;
	for ( layer = 0; layer < count; layer++ ) {
		if ( !re.ReadPaintshopTexture( vehicle->texture[layer], PAINTSHOP_SIZE, sourceLayers[layer] ) ) return qfalse;
	}
	Com_sprintf( path, sizeof( path ), "models/players/%s/icon_%s.tga", vehicle->vehicle, vehicle->stockPaint );
	if ( !re.ReadPaintshopTexture( path, PAINTSHOP_ICON_SIZE, sourceIcon ) ) return qfalse;
	CL_PaintshopPanelMask( &vehicle->panel, sourcePanelMask );
	CL_PaintshopFindExtras( vehicle );
	for ( layer = 0; layer < extraCount; layer++ ) {
		if ( !re.ReadPaintshopTexture( extraImages[layer], PAINTSHOP_SIZE, sourceLayers[count + layer] ) ) extraCount = layer;
	}
	sourceVehicle = vehicle;
	return qtrue;
}

static qboolean CL_PaintshopStripeAt( const paintshopVehicle_t *vehicle, int layer, int x, int y, int stripes ) {
	int i;
	for ( i = 0; i < ARRAY_LEN( vehicle->stripe ); i++ ) {
		const paintshopStripe_t *stripe = &vehicle->stripe[i];
		int along = stripe->vertical ? y : x;
		int across = stripe->vertical ? x : y;
		int distance = abs( across - stripe->center );
		if ( stripe->layer != layer || along < stripe->start || along >= stripe->end ) continue;
		if ( stripes == PAINTSHOP_SINGLE_STRIPE ? distance < 10 : distance >= 4 && distance < 12 ) return qtrue;
	}
	return qfalse;
}

static void CL_PaintshopTint( const paintshopVehicle_t *vehicle, const byte *stock, int size,
                              int layer, const paintshopRecipe_t *recipe, const byte *panelMask ) {
	const paintshopPanel_t *panel = &vehicle->panel;
	paintshopTint_t tint = vehicle->tint[layer];
	int rgb[PAINTSHOP_COLOR_COUNT][3];
	int primary = tint == TINT_GREEN ? 1 : 2;
	int other = 3 - primary;
	float reference = tint == TINT_GREEN ? 85.0f : 169.0f;
	int color, i, x, y;

	Com_Memcpy( painted, stock, size * size * 4 );
	if ( size == PAINTSHOP_SIZE ) Com_Memset( flakeMask, 0, sizeof( flakeMask ) );
	if ( tint == TINT_NONE && !panelMask ) return;
	for ( color = 0; color < PAINTSHOP_COLOR_COUNT; color++ ) {
		for ( i = 0; i < 3; i++ ) {
			rgb[color][i] = ( (unsigned)recipe->color[color] >> ( ( 2 - i ) * 8 ) ) & 255;
		}
	}
	for ( y = 0; y < size; y++ ) {
		for ( x = 0; x < size; x++ ) {
			int texel = y * size + x;
			byte *pixel = painted + texel * 4;
			float coverage = panelMask ? panelMask[texel] / 255.0f : 0.0f;
			float mask, shade, panelShade, panelOpacity;
			qboolean stripe;
			const int *base = rgb[PAINTSHOP_BODY_COLOR];

			if ( !pixel[3] || ( vehicle->preserveViolet && pixel[0] > pixel[1] + 8 ) ) continue;
			mask = tint == TINT_NONE ? 0.0f : Com_Clamp( 0, 1, ( pixel[primary] - MAX( pixel[0], pixel[other] ) - 16 ) / 38.0f );
			stripe = tint != TINT_NONE && recipe->stripes != PAINTSHOP_NO_STRIPES &&
			         CL_PaintshopStripeAt( vehicle, layer, x, y, recipe->stripes );
			shade = pixel[primary] / reference;
			if ( stripe && ( mask > 0.0f || vehicle->stripesCoverTrim ) ) {
				base = rgb[PAINTSHOP_STRIPE_COLOR];
				coverage = 0.0f;
				if ( vehicle->stripesCoverTrim ) {
					mask = 1.0f;
					shade = MAX( 0.82f, shade );
				}
			}
			if ( !mask && !coverage ) continue;

			panelShade = shade;
			panelOpacity = mask;
			if ( size == PAINTSHOP_SIZE ) flakeMask[texel] = (byte)( 255.0f * MAX( mask, coverage ) + 0.5f );
			if ( coverage && panel->neutral ) {
				panelShade = ( pixel[0] * 0.21f + pixel[1] * 0.72f + pixel[2] * 0.07f ) / panel->neutral;
				panelOpacity = panel->preserveWindow ? Com_Clamp( 0, 1, ( pixel[0] - pixel[2] - 9 ) / 24.0f ) : 1.0f;
			}
			for ( i = 0; i < 3; i++ ) {
				float value = pixel[i] * ( 1 - mask ) + base[i] * shade * mask;
				if ( coverage ) {
					float panelValue = pixel[i] * ( 1 - panelOpacity ) + rgb[PAINTSHOP_PANEL_COLOR][i] * panelShade * panelOpacity;
					value += ( panelValue - value ) * coverage;
				}
				pixel[i] = (byte)( Com_Clamp( 0, 255, value ) + 0.5f );
			}
		}
	}
}

/* Composite the roundel over a fresh coat of paint, using the vehicle's UV correction. */
static void CL_PaintshopDrawNumber( const paintshopNumber_t *position, const char *number ) {
	const paintshopGlyph_t *glyphs[PAINTSHOP_NUMBER_DIGITS];
	static const int cosine[] = { 1, 0, -1, 0 }, sine[] = { 0, 1, 0, -1 };
	static const byte paper[3] = { 241, 240, 235 }, ink[3] = { 23, 23, 26 };
	float c = cosine[position->quarterTurns], s = sine[position->quarterTurns];
	float radius = position->radius, radiusSquared = radius * radius;
	float rimSquared = ( radius - 3.0f ) * ( radius - 3.0f );
	float reach = radius * MAX( 1.0f, position->aspect );
	float height = radius * 1.12f, scaleX, scaleY;
	int width = 0, count, i, x, y, sx, sy;
	int left = (int)MAX( 0, floor( position->x - reach ) );
	int right = (int)MIN( PAINTSHOP_SIZE, ceil( position->x + reach ) );
	int top = (int)MAX( 0, floor( position->y - reach ) );
	int bottom = (int)MIN( PAINTSHOP_SIZE, ceil( position->y + reach ) );

	for ( count = 0; number[count]; count++ ) {
		glyphs[count] = &numberGlyphs[number[count] - '0'];
		width += glyphs[count]->width + PAINTSHOP_GLYPH_GAP;
	}
	width -= PAINTSHOP_GLYPH_GAP;
	scaleY = height / PAINTSHOP_GLYPH_SIZE;
	scaleX = MIN( scaleY, radius * 1.62f / width );

	for ( y = top; y < bottom; y++ ) {
		for ( x = left; x < right; x++ ) {
			byte *pixel = painted + ( y * PAINTSHOP_SIZE + x ) * 4;
			float covered = 0.0f, sum[3] = { 0, 0, 0 };
			if ( !pixel[3] ) continue;

			for ( sy = 0; sy < 2; sy++ ) {
				for ( sx = 0; sx < 2; sx++ ) {
					float dx = x + 0.25f + 0.5f * sx - position->x;
					float dy = y + 0.25f + 0.5f * sy - position->y;
					float u = ( c * dx + s * dy ) / position->aspect;
					float v = -s * dx + c * dy;
					float distance = u * u + v * v;
					float opacity = 1.0f;

					if ( distance >= radiusSquared ) continue;
					if ( distance < rimSquared ) {
						float gx = u / scaleX + width * 0.5f;
						float gy = v / scaleY + PAINTSHOP_GLYPH_SIZE * 0.5f;
						opacity = 0.0f;
						if ( gx >= 0.0f && gy >= 0.0f && gy < PAINTSHOP_GLYPH_SIZE ) {
							for ( i = 0; i < count; i++ ) {
								const paintshopGlyph_t *glyph = glyphs[i];
								if ( gx < glyph->width ) {
									if ( gx >= 0.0f ) {
										opacity = glyph->alpha[(int)gy * PAINTSHOP_GLYPH_SIZE + glyph->left + (int)gx] / 255.0f;
									}
									break;
								}
								gx -= glyph->width + PAINTSHOP_GLYPH_GAP;
							}
						}
					}
					covered += 0.25f;
					for ( i = 0; i < 3; i++ ) sum[i] += ( paper[i] * ( 1 - opacity ) + ink[i] * opacity ) * 0.25f;
				}
			}
			if ( covered ) {
				for ( i = 0; i < 3; i++ ) pixel[i] = (byte)( pixel[i] * ( 1 - covered ) + sum[i] + 0.5f );
			}
		}
	}
}

static void CL_PaintshopTintLayer( const paintshopVehicle_t *vehicle, int layer, const paintshopRecipe_t *recipe ) {
	const byte *mask = recipe->color[PAINTSHOP_PANEL_COLOR] != PAINTSHOP_FACTORY_COLOR && layer == vehicle->panel.layer
		? sourcePanelMask : NULL;
	int texel, c;

	CL_PaintshopTint( vehicle, sourceLayers[layer], PAINTSHOP_SIZE, layer, recipe, mask );
	if ( !recipe->number[0] && !recipe->stickerCount ) return;
	Com_Memcpy( undecorated, painted, sizeof( painted ) );
	if ( recipe->number[0] ) {
		const paintshopNumber_t *position = &vehicle->numbers[recipe->numberPosition];
		if ( layer == position->layer ) CL_PaintshopDrawNumber( position, recipe->number );
	}
	if ( recipe->stickerCount ) CL_DecalsDraw( painted, layer, recipe );
	/* no flakes under a number or a sticker */
	for ( texel = 0; texel < PAINTSHOP_SIZE * PAINTSHOP_SIZE; texel++ ) {
		for ( c = 0; c < 3; c++ ) {
			if ( abs( painted[texel * 4 + c] - undecorated[texel * 4 + c] ) > 6 ) {
				flakeMask[texel] = 0;
				break;
			}
		}
	}
}

static qboolean CL_PaintshopWrite( const char *path, const void *content, int length ) {
	fileHandle_t file = FS_FOpenFileWrite( path );
	int written;
	if ( !file ) return qfalse;
	written = FS_Write( content, length, file );
	FS_FCloseFile( file );
	return written == length;
}

static void CL_PaintshopLayerPath( char *path, const char *vehicle, const char *paint, int layer ) {
	if ( layer ) Com_sprintf( path, MAX_QPATH, "models/players/%s/%s_%d.tga", vehicle, paint, layer + 1 );
	else Com_sprintf( path, MAX_QPATH, "models/players/%s/%s.tga", vehicle, paint );
}

/* the flake mask of a layer: <paint>_f.tga, <paint>_2f.tga, ... */
static void CL_PaintshopFlakePath( char *path, const char *vehicle, const char *paint, int layer ) {
	if ( layer ) Com_sprintf( path, MAX_QPATH, "models/players/%s/%s_%df.tga", vehicle, paint, layer + 1 );
	else Com_sprintf( path, MAX_QPATH, "models/players/%s/%s_f.tga", vehicle, paint );
}

/* flakeMask as an 8 bit grey TGA */
static qboolean CL_PaintshopWriteFlakeMask( const char *path ) {
	int y;
	byte *out = tga + 18;

	Com_Memset( tga, 0, 18 );
	tga[2] = 3;  /* Uncompressed grey. */
	tga[12] = tga[14] = PAINTSHOP_SIZE & 255;
	tga[13] = tga[15] = PAINTSHOP_SIZE >> 8;
	tga[16] = 8;
	for ( y = PAINTSHOP_SIZE - 1; y >= 0; y-- ) {
		Com_Memcpy( out, flakeMask + y * PAINTSHOP_SIZE, PAINTSHOP_SIZE );
		out += PAINTSHOP_SIZE;
	}
	return CL_PaintshopWrite( path, tga, out - tga );
}

/* flakeMask to the renderer's preview (layer PAINTSHOP_LAYERS + layer) */
static qboolean CL_PaintshopPreviewFlakeMask( int layer ) {
	int texel;

	for ( texel = 0; texel < PAINTSHOP_SIZE * PAINTSHOP_SIZE; texel++ ) {
		byte *pixel = undecorated + texel * 4;
		pixel[0] = pixel[1] = pixel[2] = flakeMask[texel];
		pixel[3] = 255;
	}
	return re.UpdatePaintshopPreview( PAINTSHOP_LAYERS + layer, undecorated );
}

static qboolean CL_PaintshopWriteImage( const char *path, int size ) {
	int x, y;
	byte *out = tga + 18;

	Com_Memset( tga, 0, 18 );
	tga[2] = 2;  /* Uncompressed true color, with alpha. */
	tga[12] = tga[14] = size & 255;
	tga[13] = tga[15] = size >> 8;
	tga[16] = 32;
	tga[17] = 8;
	for ( y = size - 1; y >= 0; y-- ) {
		for ( x = 0; x < size; x++ ) {
			const byte *pixel = painted + ( y * size + x ) * 4;
			*out++ = pixel[2];
			*out++ = pixel[1];
			*out++ = pixel[0];
			*out++ = pixel[3];
		}
	}
	return CL_PaintshopWrite( path, tga, out - tga );
}

/* Preserve the stock mappings for glass, lights, trim and all other surfaces.
 * The paint layers keep their stock shader too (the reflection and the clear
 * coat of the car paint) with the design's images swapped in, and the finish
 * with its flake mask: "stock|from|to...|$finish|1|$flakes|mask" */
static qboolean CL_PaintshopSkin( const paintshopVehicle_t *vehicle, const char *paint, const char *path, int finish ) {
	static char skin[16384];
	char *stock, images[PAINTSHOP_LAYERS][MAX_QPATH], temp[MAX_QPATH], flakes[PAINTSHOP_LAYERS][MAX_QPATH];
	char pairs[PAINTSHOP_LAYERS * 2 * MAX_QPATH + 8] = "", substitute[( PAINTSHOP_LAYERS + 2 ) * 2 * MAX_QPATH + 8];
	const char *line, *next;
	int used = 0, layer, count = CL_PaintshopLayerCount( vehicle );
	unsigned replaced = 0;

	if ( FS_ReadFile( va( "models/players/%s/%s.skin", vehicle->vehicle, vehicle->stockPaint ), (void **)&stock ) < 0 ) return qfalse;
	for ( layer = 0; layer < count + extraCount; layer++ ) {
		if ( paint ) CL_PaintshopLayerPath( images[layer], vehicle->vehicle, paint, layer );
		else Com_sprintf( images[layer], sizeof( images[layer] ), PAINTSHOP_PREVIEW_IMAGE, layer );
		if ( layer < count ) {
			if ( paint ) CL_PaintshopFlakePath( flakes[layer], vehicle->vehicle, paint, layer );
			else Com_sprintf( flakes[layer], sizeof( flakes[layer] ), PAINTSHOP_PREVIEW_IMAGE, PAINTSHOP_LAYERS + layer );
		}
		Q_strcat( pairs, sizeof( pairs ), va( "|%s|%s", layer < count ? vehicle->texture[layer] : extraImages[layer - count],
		                                      images[layer] ) );
	}
	for ( line = stock; *line; line = next ) {
		const char *end = strchr( line, '\n' ), *comma, *image;
		int prefix, length;
		next = end ? end + 1 : line + strlen( line );
		if ( !end ) end = next;
		if ( end > line && end[-1] == '\r' ) end--;
		comma = memchr( line, ',', end - line );
		if ( !comma || comma + 1 == end ) continue;  /* Tags have no image. */
		image = comma + 1;
		prefix = image - line;
		length = end - image;
		substitute[0] = '\0';
		for ( layer = 0; layer < count; layer++ ) {
			if ( length == strlen( vehicle->texture[layer] ) && !Q_stricmpn( image, vehicle->texture[layer], length ) ) {
				Q_strcat( substitute, sizeof( substitute ), pairs );
				if ( finish ) Q_strcat( substitute, sizeof( substitute ), va( "|$finish|%d|$flakes|%s", finish, flakes[layer] ) );
				replaced |= 1U << layer;
				break;
			}
		}
		if ( layer == count && length < MAX_QPATH ) {
			/* not one of our layers: a shader that maps the stock paint (the
			 * glass with its banner), or a lamp rim in the paint's color. The
			 * renderer swaps the stock images for ours, "base|stock|ours..."
			 * (R_FindShaderSubstitute); a plain rim image just becomes ours */
			char name[MAX_QPATH];
			qboolean extra = qfalse;
			Q_strncpyz( name, image, length + 1 );
			for ( layer = 0; layer < extraCount; layer++ ) {
				if ( !Q_stricmp( name, extraImages[layer] ) ) extra = qtrue;
			}
			if ( extra || FS_ReadFile( name, NULL ) <= 0 ) Q_strcat( substitute, sizeof( substitute ), pairs );
		}
		if ( used + prefix + length + (int)strlen( substitute ) + 1 > sizeof( skin ) ) {
			replaced = 0;
			break;
		}
		Com_Memcpy( skin + used, line, prefix );
		used += prefix;
		Com_Memcpy( skin + used, image, length );
		used += length;
		Com_Memcpy( skin + used, substitute, strlen( substitute ) );
		used += strlen( substitute );
		skin[used++] = '\n';
	}
	FS_FreeFile( stock );
	if ( replaced != ( 1U << count ) - 1 ) return qfalse;
	Com_sprintf( temp, sizeof( temp ), "%s.tmp", path );
	if ( !CL_PaintshopWrite( temp, skin, used ) ) return qfalse;
	FS_Rename( temp, path );
	return FS_FOpenFileRead( path, NULL, qfalse ) == used;
}

static qboolean CL_PaintshopValidNumber( const paintshopVehicle_t *vehicle, const paintshopRecipe_t *recipe ) {
	int i;

	if ( !recipe->number[0] ) return qtrue;
	if ( recipe->numberPosition < 0 || recipe->numberPosition >= PAINTSHOP_NUMBER_POSITION_COUNT ||
	     vehicle->numbers[recipe->numberPosition].radius <= 0.0f ) return qfalse;
	for ( i = 0; i <= PAINTSHOP_NUMBER_DIGITS; i++ ) {
		if ( !recipe->number[i] ) return qtrue;
		if ( recipe->number[i] < '0' || recipe->number[i] > '9' ) return qfalse;
	}
	return qfalse;
}

static void CL_PaintshopRaceKey( const paintshopRecipe_t *recipe, char key[PAINTSHOP_KEY_SIZE] ) {
	static const char base36[] = "0123456789abcdefghijklmnopqrstuvwxyz";
	char colors[PAINTSHOP_COLOR_COUNT * PAINTSHOP_COLOR_KEY_DIGITS + 1];
	int color, i;

	for ( color = 0; color < PAINTSHOP_COLOR_COUNT; color++ ) {
		int value = recipe->color[color] == PAINTSHOP_FACTORY_COLOR ? PAINTSHOP_COLOR_KEY_FACTORY : recipe->color[color];
		for ( i = PAINTSHOP_COLOR_KEY_DIGITS - 1; i >= 0; i-- ) {
			colors[color * PAINTSHOP_COLOR_KEY_DIGITS + i] = base36[value % 36];
			value /= 36;
		}
	}
	colors[sizeof( colors ) - 1] = '\0';
	Com_sprintf( key, PAINTSHOP_KEY_SIZE, PAINTSHOP_NUMBER_KEY_PREFIX "%s%d%d%s",
	             colors, recipe->stripes + PAINTSHOP_STRIPE_STYLES * recipe->finish, recipe->numberPosition, recipe->number );
}

static const paintshopVehicle_t *CL_PaintshopVehicle( const char *vehicle ) {
	int i;

	if ( vehicle ) {
		for ( i = 0; i < ARRAY_LEN( paintshopVehicles ); i++ ) {
			if ( !strcmp( vehicle, paintshopVehicles[i].vehicle ) ) return &paintshopVehicles[i];
		}
	}
	return NULL;
}

qboolean CL_PaintshopPick( const char *vehicle, const paintshopPick_t *pick, paintshopSticker_t *sticker ) {
	const paintshopVehicle_t *entry = CL_PaintshopVehicle( vehicle );

	return entry && pick && sticker &&
	       CL_DecalsLoadMesh( vehicle, entry->stockPaint, entry->texture, CL_PaintshopLayerCount( entry ) ) &&
	       CL_DecalsPick( pick, sticker );
}

static qboolean CL_PaintshopRecipeValid( const paintshopVehicle_t *entry, const paintshopRecipe_t *recipe );

/* the pipette: where the recipe's body, stripe or panel paint covers the
 * texel its exact color, else (stickers, the number, factory parts) the
 * texel's own color */
static int CL_PaintshopPaintAt( const paintshopVehicle_t *entry, const paintshopPick_t *pick, const paintshopRecipe_t *recipe ) {
	int layer, x, y, texel, primary, other;
	byte plain[4];
	const byte *stock, *full;
	const byte *panelMask;
	float mask = 0.0f, coverage;
	paintshopTint_t tint;

	if ( !CL_PaintshopRecipeValid( entry, recipe ) || !CL_PaintshopLoad( entry ) ) return -1;
	if ( recipe->number[0] && !CL_PaintshopLoadNumberGlyphs() ) return -1;
	if ( !CL_DecalsPickTexel( pick, &layer, &x, &y ) || layer < 0 || layer >= CL_PaintshopLayerCount( entry ) ) return -1;
	texel = y * PAINTSHOP_SIZE + x;
	panelMask = recipe->color[PAINTSHOP_PANEL_COLOR] != PAINTSHOP_FACTORY_COLOR && layer == entry->panel.layer ? sourcePanelMask : NULL;
	CL_PaintshopTint( entry, sourceLayers[layer], PAINTSHOP_SIZE, layer, recipe, panelMask );
	Com_Memcpy( plain, painted + texel * 4, 4 );
	CL_PaintshopTintLayer( entry, layer, recipe );
	full = painted + texel * 4;
#define PAINTSHOP_RGB( p ) ( ( (p)[0] << 16 ) | ( (p)[1] << 8 ) | (p)[2] )
	if ( memcmp( plain, full, 3 ) ) return PAINTSHOP_RGB( full );	/* a sticker or the number */
	stock = sourceLayers[layer] + texel * 4;
	tint = entry->tint[layer];
	if ( !stock[3] || ( entry->preserveViolet && stock[0] > stock[1] + 8 ) ) return PAINTSHOP_RGB( full );
	if ( tint != TINT_NONE ) {
		primary = tint == TINT_GREEN ? 1 : 2;
		other = 3 - primary;
		mask = Com_Clamp( 0, 1, ( stock[primary] - MAX( stock[0], stock[other] ) - 16 ) / 38.0f );
		if ( recipe->stripes != PAINTSHOP_NO_STRIPES && ( mask > 0.0f || entry->stripesCoverTrim ) &&
		     CL_PaintshopStripeAt( entry, layer, x, y, recipe->stripes ) ) return recipe->color[PAINTSHOP_STRIPE_COLOR];
	}
	coverage = panelMask ? panelMask[texel] / 255.0f : 0.0f;
	if ( coverage >= 0.5f ) return recipe->color[PAINTSHOP_PANEL_COLOR];
	if ( mask >= 0.5f ) return recipe->color[PAINTSHOP_BODY_COLOR];
	return PAINTSHOP_RGB( full );
#undef PAINTSHOP_RGB
}

int CL_PaintshopSticker( int query, const char *vehicle, const paintshopPick_t *pick, const paintshopRecipe_t *recipe,
                         int index, paintshopStickerFrame_t *frame ) {
	const paintshopVehicle_t *entry = CL_PaintshopVehicle( vehicle );

	if ( !entry || !recipe || !CL_DecalsLoadMesh( vehicle, entry->stockPaint, entry->texture, CL_PaintshopLayerCount( entry ) ) ) {
		return query == PAINTSHOP_STICKER_FRAME ? 0 : -1;
	}
	if ( query == PAINTSHOP_STICKER_AT ) return pick ? CL_DecalsStickerAt( pick, recipe ) : -1;
	if ( query == PAINTSHOP_PAINT_AT ) return pick ? CL_PaintshopPaintAt( entry, pick, recipe ) : -1;
	if ( query == PAINTSHOP_STICKER_FRAME && frame && index >= 0 && index < recipe->stickerCount && index < PAINTSHOP_MAX_STICKERS ) {
		return CL_DecalsStickerFrame( &recipe->stickers[index], frame );
	}
	return 0;
}

int CL_PaintshopCopyOpposite( const char *vehicle, paintshopSticker_t *sticker ) {
	const paintshopVehicle_t *entry = CL_PaintshopVehicle( vehicle );

	if ( !entry || !sticker || !CL_DecalsLoadMesh( vehicle, entry->stockPaint, entry->texture, CL_PaintshopLayerCount( entry ) ) ) return 0;
	return CL_DecalsCopyOpposite( sticker );
}

static qboolean CL_PaintshopRecipeValid( const paintshopVehicle_t *entry, const paintshopRecipe_t *recipe ) {
	int i;

	if ( !recipe || recipe->stripes < PAINTSHOP_NO_STRIPES || recipe->stripes > PAINTSHOP_TWIN_STRIPES ||
	     recipe->finish < PAINTSHOP_FINISH_SOLID || recipe->finish >= PAINTSHOP_FINISH_COUNT ||
	     recipe->stickerCount < 0 || recipe->stickerCount > PAINTSHOP_MAX_STICKERS ) return qfalse;
	for ( i = 0; i < PAINTSHOP_COLOR_COUNT; i++ ) {
		int minimum = i == PAINTSHOP_PANEL_COLOR ? PAINTSHOP_FACTORY_COLOR : 0;
		if ( recipe->color[i] < minimum || recipe->color[i] > 0xffffff ) return qfalse;
	}
	if ( recipe->color[PAINTSHOP_PANEL_COLOR] != PAINTSHOP_FACTORY_COLOR && entry->panel.type == PAINTSHOP_BODY_ONLY ) return qfalse;
	if ( !CL_PaintshopValidNumber( entry, recipe ) ) return qfalse;
	if ( !recipe->stickerCount ) return !recipe->flippedStickers;
	return CL_DecalsLoadMesh( entry->vehicle, entry->stockPaint, entry->texture, CL_PaintshopLayerCount( entry ) ) &&
	       CL_DecalsValidate( recipe );
}

static int CL_PaintshopDesignText( const paintshopRecipe_t *recipe, char *out, int size ) {
	int i, written, used = 0;
	const char *number = recipe->number[0] ? recipe->number : "-";
	char flipMask[16] = "";

	/* paintshop1: no mirrored artwork, paintshop2: + the mask of mirrored
	 * stickers, paintshop3: + the mask (always) and the finish */
	if ( recipe->finish ) Com_sprintf( flipMask, sizeof( flipMask ), " %u %d", recipe->flippedStickers, recipe->finish );
	else if ( recipe->flippedStickers ) Com_sprintf( flipMask, sizeof( flipMask ), " %u", recipe->flippedStickers );
	written = Com_sprintf( out, size, "paintshop%d %d %d %d %d %d %s %d%s\n", recipe->finish ? 3 : recipe->flippedStickers ? 2 : 1,
	                       recipe->color[0], recipe->color[1], recipe->color[2], recipe->stripes,
	                       recipe->number[0] ? recipe->numberPosition : 0, number, recipe->stickerCount, flipMask );
	if ( written < 0 || written >= size ) return 0;
	used += written;
	for ( i = 0; i < recipe->stickerCount; i++ ) {
		const paintshopSticker_t *sticker = &recipe->stickers[i];
		written = Com_sprintf( out + used, size - used, "%s %d %d %d %d %d\n", CL_DecalsStickerId( sticker->item ),
		                       sticker->triangle, sticker->u, sticker->v, sticker->size, sticker->rotation );
		if ( written < 0 || written >= size - used ) return 0;
		used += written;
	}
	return used;
}

static void CL_PaintshopDesignKey( const char *data, int length, char key[PAINTSHOP_KEY_SIZE] ) {
	uint64_t hash = UINT64_C(14695981039346656037);
	int i;

	for ( i = 0; i < length; i++ ) {
		hash ^= (byte)data[i];
		hash *= UINT64_C(1099511628211);
	}
	Com_sprintf( key, PAINTSHOP_KEY_SIZE, PAINTSHOP_DESIGN_KEY_PREFIX "%08x%08x",
	             (unsigned)( hash >> 32 ), (unsigned)hash );
}

static qboolean CL_PaintshopDesignInt( char **cursor, int *out ) {
	char *end;
	const char *word = COM_Parse( cursor );
	long value = strtol( word, &end, 10 );

	if ( end == word || *end || value < INT_MIN || value > INT_MAX ) return qfalse;
	*out = (int)value;
	return qtrue;
}

static qboolean CL_PaintshopParseDesign( char *cursor, paintshopRecipe_t *recipe ) {
	const char *number, *version = COM_Parse( &cursor );
	qboolean hasFinish = !strcmp( version, "paintshop3" );
	qboolean hasFlipMask = hasFinish || !strcmp( version, "paintshop2" );
	int i, flipMask;

	Com_Memset( recipe, 0, sizeof( *recipe ) );
	if ( !hasFlipMask && strcmp( version, "paintshop1" ) ) return qfalse;
	for ( i = 0; i < PAINTSHOP_COLOR_COUNT; i++ ) {
		if ( !CL_PaintshopDesignInt( &cursor, &recipe->color[i] ) ) return qfalse;
	}
	if ( !CL_PaintshopDesignInt( &cursor, &recipe->stripes ) ||
	     !CL_PaintshopDesignInt( &cursor, &recipe->numberPosition ) ) return qfalse;
	number = COM_Parse( &cursor );
	if ( strcmp( number, "-" ) ) {
		if ( !*number || strlen( number ) > PAINTSHOP_NUMBER_DIGITS ) return qfalse;
		Q_strncpyz( recipe->number, number, sizeof( recipe->number ) );
	}
	if ( !CL_PaintshopDesignInt( &cursor, &recipe->stickerCount ) ||
	     recipe->stickerCount < 0 || recipe->stickerCount > PAINTSHOP_MAX_STICKERS ) return qfalse;
	if ( hasFlipMask ) {
		if ( !CL_PaintshopDesignInt( &cursor, &flipMask ) || flipMask < 0 || (unsigned)flipMask >> recipe->stickerCount ) return qfalse;
		recipe->flippedStickers = (unsigned)flipMask;
	}
	if ( hasFinish && ( !CL_PaintshopDesignInt( &cursor, &recipe->finish ) ||
	                    recipe->finish <= PAINTSHOP_FINISH_SOLID || recipe->finish >= PAINTSHOP_FINISH_COUNT ) ) return qfalse;
	for ( i = 0; i < recipe->stickerCount; i++ ) {
		paintshopSticker_t *sticker = &recipe->stickers[i];
		sticker->item = CL_DecalsFindSticker( COM_Parse( &cursor ) );
		if ( sticker->item < 0 || !CL_PaintshopDesignInt( &cursor, &sticker->triangle ) ||
		     !CL_PaintshopDesignInt( &cursor, &sticker->u ) || !CL_PaintshopDesignInt( &cursor, &sticker->v ) ||
		     !CL_PaintshopDesignInt( &cursor, &sticker->size ) || !CL_PaintshopDesignInt( &cursor, &sticker->rotation ) ) return qfalse;
	}
	return !*COM_Parse( &cursor );
}

qboolean CL_PaintshopEncodeGallery( const char *vehicle, const paintshopRecipe_t *recipe, char layout[9], char *text ) {
	const paintshopVehicle_t *entry = CL_PaintshopVehicle( vehicle );
	int i, length;

	if ( !entry || !CL_PaintshopRecipeValid( entry, recipe ) ) return qfalse;
	length = CL_PaintshopDesignText( recipe, text, PAINTSHOP_DESIGN_BYTES );
	if ( !length ) return qfalse;
	Com_sprintf( layout, 9, "%08x", recipe->stickerCount ? CL_DecalsMeshChecksum() : 0u );
	text[length - 1] = '\0';
	for ( i = 0; i < length - 1; i++ ) {
		if ( text[i] == '\n' ) text[i] = ' ';
	}
	return qtrue;
}

qboolean CL_PaintshopDecodeGallery( const char *vehicle, const char *layout, const char *text, paintshopRecipe_t *recipe ) {
	const paintshopVehicle_t *entry = CL_PaintshopVehicle( vehicle );
	char data[PAINTSHOP_DESIGN_BYTES], expected[9];

	if ( !entry || strlen( text ) >= sizeof( data ) ) return qfalse;
	Q_strncpyz( data, text, sizeof( data ) );
	if ( !CL_PaintshopParseDesign( data, recipe ) || !CL_PaintshopRecipeValid( entry, recipe ) ) return qfalse;
	Com_sprintf( expected, sizeof( expected ), "%08x", recipe->stickerCount ? CL_DecalsMeshChecksum() : 0u );
	return !strcmp( layout, expected );
}

static qboolean CL_PaintshopReadDesign( const paintshopVehicle_t *entry, const char *key, paintshopRecipe_t *recipe ) {
	const int prefix = sizeof( PAINTSHOP_DESIGN_KEY_PREFIX ) - 1;
	char path[MAX_QPATH], actual[PAINTSHOP_KEY_SIZE], *contents;
	paintshopRecipe_t parsed;
	int i, length;
	qboolean ok;

	if ( !recipe || !key || Q_strncmp( key, PAINTSHOP_DESIGN_KEY_PREFIX, prefix ) || strlen( key + prefix ) != 16 ) return qfalse;
	for ( i = 0; i < 16; i++ ) {
		if ( !strchr( "0123456789abcdef", key[prefix + i] ) ) return qfalse;
	}
	Com_sprintf( path, sizeof( path ), "models/players/%s/%s.livery", entry->vehicle, key );
	length = FS_ReadFile( path, (void **)&contents );
	if ( length < 0 ) return qfalse;
	if ( length >= PAINTSHOP_DESIGN_BYTES ) {
		FS_FreeFile( contents );
		return qfalse;
	}
	CL_PaintshopDesignKey( contents, length, actual );
	ok = !strcmp( key, actual ) &&
	     CL_PaintshopParseDesign( contents, &parsed ) && parsed.stickerCount && CL_PaintshopRecipeValid( entry, &parsed );
	FS_FreeFile( contents );
	if ( ok ) *recipe = parsed;
	return ok;
}

/*
The body color of a factory paint, so the Paintshop can start from the car the
player sees instead of a fixed blue: average the paint's main texture over the
texels the Paintshop recolors as body (the stock paint's tint mask), with the
stock shading divided out, as CL_PaintshopTint puts it back in.
*/
static int CL_PaintshopFactoryBody( const paintshopVehicle_t *entry, const char *paint, paintshopRecipe_t *recipe ) {
	char path[MAX_QPATH];
	paintshopTint_t tint = entry->tint[0];
	int primary = tint == TINT_GREEN ? 1 : 2, other = 3 - primary;
	float reference = tint == TINT_GREEN ? 85.0f : 169.0f;
	double sum[3] = { 0, 0, 0 }, shading = 0.0, weight = 0.0;
	int texel, i, rgb = 0;

	if ( !recipe || !paint || !paint[0] || strchr( paint, '/' ) || strchr( paint, '.' ) || tint == TINT_NONE ) return 0;
	if ( !CL_PaintshopLoad( entry ) ) return 0;
	CL_PaintshopLayerPath( path, entry->vehicle, paint, 0 );
	if ( !re.ReadPaintshopTexture( path, PAINTSHOP_SIZE, painted ) ) return 0;
	for ( texel = 0; texel < PAINTSHOP_SIZE * PAINTSHOP_SIZE; texel++ ) {
		const byte *stock = sourceLayers[0] + texel * 4, *pixel = painted + texel * 4;
		float mask, shade;
		if ( !stock[3] || ( entry->preserveViolet && stock[0] > stock[1] + 8 ) ) continue;
		mask = Com_Clamp( 0, 1, ( stock[primary] - MAX( stock[0], stock[other] ) - 16 ) / 38.0f );
		shade = stock[primary] / reference;
		if ( mask < 0.5f || shade < 0.25f ) continue;
		for ( i = 0; i < 3; i++ ) sum[i] += pixel[i] * mask;
		shading += shade * mask;
		weight += mask;
	}
	if ( weight < 64.0 || shading <= 0.0 ) return 0;
	for ( i = 0; i < 3; i++ ) rgb = rgb * 256 + (int)( Com_Clamp( 0, 255, sum[i] / shading ) + 0.5f );
	recipe->color[PAINTSHOP_BODY_COLOR] = rgb;
	return 1;
}

int CL_Paintshop( int action, const char *vehicle, paintshopRecipe_t *recipe, char *paint ) {
	const paintshopVehicle_t *entry = CL_PaintshopVehicle( vehicle );
	char path[MAX_QPATH], key[PAINTSHOP_KEY_SIZE], skin[MAX_QPATH], design[PAINTSHOP_DESIGN_BYTES];
	int layer, count, panelColor, designLength = 0;
	paintshopRecipe_t iconRecipe;

	if ( !entry || !re.ReadPaintshopTexture || !re.UpdatePaintshopPreview ) return 0;
	if ( action == PAINTSHOP_AVAILABLE ) return entry->panel.type;
	if ( action == PAINTSHOP_NUMBER_POSITIONS ) return CL_PaintshopNumberPositions( entry );
	if ( action == PAINTSHOP_LOAD_DESIGN ) return CL_PaintshopReadDesign( entry, paint, recipe );
	if ( action == PAINTSHOP_FACTORY_BODY ) return CL_PaintshopFactoryBody( entry, paint, recipe );
	if ( action != PAINTSHOP_PREVIEW && ( action != PAINTSHOP_SAVE || !paint ) ) return 0;
	if ( !CL_PaintshopRecipeValid( entry, recipe ) || !CL_PaintshopLoad( entry ) ) return 0;
	panelColor = recipe->color[PAINTSHOP_PANEL_COLOR];
	if ( recipe->number[0] && !CL_PaintshopLoadNumberGlyphs() ) return 0;
	count = CL_PaintshopLayerCount( entry );

	if ( action == PAINTSHOP_PREVIEW ) {
		/* 3: the paint keeps its stock shader, one skin per finish */
		Com_sprintf( skin, sizeof( skin ), "paintshop/preview3_%s_%d.skin", vehicle, recipe->finish );
		for ( layer = 0; layer < count; layer++ ) {
			CL_PaintshopTintLayer( entry, layer, recipe );
			if ( !re.UpdatePaintshopPreview( layer, painted ) ) return 0;
			if ( recipe->finish && !CL_PaintshopPreviewFlakeMask( layer ) ) return 0;
		}
		for ( layer = 0; layer < extraCount; layer++ ) {
			CL_PaintshopTintExtra( entry, count + layer, recipe );
			if ( !re.UpdatePaintshopPreview( count + layer, painted ) ) return 0;
		}
		if ( !FS_FOpenFileRead( skin, NULL, qfalse ) && !CL_PaintshopSkin( entry, NULL, skin, recipe->finish ) ) return 0;
		return re.RegisterSkin( skin );
	}

	if ( recipe->stickerCount ) {
		designLength = CL_PaintshopDesignText( recipe, design, sizeof( design ) );
		if ( !designLength ) return 0;
		CL_PaintshopDesignKey( design, designLength, key );
	} else if ( recipe->number[0] ) {
		CL_PaintshopRaceKey( recipe, key );
	} else if ( panelColor == PAINTSHOP_FACTORY_COLOR ) {
		Com_sprintf( key, sizeof( key ), PAINTSHOP_KEY_PREFIX "%06x%06x%d",
		             recipe->color[PAINTSHOP_BODY_COLOR], recipe->color[PAINTSHOP_STRIPE_COLOR],
		             recipe->stripes + PAINTSHOP_STRIPE_STYLES * recipe->finish );
	} else {
		Com_sprintf( key, sizeof( key ), PAINTSHOP_PANEL_KEY_PREFIX "%06x%06x%06x%d",
		             recipe->color[PAINTSHOP_BODY_COLOR], recipe->color[PAINTSHOP_STRIPE_COLOR], panelColor,
		             recipe->stripes + PAINTSHOP_STRIPE_STYLES * recipe->finish );
	}
	Com_sprintf( skin, sizeof( skin ), "models/players/%s/%s.skin", vehicle, key );
	if ( !FS_FOpenFileRead( skin, NULL, qfalse ) ) {
		for ( layer = 0; layer < count; layer++ ) {
			CL_PaintshopTintLayer( entry, layer, recipe );
			CL_PaintshopLayerPath( path, vehicle, key, layer );
			if ( !CL_PaintshopWriteImage( path, PAINTSHOP_SIZE ) ) return 0;
			if ( recipe->finish ) {
				CL_PaintshopFlakePath( path, vehicle, key, layer );
				if ( !CL_PaintshopWriteFlakeMask( path ) ) return 0;
			}
		}
		for ( layer = 0; layer < extraCount; layer++ ) {
			CL_PaintshopTintExtra( entry, count + layer, recipe );
			CL_PaintshopLayerPath( path, vehicle, key, count + layer );
			if ( !CL_PaintshopWriteImage( path, PAINTSHOP_SIZE ) ) return 0;
		}
		iconRecipe = *recipe;
		iconRecipe.stripes = PAINTSHOP_NO_STRIPES;
		CL_PaintshopTint( entry, sourceIcon, PAINTSHOP_ICON_SIZE, 0, &iconRecipe, NULL );
		Com_sprintf( path, sizeof( path ), "models/players/%s/icon_%s.tga", vehicle, key );
		if ( !CL_PaintshopWriteImage( path, PAINTSHOP_ICON_SIZE ) ) return 0;
		if ( designLength ) {
			Com_sprintf( path, sizeof( path ), "models/players/%s/%s.livery", vehicle, key );
			if ( !CL_PaintshopWrite( path, design, designLength ) ) return 0;
		}
		if ( !CL_PaintshopSkin( entry, key, skin, recipe->finish ) ) return 0;
	} else {
		/* a design saved before its skin knew the glass, the lamp rims or the
		 * stock paint shader: the rims' images, then the skin again */
		for ( layer = 0; layer < extraCount; layer++ ) {
			CL_PaintshopLayerPath( path, vehicle, key, count + layer );
			if ( FS_ReadFile( path, NULL ) > 0 ) continue;
			CL_PaintshopTintExtra( entry, count + layer, recipe );
			if ( !CL_PaintshopWriteImage( path, PAINTSHOP_SIZE ) ) return 0;
		}
		CL_PaintshopSkin( entry, key, skin, recipe->finish );
	}
	Q_strncpyz( paint, key, PAINTSHOP_KEY_SIZE );
	return 1;
}
