/*
 * Native Q3Rally Paintshop gallery. Distributed under GPL-2.0-or-later.
 */
#include "ui_local.h"
#include "ui_rally_frontpage.h"
#include "ui_rally_garagedata.h"
#include "ui_rally_library.h"
#include "ui_rally_paintshop.h"
#include "ui_rally_paintshop_gallery.h"
#include "../qcommon/paintshop_gallery.h"

static struct {
	menuframework_s menu;
	galleryPage_t page;
	playerInfo_t car;
	int selected, vehicle, bay;
	qboolean publishing, fromPaintshop, mine, editing, dragged, preview, chooseBay, confirmRemoval;
	float yaw, elevation, zoom, mouseX, mouseY, scroll, maxScroll;
	char model[MAX_QPATH], title[GALLERY_NAME_SIZE], notice[96];
	paintshopRecipe_t recipe;
	wsRect_t back, image, mode, newest, next, rows[GALLERY_PAGE_SIZE], install, remove, field, publish;
	wsRect_t previousBay, nextBay, confirmBay, cancelBay;
} gallery;

static void Gallery_Rect( wsRect_t *rect, float x, float y, float w, float h ) {
	rect->x = x;
	rect->y = y;
	rect->w = w;
	rect->h = h;
}

static qboolean Gallery_Unlocked( void ) {
	return gallery.vehicle >= 0 && garageCatalog.vehicle[gallery.vehicle].rank <= UI_Profile_UnlockedRank();
}

static const char *Gallery_StatusText( void ) {
	if ( gallery.notice[0] ) return gallery.notice;
	switch ( gallery.page.status ) {
	case GALLERY_LOADING: return "Contacting the gallery...";
	case GALLERY_PUBLISHED: return "Your design is now in the public gallery.";
	case GALLERY_AUTH_REQUIRED: return "Activate your Ladder profile in-game first.";
	case GALLERY_RATE_LIMITED: return "Too many requests. Try again in one minute.";
	case GALLERY_REJECTED: return "The gallery declined this request.";
	case GALLERY_UNAVAILABLE: return "Gallery unavailable. Try again.";
	case GALLERY_READY:
		return gallery.page.count ? "" : gallery.mine ? "You have no publications." : "No designs have been published yet.";
	default: return "";
	}
}

static void Gallery_Select( int index ) {
	const galleryEntry_t *entry = &gallery.page.entries[index];
	char model[MAX_QPATH];
	vec3_t angles = { 0, 0, 0 };
	qhandle_t skin;

	gallery.selected = index;
	gallery.vehicle = Garage_FindVehicle( entry->vehicle );
	gallery.preview = qfalse;
	gallery.chooseBay = qfalse;
	gallery.confirmRemoval = qfalse;
	gallery.notice[0] = '\0';
	if ( gallery.vehicle < 0 ) return;
	skin = trap_PaintshopGallery( GALLERY_PREVIEW, index, NULL, NULL, NULL, NULL );
	if ( !skin ) return;
	Com_sprintf( model, sizeof( model ), "%s/%s", entry->vehicle, garageCatalog.vehicle[gallery.vehicle].paint[0].key );
	memset( &gallery.car, 0, sizeof( gallery.car ) );
	UI_PlayerInfo_SetModel( &gallery.car, model, RALLY_DEFAULT_RIM3D, "classic", "usa_california" );
	UI_PlayerInfo_SetInfo( &gallery.car, LEGS_IDLE, TORSO_STAND, angles, angles, WP_NONE, qfalse );
	gallery.car.bodySkin = skin;
	gallery.preview = gallery.car.bodyModel != 0;
}

static void Gallery_Fetch( const char *before ) {
	trap_PaintshopGallery( gallery.mine ? GALLERY_MINE : GALLERY_PUBLIC, 0, before, NULL, NULL, NULL );
	gallery.selected = -1;
	gallery.preview = qfalse;
	gallery.chooseBay = qfalse;
	gallery.confirmRemoval = qfalse;
	gallery.notice[0] = '\0';
}

static void Gallery_Install( void ) {
	profile_favorite_car_t setup = { 0 };
	char skin[PAINTSHOP_KEY_SIZE];
	const galleryEntry_t *entry;

	if ( !gallery.preview || !Gallery_Unlocked() || !UI_Profile_GetActiveInfo() ) return;
	entry = &gallery.page.entries[gallery.selected];
	UI_Profile_GetFavorite( gallery.bay, &setup );
	if ( strcmp( setup.model, entry->vehicle ) || !setup.rim[0] ) Q_strncpyz( setup.rim, RALLY_DEFAULT_RIM3D, sizeof( setup.rim ) );
	if ( !setup.head[0] ) Q_strncpyz( setup.head, "classic", sizeof( setup.head ) );
	if ( !setup.plate[0] ) Q_strncpyz( setup.plate, "usa_california", sizeof( setup.plate ) );
	Q_strncpyz( setup.model, entry->vehicle, sizeof( setup.model ) );
	if ( trap_PaintshopGallery( GALLERY_INSTALL, gallery.selected, NULL, NULL, NULL, skin ) &&
	     ( UI_PaintshopSetDesignName( entry->vehicle, skin, entry->name ), Garage_IncludePaint( gallery.vehicle, skin ) >= 0 ) ) {
		Q_strncpyz( setup.skin, skin, sizeof( setup.skin ) );
		if ( UI_Profile_SaveFavorite( gallery.bay, &setup ) ) {
			Com_sprintf( gallery.notice, sizeof( gallery.notice ), "Design installed in Bay %d.", gallery.bay + 1 );
			gallery.chooseBay = qfalse;
			return;
		}
	}
	Q_strncpyz( gallery.notice, "The design could not be saved to this bay.", sizeof( gallery.notice ) );
}

static void Gallery_DrawText( const wsTextStyle_t *style, float x, float y, float width, const char *contents, const vec4_t color ) {
	wsLines_t lines;
	WS_Wrap( style, contents, width, &lines );
	WS_DrawLines( style, x, y, contents, &lines, color );
}

static void Gallery_DrawPublish( const wsRect_t *box, const wsTextStyle_t *body ) {
	const float x = box->x + 24.0f, width = box->w - 48.0f;
	float y = box->y + 22.0f;
	char display[GALLERY_NAME_SIZE + 1];
	qboolean published = gallery.page.status == GALLERY_PUBLISHED;
	const char *action = published ? "View publication" : "Publish design";

	WS_DrawSection( box, qtrue );
	Gallery_DrawText( body, x, y, width, "Your design and Ladder name will be visible to other players.", wsWhite );
	y += 52.0f;
	Gallery_Rect( &gallery.field, x, y, width, WS_BUTTON_HEIGHT );
	Com_sprintf( display, sizeof( display ), "%s%s", gallery.title[0] ? gallery.title : "Design name", gallery.editing && gallery.title[0] ? "_" : "" );
	WS_DrawButton( &gallery.field, display, qtrue, gallery.editing );
	Gallery_Rect( &gallery.publish, x, y + 56.0f, WS_ButtonWidth( action ), WS_BUTTON_HEIGHT );
	Library_DrawButton( &gallery.publish, action, qfalse, !gallery.title[0] || gallery.page.status == GALLERY_LOADING );
	Gallery_DrawText( body, x, y + 116.0f, width, Gallery_StatusText(), wsWhite );
}

static void Gallery_DrawList( const wsRect_t *box, const wsTextStyle_t *body ) {
	const float x = box->x + 16.0f, w = box->w - 32.0f;
	float y = box->y + 16.0f;
	const char *mode = gallery.mine ? "Public designs" : "My publications";
	int i;

	WS_DrawSection( box, qfalse );
	Gallery_Rect( &gallery.mode, x, y, WS_ButtonWidth( mode ), WS_BUTTON_HEIGHT );
	Library_DrawButton( &gallery.mode, mode, qtrue, gallery.page.status == GALLERY_LOADING );
	y += 56.0f;
	for ( i = 0; i < gallery.page.count; i++ ) {
		const galleryEntry_t *entry = &gallery.page.entries[i];
		const int vehicle = Garage_FindVehicle( entry->vehicle );
		const char *car = vehicle >= 0 ? garageCatalog.vehicle[vehicle].name : entry->vehicle;

		Gallery_Rect( &gallery.rows[i], x, y, w, 62.0f );
		WS_DrawSection( &gallery.rows[i], i == gallery.selected );
		Gallery_DrawText( body, x + 12.0f, y + 10.0f, w - 24.0f, entry->name, wsWhite );
		Gallery_DrawText( body, x + 12.0f, y + 33.0f, w - 24.0f, car, wsWhite );
		y += 68.0f;
	}
	if ( !gallery.page.count ) Gallery_DrawText( body, x, y + 4.0f, w, Gallery_StatusText(), wsWhite );
	y = box->y + box->h - WS_BUTTON_HEIGHT - 16.0f;
	Gallery_Rect( &gallery.newest, x, y, WS_ButtonWidth( "Newest" ), WS_BUTTON_HEIGHT );
	Gallery_Rect( &gallery.next, x + w - WS_ButtonWidth( "Next" ), y, WS_ButtonWidth( "Next" ), WS_BUTTON_HEIGHT );
	Library_DrawButton( &gallery.newest, "Newest", qtrue, gallery.page.status == GALLERY_LOADING );
	Library_DrawButton( &gallery.next, "Next", qtrue, !gallery.page.next[0] || gallery.page.status == GALLERY_LOADING );
}

static void Gallery_DrawPreview( const wsRect_t *box, const wsTextStyle_t *body ) {
	const float x = box->x + 16.0f, w = box->w - 32.0f;
	float y = box->y + 16.0f;
	const galleryEntry_t *entry;
	char credit[64];

	WS_DrawSection( box, qtrue );
	if ( gallery.selected < 0 || gallery.selected >= gallery.page.count ) return;
	entry = &gallery.page.entries[gallery.selected];
	Com_sprintf( credit, sizeof( credit ), "By %s", entry->author );
	Gallery_DrawText( body, x, y, w, entry->name, wsWhite );
	Gallery_DrawText( body, x, y + 26.0f, w, credit, wsWhite );
	y += 54.0f;
	Gallery_Rect( &gallery.image, x, y, w, 232.0f );
	WS_FillRect( x, y, w, gallery.image.h, wsSurface );
	if ( gallery.preview ) {
		UI_DrawVehicleWebView( x, y, w, gallery.image.h, &gallery.car, uis.realtime, gallery.yaw, gallery.elevation, gallery.zoom );
	} else {
		Gallery_DrawText( body, x + 12.0f, y + 16.0f, w - 24.0f, "This design needs matching vehicle assets.", wsWhite );
	}
	y += gallery.image.h + 12.0f;
	if ( gallery.chooseBay ) {
		profile_favorite_car_t setup;
		int vehicle = UI_Profile_GetFavorite( gallery.bay, &setup ) ? Garage_FindVehicle( setup.model ) : -1;
		char destination[80];
		const char *confirm = vehicle >= 0 ? "Replace setup" : "Install design";

		Com_sprintf( destination, sizeof( destination ), "Bay %d / %s", gallery.bay + 1,
		             vehicle >= 0 ? garageCatalog.vehicle[vehicle].name : "Empty" );
		Gallery_Rect( &gallery.previousBay, x, y, 42.0f, WS_BUTTON_HEIGHT );
		Gallery_Rect( &gallery.nextBay, x + w - 42.0f, y, 42.0f, WS_BUTTON_HEIGHT );
		WS_DrawButton( &gallery.previousBay, "<", qtrue, qfalse );
		WS_DrawButton( &gallery.nextBay, ">", qtrue, qfalse );
		Gallery_DrawText( body, x + 51.0f, y + 12.0f, w - 102.0f, destination, wsWhite );
		y += WS_BUTTON_HEIGHT + 8.0f;
		Gallery_Rect( &gallery.confirmBay, x, y, WS_ButtonWidth( confirm ), WS_BUTTON_HEIGHT );
		Gallery_Rect( &gallery.cancelBay, x + gallery.confirmBay.w + 8.0f, y, WS_ButtonWidth( "Cancel" ), WS_BUTTON_HEIGHT );
		WS_DrawButton( &gallery.confirmBay, confirm, qfalse, qfalse );
		WS_DrawButton( &gallery.cancelBay, "Cancel", qtrue, qfalse );
	} else {
		Gallery_Rect( &gallery.install, x, y, WS_ButtonWidth( "Install in a bay" ), WS_BUTTON_HEIGHT );
		Library_DrawButton( &gallery.install, "Install in a bay", qfalse, !gallery.preview || !Gallery_Unlocked() || !UI_Profile_GetActiveInfo() );
		y += WS_BUTTON_HEIGHT + 8.0f;
		if ( gallery.mine ) {
			const char *remove = gallery.confirmRemoval ? "Confirm removal" : "Unpublish design";
			Gallery_Rect( &gallery.remove, x, y, WS_ButtonWidth( remove ), WS_BUTTON_HEIGHT );
			WS_DrawButton( &gallery.remove, remove, qtrue, qfalse );
		} else if ( gallery.vehicle >= 0 && !Gallery_Unlocked() ) {
			Gallery_DrawText( body, x, y, w, va( "Unlock this vehicle at %s.", Garage_RankName( garageCatalog.vehicle[gallery.vehicle].rank ) ), wsWhite );
		} else if ( !UI_Profile_GetActiveInfo() ) {
			Gallery_DrawText( body, x, y, w, "Create or select a driver profile to install designs.", wsWhite );
		}
	}
	if ( gallery.notice[0] ) Gallery_DrawText( body, x, y + WS_BUTTON_HEIGHT + 8.0f, w, gallery.notice, wsWhite );
}

static void Gallery_Draw( void ) {
	wsFrontPage_t front;
	wsTextStyle_t body;
	wsRect_t list, preview;
	float width = WS_ViewportWidth(), height = WS_ViewportHeight(), top, bottom;
	qboolean stacked = width < 760.0f;
	int previousStatus = gallery.page.status;
	const char *back = gallery.fromPaintshop ? "Back to paintshop" : "Back to garage";

	trap_PaintshopGallery( GALLERY_POLL, 0, NULL, NULL, NULL, &gallery.page );
	if ( gallery.page.status == GALLERY_REMOVED && previousStatus != GALLERY_REMOVED ) {
		Gallery_Fetch( "" );
	} else if ( !gallery.publishing && gallery.page.status == GALLERY_READY && gallery.page.count && gallery.selected < 0 ) {
		Gallery_Select( 0 );
	}
	if ( gallery.dragged ) {
		float x, y;
		Library_Cursor( &x, &y );
		if ( !trap_Key_IsDown( K_MOUSE1 ) ) gallery.dragged = qfalse;
		else {
			gallery.yaw = AngleNormalize360( gallery.yaw + ( x - gallery.mouseX ) * 360.0f / gallery.image.h );
			gallery.elevation = WS_Clamp( WS_VIEW_MIN_ELEVATION, gallery.elevation + ( y - gallery.mouseY ) * 360.0f / gallery.image.h,
			                               WS_VIEW_MAX_ELEVATION );
			gallery.mouseX = x;
			gallery.mouseY = y;
		}
	}
	WS_BodyStyle( &body );
	WS_FrontPageLabeled( &front, width, height, "Q3RALLY / GARAGE", gallery.publishing ? "Publish " : "Paint ",
	                     gallery.publishing ? "design." : "gallery.", "" );
	top = WS_PlaceHeaderButton( &front, back, &gallery.back );
	Gallery_Rect( &list, front.contentX, top, stacked || gallery.publishing ? front.contentW : front.contentW * 0.32f,
	              gallery.publishing ? 265.0f : 400.0f );
	Gallery_Rect( &preview, stacked ? list.x : list.x + list.w + 16.0f, stacked ? top + list.h + 16.0f : top,
	              stacked ? list.w : front.contentW - list.w - 16.0f, 450.0f );
	bottom = ( gallery.publishing ? list.y + list.h : preview.y + preview.h ) + front.pad;
	gallery.maxScroll = MAX( 0.0f, bottom - height );
	gallery.scroll = WS_Clamp( 0.0f, gallery.scroll, gallery.maxScroll );
	front.headerY -= gallery.scroll;
	front.h1Y -= gallery.scroll;
	gallery.back.y -= gallery.scroll;
	list.y -= gallery.scroll;
	preview.y -= gallery.scroll;

	WS_DrawBackground( width, bottom );
	WS_DrawFrontHeader( &front, gallery.publishing ? "Publish " : "Paint ", gallery.publishing ? "design." : "gallery.", "" );
	WS_DrawButton( &gallery.back, back, qtrue, qfalse );
	if ( gallery.publishing ) Gallery_DrawPublish( &list, &body );
	else {
		Gallery_DrawList( &list, &body );
		Gallery_DrawPreview( &preview, &body );
	}
	if ( gallery.maxScroll > 0.0f ) {
		wsRect_t viewport, thumb;
		Gallery_Rect( &viewport, 0.0f, 0.0f, width, height );
		WS_ScrollThumb( &viewport, bottom, gallery.scroll, &thumb );
		WS_DrawScrollbar( &viewport, &thumb );
	}
}

static void Gallery_Leave( void ) {
	trap_PaintshopGallery( GALLERY_CLOSE, 0, NULL, NULL, NULL, NULL );
	UI_PopMenu();
}

static void Gallery_Publish( void ) {
	int len = strlen( gallery.title );
	if ( gallery.page.status == GALLERY_LOADING || gallery.page.status == GALLERY_PUBLISHED ) return;
	while ( len > 0 && gallery.title[len - 1] == ' ' ) gallery.title[--len] = '\0';
	if ( !len ) return;
	gallery.editing = qfalse;
	trap_PaintshopGallery( GALLERY_PUBLISH, 0, gallery.title, gallery.model, &gallery.recipe, NULL );
}

static void Gallery_Click( float x, float y ) {
	int i;

	if ( Library_Inside( &gallery.back, x, y ) ) { Gallery_Leave(); return; }
	if ( gallery.publishing ) {
		gallery.editing = Library_Inside( &gallery.field, x, y ) && gallery.page.status != GALLERY_LOADING &&
		                  gallery.page.status != GALLERY_PUBLISHED;
		if ( Library_Inside( &gallery.publish, x, y ) ) {
			if ( gallery.page.status == GALLERY_PUBLISHED ) {
				gallery.publishing = qfalse;
				gallery.mine = qtrue;
				gallery.scroll = 0.0f;
				Gallery_Fetch( "" );
			} else Gallery_Publish();
		}
		return;
	}
	if ( gallery.page.status == GALLERY_LOADING ) return;
	if ( Library_Inside( &gallery.mode, x, y ) ) {
		gallery.mine = !gallery.mine;
		Gallery_Fetch( "" );
		return;
	}
	if ( Library_Inside( &gallery.newest, x, y ) ) { Gallery_Fetch( "" ); return; }
	if ( gallery.page.next[0] && Library_Inside( &gallery.next, x, y ) ) { Gallery_Fetch( gallery.page.next ); return; }
	for ( i = 0; i < gallery.page.count; i++ ) {
		if ( Library_Inside( &gallery.rows[i], x, y ) ) { Gallery_Select( i ); return; }
	}
	if ( gallery.selected < 0 || gallery.selected >= gallery.page.count ) return;
	if ( gallery.chooseBay ) {
		if ( Library_Inside( &gallery.previousBay, x, y ) ) gallery.bay = ( gallery.bay + PROFILE_MAX_FAVORITE_CARS - 1 ) % PROFILE_MAX_FAVORITE_CARS;
		if ( Library_Inside( &gallery.nextBay, x, y ) ) gallery.bay = ( gallery.bay + 1 ) % PROFILE_MAX_FAVORITE_CARS;
		if ( Library_Inside( &gallery.confirmBay, x, y ) ) Gallery_Install();
		if ( Library_Inside( &gallery.cancelBay, x, y ) ) gallery.chooseBay = qfalse;
	} else if ( Library_Inside( &gallery.install, x, y ) && gallery.preview && Gallery_Unlocked() && UI_Profile_GetActiveInfo() ) {
		gallery.chooseBay = qtrue;
		gallery.confirmRemoval = qfalse;
		gallery.notice[0] = '\0';
	} else if ( gallery.mine && Library_Inside( &gallery.remove, x, y ) ) {
		if ( gallery.confirmRemoval ) {
			trap_PaintshopGallery( GALLERY_REMOVE, gallery.selected, NULL, NULL, NULL, NULL );
			gallery.selected = -1;
		} else gallery.confirmRemoval = qtrue;
	}
	if ( gallery.preview && Library_Inside( &gallery.image, x, y ) ) {
		gallery.dragged = qtrue;
		gallery.mouseX = x;
		gallery.mouseY = y;
	}
}

static sfxHandle_t Gallery_Key( int key ) {
	float x, y;

	if ( gallery.editing && ( key & K_CHAR_FLAG ) ) {
		int c = key & ~K_CHAR_FLAG, len = strlen( gallery.title );
		qboolean alphanumeric = ( c >= 'A' && c <= 'Z' ) || ( c >= 'a' && c <= 'z' ) || ( c >= '0' && c <= '9' );
		if ( len + 1 < sizeof( gallery.title ) && ( alphanumeric || ( c && len && c < 128 && strchr( " ._'-", c ) ) ) ) {
			gallery.title[len] = c;
			gallery.title[len + 1] = '\0';
		}
		return 0;
	}
	if ( gallery.editing && key == K_BACKSPACE ) {
		int len = strlen( gallery.title );
		if ( len ) gallery.title[len - 1] = '\0';
	}
	if ( key == K_ESCAPE || key == K_MOUSE2 || key == K_PAD0_B ) {
		if ( gallery.chooseBay ) gallery.chooseBay = qfalse;
		else Gallery_Leave();
		return 0;
	}
	if ( gallery.editing && key == K_ENTER ) Gallery_Publish();
	Library_Cursor( &x, &y );
	if ( key == K_MOUSE1 ) Gallery_Click( x, y );
	if ( key == K_MWHEELUP || key == K_MWHEELDOWN ) {
		if ( !gallery.publishing && gallery.preview && Library_Inside( &gallery.image, x, y ) ) {
			gallery.zoom = WS_Clamp( WS_VIEW_MIN_DISTANCE, gallery.zoom + ( key == K_MWHEELUP ? -0.15f : 0.15f ), WS_VIEW_MAX_DISTANCE );
		} else gallery.scroll += key == K_MWHEELUP ? -100.0f : 100.0f;
	}
	if ( key == K_PGUP || key == K_PGDN ) gallery.scroll += key == K_PGUP ? -320.0f : 320.0f;
	return 0;
}

static void Gallery_Init( void ) {
	memset( &gallery, 0, sizeof( gallery ) );
	trap_PaintshopGallery( GALLERY_CLOSE, 0, NULL, NULL, NULL, NULL );
	gallery.selected = gallery.vehicle = -1;
	gallery.yaw = WS_VIEW_AZIMUTH;
	gallery.elevation = WS_VIEW_ELEVATION;
	gallery.zoom = WS_VIEW_DISTANCE;
	gallery.menu.draw = Gallery_Draw;
	gallery.menu.key = Gallery_Key;
	gallery.menu.fullscreen = qtrue;
}

void UI_RallyGalleryMenu( void ) {
	Gallery_Init();
	Gallery_Fetch( "" );
	UI_PushMenu( &gallery.menu );
}

void UI_RallyGalleryPublish( const char *vehicle, const paintshopRecipe_t *recipe, const char *title ) {
	Gallery_Init();
	gallery.publishing = gallery.fromPaintshop = gallery.editing = qtrue;
	Q_strncpyz( gallery.model, vehicle, sizeof( gallery.model ) );
	if ( title ) Q_strncpyz( gallery.title, title, sizeof( gallery.title ) );	/* the name given in the Paintshop */
	gallery.recipe = *recipe;
	UI_PushMenu( &gallery.menu );
}
