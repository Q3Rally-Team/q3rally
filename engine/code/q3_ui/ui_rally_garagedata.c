/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

The garage's catalog (see the header).
*/

#include "ui_local.h"
#include "ui_rally_garagedata.h"
#include "ui_rally_paintshop.h"
#include "ui_rally_offline.h"
#include "ui_rally_garage_labels.h"
#include "ui_rally_frontpage.h"
#include "../game/garage_unlocks.h"
#include "../game/profile_shared.h"

garageCatalog_t garageCatalog;

static char garageList[16384];

void Garage_TitleCase( const char *key, char *out, int size ) {
	char *c;
	qboolean start = qtrue;
	Q_strncpyz( out, key, size );
	for ( c = out; *c; c++ ) {
		if ( *c == '_' ) *c = ' ';
		*c = start ? toupper( (unsigned char)*c ) : tolower( (unsigned char)*c );
		start = !isalpha( (unsigned char)*c );
	}
}

/* -------------------------------------------------------------------------
   Display names for keys like "usa_can_bc-1985" or "bbs_rk_ii"
   ------------------------------------------------------------------------- */

static const char *const garagePlaceWords[][2] = {
	/* Canadian provinces and territories (usa_can_<province>-<year>) */
	{ "alta", "Alberta" }, { "bc", "British Columbia" }, { "man", "Manitoba" }, { "nb", "New Brunswick" },
	{ "nf", "Newfoundland" }, { "ns", "Nova Scotia" }, { "nun", "Nunavut" }, { "nwt", "Northwest Territories" },
	{ "ont", "Ontario" }, { "pei", "P.E. Island" }, { "qbc", "Quebec" }, { "sask", "Saskatchewan" },
	{ "yk", "Yukon" },
	/* names written together or short */
	{ "greatbritain", "Great Britain" }, { "slowenia", "Slovenia" }, { "britishcolumbia", "British Columbia" },
	{ "citizenpotawatomi", "Citizen Potawatomi Nation" }, { "nj", "New Jersey" }, { "ny", "New York" },
	{ "trilium", "Trillium" }, { "ca", "" }
};

static void Garage_Append( char *out, int size, const char *word ) {
	if ( !word[0] ) return;
	if ( out[0] ) Q_strcat( out, size, " " );
	Q_strcat( out, size, word );
}

static qboolean Garage_HasVowel( const char *word ) {
	for ( ; *word; word++ ) if ( strchr( "aeiouy", *word ) ) return qtrue;
	return qfalse;
}

/* one word of a key: a known name, a code in capitals (BBS, RK, GT1, II),
 * a year with a letter ("1997 B"), or a capitalised word */
static void Garage_Word( const char *word, qboolean first, qboolean several, char *out, int size ) {
	char shown[64];
	int i, letters = 0, digits = 0, length = strlen( word );

	for ( i = 0; i < ARRAY_LEN( garagePlaceWords ); i++ ) {
		if ( !strcmp( word, garagePlaceWords[i][0] ) ) {
			Garage_Append( out, size, garagePlaceWords[i][1] );
			return;
		}
	}
	for ( i = 0; i < length; i++ ) {
		if ( isdigit( (unsigned char)word[i] ) ) digits++;
		else letters++;
	}
	if ( length > 3 && length < 64 && !strcmp( word + length - 2, "pc" ) && isdigit( (unsigned char)word[length - 3] ) && letters > 2 ) {
		/* "aero2pc": the rim's name and "2PC" (pieces) */
		char head[64];
		Q_strncpyz( head, word, length - 2 );
		Garage_Word( head, first, several, out, size );
		Garage_Append( out, size, va( "%cPC", word[length - 3] ) );
		return;
	}
	Q_strncpyz( shown, word, sizeof( shown ) );
	if ( digits && letters == 1 && isalpha( (unsigned char)word[length - 1] ) && length > 2 ) {
		/* 1997a */
		shown[length - 1] = '\0';
		Garage_Append( out, size, shown );
		Garage_Append( out, size, va( "%c", toupper( (unsigned char)word[length - 1] ) ) );
		return;
	}
	if ( ( first && several && length <= 3 && !digits ) || ( digits && letters && length <= 4 ) ||
	     ( letters && !digits && !Garage_HasVowel( word ) ) || !strcmp( word, "ii" ) || length == 1 ) {
		for ( i = 0; shown[i]; i++ ) shown[i] = toupper( (unsigned char)shown[i] );
	} else {
		shown[0] = toupper( (unsigned char)shown[0] );
	}
	Garage_Append( out, size, shown );
}

static void Garage_Words( const char *key, qboolean brandFirst, char *out, int size ) {
	char words[GARAGE_KEY + 8], *word, *next;
	qboolean first = qtrue, several;

	Q_strncpyz( words, key, sizeof( words ) );
	for ( word = words; *word; word++ ) {
		if ( *word == '-' ) *word = '_';
		*word = tolower( (unsigned char)*word );
	}
	several = strchr( words, '_' ) != NULL;
	for ( word = words; word && *word; word = next ) {
		next = strchr( word, '_' );
		if ( next ) *next++ = '\0';
		if ( *word ) Garage_Word( word, first && brandFirst, several, out, size );
		first = qfalse;
	}
}

/* plates: "usa_can_bc-1985" British Columbia 1985, "eu_france" France (EU),
 * "usa_russia" Russia (US) */
static void Garage_PlateName( const char *key, char *out, int size ) {
	static const char *const usCountries[] = { "belarus", "kazakhstan", "russia", "ukraine" };
	const char *suffix = "";
	int i;

	out[0] = '\0';
	if ( !Q_stricmp( key, "plate_eu" ) ) { Q_strncpyz( out, "Blank EU plate", size ); return; }
	if ( !Q_stricmp( key, "plate_usa" ) ) { Q_strncpyz( out, "Blank US plate", size ); return; }
	if ( !Q_stricmpn( key, "eu_", 3 ) ) {
		key += 3;
		suffix = " (EU)";
	} else if ( !Q_stricmpn( key, "usa_can_", 8 ) ) {
		key += 8;
	} else if ( !Q_stricmpn( key, "usa_", 4 ) ) {
		key += 4;
		for ( i = 0; i < ARRAY_LEN( usCountries ); i++ ) if ( !Q_stricmp( key, usCountries[i] ) ) suffix = " (US)";
	}
	Garage_Words( key, qfalse, out, size );
	Q_strcat( out, size, suffix );
}

const char *Garage_RankName( int rank ) {
#define GARAGE_RANK_NAME( name, points ) name,
	static const char *names[] = { PROFILE_RANK_TABLE( GARAGE_RANK_NAME ) };
#undef GARAGE_RANK_NAME
	if ( rank >= 0 && rank < (int)ARRAY_LEN( names ) ) return names[rank];
	return va( "rank %d", rank );
}

static qboolean Garage_Exists( const char *path ) {
	fileHandle_t file;
	int length = trap_FS_FOpenFile( path, &file, FS_READ );
	if ( length < 0 ) return qfalse;
	trap_FS_FCloseFile( file );
	return length > 0;
}

/* exporter.find_image: the icon in any of the picture formats */
static qboolean Garage_Image( const char *base, char *out, int size ) {
	static const char *extensions[] = { "tga", "png", "jpg" };
	char path[MAX_QPATH];
	int i;
	for ( i = 0; i < 3; i++ ) {
		Com_sprintf( path, sizeof( path ), "%s.%s", base, extensions[i] );
		if ( Garage_Exists( path ) ) {
			if ( out ) Q_strncpyz( out, base, size );
			return qtrue;
		}
	}
	return qfalse;
}

/* [a-z0-9_-]{1,48}, like ASSET_ID */
static qboolean Garage_ValidKey( const char *key ) {
	int i;
	if ( !key[0] || strlen( key ) >= GARAGE_KEY ) return qfalse;
	for ( i = 0; key[i]; i++ ) {
		if ( !( ( key[i] >= 'a' && key[i] <= 'z' ) || ( key[i] >= '0' && key[i] <= '9' ) || key[i] == '_' || key[i] == '-' ) ) return qfalse;
	}
	return qtrue;
}

static int Garage_Compare( const void *a, const void *b ) {
	return strcmp( (const char *)a, (const char *)b );
}

/* the names in a file list, sorted and without doubles (several paks) */
static int Garage_List( const char *path, const char *extension, char names[][GARAGE_KEY + 8], int max ) {
	int count = trap_FS_GetFileList( path, extension, garageList, sizeof( garageList ) ), found = 0, i, j;
	char *name = garageList;
	for ( i = 0; i < count; i++, name += strlen( name ) + 1 ) {
		int length = strlen( name );
		if ( length && name[length - 1] == '/' ) name[--length] = '\0';
		if ( !length || length >= GARAGE_KEY + 8 ) continue;
		for ( j = 0; j < found && strcmp( names[j], name ); j++ ) ;
		if ( j < found || found >= max ) continue;
		Q_strncpyz( names[found++], name, GARAGE_KEY + 8 );
	}
	qsort( names, found, sizeof( names[0] ), Garage_Compare );
	return found;
}

static void Garage_PaintLabel( const char *vehicle, const char *key, char *name ) {
	paintshopRecipe_t recipe;
	const char *given = UI_PaintshopCustomPaint( key ) ? UI_PaintshopDesignName( vehicle, key ) : NULL;

	if ( given && given[0] ) {
		/* the name given in the Paintshop or the gallery's */
		Q_strncpyz( name, given, GARAGE_NAME );
	} else if ( UI_PaintshopRecipe( key, &recipe ) ) {
		const char *kind = recipe.finish == PAINTSHOP_FINISH_METALLIC ? "Metallic" :
		                   recipe.finish == PAINTSHOP_FINISH_PEARL ? "Pearl" : "Custom";
		if ( recipe.number[0] ) {
			Com_sprintf( name, GARAGE_NAME, "%s #%06X / No. %s", kind, recipe.color[PAINTSHOP_BODY_COLOR], recipe.number );
		} else if ( recipe.color[PAINTSHOP_PANEL_COLOR] != PAINTSHOP_FACTORY_COLOR ) {
			Com_sprintf( name, GARAGE_NAME, "%s #%06X + #%06X", kind,
			             recipe.color[PAINTSHOP_BODY_COLOR], recipe.color[PAINTSHOP_PANEL_COLOR] );
		} else {
			const char *style = recipe.stripes == PAINTSHOP_TWIN_STRIPES ? " / Twin stripes" :
			                    recipe.stripes == PAINTSHOP_SINGLE_STRIPE ? " / Single stripe" : "";
			Com_sprintf( name, GARAGE_NAME, "%s #%06X%s", kind, recipe.color[PAINTSHOP_BODY_COLOR], style );
		}
	} else if ( !Q_strncmp( key, PAINTSHOP_DESIGN_KEY_PREFIX, sizeof( PAINTSHOP_DESIGN_KEY_PREFIX ) - 1 ) ) {
		Q_strncpyz( name, "Custom decals", GARAGE_NAME );
	} else {
		Garage_TitleCase( key, name, GARAGE_NAME );
	}
}

/* build_showroom.py options(): <key>.skin with an icon_<key> */
static int Garage_Skins( const char *where, garageOption_t *options, int max ) {
	static char names[256][GARAGE_KEY + 8];
	char folder[MAX_QPATH], icon[MAX_QPATH];
	int count, found = 0, i;
	Q_strncpyz( folder, where, sizeof( folder ) );	/* where may be a va() */
	count = Garage_List( folder, ".skin", names, 256 );
	for ( i = 0; i < count && found < max; i++ ) {
		char key[GARAGE_KEY + 8];
		COM_StripExtension( names[i], key, sizeof( key ) );
		Com_sprintf( icon, sizeof( icon ), "%s/icon_%s", folder, key );
		if ( !Garage_ValidKey( key ) || !Garage_Image( icon, NULL, 0 ) ) continue;
		memset( &options[found], 0, sizeof( options[found] ) );
		Q_strncpyz( options[found].key, key, GARAGE_KEY );
		Garage_PaintLabel( !Q_stricmpn( folder, "models/players/", 15 ) ? folder + 15 : folder, key, options[found].name );
		found++;
	}
	return found;
}

/* the 3D rims: models/rims/<key>.md3 with an icon_<key> (rally_wheels.h) */
static int Garage_Rims( garageOption_t *options, int max ) {
	static char names[256][GARAGE_KEY + 8];
	int count, found = 0, i;

	count = Garage_List( RALLY_RIM_FOLDER, ".md3", names, 256 );
	for ( i = 0; i < count && found < max; i++ ) {
		char key[GARAGE_KEY + 8];
		COM_StripExtension( names[i], key, sizeof( key ) );
		if ( !Rally_IsRimDesign( key ) || !Garage_ValidKey( key ) || !Garage_Image( va( RALLY_RIM_ICON, key ), NULL, 0 ) ) continue;
		memset( &options[found], 0, sizeof( options[found] ) );
		Q_strncpyz( options[found].key, key, GARAGE_KEY );
		Garage_TitleCase( key, options[found].name, GARAGE_NAME );
		found++;
	}
	return found;
}

int Garage_IncludePaint( int vehicle, const char *key ) {
	garageVehicle_t *v = &garageCatalog.vehicle[vehicle];
	garageOption_t *option;
	int i = Garage_FindOption( v->paint, v->paints, key );

	if ( i >= 0 ) {
		/* a design saved again may have a new name */
		if ( UI_PaintshopCustomPaint( key ) ) Garage_PaintLabel( v->key, key, v->paint[i].name );
		return i;
	}
	if ( v->paints >= GARAGE_MAX_PAINTS || !Garage_ValidKey( key ) ||
	     !Garage_Exists( va( "models/players/%s/%s.skin", v->key, key ) ) ||
	     !Garage_Image( va( "models/players/%s/icon_%s", v->key, key ), NULL, 0 ) ) return -1;

	i = v->paints++;
	option = &v->paint[i];
	memset( option, 0, sizeof( *option ) );
	Q_strncpyz( option->key, key, sizeof( option->key ) );
	Garage_PaintLabel( v->key, key, option->name );
	return i;
}

void Garage_LoadCatalog( void ) {
	static char names[256][GARAGE_KEY + 8];
	garageCatalog_t *c = &garageCatalog;
	int count, i, j;

	if ( c->loaded ) return;
	memset( c, 0, sizeof( *c ) );
	c->loaded = qtrue;

	count = Garage_List( "models/players", "/", names, 256 );
	for ( i = 0; i < count && c->vehicles < GARAGE_MAX_VEHICLES; i++ ) {
		garageVehicle_t *v = &c->vehicle[c->vehicles];
		if ( !Garage_ValidKey( names[i] ) || !Garage_Exists( va( "models/players/%s/body.md3", names[i] ) ) ) continue;
		Q_strncpyz( v->key, names[i], sizeof( v->key ) );
		WS_VehicleName( v->key, v->name, sizeof( v->name ) );
		v->rank = 0;
#define GARAGE_CAR_RANK( id, label, unlock ) if ( !strcmp( v->key, id ) ) v->rank = unlock;
		GARAGE_CAR_UNLOCKS( GARAGE_CAR_RANK )
#undef GARAGE_CAR_RANK
		v->paints = Garage_Skins( va( "models/players/%s", v->key ), v->paint, GARAGE_MAX_PAINTS );
		for ( j = 0; j < v->paints; j++ ) {
			garageOption_t *p = &v->paint[j];
#define GARAGE_PAINT_LABEL( car, paint, label ) if ( !strcmp( v->key, car ) && !strcmp( p->key, paint ) ) Q_strncpyz( p->name, label, sizeof( p->name ) );
#define GARAGE_SKIN_UNLOCK( id, label, unlock ) if ( !strcmp( p->key, id ) ) { Q_strncpyz( p->name, label, sizeof( p->name ) ); p->rank = unlock; }
			UI_PAINT_LABELS( GARAGE_PAINT_LABEL )
			GARAGE_SKIN_UNLOCKS( GARAGE_SKIN_UNLOCK )
#undef GARAGE_PAINT_LABEL
#undef GARAGE_SKIN_UNLOCK
		}
		if ( v->paints ) c->vehicles++;
	}

	c->wheels = Garage_Rims( c->wheel, GARAGE_MAX_WHEELS );
	for ( j = 0; j < c->wheels; j++ ) {
#define GARAGE_WHEEL_LABEL( id, label ) if ( !strcmp( c->wheel[j].key, id ) ) Q_strncpyz( c->wheel[j].name, label, GARAGE_NAME );
		UI_WHEEL_LABELS( GARAGE_WHEEL_LABEL )
#undef GARAGE_WHEEL_LABEL
	}
	c->heads = Garage_Skins( "models/players/heads", c->head, GARAGE_MAX_HEADS );

	/* plates: the pictures themselves, not the player's own */
	count = Garage_List( "models/players/plates", "", names, 256 );
	for ( i = 0; i < count && c->plates < GARAGE_MAX_PLATES; i++ ) {
		char key[GARAGE_KEY + 8], *ext = strrchr( names[i], '.' );
		int k;
		if ( !ext || ( Q_stricmp( ext, ".tga" ) && Q_stricmp( ext, ".jpg" ) && Q_stricmp( ext, ".png" ) ) ) continue;
		COM_StripExtension( names[i], key, sizeof( key ) );
		for ( k = 0; key[k]; k++ ) key[k] = tolower( (unsigned char)key[k] );
		if ( !Garage_ValidKey( key ) || !Q_stricmpn( key, "player", 6 ) ) continue;
		if ( Garage_FindOption( c->plate, c->plates, key ) >= 0 ) continue;
		memset( &c->plate[c->plates], 0, sizeof( c->plate[0] ) );
		Q_strncpyz( c->plate[c->plates].key, key, GARAGE_KEY );
		Q_strncpyz( c->plateFile[c->plates], names[i], sizeof( c->plateFile[0] ) );
		COM_StripExtension( names[i], key, sizeof( key ) );
		c->plateAspect[c->plates] = Offline_AssetAspect( va( "models/players/plates/%s", key ) );
		Garage_PlateName( c->plate[c->plates].key, c->plate[c->plates].name, GARAGE_NAME );
		c->plates++;
	}
}

int Garage_FindVehicle( const char *key ) {
	int i;
	for ( i = 0; i < garageCatalog.vehicles; i++ ) {
		if ( !strcmp( garageCatalog.vehicle[i].key, key ) ) return i;
	}
	return -1;
}

int Garage_FindOption( const garageOption_t *options, int count, const char *key ) {
	int i;
	for ( i = 0; i < count; i++ ) {
		if ( !strcmp( options[i].key, key ) ) return i;
	}
	return -1;
}

void Garage_PaintIcon( int vehicle, int paint, char *out, int size ) {
	Com_sprintf( out, size, "models/players/%s/icon_%s", garageCatalog.vehicle[vehicle].key, garageCatalog.vehicle[vehicle].paint[paint].key );
}

void Garage_OptionIcon( const char *folder, const garageOption_t *option, char *out, int size ) {
	Com_sprintf( out, size, "models/players/%s/icon_%s", folder, option->key );
}

void Garage_PlatePath( int plate, char *out, int size ) {
	/* The filesystem strips the leading slash. The renderer keeps it in the shader name,
	   so the 2D preview uses the raw texture instead of the model's lightingdiffuse shader. */
	Com_sprintf( out, size, "/models/players/plates/%s", garageCatalog.plateFile[plate] );
}
