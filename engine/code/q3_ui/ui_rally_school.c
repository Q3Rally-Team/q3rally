/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

The driving school's loading screen and briefing (tools/ui_webstyle/hud_design
gen.py: school_loading). A lesson's map (its arena has "lesson") loads under
this screen instead of the map loading screen: the lesson, what it teaches,
the task, the medal marks and the best so far. Once the map is in, the same
screen stays as a menu ("ui_schoolbrief", sent by the cgame) with Start; the
car waits (g_rally_tutorial.c) until Start sends "school_start" to the cgame.
*/

#include "ui_local.h"
#include "ui_rally_maploadlayout.h"

static const vec4_t schoolSurface = { 0x16 / 255.0f, 0x16 / 255.0f, 0x16 / 255.0f, 1.0f };
static const vec4_t schoolLine    = { 0x33 / 255.0f, 0x33 / 255.0f, 0x33 / 255.0f, 1.0f };
static const vec4_t schoolSep     = { 0x37 / 255.0f, 0x37 / 255.0f, 0x37 / 255.0f, 1.0f };
static const vec4_t schoolText    = { 0xdd / 255.0f, 0xdd / 255.0f, 0xdd / 255.0f, 1.0f };
static const vec4_t schoolMedal[4] = {
	{ 0.23f, 0.23f, 0.23f, 1.0f },
	{ 201 / 255.0f, 138 / 255.0f, 82 / 255.0f, 1.0f },	/* bronze */
	{ 201 / 255.0f, 206 / 255.0f, 214 / 255.0f, 1.0f },	/* silver */
	{ 242 / 255.0f, 193 / 255.0f, 78 / 255.0f, 1.0f },	/* gold */
};

static struct {
	menuframework_s	menu;
	wsRect_t		start;
	int				openedAt;
} s_school;

/* the arena of a driving school lesson, NULL: not one */
const char *UI_SchoolArena( const char *map ) {
	const char *info;
	if ( !map || !map[0] ) return NULL;
	info = UI_GetArenaInfoByMap( map );
	if ( !info || atoi( Info_ValueForKey( info, "lesson" ) ) <= 0 ) return NULL;
	return info;
}

/* a medal mark as text, by what the lesson measures (its arena's "medal") */
static void UI_SchoolValue( const char *kind, float v, char *out, int size ) {
	qboolean metric = trap_Cvar_VariableValue( "cg_metricUnits" ) != 0.0f;
	if ( !Q_stricmp( kind, "speed" ) ) {
		if ( metric ) Com_sprintf( out, size, "%d km/h", (int)( v + 0.5f ) );
		else Com_sprintf( out, size, "%d mph", (int)( v * 0.621371f + 0.5f ) );
	} else if ( !Q_stricmp( kind, "stop" ) ) {
		if ( metric ) Com_sprintf( out, size, "%.1f m", v );
		else Com_sprintf( out, size, "%.1f ft", v * 3.28084f );
	} else if ( !Q_stricmp( kind, "place" ) ) {
		Com_sprintf( out, size, "P%d", (int)( v + 0.5f ) );
	} else {
		int ms = (int)( v * 1000.0f + 0.5f );
		Com_sprintf( out, size, "%d:%02d.%d", ms / 60000, ( ms / 1000 ) % 60, ( ms / 100 ) % 10 );
	}
}

static void UI_SchoolMedal( float x, float y, float size, int medal ) {
	static qhandle_t disc, ribbon;
	if ( !disc ) {
		disc = trap_R_RegisterShaderNoMip( "menu/art/hud_medal" );
		ribbon = trap_R_RegisterShaderNoMip( "menu/art/hud_medal_ribbon" );
	}
	trap_R_SetColor( medal > 0 ? wsAccent : schoolLine );
	trap_R_DrawStretchPic( WS_Round( x ), WS_Round( y ), WS_Round( size ), WS_Round( size ), 0, 0, 1, 1, ribbon );
	trap_R_SetColor( schoolMedal[medal] );
	trap_R_DrawStretchPic( WS_Round( x ), WS_Round( y ), WS_Round( size ), WS_Round( size ), 0, 0, 1, 1, disc );
	trap_R_SetColor( NULL );
}

static void UI_SchoolSection( const wsRect_t *box ) {
	float x0 = WS_Round( box->x ), y0 = WS_Round( box->y ), x1 = WS_Round( box->x + box->w ), y1 = WS_Round( box->y + box->h );
	WS_FillRect( x0, y0, x1 - x0, y1 - y0, schoolLine );
	WS_FillRect( x0, y0, x1 - x0, 2, wsAccent );
	WS_FillRect( x0 + 1, y0 + 2, x1 - x0 - 2, y1 - y0 - 3, schoolSurface );
}

/* a label (mono, uppercase) in a colour */
static float UI_SchoolLabel( float x, float y, const char *text, const float *color ) {
	wsTextStyle_t label;
	wsLines_t lines;
	char shown[128];
	WS_LabelStyle( &label );
	label.uppercase = qtrue;
	WS_Transform( &label, text, shown, sizeof( shown ) );
	WS_Wrap( &label, shown, 1.0e6f, &lines );
	WS_DrawLines( &label, x, y, shown, &lines, color );
	return lines.width[0];
}

/* a paragraph; returns its height */
static float UI_SchoolText( const wsTextStyle_t *style, float x, float y, float w, const char *text, const float *color ) {
	wsLines_t lines;
	WS_Wrap( style, text, w, &lines );
	WS_DrawLines( style, x, y, text, &lines, color );
	return lines.count * style->lineHeight;
}

/*
========================
UI_DrawSchoolScreen

The lesson's screen: loading (ready: qfalse; detail and the progress, -1 when
unknown) or waiting for Start. The frame is the map loading screen's
(MapLoad_Layout), the sections reach down to the page's padding.
========================
*/
void UI_DrawSchoolScreen( const char *map, const char *info, qboolean ready, const char *detail, float progress ) {
	mapLoadLayout_t l;
	wsTextStyle_t label, body, h1, h1em, title, big, mono;
	char shown[256], line[128], value[32], best[64], kind[16];
	int lesson = atoi( Info_ValueForKey( info, "lesson" ) ), i, bestMedal = 0;
	float x, y, w, h, shotW, shotH, tx, bottom, bestValue = 0.0f;
	qhandle_t shot;

	/* a copy: Info_ValueForKey() hands out one of two static buffers, the next calls overwrite it */
	Q_strncpyz( kind, Info_ValueForKey( info, "medal" ), sizeof( kind ) );

	memset( &l, 0, sizeof( l ) );
	Q_strncpyz( l.name, Info_ValueForKey( info, "longname" ), sizeof( l.name ) );
	Q_strncpyz( l.detail, detail ? detail : "", sizeof( l.detail ) );
	l.image = qtrue;
	MapLoad_Layout( &l, WS_ViewportWidth(), WS_ViewportHeight() );
	WS_LabelStyle( &label );
	WS_BodyStyle( &body );
	h1.font = WS_CONDENSED; h1.size = l.h1Size; h1.spacing = 0.0f; h1.lineHeight = l.h1Size; h1.uppercase = qtrue;
	h1em = h1; h1em.font = WS_CONDENSED_ITALIC;
	title = l.title;
	big = l.title;
	big.size = big.lineHeight = WS_Clamp( 1.6f * WS_REM, 0.035f * l.width, 2.9f * WS_REM );
	body.size = 1.125f * WS_REM;
	body.lineHeight = 1.75f * WS_REM;
	mono.font = WS_MONO; mono.size = 1.125f * WS_REM; mono.spacing = 0.0f; mono.lineHeight = 1.5f * WS_REM; mono.uppercase = qfalse;

	WS_DrawBackground( l.pageWidth, l.height );
	UI_SchoolLabel( l.contentX, l.labelY, "Q3Rally / Driving school", wsAccent );
	/* "LESSON 2. BRAKING." at the right */
	Com_sprintf( line, sizeof( line ), "Lesson %d. ", lesson );
	WS_Transform( &h1, line, shown, sizeof( shown ) );
	w = WS_StyledWidth( &h1, line );
	Com_sprintf( value, sizeof( value ), "%s.", l.name );
	WS_Transform( &h1em, value, best, sizeof( best ) );
	x = l.contentX + l.contentW - w - WS_StyledWidth( &h1em, best );
	if ( x < l.contentX ) x = l.contentX;
	WS_DrawText( &h1, x, l.h1Y, shown, strlen( shown ), wsWhite );
	WS_DrawText( &h1em, x + w, l.h1Y, best, strlen( best ), wsAccent );

	/* both sections down to the page's padding */
	h = l.height - l.pad - l.preview.y;
	if ( h < l.preview.h ) h = l.preview.h;
	l.preview.h = l.status.h = h;
	bottom = l.preview.y + h - 1.0f - l.sectionPad;
	UI_SchoolSection( &l.preview );
	UI_SchoolSection( &l.status );

	/* the lesson: the levelshot, beside it the lesson's number, title, place */
	y = l.preview.y + 2.0f + l.sectionPad;
	shotW = l.previewW * 0.4f;
	shotH = shotW * 9.0f / 16.0f;
	Com_sprintf( line, sizeof( line ), "levelshots/%s", map );
	shot = trap_R_RegisterShaderNoMip( line );
	if ( shot ) {
		trap_R_SetColor( NULL );
		trap_R_DrawStretchPic( WS_Round( l.previewX ), WS_Round( y ), WS_Round( shotW ), WS_Round( shotH ),
		                       0.0f, 0.21875f, 1.0f, 0.78125f, shot );
	}
	tx = l.previewX + shotW + 24.0f;
	Com_sprintf( line, sizeof( line ), "Driving school \xb7 %d / 8", lesson );
	UI_SchoolLabel( tx, y, line, wsAccent );
	WS_Transform( &big, l.name, shown, sizeof( shown ) );
	WS_DrawText( &big, tx, y + WS_LABEL_LINE + 8.0f, shown, strlen( shown ), wsWhite );
	WS_BodyStyle( &label );
	UI_SchoolText( &label, tx, y + WS_LABEL_LINE + 16.0f + big.lineHeight, l.previewX + l.previewW - tx,
	               Info_ValueForKey( info, "place" ), wsSummary );
	y += shotH + 20.0f;
	WS_FillRect( WS_Round( l.previewX ), WS_Round( y ), WS_Round( l.previewW ), 1, schoolSep );
	y += 20.0f;
	UI_SchoolLabel( l.previewX, y, "You learn", wsMuted );
	y += WS_LABEL_LINE + 8.0f;
	y += UI_SchoolText( &body, l.previewX, y, l.previewW, Info_ValueForKey( info, "learn" ), schoolText ) + 16.0f;
	UI_SchoolLabel( l.previewX, y, "The task", wsMuted );
	y += WS_LABEL_LINE + 8.0f;
	UI_SchoolText( &body, l.previewX, y, l.previewW, Info_ValueForKey( info, "task" ), schoolText );

	/* the status: loading or ready, the medal marks, the best, Start */
	x = l.statusX;
	w = l.statusW;
	y = l.status.y + 2.0f + l.sectionPad;
	UI_SchoolLabel( x, y, ready ? "Lesson ready" : "Connection / loading", wsAccent );
	y += WS_LABEL_LINE + WS_HEADING_MARGIN;
	WS_Transform( &title, ready ? "Ready when you are" : l.detail, shown, sizeof( shown ) );
	WS_DrawText( &title, x, y, shown, strlen( shown ), wsWhite );
	y += title.lineHeight + 28.0f;
	if ( ready || progress >= 1.0f ) WS_DrawProgress( x, y, w, 1.0f );
	else if ( progress >= 0.0f ) WS_DrawProgress( x, y, w, progress );
	else {
		float phase = ( uis.realtime % 2000 ) / 2000.0f;
		WS_DrawProgressRange( x, y, w, phase * 1.2f - 0.2f, phase * 1.2f );
	}
	y += WS_REM + 22.0f;
	WS_FillRect( WS_Round( x ), WS_Round( y ), WS_Round( w ), 1, schoolSep );
	y += 20.0f;
	UI_SchoolLabel( x, y, "Medals", wsMuted );
	y += WS_LABEL_LINE + 10.0f;
	for ( i = 0; i < 3; i++ ) {
		static const char *names[3] = { "Gold", "Silver", "Bronze" };
		UI_SchoolMedal( x, y + ( mono.lineHeight - 23.0f ) * 0.5f, 23.0f, 3 - i );
		UI_SchoolLabel( x + 33.0f, y + ( mono.lineHeight - WS_LABEL_LINE ) * 0.5f, names[i], wsSummary );
		if ( i < 2 ) UI_SchoolValue( kind, atof( Info_ValueForKey( info, i == 0 ? "gold" : "silver" ) ), value, sizeof( value ) );
		else Q_strncpyz( value, "finish the lesson", sizeof( value ) );
		WS_DrawText( &mono, x + 140.0f, y, value, strlen( value ), wsWhite );
		y += mono.lineHeight + 8.0f;
	}
	trap_Cvar_VariableStringBuffer( va( "school_best%d", lesson ), best, sizeof( best ) );
	if ( best[0] ) sscanf( best, "%d %f", &bestMedal, &bestValue );
	if ( bestMedal > 0 ) {
		y += 6.0f;
		w = UI_SchoolLabel( x, y + ( mono.lineHeight - WS_LABEL_LINE ) * 0.5f, "Your best", wsMuted );
		UI_SchoolMedal( x + w + 12.0f, y + ( mono.lineHeight - 21.0f ) * 0.5f, 21.0f, bestMedal > 3 ? 3 : bestMedal );
		UI_SchoolValue( kind, bestValue, value, sizeof( value ) );
		WS_DrawText( &mono, x + w + 42.0f, y, value, strlen( value ), wsWhite );
	}

	/* at the bottom (or under the marks when the screen is low): the note, and
	 * ready: Start with its keys */
	WS_BodyStyle( &body );
	y += mono.lineHeight + 24.0f;
	{
		const char *note = ready ? "Read the briefing, then start: the clock runs from the first metre."
		                         : "The lesson waits for you once the track is ready.";
		wsLines_t lines;
		float noteH, below = ready ? 16.0f + WS_BUTTON_HEIGHT : 0.0f;
		WS_Wrap( &body, note, l.statusW, &lines );
		noteH = lines.count * WS_BODY_LINE;
		if ( y < bottom - below - noteH ) y = bottom - below - noteH;
		UI_SchoolText( &body, x, y, l.statusW, note, wsWhite );
		y += noteH + 16.0f;
	}
	if ( ready ) {
		s_school.start.x = x;
		s_school.start.w = WS_ButtonWidth( "Start lesson" );
		s_school.start.h = WS_BUTTON_HEIGHT;
		s_school.start.y = y;
		WS_DrawButton( &s_school.start, "Start lesson", qfalse, qtrue );
		w = UI_SchoolLabel( x + s_school.start.w + 18.0f, s_school.start.y + ( s_school.start.h - WS_LABEL_LINE ) * 0.5f,
		                    "Fire \xb7 start", wsSummary );
		UI_SchoolLabel( x + s_school.start.w + 36.0f + w, s_school.start.y + ( s_school.start.h - WS_LABEL_LINE ) * 0.5f,
		                "Esc \xb7 menu", wsMuted );
	}
}

/* ------------------------------------------------------------------ the briefing menu */

static void UI_SchoolBrief_Draw( void ) {
	char info[MAX_INFO_STRING], map[MAX_QPATH];
	const char *arena;
	map[0] = 0;
	if ( trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) ) ) {
		Q_strncpyz( map, Info_ValueForKey( info, "mapname" ), sizeof( map ) );
	}
	arena = UI_SchoolArena( map );
	if ( !arena ) {
		UI_PopMenu();
		return;
	}
	UI_DrawSchoolScreen( map, arena, qtrue, NULL, 1.0f );
	UI_DrawHandlePic( uis.cursorx - 16, uis.cursory - 16, 32, 32, uis.cursor );
}

static void UI_SchoolBrief_Go( void ) {
	UI_ForceMenuOff();
	trap_Cmd_ExecuteText( EXEC_APPEND, "school_start\n" );
}

static sfxHandle_t UI_SchoolBrief_Key( int key ) {
	char binding[64];
	float cx = uis.cursorx * uis.xscale + uis.bias, cy = uis.cursory * uis.yscale;
	const wsRect_t *b = &s_school.start;
	if ( uis.realtime - s_school.openedAt < 300 ) return 0;
	if ( key == K_ESCAPE ) {
		UI_ForceMenuOff();
		trap_Cmd_ExecuteText( EXEC_APPEND, "disconnect\n" );
		return 0;
	}
	trap_Key_GetBindingBuf( key, binding, sizeof( binding ) );
	if ( key == K_ENTER || key == K_KP_ENTER || key == K_SPACE || !Q_stricmp( binding, "+attack" ) ||
	     ( key == K_MOUSE1 && cx >= b->x && cx < b->x + b->w && cy >= b->y && cy < b->y + b->h ) ) {
		UI_SchoolBrief_Go();
	}
	return 0;
}

/* "ui_schoolbrief": the lesson is in; its screen stays until Start */
void UI_SchoolBriefMenu( void ) {
	memset( &s_school, 0, sizeof( s_school ) );
	s_school.menu.draw = UI_SchoolBrief_Draw;
	s_school.menu.key = UI_SchoolBrief_Key;
	s_school.menu.fullscreen = qtrue;
	s_school.openedAt = uis.realtime;
	uis.menusp = 0;
	UI_PushMenu( &s_school.menu );
}

/* ------------------------------------------------------------------ the driving school in the menus */

#include "ui_rally_schoollayout.h"

static const vec4_t schoolRow      = { 0x14 / 255.0f, 0x14 / 255.0f, 0x14 / 255.0f, 1.0f };
static const vec4_t schoolRowTint  = { 1.0f, 0x55 / 255.0f, 0.0f, 0.16f };
static const vec4_t schoolHover    = { 0x55 / 255.0f, 0x55 / 255.0f, 0x55 / 255.0f, 1.0f };
static const vec4_t schoolDim      = { 0x88 / 255.0f, 0x88 / 255.0f, 0x88 / 255.0f, 1.0f };
static const vec4_t schoolFaint    = { 0x77 / 255.0f, 0x77 / 255.0f, 0x77 / 255.0f, 1.0f };
static const vec4_t schoolCardText = { 0xcc / 255.0f, 0xcc / 255.0f, 0xcc / 255.0f, 1.0f };
static const vec4_t schoolShot     = { 0x22 / 255.0f, 0x22 / 255.0f, 0x22 / 255.0f, 1.0f };
static const vec4_t schoolScrim    = { 0.0f, 0.0f, 0.0f, 0.62f };
static const vec4_t schoolDialog   = { 0x19 / 255.0f, 0x19 / 255.0f, 0x19 / 255.0f, 1.0f };

typedef struct {
	char		map[MAX_QPATH];
	char		title[64], place[96], learn[256], kind[16];
	float		gold, silver;
	qboolean	installed;
	int			medal;			/* best: 0 none, 1 bronze, 2 silver, 3 gold */
	float		value;
} schoolLesson_t;

static struct {
	menuframework_s	menu;
	schoolLayout_t	layout;
	schoolLesson_t	lesson[SCHOOL_LESSONS];
	int				selected, next, lastClickRow, lastClick;
	schoolTab_t		tab;
} s_schoolMenu;

static struct {
	menuframework_s		menu;
	schoolOfferLayout_t	layout;
	qboolean			never;
} s_schoolOffer;

static float School_Cursor( float *y ) {
	*y = uis.cursory * uis.yscale;
	return uis.cursorx * uis.xscale + uis.bias;
}

static qboolean School_Inside( const wsRect_t *r, float x, float y ) {
	return r->w > 0.0f && x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

/* the lessons from their arenas, the best results from school_best<n> */
static void School_Load( void ) {
	int i, best;
	char buffer[64];

	for ( i = 0; i < SCHOOL_LESSONS; i++ ) {
		schoolLesson_t *s = &s_schoolMenu.lesson[i];
		const char *info;
		memset( s, 0, sizeof( *s ) );
		Com_sprintf( s->map, sizeof( s->map ), "q3r_school_%02d", i + 1 );
		info = UI_SchoolArena( s->map );
		s->installed = info != NULL;
		Q_strncpyz( s->title, info ? Info_ValueForKey( info, "longname" ) : schoolLessonTitles[i], sizeof( s->title ) );
		if ( info ) {
			const char *place = Info_ValueForKey( info, "place" );
			const char *dot = strstr( place, "\xb7 " );
			Q_strncpyz( s->place, dot ? dot + 2 : place, sizeof( s->place ) );
			Q_strncpyz( s->learn, Info_ValueForKey( info, "learn" ), sizeof( s->learn ) );
			Q_strncpyz( s->kind, Info_ValueForKey( info, "medal" ), sizeof( s->kind ) );
			s->gold = atof( Info_ValueForKey( info, "gold" ) );
			s->silver = atof( Info_ValueForKey( info, "silver" ) );
		} else {
			Q_strncpyz( s->place, "not installed", sizeof( s->place ) );
		}
		trap_Cvar_VariableStringBuffer( va( "school_best%d", i + 1 ), buffer, sizeof( buffer ) );
		best = 0;
		if ( buffer[0] ) sscanf( buffer, "%d %f", &best, &s->value );
		s->medal = best < 0 ? 0 : best > 3 ? 3 : best;
	}
	/* the next lesson: the first not driven yet, else the first without gold */
	s_schoolMenu.next = -1;
	for ( i = 0; i < SCHOOL_LESSONS && s_schoolMenu.next < 0; i++ ) {
		if ( !s_schoolMenu.lesson[i].medal ) s_schoolMenu.next = i;
	}
	for ( i = 0; i < SCHOOL_LESSONS && s_schoolMenu.next < 0; i++ ) {
		if ( s_schoolMenu.lesson[i].medal < 3 ) s_schoolMenu.next = i;
	}
}

/* a lesson's map as a local sprint (g_rally_tutorial.c freezes, briefs and measures) */
void UI_SchoolStartLesson( int lesson ) {
	if ( lesson < 1 || lesson > SCHOOL_LESSONS ) return;
	trap_Cvar_SetValue( "g_gametype", GT_SPRINT );
	trap_Cvar_SetValue( "sv_maxclients", 4 );		/* the race lesson's two bots and you */
	trap_Cvar_SetValue( "dedicated", 0 );
	trap_Cvar_SetValue( "timelimit", 0 );
	trap_Cvar_SetValue( "fraglimit", 0 );
	trap_Cvar_SetValue( "laplimit", 0 );
	trap_Cvar_SetValue( "capturelimit", 0 );
	trap_Cvar_SetValue( "g_trackLength", 0 );
	trap_Cvar_SetValue( "g_trackReversed", 0 );
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "wait ; wait ; map q3r_school_%02d\n", lesson ) );
}

static void School_DrawRect( const wsRect_t *r, const float *border, const float *fill ) {
	float x0 = WS_Round( r->x ), y0 = WS_Round( r->y ), x1 = WS_Round( r->x + r->w ), y1 = WS_Round( r->y + r->h );
	WS_FillRect( x0, y0, x1 - x0, y1 - y0, border );
	WS_FillRect( x0 + 1, y0 + 1, x1 - x0 - 2, y1 - y0 - 2, fill );
}

static void School_Mono( const wsTextStyle_t *style, float x, float y, const char *text, const float *color ) {
	WS_DrawText( style, x, y, text, strlen( text ), color );
}

static void School_DrawHeader( const schoolLayout_t *l ) {
	wsTextStyle_t h1, h1em, mono;
	h1.font = WS_CONDENSED; h1.size = l->h1Size; h1.spacing = 0.0f; h1.lineHeight = l->h1Size; h1.uppercase = qtrue;
	h1em = h1; h1em.font = WS_CONDENSED_ITALIC;
	mono.font = WS_MONO; mono.size = 0.9f * WS_REM; mono.spacing = 0.0f; mono.lineHeight = 16.0f; mono.uppercase = qfalse;
	WS_DrawLabel( l->contentX, l->labelY, "Q3RALLY / DRIVING SCHOOL", NULL );
	WS_DrawText( &h1, l->contentX, l->h1Y, "LEARN TO ", 9, wsWhite );
	WS_DrawText( &h1em, l->contentX + WS_StyledWidth( &h1, "Learn to " ), l->h1Y, "RACE.", 5, wsAccent );
	WS_DrawButton( &l->back, "Back to main menu", qtrue, qfalse );
	School_Mono( &mono, l->tabHit[0].x, l->tabY, schoolTabs[0], l->tab == SCHOOL_TAB_LESSONS ? wsAccent : schoolDim );
	School_Mono( &mono, l->tabHit[1].x, l->tabY, schoolTabs[1], l->tab == SCHOOL_TAB_MODES ? wsAccent : schoolDim );
}

static void School_DrawLessons( const schoolLayout_t *l, float cx, float cy ) {
	wsTextStyle_t label;
	char text[128], value[32];
	int i, k, driven = 0, tally[4] = { 0, 0, 0, 0 };
	const schoolLesson_t *s;
	float x, w;

	WS_LabelStyle( &label );
	label.uppercase = qtrue;
	WS_DrawSection( &l->left, qfalse );
	for ( i = 0; i < SCHOOL_LESSONS; i++ ) {
		if ( s_schoolMenu.lesson[i].medal ) driven++;
		tally[s_schoolMenu.lesson[i].medal]++;
	}
	/* the tally at the right: gold, silver, bronze; the count shortens when they meet */
	x = l->leftX + l->leftW;
	for ( k = 1; k <= 3; k++ ) {
		Com_sprintf( value, sizeof( value ), "%d", tally[k] );
		x -= WS_StyledWidth( &l->valueStyle, value ) + 26.0f + ( k < 3 ? 1.1f * WS_REM : 0.0f );
	}
	Com_sprintf( text, sizeof( text ), "%d / 8 lessons driven", driven );
	WS_Transform( &label, text, value, sizeof( value ) );
	if ( l->leftX + WS_StyledWidth( &label, value ) + 1.0f * WS_REM > x ) {
		Com_sprintf( text, sizeof( text ), "%d / 8 driven", driven );
	}
	UI_SchoolLabel( l->leftX, l->summaryY, text, wsSummary );
	x = l->leftX + l->leftW;
	for ( k = 1; k <= 3; k++ ) {
		Com_sprintf( value, sizeof( value ), "%d", tally[k] );
		w = WS_StyledWidth( &l->valueStyle, value );
		x -= w;
		School_Mono( &l->valueStyle, x, l->summaryY + ( WS_LABEL_LINE - l->valueStyle.lineHeight ) * 0.5f, value, wsWhite );
		x -= 20.0f + 6.0f;
		UI_SchoolMedal( x, l->summaryY + ( WS_LABEL_LINE - 20.0f ) * 0.5f, 20.0f, k );
		x -= 1.1f * WS_REM;
	}

	for ( i = 0; i < SCHOOL_LESSONS; i++ ) {
		const wsRect_t *r = &l->row[i];
		qboolean sel = i == s_schoolMenu.selected, hover = School_Inside( r, cx, cy );
		s = &s_schoolMenu.lesson[i];
		School_DrawRect( r, sel ? wsAccent : hover ? schoolHover : schoolLine, schoolRow );
		if ( sel ) WS_FillRect( WS_Round( r->x ) + 1, WS_Round( r->y ) + 1, WS_Round( r->w ) - 2, WS_Round( r->h ) - 2, schoolRowTint );
		Com_sprintf( text, sizeof( text ), "%02d", i + 1 );
		School_Mono( &l->numberStyle, r->x + 0.9f * WS_REM, r->y + ( r->h - l->numberStyle.lineHeight ) * 0.5f, text,
		             sel ? wsAccent : schoolDim );
		WS_Transform( &l->rowTitleStyle, s->title, text, sizeof( text ) );
		WS_DrawText( &l->rowTitleStyle, r->x + l->rowTextX, r->y + l->rowTitleY, text, strlen( text ), wsWhite );
		WS_DrawText( &l->placeStyle, r->x + l->rowTextX, r->y + l->rowPlaceY, s->place, strlen( s->place ), wsMuted );
		if ( s->medal ) {
			UI_SchoolValue( s->kind, s->value, value, sizeof( value ) );
			w = WS_StyledWidth( &l->valueStyle, value );
			x = r->x + r->w - 0.9f * WS_REM - w;
			School_Mono( &l->valueStyle, x, r->y + ( r->h - l->valueStyle.lineHeight ) * 0.5f, value, wsWhite );
			UI_SchoolMedal( x - 0.7f * WS_REM - l->medalSize, r->y + ( r->h - l->medalSize ) * 0.5f, l->medalSize, s->medal );
		} else {
			const char *note = !s->installed ? "missing" : i == s_schoolMenu.next ? "next" : "not driven yet";
			char shown[32];
			float textW = WS_StyledWidth( &l->rowTitleStyle, text ), placeW = WS_StyledWidth( &l->placeStyle, s->place );
			float room = r->w - 0.9f * WS_REM - l->rowTextX - 0.8f * WS_REM - ( textW > placeW ? textW : placeW );
			WS_Transform( &label, note, shown, sizeof( shown ) );
			w = WS_StyledWidth( &label, shown );
			if ( w > room && note[0] == 'n' && note[1] == 'o' ) {
				/* a narrow row: the long note would run into the title */
				note = "open";
				WS_Transform( &label, note, shown, sizeof( shown ) );
				w = WS_StyledWidth( &label, shown );
			}
			UI_SchoolLabel( r->x + r->w - 0.9f * WS_REM - w, r->y + ( r->h - WS_LABEL_LINE ) * 0.5f, note,
			                i == s_schoolMenu.next ? wsAccent : schoolFaint );
		}
	}

	/* the chosen lesson */
	s = &s_schoolMenu.lesson[s_schoolMenu.selected];
	WS_DrawSection( &l->right, qfalse );
	Com_sprintf( text, sizeof( text ), "Lesson %d / 8%s", s_schoolMenu.selected + 1,
	             s_schoolMenu.selected == s_schoolMenu.next ? " \xb7 next" : "" );
	UI_SchoolLabel( l->rightX, l->lessonLabelY, text, wsAccent );
	WS_Transform( &l->titleStyle, s->title, text, sizeof( text ) );
	WS_DrawText( &l->titleStyle, l->rightX, l->titleY, text, strlen( text ), wsWhite );
	if ( l->shot.h > 0.0f ) {
		qhandle_t shot = trap_R_RegisterShaderNoMip( va( "levelshots/%s", s->map ) );
		WS_FillRect( WS_Round( l->shot.x ), WS_Round( l->shot.y ), WS_Round( l->shot.w ), WS_Round( l->shot.h ), schoolShot );
		if ( shot ) {
			/* the levelshot is 16:9; the box shows its middle */
			float t = 0.5f * ( 1.0f - ( l->shot.h / l->shot.w ) * 16.0f / 9.0f );
			if ( t < 0.0f ) t = 0.0f;
			trap_R_SetColor( NULL );
			trap_R_DrawStretchPic( WS_Round( l->shot.x ), WS_Round( l->shot.y ), WS_Round( l->shot.w ), WS_Round( l->shot.h ),
			                       0.0f, t, 1.0f, 1.0f - t, shot );
		} else {
			/* no levelshot yet: the lesson's number, large and quiet */
			wsTextStyle_t big;
			char number[8];
			float w;
			big.font = WS_CONDENSED_ITALIC;
			big.size = l->shot.h * 0.55f;
			big.lineHeight = big.size;
			big.spacing = 0.0f;
			big.uppercase = qfalse;
			Com_sprintf( number, sizeof( number ), "%02d", s_schoolMenu.selected + 1 );
			w = WS_TextWidth( &big, number, strlen( number ) );
			WS_DrawText( &big, l->shot.x + ( l->shot.w - w ) * 0.5f, l->shot.y + ( l->shot.h - big.lineHeight ) * 0.5f,
			             number, strlen( number ), wsLine );
		}
	}
	UI_SchoolLabel( l->rightX, l->learnLabelY, "You learn", wsMuted );
	WS_DrawLines( &l->learnStyle, l->rightX, l->learnY, l->learn, &l->learnLines, schoolText );
	UI_SchoolLabel( l->marksX, l->marksLabelY, "Medals", wsMuted );
	for ( k = 0; k < 3; k++ ) {
		static const char *names[3] = { "Gold", "Silver", "Bronze" };
		float y = l->marksY + k * l->markLine;
		UI_SchoolMedal( l->marksX, y + ( l->markLine - 22.0f ) * 0.5f - 2.0f, 22.0f, 3 - k );
		UI_SchoolLabel( l->marksX + 32.0f, y + ( l->markLine - WS_LABEL_LINE ) * 0.5f - 2.0f, names[k], wsSummary );
		if ( k < 2 && s->installed ) UI_SchoolValue( s->kind, k == 0 ? s->gold : s->silver, value, sizeof( value ) );
		else Q_strncpyz( value, k < 2 ? "-" : "finish", sizeof( value ) );
		School_Mono( &l->valueStyle, l->marksX + 32.0f + 5.5f * WS_REM, y + ( l->markLine - l->valueStyle.lineHeight ) * 0.5f - 2.0f,
		             value, wsWhite );
	}
	Com_sprintf( text, sizeof( text ), "Start lesson %d", s_schoolMenu.selected + 1 );
	{
		wsRect_t b = l->start;
		b.w = WS_ButtonWidth( text );
		if ( s->installed ) WS_DrawButton( &b, text, qfalse, School_Inside( &b, cx, cy ) );
		else WS_DrawButton( &b, text, qtrue, qfalse );
	}
	{
		wsTextStyle_t body;
		WS_BodyStyle( &body );
		Com_sprintf( text, sizeof( text ), "Dry Lake Proving Ground \xb7 %s", s->place );
		WS_SetClipX( l->placeX, l->rightX + l->rightW );
		WS_DrawText( &body, l->placeX, l->placeY, text, strlen( text ), wsMuted );
		WS_SetClipX( 0.0f, 0.0f );
	}
}

static void School_DrawModes( const schoolLayout_t *l, float cx, float cy ) {
	wsTextStyle_t body;
	char shown[128];
	int i, g;

	for ( g = 0; g < SCHOOL_MODE_GROUPS; g++ ) {
		UI_SchoolLabel( l->groupX[g], l->groupY[g], schoolModeGroups[g], wsAccent );
	}
	for ( i = 0; i < SCHOOL_MODES; i++ ) {
		const wsRect_t *c = &l->card[i];
		float y = c->y + 1.0f + l->cardPad, x = c->x + 1.0f + l->cardPad;
		School_DrawRect( c, schoolLine, schoolRow );
		WS_Transform( &l->cardTitleStyle, schoolModes[i].name, shown, sizeof( shown ) );
		WS_DrawText( &l->cardTitleStyle, x, y, shown, strlen( shown ), wsWhite );
		y += l->cardTitleStyle.lineHeight + 0.35f * WS_REM;
		WS_Transform( &l->cardTagStyle, schoolModes[i].tags, shown, sizeof( shown ) );
		WS_DrawText( &l->cardTagStyle, x, y, shown, strlen( shown ), schoolDim );
		y += l->cardTagStyle.lineHeight + 0.4f * WS_REM;
		WS_DrawLines( &l->cardTextStyle, x, y, schoolModes[i].text, &l->cardLines[i], schoolCardText );
	}
	WS_DrawButton( &l->play, "Play offline", qfalse, School_Inside( &l->play, cx, cy ) );
	WS_BodyStyle( &body );
	UI_SchoolText( &body, l->hintX, l->hintY, l->hintW,
	               "Pick a mode and a track in Offline; the race lesson (8) is a good first step.", wsMuted );
}

static void School_Build( void ) {
	schoolLayout_t *l = &s_schoolMenu.layout;
	memset( l, 0, sizeof( *l ) );
	l->tab = s_schoolMenu.tab;
	Q_strncpyz( l->learn, s_schoolMenu.lesson[s_schoolMenu.selected].learn, sizeof( l->learn ) );
	School_Layout( l, WS_ViewportWidth(), WS_ViewportHeight() );
}

static void School_MenuDraw( void ) {
	schoolLayout_t *l = &s_schoolMenu.layout;
	float cx, cy;
	School_Build();
	cx = School_Cursor( &cy );
	WS_DrawBackground( l->pageWidth, l->pageHeight > WS_ViewportHeight() ? l->pageHeight : WS_ViewportHeight() );
	School_DrawHeader( l );
	if ( s_schoolMenu.tab == SCHOOL_TAB_MODES ) School_DrawModes( l, cx, cy );
	else School_DrawLessons( l, cx, cy );
	UI_DrawHandlePic( uis.cursorx - 16, uis.cursory - 16, 32, 32, uis.cursor );
}

static void School_Start( void ) {
	if ( !s_schoolMenu.lesson[s_schoolMenu.selected].installed ) return;
	UI_SchoolStartLesson( s_schoolMenu.selected + 1 );
}

static sfxHandle_t School_MenuKey( int key ) {
	const schoolLayout_t *l = &s_schoolMenu.layout;
	float x, y;
	int i;

	if ( key & K_CHAR_FLAG ) return 0;
	x = School_Cursor( &y );
	switch ( key ) {
	case K_ESCAPE:
	case K_PAD0_B:
		UI_PopMenu();
		return menu_out_sound;
	case K_TAB:
		s_schoolMenu.tab = s_schoolMenu.tab == SCHOOL_TAB_LESSONS ? SCHOOL_TAB_MODES : SCHOOL_TAB_LESSONS;
		return menu_move_sound;
	case K_MOUSE1:
		if ( School_Inside( &l->back, x, y ) ) {
			UI_PopMenu();
			return menu_out_sound;
		}
		for ( i = 0; i < 2; i++ ) {
			if ( School_Inside( &l->tabHit[i], x, y ) ) {
				s_schoolMenu.tab = (schoolTab_t)i;
				return menu_move_sound;
			}
		}
		if ( s_schoolMenu.tab == SCHOOL_TAB_MODES ) {
			if ( School_Inside( &l->play, x, y ) ) {
				UI_StartServerMenu( qfalse );
				return menu_in_sound;
			}
			return 0;
		}
		if ( School_Inside( &l->start, x, y ) ) {
			School_Start();
			return menu_in_sound;
		}
		for ( i = 0; i < SCHOOL_LESSONS; i++ ) {
			if ( !School_Inside( &l->row[i], x, y ) ) continue;
			/* a double click starts it */
			if ( i == s_schoolMenu.lastClickRow && uis.realtime - s_schoolMenu.lastClick < 500 ) {
				School_Start();
				return menu_in_sound;
			}
			s_schoolMenu.selected = i;
			s_schoolMenu.lastClickRow = i;
			s_schoolMenu.lastClick = uis.realtime;
			return menu_move_sound;
		}
		return 0;
	case K_UPARROW:
	case K_KP_UPARROW:
	case K_DOWNARROW:
	case K_KP_DOWNARROW:
		if ( s_schoolMenu.tab != SCHOOL_TAB_LESSONS ) return 0;
		i = s_schoolMenu.selected + ( key == K_UPARROW || key == K_KP_UPARROW ? -1 : 1 );
		if ( i < 0 || i >= SCHOOL_LESSONS ) return 0;
		s_schoolMenu.selected = i;
		return menu_move_sound;
	case K_LEFTARROW:
	case K_KP_LEFTARROW:
	case K_RIGHTARROW:
	case K_KP_RIGHTARROW:
		s_schoolMenu.tab = key == K_LEFTARROW || key == K_KP_LEFTARROW ? SCHOOL_TAB_LESSONS : SCHOOL_TAB_MODES;
		return menu_move_sound;
	case K_ENTER:
	case K_KP_ENTER:
		if ( s_schoolMenu.tab == SCHOOL_TAB_LESSONS ) School_Start();
		else UI_StartServerMenu( qfalse );
		return menu_in_sound;
	}
	return 0;
}

/* Main menu > DRIVING SCHOOL: the lessons (the next one chosen) and the game modes */
void UI_SchoolMenu( void ) {
	char preview[64];

	memset( &s_schoolMenu, 0, sizeof( s_schoolMenu ) );
	s_schoolMenu.menu.draw = School_MenuDraw;
	s_schoolMenu.menu.key = School_MenuKey;
	s_schoolMenu.menu.fullscreen = qtrue;
	s_schoolMenu.lastClickRow = -1;
	School_Load();
	s_schoolMenu.selected = s_schoolMenu.next >= 0 ? s_schoolMenu.next : 0;
	/* ui_schoolPreview "tab,selected" pins a state for screenshots (tools/ui_webstyle) */
	trap_Cvar_VariableStringBuffer( "ui_schoolPreview", preview, sizeof( preview ) );
	if ( preview[0] ) {
		char *field = strchr( preview, ',' );
		s_schoolMenu.tab = atoi( preview ) ? SCHOOL_TAB_MODES : SCHOOL_TAB_LESSONS;
		if ( field && atoi( field + 1 ) >= 1 && atoi( field + 1 ) <= SCHOOL_LESSONS ) s_schoolMenu.selected = atoi( field + 1 ) - 1;
	}
	UI_PushMenu( &s_schoolMenu.menu );
}

/* ------------------------------------------------------------------ the offer after the first-start wizard */

static void SchoolOffer_Close( void ) {
	if ( s_schoolOffer.never ) trap_Cvar_Set( "ui_schoolOffer", "0" );
	UI_PopMenu();
}

static void SchoolOffer_Draw( void ) {
	schoolOfferLayout_t *l = &s_schoolOffer.layout;
	wsTextStyle_t body, mono;
	char shown[64];
	float cx, cy;
	int i;

	cx = School_Cursor( &cy );
	School_OfferLayout( l, WS_ViewportWidth(), WS_ViewportHeight() );
	UI_MainMenu_DrawBehind();
	WS_FillRect( 0, 0, WS_ViewportWidth(), WS_ViewportHeight(), schoolScrim );
	School_DrawRect( &l->box, schoolLine, schoolDialog );
	WS_FillRect( WS_Round( l->box.x ), WS_Round( l->box.y ), WS_Round( l->box.w ), 4, wsAccent );
	UI_SchoolLabel( l->x, l->labelY, l->welcome, wsAccent );
	WS_DrawText( &l->titleStyle, l->x, l->titleY, "NEW TO Q3RALLY?", 15, wsWhite );
	WS_DrawLines( &l->textStyle, l->x, l->textY, schoolOfferText, &l->textLines, schoolText );
	mono.font = WS_MONO; mono.size = 0.85f * WS_REM; mono.spacing = 0.0f; mono.lineHeight = WS_REM; mono.uppercase = qfalse;
	for ( i = 0; i < SCHOOL_OFFER_TILES; i++ ) {
		const wsRect_t *t = &l->tile[i];
		wsLines_t lines;
		School_DrawRect( t, schoolLine, schoolRow );
		Com_sprintf( shown, sizeof( shown ), "%02d", i + 1 );
		School_Mono( &mono, t->x + 0.7f * WS_REM, t->y + 0.5f * WS_REM, shown, wsAccent );
		WS_Transform( &l->tileStyle, schoolLessonTitles[i], shown, sizeof( shown ) );
		WS_Wrap( &l->tileStyle, shown, t->w - 1.4f * WS_REM, &lines );
		WS_DrawLines( &l->tileStyle, t->x + 0.7f * WS_REM, t->y + 0.5f * WS_REM + mono.lineHeight + 4.0f, shown, &lines, wsWhite );
	}
	WS_FillRect( WS_Round( l->x ), WS_Round( l->sepY ), WS_Round( l->w ), 1, schoolSep );
	WS_DrawButton( &l->go, "Start the driving school", qfalse, School_Inside( &l->go, cx, cy ) );
	WS_DrawButton( &l->later, "Later", qtrue, School_Inside( &l->later, cx, cy ) );
	WS_BodyStyle( &body );
	{
		wsRect_t box;
		box.x = l->never.x;
		box.y = l->never.y + ( WS_BODY_LINE - 1.25f * WS_REM ) * 0.5f;
		box.w = box.h = 1.25f * WS_REM;
		School_DrawRect( &box, schoolHover, schoolRow );
		if ( s_schoolOffer.never ) {
			WS_FillRect( WS_Round( box.x + 4.0f ), WS_Round( box.y + 4.0f ), WS_Round( box.w - 8.0f ), WS_Round( box.h - 8.0f ), wsAccent );
		}
		WS_DrawText( &body, box.x + box.w + 0.6f * WS_REM, l->never.y, "Do not ask again", 16, wsSummary );
	}
	WS_DrawText( &body, l->x, l->noteY, schoolOfferNote, strlen( schoolOfferNote ), schoolFaint );
	UI_DrawHandlePic( uis.cursorx - 16, uis.cursory - 16, 32, 32, uis.cursor );
}

static sfxHandle_t SchoolOffer_Key( int key ) {
	const schoolOfferLayout_t *l = &s_schoolOffer.layout;
	float x, y;

	if ( key & K_CHAR_FLAG ) return 0;
	x = School_Cursor( &y );
	switch ( key ) {
	case K_ESCAPE:
		SchoolOffer_Close();
		return menu_out_sound;
	case K_ENTER:
	case K_KP_ENTER:
		SchoolOffer_Close();
		UI_SchoolMenu();
		return menu_in_sound;
	case K_MOUSE1:
		if ( School_Inside( &l->go, x, y ) ) {
			SchoolOffer_Close();
			UI_SchoolMenu();
			return menu_in_sound;
		}
		if ( School_Inside( &l->later, x, y ) ) {
			SchoolOffer_Close();
			return menu_out_sound;
		}
		if ( School_Inside( &l->never, x, y ) ) {
			s_schoolOffer.never = !s_schoolOffer.never;
			return menu_move_sound;
		}
		return 0;
	}
	return 0;
}

/* at the end of the first-start wizard: the driving school offered, unless "Do not ask again" */
void UI_SchoolOfferMenu( const char *driver ) {
	if ( !trap_Cvar_VariableValue( "ui_schoolOffer" ) ) return;
	memset( &s_schoolOffer, 0, sizeof( s_schoolOffer ) );
	Com_sprintf( s_schoolOffer.layout.welcome, sizeof( s_schoolOffer.layout.welcome ), "Q3Rally / Welcome, %s",
	             driver && driver[0] ? driver : "driver" );
	s_schoolOffer.menu.draw = SchoolOffer_Draw;
	s_schoolOffer.menu.key = SchoolOffer_Key;
	s_schoolOffer.menu.fullscreen = qtrue;
	UI_PushMenu( &s_schoolOffer.menu );
}
