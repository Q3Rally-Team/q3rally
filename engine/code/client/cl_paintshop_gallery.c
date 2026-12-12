/*
 * Native Q3Rally Paintshop gallery. Distributed under GPL-2.0-or-later.
 */
#include "client.h"
#include "../qcommon/json.h"
#include "../qcommon/paintshop_gallery.h"

static struct {
	galleryPage_t page;
	char layout[GALLERY_PAGE_SIZE][9];
	char recipes[GALLERY_PAGE_SIZE][PAINTSHOP_DESIGN_BYTES];
	galleryAction_t pending;
	qboolean mine;
} gallery;

static qboolean Gallery_Id( const char *id ) {
	return *id >= '1' && *id <= '9' && strlen( id ) < GALLERY_ID_SIZE &&
	       id[strspn( id, "0123456789" )] == '\0';
}

static qboolean Gallery_Text( const char *name ) {
	return *name && name[strspn( name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ._'-" )] == '\0';
}

static qboolean Gallery_String( const char *object, const char *end, const char *field, char *out, size_t size ) {
	const char *value = JSON_ObjectGetNamedValue( object, end, field );
	return JSON_ValueGetType( value, end ) == JSONTYPE_STRING && JSON_ValueGetString( value, end, out, size ) < size;
}

static qboolean Gallery_Read( const char *json ) {
	const char *end = json + strlen( json ), *rows, *row;

	if ( JSON_ValueGetType( json, end ) != JSONTYPE_OBJECT ||
	     !Gallery_String( json, end, "next", gallery.page.next, sizeof( gallery.page.next ) ) ||
	     ( gallery.page.next[0] && !Gallery_Id( gallery.page.next ) ) ) return qfalse;
	rows = JSON_ObjectGetNamedValue( json, end, "entries" );
	if ( JSON_ValueGetType( rows, end ) != JSONTYPE_ARRAY ) return qfalse;
	for ( row = JSON_ArrayGetFirstValue( rows, end ); row; row = JSON_ArrayGetNextValue( row, end ) ) {
		const int i = gallery.page.count;
		galleryEntry_t *entry;

		if ( i == GALLERY_PAGE_SIZE || JSON_ValueGetType( row, end ) != JSONTYPE_OBJECT ) return qfalse;
		entry = &gallery.page.entries[i];
		if ( !Gallery_String( row, end, "id", entry->id, sizeof( entry->id ) ) || !Gallery_Id( entry->id ) ||
		     !Gallery_String( row, end, "name", entry->name, sizeof( entry->name ) ) || !Gallery_Text( entry->name ) ||
		     !Gallery_String( row, end, "author", entry->author, sizeof( entry->author ) ) || !Gallery_Text( entry->author ) ||
		     !Gallery_String( row, end, "vehicle", entry->vehicle, sizeof( entry->vehicle ) ) ||
		     !Gallery_String( row, end, "layout", gallery.layout[i], sizeof( gallery.layout[i] ) ) ||
		     !Gallery_String( row, end, "recipe", gallery.recipes[i], sizeof( gallery.recipes[i] ) ) ) return qfalse;
		gallery.page.count++;
	}
	return qtrue;
}

static void Gallery_Complete( int status, const char *json ) {
	if ( status == 401 || status == 403 ) {
		gallery.page.status = GALLERY_AUTH_REQUIRED;
	} else if ( status == 429 ) {
		gallery.page.status = GALLERY_RATE_LIMITED;
	} else if ( status == 200 && gallery.pending <= GALLERY_MINE && Gallery_Read( json ) ) {
		gallery.page.status = GALLERY_READY;
	} else if ( ( status == 200 || status == 201 ) && gallery.pending == GALLERY_PUBLISH ) {
		char id[GALLERY_ID_SIZE];
		gallery.page.status = Gallery_String( json, json + strlen( json ), "id", id, sizeof( id ) ) && Gallery_Id( id )
		                      ? GALLERY_PUBLISHED : GALLERY_UNAVAILABLE;
	} else if ( status == 200 && gallery.pending == GALLERY_REMOVE ) {
		const char *end = json + strlen( json );
		const char *removed = JSON_ObjectGetNamedValue( json, end, "removed" );
		gallery.page.status = removed && end - removed >= 4 && !strncmp( removed, "true", 4 )
		                      ? GALLERY_REMOVED : GALLERY_UNAVAILABLE;
	} else {
		gallery.page.status = status >= 400 && status < 500 && status != 404 ? GALLERY_REJECTED : GALLERY_UNAVAILABLE;
	}
	if ( gallery.page.status != GALLERY_READY ) gallery.page.count = 0;
}

static int Gallery_Request( int action, int index, const char *text, const char *vehicle, const paintshopRecipe_t *recipe ) {
	char query[64] = "", key[65], body[PAINTSHOP_DESIGN_BYTES + 160];
	const char *post = NULL;

	if ( gallery.page.status == GALLERY_LOADING ) return 0;
	if ( action != GALLERY_PUBLIC &&
	     ( !SV_LadderGalleryCredential( key, sizeof( key ) ) || strlen( key ) != 64 ||
	       key[strspn( key, "0123456789abcdefABCDEF" )] ) ) {
		gallery.page.status = GALLERY_AUTH_REQUIRED;
		gallery.page.count = 0;
		return 0;
	}
	switch ( action ) {
	case GALLERY_PUBLIC:
	case GALLERY_MINE:
		if ( text && *text && !Gallery_Id( text ) ) return 0;
		Com_sprintf( query, sizeof( query ), "?%sbefore=%s", action == GALLERY_MINE ? "mine=1&" : "", text ? text : "" );
		break;
	case GALLERY_PUBLISH: {
		char layout[9], encoded[PAINTSHOP_DESIGN_BYTES];
		if ( !vehicle || !text || strlen( text ) >= GALLERY_NAME_SIZE || !Gallery_Text( text ) ||
		     !CL_PaintshopEncodeGallery( vehicle, recipe, layout, encoded ) ) {
			gallery.page.status = GALLERY_REJECTED;
			return 0;
		}
		Com_sprintf( body, sizeof( body ), "{\"name\":\"%s\",\"vehicle\":\"%s\",\"layout\":\"%s\",\"recipe\":\"%s\"}",
		             text, vehicle, layout, encoded );
		post = body;
		break;
	}
	case GALLERY_REMOVE:
		if ( !gallery.mine || index < 0 || index >= gallery.page.count || gallery.page.status != GALLERY_READY ) return 0;
		Com_sprintf( query, sizeof( query ), "?remove=%s", gallery.page.entries[index].id );
		post = "";
		break;
	}
	gallery.pending = action;
	gallery.mine = action == GALLERY_MINE;
	gallery.page.count = 0;
	gallery.page.next[0] = '\0';
	gallery.page.status = CL_DL_GalleryRequest( query, action == GALLERY_PUBLIC ? NULL : key, post, Gallery_Complete )
	                      ? GALLERY_LOADING : GALLERY_UNAVAILABLE;
	return gallery.page.status == GALLERY_LOADING;
}

int CL_PaintshopGallery( int action, int index, const char *text, const char *vehicle, const paintshopRecipe_t *recipe, void *result ) {
	switch ( action ) {
	case GALLERY_POLL:
		if ( result ) *(galleryPage_t *)result = gallery.page;
		return gallery.page.status;
	case GALLERY_CLOSE:
		CL_DL_GalleryCancel();
		Com_Memset( &gallery, 0, sizeof( gallery ) );
		return 0;
	case GALLERY_PUBLIC:
	case GALLERY_MINE:
	case GALLERY_PUBLISH:
	case GALLERY_REMOVE:
		return Gallery_Request( action, index, text, vehicle, recipe );
	case GALLERY_PREVIEW:
	case GALLERY_INSTALL: {
		paintshopRecipe_t picked;
		const galleryEntry_t *entry;
		if ( index < 0 || index >= gallery.page.count || gallery.page.status != GALLERY_READY ) return 0;
		entry = &gallery.page.entries[index];
		if ( !CL_PaintshopDecodeGallery( entry->vehicle, gallery.layout[index], gallery.recipes[index], &picked ) ) return 0;
		return CL_Paintshop( action == GALLERY_PREVIEW ? PAINTSHOP_PREVIEW : PAINTSHOP_SAVE, entry->vehicle, &picked, result );
	}
	default:
		return 0;
	}
}
