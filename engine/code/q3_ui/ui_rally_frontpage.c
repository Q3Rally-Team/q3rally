/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

The WebUI's frontend page (#frontend in engine/webui/garage/index.html,
garage.css) rule for rule; see the header. Lengths in px; vw/vh are the
viewport including the scrollbar, the boxes are laid out in the viewport
minus the reserved scrollbar gutter.
*/

#include "ui_local.h"
#include "ui_rally_frontpage.h"
#include "ui_rally_vehicle_names.h"
#include "../game/garage_unlocks.h"

const char *wsShowroomLabel = "YOUR ACTIVE VEHICLE";
const char *wsGarageButton = "Customize in garage";

static const char *wsHeaderLabel = "Q3RALLY / IT'S DAMN FAST, BABY.";

static void WS_H1Styles( const wsFrontPage_t *page, wsTextStyle_t *h1, wsTextStyle_t *em ) {
	h1->font = WS_CONDENSED;
	h1->size = page->h1Size;
	h1->spacing = 0.0f;
	h1->lineHeight = page->h1Size;
	h1->uppercase = qtrue;
	*em = *h1;
	em->font = WS_CONDENSED_ITALIC;
}

void WS_FrontPage( wsFrontPage_t *page, float width, float height,
                   const char *title, const char *em, const char *status ) {
	WS_FrontPageLabeled( page, width, height, wsHeaderLabel, title, em, status );
}

void WS_FrontPageLabeled( wsFrontPage_t *page, float width, float height, const char *headerLabel,
                          const char *title, const char *em, const char *status ) {
	wsTextStyle_t label, h1, h1em;
	float main, headerH, divW, statusW;

	memset( page, 0, sizeof( *page ) );
	page->label = headerLabel;
	page->width = width;
	page->height = height;
	WS_LabelStyle( &label );

	/* main { max-width: 105rem; margin: auto; padding: clamp(1rem, 4vw, 5rem) } */
	page->pageWidth = width - WS_SCROLLBAR_GUTTER;
	main = page->pageWidth < 105.0f * WS_REM ? page->pageWidth : 105.0f * WS_REM;
	page->pad = WS_Clamp( WS_REM, 0.04f * width, 5.0f * WS_REM );
	page->contentX = ( page->pageWidth - main ) * 0.5f + page->pad;
	page->contentW = main - 2.0f * page->pad;

	/* header: label and h1 (clamp(3rem, 8vw, 7rem)), status label on the right */
	page->h1Size = WS_Clamp( 3.0f * WS_REM, 0.08f * width, 7.0f * WS_REM );
	WS_H1Styles( page, &h1, &h1em );
	page->headerX = page->contentX;
	page->headerY = page->pad;
	page->h1Y = page->pad + WS_LABEL_LINE + WS_HEADING_MARGIN;
	headerH = WS_LABEL_LINE + 2.0f * WS_HEADING_MARGIN + page->h1Size;
	divW = WS_StyledWidth( &h1, title ) + WS_StyledWidth( &h1em, em );
	if ( WS_StyledWidth( &label, headerLabel ) > divW ) divW = WS_StyledWidth( &label, headerLabel );
	page->titleW = divW;
	page->titleH = headerH;
	statusW = WS_StyledWidth( &label, status );
	if ( divW + WS_REM + statusW <= page->contentW ) {
		page->statusX = page->contentX + page->contentW - statusW;
		page->statusY = page->pad;
	} else {	/* flex-wrap: the status goes to its own line */
		page->statusX = page->contentX;
		page->statusY = page->pad + headerH + WS_REM;
		headerH += WS_REM + WS_LABEL_LINE;
	}

	/* .frontend-layout: minmax(14rem, .65fr) minmax(0, 1.8fr), gap 1.5rem;
	 * one column up to 42rem */
	page->gridY = page->pad + headerH + 2.0f * WS_REM;
	page->oneColumn = width <= 42.0f * WS_REM;
	if ( !page->oneColumn ) {
		page->column1 = ( page->contentW - 1.5f * WS_REM ) * 0.65f / 2.45f;
		if ( page->column1 < 14.0f * WS_REM ) page->column1 = 14.0f * WS_REM;
		page->column2 = page->contentW - 1.5f * WS_REM - page->column1;
		if ( page->column2 < 0.0f ) page->column2 = 0.0f;
		page->column2X = page->contentX + page->column1 + 1.5f * WS_REM;
	} else {
		page->column1 = page->column2 = page->contentW;
		page->column2X = page->contentX;
	}
	page->sectionPad = WS_Clamp( WS_REM, 0.03f * width, 2.0f * WS_REM );
}

float WS_PlaceHeaderButton( const wsFrontPage_t *page, const char *label, wsRect_t *button ) {
	button->w = WS_ButtonWidth( label );
	button->h = WS_BUTTON_HEIGHT;
	if ( page->titleW + WS_REM + button->w <= page->contentW ) {
		button->x = page->contentX + page->contentW - button->w;
		button->y = page->pad;
		return page->pad + page->titleH + 2.0f * WS_REM;
	}
	button->x = page->contentX;
	button->y = page->pad + page->titleH + WS_REM;
	return button->y + button->h + 2.0f * WS_REM;
}

/* label, h2 (clamp(1.5rem, 4vw, 3rem), line-height 1), the 3D view
 * (clamp(15rem, 43vh, 32rem)), the status line and the garage button */
float WS_ShowroomLayout( wsShowroom_t *room, const wsFrontPage_t *page,
                         const char *vehicle, const char *status, qboolean garageButton ) {
	wsTextStyle_t label, body;
	float top = 1.0f + page->sectionPad, y;

	memset( room, 0, sizeof( *room ) );
	WS_LabelStyle( &label );
	WS_BodyStyle( &body );
	room->box.x = page->column2X;
	room->box.w = page->column2;
	room->x = room->box.x + 1.0f + page->sectionPad;
	room->w = page->column2 - 2.0f - 2.0f * page->sectionPad;

	room->labelY = top;
	WS_Wrap( &label, wsShowroomLabel, room->w, &room->labelLines );
	room->vehicleStyle.font = WS_CONDENSED;
	room->vehicleStyle.size = WS_Clamp( 1.5f * WS_REM, 0.04f * page->width, 3.0f * WS_REM );
	room->vehicleStyle.lineHeight = room->vehicleStyle.size;
	room->vehicleStyle.uppercase = qtrue;
	WS_StyledWrap( &room->vehicleStyle, vehicle, room->w, &room->vehicleLines );
	room->vehicleY = top + room->labelLines.count * WS_LABEL_LINE + WS_HEADING_MARGIN;
	y = room->vehicleY + ( room->vehicleLines.count > 0 ? room->vehicleLines.count : 1 ) * room->vehicleStyle.lineHeight
		+ WS_HEADING_MARGIN;
	room->car.x = room->x;
	room->car.y = y;
	room->car.w = room->w;
	room->car.h = WS_Clamp( 15.0f * WS_REM, 0.43f * page->height, 32.0f * WS_REM );
	y += room->car.h + WS_BLOCK_MARGIN;
	room->statusY = y;
	WS_Wrap( &body, status, room->w, &room->statusLines );
	y += ( room->statusLines.count > 0 ? room->statusLines.count : 1 ) * WS_BODY_LINE + WS_BLOCK_MARGIN;
	if ( garageButton ) {
		/* an inline-block on its own line after the paragraph */
		room->garage.x = room->x;
		room->garage.y = y;
		room->garage.w = WS_ButtonWidth( wsGarageButton );
		room->garage.h = WS_BUTTON_HEIGHT;
		y += WS_BUTTON_HEIGHT;
	}
	return y + page->sectionPad + 1.0f;
}

void WS_PlaceShowroom( wsShowroom_t *room, float top, float height ) {
	room->box.y = top;
	room->box.h = height;
	room->labelY += top;
	room->vehicleY += top;
	room->car.y += top;
	room->statusY += top;
	room->garage.y += top;
}

void WS_VehicleName( const char *key, char *out, int size ) {
#define WS_UNLOCK_NAME( id, name, rank ) if ( !Q_stricmp( key, id ) ) { Q_strncpyz( out, name, size ); return; }
#define WS_LABEL_NAME( id, name ) if ( !Q_stricmp( key, id ) ) { Q_strncpyz( out, name, size ); return; }
	char *c;
	qboolean start = qtrue;

	GARAGE_CAR_UNLOCKS( WS_UNLOCK_NAME )
	UI_VEHICLE_LABELS( WS_LABEL_NAME )
	/* everything else: the folder in title case (build_showroom.py) */
	Q_strncpyz( out, key, size );
	for ( c = out; *c; c++ ) {
		if ( *c == '_' ) *c = ' ';
		*c = start ? toupper( (unsigned char)*c ) : tolower( (unsigned char)*c );
		start = !isalpha( (unsigned char)*c );
	}
#undef WS_UNLOCK_NAME
#undef WS_LABEL_NAME
}

/* -------------------------------------------------------------------------
   Drawing
   ------------------------------------------------------------------------- */

void WS_DrawFrontHeader( const wsFrontPage_t *page, const char *title, const char *em, const char *status ) {
	wsTextStyle_t h1, h1em;
	char          shown[64];

	WS_DrawLabel( page->headerX, page->headerY, page->label, NULL );
	WS_H1Styles( page, &h1, &h1em );
	WS_Transform( &h1, title, shown, sizeof( shown ) );
	WS_DrawText( &h1, page->headerX, page->h1Y, shown, strlen( shown ), wsWhite );
	WS_Transform( &h1em, em, shown, sizeof( shown ) );
	WS_DrawText( &h1em, page->headerX + WS_StyledWidth( &h1, title ), page->h1Y, shown, strlen( shown ), wsAccent );
	if ( status && status[0] ) {
		WS_DrawLabel( page->statusX, page->statusY, status, NULL );
	}
}

static void WS_DrawCloudLayer( qhandle_t clouds, float x, float width, float y, float h,
                               float s0, float span, const vec4_t color ) {
	vec4_t c;
	c[0] = color[0] > 1 ? 1 : color[0];
	c[1] = color[1] > 1 ? 1 : color[1];
	c[2] = color[2] > 1 ? 1 : color[2];
	c[3] = color[3];
	trap_R_SetColor( c );
	trap_R_DrawStretchPic( x, y, width, h, s0, 0, s0 + span, 1, clouds );
}

static void WS_DrawShowroomClouds( const wsShowroom_t *room, float azimuth, qboolean night,
                                   qboolean storm, float flash ) {
	vec4_t sky = { 0.30f, 0.34f, 0.40f, 0.40f };
	vec4_t far = { 0.74f, 0.79f, 0.86f, 0.30f };
	vec4_t mid = { 0.80f, 0.85f, 0.91f, 0.42f };
	vec4_t near = { 0.86f, 0.90f, 0.95f, 0.55f };
	const wsRect_t *view = &room->car;
	qhandle_t clouds = trap_R_RegisterShaderNoMip( "menu/ui/showroom_clouds" );
	qhandle_t ramp = trap_R_RegisterShaderNoMip( "menu/ui/web_ramp_v" );
	float x = WS_Round( room->box.x ) + 1;
	float width = WS_Round( room->box.x + room->box.w ) - x - 1;
	float horizon = azimuth / 360.0f;
	float drift = 0.000001f * uis.realtime;
	float shade = night ? 0.55f : storm ? 0.62f : 1.0f;
	int i;

	if ( !clouds || width <= 0 ) return;
	for ( i = 0; i < 3; i++ ) {
		far[i] *= shade; mid[i] *= shade; near[i] *= shade;
		if ( night ) { far[i] *= 0.9f + 0.1f * i; mid[i] *= 0.9f + 0.1f * i; near[i] *= 0.9f + 0.1f * i; }
		sky[i] *= storm ? 0.55f : night ? 0.45f : 1.0f;
	}
	/* a lightning flash lights the clouds from inside */
	for ( i = 0; i < 3; i++ ) {
		far[i] += 0.5f * flash; mid[i] += 0.6f * flash; near[i] += 0.7f * flash;
	}
	if ( storm ) { far[3] += 0.12f; mid[3] += 0.14f; near[3] += 0.12f; sky[3] = 0.52f; }

	/* Drawn before the 3D scene: the sky stays behind the car. Overcast sky
	 * at the top, fading towards the turntable. */
	if ( ramp ) {
		trap_R_SetColor( sky );
		/* web_ramp_v is clear at the top: draw it upside down, from the box's top */
		trap_R_DrawStretchPic( x, room->box.y + 1, width, view->y - room->box.y + view->h * 0.5f, 0, 1, 1, 0, ramp );
	}
	WS_DrawCloudLayer( clouds, x, width, view->y + view->h * 0.04f, view->h * 0.24f,
	                   horizon * 0.6f + 3.0f * drift, 1.6f, far );
	WS_DrawCloudLayer( clouds, x, width, view->y + view->h * 0.07f, view->h * 0.28f,
	                   horizon * 0.8f + 0.37f + 6.0f * drift, 1.2f, mid );
	WS_DrawCloudLayer( clouds, x, width, view->y, view->h * 0.30f,
	                   horizon + 0.71f + 11.0f * drift, 0.9f, near );
	/* fade the sky into the room's background at both sides */
	{
		static const vec4_t background = { 0.078f, 0.078f, 0.078f, 1.0f };
		qhandle_t fade = trap_R_RegisterShaderNoMip( "menu/ui/web_ramp_h" );
		float edge = width * 0.16f;
		if ( fade ) {
			trap_R_SetColor( background );
			trap_R_DrawStretchPic( x, room->box.y + 1, edge, room->box.h - 2, 0, 0, 1, 1, fade );
			trap_R_DrawStretchPic( x + width - edge, room->box.y + 1, edge, room->box.h - 2, 1, 0, 0, 1, fade );
		}
	}
	trap_R_SetColor( NULL );
}

/* a clear night: stars above the room, twinkling a little */
static void WS_DrawShowroomStars( const wsShowroom_t *room ) {
	const wsRect_t *view = &room->car;
	qhandle_t star = trap_R_RegisterShaderNoMip( "menu/ui/showroom_star" );
	int i, seed = 911;
	vec4_t c = { 0.92f, 0.95f, 1.0f, 0 };

	if ( !star ) return;
	for ( i = 0; i < 70; i++ ) {
		float u = Q_random( &seed ), v = Q_random( &seed ), size = 1.5f + 3.2f * Q_random( &seed ) * Q_random( &seed );
		float twinkle = 0.65f + 0.35f * sin( uis.realtime * 0.0013f * ( 1.0f + Q_random( &seed ) ) + i * 1.3f );
		float edge = u < 0.5f ? u : 1.0f - u;
		c[3] = twinkle * ( 1.0f - v ) * ( edge > 0.1f ? 1.0f : edge / 0.1f ) * 0.9f;
		v *= 0.42f;
		trap_R_SetColor( c );
		trap_R_DrawStretchPic( room->box.x + u * room->box.w - size, view->y + v * view->h - size,
		                      2 * size, 2 * size, 0, 0, 1, 1, star );
	}
	trap_R_SetColor( NULL );
}

static void WS_DrawShowroomLightning( const wsRect_t *view, float position, float flash ) {
	qhandle_t bolt, glow;
	float x, width, tex0;
	vec4_t sky = { 0.55f, 0.71f, 0.92f, 0 };
	vec4_t light = { 0.90f, 0.96f, 1.0f, 0 };

	if ( flash <= 0 ) return;
	bolt = trap_R_RegisterShaderNoMip( "menu/ui/showroom_lightning" );
	glow = trap_R_RegisterShaderNoMip( "menu/ui/room_glow" );
	x = view->x + view->w * position;
	width = view->w * 0.27f;
	if ( width > view->h * 0.58f ) width = view->h * 0.58f;
	tex0 = position < 0.5f ? 0 : 1;
	sky[3] = flash * 0.30f;
	light[3] = flash;

	trap_R_SetColor( sky );
	trap_R_DrawStretchPic( x - view->w * 0.18f, view->y, view->w * 0.36f, view->h * 0.45f,
	                      0, 0, 1, 1, glow );
	trap_R_SetColor( light );
	trap_R_DrawStretchPic( x - width * 0.5f, view->y + view->h * 0.06f, width, view->h * 0.46f,
	                      tex0, 0, 1 - tex0, 1, bolt );
	trap_R_SetColor( NULL );
}

void WS_DrawShowroom( const wsShowroom_t *room, const char *vehicle, const char *status,
                      playerInfo_t *car, float azimuth, float elevation, float distance ) {
	static const vec4_t ambience[SHOWROOM_SEASON_COUNT] = {
		{ 0.00f, 0.00f, 0.00f, 0.00f },
		{ 0.22f, 0.43f, 0.69f, 0.35f },
		{ 0.22f, 0.58f, 0.34f, 0.52f },
		{ 0.95f, 0.66f, 0.24f, 0.48f },
		{ 0.72f, 0.28f, 0.10f, 0.52f }
	};
	static const vec4_t halloweenShade = { 0.014f, 0.009f, 0.026f, 0.66f };
	static const vec4_t halloweenGlow = { 0.80f, 0.32f, 0.075f, 0.58f };
	static const vec4_t nightShade = { 0.012f, 0.020f, 0.045f, 0.62f };
	static const vec4_t nightGlow = { 0.25f, 0.40f, 0.74f, 0.42f };
	static const vec4_t overcastGlow = { 0.44f, 0.55f, 0.66f, 0.45f };
	wsTextStyle_t body;

	WS_BodyStyle( &body );
	WS_DrawSection( &room->box, qtrue );
	if ( car && ( car->showroomHoliday == SHOWROOM_HALLOWEEN || car->showroomNight ) ) {
		qboolean halloween = car->showroomHoliday == SHOWROOM_HALLOWEEN;
		const wsRect_t *box = &room->box, *view = &room->car;
		qhandle_t glow = trap_R_RegisterShaderNoMip( "menu/ui/room_glow" );
		WS_FillRect( box->x + 1, box->y + 1, box->w - 2, box->h - 2, halloween ? halloweenShade : nightShade );
		trap_R_SetColor( halloween ? halloweenGlow : nightGlow );
		trap_R_DrawStretchPic( view->x, view->y + view->h * 0.22f, view->w, view->h * 0.78f, 0, 0, 1, 1, glow );
		trap_R_SetColor( NULL );
	} else if ( car && ( car->showroomSeason != SHOWROOM_CLASSIC || car->showroomWeather != SHOWROOM_WEATHER_NONE ) ) {
		const wsRect_t *view = &room->car;
		const float *tint = ambience[car->showroomSeason];
		qhandle_t glow = trap_R_RegisterShaderNoMip( "menu/ui/room_glow" );
		if ( car->showroomWeather == SHOWROOM_WEATHER_CLEAR ) tint = ambience[SHOWROOM_SUMMER];
		else if ( car->showroomWeather != SHOWROOM_WEATHER_NONE && car->showroomWeather != SHOWROOM_WEATHER_SNOW ) tint = overcastGlow;
		trap_R_SetColor( tint );
		trap_R_DrawStretchPic( view->x, view->y, view->w, view->h, 0, 0, 1, 1, glow );
		trap_R_SetColor( NULL );
	}
	if ( car && car->showroomWeather == SHOWROOM_WEATHER_FOG ) {
		/* haze over the whole room, so the fog does not end at the 3D view */
		static const vec4_t haze = { 0.62f, 0.66f, 0.70f, 0.40f };
		const wsRect_t *box = &room->box;
		trap_R_SetColor( haze );
		trap_R_DrawStretchPic( box->x + 1, box->y + 1, box->w - 2, box->h - 2, 0, 0, 1, 1,
		                       trap_R_RegisterShaderNoMip( "menu/ui/room_glow" ) );
		trap_R_SetColor( NULL );
	}
	if ( car && car->showroomWeather == SHOWROOM_WEATHER_CLEAR && car->showroomNight ) {
		WS_DrawShowroomStars( room );
	}
	if ( car && ( car->showroomWeather == SHOWROOM_WEATHER_CLOUD || car->showroomWeather == SHOWROOM_WEATHER_STORM
	              || car->showroomWeather == SHOWROOM_WEATHER_RAIN ) ) {
		WS_DrawShowroomClouds( room, azimuth, car->showroomNight, car->showroomWeather == SHOWROOM_WEATHER_STORM,
		                       car->showroomLightning );
	}
	if ( car && car->showroomWeather == SHOWROOM_WEATHER_STORM ) {
		WS_DrawShowroomLightning( &room->car, car->showroomLightningPosition, car->showroomLightning );
	}
	WS_DrawLabel( room->x, room->labelY, wsShowroomLabel, &room->labelLines );
	WS_DrawLines( &room->vehicleStyle, room->x, room->vehicleY, vehicle, &room->vehicleLines, wsWhite );
	WS_DrawLines( &body, room->x, room->statusY, status, &room->statusLines, wsWhite );
	if ( room->garage.w > 0.0f ) {
		WS_DrawButton( &room->garage, wsGarageButton, qtrue, qfalse );
	}
	if ( car ) {
		UI_DrawVehicleWebView( room->car.x, room->car.y, room->car.w, room->car.h, car, uis.realtime,
		                       azimuth, elevation, distance );
	}
}
