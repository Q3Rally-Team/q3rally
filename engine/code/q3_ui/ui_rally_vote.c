/*
===========================================================================
Copyright (C) 2026 Q3Rally Team

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

q3rally source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with q3rally; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

/*
 * The vote page of the pause menu ("Call a vote").
 *
 * A web config page (ui_setup.c, page CONFIG_PAGE_VOTE): pick lists for a
 * map (in the running mode or one chosen above it), another mode for this
 * map, the time limit, the mode's own limit, the weather and a player to kick, buttons
 * to restart the map or go to the next one and, while a vote runs, to answer
 * it. Picking calls the vote and returns to the race. What the server allows
 * comes from CS_VOTE_OPTIONS (g_allowVote, g_voteAllow, g_voteMaps); maps
 * and modes from the .arena files, like the server checks them.
 */

#include "ui_local.h"

#define VOTE_MAX_MAPS		96
#define VOTE_MAX_CHOICES	12

#define ID_VOTE_MAPMODE		10
#define ID_VOTE_MAP			11
#define ID_VOTE_MODE		12
#define ID_VOTE_TIME		13
#define ID_VOTE_LIMIT		14
#define ID_VOTE_KICK		15
#define ID_VOTE_RESTART		16
#define ID_VOTE_NEXTMAP		17
#define ID_VOTE_YES			18
#define ID_VOTE_NO			19
#define ID_VOTE_BACK		20
#define ID_VOTE_WEATHER		21

typedef struct {
	int			gametype;
	const char	*name;		/* callvote's word; the arena type is "q3r_" + it */
	const char	*title;
} voteModeInfo_t;

static const voteModeInfo_t voteModeInfo[] = {
	{ GT_RACING,			"racing",			"Racing" },
	{ GT_RACING_DM,			"racing_dm",		"Racing Deathmatch" },
	{ GT_SPRINT,			"sprint",			"Sprint" },
	{ GT_GHOST,				"ghost",			"Ghost Race" },
	{ GT_DRAG,				"drag",				"Drag Race" },
	{ GT_DERBY,				"derby",			"Demolition Derby" },
	{ GT_LCS,				"lcs",				"Last Car Standing" },
	{ GT_HOTPOTATO,			"hotpotato",		"Hot Potato" },
	{ GT_ELIMINATION,		"elimination",		"Elimination" },
	{ GT_DEATHMATCH,		"dm",				"Deathmatch" },
	{ GT_TEAM,				"team_dm",			"Team Deathmatch" },
	{ GT_TEAM_RACING,		"team_racing",		"Team Racing" },
	{ GT_TEAM_RACING_DM,	"team_racing_dm",	"Team Racing Deathmatch" },
	{ GT_CTF,				"ctf",				"Capture the Flag" },
	{ GT_CTF4,				"ctf4",				"4-Team CTF" },
	{ GT_DOMINATION,		"dom",				"Domination" },
	{ GT_KOTH,				"koth",				"King of the Hill" },
	{ GT_AUTOBALL,			"autoball",			"Autoball" },
};
#define VOTE_NUM_MODES ARRAY_LEN( voteModeInfo )

typedef struct {
	menuframework_s	menu;
	menulist_s		mapMode;
	menulist_s		map;
	menulist_s		mode;
	menulist_s		time;
	menulist_s		limit;
	menulist_s		weather;
	menulist_s		kick;
	menutext_s		restart;
	menutext_s		nextmap;
	menutext_s		yes;
	menutext_s		no;
	menutext_s		back;

	/* the server */
	qboolean		on;
	char			allow[MAX_INFO_VALUE];
	char			maps[MAX_INFO_VALUE];
	int				gametype;
	char			mapname[MAX_QPATH];

	/* the lists' choices */
	int				mapModeType[VOTE_NUM_MODES];
	const char		*mapModeNames[VOTE_NUM_MODES + 1];
	char			mapModeText[VOTE_NUM_MODES][48];

	char			mapIds[VOTE_MAX_MAPS][MAX_QPATH];
	char			mapTitles[VOTE_MAX_MAPS][48];
	const char		*mapNames[VOTE_MAX_MAPS + 1];

	int				modeType[VOTE_NUM_MODES];
	const char		*modeNames[VOTE_NUM_MODES + 1];

	int				timeValue[VOTE_MAX_CHOICES];
	char			timeText[VOTE_MAX_CHOICES][24];
	const char		*timeNames[VOTE_MAX_CHOICES + 1];

	const char		*limitWord;		/* fraglimit, laplimit, capturelimit; NULL: none */
	int				limitValue[VOTE_MAX_CHOICES];
	char			limitText[VOTE_MAX_CHOICES][24];
	const char		*limitNames[VOTE_MAX_CHOICES + 1];

	int				kickClient[MAX_CLIENTS];
	char			kickText[MAX_CLIENTS][40];
	const char		*kickNames[MAX_CLIENTS + 1];

	char			description[512];
} voteMenu_t;

static voteMenu_t s_vote;

/* g_weather 0..3, as callvote weather takes them */
static const char *voteWeatherWords[] = { "dry", "map", "rain", "snow" };
static const char *voteWeatherNames[] = { "Dry", "As the map has it", "Rain", "Snow", NULL };

static const voteModeInfo_t *Vote_Mode( int gametype ) {
	int i;
	for ( i = 0; i < VOTE_NUM_MODES; i++ ) {
		if ( voteModeInfo[i].gametype == gametype ) return &voteModeInfo[i];
	}
	return NULL;
}

static qboolean Vote_HasWord( const char *list, const char *word ) {
	char	*p = (char *)list;
	char	*tok;

	for ( tok = COM_Parse( &p ); tok[0]; tok = COM_Parse( &p ) ) {
		if ( !Q_stricmp( tok, word ) ) return qtrue;
	}
	return qfalse;
}

static qboolean Vote_Allowed( const char *word ) {
	return s_vote.on && Vote_HasWord( s_vote.allow, word );
}

/* whether an arena has the mode, as the server's G_ArenaHasGametype */
static qboolean Vote_ArenaHas( const char *info, int gametype ) {
	char				type[MAX_INFO_VALUE];
	const voteModeInfo_t	*mode;

	Q_strncpyz( type, Info_ValueForKey( info, "type" ), sizeof( type ) );
	if ( gametype == GT_GHOST ) {
		return Vote_HasWord( type, "q3r_racing" ) || Vote_HasWord( type, "q3r_sprint" );
	}
	mode = Vote_Mode( gametype );
	return mode && Vote_HasWord( type, va( "q3r_%s", mode->name ) );
}

/* a map one may vote for: an arena that is no test map, in g_voteMaps if set */
static qboolean Vote_MapVotable( const char *info ) {
	char map[MAX_QPATH];

	if ( atoi( Info_ValueForKey( info, "testmap" ) ) ) return qfalse;
	Q_strncpyz( map, Info_ValueForKey( info, "map" ), sizeof( map ) );
	return !s_vote.maps[0] || Vote_HasWord( s_vote.maps, map );
}

static void Vote_Clean( const char *in, char *out, int size ) {
	int n = 0;
	for ( ; *in && n < size - 1; in++ ) {
		if ( Q_IsColorString( in ) ) { in++; continue; }
		out[n++] = *in;
	}
	out[n] = 0;
}

static void Vote_Call( const char *command ) {
	trap_Cmd_ExecuteText( EXEC_APPEND, va( "callvote %s\n", command ) );
	UI_ForceMenuOff();
}

/* ---------------------------------------------------------------------- */

/* the maps of the mode the map pick list is for */
static void Vote_BuildMaps( void ) {
	int			gametype = s_vote.mapModeType[s_vote.mapMode.curvalue];
	int			i, n = 0;
	const char	*info;

	for ( i = 0; i < UI_GetNumArenas() && n < VOTE_MAX_MAPS; i++ ) {
		info = UI_GetArenaInfoByNumber( i );
		if ( !info || !Vote_MapVotable( info ) || !Vote_ArenaHas( info, gametype ) ) continue;
		Q_strncpyz( s_vote.mapIds[n], Info_ValueForKey( info, "map" ), sizeof( s_vote.mapIds[0] ) );
		/* the running map in the running mode: that is "Restart map" */
		if ( gametype == s_vote.gametype && !Q_stricmp( s_vote.mapIds[n], s_vote.mapname ) ) continue;
		Vote_Clean( Info_ValueForKey( info, "longname" ), s_vote.mapTitles[n], sizeof( s_vote.mapTitles[0] ) );
		if ( !s_vote.mapTitles[n][0] ) Q_strncpyz( s_vote.mapTitles[n], s_vote.mapIds[n], sizeof( s_vote.mapTitles[0] ) );
		s_vote.mapNames[n] = s_vote.mapTitles[n];
		n++;
	}
	s_vote.mapNames[n] = NULL;
	s_vote.map.itemnames = s_vote.mapNames;
	s_vote.map.numitems = n;
	s_vote.map.curvalue = 0;
}

/* the modes for a map vote: the running one first, others if mode votes
   are allowed and some votable map has them */
static void Vote_BuildMapModes( void ) {
	const voteModeInfo_t	*mode;
	int						i, a, n = 0;

	mode = Vote_Mode( s_vote.gametype );
	s_vote.mapModeType[n] = s_vote.gametype;
	Com_sprintf( s_vote.mapModeText[n], sizeof( s_vote.mapModeText[0] ), "%s (running)", mode ? mode->title : "This mode" );
	s_vote.mapModeNames[n] = s_vote.mapModeText[n];
	n++;
	if ( Vote_Allowed( "mode" ) ) {
		for ( i = 0; i < VOTE_NUM_MODES; i++ ) {
			if ( voteModeInfo[i].gametype == s_vote.gametype ) continue;
			for ( a = 0; a < UI_GetNumArenas(); a++ ) {
				const char *info = UI_GetArenaInfoByNumber( a );
				if ( info && Vote_MapVotable( info ) && Vote_ArenaHas( info, voteModeInfo[i].gametype ) ) break;
			}
			if ( a == UI_GetNumArenas() ) continue;
			s_vote.mapModeType[n] = voteModeInfo[i].gametype;
			Q_strncpyz( s_vote.mapModeText[n], voteModeInfo[i].title, sizeof( s_vote.mapModeText[0] ) );
			s_vote.mapModeNames[n] = s_vote.mapModeText[n];
			n++;
		}
	}
	s_vote.mapModeNames[n] = NULL;
	s_vote.mapMode.itemnames = s_vote.mapModeNames;
	s_vote.mapMode.numitems = n;
	s_vote.mapMode.curvalue = 0;
}

/* the other modes the running map has */
static void Vote_BuildModes( void ) {
	const char	*info = UI_GetArenaInfoByMap( s_vote.mapname );
	int			i, n = 0;

	for ( i = 0; info && i < VOTE_NUM_MODES; i++ ) {
		if ( voteModeInfo[i].gametype == s_vote.gametype || !Vote_ArenaHas( info, voteModeInfo[i].gametype ) ) continue;
		s_vote.modeType[n] = voteModeInfo[i].gametype;
		s_vote.modeNames[n] = voteModeInfo[i].title;
		n++;
	}
	s_vote.modeNames[n] = NULL;
	s_vote.mode.itemnames = s_vote.modeNames;
	s_vote.mode.numitems = n;
}

static int Vote_Choices( const int *values, int count, const char *unit, int *outValue, char text[][24], const char **names ) {
	int i;
	for ( i = 0; i < count && i < VOTE_MAX_CHOICES; i++ ) {
		outValue[i] = values[i];
		Com_sprintf( text[i], 24, "%d %s", values[i], unit );
		names[i] = text[i];
	}
	names[i] = NULL;
	return i;
}

/* the limits, in the ranges the server accepts */
static void Vote_BuildLimits( void ) {
	static const int minutes[] = { 5, 10, 15, 20, 30, 45, 60 };
	static const int laps[] = { 1, 2, 3, 5, 7, 10, 15, 20 };
	static const int frags[] = { 10, 20, 30, 50, 75, 100 };
	static const int captures[] = { 3, 5, 8, 10, 15, 20 };
	static const int goals[] = { 3, 5, 7, 10 };
	static const int points[] = { 50, 100, 200, 300, 500 };
	int gt = s_vote.gametype;

	s_vote.time.numitems = Vote_Choices( minutes, ARRAY_LEN( minutes ), "minutes", s_vote.timeValue, s_vote.timeText, s_vote.timeNames );
	s_vote.time.itemnames = s_vote.timeNames;

	s_vote.limitWord = NULL;
	s_vote.limit.numitems = 0;
	if ( gt == GT_DEATHMATCH || gt == GT_TEAM ) {
		s_vote.limitWord = "fraglimit";
		s_vote.limit.generic.name = "Frag limit";
		s_vote.limit.numitems = Vote_Choices( frags, ARRAY_LEN( frags ), "frags", s_vote.limitValue, s_vote.limitText, s_vote.limitNames );
	} else if ( gt == GT_RACING || gt == GT_RACING_DM || gt == GT_TEAM_RACING || gt == GT_TEAM_RACING_DM || gt == GT_GHOST ) {
		s_vote.limitWord = "laplimit";
		s_vote.limit.generic.name = "Laps";
		s_vote.limit.numitems = Vote_Choices( laps, ARRAY_LEN( laps ), "laps", s_vote.limitValue, s_vote.limitText, s_vote.limitNames );
	} else if ( gt == GT_CTF || gt == GT_CTF4 ) {
		s_vote.limitWord = "capturelimit";
		s_vote.limit.generic.name = "Capture limit";
		s_vote.limit.numitems = Vote_Choices( captures, ARRAY_LEN( captures ), "captures", s_vote.limitValue, s_vote.limitText, s_vote.limitNames );
	} else if ( gt == GT_AUTOBALL ) {
		s_vote.limitWord = "capturelimit";
		s_vote.limit.generic.name = "Goal limit";
		s_vote.limit.numitems = Vote_Choices( goals, ARRAY_LEN( goals ), "goals", s_vote.limitValue, s_vote.limitText, s_vote.limitNames );
	} else if ( gt == GT_DOMINATION ) {
		s_vote.limitWord = "capturelimit";
		s_vote.limit.generic.name = "Score limit";
		s_vote.limit.numitems = Vote_Choices( points, ARRAY_LEN( points ), "points", s_vote.limitValue, s_vote.limitText, s_vote.limitNames );
	}
	s_vote.limit.itemnames = s_vote.limitNames;
}

/* everyone but us */
static void Vote_BuildPlayers( void ) {
	uiClientState_t	cs;
	char			info[MAX_INFO_STRING];
	int				i, n = 0;

	trap_GetClientState( &cs );
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		if ( i == cs.clientNum ) continue;
		trap_GetConfigString( CS_PLAYERS + i, info, sizeof( info ) );
		if ( !info[0] ) continue;
		Vote_Clean( Info_ValueForKey( info, "n" ), s_vote.kickText[n], sizeof( s_vote.kickText[0] ) );
		if ( !s_vote.kickText[n][0] ) continue;
		s_vote.kickClient[n] = i;
		s_vote.kickNames[n] = s_vote.kickText[n];
		n++;
	}
	s_vote.kickNames[n] = NULL;
	s_vote.kick.itemnames = s_vote.kickNames;
	s_vote.kick.numitems = n;
}

/* ---------------------------------------------------------------------- */

static qboolean Vote_Running( void ) {
	char t[32];
	trap_GetConfigString( CS_VOTE_TIME, t, sizeof( t ) );
	return atoi( t ) != 0;
}

static void Vote_SetEnabled( menucommon_s *item, qboolean enabled ) {
	if ( enabled ) item->flags &= ~QMF_GRAYED;
	else item->flags |= QMF_GRAYED;
}

static void Vote_SetShown( menucommon_s *item, qboolean shown ) {
	if ( shown ) item->flags &= ~QMF_HIDDEN;
	else item->flags |= QMF_HIDDEN;
}

/* what can be picked right now; called every frame the page is up */
static void Vote_Refresh( void ) {
	qboolean	running = Vote_Running();
	qboolean	free = s_vote.on && !running;
	char		subject[256], yes[16], no[16];

	Vote_SetEnabled( &s_vote.mapMode.generic, free && Vote_Allowed( "map" ) && s_vote.mapMode.numitems > 1 );
	Vote_SetEnabled( &s_vote.map.generic, free && Vote_Allowed( "map" ) && s_vote.map.numitems > 0 );
	Vote_SetEnabled( &s_vote.mode.generic, free && Vote_Allowed( "mode" ) && s_vote.mode.numitems > 0 );
	Vote_SetEnabled( &s_vote.time.generic, free && Vote_Allowed( "timelimit" ) );
	Vote_SetShown( &s_vote.limit.generic, s_vote.limitWord != NULL );
	Vote_SetEnabled( &s_vote.limit.generic, free && s_vote.limitWord && Vote_Allowed( s_vote.limitWord ) );
	Vote_SetShown( &s_vote.weather.generic, s_vote.gametype != GT_GHOST );	/* always dry */
	Vote_SetEnabled( &s_vote.weather.generic, free && Vote_Allowed( "weather" ) );
	Vote_SetEnabled( &s_vote.kick.generic, free && Vote_Allowed( "kick" ) && s_vote.kick.numitems > 0 );
	Vote_SetEnabled( &s_vote.restart.generic, free && Vote_Allowed( "restart" ) );
	Vote_SetEnabled( &s_vote.nextmap.generic, free && Vote_Allowed( "nextmap" ) );
	Vote_SetShown( &s_vote.yes.generic, running );
	Vote_SetShown( &s_vote.no.generic, running );

	if ( !s_vote.on ) {
		Q_strncpyz( s_vote.description, "Voting is switched off on this server.", sizeof( s_vote.description ) );
	} else if ( running ) {
		trap_GetConfigString( CS_VOTE_STRING, subject, sizeof( subject ) );
		trap_GetConfigString( CS_VOTE_YES, yes, sizeof( yes ) );
		trap_GetConfigString( CS_VOTE_NO, no, sizeof( no ) );
		Vote_Clean( subject, subject, sizeof( subject ) );
		Com_sprintf( s_vote.description, sizeof( s_vote.description ),
			"Vote running: %s (yes %s, no %s). Answer it here or with F1 / F2 in the race.", subject, yes, no );
	} else {
		Q_strncpyz( s_vote.description, "Pick what to vote on: the vote starts at once and passes when more than "
			"half of the players agree. Greyed out: this server does not allow it.", sizeof( s_vote.description ) );
	}
}

static void Vote_Event( void *ptr, int event ) {
	menucommon_s	*item = (menucommon_s *)ptr;
	const char		*map;
	int				i;

	if ( event != QM_ACTIVATED ) return;
	switch ( item->id ) {
	case ID_VOTE_MAPMODE:
		Vote_BuildMaps();
		break;
	case ID_VOTE_MAP:
		i = s_vote.map.curvalue;
		if ( i < 0 || i >= s_vote.map.numitems ) return;
		map = s_vote.mapIds[i];
		if ( s_vote.mapModeType[s_vote.mapMode.curvalue] != s_vote.gametype ) {
			Vote_Call( va( "map %s %s", map, Vote_Mode( s_vote.mapModeType[s_vote.mapMode.curvalue] )->name ) );
		} else {
			Vote_Call( va( "map %s", map ) );
		}
		break;
	case ID_VOTE_MODE:
		i = s_vote.mode.curvalue;
		if ( i < 0 || i >= s_vote.mode.numitems ) return;
		Vote_Call( va( "mode %s", Vote_Mode( s_vote.modeType[i] )->name ) );
		break;
	case ID_VOTE_TIME:
		i = s_vote.time.curvalue;
		if ( i < 0 || i >= s_vote.time.numitems ) return;
		Vote_Call( va( "timelimit %d", s_vote.timeValue[i] ) );
		break;
	case ID_VOTE_LIMIT:
		i = s_vote.limit.curvalue;
		if ( !s_vote.limitWord || i < 0 || i >= s_vote.limit.numitems ) return;
		Vote_Call( va( "%s %d", s_vote.limitWord, s_vote.limitValue[i] ) );
		break;
	case ID_VOTE_WEATHER:
		i = s_vote.weather.curvalue;
		if ( i < 0 || i > 3 ) return;
		Vote_Call( va( "weather %s", voteWeatherWords[i] ) );
		break;
	case ID_VOTE_KICK:
		i = s_vote.kick.curvalue;
		if ( i < 0 || i >= s_vote.kick.numitems ) return;
		Vote_Call( va( "clientkick %d", s_vote.kickClient[i] ) );
		break;
	case ID_VOTE_RESTART:
		Vote_Call( "restart" );
		break;
	case ID_VOTE_NEXTMAP:
		Vote_Call( "nextmap" );
		break;
	case ID_VOTE_YES:
	case ID_VOTE_NO:
		trap_Cmd_ExecuteText( EXEC_APPEND, item->id == ID_VOTE_YES ? "vote yes\n" : "vote no\n" );
		UI_ForceMenuOff();
		break;
	case ID_VOTE_BACK:
		UI_PopMenu();
		break;
	}
}

static void Vote_InitList( menulist_s *list, int id, const char *name, int type ) {
	list->generic.type = type;
	list->generic.name = name;
	list->generic.id = id;
	list->generic.callback = Vote_Event;
	list->generic.flags = QMF_PULSEIFFOCUS;
	list->generic.x = 320;
	list->generic.y = 100 + id * 20;
}

static void Vote_InitButton( menutext_s *button, int id, const char *text ) {
	button->generic.type = MTYPE_PTEXT;
	button->generic.id = id;
	button->generic.callback = Vote_Event;
	button->generic.flags = QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
	button->generic.x = 320;
	button->generic.y = 100 + id * 20;
	button->string = (char *)text;
	button->color = color_red;
	button->style = UI_CENTER | UI_SMALLFONT;
}

static void Vote_MenuInit( void ) {
	char info[MAX_INFO_STRING];

	memset( &s_vote, 0, sizeof( s_vote ) );

	trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	s_vote.gametype = atoi( Info_ValueForKey( info, "g_gametype" ) );
	Q_strncpyz( s_vote.mapname, Info_ValueForKey( info, "mapname" ), sizeof( s_vote.mapname ) );
	trap_GetConfigString( CS_VOTE_OPTIONS, info, sizeof( info ) );
	s_vote.on = atoi( Info_ValueForKey( info, "on" ) ) ? qtrue : qfalse;
	Q_strncpyz( s_vote.allow, Info_ValueForKey( info, "allow" ), sizeof( s_vote.allow ) );
	Q_strncpyz( s_vote.maps, Info_ValueForKey( info, "maps" ), sizeof( s_vote.maps ) );

	s_vote.menu.wrapAround = qtrue;
	s_vote.menu.fullscreen = qtrue;

	/* the page puts the buttons in a row under the text, the lists below */
	Vote_InitButton( &s_vote.restart, ID_VOTE_RESTART, "Restart map" );
	Vote_InitButton( &s_vote.nextmap, ID_VOTE_NEXTMAP, "Next map" );
	Vote_InitButton( &s_vote.yes, ID_VOTE_YES, "Vote yes" );
	Vote_InitButton( &s_vote.no, ID_VOTE_NO, "Vote no" );
	Vote_InitButton( &s_vote.back, ID_VOTE_BACK, "Back" );

	Vote_InitList( &s_vote.mapMode, ID_VOTE_MAPMODE, "Mode for a new map", MTYPE_SPINCONTROL );
	Vote_InitList( &s_vote.map, ID_VOTE_MAP, "Change map", MTYPE_SCROLLLIST );
	Vote_InitList( &s_vote.mode, ID_VOTE_MODE, "Change mode on this map", MTYPE_SCROLLLIST );
	Vote_InitList( &s_vote.time, ID_VOTE_TIME, "Time limit", MTYPE_SCROLLLIST );
	Vote_InitList( &s_vote.limit, ID_VOTE_LIMIT, "Limit", MTYPE_SCROLLLIST );
	Vote_InitList( &s_vote.weather, ID_VOTE_WEATHER, "Weather", MTYPE_SCROLLLIST );
	s_vote.weather.itemnames = voteWeatherNames;
	s_vote.weather.numitems = 4;
	Vote_InitList( &s_vote.kick, ID_VOTE_KICK, "Kick player", MTYPE_SCROLLLIST );

	Vote_BuildMapModes();
	Vote_BuildMaps();
	Vote_BuildModes();
	Vote_BuildLimits();
	Vote_BuildPlayers();

	/* added once the lists have their choices: the spin control counts them */
	Menu_AddItem( &s_vote.menu, &s_vote.restart );
	Menu_AddItem( &s_vote.menu, &s_vote.nextmap );
	Menu_AddItem( &s_vote.menu, &s_vote.yes );
	Menu_AddItem( &s_vote.menu, &s_vote.no );
	Menu_AddItem( &s_vote.menu, &s_vote.back );
	Menu_AddItem( &s_vote.menu, &s_vote.mapMode );
	Menu_AddItem( &s_vote.menu, &s_vote.map );
	Menu_AddItem( &s_vote.menu, &s_vote.mode );
	Menu_AddItem( &s_vote.menu, &s_vote.time );
	Menu_AddItem( &s_vote.menu, &s_vote.limit );
	Menu_AddItem( &s_vote.menu, &s_vote.weather );
	Menu_AddItem( &s_vote.menu, &s_vote.kick );
	Vote_Refresh();
}

void UI_VoteMenu( void ) {
	Vote_MenuInit();
	UI_PushMenu( &s_vote.menu );
}

/* the page in the web config screens; refreshed while it is up */
menuframework_s *UI_WebVoteMenu( void ) {
	if ( uis.activemenu != &s_vote.menu ) return NULL;
	Vote_Refresh();
	return &s_vote.menu;
}

const char *UI_WebVoteDescription( void ) {
	return s_vote.description;
}

/* whether the server takes votes at all (the pause menu's Vote button) */
qboolean UI_VoteAvailable( void ) {
	char info[MAX_INFO_STRING];
	trap_GetConfigString( CS_VOTE_OPTIONS, info, sizeof( info ) );
	return atoi( Info_ValueForKey( info, "on" ) ) ? qtrue : qfalse;
}
