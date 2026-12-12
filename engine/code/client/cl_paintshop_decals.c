/*
 * Local Q3Rally Paintshop. Distributed under GPL-2.0-or-later.
 */
#include "client.h"
#include "../qcommon/qfiles.h"
#include "../qcommon/paintshop_stickers.h"
#include "cl_paintshop_decals.h"

#define DECAL_TEXTURE_SIZE 128
#define DECAL_MAX_TRIANGLES 262144

typedef struct {
	vec3_t xyz[3], normal;
	float uv[3][2];
	int layer;
} paintshopTriangle_t;

static paintshopTriangle_t *triangles;
static int triangleCount;
static unsigned meshChecksum;
static char meshVehicle[MAX_QPATH];

static struct {
	int item;
	byte rgba[DECAL_TEXTURE_SIZE * DECAL_TEXTURE_SIZE * 4];
} decalImages[PAINTSHOP_MAX_STICKERS];
static byte applied[PAINTSHOP_SIZE * PAINTSHOP_SIZE];

int CL_DecalsFindSticker( const char *id ) {
	int i;
	for ( i = 0; i < ARRAY_LEN( paintshopStickers ); i++ ) {
		if ( !strcmp( id, paintshopStickers[i].id ) ) return i;
	}
	return -1;
}

const char *CL_DecalsStickerId( int item ) {
	return item >= 0 && item < ARRAY_LEN( paintshopStickers ) ? paintshopStickers[item].id : NULL;
}

static int CL_DecalsLayer( const char *skin, const char *surface, const char *const *textures, int layers ) {
	const char *line, *next;

	for ( line = skin; *line; line = next ) {
		const char *end = strchr( line, '\n' ), *comma;
		int layer;
		next = end ? end + 1 : line + strlen( line );
		if ( !end ) end = next;
		if ( end > line && end[-1] == '\r' ) end--;
		comma = memchr( line, ',', end - line );
		if ( !comma || comma - line != strlen( surface ) || Q_stricmpn( surface, line, comma - line ) ) continue;
		for ( layer = 0; layer < layers; layer++ ) {
			if ( end - comma - 1 == strlen( textures[layer] ) && !Q_stricmpn( textures[layer], comma + 1, end - comma - 1 ) ) return layer;
		}
		break;
	}
	return -1;
}

static qboolean CL_DecalsMD3Range( int length, int offset, int count, int elementSize ) {
	return offset >= sizeof( md3Surface_t ) && offset <= length && count >= 0 && count <= ( length - offset ) / elementSize;
}

static int CL_DecalsReadMD3( const md3Header_t *model, int length, const char *skin,
                           const char *const *textures, int layers, paintshopTriangle_t *out ) {
	int offset, surfaces, vertices, count, size, n, i, j, total = 0;

	if ( length < sizeof( *model ) || LittleLong( model->ident ) != MD3_IDENT || LittleLong( model->version ) != MD3_VERSION ) return -1;
	surfaces = LittleLong( model->numSurfaces );
	offset = LittleLong( model->ofsSurfaces );
	if ( offset < sizeof( *model ) || surfaces < 1 ) return -1;
	for ( n = 0; n < surfaces; n++ ) {
		const md3Surface_t *surface;
		const md3Triangle_t *index;
		const md3XyzNormal_t *xyz;
		const md3St_t *uv;
		char name[MAX_QPATH];
		int layer, a, b, d;

		if ( offset > length - (int)sizeof( *surface ) ) return -1;
		surface = (const md3Surface_t *)((const byte *)model + offset);
		size = LittleLong( surface->ofsEnd );
		vertices = LittleLong( surface->numVerts );
		count = LittleLong( surface->numTriangles );
		a = LittleLong( surface->ofsTriangles );
		b = LittleLong( surface->ofsXyzNormals );
		d = LittleLong( surface->ofsSt );
		if ( size < sizeof( *surface ) || size > length - offset ||
		     !CL_DecalsMD3Range( size, a, count, sizeof( *index ) ) ||
		     !CL_DecalsMD3Range( size, b, vertices, sizeof( *xyz ) ) ||
		     !CL_DecalsMD3Range( size, d, vertices, sizeof( *uv ) ) ||
		     count > DECAL_MAX_TRIANGLES - total ) return -1;
		offset += size;
		if ( !out ) {
			total += count;
			continue;
		}
		index = (const md3Triangle_t *)((const byte *)surface + a);
		xyz = (const md3XyzNormal_t *)((const byte *)surface + b);
		uv = (const md3St_t *)((const byte *)surface + d);
		Com_Memcpy( name, surface->name, sizeof( name ) );
		name[sizeof( name ) - 1] = '\0';
		layer = CL_DecalsLayer( skin, name, textures, layers );
		for ( i = 0; i < count; i++ ) {
			paintshopTriangle_t *triangle = &out[total++];
			vec3_t u, v, vertexNormal, averaged = { 0, 0, 0 };
			triangle->layer = layer;
			for ( j = 0; j < 3; j++ ) {
				int vertex = LittleLong( index[i].indexes[j] );
				unsigned normal;
				float lat, lng;
				if ( vertex < 0 || vertex >= vertices ) return -1;
				VectorSet( triangle->xyz[j], LittleShort( xyz[vertex].xyz[0] ) * MD3_XYZ_SCALE,
				           LittleShort( xyz[vertex].xyz[1] ) * MD3_XYZ_SCALE, LittleShort( xyz[vertex].xyz[2] ) * MD3_XYZ_SCALE );
				triangle->uv[j][0] = LittleFloat( uv[vertex].st[0] );
				triangle->uv[j][1] = LittleFloat( uv[vertex].st[1] );
				if ( !isfinite( triangle->uv[j][0] ) || !isfinite( triangle->uv[j][1] ) ) return -1;
				normal = (unsigned short)LittleShort( xyz[vertex].normal );
				lat = ( normal >> 8 ) * ( 2 * M_PI / 255.0f );
				lng = ( normal & 255 ) * ( 2 * M_PI / 255.0f );
				VectorSet( vertexNormal, cos( lat ) * sin( lng ), sin( lat ) * sin( lng ), cos( lng ) );
				VectorAdd( averaged, vertexNormal, averaged );
			}
			VectorSubtract( triangle->xyz[1], triangle->xyz[0], u );
			VectorSubtract( triangle->xyz[2], triangle->xyz[0], v );
			CrossProduct( u, v, triangle->normal );
			VectorNormalize( triangle->normal );
			if ( DotProduct( triangle->normal, averaged ) < 0.0f ) VectorNegate( triangle->normal, triangle->normal );
		}
	}
	return total;
}

qboolean CL_DecalsLoadMesh( const char *vehicle, const char *stockPaint, const char *const *textures, int layers ) {
	md3Header_t *model;
	char *skin;
	paintshopTriangle_t *mesh;
	int length, count, read;

	if ( !strcmp( vehicle, meshVehicle ) ) return qtrue;
	length = FS_ReadFile( va( "models/players/%s/body.md3", vehicle ), (void **)&model );
	if ( length < 0 ) return qfalse;
	if ( FS_ReadFile( va( "models/players/%s/%s.skin", vehicle, stockPaint ), (void **)&skin ) < 0 ) {
		FS_FreeFile( model );
		return qfalse;
	}
	count = CL_DecalsReadMD3( model, length, skin, textures, layers, NULL );
	mesh = count > 0 ? malloc( count * sizeof( *mesh ) ) : NULL;
	read = mesh ? CL_DecalsReadMD3( model, length, skin, textures, layers, mesh ) : -1;
	FS_FreeFile( skin );
	if ( read >= 0 ) meshChecksum = Com_BlockChecksum( model, length );
	FS_FreeFile( model );
	if ( read < 0 ) {
		free( mesh );
		return qfalse;
	}
	free( triangles );
	triangles = mesh;
	triangleCount = read;
	Q_strncpyz( meshVehicle, vehicle, sizeof( meshVehicle ) );
	return qtrue;
}

unsigned CL_DecalsMeshChecksum( void ) {
	return meshChecksum;
}

qboolean CL_DecalsPick( const paintshopPick_t *pick, paintshopSticker_t *sticker ) {
	int i, best = -1;
	float distance = 4096.0f, bestU = 0.0f, bestV = 0.0f;

	for ( i = 0; i < triangleCount; i++ ) {
		const paintshopTriangle_t *triangle = &triangles[i];
		vec3_t edgeU, edgeV, cross, offset;
		float det, u, v, t;

		VectorSubtract( triangle->xyz[1], triangle->xyz[0], edgeU );
		VectorSubtract( triangle->xyz[2], triangle->xyz[0], edgeV );
		CrossProduct( pick->direction, edgeV, cross );
		det = DotProduct( edgeU, cross );
		if ( fabs( det ) < 0.00001f ) continue;
		VectorSubtract( pick->origin, triangle->xyz[0], offset );
		u = DotProduct( offset, cross ) / det;
		if ( u < 0.0f || u > 1.0f ) continue;
		CrossProduct( offset, edgeU, cross );
		v = DotProduct( pick->direction, cross ) / det;
		if ( v < 0.0f || u + v > 1.0f ) continue;
		t = DotProduct( edgeV, cross ) / det;
		if ( t <= 0.0f || t >= distance ) continue;
		distance = t;
		best = i;
		bestU = u;
		bestV = v;
	}
	if ( best < 0 || triangles[best].layer < 0 ) return qfalse;
	sticker->triangle = best;
	sticker->u = (int)( bestU * PAINTSHOP_STICKER_BARY_MAX );
	sticker->v = (int)( bestV * PAINTSHOP_STICKER_BARY_MAX );
	return qtrue;
}

static qboolean CL_DecalsHasAnchor( const paintshopSticker_t *sticker ) {
	return sticker->triangle >= 0 && sticker->triangle < triangleCount &&
	       triangles[sticker->triangle].layer >= 0 && sticker->u >= 0 && sticker->u <= PAINTSHOP_STICKER_BARY_MAX &&
	       sticker->v >= 0 && sticker->v <= PAINTSHOP_STICKER_BARY_MAX - sticker->u;
}

static void CL_DecalsAnchorPoint( const paintshopSticker_t *sticker, vec3_t point ) {
	const paintshopTriangle_t *anchor = &triangles[sticker->triangle];
	float a = sticker->u / (float)PAINTSHOP_STICKER_BARY_MAX, b = sticker->v / (float)PAINTSHOP_STICKER_BARY_MAX;

	VectorScale( anchor->xyz[0], 1 - a - b, point );
	VectorMA( point, a, anchor->xyz[1], point );
	VectorMA( point, b, anchor->xyz[2], point );
}

static void CL_DecalsAxes( const vec3_t normal, vec3_t right, vec3_t up ) {
	if ( fabs( normal[2] ) > 0.65f ) VectorSet( up, 1, 0, 0 );
	else VectorSet( up, 0, 0, 1 );
	CrossProduct( up, normal, right );
	VectorNormalize( right );
	CrossProduct( normal, right, up );
}

static int CL_DecalsOppositeAnchor( paintshopSticker_t *sticker ) {
	paintshopSticker_t copy = *sticker;
	paintshopPick_t pick = { { 0 }, { 0 } };
	vec3_t point, reflectedNormal, right, up, reflectedUp;
	const float *sourceNormal, *targetNormal;
	float angle, wantedY;
	int side;

	if ( !CL_DecalsHasAnchor( sticker ) ) return 0;
	CL_DecalsAnchorPoint( sticker, point );
	sourceNormal = triangles[sticker->triangle].normal;
	wantedY = -point[1];
	side = wantedY > 0.0f ? 1 : -1;
	if ( fabs( wantedY ) < 1.0f || side * sourceNormal[1] > -0.5f ) return 0;

	/* Cast inwards from the other side at the reflected point's height and length. */
	VectorSet( pick.origin, point[0], side * 512.0f, point[2] );
	pick.direction[1] = -side;
	if ( !CL_DecalsPick( &pick, &copy ) ) return 0;
	CL_DecalsAnchorPoint( &copy, point );
	targetNormal = triangles[copy.triangle].normal;
	if ( side * point[1] < 1.0f || fabs( point[1] - wantedY ) > 8.0f ) return 0;

	/* Match the reflected tilt in the target surface's outward-facing frame. */
	VectorSet( reflectedNormal, sourceNormal[0], -sourceNormal[1], sourceNormal[2] );
	if ( DotProduct( reflectedNormal, targetNormal ) < 0.5f ) return 0;
	CL_DecalsAxes( sourceNormal, right, up );
	angle = DEG2RAD( sticker->rotation );
	VectorScale( up, cos( angle ), reflectedUp );
	VectorMA( reflectedUp, -sin( angle ), right, reflectedUp );
	reflectedUp[1] = -reflectedUp[1];
	CL_DecalsAxes( targetNormal, right, up );
	copy.rotation = (int)floor( RAD2DEG( atan2( -DotProduct( reflectedUp, right ), DotProduct( reflectedUp, up ) ) ) + 0.5f );
	*sticker = copy;
	return side;
}

static qboolean CL_DecalsTexture( int slot, int item ) {
	if ( decalImages[slot].item != item + 1 ) {
		char path[MAX_QPATH];
		Com_sprintf( path, sizeof( path ), PAINTSHOP_STICKER_PATH "%s.png", paintshopStickers[item].id );
		if ( !re.ReadPaintshopTexture( path, DECAL_TEXTURE_SIZE, decalImages[slot].rgba ) ) return qfalse;
		decalImages[slot].item = item + 1;
	}
	return qtrue;
}

qboolean CL_DecalsValidate( const paintshopRecipe_t *recipe ) {
	int i;
	if ( recipe->stickerCount < 0 || recipe->stickerCount > PAINTSHOP_MAX_STICKERS ||
	     recipe->flippedStickers >> recipe->stickerCount ) return qfalse;
	for ( i = 0; i < recipe->stickerCount; i++ ) {
		const paintshopSticker_t *sticker = &recipe->stickers[i];
		if ( !CL_DecalsStickerId( sticker->item ) || !CL_DecalsHasAnchor( sticker ) ||
		     sticker->size < PAINTSHOP_STICKER_MIN_SIZE || sticker->size > PAINTSHOP_STICKER_MAX_SIZE ||
		     sticker->rotation < -180 || sticker->rotation > 180 || !CL_DecalsTexture( i, sticker->item ) ) return qfalse;
	}
	return qtrue;
}

static void CL_DecalsTriangle( byte *rgba, const byte *image, const paintshopTriangle_t *triangle,
                              const vec3_t origin, const vec3_t normal, const vec3_t right, const vec3_t up,
                              float depth, qboolean flipX ) {
	float u1, u2, v1, v2, det;
	vec3_t projected[3];
	int i, x, y, left, rightEdge, top, bottom;

	if ( DotProduct( normal, triangle->normal ) < 0.5f ) return;
	for ( i = 0; i < 3; i++ ) {
		vec3_t delta;
		VectorSubtract( triangle->xyz[i], origin, delta );
		VectorSet( projected[i], DotProduct( delta, right ), DotProduct( delta, up ), DotProduct( delta, normal ) );
	}
	if ( MIN( projected[0][0], MIN( projected[1][0], projected[2][0] ) ) > 1.0f ||
	     MAX( projected[0][0], MAX( projected[1][0], projected[2][0] ) ) < -1.0f ||
	     MIN( projected[0][1], MIN( projected[1][1], projected[2][1] ) ) > 1.0f ||
	     MAX( projected[0][1], MAX( projected[1][1], projected[2][1] ) ) < -1.0f ||
	     MIN( projected[0][2], MIN( projected[1][2], projected[2][2] ) ) > depth ||
	     MAX( projected[0][2], MAX( projected[1][2], projected[2][2] ) ) < -depth ) return;

	u1 = triangle->uv[1][0] - triangle->uv[0][0];
	u2 = triangle->uv[2][0] - triangle->uv[0][0];
	v1 = triangle->uv[1][1] - triangle->uv[0][1];
	v2 = triangle->uv[2][1] - triangle->uv[0][1];
	det = u1 * v2 - u2 * v1;
	if ( fabs( det ) < 0.00000001f ) return;

	left = Com_Clamp( 0, PAINTSHOP_SIZE, floor( MIN( triangle->uv[0][0], MIN( triangle->uv[1][0], triangle->uv[2][0] ) ) * PAINTSHOP_SIZE ) );
	rightEdge = Com_Clamp( 0, PAINTSHOP_SIZE, ceil( MAX( triangle->uv[0][0], MAX( triangle->uv[1][0], triangle->uv[2][0] ) ) * PAINTSHOP_SIZE ) );
	top = Com_Clamp( 0, PAINTSHOP_SIZE, floor( MIN( triangle->uv[0][1], MIN( triangle->uv[1][1], triangle->uv[2][1] ) ) * PAINTSHOP_SIZE ) );
	bottom = Com_Clamp( 0, PAINTSHOP_SIZE, ceil( MAX( triangle->uv[0][1], MAX( triangle->uv[1][1], triangle->uv[2][1] ) ) * PAINTSHOP_SIZE ) );
	for ( y = top; y < bottom; y++ ) {
		for ( x = left; x < rightEdge; x++ ) {
			int pxIndex, texel = y * PAINTSHOP_SIZE + x;
			byte *target = rgba ? rgba + texel * 4 : NULL;
			float a, b, u, v, px, py, pz;
			const byte *source;

			if ( applied[texel] || ( rgba && !target[3] ) ) continue;
			u = ( x + 0.5f ) / PAINTSHOP_SIZE - triangle->uv[0][0];
			v = ( y + 0.5f ) / PAINTSHOP_SIZE - triangle->uv[0][1];
			a = ( u * v2 - v * u2 ) / det;
			b = ( u1 * v - v1 * u ) / det;
			if ( a < -0.0001f || b < -0.0001f || a + b > 1.0001f ) continue;
			px = projected[0][0] * ( 1 - a - b ) + projected[1][0] * a + projected[2][0] * b;
			py = projected[0][1] * ( 1 - a - b ) + projected[1][1] * a + projected[2][1] * b;
			pz = projected[0][2] * ( 1 - a - b ) + projected[1][2] * a + projected[2][2] * b;
			if ( px < -1.0f || px >= 1.0f || py <= -1.0f || py > 1.0f || fabs( pz ) > depth ) continue;
			if ( target ) {
				pxIndex = MIN( DECAL_TEXTURE_SIZE - 1, (int)(( px + 1.0f ) * ( DECAL_TEXTURE_SIZE * 0.5f )) );
				if ( flipX ) pxIndex = DECAL_TEXTURE_SIZE - 1 - pxIndex;
				source = image + 4 * ( MIN( DECAL_TEXTURE_SIZE - 1, (int)(( 1.0f - py ) * ( DECAL_TEXTURE_SIZE * 0.5f )) ) * DECAL_TEXTURE_SIZE + pxIndex );
				if ( !source[3] ) continue;
				for ( i = 0; i < 3; i++ ) target[i] = ( target[i] * ( 255 - source[3] ) + source[i] * source[3] + 127 ) / 255;
			}
			applied[texel] = 1;
		}
	}
}

static void CL_DecalsStamp( byte *rgba, int layer, const paintshopSticker_t *sticker, const byte *image, qboolean flipX ) {
	const paintshopTriangle_t *anchor = &triangles[sticker->triangle];
	float size = sticker->size * 0.075f, angle = DEG2RAD( sticker->rotation );
	float aspect = paintshopStickers[sticker->item].aspect;
	vec3_t origin, up, right, rotatedUp, rotatedRight;
	int t;

	CL_DecalsAnchorPoint( sticker, origin );
	CL_DecalsAxes( anchor->normal, right, up );
	VectorScale( right, cos( angle ), rotatedRight );
	VectorMA( rotatedRight, sin( angle ), up, rotatedRight );
	CrossProduct( anchor->normal, rotatedRight, rotatedUp );
	VectorScale( rotatedRight, MAX( 1.0f, 1.0f / aspect ) / size, rotatedRight );
	VectorScale( rotatedUp, MAX( 1.0f, aspect ) / size, rotatedUp );
	Com_Memset( applied, 0, sizeof( applied ) );
	for ( t = 0; t < triangleCount; t++ ) {
		if ( triangles[t].layer == layer ) {
			CL_DecalsTriangle( rgba, image, &triangles[t], origin, anchor->normal,
			                   rotatedRight, rotatedUp, MAX( 1.0f, size * 0.42f ), flipX );
		}
	}
}

int CL_DecalsCopyOpposite( paintshopSticker_t *sticker ) {
	static byte sourceMask[PAINTSHOP_SIZE * PAINTSHOP_SIZE];
	paintshopSticker_t copy = *sticker;
	int side, layer, texel;

	if ( !CL_DecalsStickerId( sticker->item ) ||
	     sticker->size < PAINTSHOP_STICKER_MIN_SIZE || sticker->size > PAINTSHOP_STICKER_MAX_SIZE ||
	     sticker->rotation < -180 || sticker->rotation > 180 ) return PAINTSHOP_OPPOSITE_NONE;
	side = CL_DecalsOppositeAnchor( &copy );
	if ( !side ) return PAINTSHOP_OPPOSITE_NONE;

	/* Some stock meshes map both sides onto the same texels. A second stamp there would overwrite the first. */
	for ( layer = 0; layer < PAINTSHOP_LAYERS; layer++ ) {
		CL_DecalsStamp( NULL, layer, sticker, NULL, qfalse );
		Com_Memcpy( sourceMask, applied, sizeof( applied ) );
		CL_DecalsStamp( NULL, layer, &copy, NULL, qfalse );
		for ( texel = 0; texel < ARRAY_LEN( applied ); texel++ ) {
			if ( sourceMask[texel] && applied[texel] ) return PAINTSHOP_OPPOSITE_SHARED_ATLAS;
		}
	}
	*sticker = copy;
	return side;
}

/* where CL_DecalsStamp puts a sticker: its anchor, normal and the half
 * extents of its box along the rotated axes */
static qboolean CL_DecalsBox( const paintshopSticker_t *sticker, vec3_t origin, vec3_t normal,
                             vec3_t right, vec3_t up, float *depth ) {
	float size, angle, aspect;
	vec3_t axisRight, axisUp;

	if ( !CL_DecalsHasAnchor( sticker ) || !CL_DecalsStickerId( sticker->item ) ) return qfalse;
	size = sticker->size * 0.075f;
	angle = DEG2RAD( sticker->rotation );
	aspect = paintshopStickers[sticker->item].aspect;
	CL_DecalsAnchorPoint( sticker, origin );
	VectorCopy( triangles[sticker->triangle].normal, normal );
	CL_DecalsAxes( normal, axisRight, axisUp );
	VectorScale( axisRight, cos( angle ), right );
	VectorMA( right, sin( angle ), axisUp, right );
	CrossProduct( normal, right, up );
	VectorScale( right, size / MAX( 1.0f, 1.0f / aspect ), right );
	VectorScale( up, size / MAX( 1.0f, aspect ), up );
	*depth = MAX( 1.0f, size * 0.42f );
	return qtrue;
}

/* the texel of the painted texture under a pick */
qboolean CL_DecalsPickTexel( const paintshopPick_t *pick, int *layer, int *x, int *y ) {
	paintshopSticker_t hit;
	const paintshopTriangle_t *t;
	float a, b, u, v;

	if ( !CL_DecalsPick( pick, &hit ) ) return qfalse;
	t = &triangles[hit.triangle];
	a = hit.u / (float)PAINTSHOP_STICKER_BARY_MAX;
	b = hit.v / (float)PAINTSHOP_STICKER_BARY_MAX;
	u = t->uv[0][0] * ( 1 - a - b ) + t->uv[1][0] * a + t->uv[2][0] * b;
	v = t->uv[0][1] * ( 1 - a - b ) + t->uv[1][1] * a + t->uv[2][1] * b;
	*layer = t->layer;
	*x = Com_Clamp( 0, PAINTSHOP_SIZE - 1, (int)( u * PAINTSHOP_SIZE ) );
	*y = Com_Clamp( 0, PAINTSHOP_SIZE - 1, (int)( v * PAINTSHOP_SIZE ) );
	return qtrue;
}

int CL_DecalsStickerAt( const paintshopPick_t *pick, const paintshopRecipe_t *recipe ) {
	paintshopSticker_t hit;
	vec3_t point, origin, normal, right, up, delta;
	float depth;
	int i;

	if ( !CL_DecalsPick( pick, &hit ) ) return -1;
	CL_DecalsAnchorPoint( &hit, point );
	for ( i = MIN( recipe->stickerCount, PAINTSHOP_MAX_STICKERS ) - 1; i >= 0; i-- ) {
		if ( !CL_DecalsBox( &recipe->stickers[i], origin, normal, right, up, &depth ) ) continue;
		if ( DotProduct( normal, triangles[hit.triangle].normal ) < 0.5f ) continue;
		VectorSubtract( point, origin, delta );
		if ( fabs( DotProduct( delta, normal ) ) > depth ) continue;
		if ( fabs( DotProduct( delta, right ) ) > DotProduct( right, right ) ) continue;
		if ( fabs( DotProduct( delta, up ) ) > DotProduct( up, up ) ) continue;
		return i;
	}
	return -1;
}

qboolean CL_DecalsStickerFrame( const paintshopSticker_t *sticker, paintshopStickerFrame_t *frame ) {
	float depth;
	return CL_DecalsBox( sticker, frame->origin, frame->normal, frame->right, frame->up, &depth );
}

void CL_DecalsDraw( byte *rgba, int layer, const paintshopRecipe_t *recipe ) {
	int i;

	for ( i = 0; i < recipe->stickerCount; i++ ) {
		CL_DecalsStamp( rgba, layer, &recipe->stickers[i], decalImages[i].rgba, ( recipe->flippedStickers & ( 1u << i ) ) != 0 );
	}
}
