/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

The garage opens on the four locally saved setups in one 3D room.
Selecting a bay opens its editor. The overview equips a saved setup.
Layout in ui_rally_garagelayout.c, the catalog in ui_rally_garagedata.c.
*/

#include "ui_local.h"
#include "ui_rally_garage.h"
#include "ui_rally_garagedata.h"
#include "ui_rally_garagelayout.h"
#include "ui_rally_library.h"
#include "ui_rally_offline.h"
#include "ui_rally_paintshop.h"
#include "ui_rally_paintshop_gallery.h"
#include "../qcommon/paintshop.h"
#include "ui_rally_rivalslayout.h"

#define GARAGE_ARROW_LEFT	"\x9c"	/* ‹ and › in the body faces (build_ui_fonts.py) */
#define GARAGE_ARROW_RIGHT	"\x9d"
#define GARAGE_ELLIPSIS		"\x9e"

static const vec4_t garageCurrent = { 0x25 / 255.0f, 0x20 / 255.0f, 0x1d / 255.0f, 1.0f };	/* .carousel-current */
static const vec4_t garageMuted   = { 0xbb / 255.0f, 0xbb / 255.0f, 0xbb / 255.0f, 1.0f };	/* #bbb */
static const vec4_t garageCount   = { 0x99 / 255.0f, 0x99 / 255.0f, 0x99 / 255.0f, 1.0f };	/* #999 */

typedef enum { GARAGE_DRAG_NONE, GARAGE_DRAG_PAGE, GARAGE_DRAG_VIEW, GARAGE_DRAG_BAYS } garageDrag_t;

/* the grid of all options of one picker, over the editor */
typedef struct {
	wsRect_t	panel, close, area;
	int			columns, rows, visibleRows;
	float		tileW, tileH, gap;
} garageGrid_t;

typedef struct {
	int		paint, wheel, head, plate;
	char	rimStyle[MAX_QPATH];	/* the rim string: its paint, lip, calipers, finish and tyres
	                                 * (set in the Paintshop) go with whatever design is picked */
	qboolean set;
} garageSetup_t;

typedef struct {
	playerInfo_t car;
	char key[MAX_QPATH * 4];
} garageBayPreview_t;

typedef struct {
	int vehicle;
	garageSetup_t setup;
	qboolean recorded;
	qboolean locked;
} garageFavorite_t;

static struct {
	menuframework_s	menu;
	garageLayout_t	layout;
	wsRect_t		gallery;
	int				vehicle;
	garageSetup_t	setup[GARAGE_MAX_VEHICLES];
	int				rank;
	char			title[GARAGE_NAME + 16];
	char			status[256], overviewStatus[256];
	char			load[GARAGE_SLOTS][GARAGE_NAME * 2 + 16];
	garageFavorite_t	favorite[GARAGE_SLOTS];
	qboolean		overview;
	int				bay, activeBay;
	char			baySaveLabel[24];
	garageBayPreview_t	bayPreview[GARAGE_SLOTS];
	/* the 3D view */
	qboolean		view3d;
	playerInfo_t	car;
	char			carModel[MAX_QPATH * 4];
	float			yaw, elevation, distance;
	garageDrag_t	drag;
	float			dragX, dragY, dragScroll;
	float			baysYaw, dragYaw;		/* the bay hall's camera, swung by a drag */
	qboolean		dragMoved;
	float			scroll;
	/* the bay's setup as it was opened or last saved, for the unsaved-changes question */
	int				openVehicle;
	garageSetup_t	openSetup;
	qboolean		confirm;
	libraryDialog_t	dialog;
	/* keyboard and pad: the picker the arrows work on, and the open grid */
	int				focus;
	int				grid, gridRow, gridCursor;
	float			gridMouseX, gridMouseY;
	garageGrid_t	gridLayout;
} s_garage;

/* -------------------------------------------------------------------------
   The state, as garage.js keeps it
   ------------------------------------------------------------------------- */

static qboolean Garage_Locked( int rank ) {
	return rank > 0 && rank > s_garage.rank;
}

static int Garage_Wrap( int index, int count ) {
	return count > 0 ? ( index % count + count ) % count : 0;
}

static void Garage_DefaultSetup( int vehicle, garageSetup_t *s ) {
	const garageVehicle_t *v = &garageCatalog.vehicle[vehicle];
	int i;

	s->set = qtrue;
	s->paint = 0;
	for ( i = 0; i < v->paints; i++ ) {
		if ( !Garage_Locked( v->paint[i].rank ) ) { s->paint = i; break; }
	}
	s->wheel = Garage_FindOption( garageCatalog.wheel, garageCatalog.wheels, RALLY_DEFAULT_RIM3D );
	if ( s->wheel < 0 ) s->wheel = 0;
	s->rimStyle[0] = '\0';
	s->head = Garage_FindOption( garageCatalog.head, garageCatalog.heads, "classic" );
	if ( s->head < 0 ) s->head = 0;
	s->plate = Garage_FindOption( garageCatalog.plate, garageCatalog.plates, "usa_california" );
	if ( s->plate < 0 ) s->plate = 0;
}

static garageSetup_t *Garage_Setup( int vehicle ) {
	garageSetup_t *s = &s_garage.setup[vehicle];

	if ( !s->set ) Garage_DefaultSetup( vehicle, s );
	return s;
}

/* the rank a rim design needs (garage_unlocks.h), 0: open from the start */
static int Garage_RimRank( int wheel ) {
	return wheel >= 0 && wheel < garageCatalog.wheels ? UI_RimDesignRank( garageCatalog.wheel[wheel].key ) : 0;
}

static qboolean Garage_SetupLocked( int vehicle, const garageSetup_t *s ) {
	const garageVehicle_t *v = &garageCatalog.vehicle[vehicle];
	return Garage_Locked( v->rank ) || Garage_Locked( v->paint[s->paint].rank ) || Garage_Locked( Garage_RimRank( s->wheel ) );
}

static void Garage_SetupValues( int vehicle, const garageSetup_t *s, profile_favorite_car_t *values ) {
	const garageVehicle_t *v = &garageCatalog.vehicle[vehicle];

	Q_strncpyz( values->model, v->key, sizeof( values->model ) );
	Q_strncpyz( values->skin, v->paint[s->paint].key, sizeof( values->skin ) );
	Rally_RimWithDesign( s->rimStyle, garageCatalog.wheel[s->wheel].key, values->rim, sizeof( values->rim ) );
	Q_strncpyz( values->head, garageCatalog.head[s->head].key, sizeof( values->head ) );
	Q_strncpyz( values->plate, garageCatalog.plate[s->plate].key, sizeof( values->plate ) );
}

static void Garage_RefreshStatus( void ) {
	const garageVehicle_t *v = &garageCatalog.vehicle[s_garage.vehicle];
	const garageSetup_t *s = Garage_Setup( s_garage.vehicle );
	const garageOption_t *paint = &v->paint[s->paint];
	int rimRank = Garage_RimRank( s->wheel );
	s_garage.status[0] = '\0';
	if ( Garage_Locked( v->rank ) ) {
		Q_strcat( s_garage.status, sizeof( s_garage.status ), va( "%s unlocks at %s.", v->name, Garage_RankName( v->rank ) ) );
	}
	if ( Garage_Locked( paint->rank ) ) {
		if ( s_garage.status[0] ) Q_strcat( s_garage.status, sizeof( s_garage.status ), " " );
		Q_strcat( s_garage.status, sizeof( s_garage.status ), va( "%s unlocks at %s.", paint->name, Garage_RankName( paint->rank ) ) );
	}
	if ( Garage_Locked( rimRank ) ) {
		if ( s_garage.status[0] ) Q_strcat( s_garage.status, sizeof( s_garage.status ), " " );
		Q_strcat( s_garage.status, sizeof( s_garage.status ),
		          va( "%s unlocks at %s.", garageCatalog.wheel[s->wheel].name, Garage_RankName( rimRank ) ) );
	}
	if ( !s_garage.status[0] && UI_DevUnlock()[0] ) {
		Q_strncpyz( s_garage.status, va( "Developer unlock (%s): every rank is open.", UI_DevUnlock() ), sizeof( s_garage.status ) );
	}
}

static void Garage_UpdateCar( void ) {
	const garageVehicle_t *v = &garageCatalog.vehicle[s_garage.vehicle];
	const garageSetup_t *s = Garage_Setup( s_garage.vehicle );
	char model[MAX_QPATH * 4], skin[MAX_QPATH], rim[MAX_QPATH];
	vec3_t angles;
	Rally_RimWithDesign( s->rimStyle, garageCatalog.wheel[s->wheel].key, rim, sizeof( rim ) );
	Com_sprintf( model, sizeof( model ), "%s/%s %s %s %s", v->key, v->paint[s->paint].key, rim,
	             garageCatalog.head[s->head].key, garageCatalog.plate[s->plate].key );
	if ( s_garage.overview || !s_garage.view3d || !strcmp( model, s_garage.carModel ) ) return;
	Q_strncpyz( s_garage.carModel, model, sizeof( s_garage.carModel ) );
	VectorClear( angles );
	Com_sprintf( skin, sizeof( skin ), "%s/%s", v->key, v->paint[s->paint].key );
	UI_PlayerInfo_SetModel( &s_garage.car, skin, rim,
	                        garageCatalog.head[s->head].key, garageCatalog.plate[s->plate].key );
	UI_PlayerInfo_SetInfo( &s_garage.car, LEGS_IDLE, TORSO_STAND, angles, angles, WP_NONE, qfalse );
}

static void Garage_Select( int vehicle ) {
	s_garage.vehicle = Garage_Wrap( vehicle, garageCatalog.vehicles );
	Garage_Setup( s_garage.vehicle );
	Garage_RefreshStatus();
	Garage_UpdateCar();
}

/* applyInitialSetup(): the setup in use (model, rim, head, plate) */
static void Garage_Initial( void ) {
	char model[MAX_QPATH], value[GARAGE_KEY], *paint;
	int vehicle, option;
	garageSetup_t *s;

	trap_Cvar_VariableStringBuffer( "model", model, sizeof( model ) );
	paint = strchr( model, '/' );
	if ( paint ) *paint++ = '\0';
	vehicle = Garage_FindVehicle( model );
	if ( vehicle < 0 ) {
		vehicle = Garage_FindVehicle( "alpine" );
		if ( vehicle < 0 ) vehicle = 0;
		Garage_Select( vehicle );
		return;
	}
	s = &s_garage.setup[vehicle];
	memset( s, 0, sizeof( *s ) );
	Garage_Setup( vehicle );
	option = paint ? Garage_FindOption( garageCatalog.vehicle[vehicle].paint, garageCatalog.vehicle[vehicle].paints, paint ) : -1;
	if ( option >= 0 ) s->paint = option;
	trap_Cvar_VariableStringBuffer( "rim", value, sizeof( value ) );
	if ( ( option = Garage_FindOption( garageCatalog.wheel, garageCatalog.wheels, Rally_RimDesign( value ) ) ) >= 0 ) s->wheel = option;
	Q_strncpyz( s->rimStyle, value, sizeof( s->rimStyle ) );
	trap_Cvar_VariableStringBuffer( "head", value, sizeof( value ) );
	if ( ( option = Garage_FindOption( garageCatalog.head, garageCatalog.heads, value ) ) >= 0 ) s->head = option;
	trap_Cvar_VariableStringBuffer( "plate", value, sizeof( value ) );
	if ( ( option = Garage_FindOption( garageCatalog.plate, garageCatalog.plates, value ) ) >= 0 ) s->plate = option;
	Garage_Select( vehicle );
}

static qboolean Garage_FileExists( const char *path ) {
	fileHandle_t file;
	int length = trap_FS_FOpenFile( path, &file, FS_READ );
	if ( length < 0 ) return qfalse;
	trap_FS_FCloseFile( file );
	return length > 0;
}

/* what the client checked before it applied or saved a setup */
static qboolean Garage_SetupFiles( int vehicle, const garageSetup_t *s ) {
	const garageVehicle_t *v = &garageCatalog.vehicle[vehicle];
	char plate[MAX_QPATH];
	Garage_PlatePath( s->plate, plate, sizeof( plate ) );
	return Garage_FileExists( va( "models/players/%s/body.md3", v->key ) ) &&
	       Garage_FileExists( va( "models/players/%s/%s.skin", v->key, v->paint[s->paint].key ) ) &&
	       Garage_FileExists( va( RALLY_RIM_MODEL, garageCatalog.wheel[s->wheel].key ) ) &&
	       Garage_FileExists( va( "models/players/heads/%s.md3", garageCatalog.head[s->head].key ) ) &&
	       Garage_FileExists( plate );
}

/* what the editor shows is what the bay holds */
static void Garage_MarkSaved( void ) {
	s_garage.openVehicle = s_garage.vehicle;
	s_garage.openSetup = *Garage_Setup( s_garage.vehicle );
}

/* the same paint, lip, calipers, finish and tyres, whatever the design */
static qboolean Garage_SameRimStyle( const char *a, const char *b ) {
	char ra[MAX_QPATH], rb[MAX_QPATH];
	Rally_RimWithDesign( a, "x", ra, sizeof( ra ) );
	Rally_RimWithDesign( b, "x", rb, sizeof( rb ) );
	return !strcmp( ra, rb );
}

static qboolean Garage_Dirty( void ) {
	const garageSetup_t *s = Garage_Setup( s_garage.vehicle ), *o = &s_garage.openSetup;
	if ( s_garage.overview ) return qfalse;
	return s_garage.vehicle != s_garage.openVehicle || s->paint != o->paint || s->wheel != o->wheel ||
	       !Garage_SameRimStyle( s->rimStyle, o->rimStyle ) || s->head != o->head || s->plate != o->plate;
}

static qboolean Garage_SaveBay( void ) {
	int vehicle = s_garage.vehicle;
	const garageSetup_t *s = Garage_Setup( vehicle );
	profile_favorite_car_t values;
	const char *status;
	qboolean saved = qfalse;

	if ( Garage_SetupLocked( vehicle, s ) ) return qfalse;
	Garage_SetupValues( vehicle, s, &values );
	if ( !Garage_SetupFiles( vehicle, s ) ) {
		status = "Some parts of this setup are missing.";
	} else if ( !UI_Profile_SaveFavorite( s_garage.bay, &values ) ) {
		status = "Could not save this bay. Check that a driver profile is active.";
	} else {
		status = va( "Setup saved in Bay %d.", s_garage.bay + 1 );
		s_garage.overviewStatus[0] = '\0';
		Garage_MarkSaved();
		saved = qtrue;
	}
	Q_strncpyz( s_garage.status, status, sizeof( s_garage.status ) );
	return saved;
}

static qboolean Garage_SavePaint( const profile_favorite_car_t *saved ) {
	garageSetup_t *s = Garage_Setup( s_garage.vehicle );
	int paint = Garage_IncludePaint( s_garage.vehicle, saved->skin );

	if ( paint < 0 || !UI_Profile_SaveFavorite( s_garage.bay, saved ) ) return qfalse;
	s->paint = paint;
	Q_strncpyz( s->rimStyle, saved->rim, sizeof( s->rimStyle ) );	/* the Paintshop also paints the rims */
	Garage_UpdateCar();
	Garage_MarkSaved();		/* the Paintshop saved the whole setup with its paint */
	Q_strncpyz( s_garage.status, va( "Custom paint saved in Bay %d.", s_garage.bay + 1 ), sizeof( s_garage.status ) );
	return qtrue;
}

static void Garage_OpenPaintshop( void ) {
	int vehicle = s_garage.vehicle;
	const garageVehicle_t *v = &garageCatalog.vehicle[vehicle];
	profile_favorite_car_t setup;

	if ( Garage_Locked( v->rank ) || !UI_Profile_GetActiveInfo() ) return;
	Garage_SetupValues( vehicle, Garage_Setup( vehicle ), &setup );
	UI_RallyPaintshopMenu( s_garage.bay, v->name, &setup, Garage_SavePaint );
}

static qboolean Garage_HasFavorite( const garageFavorite_t *f ) {
	return f->vehicle >= 0 && f->setup.paint >= 0;
}

static void Garage_ReadFavorites( void ) {
	int slot;

	for ( slot = 0; slot < GARAGE_SLOTS; slot++ ) {
		garageFavorite_t *f = &s_garage.favorite[slot];
		profile_favorite_car_t saved;
		const garageVehicle_t *v;
		int option;

		memset( &saved, 0, sizeof( saved ) );
		f->recorded = UI_Profile_GetFavorite( slot, &saved );
		f->vehicle = f->recorded ? Garage_FindVehicle( saved.model ) : -1;
		f->setup.paint = -1;
		f->locked = qfalse;
		if ( f->vehicle < 0 ) continue;

		v = &garageCatalog.vehicle[f->vehicle];
		Garage_DefaultSetup( f->vehicle, &f->setup );
		f->setup.paint = Garage_FindOption( v->paint, v->paints, saved.skin );
		if ( !Garage_HasFavorite( f ) ) continue;
		if ( ( option = Garage_FindOption( garageCatalog.wheel, garageCatalog.wheels, Rally_RimDesign( saved.rim ) ) ) >= 0 ) f->setup.wheel = option;
		Q_strncpyz( f->setup.rimStyle, saved.rim, sizeof( f->setup.rimStyle ) );
		if ( ( option = Garage_FindOption( garageCatalog.head, garageCatalog.heads, saved.head ) ) >= 0 ) f->setup.head = option;
		if ( ( option = Garage_FindOption( garageCatalog.plate, garageCatalog.plates, saved.plate ) ) >= 0 ) f->setup.plate = option;
		f->locked = Garage_SetupLocked( f->vehicle, &f->setup );
	}
}

static void Garage_UseCar( int slot ) {
	const garageFavorite_t *f = &s_garage.favorite[slot];
	profile_favorite_car_t values;

	if ( !Garage_HasFavorite( f ) || f->locked ) return;
	if ( !Garage_SetupFiles( f->vehicle, &f->setup ) ) {
		Q_strncpyz( s_garage.overviewStatus, "Some parts of this setup are missing.", sizeof( s_garage.overviewStatus ) );
		return;
	}
	Garage_SetupValues( f->vehicle, &f->setup, &values );
	trap_Cvar_Set( "model", va( "%s/%s", values.model, values.skin ) );
	/* a finish, colour or size set before its rank (older profiles) goes */
	UI_UnlockRimString( values.rim, values.rim, sizeof( values.rim ) );
	trap_Cvar_Set( "rim", values.rim );
	trap_Cvar_Set( "head", values.head );
	trap_Cvar_Set( "plate", values.plate );
	s_garage.activeBay = slot;
	s_garage.bay = slot;
	s_garage.overviewStatus[0] = '\0';
}

/* "Save & use": the bay's setup saved, then driven */
static void Garage_SaveAndUse( void ) {
	int bay = s_garage.bay;

	if ( !Garage_SaveBay() ) return;
	Garage_ReadFavorites();
	Garage_UseCar( bay );
	s_garage.bay = bay;
	Q_strncpyz( s_garage.status, va( "Setup saved in Bay %d and in use.", bay + 1 ), sizeof( s_garage.status ) );
}

static int Garage_ActiveBay( void ) {
	char model[MAX_QPATH], wheel[GARAGE_KEY], head[GARAGE_KEY], plate[GARAGE_KEY];
	int i, matching = -1;

	trap_Cvar_VariableStringBuffer( "model", model, sizeof( model ) );
	trap_Cvar_VariableStringBuffer( "rim", wheel, sizeof( wheel ) );
	trap_Cvar_VariableStringBuffer( "head", head, sizeof( head ) );
	trap_Cvar_VariableStringBuffer( "plate", plate, sizeof( plate ) );
	for ( i = 0; i < GARAGE_SLOTS; i++ ) {
		const garageFavorite_t *f = &s_garage.favorite[i];
		profile_favorite_car_t values;
		if ( !Garage_HasFavorite( f ) || f->locked ) continue;
		Garage_SetupValues( f->vehicle, &f->setup, &values );
		if ( Q_stricmp( model, va( "%s/%s", values.model, values.skin ) ) || !Rally_SameRim( wheel, values.rim ) ||
		     Q_stricmp( head, values.head ) || Q_stricmp( plate, values.plate ) ) continue;
		if ( i == s_garage.activeBay ) return i;
		if ( matching < 0 ) matching = i;
	}
	return matching;
}

static void Garage_ShowBays( void ) {
	s_garage.overview = qtrue;
	s_garage.scroll = 0.0f;
	s_garage.drag = GARAGE_DRAG_NONE;
}

static void Garage_OpenBay( int slot ) {
	const garageFavorite_t *f = &s_garage.favorite[slot];

	s_garage.overview = qfalse;
	s_garage.bay = slot;
	s_garage.focus = s_garage.grid = -1;
	s_garage.scroll = 0.0f;
	s_garage.drag = GARAGE_DRAG_NONE;
	Com_sprintf( s_garage.baySaveLabel, sizeof( s_garage.baySaveLabel ), "Save to Bay %d", slot + 1 );
	if ( Garage_HasFavorite( f ) ) {
		s_garage.setup[f->vehicle] = f->setup;
		Garage_Select( f->vehicle );
	} else if ( f->vehicle >= 0 ) {
		Garage_DefaultSetup( f->vehicle, &s_garage.setup[f->vehicle] );
		Garage_Select( f->vehicle );
	} else {
		Garage_Initial();
	}
	if ( !Garage_HasFavorite( f ) && f->recorded ) {
		Q_strncpyz( s_garage.status, "Saved setup unavailable. You can save a new setup here.", sizeof( s_garage.status ) );
	}
	Garage_MarkSaved();
}

/* "All bays", Esc, right-click: ask first when the setup is not saved */
static void Garage_Back( void ) {
	if ( Garage_Dirty() ) s_garage.confirm = qtrue;
	else Garage_ShowBays();
}

static playerInfo_t *Garage_BayPreview( int slot ) {
	const garageFavorite_t *f = &s_garage.favorite[slot];
	garageBayPreview_t *preview = &s_garage.bayPreview[slot];
	profile_favorite_car_t values;
	char model[MAX_QPATH], key[MAX_QPATH * 4];

	if ( !Garage_HasFavorite( f ) ) return NULL;
	Garage_SetupValues( f->vehicle, &f->setup, &values );
	Com_sprintf( model, sizeof( model ), "%s/%s", values.model, values.skin );
	Com_sprintf( key, sizeof( key ), "%s %s %s %s", model, values.rim, values.head, values.plate );
	if ( strcmp( key, preview->key ) ) {
		Q_strncpyz( preview->key, key, sizeof( preview->key ) );
		UI_PlayerInfo_SetModel( &preview->car, model, values.rim, values.head, values.plate );
	}
	return &preview->car;
}

/* -------------------------------------------------------------------------
   Layout inputs
   ------------------------------------------------------------------------- */

static int Garage_PickerCount( int picker ) {
	switch ( picker ) {
	case 0: return garageCatalog.vehicles;
	case 1: return garageCatalog.vehicle[s_garage.vehicle].paints;
	case 2: return garageCatalog.wheels;
	case 3: return garageCatalog.heads;
	default: return garageCatalog.plates;
	}
}

static int Garage_PickerIndex( int picker ) {
	const garageSetup_t *s = Garage_Setup( s_garage.vehicle );
	switch ( picker ) {
	case 0: return s_garage.vehicle;
	case 1: return s->paint;
	case 2: return s->wheel;
	case 3: return s->head;
	default: return s->plate;
	}
}

/* carouselEntry(): name, lock and picture of an option */
static const char *Garage_Entry( int picker, int index, qboolean *locked, char *icon, int size ) {
	const garageVehicle_t *v;
	*locked = qfalse;
	switch ( picker ) {
	case 0: {
		/* the vehicle with its chosen paint, or its first unlocked one */
		int paint = 0, i;
		v = &garageCatalog.vehicle[index];
		if ( s_garage.setup[index].set ) paint = s_garage.setup[index].paint;
		else {
			for ( i = 0; i < v->paints; i++ ) if ( !Garage_Locked( v->paint[i].rank ) ) { paint = i; break; }
		}
		*locked = Garage_Locked( v->rank );
		if ( icon ) Garage_PaintIcon( index, paint, icon, size );
		return v->name;
	}
	case 1:
		v = &garageCatalog.vehicle[s_garage.vehicle];
		*locked = Garage_Locked( v->paint[index].rank );
		if ( icon ) Garage_PaintIcon( s_garage.vehicle, index, icon, size );
		return v->paint[index].name;
	case 2:
		*locked = Garage_Locked( Garage_RimRank( index ) );
		if ( icon ) Com_sprintf( icon, size, RALLY_RIM_ICON, garageCatalog.wheel[index].key );
		return garageCatalog.wheel[index].name;
	case 3:
		if ( icon ) Garage_OptionIcon( "heads", &garageCatalog.head[index], icon, size );
		return garageCatalog.head[index].name;
	default:
		if ( icon ) Garage_PlatePath( index, icon, size );
		return garageCatalog.plate[index].name;
	}
}

static void Garage_Build( void ) {
	garageLayout_t *l = &s_garage.layout;
	const garageVehicle_t *v = &garageCatalog.vehicle[s_garage.vehicle];
	int i;

	s_garage.rank = UI_Profile_UnlockedRank();
	l->scroll = s_garage.scroll;
	if ( s_garage.overview ) {
		Garage_ReadFavorites();
		s_garage.activeBay = Garage_ActiveBay();
		l->status = s_garage.overviewStatus;
		for ( i = 0; i < GARAGE_SLOTS; i++ ) {
			const garageFavorite_t *f = &s_garage.favorite[i];
			l->slot[i].used = Garage_HasFavorite( f );
			if ( l->slot[i].used ) {
				const garageVehicle_t *fv = &garageCatalog.vehicle[f->vehicle];
				Com_sprintf( s_garage.load[i], sizeof( s_garage.load[i] ), "%s / %s%s", fv->name, fv->paint[f->setup.paint].name,
				             f->locked ? " (Locked)" : "" );
				l->slot[i].load = s_garage.load[i];
			} else {
				l->slot[i].load = f->recorded ? "Setup unavailable" : "Add vehicle";
			}
		}
		Garage_OverviewLayout( l, WS_ViewportWidth(), WS_ViewportHeight() );
	} else {
		Com_sprintf( s_garage.title, sizeof( s_garage.title ), "%s%s", v->name, Garage_Locked( v->rank ) ? " (Locked)" : "" );
		l->vehicle = s_garage.title;
		l->view3d = s_garage.view3d;
		l->paintshopAvailable = trap_Paintshop( PAINTSHOP_AVAILABLE, v->key, NULL, NULL ) != PAINTSHOP_UNAVAILABLE;
		l->status = !s_garage.status[0] && Garage_Dirty() ? "Unsaved changes." : s_garage.status;
		l->baySaveLabel = s_garage.baySaveLabel;
		for ( i = 0; i < GARAGE_PICKERS; i++ ) {
			garagePicker_t *p = &l->picker[i];
			int c;
			p->count = Garage_PickerCount( i );
			p->index = Garage_PickerIndex( i );
			for ( c = 0; c < 3; c++ ) {
				p->locked[c] = qfalse;
				if ( p->count ) Garage_Entry( i, Garage_Wrap( p->index + c - 1, p->count ), &p->locked[c], NULL, 0 );
			}
		}
		Garage_Layout( l, WS_ViewportWidth(), WS_ViewportHeight() );
	}
	s_garage.scroll = l->scroll;
}

/* -------------------------------------------------------------------------
   Drawing (the page is laid out unscrolled; dy moves it)
   ------------------------------------------------------------------------- */

static float garageDY;

static wsRect_t Garage_Moved( const wsRect_t *r ) {
	wsRect_t moved = *r;
	moved.y += garageDY;
	return moved;
}

/* an <img> with object-fit: contain, at an opacity */
static void Garage_DrawImage( const char *name, const wsRect_t *box, float alpha, float aspect, qboolean shadow ) {
	qhandle_t shader = trap_R_RegisterShaderNoMip( name );
	float w = box->w, h = box->h, x, y;
	vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };
	if ( !shader || box->w <= 0.0f || box->h <= 0.0f ) return;
	if ( aspect <= 0.0f ) aspect = Offline_ImageAspect( name );
	if ( w / h > aspect ) w = h * aspect;
	else h = w / aspect;
	x = box->x + ( box->w - w ) * 0.5f;
	y = box->y + garageDY + ( box->h - h ) * 0.5f;
	if ( shadow ) {
		/* filter: drop-shadow(0 1.1rem 1rem #000a): the picture's shape in
		 * black, blurred, 1.1rem down */
		static const float ring[8][2] = { { 1, 0 }, { 0.7f, 0.7f }, { 0, 1 }, { -0.7f, 0.7f }, { -1, 0 }, { -0.7f, -0.7f }, { 0, -1 }, { 0.7f, -0.7f } };
		vec4_t dark = { 0.0f, 0.0f, 0.0f, 0xaa / 255.0f / 9.0f };
		int i;
		trap_R_SetColor( dark );
		trap_R_DrawStretchPic( x, y + 1.1f * WS_REM, w, h, 0, 0, 1, 1, shader );
		for ( i = 0; i < 8; i++ ) {
			trap_R_DrawStretchPic( x + ring[i][0] * 0.5f * WS_REM, y + 1.1f * WS_REM + ring[i][1] * 0.5f * WS_REM, w, h, 0, 0, 1, 1, shader );
		}
	}
	color[3] = alpha;
	trap_R_SetColor( color );
	trap_R_DrawStretchPic( x, y, w, h, 0, 0, 1, 1, shader );
	trap_R_SetColor( NULL );
}

/* white-space: nowrap; text-overflow: ellipsis; centred or left */
static void Garage_DrawClipped( const wsTextStyle_t *style, const char *text, float x, float w, float y, const float *color,
                                qboolean center ) {
	char shown[GARAGE_NAME * 2 + 8];
	float width = WS_TextWidth( style, text, strlen( text ) );
	int length;
	if ( width <= w + 0.01f ) {
		WS_DrawText( style, center ? x + ( w - width ) * 0.5f : x, y, text, strlen( text ), color );
		return;
	}
	for ( length = strlen( text ); length > 0; length-- ) {
		Q_strncpyz( shown, text, length + 1 );
		Q_strcat( shown, sizeof( shown ), GARAGE_ELLIPSIS );
		if ( WS_TextWidth( style, shown, strlen( shown ) ) <= w + 0.01f ) break;
	}
	if ( !length ) Q_strncpyz( shown, GARAGE_ELLIPSIS, sizeof( shown ) );
	WS_SetClipX( x, x + w );
	WS_DrawText( style, x, y, shown, strlen( shown ), color );
	WS_SetClipX( 0.0f, 0.0f );
}

static void Garage_DrawName( const wsTextStyle_t *style, const char *text, float x, float w, float y, const float *color ) {
	Garage_DrawClipped( style, text, x, w, y, color, qtrue );
}

static void Garage_Fade( const float *in, float alpha, vec4_t out ) {
	Vector4Copy( in, out );
	out[3] *= alpha;
}

static const vec4_t garageRowHover = { 0x2e / 255.0f, 0x2a / 255.0f, 0x27 / 255.0f, 1.0f };

/* a picker's row: picture, label and name, count and chevron */
static void Garage_DrawRow( int picker, const garagePicker_t *p, qboolean hover ) {
	const garageCard_t *c = &p->card[1];
	wsRect_t box = Garage_Moved( &p->box );
	wsTextStyle_t name, label, mono, chevron = { WS_BODY_BOLD, 1.6f * WS_REM, 0.0f, 1.6f * WS_REM, qfalse };
	char icon[MAX_QPATH], count[32], shown[64];
	qboolean locked;
	const char *text;
	vec4_t white;
	float right = box.x + box.w - 2.2f * WS_REM, x;

	if ( !p->count ) return;
	text = Garage_Entry( picker, p->index, &locked, icon, sizeof( icon ) );
	WS_FillRect( box.x, box.y, box.w, box.h, hover ? garageRowHover : garageCurrent );
	WS_FillRect( box.x, box.y + box.h - 2.0f, box.w, 2.0f, wsAccent );
	Garage_DrawImage( icon, &c->image, locked ? 0.5f : 1.0f, picker == GARAGE_PLATE ? garageCatalog.plateAspect[p->index] : 0.0f, qfalse );

	WS_LabelStyle( &label );
	label.uppercase = qtrue;
	WS_Transform( &label, garagePickerLabel[picker], shown, sizeof( shown ) );
	WS_DrawText( &label, c->nameX, c->countY + garageDY, shown, strlen( shown ), garageMuted );
	if ( locked ) {
		x = c->nameX + WS_TextWidth( &label, shown, strlen( shown ) ) + 0.6f * WS_REM;
		WS_Transform( &label, "Locked", shown, sizeof( shown ) );
		WS_DrawText( &label, x, c->countY + garageDY, shown, strlen( shown ), wsAccent );
	}
	WS_BodyStyle( &name );
	name.font = WS_BODY_BOLD;
	name.size = 1.0f * WS_REM;
	name.lineHeight = WS_LU( 1.5f * 0.95f * WS_REM );
	Garage_Fade( wsWhite, locked ? 0.6f : 1.0f, white );
	Garage_DrawClipped( &name, text, c->nameX, c->nameW, c->nameY + garageDY, white, qfalse );

	mono.font = WS_MONO;
	mono.size = 0.75f * WS_REM;
	mono.spacing = 0.0f;
	mono.lineHeight = 14.0f;
	mono.uppercase = qfalse;
	Com_sprintf( count, sizeof( count ), "%d / %d", p->index + 1, p->count );
	WS_DrawText( &mono, right - WS_TextWidth( &mono, count, strlen( count ) ), box.y + ( box.h - mono.lineHeight ) * 0.5f,
	             count, strlen( count ), garageCount );
	WS_DrawText( &chevron, box.x + box.w - 1.5f * WS_REM, box.y + ( box.h - chevron.lineHeight ) * 0.5f,
	             GARAGE_ARROW_RIGHT, 1, hover ? wsAccent : wsWhite );
}

/* a button as wide as its column, its label centred on each line */
static void Garage_DrawWide( const wsRect_t *r, const char *label, const wsLines_t *lines, qboolean secondary, qboolean disabled ) {
	wsTextStyle_t bold;
	wsRect_t box = Garage_Moved( r );
	vec4_t text;
	char shown[128];
	int i, c;
	float alpha = disabled ? 0.45f : 1.0f;
	const float *t = secondary ? wsWhite : wsButtonText;

	Library_DrawButton( &box, "", secondary, disabled );
	WS_BodyStyle( &bold );
	bold.font = WS_BODY_BOLD;
	/* the button is one group at .45 (see Library_DrawButton) */
	for ( c = 0; c < 3; c++ ) text[c] = alpha * t[c] + ( 1.0f - alpha ) * wsSurface[c];
	text[3] = 1.0f;
	WS_Transform( &bold, label, shown, sizeof( shown ) );
	for ( i = 0; i < lines->count; i++ ) {
		float w = WS_TextWidth( &bold, shown + lines->start[i], lines->length[i] );
		WS_DrawText( &bold, box.x + ( box.w - w ) * 0.5f, box.y + 1.0f + WS_LU( WS_BUTTON_PAD_Y ) + i * WS_BODY_LINE,
		             shown + lines->start[i], lines->length[i], text );
	}
}

static void Garage_DrawH2( const wsTextStyle_t *h2, float x, float y, const char *text ) {
	char shown[64];
	WS_Transform( h2, text, shown, sizeof( shown ) );
	WS_DrawText( h2, x, y, shown, strlen( shown ), wsWhite );
}

static void Garage_DrawSection( const wsRect_t *r, qboolean showroom ) {
	wsRect_t box = Garage_Moved( r );
	WS_DrawSection( &box, showroom );
}

static qboolean Garage_Inside( const wsRect_t *r, float x, float y ) {
	wsRect_t moved = Garage_Moved( r );
	return Library_Inside( &moved, x, y );
}

static int Garage_BayAt( float x, float y ) {
	garageLayout_t *l = &s_garage.layout;
	int i;

	if ( Garage_Inside( &l->baysScene, x, y ) ) {
		return UI_GarageBayAt( x - l->baysScene.x, y - l->baysScene.y - garageDY,
		                       l->baysScene.w, l->baysScene.h, GARAGE_SLOTS, s_garage.baysYaw );
	}
	for ( i = 0; i < GARAGE_SLOTS; i++ ) {
		if ( Garage_Inside( &l->slot[i].box, x, y ) ) return i;
	}
	return -1;
}

static void Garage_DrawOverview( const garageLayout_t *l, const wsTextStyle_t *body ) {
	playerInfo_t *cars[GARAGE_SLOTS];
	wsRect_t scene = Garage_Moved( &l->baysScene );
	float x, y;
	int i, hovered;

	Library_Cursor( &x, &y );
	hovered = s_garage.drag == GARAGE_DRAG_BAYS && s_garage.dragMoved ? -1 : Garage_BayAt( x, y );
	Garage_DrawSection( &l->bays, qfalse );
	WS_FillRect( scene.x, scene.y, scene.w, scene.h, wsSurface );
	for ( i = 0; i < GARAGE_SLOTS; i++ ) cars[i] = Garage_BayPreview( i );
	UI_DrawGarageBays( scene.x, scene.y, scene.w, scene.h, s_garage.baysYaw, cars, GARAGE_SLOTS,
	                   hovered >= 0 ? hovered : s_garage.activeBay, uis.realtime );
	{
		/* how to look round, in the scene's corner */
		static const char hint[] = "Drag to look around";
		wsTextStyle_t small = *body;
		vec4_t color = { 1.0f, 1.0f, 1.0f, 0.55f };
		small.size = 0.8f * WS_REM;
		small.lineHeight = WS_LU( 1.5f * small.size );
		WS_DrawText( &small, scene.x + scene.w - WS_TextWidth( &small, hint, strlen( hint ) ) - 0.75f * WS_REM,
		             scene.y + scene.h - small.lineHeight - 0.5f * WS_REM, hint, strlen( hint ), color );
	}
	for ( i = 0; i < GARAGE_SLOTS; i++ ) {
		const garageSlot_t *slot = &l->slot[i];
		qboolean active = i == s_garage.activeBay;
		char label[32];

		Com_sprintf( label, sizeof( label ), active ? "Bay %d \xb7 In use" : "Bay %d", i + 1 );
		WS_DrawText( body, slot->box.x, slot->labelY + garageDY, label, strlen( label ),
		             i == hovered || active ? wsAccent : wsWhite );
		Garage_DrawWide( &slot->loadButton, slot->load, &slot->loadLines, qtrue, qfalse );
		if ( slot->used ) {
			Garage_DrawWide( &slot->use, GARAGE_USE_CAR, &slot->useLines, qfalse, active || s_garage.favorite[i].locked );
		}
	}
	WS_DrawLines( body, l->bays.x + l->page.sectionPad, l->statusY + garageDY, l->status, &l->statusLines, garageMuted );
	if ( l->pageBar ) WS_DrawScrollbar( &l->viewport, &l->pageThumb );
}

/* -------------------------------------------------------------------------
   The grid: every option of a picker at once
   ------------------------------------------------------------------------- */

static const vec4_t garageScrim = { 0.0f, 0.0f, 0.0f, 0.62f };
static const vec4_t garageHover = { 0x2e / 255.0f, 0x2a / 255.0f, 0x27 / 255.0f, 1.0f };

static void Garage_GridLayout( void ) {
	garageGrid_t *g = &s_garage.gridLayout;
	float vw = WS_ViewportWidth(), vh = WS_ViewportHeight(), pad = 1.5f * WS_REM;
	int count = Garage_PickerCount( s_garage.grid );

	g->gap = 0.5f * WS_REM;
	g->panel.w = WS_Round( MIN( vw - 2.0f * WS_REM, 64.0f * WS_REM ) );
	g->panel.h = WS_Round( MIN( vh - 2.0f * WS_REM, 46.0f * WS_REM ) );
	g->panel.x = WS_Round( ( vw - g->panel.w ) * 0.5f );
	g->panel.y = WS_Round( ( vh - g->panel.h ) * 0.5f );
	g->close.w = WS_ButtonWidth( "Close" );
	g->close.h = WS_BUTTON_HEIGHT;
	g->close.x = g->panel.x + g->panel.w - pad - g->close.w;
	g->close.y = g->panel.y + pad - 4.0f;
	g->area.x = g->panel.x + pad;
	g->area.y = g->panel.y + pad + WS_LABEL_LINE + 0.5f * WS_REM + 2.2f * WS_REM + WS_REM;
	g->area.w = g->panel.w - 2.0f * pad - 14.0f;
	g->area.h = g->panel.y + g->panel.h - pad - WS_BODY_LINE - 0.5f * WS_REM - g->area.y;
	g->columns = (int)( ( g->area.w + g->gap ) / ( 8.5f * WS_REM + g->gap ) );
	if ( g->columns < 2 ) g->columns = 2;
	g->tileW = ( g->area.w - ( g->columns - 1 ) * g->gap ) / g->columns;
	g->tileH = WS_Round( g->tileW * 0.5f + 2.7f * WS_REM );
	g->rows = ( count + g->columns - 1 ) / g->columns;
	g->visibleRows = (int)( ( g->area.h + g->gap ) / ( g->tileH + g->gap ) );
	if ( g->visibleRows < 1 ) g->visibleRows = 1;
	if ( s_garage.gridRow > g->rows - g->visibleRows ) s_garage.gridRow = g->rows - g->visibleRows;
	if ( s_garage.gridRow < 0 ) s_garage.gridRow = 0;
}

/* a tile's box, qfalse when its row is scrolled away */
static qboolean Garage_GridTile( int index, wsRect_t *r ) {
	const garageGrid_t *g = &s_garage.gridLayout;
	int row = index / g->columns - s_garage.gridRow;

	if ( row < 0 || row >= g->visibleRows ) return qfalse;
	r->x = WS_Round( g->area.x + ( index % g->columns ) * ( g->tileW + g->gap ) );
	r->y = g->area.y + row * ( g->tileH + g->gap );
	r->w = WS_Round( g->tileW );
	r->h = g->tileH;
	return qtrue;
}

static int Garage_GridAt( float x, float y ) {
	int i, count = Garage_PickerCount( s_garage.grid );
	wsRect_t r;

	for ( i = s_garage.gridRow * s_garage.gridLayout.columns; i < count; i++ ) {
		if ( !Garage_GridTile( i, &r ) ) break;
		if ( Library_Inside( &r, x, y ) ) return i;
	}
	return -1;
}

static void Garage_GridShow( int index ) {
	const garageGrid_t *g = &s_garage.gridLayout;
	int row = index / g->columns;

	if ( row < s_garage.gridRow ) s_garage.gridRow = row;
	if ( row >= s_garage.gridRow + g->visibleRows ) s_garage.gridRow = row - g->visibleRows + 1;
}

static void Garage_OpenGrid( int picker ) {
	if ( Garage_PickerCount( picker ) < 2 ) return;
	s_garage.grid = picker;
	s_garage.focus = picker;
	s_garage.gridCursor = Garage_PickerIndex( picker );
	Library_Cursor( &s_garage.gridMouseX, &s_garage.gridMouseY );
	s_garage.gridRow = 0;
	Garage_GridLayout();
	s_garage.gridRow = s_garage.gridCursor / s_garage.gridLayout.columns - s_garage.gridLayout.visibleRows / 2;
	Garage_GridLayout();
}

static void Garage_DrawGrid( void ) {
	garageGrid_t *g = &s_garage.gridLayout;
	wsTextStyle_t heading = { WS_CONDENSED, 2.2f * WS_REM, 0.0f, 2.2f * WS_REM, qtrue };
	wsTextStyle_t name, small;
	char shown[64], icon[MAX_QPATH];
	int i, count = Garage_PickerCount( s_garage.grid ), current = Garage_PickerIndex( s_garage.grid ), hover;
	float x, y, savedDY = garageDY;
	wsRect_t r;

	Garage_GridLayout();
	Library_Cursor( &x, &y );
	/* the mouse takes over the highlight when it moves */
	if ( x != s_garage.gridMouseX || y != s_garage.gridMouseY ) {
		s_garage.gridMouseX = x;
		s_garage.gridMouseY = y;
		if ( ( hover = Garage_GridAt( x, y ) ) >= 0 ) s_garage.gridCursor = hover;
	}
	garageDY = 0.0f;
	WS_FillRect( 0, 0, WS_ViewportWidth(), WS_ViewportHeight(), garageScrim );
	WS_FillRect( g->panel.x, g->panel.y, g->panel.w, g->panel.h, wsLine );
	WS_FillRect( g->panel.x + 1, g->panel.y + 1, g->panel.w - 2, g->panel.h - 2, wsSurface );
	WS_FillRect( g->panel.x, g->panel.y, g->panel.w, 4, wsAccent );
	WS_DrawLabel( g->area.x, g->panel.y + 1.5f * WS_REM, va( "Bay %d / %d options", s_garage.bay + 1, count ), NULL );
	WS_Transform( &heading, va( "Choose %s", garagePickerLabel[s_garage.grid] ), shown, sizeof( shown ) );
	WS_DrawText( &heading, g->area.x, g->panel.y + 1.5f * WS_REM + WS_LABEL_LINE + 0.5f * WS_REM, shown, strlen( shown ), wsWhite );
	WS_DrawButton( &g->close, "Close", qtrue, qfalse );

	WS_BodyStyle( &name );
	name.size = 0.85f * WS_REM;
	name.lineHeight = WS_LU( 1.5f * name.size );
	small = name;
	small.size = 0.65f * WS_REM;
	small.lineHeight = WS_LU( 1.5f * small.size );
	for ( i = s_garage.gridRow * g->columns; i < count && Garage_GridTile( i, &r ); i++ ) {
		qboolean locked;
		const char *text = Garage_Entry( s_garage.grid, i, &locked, icon, sizeof( icon ) );
		wsRect_t image;
		vec4_t white;

		if ( i == current ) WS_FillRect( r.x, r.y, r.w, r.h, garageCurrent );
		else if ( i == s_garage.gridCursor ) WS_FillRect( r.x, r.y, r.w, r.h, garageHover );
		if ( i == current ) WS_FillRect( r.x, r.y + r.h - 2.0f, r.w, 2.0f, wsAccent );
		if ( i == s_garage.gridCursor ) {
			WS_FillRect( r.x, r.y, r.w, 1.0f, wsWhite );
			WS_FillRect( r.x, r.y + r.h - 1.0f, r.w, 1.0f, wsWhite );
			WS_FillRect( r.x, r.y, 1.0f, r.h, wsWhite );
			WS_FillRect( r.x + r.w - 1.0f, r.y, 1.0f, r.h, wsWhite );
		}
		image.x = r.x + 8.0f;
		image.y = r.y + 6.0f;
		image.w = r.w - 16.0f;
		image.h = g->tileW * 0.5f - 6.0f;
		Garage_DrawImage( icon, &image, locked ? 0.45f : 1.0f,
		                  s_garage.grid == GARAGE_PLATE ? garageCatalog.plateAspect[i] : 0.0f, qfalse );
		Garage_Fade( wsWhite, locked ? 0.6f : 1.0f, white );
		Garage_DrawName( &name, text, r.x + 6.0f, r.w - 12.0f, image.y + image.h + 4.0f, white );
		if ( locked ) Garage_DrawName( &small, "Locked", r.x + 6.0f, r.w - 12.0f, image.y + image.h + 4.0f + name.lineHeight, wsAccent );
	}
	{
		static const char hint[] = "Click or Enter to choose \xb7 arrow keys and wheel to browse \xb7 Esc to close";
		WS_BodyStyle( &name );
		name.size = 0.85f * WS_REM;
		WS_DrawText( &name, g->area.x, g->panel.y + g->panel.h - 1.5f * WS_REM - WS_BODY_LINE, hint, strlen( hint ), garageMuted );
	}
	if ( g->rows > g->visibleRows ) {
		/* where the shown rows are in all of them */
		float trackX = g->area.x + g->area.w + 8.0f, trackH = g->visibleRows * ( g->tileH + g->gap ) - g->gap;
		float thumbH = MAX( 24.0f, trackH * g->visibleRows / g->rows );
		float thumbY = g->area.y + ( trackH - thumbH ) * s_garage.gridRow / ( g->rows - g->visibleRows );
		WS_FillRect( trackX, g->area.y, 4.0f, trackH, wsLine );
		WS_FillRect( trackX, thumbY, 4.0f, thumbH, garageMuted );
	}
	garageDY = savedDY;
}

static void Garage_SetIndex( int picker, int index );

/* input while the grid is open */
static void Garage_GridKey( int key, float x, float y ) {
	const garageGrid_t *g = &s_garage.gridLayout;
	int count = Garage_PickerCount( s_garage.grid ), cursor = s_garage.gridCursor, hit;

	switch ( key ) {
	case K_ESCAPE:
	case K_PAD0_B:
	case K_MOUSE2:
		s_garage.grid = -1;
		return;
	case K_MOUSE1:
		if ( Library_Inside( &g->close, x, y ) || !Library_Inside( &g->panel, x, y ) ) {
			s_garage.grid = -1;
			return;
		}
		hit = Garage_GridAt( x, y );
		if ( hit >= 0 ) {
			Garage_SetIndex( s_garage.grid, hit );
			s_garage.grid = -1;
		}
		return;
	case K_ENTER:
	case K_KP_ENTER:
	case K_PAD0_A:
		Garage_SetIndex( s_garage.grid, cursor );
		s_garage.grid = -1;
		return;
	case K_MWHEELUP:
	case K_MWHEELDOWN:
		s_garage.gridRow += key == K_MWHEELUP ? -1 : 1;
		Garage_GridLayout();
		return;
	case K_PGUP:
	case K_PGDN:
		cursor += ( key == K_PGUP ? -1 : 1 ) * g->visibleRows * g->columns;
		break;
	case K_LEFTARROW:
	case K_PAD0_DPAD_LEFT:
		cursor--;
		break;
	case K_RIGHTARROW:
	case K_PAD0_DPAD_RIGHT:
		cursor++;
		break;
	case K_UPARROW:
	case K_PAD0_DPAD_UP:
		cursor -= g->columns;
		break;
	case K_DOWNARROW:
	case K_PAD0_DPAD_DOWN:
		cursor += g->columns;
		break;
	case K_HOME:
		cursor = 0;
		break;
	case K_END:
		cursor = count - 1;
		break;
	default:
		return;
	}
	s_garage.gridCursor = Com_Clamp( 0, count - 1, cursor );
	Garage_GridShow( s_garage.gridCursor );
}

static void Garage_Draw( void ) {
	garageLayout_t *l = &s_garage.layout;
	wsTextStyle_t body, view;
	char icon[MAX_QPATH];
	float x, y;
	int i;

	Garage_LoadCatalog();
	if ( !garageCatalog.vehicles ) {
		UI_PopMenu();
		return;
	}

	/* a drag on the scrollbar or the 3D view */
	if ( s_garage.drag != GARAGE_DRAG_NONE ) {
		Library_Cursor( &x, &y );
		if ( !trap_Key_IsDown( K_MOUSE1 ) ) {
			/* a click on the bay hall without a drag opens the bay */
			if ( s_garage.drag == GARAGE_DRAG_BAYS && !s_garage.dragMoved && s_garage.overview ) {
				int bay;
				s_garage.drag = GARAGE_DRAG_NONE;
				bay = Garage_BayAt( s_garage.dragX, s_garage.dragY );
				if ( bay >= 0 ) Garage_OpenBay( bay );
			}
			s_garage.drag = GARAGE_DRAG_NONE;
		} else if ( s_garage.drag == GARAGE_DRAG_BAYS ) {
			if ( fabs( x - s_garage.dragX ) > 4.0f ) s_garage.dragMoved = qtrue;
			if ( s_garage.dragMoved ) {
				s_garage.baysYaw = WS_Clamp( -GARAGE_BAYS_MAX_YAW, s_garage.dragYaw + ( x - s_garage.dragX ) * 0.25f, GARAGE_BAYS_MAX_YAW );
			}
		} else if ( s_garage.drag == GARAGE_DRAG_PAGE ) {
			float track = l->viewport.h - 2.0f * RIVALS_ARROW - 9.0f - l->pageThumb.h;
			if ( track > 0.0f ) s_garage.scroll = s_garage.dragScroll + ( y - s_garage.dragY ) * ( l->pageHeight - l->viewport.h ) / track;
		} else if ( l->image.h > 0.0f ) {
			/* OrbitControls: 2 pi per element height */
			s_garage.yaw = AngleNormalize360( s_garage.yaw + 360.0f * ( x - s_garage.dragX ) / l->image.h );
			s_garage.elevation = WS_Clamp( WS_VIEW_MIN_ELEVATION, s_garage.elevation + 360.0f * ( y - s_garage.dragY ) / l->image.h, WS_VIEW_MAX_ELEVATION );
			s_garage.dragX = x;
			s_garage.dragY = y;
		}
	}
	Garage_Build();
	garageDY = -l->scroll;

	WS_BodyStyle( &body );
	WS_DrawBackground( l->page.pageWidth, l->pageHeight );
	{
		wsFrontPage_t page = l->page;
		wsRect_t back = Garage_Moved( &l->back );
		if ( !s_garage.overview ) page.label = va( "Q3RALLY / BAY %d", s_garage.bay + 1 );
		page.headerY += garageDY;
		page.h1Y += garageDY;
		page.statusY += garageDY;
		WS_DrawFrontHeader( &page, "Your ", "garage.", "" );
		WS_DrawButton( &back, s_garage.overview ? "Back to game menu" : "All bays", qtrue, qfalse );
		if ( s_garage.overview ) {
			/* Keep the gallery beside the back button, or with it below the title on narrow screens. */
			s_garage.gallery = back;
			s_garage.gallery.w = WS_ButtonWidth( "Paint gallery" );
			s_garage.gallery.x = back.x > page.contentX ? back.x - s_garage.gallery.w - 8.0f : back.x + back.w + 8.0f;
			if ( s_garage.gallery.x < page.contentX + page.titleW + 12.0f && back.x > page.contentX ) {
				s_garage.gallery.x = back.x + back.w - s_garage.gallery.w;
				s_garage.gallery.y += back.h + 8.0f;
			}
			WS_DrawButton( &s_garage.gallery, "Paint gallery", qfalse, qfalse );
		}
	}
	if ( s_garage.overview ) {
		Garage_DrawOverview( l, &body );
		return;
	}

	/* 01 / SHOWROOM */
	Garage_DrawSection( &l->showroom, qtrue );
	WS_DrawLabel( l->showroomX, l->showroomLabelY + garageDY, "01 / SHOWROOM", NULL );
	WS_DrawLines( &l->h2, l->showroomX, l->vehicleY + garageDY, l->vehicle, &l->vehicleLines, wsWhite );
	if ( l->paintshopAvailable ) {
		wsRect_t shopButton = Garage_Moved( &l->paintshop );
		Library_DrawButton( &shopButton, "Paintshop", qfalse,
		                    Garage_Locked( garageCatalog.vehicle[s_garage.vehicle].rank ) || !UI_Profile_GetActiveInfo() );
	}
	if ( s_garage.view3d ) {
		wsRect_t view = Garage_Moved( &l->image );
		Garage_UpdateCar();
		UI_DrawVehicleWebView( view.x, view.y, view.w, view.h, &s_garage.car, uis.realtime, s_garage.yaw, s_garage.elevation, s_garage.distance );
	} else {
		Garage_PaintIcon( s_garage.vehicle, Garage_Setup( s_garage.vehicle )->paint, icon, sizeof( icon ) );
		Garage_DrawImage( icon, &l->image, 1.0f, 0.0f, qtrue );
	}
	{
		wsRect_t toggle = Garage_Moved( &l->toggle );
		WS_DrawButton( &toggle, s_garage.view3d ? "Photo view" : "3D view", qtrue, qfalse );
		if ( l->reset.w > 0.0f ) {
			wsRect_t reset = Garage_Moved( &l->reset );
			WS_DrawButton( &reset, "Reset view", qtrue, qfalse );
		}
		if ( s_garage.view3d ) {
			view = body;
			view.size = 0.85f * WS_REM;
			view.lineHeight = WS_LU( 1.5f * view.size );
			/* align-items: center in the button row */
			WS_DrawText( &view, l->viewStatusX, l->viewStatusY + garageDY + ( WS_BUTTON_HEIGHT - view.lineHeight ) * 0.5f,
			             "Drag to rotate \xb7 scroll to zoom", 31, garageMuted );
		}
	}

	/* 02 / CONFIGURATION */
	Garage_DrawSection( &l->config, qfalse );
	WS_DrawLabel( l->configX, l->configLabelY + garageDY, l->configTitle ? "02 / CONFIGURATION" : "02 / MAKE IT YOURS", NULL );
	if ( l->configTitle ) Garage_DrawH2( &l->h2, l->configX, l->configH2Y + garageDY, "Make it yours" );
	Library_Cursor( &x, &y );
	for ( i = 0; i < GARAGE_PICKERS; i++ ) {
		garagePicker_t *p = &l->picker[i];
		Garage_DrawRow( i, p, s_garage.grid < 0 && !s_garage.confirm && Garage_Inside( &p->box, x, y ) );
		if ( i == s_garage.focus ) {
			/* the picker the arrow keys move */
			wsRect_t box = Garage_Moved( &p->box );
			WS_FillRect( box.x - 1.0f, box.y - 1.0f, box.w + 2.0f, 1.0f, wsAccent );
			WS_FillRect( box.x - 1.0f, box.y + box.h, box.w + 2.0f, 1.0f, wsAccent );
			WS_FillRect( box.x - 1.0f, box.y, 1.0f, box.h, wsAccent );
			WS_FillRect( box.x + box.w, box.y, 1.0f, box.h, wsAccent );
		}
	}
	{
		wsRect_t save = Garage_Moved( &l->baySave );
		int vehicle = s_garage.vehicle;
		wsRect_t use = Garage_Moved( &l->bayUse );
		Library_DrawButton( &save, s_garage.baySaveLabel, qfalse, Garage_SetupLocked( vehicle, Garage_Setup( vehicle ) ) );
		Library_DrawButton( &use, GARAGE_SAVE_USE, qtrue, Garage_SetupLocked( vehicle, Garage_Setup( vehicle ) ) );
	}
	WS_DrawLines( &body, l->configX, l->statusY + garageDY, l->status, &l->statusLines, garageMuted );

	if ( l->pageBar ) WS_DrawScrollbar( &l->viewport, &l->pageThumb );
	if ( s_garage.grid >= 0 ) Garage_DrawGrid();
	if ( s_garage.confirm ) {
		const char *buttons[3];
		int vehicle = s_garage.vehicle;
		buttons[0] = s_garage.baySaveLabel;
		buttons[1] = "Discard";
		buttons[2] = "Keep editing";
		Library_DrawDialog( &s_garage.dialog, va( "Q3RALLY / BAY %d", s_garage.bay + 1 ), "Unsaved changes",
		                    Garage_SetupLocked( vehicle, Garage_Setup( vehicle ) ) ?
		                    "This setup is not saved. It uses locked parts, so it cannot be saved to the bay." :
		                    va( "The %s in Bay %d is not saved yet. Save it to the bay or discard the changes?",
		                        garageCatalog.vehicle[vehicle].name, s_garage.bay + 1 ),
		                    buttons, 3, Garage_SetupLocked( vehicle, Garage_Setup( vehicle ) ) ? 1u : 0u );
	}
}

/* -------------------------------------------------------------------------
   Input
   ------------------------------------------------------------------------- */

static void Garage_SetIndex( int picker, int index ) {
	garageSetup_t *s = Garage_Setup( s_garage.vehicle );
	int count = Garage_PickerCount( picker );
	if ( count < 1 ) return;
	index = Garage_Wrap( index, count );
	switch ( picker ) {
	case 0: Garage_Select( index ); return;
	case 1: s->paint = index; break;
	case 2: s->wheel = index; break;
	case 3: s->head = index; break;
	default: s->plate = index; break;
	}
	Garage_RefreshStatus();
	Garage_UpdateCar();
}

static void Garage_Move( int picker, int offset ) {
	if ( Garage_PickerCount( picker ) < 2 ) return;
	Garage_SetIndex( picker, Garage_PickerIndex( picker ) + offset );
}

/* the picker under the cursor, -1 for none */
static int Garage_PickerAt( float x, float y ) {
	int i;
	for ( i = 0; i < GARAGE_PICKERS; i++ ) {
		if ( Garage_Inside( &s_garage.layout.picker[i].box, x, y ) ) return i;
	}
	return -1;
}

/* the arrow keys move the focus: the page follows it */
static void Garage_Focus( int picker ) {
	const wsRect_t *box = &s_garage.layout.picker[picker].box;
	float vh = WS_ViewportHeight();

	s_garage.focus = picker;
	if ( box->y - s_garage.scroll < 4.0f * WS_REM ) s_garage.scroll = box->y - 4.0f * WS_REM;
	if ( box->y + box->h - s_garage.scroll > vh - 2.0f * WS_REM ) s_garage.scroll = box->y + box->h - vh + 2.0f * WS_REM;
}

static void Garage_Click( float x, float y ) {
	garageLayout_t *l = &s_garage.layout;
	int i;

	if ( l->pageBar && x >= l->viewport.w - RIVALS_SCROLLBAR ) {
		if ( y < RIVALS_ARROW ) s_garage.scroll -= 40.0f;
		else if ( y >= l->viewport.h - RIVALS_ARROW ) s_garage.scroll += 40.0f;
		else if ( y < l->pageThumb.y ) s_garage.scroll -= 0.875f * l->viewport.h;
		else if ( y >= l->pageThumb.y + l->pageThumb.h ) s_garage.scroll += 0.875f * l->viewport.h;
		else {
			s_garage.drag = GARAGE_DRAG_PAGE;
			s_garage.dragY = y;
			s_garage.dragScroll = s_garage.scroll;
		}
		return;
	}
	if ( Garage_Inside( &l->back, x, y ) ) {
		if ( s_garage.overview ) UI_PopMenu();
		else Garage_Back();
		return;
	}
	if ( s_garage.overview ) {
		if ( Library_Inside( &s_garage.gallery, x, y ) ) { UI_RallyGalleryMenu(); return; }
		if ( Garage_Inside( &l->baysScene, x, y ) ) {
			/* a drag swings the camera, a click opens the bay (on release) */
			s_garage.drag = GARAGE_DRAG_BAYS;
			s_garage.dragX = x;
			s_garage.dragY = y;
			s_garage.dragYaw = s_garage.baysYaw;
			s_garage.dragMoved = qfalse;
			return;
		}
		i = Garage_BayAt( x, y );
		if ( i >= 0 && i < GARAGE_SLOTS ) {
			if ( Garage_Inside( &l->slot[i].use, x, y ) ) {
				if ( i != s_garage.activeBay ) Garage_UseCar( i );
			} else {
				Garage_OpenBay( i );
			}
		}
		return;
	}
	if ( Garage_Inside( &l->paintshop, x, y ) ) { Garage_OpenPaintshop(); return; }
	if ( Garage_Inside( &l->toggle, x, y ) ) {
		s_garage.view3d = !s_garage.view3d;
		s_garage.carModel[0] = '\0';
		s_garage.yaw = WS_VIEW_AZIMUTH;
		s_garage.elevation = WS_VIEW_ELEVATION;
		s_garage.distance = 2.1f;		/* garage.js: distance 2.1 */
		Garage_UpdateCar();
		return;
	}
	if ( l->reset.w > 0.0f && Garage_Inside( &l->reset, x, y ) ) {
		s_garage.yaw = WS_VIEW_AZIMUTH;
		s_garage.elevation = WS_VIEW_ELEVATION;
		s_garage.distance = 2.1f;
		return;
	}
	if ( s_garage.view3d && Garage_Inside( &l->image, x, y ) ) {
		s_garage.drag = GARAGE_DRAG_VIEW;
		s_garage.dragX = x;
		s_garage.dragY = y;
		return;
	}
	for ( i = 0; i < GARAGE_PICKERS; i++ ) {
		garagePicker_t *p = &l->picker[i];
		if ( Garage_Inside( &p->card[1].box, x, y ) ) { Garage_OpenGrid( i ); return; }
	}
	if ( Garage_Inside( &l->baySave, x, y ) ) Garage_SaveBay();
	else if ( Garage_Inside( &l->bayUse, x, y ) ) Garage_SaveAndUse();
}

static sfxHandle_t Garage_Key( int key ) {
	garageLayout_t *l = &s_garage.layout;
	float x, y;

	Library_Cursor( &x, &y );
	if ( s_garage.grid >= 0 ) {
		if ( !( key & K_CHAR_FLAG ) ) Garage_GridKey( key, x, y );
		return 0;
	}
	if ( s_garage.confirm ) {
		switch ( key == K_MOUSE1 ? Library_DialogButton( &s_garage.dialog, x, y ) :
		         key == K_ENTER || key == K_KP_ENTER ? ( s_garage.dialog.disabled & 1 ? -1 : 0 ) :
		         key == K_ESCAPE || key == K_PAD0_B || key == K_MOUSE2 ? 2 : -1 ) {
		case 0:
			s_garage.confirm = qfalse;
			if ( Garage_SaveBay() ) Garage_ShowBays();
			break;
		case 1:
			s_garage.confirm = qfalse;
			Garage_ShowBays();
			break;
		case 2:
			s_garage.confirm = qfalse;
			break;
		}
		return 0;
	}
	switch ( key ) {
	case K_ESCAPE:
	case K_PAD0_B:
	case K_MOUSE2:
		if ( s_garage.overview ) UI_PopMenu();
		else Garage_Back();
		return 0;
	case '1':
	case '2':
	case '3':
	case '4':
		if ( s_garage.overview ) Garage_OpenBay( key - '1' );
		return 0;
	case K_MOUSE1:
		Garage_Click( x, y );
		return 0;
	case K_MWHEELUP:
	case K_MWHEELDOWN:
		if ( !s_garage.overview && s_garage.view3d && Garage_Inside( &l->image, x, y ) ) {
			s_garage.distance = WS_Clamp( WS_VIEW_MIN_DISTANCE, s_garage.distance * ( key == K_MWHEELUP ? 0.95f : 1.0f / 0.95f ), WS_VIEW_MAX_DISTANCE );
		} else if ( !s_garage.overview && Garage_PickerAt( x, y ) >= 0 ) {
			/* the wheel over a carousel turns it */
			s_garage.focus = Garage_PickerAt( x, y );
			Garage_Move( s_garage.focus, key == K_MWHEELUP ? -1 : 1 );
		} else {
			s_garage.scroll += key == K_MWHEELUP ? -100.0f : 100.0f;
		}
		return 0;
	case K_UPARROW:
	case K_DOWNARROW:
	case K_PAD0_DPAD_UP:
	case K_PAD0_DPAD_DOWN:
		if ( s_garage.overview ) {
			s_garage.scroll += key == K_UPARROW || key == K_PAD0_DPAD_UP ? -40.0f : 40.0f;
		} else if ( s_garage.focus < 0 ) {
			Garage_Focus( 0 );
		} else {
			Garage_Focus( Com_Clamp( 0, GARAGE_PICKERS - 1, s_garage.focus + ( key == K_UPARROW || key == K_PAD0_DPAD_UP ? -1 : 1 ) ) );
		}
		return 0;
	case K_LEFTARROW:
	case K_RIGHTARROW:
	case K_PAD0_DPAD_LEFT:
	case K_PAD0_DPAD_RIGHT:
		if ( !s_garage.overview ) {
			if ( s_garage.focus < 0 ) Garage_Focus( 0 );
			Garage_Move( s_garage.focus, key == K_LEFTARROW || key == K_PAD0_DPAD_LEFT ? -1 : 1 );
		}
		return 0;
	case K_ENTER:
	case K_KP_ENTER:
	case K_PAD0_A:
		if ( !s_garage.overview && s_garage.focus >= 0 ) Garage_OpenGrid( s_garage.focus );
		return 0;
	case K_PGUP:
		s_garage.scroll -= 0.875f * l->viewport.h;
		return 0;
	case K_PGDN:
		s_garage.scroll += 0.875f * l->viewport.h;
		return 0;
	}
	return 0;
}

/* -------------------------------------------------------------------------
   Entry
   ------------------------------------------------------------------------- */

void UI_RallyGarageMenu( void ) {
	memset( &s_garage, 0, sizeof( s_garage ) );
	s_garage.overview = qtrue;
	s_garage.bay = s_garage.activeBay = -1;
	s_garage.grid = s_garage.focus = -1;
	s_garage.menu.fullscreen = qtrue;
	s_garage.menu.draw = Garage_Draw;
	s_garage.menu.key = Garage_Key;
	s_garage.yaw = WS_VIEW_AZIMUTH;
	s_garage.elevation = WS_VIEW_ELEVATION;
	s_garage.distance = 2.1f;
	/* unlike the page, the garage opens on the 3D view; "Photo view" shows
	 * the paint's picture */
	s_garage.view3d = qtrue;
	Garage_LoadCatalog();
	if ( garageCatalog.vehicles ) Garage_Initial();
	UI_PushMenu( &s_garage.menu );
}
