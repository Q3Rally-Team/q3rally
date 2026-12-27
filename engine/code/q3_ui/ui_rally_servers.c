/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2002-2021 Q3Rally Team (Per Thormann - q3rally@gmail.com)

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
=======================================================================

MULTIPLAYER MENU (SERVER BROWSER)

=======================================================================
*/


#include "ui_local.h"
#include "ui_rally_online.h"
#include "ui_rally_frontend.h"


#define MAX_GLOBALSERVERS               128
// #define MAX_PINGREQUESTS             16
#define MAX_ADDRESSLENGTH               64
// STONELANCE
//#define MAX_HOSTNAMELENGTH    22
//#define MAX_MAPNAMELENGTH             16
#define MAX_HOSTNAMELENGTH              42
#define MAX_MAPNAMELENGTH               MAX_QPATH
// END
#define MAX_LISTBOXITEMS                128
#define MAX_LOCALSERVERS                128
#define MAX_STATUSLENGTH                64
#define MAX_LEAGUELENGTH                28
// STONELANCE
//#define MAX_LISTBOXWIDTH              61
#define MAX_LISTBOXWIDTH                90

/*
#define ART_BACK0                               "menu/art/back_0"
#define ART_BACK1                               "menu/art/back_1"
#define ART_CREATE0                             "menu/art/create_0"
#define ART_CREATE1                             "menu/art/create_1"
#define ART_SPECIFY0                    "menu/art/specify_0"
#define ART_SPECIFY1                    "menu/art/specify_1"
#define ART_REFRESH0                    "menu/art/refresh_0"
#define ART_REFRESH1                    "menu/art/refresh_1"
#define ART_CONNECT0                    "menu/art/fight_0"
#define ART_CONNECT1                    "menu/art/fight_1"
#define ART_ARROWS0                             "menu/art/arrows_vert_0"
#define ART_ARROWS_UP                   "menu/art/arrows_vert_top"
#define ART_ARROWS_DOWN                 "menu/art/arrows_vert_bot"
*/
// END
#define ART_UNKNOWNMAP                  "menu/art/unknownmap"
#define ART_REMOVE0                             "menu/art/delete_0"
#define ART_REMOVE1                             "menu/art/delete_1"
#define ART_SAVE0                               "menu/art/save_0"
#define ART_SAVE1                               "menu/art/save_1"
#define GLOBALRANKINGS_LOGO             "menu/art/gr/grlogo"

#define ID_MASTER                       10
#define ID_GAMETYPE                     11
#define ID_SORTKEY                      12
#define ID_SHOW_FULL            13
#define ID_SHOW_EMPTY           14
#define ID_ONLY_HUMANS          15
#define ID_LIST                         16
// STONELANCE
//#define ID_SCROLL_UP          16
//#define ID_SCROLL_DOWN        17
// END
#define ID_BACK                         18
#define ID_REFRESH                      19
#define ID_SPECIFY                      20
#define ID_CREATE                       21
#define ID_CONNECT                      22
#define ID_REMOVE                       23
#define ID_SAVE                         24

#define GR_LOGO                         30
#define GR_LETTERS                      31

#define UIAS_LOCAL			0
#define UIAS_GLOBAL0			1
#define UIAS_GLOBAL1			2
#define UIAS_GLOBAL2			3
#define UIAS_GLOBAL3			4
#define UIAS_GLOBAL4			5
#define UIAS_GLOBAL5			6
#define UIAS_FAVORITES			7
#define UIAS_NUM_SOURCES		8

#define UI_MAX_MASTER_SERVERS	6

/* Modern server browser layout. The legacy menu data and event routing stay
 * intact, while the screen is rendered as a single frontend surface. */
#define SERVERS_FRAME_X             24
#define SERVERS_FRAME_Y             20
#define SERVERS_FRAME_WIDTH         592
#define SERVERS_FRAME_HEIGHT        440
#define SERVERS_FILTER_X            40
#define SERVERS_FILTER_Y            92
#define SERVERS_FILTER_WIDTH        400
#define SERVERS_FILTER_HEIGHT       64
#define SERVERS_TOGGLE_Y            120
#define SERVERS_LIST_X              40
#define SERVERS_LIST_Y              192
#define SERVERS_LIST_WIDTH          400
#define SERVERS_LIST_HEIGHT         220
#define SERVERS_ROW_X               48
#define SERVERS_ROW_Y               174
#define SERVERS_ROW_WIDTH           384
#define SERVERS_ROW_HEIGHT          UI_FRONTEND_BUTTON_HEIGHT
#define SERVERS_ROW_GAP             3
#define SERVERS_VISIBLE_ROWS        8
#define SERVERS_DETAIL_X            456
#define SERVERS_DETAIL_Y            84
#define SERVERS_DETAIL_WIDTH        144
#define SERVERS_DETAIL_HEIGHT       304
#define SERVERS_ACTION_Y            420
#define SERVERS_ACTION_WIDTH        64
#define SERVERS_ACTION_GAP          8
#define SERVERS_SECONDARY_X         ( UI_FRONTEND_BACK_X + UI_FRONTEND_ACTION_WIDTH + 16 )
#define SERVERS_ACTION_HEIGHT       UI_FRONTEND_BUTTON_HEIGHT

static vec4_t serversTextColor = UI_FRONTEND_COLOR_TEXT;
static vec4_t serversMutedColor = UI_FRONTEND_COLOR_MUTED;
static vec4_t serversAccentColor = UI_FRONTEND_COLOR_ACCENT;

#define SORT_HOST                       0
#define SORT_MAP                        1
#define SORT_CLIENTS            2
#define SORT_GAME                       3
#define SORT_PING                       4
#define SORT_NUM_SORTS                  5

#define GAMES_ALL                       0
// STONELANCE
/*
#define GAMES_FFA                       1
#define GAMES_TEAMPLAY          2
#define GAMES_TOURNEY           3
#define GAMES_CTF                       4
*/
#define GAMES_RACING                    1
#define GAMES_RACING_DM                 2
#define GAMES_DERBY                             3
#define GAMES_LCS                            4
#define GAMES_ELIMINATION               5
#define GAMES_DEATHMATCH                6
#define GAMES_TEAM_RACING               7
#define GAMES_TEAM_RACING_DM    8
#define GAMES_TEAMPLAY                  9
#define GAMES_CTF                               10
#define GAMES_DOMINATION                11
#define GAMES_KOTH                      12  // Q3Rally KOTH
#define GAMES_AUTOBALL                  13
#define GAMES_NUM_GAMES                 14
// END

static const char *master_items[] = {
	"Local",
	"Internet",
	"Master1",
	"Master2",
	"Master3",
	"Master4",
	"Master5",
	"Favorites",
	NULL
};

static const char *servertype_items[] = {
        "All",
// STONELANCE
/*
        "Free For All",
        "Team Deathmatch",
        "Tournament",
        "Capture the Flag",
*/
        "Racing",
        "Racing Deathmatch",
        "Demolition Derby",
        "Last Car Standing",
        "Elimination",
        "Deathmatch",
        "Team Racing",
        "Team Racing Deathmatch",
        "Team Deathmatch",
        "Capture the Flag",
        "Domination",
        "King of the Hill",
        "Autoball",
// END
        0
};

static const char *sortkey_items[] = {
        "Server Name",
        "Map Name",
        "Open Player Spots",
        "Game Type",
        "Ping Time",
        0
};

static const char *ArenaServers_GametypeShortName( int gametype ) {
        switch ( gametype ) {
        case GT_RACING:         return "Race";
        case GT_RACING_DM:      return "Race DM";
        case GT_SPRINT:         return "Sprint";
        case GT_SINGLE_PLAYER:  return "SP ";
        case GT_DERBY:          return "Derby";
        case GT_LCS:            return "LCS";
        case GT_HOTPOTATO:      return "Hot Potato";
        case GT_ELIMINATION:    return "ELIM";
        case GT_DEATHMATCH:     return "DM ";
        case GT_GHOST:          return "Ghost";
        case GT_TEAM:           return "Team DM";
        case GT_TEAM_RACING:    return "TRace";
        case GT_TEAM_RACING_DM: return "TRace DM";
        case GT_CTF:            return "CTF";
        case GT_CTF4:           return "CTF4";
        case GT_DOMINATION:     return "Domination";
        case GT_KOTH:           return "KOTH";
        case GT_AUTOBALL:       return "Autoball";
        default:                return "???";
        }
}

static char* netnames[] = {
        "??? ",
        "UDP ",
        "UDP6",
        NULL
};

// STONELANCE
//static char quake3worldMessage[] = "Visit www.quake3world.com - News, Community, Events, Files";
static char quake3worldMessage[] = "Visit www.q3rally.com - News, Forums, Files";
// END
static char globalRankingsMessage[] = "Visit www.globalrankings.com - you kick ass, we'll take names";

typedef struct {
        char    adrstr[MAX_ADDRESSLENGTH];
        int             start;
} pinglist_t;

typedef struct servernode_s {
        char    adrstr[MAX_ADDRESSLENGTH];
        char    hostname[MAX_HOSTNAMELENGTH];
        char    mapname[MAX_MAPNAMELENGTH];
        int             numclients;
        int             humanclients;
        int             maxclients;
        int             pingtime;
        int             gametype;
        char    gamename[12];
        int             nettype;
        int             minPing;
        int             maxPing;


} servernode_t;

typedef struct {
        char                    buff[MAX_LISTBOXWIDTH];
        servernode_t*   servernode;
} table_t;

typedef struct {
        menuframework_s         menu;

        menutext_s                      banner;

        menulist_s                      master;
        menulist_s                      gametype;
        menulist_s                      sortkey;
        menuradiobutton_s       showfull;
        menuradiobutton_s       showempty;
        menuradiobutton_s       onlyhumans;

        menulist_s              list;
        menutext_s              save;
        menubitmap_s            mappic;
        // STONELANCE
/*
        menubitmap_s            arrows;
        menubitmap_s            up;
        menubitmap_s            down;
*/
// END
        menutext_s                      status;
        menutext_s                      statusbar;

// STONELANCE
/*
        menubitmap_s            remove;
        menubitmap_s            back;
        menubitmap_s            refresh;
        menubitmap_s            specify;
        menubitmap_s            create;
        menubitmap_s            go;
*/
        menutext_s                      remove;
        menutext_s                      back;
        menutext_s                      refresh;
        menutext_s                      specify;
        menutext_s                      create;
        menutext_s                      go;
// END

        pinglist_t                      pinglist[MAX_PINGREQUESTS];
        table_t                         table[MAX_LISTBOXITEMS];
        char*                           items[MAX_LISTBOXITEMS];
        int                                     numqueriedservers;
        int                                     *numservers;
        servernode_t            *serverlist;    
        int                                     currentping;
        qboolean                        refreshservers;
        int                                     nextpingtime;
        int                                     maxservers;
        int                                     refreshtime;
        char                            favoriteaddresses[MAX_FAVORITESERVERS][MAX_ADDRESSLENGTH];
        int                                     numfavoriteaddresses;


        menubitmap_s    grlogo;
        menubitmap_s    grletters;
        menutext_s              league;
        menutext_s              practice;

} arenaservers_t;

static arenaservers_t   g_arenaservers;


static servernode_t             g_globalserverlist[UI_MAX_MASTER_SERVERS][MAX_GLOBALSERVERS];
static int                              g_numglobalservers[UI_MAX_MASTER_SERVERS];
static servernode_t             g_localserverlist[MAX_LOCALSERVERS];
static int                              g_numlocalservers;
static servernode_t             g_favoriteserverlist[MAX_FAVORITESERVERS];
static int                              g_numfavoriteservers;
static int                              g_servertype;
static int                              g_gametype;
static int                              g_sortkey;
static int                              g_onlyhumans;
static int                              g_emptyservers;
static int                              g_fullservers;

static void ArenaServers_Event( void *ptr, int event );
static void ArenaServers_DrawFilter( void *self );
static void ArenaServers_DoRefresh( void );

static void ArenaServers_FitText( char *out, int outSize, const char *text,
                                  int maxWidth ) {
        int len;

        if ( !out || outSize <= 0 ) {
                return;
        }

        Q_strncpyz( out, text ? text : "", outSize );
        if ( Frontend_TextWidth( out, UI_SMALLFONT ) <= maxWidth ) {
                return;
        }

        len = (int)strlen( out );
        while ( len > 3 && Frontend_TextWidth( out, UI_SMALLFONT ) > maxWidth ) {
                len--;
                out[len] = '\0';
        }

        if ( len >= 3 ) {
                out[len - 3] = '.';
                out[len - 2] = '.';
                out[len - 1] = '.';
        }
}

static void ArenaServers_DrawAction( void *self ) {
        menutext_s *button;
        qboolean focus;
        qboolean disabled;
        vec4_t disabledColor;

        button = (menutext_s *)self;
        focus = ( Menu_ItemAtCursor( button->generic.parent ) == button );
        disabled = ( button->generic.flags & QMF_GRAYED ) ? qtrue : qfalse;

        if ( disabled ) {
                Vector4Copy( serversMutedColor, disabledColor );
                disabledColor[3] = 0.35f;
                Frontend_DrawText( ( button->generic.left + button->generic.right ) / 2,
                        button->generic.top + 4, button->string,
                        UI_CENTER | UI_SMALLFONT, disabledColor );
                return;
        }

        Frontend_DrawButton( button->generic.left, button->generic.top,
                button->generic.right - button->generic.left,
                button->generic.bottom - button->generic.top,
                button->string, 1.0f, focus, UI_FRONTEND_TEXT_CENTER );
}

static void ArenaServers_InitAction( menutext_s *item, int id,
                                     const char *label, int x ) {
        item->generic.type = MTYPE_PTEXT;
        item->generic.flags = QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS |
                QMF_NODEFAULTINIT;
        item->generic.id = id;
        item->generic.callback = ArenaServers_Event;
        item->generic.x = x + SERVERS_ACTION_WIDTH / 2;
        item->generic.y = SERVERS_ACTION_Y + SERVERS_ACTION_HEIGHT / 2;
        item->generic.left = x;
        item->generic.top = SERVERS_ACTION_Y;
        item->generic.right = x + SERVERS_ACTION_WIDTH;
        item->generic.bottom = SERVERS_ACTION_Y + SERVERS_ACTION_HEIGHT;
        item->generic.ownerdraw = ArenaServers_DrawAction;
        item->string = (char *)label;
        item->color = serversTextColor;
        item->style = UI_CENTER | UI_SMALLFONT;
}

static void ArenaServers_InitFilter( menucommon_s *item, int id,
                                     int x, int y, int width ) {
        item->flags |= QMF_NODEFAULTINIT;
        item->id = id;
        item->x = x + width / 2;
        item->y = y + 11;
        item->left = x;
        item->top = y;
        item->right = x + width;
        item->bottom = y + 22;
        item->ownerdraw = ArenaServers_DrawFilter;
}

static void ArenaServers_DrawFilter( void *self ) {
        menucommon_s *item;
        qboolean focus;
        char label[96];
        const char *value;

        item = (menucommon_s *)self;
        focus = ( Menu_ItemAtCursor( item->parent ) == item );
        value = "";

        switch ( item->id ) {
        case ID_MASTER:
                value = master_items[g_arenaservers.master.curvalue];
                Com_sprintf( label, sizeof( label ), "Source  %s", value );
                break;
        case ID_GAMETYPE:
                value = servertype_items[g_arenaservers.gametype.curvalue];
                Com_sprintf( label, sizeof( label ), "Mode  %s", value );
                break;
        case ID_SORTKEY:
                value = sortkey_items[g_arenaservers.sortkey.curvalue];
                Com_sprintf( label, sizeof( label ), "Sort  %s", value );
                break;
        case ID_SHOW_FULL:
                Com_sprintf( label, sizeof( label ), "Full  %s",
                        g_fullservers ? "On" : "Off" );
                break;
        case ID_SHOW_EMPTY:
                Com_sprintf( label, sizeof( label ), "Empty  %s",
                        g_emptyservers ? "On" : "Off" );
                break;
        case ID_ONLY_HUMANS:
                Com_sprintf( label, sizeof( label ), "Humans  %s",
                        g_onlyhumans ? "On" : "Off" );
                break;
        default:
                Q_strncpyz( label, "Filter", sizeof( label ) );
                break;
        }

        ArenaServers_FitText( label, sizeof( label ), label,
                item->right - item->left - 12 );
        Frontend_DrawButton( item->left, item->top,
                item->right - item->left, item->bottom - item->top,
                label, 1.0f, focus, UI_FRONTEND_TEXT_LEFT );
}

static void ArenaServers_DrawList( void *self ) {
        menulist_s *list;
        int i;

        list = (menulist_s *)self;
        if ( !g_arenaservers.list.numitems ) {
                Frontend_DrawText( SERVERS_ROW_X, SERVERS_ROW_Y + 12,
                        "No servers found", UI_LEFT | UI_SMALLFONT,
                        serversMutedColor );
                return;
        }

        for ( i = 0; i < SERVERS_VISIBLE_ROWS; i++ ) {
                int index;
                int y;
                servernode_t *server;
                char hostname[64];
                char mapname[32];
                char players[24];
                char ping[16];

                index = list->top + i;
                if ( index < 0 || index >= list->numitems ) {
                        break;
                }

                server = g_arenaservers.table[index].servernode;
                if ( !server ) {
                        continue;
                }

                y = SERVERS_ROW_Y + i * ( SERVERS_ROW_HEIGHT + SERVERS_ROW_GAP );
                ArenaServers_FitText( hostname, sizeof( hostname ),
                        server->hostname, 150 );
                ArenaServers_FitText( mapname, sizeof( mapname ),
                        server->mapname, 88 );
                Com_sprintf( players, sizeof( players ), "%d/%d",
                        server->numclients, server->maxclients );
                Com_sprintf( ping, sizeof( ping ), "%d", server->pingtime );

                Frontend_DrawNavButton( SERVERS_ROW_X, y, SERVERS_ROW_WIDTH,
                        SERVERS_ROW_HEIGHT, hostname, 1.0f,
                        index == list->curvalue, UI_FRONTEND_TEXT_LEFT );
                Frontend_DrawText( SERVERS_ROW_X + 176, y + 4, mapname,
                        UI_LEFT | UI_SMALLFONT, serversMutedColor );
                Frontend_DrawText( SERVERS_ROW_X + 292, y + 4, players,
                        UI_LEFT | UI_SMALLFONT, serversTextColor );
                Frontend_DrawText( SERVERS_ROW_X + SERVERS_ROW_WIDTH - 8,
                        y + 4, ping, UI_RIGHT | UI_SMALLFONT,
                        serversMutedColor );
        }
}

static void ArenaServers_DrawDetails( void ) {
        servernode_t *server;
        char value[96];

        if ( !g_arenaservers.list.numitems ||
             g_arenaservers.list.curvalue < 0 ||
             g_arenaservers.list.curvalue >= g_arenaservers.list.numitems ) {
                Frontend_DrawText( SERVERS_DETAIL_X + 16, SERVERS_DETAIL_Y + 54,
                        "Select a server", UI_LEFT | UI_SMALLFONT,
                        serversMutedColor );
                return;
        }

        server = g_arenaservers.table[g_arenaservers.list.curvalue].servernode;
        if ( !server ) {
                return;
        }

        if ( g_arenaservers.mappic.generic.name ) {
                qhandle_t shader;
                shader = trap_R_RegisterShaderNoMip( g_arenaservers.mappic.generic.name );
                if ( shader ) {
                        UI_DrawHandlePic( SERVERS_DETAIL_X + 8,
                                SERVERS_DETAIL_Y + 42, 128, 72, shader );
                }
        }

        ArenaServers_FitText( value, sizeof( value ), server->hostname,
                SERVERS_DETAIL_WIDTH - 24 );
        Frontend_DrawText( SERVERS_DETAIL_X + 12, SERVERS_DETAIL_Y + 132,
                value, UI_LEFT | UI_SMALLFONT, serversTextColor );
        ArenaServers_FitText( value, sizeof( value ), server->mapname,
                SERVERS_DETAIL_WIDTH - 24 );
        Frontend_DrawText( SERVERS_DETAIL_X + 12, SERVERS_DETAIL_Y + 158,
                value, UI_LEFT | UI_SMALLFONT, serversMutedColor );
        Com_sprintf( value, sizeof( value ), "Players  %d/%d",
                server->numclients, server->maxclients );
        Frontend_DrawText( SERVERS_DETAIL_X + 12, SERVERS_DETAIL_Y + 190,
                value, UI_LEFT | UI_SMALLFONT, serversMutedColor );
        Com_sprintf( value, sizeof( value ), "Ping  %d ms", server->pingtime );
        Frontend_DrawText( SERVERS_DETAIL_X + 12, SERVERS_DETAIL_Y + 212,
                value, UI_LEFT | UI_SMALLFONT, serversMutedColor );
        ArenaServers_FitText( value, sizeof( value ), server->adrstr,
                SERVERS_DETAIL_WIDTH - 24 );
        Frontend_DrawText( SERVERS_DETAIL_X + 12, SERVERS_DETAIL_Y + 244,
                value, UI_LEFT | UI_SMALLFONT, serversMutedColor );
}

static void ArenaServers_Draw( void ) {
        vec4_t scrimColor = UI_FRONTEND_COLOR_SCRIM;
        char countText[64];

        if ( g_arenaservers.refreshservers ) {
                ArenaServers_DoRefresh();
        }

        Frontend_DrawBackground( scrimColor );
        Frontend_DrawPanel( SERVERS_FRAME_X, SERVERS_FRAME_Y,
                SERVERS_FRAME_WIDTH, SERVERS_FRAME_HEIGHT, 1.0f,
                UI_FRONTEND_STYLE_FRAME );
        Frontend_DrawText( SERVERS_FRAME_X + 24, SERVERS_FRAME_Y + 24,
                "Online", UI_LEFT | UI_BIGFONT, serversTextColor );
        Frontend_DrawText( SERVERS_FRAME_X + 24, SERVERS_FRAME_Y + 48,
                "Find a server or host a new race", UI_LEFT | UI_SMALLFONT,
                serversMutedColor );
        Frontend_DrawStatusChip( SERVERS_FRAME_X + SERVERS_FRAME_WIDTH - 104,
                SERVERS_FRAME_Y + 26, "Browser", serversAccentColor, 1.0f );

        Frontend_DrawCard( SERVERS_FILTER_X, SERVERS_FILTER_Y,
                SERVERS_FILTER_WIDTH, SERVERS_FILTER_HEIGHT, 1.0f, qfalse );
        Frontend_DrawCard( SERVERS_LIST_X, SERVERS_LIST_Y - 34,
                SERVERS_LIST_WIDTH, SERVERS_LIST_HEIGHT + 22, 1.0f, qfalse );
        Frontend_DrawCard( SERVERS_DETAIL_X, SERVERS_DETAIL_Y,
                SERVERS_DETAIL_WIDTH, SERVERS_DETAIL_HEIGHT, 1.0f, qfalse );
        Frontend_DrawText( SERVERS_LIST_X + 8, SERVERS_ROW_Y - 14,
                "Available servers", UI_LEFT | UI_SMALLFONT,
                serversMutedColor );
        Frontend_DrawText( SERVERS_DETAIL_X + 12, SERVERS_DETAIL_Y + 18,
                "Server details", UI_LEFT | UI_SMALLFONT,
                serversMutedColor );
        Frontend_DrawText( SERVERS_ROW_X + 176, SERVERS_ROW_Y - 14,
                "Map", UI_LEFT | UI_SMALLFONT, serversMutedColor );
        Frontend_DrawText( SERVERS_ROW_X + 292, SERVERS_ROW_Y - 14,
                "Players", UI_LEFT | UI_SMALLFONT, serversMutedColor );
        Frontend_DrawText( SERVERS_ROW_X + SERVERS_ROW_WIDTH - 8,
                SERVERS_ROW_Y - 14, "Ping", UI_RIGHT | UI_SMALLFONT,
                serversMutedColor );

        Menu_Draw( &g_arenaservers.menu );
        ArenaServers_DrawDetails();

        if ( g_arenaservers.refreshservers ) {
                Q_strncpyz( countText, g_arenaservers.status.string,
                        sizeof( countText ) );
        } else if ( g_arenaservers.list.numitems > 0 ) {
                Com_sprintf( countText, sizeof( countText ), "%d servers found",
                        g_arenaservers.list.numitems );
        } else {
                Q_strncpyz( countText, g_arenaservers.status.string,
                        sizeof( countText ) );
        }
        Frontend_DrawText( SERVERS_FRAME_X + 24, SERVERS_FRAME_Y + 384,
                countText, UI_LEFT | UI_SMALLFONT, serversMutedColor );
        Frontend_DrawText( SERVERS_FRAME_X + SERVERS_FRAME_WIDTH - 24,
                SERVERS_FRAME_Y + 384,
                "Enter connect   Esc back", UI_RIGHT | UI_SMALLFONT,
                serversMutedColor );
}

/*
=================
ArenaServers_AddToFavorites
=================
*/
static void ArenaServers_AddToFavorites(void)
{
   servernode_t* servernodeptr;
   int i;

   // check favourite server list isn't full
   if (g_numfavoriteservers == MAX_FAVORITESERVERS)
      return;

   // check we have a server list available
   if (!g_arenaservers.list.numitems)
      return;

   // check the server isn't on the favourites list already
   servernodeptr=g_arenaservers.table[g_arenaservers.list.curvalue].servernode;
   for (i=0; i < g_numfavoriteservers; i++)
   if (!Q_stricmp(g_arenaservers.favoriteaddresses[i],servernodeptr->adrstr))
      return;

   // we already have a responsive server, no further sanity checks required
   strcpy(g_arenaservers.favoriteaddresses[g_numfavoriteservers],
      servernodeptr->adrstr);

   // copy over server details
   memcpy( &g_favoriteserverlist[g_numfavoriteservers],
      servernodeptr,sizeof(servernode_t));

   g_numfavoriteservers++;
   g_arenaservers.numfavoriteaddresses = g_numfavoriteservers;
}

/*
=================
ArenaServers_MaxPing
=================
*/
static int ArenaServers_MaxPing( void ) {
        int             maxPing;

        maxPing = (int)trap_Cvar_VariableValue( "cl_maxPing" );
        if( maxPing < 100 ) {
                maxPing = 100;
        }
        return maxPing;
}


/*
=================
ArenaServers_Compare
=================
*/
static int QDECL ArenaServers_Compare( const void *arg1, const void *arg2 ) {
        float                   f1;
        float                   f2;
        servernode_t*   t1;
        servernode_t*   t2;

        t1 = (servernode_t *)arg1;
        t2 = (servernode_t *)arg2;

        switch( g_sortkey ) {
        case SORT_HOST:
                return Q_stricmp( t1->hostname, t2->hostname );

        case SORT_MAP:
                return Q_stricmp( t1->mapname, t2->mapname );

        case SORT_CLIENTS:
                f1 = t1->maxclients - t1->numclients;
                if( f1 < 0 ) {
                        f1 = 0;
                }

                f2 = t2->maxclients - t2->numclients;
                if( f2 < 0 ) {
                        f2 = 0;
                }

                if( f1 < f2 ) {
                        return 1;
                }
                if( f1 == f2 ) {
                        return 0;
                }
                return -1;

        case SORT_GAME:
                if( t1->gametype < t2->gametype ) {
                        return -1;
                }
                if( t1->gametype == t2->gametype ) {
                        return 0;
                }
                return 1;

        case SORT_PING:
                if( t1->pingtime < t2->pingtime ) {
                        return -1;
                }
                if( t1->pingtime > t2->pingtime ) {
                        return 1;
                }
                return Q_stricmp( t1->hostname, t2->hostname );
        }

        return 0;
}

/*
=================
ArenaServers_SourceForLAN

Convert ui's g_servertype to AS_* used by trap calls.
=================
*/
int ArenaServers_SourceForLAN(void) {
	switch( g_servertype ) {
	default:
	case UIAS_LOCAL:
		return AS_LOCAL;
	case UIAS_GLOBAL0:
	case UIAS_GLOBAL1:
	case UIAS_GLOBAL2:
	case UIAS_GLOBAL3:
	case UIAS_GLOBAL4:
	case UIAS_GLOBAL5:
		return AS_GLOBAL;
	case UIAS_FAVORITES:
		return AS_FAVORITES;
	}
}

/*
=================
ArenaServers_GametypeForGames
=================
*/
int ArenaServers_GametypeForGames(int games) {
        int gametype;

        switch( games ) {
        default:
        case GAMES_ALL:
                gametype = -1;
                break;
// STONELANCE
/*
        case GAMES_FFA:
                gametype = GT_FFA;
                break;
*/
        case GAMES_RACING:
                gametype = -2;
                break;

        case GAMES_RACING_DM:
                gametype = GT_RACING_DM;
                break;

        case GAMES_DERBY:
                gametype = GT_DERBY;
                break;

        case GAMES_LCS:
                gametype = GT_LCS;
                break;
        case GAMES_ELIMINATION:
                gametype = GT_ELIMINATION;
                break;

        case GAMES_TEAM_RACING:
                gametype = GT_TEAM_RACING;
                break;

        case GAMES_TEAM_RACING_DM:
                gametype = GT_TEAM_RACING_DM;
                break;

        case GAMES_DEATHMATCH:
                gametype = GT_DEATHMATCH;
                break;
// END
        case GAMES_TEAMPLAY:
                gametype = GT_TEAM;
                break;
// STONELANCE - removed gametype
/*
        case GAMES_TOURNEY:
                gametype = GT_TOURNAMENT;
                break;
*/
// END
        case GAMES_CTF:
                gametype = GT_CTF;
                break;
                
        case GAMES_DOMINATION:
                gametype = GT_DOMINATION;
                break;
        // Q3Rally Code Start - KOTH
        case GAMES_KOTH:
                gametype = GT_KOTH;
                break;
        case GAMES_AUTOBALL:
                gametype = GT_AUTOBALL;
                break;
        // Q3Rally Code END - KOTH
	}

	return gametype;
}

/*
=================
ArenaServers_Go
=================
*/
static void ArenaServers_Go( void ) {
        servernode_t*   servernode;

        servernode = g_arenaservers.table[g_arenaservers.list.curvalue].servernode;
        if( servernode ) {
                trap_Cmd_ExecuteText( EXEC_APPEND, va( "connect %s\n", servernode->adrstr ) );
        }
}


/*
=================
ArenaServers_UpdatePicture
=================
*/
static void ArenaServers_UpdatePicture( void ) {
        static char             picname[64];
        servernode_t*   servernodeptr;

        if( !g_arenaservers.list.numitems ) {
                g_arenaservers.mappic.generic.name = NULL;
        }
        else {
                servernodeptr = g_arenaservers.table[g_arenaservers.list.curvalue].servernode;
                Com_sprintf( picname, sizeof(picname), "levelshots/%s", servernodeptr->mapname );
                g_arenaservers.mappic.generic.name = picname;
       
        }


        // force shader update during draw
        g_arenaservers.mappic.shader = 0;
}


/*
=================
ArenaServers_UpdateMenu
=================
*/
static void ArenaServers_UpdateMenu( void ) {
        int                             i;
        int                             j;
        int                             count;
        char*                   buff;
        servernode_t*   servernodeptr;
        table_t*                tableptr;
        char                    *pingColor;
        int                     gametype;

        if( g_arenaservers.numqueriedservers > 0 ) {
                // servers found
                if( g_arenaservers.refreshservers && ( g_arenaservers.currentping <= g_arenaservers.numqueriedservers ) ) {
                        // show progress
                        Com_sprintf( g_arenaservers.status.string, MAX_STATUSLENGTH, "%d of %d Arena Servers.", g_arenaservers.currentping, g_arenaservers.numqueriedservers);
                        g_arenaservers.statusbar.string  = "Press SPACE to stop";
                        qsort( g_arenaservers.serverlist, *g_arenaservers.numservers, sizeof( servernode_t ), ArenaServers_Compare);
                }
                else {
                        // all servers pinged - enable controls
                        g_arenaservers.save.generic.flags &= ~QMF_GRAYED;
                        g_arenaservers.master.generic.flags             &= ~QMF_GRAYED;
                        g_arenaservers.gametype.generic.flags   &= ~QMF_GRAYED;
                        g_arenaservers.sortkey.generic.flags    &= ~QMF_GRAYED;
                        g_arenaservers.showempty.generic.flags  &= ~QMF_GRAYED;
                        g_arenaservers.onlyhumans.generic.flags &= ~QMF_GRAYED;
                        g_arenaservers.showfull.generic.flags   &= ~QMF_GRAYED;
// STONELANCE
//                      g_arenaservers.list.generic.flags               &= ~QMF_GRAYED;
                        g_arenaservers.list.generic.flags               &= ~QMF_SCROLL_ONLY;
// END
                        g_arenaservers.refresh.generic.flags    &= ~QMF_GRAYED;
                        g_arenaservers.go.generic.flags                 &= ~QMF_GRAYED;

                        // update status bar
                        if( g_servertype >= UIAS_GLOBAL0 && g_servertype <= UIAS_GLOBAL5 ) {
                                g_arenaservers.statusbar.string = quake3worldMessage;
                        }
                        else {
                                g_arenaservers.statusbar.string = "";
                        }
                        if (!(g_arenaservers.grlogo.generic.flags & QMF_HIDDEN)) {
                                g_arenaservers.statusbar.string = globalRankingsMessage;
                        }

                }
        }
        else {
                // no servers found
                if( g_arenaservers.refreshservers ) {
                        strcpy( g_arenaservers.status.string,"Scanning For Servers." );
                        g_arenaservers.statusbar.string = "Press SPACE to stop";

                        // disable controls during refresh
                        g_arenaservers.save.generic.flags |= QMF_GRAYED;
                        g_arenaservers.master.generic.flags             |= QMF_GRAYED;
                        g_arenaservers.gametype.generic.flags   |= QMF_GRAYED;
                        g_arenaservers.sortkey.generic.flags    |= QMF_GRAYED;
                        g_arenaservers.showempty.generic.flags  |= QMF_GRAYED;
                        g_arenaservers.onlyhumans.generic.flags |= QMF_GRAYED;
                        g_arenaservers.showfull.generic.flags   |= QMF_GRAYED;
// STONELANCE
//                      g_arenaservers.list.generic.flags               |= QMF_GRAYED;
                        g_arenaservers.list.generic.flags               |= QMF_SCROLL_ONLY;
// END
                        g_arenaservers.refresh.generic.flags    |= QMF_GRAYED;
                        g_arenaservers.go.generic.flags                 |= QMF_GRAYED;
                }
                else {
                        if( g_arenaservers.numqueriedservers < 0 ) {
                                strcpy(g_arenaservers.status.string,"No Response From Master Server." );
                        }
                        else {
                                strcpy(g_arenaservers.status.string,"No Servers Found." );
                        }

                        // update status bar
                        if( g_servertype >= UIAS_GLOBAL0 && g_servertype <= UIAS_GLOBAL5 ) {
                                g_arenaservers.statusbar.string = quake3worldMessage;
                        }
                        else {
                                g_arenaservers.statusbar.string = "";
                        }

                        // end of refresh - set control state
                        g_arenaservers.save.generic.flags |= QMF_GRAYED;
                        g_arenaservers.master.generic.flags             &= ~QMF_GRAYED;
                        g_arenaservers.gametype.generic.flags   &= ~QMF_GRAYED;
                        g_arenaservers.sortkey.generic.flags    &= ~QMF_GRAYED;
                        g_arenaservers.showempty.generic.flags  &= ~QMF_GRAYED;
                        g_arenaservers.onlyhumans.generic.flags &= ~QMF_GRAYED;
                        g_arenaservers.showfull.generic.flags   &= ~QMF_GRAYED;
// STONELANCE
//                      g_arenaservers.list.generic.flags               |= QMF_GRAYED;
                        g_arenaservers.list.generic.flags               |= QMF_SCROLL_ONLY;
// END
                        g_arenaservers.refresh.generic.flags    &= ~QMF_GRAYED;
                        g_arenaservers.go.generic.flags                 |= QMF_GRAYED;
                }

                // zero out list box
                g_arenaservers.list.numitems = 0;
                g_arenaservers.list.curvalue = 0;
// STONELANCE
//              g_arenaservers.list.top      = 0;
// END

                // update picture
                ArenaServers_UpdatePicture();
                return;
        }

        // build list box strings - apply culling filters
        servernodeptr = g_arenaservers.serverlist;
        count         = *g_arenaservers.numservers;
        for( i = 0, j = 0; i < count; i++, servernodeptr++ ) {
                tableptr = &g_arenaservers.table[j];
                tableptr->servernode = servernodeptr;
                buff = tableptr->buff;

                // can only cull valid results
                if( !g_emptyservers && !servernodeptr->numclients ) {
                        continue;
                }

                //If "Show only humans" and "Hide empty server" are enabled hide servers that only have bots
                if( !g_emptyservers && g_onlyhumans && !servernodeptr->humanclients ) {
                        continue;
                }

                if( !g_fullservers && ( servernodeptr->numclients == servernodeptr->maxclients ) ) {
                        continue;
                }

                gametype = ArenaServers_GametypeForGames(g_gametype);
                if ( gametype == -2 ) {
                        if ( servernodeptr->gametype != GT_RACING && servernodeptr->gametype != GT_SPRINT &&
                             servernodeptr->gametype != GT_GHOST ) {
                                continue;
                        }
                }
                else if( gametype != -1 && servernodeptr->gametype != gametype ) {
                        continue;
                }

                if( servernodeptr->pingtime < servernodeptr->minPing ) {
                        pingColor = S_COLOR_BLUE;
                }
                else if( servernodeptr->maxPing && servernodeptr->pingtime > servernodeptr->maxPing ) {
                        pingColor = S_COLOR_BLUE;
                }
                else if( servernodeptr->pingtime < 200 ) {
                        pingColor = S_COLOR_GREEN;
                }
                else if( servernodeptr->pingtime < 400 ) {
                        pingColor = S_COLOR_YELLOW;
                }
                else {
                        pingColor = S_COLOR_RED;
                }

// STONELANCE
/*
                Com_sprintf( buff, MAX_LISTBOXWIDTH, "%-20.20s %-12.12s %2d/%2d %-8.8s %4s%s%3d",
                        servernodeptr->hostname, servernodeptr->mapname, servernodeptr->numclients,
                        servernodeptr->maxclients, servernodeptr->gamename,
                        netnames[servernodeptr->nettype], pingColor, servernodeptr->pingtime );
*/
                Com_sprintf( buff, MAX_LISTBOXWIDTH, "%-42.42s  %-12.12s  %2d/%2d  %-10.10s  %4s %s%5d",
                        servernodeptr->hostname, servernodeptr->mapname, servernodeptr->numclients,
                        servernodeptr->maxclients, servernodeptr->gamename,
                        netnames[servernodeptr->nettype], pingColor, servernodeptr->pingtime );
// END

                j++;
        }

//      Com_sprintf( g_arenaservers.status.string, MAX_STATUSLENGTH, "%d of %d Arena Servers.", j, *g_arenaservers.numservers );

        g_arenaservers.list.numitems = j;
        g_arenaservers.list.curvalue = 0;
// STONELANCE
//      g_arenaservers.list.top      = 0;
// END

        // update picture
        ArenaServers_UpdatePicture();
}


/*
=================
ArenaServers_RemoveNow
=================
*/
static void ArenaServers_RemoveNow( void )
{
        int                             i;
        servernode_t*   servernodeptr;
        table_t*                tableptr;

        if (!g_arenaservers.list.numitems)
                return;

        // remove selected item from display list
        // items are in scattered order due to sort and cull
        // perform delete on list box contents, resync all lists

        tableptr      = &g_arenaservers.table[g_arenaservers.list.curvalue];
        servernodeptr = tableptr->servernode;

        // find address in master list
        for (i=0; i<g_arenaservers.numfavoriteaddresses; i++)
                if (!Q_stricmp(g_arenaservers.favoriteaddresses[i],servernodeptr->adrstr))
                                break;

        // delete address from master list
        if (i <= g_arenaservers.numfavoriteaddresses-1)
        {
                if (i < g_arenaservers.numfavoriteaddresses-1)
                {
                        // shift items up
                        memcpy( &g_arenaservers.favoriteaddresses[i], &g_arenaservers.favoriteaddresses[i+1], (g_arenaservers.numfavoriteaddresses - i - 1)*MAX_ADDRESSLENGTH);
                }
                g_arenaservers.numfavoriteaddresses--;
        }      

        // find address in server list
        for (i=0; i<g_numfavoriteservers; i++)
                if (&g_favoriteserverlist[i] == servernodeptr)
                                break;

        // delete address from server list
        if (i <= g_numfavoriteservers-1)
        {
                if (i < g_numfavoriteservers-1)
                {
                        // shift items up
                        memcpy( &g_favoriteserverlist[i], &g_favoriteserverlist[i+1], (g_numfavoriteservers - i - 1)*sizeof(servernode_t));
                }
                g_numfavoriteservers--;
        }      

        g_arenaservers.numqueriedservers = g_arenaservers.numfavoriteaddresses;
        g_arenaservers.currentping       = g_arenaservers.numfavoriteaddresses;
}

static void ArenaServers_RemoveConfirmAction( qboolean result ) {
        if ( !result ) {
                return;
        }

        ArenaServers_RemoveNow();
        ArenaServers_UpdateMenu();
}

static void ArenaServers_RequestRemove( void ) {
        if ( !g_arenaservers.list.numitems ) {
                return;
        }

        if ( g_servertype == UIAS_FAVORITES ) {
                UI_ConfirmMenu( "REMOVE SERVER?", NULL,
                                ArenaServers_RemoveConfirmAction );
                return;
        }

        ArenaServers_RemoveNow();
        ArenaServers_UpdateMenu();
}


/*
=================
ArenaServers_Insert
=================
*/
static void ArenaServers_Insert( char* adrstr, char* info, int pingtime )
{
        servernode_t*   servernodeptr;
        char*                   s;
        int                             i;


        if ((pingtime >= ArenaServers_MaxPing()) && (g_servertype != UIAS_FAVORITES))
        {
                // slow global or local servers do not get entered
                return;
        }
        //remove
        //trap_Cmd_ExecuteText( EXEC_NOW, va( "echo infostring: %s\n", info )  );

        if (*g_arenaservers.numservers >= g_arenaservers.maxservers) {
                // list full;
                servernodeptr = g_arenaservers.serverlist+(*g_arenaservers.numservers)-1;
        } else {
                // next slot
                servernodeptr = g_arenaservers.serverlist+(*g_arenaservers.numservers);
                (*g_arenaservers.numservers)++;
        }

        Q_strncpyz( servernodeptr->adrstr, adrstr, MAX_ADDRESSLENGTH );

        Q_strncpyz( servernodeptr->hostname, Info_ValueForKey( info, "hostname"), MAX_HOSTNAMELENGTH );
        Q_CleanStr( servernodeptr->hostname );
        Q_strupr( servernodeptr->hostname );

        Q_strncpyz( servernodeptr->mapname, Info_ValueForKey( info, "mapname"), MAX_MAPNAMELENGTH );
        Q_CleanStr( servernodeptr->mapname );
        // ZTM: Fix using linux without pk3s
        //Q_strupr( servernodeptr->mapname );

        servernodeptr->numclients = atoi( Info_ValueForKey( info, "clients") );
        servernodeptr->humanclients = atoi( Info_ValueForKey( info, "g_humanplayers") );
        servernodeptr->maxclients = atoi( Info_ValueForKey( info, "sv_maxclients") );
        servernodeptr->pingtime   = pingtime;
        servernodeptr->minPing    = atoi( Info_ValueForKey( info, "minPing") );
        servernodeptr->maxPing    = atoi( Info_ValueForKey( info, "maxPing") );

        /*
        s = Info_ValueForKey( info, "nettype" );
        for (i=0; ;i++)
        {
                if (!netnames[i])
                {
                        servernodeptr->nettype = 0;
                        break;
                }
                else if (!Q_stricmp( netnames[i], s ))
                {
                        servernodeptr->nettype = i;
                        break;
                }
        }
        */
        servernodeptr->nettype = atoi(Info_ValueForKey(info, "nettype"));
        if (servernodeptr->nettype < 0 || servernodeptr->nettype >= ARRAY_LEN(netnames) - 1) {
                servernodeptr->nettype = 0;
        }

        s = Info_ValueForKey( info, "game");
        i = atoi( Info_ValueForKey( info, "gametype") );
        if( i < 0 ) {
                i = 0;
        }
// STONELANCE
        else if( i >= GT_MAX_GAME_TYPE ) {
                i = GT_MAX_GAME_TYPE;
        }
/*
        else if( i > 11 ) {
                i = 12;
        }
*/
// END
        if ( *s ) {
                servernodeptr->gametype = -1;
                Q_strncpyz( servernodeptr->gamename, s, sizeof(servernodeptr->gamename) );
        }
        else {
                servernodeptr->gametype = i;
                Q_strncpyz( servernodeptr->gamename, ArenaServers_GametypeShortName( i ), sizeof(servernodeptr->gamename) );
        }
}



/*
=================
ArenaServers_InsertFavorites

Insert nonresponsive address book entries into display lists.
=================
*/
void ArenaServers_InsertFavorites( void )
{
        int             i;
        int             j;
        char    info[MAX_INFO_STRING];

        // resync existing results with new or deleted cvars
        info[0] = '\0';
        Info_SetValueForKey( info, "hostname", "No Response" );
        for (i=0; i<g_arenaservers.numfavoriteaddresses; i++)
        {
                // find favorite address in refresh list
                for (j=0; j<g_numfavoriteservers; j++)
                        if (!Q_stricmp(g_arenaservers.favoriteaddresses[i],g_favoriteserverlist[j].adrstr))
                                break;

                if ( j >= g_numfavoriteservers)
                {
                        // not in list, add it
                        ArenaServers_Insert( g_arenaservers.favoriteaddresses[i], info, ArenaServers_MaxPing() );
                }
        }
}


/*
=================
ArenaServers_LoadFavorites

Load cvar address book entries into local lists.
=================
*/
void ArenaServers_LoadFavorites( void )
{
        int                             i;
        int                             j;
        int                             numtempitems;
        char                    adrstr[MAX_ADDRESSLENGTH];
        servernode_t    templist[MAX_FAVORITESERVERS];
        qboolean                found;

        found        = qfalse;

        // copy the old
        memcpy( templist, g_favoriteserverlist, sizeof(servernode_t)*MAX_FAVORITESERVERS );
        numtempitems = g_numfavoriteservers;

        // clear the current for sync
        memset( g_favoriteserverlist, 0, sizeof(servernode_t)*MAX_FAVORITESERVERS );
        g_numfavoriteservers = 0;

        // resync existing results with new or deleted cvars
        for (i=0; i<MAX_FAVORITESERVERS; i++)
        {
                trap_Cvar_VariableStringBuffer( va("server%d",i+1), adrstr, MAX_ADDRESSLENGTH );
                if (!adrstr[0])
                        continue;

                // quick sanity check to avoid slow domain name resolving
                // first character must be numeric
                if (adrstr[0] < '0' || adrstr[0] > '9')
                        continue;

                // favorite server addresses must be maintained outside refresh list
                // this mimics local and global netadr's stored in client
                // these can be fetched to fill ping list
                strcpy( g_arenaservers.favoriteaddresses[g_numfavoriteservers], adrstr );

                // find this server in the old list
                for (j=0; j<numtempitems; j++)
                        if (!Q_stricmp( templist[j].adrstr, adrstr ))
                                break;

                if (j < numtempitems)
                {
                        // found server - add exisiting results
                        memcpy( &g_favoriteserverlist[g_numfavoriteservers], &templist[j], sizeof(servernode_t) );
                        found = qtrue;
                }
                else
                {
                        // add new server
                        Q_strncpyz( g_favoriteserverlist[g_numfavoriteservers].adrstr, adrstr, MAX_ADDRESSLENGTH );
                        g_favoriteserverlist[g_numfavoriteservers].pingtime = ArenaServers_MaxPing();
                }

                g_numfavoriteservers++;
        }

        g_arenaservers.numfavoriteaddresses = g_numfavoriteservers;

        if (!found)
        {
                // no results were found, reset server list
                // list will be automatically refreshed when selected
                g_numfavoriteservers = 0;
        }
}


/*
=================
ArenaServers_StopRefresh
=================
*/
static void ArenaServers_StopRefresh( void )
{
        if (!g_arenaservers.refreshservers)
                // not currently refreshing
                return;

        g_arenaservers.refreshservers = qfalse;

        if (g_servertype == UIAS_FAVORITES)
        {
                // nonresponsive favorites must be shown
                ArenaServers_InsertFavorites();
        }

        // final tally
        if (g_arenaservers.numqueriedservers >= 0)
        {
                g_arenaservers.currentping       = *g_arenaservers.numservers;
                g_arenaservers.numqueriedservers = *g_arenaservers.numservers;
        }
       
        // sort
        qsort( g_arenaservers.serverlist, *g_arenaservers.numservers, sizeof( servernode_t ), ArenaServers_Compare);

        ArenaServers_UpdateMenu();
}


/*
=================
ArenaServers_DoRefresh
=================
*/
static void ArenaServers_DoRefresh( void )
{
        int             i;
        int             j;
        int             time;
        int             maxPing;
        char    adrstr[MAX_ADDRESSLENGTH];
        char    info[MAX_INFO_STRING];

        if (uis.realtime < g_arenaservers.refreshtime)
        {
          if (g_servertype != UIAS_FAVORITES) {
                        if (g_servertype == UIAS_LOCAL) {
                                if (!trap_LAN_GetServerCount(AS_LOCAL)) {
                                        return;
                                }
                        }
                        if (trap_LAN_GetServerCount(ArenaServers_SourceForLAN()) < 0) {
                          // still waiting for response
                          return;
                        }
          }
        }

        if (uis.realtime < g_arenaservers.nextpingtime)
        {
                // wait for time trigger
                return;
        }

        // trigger at 10Hz intervals
        g_arenaservers.nextpingtime = uis.realtime + 50;

        // process ping results
        maxPing = ArenaServers_MaxPing();
        for (i=0; i<MAX_PINGREQUESTS; i++)
        {
                trap_LAN_GetPing( i, adrstr, MAX_ADDRESSLENGTH, &time );
                if (!adrstr[0])
                {
                        // ignore empty or pending pings
                        continue;
                }

                // find ping result in our local list
                for (j=0; j<MAX_PINGREQUESTS; j++)
                        if (!Q_stricmp( adrstr, g_arenaservers.pinglist[j].adrstr ))
                                break;

                if (j < MAX_PINGREQUESTS)
                {
                        // found it
                        if (!time)
                        {
                                time = uis.realtime - g_arenaservers.pinglist[j].start;
                                if (time < maxPing)
                                {
                                        // still waiting
                                        continue;
                                }
                        }


                        if (time > maxPing)
                        {
                                // stale it out
                                info[0] = '\0';
                                time    = maxPing;
                        }
                        else
                        {
                                trap_LAN_GetPingInfo( i, info, MAX_INFO_STRING );
                        }

                        // insert ping results
                        ArenaServers_Insert( adrstr, info, time );

                        // clear this query from internal list
                        g_arenaservers.pinglist[j].adrstr[0] = '\0';
                }

                // clear this query from external list
                trap_LAN_ClearPing( i );
        }

        // get results of servers query
        // counts can increase as servers respond
        if (g_servertype == UIAS_FAVORITES) {
          g_arenaservers.numqueriedservers = g_arenaservers.numfavoriteaddresses;
        } else {
          g_arenaservers.numqueriedservers = trap_LAN_GetServerCount(ArenaServers_SourceForLAN());
        }

//      if (g_arenaservers.numqueriedservers > g_arenaservers.maxservers)
//              g_arenaservers.numqueriedservers = g_arenaservers.maxservers;

        // send ping requests in reasonable bursts
        // iterate ping through all found servers
        for (i=0; i<MAX_PINGREQUESTS && g_arenaservers.currentping < g_arenaservers.numqueriedservers; i++)
        {
                if (trap_LAN_GetPingQueueCount() >= MAX_PINGREQUESTS)
                {
                        // ping queue is full
                        break;
                }

                // find empty slot
                for (j=0; j<MAX_PINGREQUESTS; j++)
                        if (!g_arenaservers.pinglist[j].adrstr[0])
                                break;

                if (j >= MAX_PINGREQUESTS)
                        // no empty slots available yet - wait for timeout
                        break;

                // get an address to ping

                if (g_servertype == UIAS_FAVORITES) {
                  strcpy( adrstr, g_arenaservers.favoriteaddresses[g_arenaservers.currentping] );              
                } else {
                  trap_LAN_GetServerAddressString(ArenaServers_SourceForLAN(), g_arenaservers.currentping, adrstr, MAX_ADDRESSLENGTH );
                }

                strcpy( g_arenaservers.pinglist[j].adrstr, adrstr );
                g_arenaservers.pinglist[j].start = uis.realtime;

                trap_Cmd_ExecuteText( EXEC_NOW, va( "ping %s\n", adrstr )  );
               
                // advance to next server
                g_arenaservers.currentping++;
        }

        if (!trap_LAN_GetPingQueueCount())
        {
                // all pings completed
                ArenaServers_StopRefresh();
                return;
        }

        // update the user interface with ping status
        ArenaServers_UpdateMenu();
}


/*
=================
ArenaServers_StartRefresh
=================
*/
static void ArenaServers_StartRefresh( void )
{
        int             i, gametype;
        char    myargs[32], protocol[32];

        memset( g_arenaservers.serverlist, 0, g_arenaservers.maxservers*sizeof(table_t) );

        for (i=0; i<MAX_PINGREQUESTS; i++)
        {
                g_arenaservers.pinglist[i].adrstr[0] = '\0';
                trap_LAN_ClearPing( i );
        }

        g_arenaservers.refreshservers    = qtrue;
        g_arenaservers.currentping       = 0;
        g_arenaservers.nextpingtime      = 0;
        *g_arenaservers.numservers       = 0;
        g_arenaservers.numqueriedservers = 0;

        // allow max 5 seconds for responses
        g_arenaservers.refreshtime = uis.realtime + 5000;

        // place menu in zeroed state
        ArenaServers_UpdateMenu();

        if( g_servertype == UIAS_LOCAL ) {
                trap_Cmd_ExecuteText( EXEC_APPEND, "localservers\n" );
                return;
        }

        if( g_servertype >= UIAS_GLOBAL0 && g_servertype <= UIAS_GLOBAL5 ) {
                gametype = ArenaServers_GametypeForGames(g_arenaservers.gametype.curvalue);

                // Add requested gametype to args for dpmaster
                if (gametype != -1 && gametype != -2) {
                        Com_sprintf( myargs, sizeof (myargs), " gametype=%i", gametype );
                } else {
                        myargs[0] = '\0';
                }

                if (g_emptyservers) {
                        strcat(myargs, " empty");
                }

                if (g_fullservers) {
                        strcat(myargs, " full");
                }

                protocol[0] = '\0';
                trap_Cvar_VariableStringBuffer( "debug_protocol", protocol, sizeof(protocol) );
                if (strlen(protocol)) {
                        trap_Cmd_ExecuteText( EXEC_APPEND, va( "globalservers %d %s%s\n", g_servertype - UIAS_GLOBAL0, protocol, myargs ));
                }
                else {
                        trap_Cmd_ExecuteText( EXEC_APPEND, va( "globalservers %d %d%s\n", g_servertype - UIAS_GLOBAL0, (int)trap_Cvar_VariableValue( "protocol" ), myargs ) );
                }
        }
}


/*
=================
ArenaServers_SaveChanges
=================
*/
void ArenaServers_SaveChanges( void )
{
        int     i;


        for (i=0; i<g_arenaservers.numfavoriteaddresses; i++)
                trap_Cvar_Set( va("server%d",i+1), g_arenaservers.favoriteaddresses[i] );

        for (; i<MAX_FAVORITESERVERS; i++)
                trap_Cvar_Set( va("server%d",i+1), "" );
}


/*
=================
ArenaServers_Sort
=================
*/
void ArenaServers_Sort( int type ) {
        if( g_sortkey == type ) {
                return;
        }

        g_sortkey = type;
        qsort( g_arenaservers.serverlist, *g_arenaservers.numservers, sizeof( servernode_t ), ArenaServers_Compare);
}


/*
=================
ArenaServers_SetType
=================
*/
int ArenaServers_SetType( int type )
{
	if(type >= UIAS_GLOBAL1 && type <= UIAS_GLOBAL5)
	{
		char masterstr[2], cvarname[sizeof("sv_master1")];
		int direction;
		
		if (type == g_servertype || type == ((g_servertype+1) % UIAS_NUM_SOURCES)) {
			direction = 1;
		} else {
			direction = -1;
		}

		while(type >= UIAS_GLOBAL1 && type <= UIAS_GLOBAL5)
		{
			Com_sprintf(cvarname, sizeof(cvarname), "sv_master%d", type - UIAS_GLOBAL0);
			trap_Cvar_VariableStringBuffer(cvarname, masterstr, sizeof(masterstr));
			if(*masterstr)
				break;
			
			type += direction;
		}
	}

	g_servertype = type;

	switch( type ) {
	default:
	case UIAS_LOCAL:
		g_arenaservers.save.generic.flags &= ~(QMF_INACTIVE|QMF_HIDDEN);
		g_arenaservers.remove.generic.flags |= (QMF_INACTIVE|QMF_HIDDEN);
		g_arenaservers.serverlist = g_localserverlist;
		g_arenaservers.numservers = &g_numlocalservers;
		g_arenaservers.maxservers = MAX_LOCALSERVERS;
		break;

	case UIAS_GLOBAL0:
	case UIAS_GLOBAL1:
	case UIAS_GLOBAL2:
	case UIAS_GLOBAL3:
	case UIAS_GLOBAL4:
	case UIAS_GLOBAL5:
		g_arenaservers.save.generic.flags &= ~(QMF_INACTIVE|QMF_HIDDEN);
		g_arenaservers.remove.generic.flags |= (QMF_INACTIVE|QMF_HIDDEN);
		g_arenaservers.serverlist = g_globalserverlist[type-UIAS_GLOBAL0];
		g_arenaservers.numservers = &g_numglobalservers[type-UIAS_GLOBAL0];
		g_arenaservers.maxservers = MAX_GLOBALSERVERS;
		break;

	case UIAS_FAVORITES:
		g_arenaservers.save.generic.flags |= (QMF_INACTIVE|QMF_HIDDEN);
		g_arenaservers.remove.generic.flags &= ~(QMF_INACTIVE|QMF_HIDDEN);
		g_arenaservers.serverlist = g_favoriteserverlist;
		g_arenaservers.numservers = &g_numfavoriteservers;
		g_arenaservers.maxservers = MAX_FAVORITESERVERS;
		break;
	}

        if( !*g_arenaservers.numservers ) {
                ArenaServers_StartRefresh();
        }
        else {
                // avoid slow operation, use existing results
                g_arenaservers.currentping       = *g_arenaservers.numservers;
                g_arenaservers.numqueriedservers = *g_arenaservers.numservers;
                ArenaServers_UpdateMenu();
                strcpy(g_arenaservers.status.string,"hit refresh to update");
        }

        return type;
}


/*
=================
ArenaServers_Event
=================
*/
static void ArenaServers_Event( void* ptr, int event ) {
        int             id;

        id = ((menucommon_s*)ptr)->id;

        if( event != QM_ACTIVATED && id != ID_LIST ) {
                return;
        }

        switch( id ) {
        case ID_MASTER:
                g_arenaservers.master.curvalue = ArenaServers_SetType( g_arenaservers.master.curvalue );
                trap_Cvar_SetValue( "ui_browserMaster", g_arenaservers.master.curvalue );
                break;

        case ID_GAMETYPE:
                trap_Cvar_SetValue( "ui_browserGameType", g_arenaservers.gametype.curvalue );
                g_gametype = g_arenaservers.gametype.curvalue;
                ArenaServers_UpdateMenu();
                break;

        case ID_SORTKEY:
                trap_Cvar_SetValue( "ui_browserSortKey", g_arenaservers.sortkey.curvalue );
                ArenaServers_Sort( g_arenaservers.sortkey.curvalue );
                ArenaServers_UpdateMenu();
                break;

        case ID_SHOW_FULL:
                trap_Cvar_SetValue( "ui_browserShowFull", g_arenaservers.showfull.curvalue );
                g_fullservers = g_arenaservers.showfull.curvalue;
                ArenaServers_UpdateMenu();
                break;

        case ID_SHOW_EMPTY:
                trap_Cvar_SetValue( "ui_browserShowEmpty", g_arenaservers.showempty.curvalue );
                g_emptyservers = g_arenaservers.showempty.curvalue;
                ArenaServers_UpdateMenu();
                break;
                
        case ID_ONLY_HUMANS:
                trap_Cvar_SetValue( "ui_browserOnlyHumans", g_arenaservers.onlyhumans.curvalue );
                g_onlyhumans = g_arenaservers.onlyhumans.curvalue;
                ArenaServers_UpdateMenu();
                break;

        case ID_LIST:
                if( event == QM_GOTFOCUS ) {
                        ArenaServers_UpdatePicture();
                }
                break;

// STONELANCE - removed
/*
        case ID_SCROLL_UP:
                ScrollList_Key( &g_arenaservers.list, K_UPARROW );
                break;

        case ID_SCROLL_DOWN:
                ScrollList_Key( &g_arenaservers.list, K_DOWNARROW );
                break;
*/
// END

        case ID_BACK:
                ArenaServers_StopRefresh();
                ArenaServers_SaveChanges();
                UI_PopMenu();
                break;

        case ID_REFRESH:
                ArenaServers_StartRefresh();
                break;

        case ID_SPECIFY:
                UI_SpecifyServerMenu();
                break;

        case ID_CREATE:
                UI_StartServerMenu( qtrue );
                break;

        case ID_CONNECT:
                ArenaServers_Go();
                break;

        case ID_REMOVE:
                ArenaServers_RequestRemove();
                break;
                
        case ID_SAVE:
                ArenaServers_AddToFavorites();
                ArenaServers_SaveChanges();
                break;

        }
}


/*
=================
ArenaServers_MenuKey
=================
*/
static sfxHandle_t ArenaServers_MenuKey( int key ) {
        int row;
        int index;

        if( key == K_SPACE  && g_arenaservers.refreshservers ) {
                ArenaServers_StopRefresh();    
                return menu_move_sound;
        }

        if ( key == K_MOUSE1 &&
             uis.cursorx >= SERVERS_ROW_X &&
             uis.cursorx <= SERVERS_ROW_X + SERVERS_ROW_WIDTH &&
             uis.cursory >= SERVERS_ROW_Y &&
             uis.cursory < SERVERS_ROW_Y + SERVERS_VISIBLE_ROWS *
                 ( SERVERS_ROW_HEIGHT + SERVERS_ROW_GAP ) ) {
                row = ( uis.cursory - SERVERS_ROW_Y ) /
                        ( SERVERS_ROW_HEIGHT + SERVERS_ROW_GAP );
                if ( uis.cursory >= SERVERS_ROW_Y + row *
                        ( SERVERS_ROW_HEIGHT + SERVERS_ROW_GAP ) +
                        SERVERS_ROW_HEIGHT ) {
                        return menu_null_sound;
                }

                index = g_arenaservers.list.top + row;
                if ( index >= 0 && index < g_arenaservers.list.numitems ) {
                        g_arenaservers.list.oldvalue =
                                g_arenaservers.list.curvalue;
                        g_arenaservers.list.curvalue = index;
                        ArenaServers_UpdatePicture();
                        return g_arenaservers.list.oldvalue == index ?
                                menu_null_sound : menu_move_sound;
                }
                return menu_null_sound;
        }

        if ( ( key == K_ENTER || key == K_KP_ENTER ) &&
             Menu_ItemAtCursor( &g_arenaservers.menu ) ==
                 (menucommon_s *)&g_arenaservers.list ) {
                ArenaServers_Go();
                return menu_in_sound;
        }


        if( ( key == K_DEL || key == K_KP_DEL ) && ( g_servertype == UIAS_FAVORITES ) &&
                ( Menu_ItemAtCursor( &g_arenaservers.menu) == &g_arenaservers.list ) ) {
                ArenaServers_RequestRemove();
                return menu_move_sound;
        }

        if( key == K_MOUSE2 || key == K_ESCAPE ) {
                ArenaServers_StopRefresh();
                ArenaServers_SaveChanges();
        }


        return Menu_DefaultKey( &g_arenaservers.menu, key );
}


/*
=================
ArenaServers_MenuInit
=================
*/
static void ArenaServers_MenuInit( void ) {
        int                     i;
        int                     y;
        static char     statusbuffer[MAX_STATUSLENGTH];
        static char leaguebuffer[MAX_LEAGUELENGTH];

        // zero set all our globals
        memset( &g_arenaservers, 0 ,sizeof(arenaservers_t) );

        ArenaServers_Cache();

        g_arenaservers.menu.fullscreen = qtrue;
        g_arenaservers.menu.wrapAround = qtrue;
        g_arenaservers.menu.draw       = ArenaServers_Draw;
        g_arenaservers.menu.key        = ArenaServers_MenuKey;

        g_arenaservers.banner.generic.type  = MTYPE_BTEXT;
        g_arenaservers.banner.generic.flags = QMF_CENTER_JUSTIFY;
        g_arenaservers.banner.generic.x     = 320;
        g_arenaservers.banner.generic.y     = 16;
        g_arenaservers.banner.string            = "ARENA SERVERS";
        g_arenaservers.banner.style         = UI_CENTER;
// STONELANCE
//      g_arenaservers.banner.color         = color_white;
        g_arenaservers.banner.color         = text_color_normal;
// END

       
        g_arenaservers.grlogo.generic.type  = MTYPE_BITMAP;
        g_arenaservers.grlogo.generic.name  = GLOBALRANKINGS_LOGO;
        g_arenaservers.grlogo.generic.flags = QMF_INACTIVE|QMF_HIDDEN;
        g_arenaservers.grlogo.generic.x         = 530;
        g_arenaservers.grlogo.generic.y         = 40;
        g_arenaservers.grlogo.width                     = 32;
        g_arenaservers.grlogo.height            = 64;
       
       
        g_arenaservers.league.generic.type              = MTYPE_TEXT;
        g_arenaservers.league.generic.flags             = QMF_HIDDEN;
        g_arenaservers.league.generic.x                 = g_arenaservers.grlogo.generic.x +
                                                                                          (g_arenaservers.grlogo.width / 2);
        g_arenaservers.league.generic.y                 = g_arenaservers.grlogo.generic.y +
                                                                                          g_arenaservers.grlogo.height + 2;
        g_arenaservers.league.string                    = leaguebuffer;
        g_arenaservers.league.style                             = UI_CENTER|UI_SMALLFONT;
        g_arenaservers.league.color                             = menu_text_color;
       

        g_arenaservers.practice.generic.type    = MTYPE_TEXT;
        g_arenaservers.practice.generic.flags   = QMF_HIDDEN;
        g_arenaservers.practice.generic.x               = g_arenaservers.grlogo.generic.x +
                                                                                          (g_arenaservers.grlogo.width / 2);
        g_arenaservers.practice.generic.y               = g_arenaservers.grlogo.generic.y + 6;
        g_arenaservers.practice.string                  = "practice";
        g_arenaservers.practice.style                   = UI_CENTER|UI_SMALLFONT;
        g_arenaservers.practice.color                   = menu_text_color;
       
       
        y = 80;
        g_arenaservers.master.generic.type                      = MTYPE_SPINCONTROL;
        g_arenaservers.master.generic.name                      = "Servers:";
        g_arenaservers.master.generic.flags                     = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
        g_arenaservers.master.generic.callback          = ArenaServers_Event;
        g_arenaservers.master.generic.id                        = ID_MASTER;
// STONELANCE
//      g_arenaservers.master.generic.x                         = 320;
        g_arenaservers.master.generic.x                         = 330;
// END
        g_arenaservers.master.generic.y                         = y;
        g_arenaservers.master.itemnames                         = master_items;

        y += SMALLCHAR_HEIGHT;
        g_arenaservers.gametype.generic.type            = MTYPE_SPINCONTROL;
        g_arenaservers.gametype.generic.name            = "Game Type:";
        g_arenaservers.gametype.generic.flags           = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
        g_arenaservers.gametype.generic.callback        = ArenaServers_Event;
        g_arenaservers.gametype.generic.id                      = ID_GAMETYPE;
// STONELANCE
//      g_arenaservers.gametype.generic.x                       = 320;
        g_arenaservers.gametype.generic.x                       = 330;
// END
        g_arenaservers.gametype.generic.y                       = y;
        g_arenaservers.gametype.itemnames                       = servertype_items;

        y += SMALLCHAR_HEIGHT;
        g_arenaservers.sortkey.generic.type                     = MTYPE_SPINCONTROL;
        g_arenaservers.sortkey.generic.name                     = "Sort By:";
        g_arenaservers.sortkey.generic.flags            = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
        g_arenaservers.sortkey.generic.callback         = ArenaServers_Event;
        g_arenaservers.sortkey.generic.id                       = ID_SORTKEY;
// STONELANCE
//      g_arenaservers.sortkey.generic.x                        = 320;
        g_arenaservers.sortkey.generic.x                        = 330;
// END
        g_arenaservers.sortkey.generic.y                        = y;
        g_arenaservers.sortkey.itemnames                        = sortkey_items;

        y += SMALLCHAR_HEIGHT;
        g_arenaservers.showfull.generic.type            = MTYPE_RADIOBUTTON;
        g_arenaservers.showfull.generic.name            = "Show Full:";
        g_arenaservers.showfull.generic.flags           = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
        g_arenaservers.showfull.generic.callback        = ArenaServers_Event;
        g_arenaservers.showfull.generic.id                      = ID_SHOW_FULL;
// STONELANCE
//      g_arenaservers.showfull.generic.x                       = 320;
        g_arenaservers.showfull.generic.x                       = 330;
// END
        g_arenaservers.showfull.generic.y                       = y;

        y += SMALLCHAR_HEIGHT;
        g_arenaservers.showempty.generic.type           = MTYPE_RADIOBUTTON;
        g_arenaservers.showempty.generic.name           = "Show Empty:";
        g_arenaservers.showempty.generic.flags          = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
        g_arenaservers.showempty.generic.callback       = ArenaServers_Event;
        g_arenaservers.showempty.generic.id                     = ID_SHOW_EMPTY;
// STONELANCE
//      g_arenaservers.showempty.generic.x                      = 320;
        g_arenaservers.showempty.generic.x                      = 330;
// END
        g_arenaservers.showempty.generic.y                      = y;

        y += SMALLCHAR_HEIGHT;
        g_arenaservers.onlyhumans.generic.type          = MTYPE_RADIOBUTTON;
        g_arenaservers.onlyhumans.generic.name          = "Only humans:";
        g_arenaservers.onlyhumans.generic.flags         = QMF_PULSEIFFOCUS|QMF_SMALLFONT;
        g_arenaservers.onlyhumans.generic.callback      = ArenaServers_Event;
        g_arenaservers.onlyhumans.generic.id                    = ID_ONLY_HUMANS;
        g_arenaservers.onlyhumans.generic.x                     = 330;
        g_arenaservers.onlyhumans.generic.y                     = y;

// STONELANCE
//      y += 3 * SMALLCHAR_HEIGHT;
//      g_arenaservers.list.generic.type                        = MTYPE_SCROLLLIST;
//      g_arenaservers.list.generic.flags                       = QMF_HIGHLIGHT_IF_FOCUS;
        y += 2 * SMALLCHAR_HEIGHT;
        g_arenaservers.list.generic.type                        = MTYPE_LISTBOX;
        g_arenaservers.list.scrollbarAlignment          = SB_RIGHT;
        g_arenaservers.list.generic.flags                       = QMF_CENTER_JUSTIFY|QMF_HIGHLIGHT_IF_FOCUS;
// END
        g_arenaservers.list.generic.id                          = ID_LIST;
        g_arenaservers.list.generic.callback            = ArenaServers_Event;
// STONELANCE
//      g_arenaservers.list.generic.x                           = 72;
        g_arenaservers.list.generic.x                           = 320;
// END
        g_arenaservers.list.generic.y                           = y;
        g_arenaservers.list.width                                       = MAX_LISTBOXWIDTH;
        g_arenaservers.list.height                                      = 11;
        g_arenaservers.list.itemnames                           = (const char **)g_arenaservers.items;
        for( i = 0; i < MAX_LISTBOXITEMS; i++ ) {
                g_arenaservers.items[i] = g_arenaservers.table[i].buff;
        }

        g_arenaservers.mappic.generic.type                      = MTYPE_BITMAP;
        g_arenaservers.mappic.generic.flags                     = QMF_LEFT_JUSTIFY|QMF_INACTIVE;
        g_arenaservers.mappic.generic.x                         = 72;
        g_arenaservers.mappic.generic.y                         = 80;
        g_arenaservers.mappic.width                             = 170;
        g_arenaservers.mappic.height                            = 96;
        g_arenaservers.mappic.errorpic                          = ART_UNKNOWNMAP;

// STONELANCE
/*
        g_arenaservers.arrows.generic.type                      = MTYPE_BITMAP;
        g_arenaservers.arrows.generic.name                      = ART_ARROWS0;
        g_arenaservers.arrows.generic.flags                     = QMF_LEFT_JUSTIFY|QMF_INACTIVE;
        g_arenaservers.arrows.generic.callback          = ArenaServers_Event;
        g_arenaservers.arrows.generic.x                         = 512+48;
        g_arenaservers.arrows.generic.y                         = 240-64+16;
        g_arenaservers.arrows.width                                     = 64;
        g_arenaservers.arrows.height                            = 128;

        g_arenaservers.up.generic.type                          = MTYPE_BITMAP;
        g_arenaservers.up.generic.flags                         = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS|QMF_MOUSEONLY;
        g_arenaservers.up.generic.callback                      = ArenaServers_Event;
        g_arenaservers.up.generic.id                            = ID_SCROLL_UP;
        g_arenaservers.up.generic.x                                     = 512+48;
        g_arenaservers.up.generic.y                                     = 240-64+16;
        g_arenaservers.up.width                                         = 64;
        g_arenaservers.up.height                                        = 64;
        g_arenaservers.up.focuspic                                      = ART_ARROWS_UP;


        g_arenaservers.down.generic.type                        = MTYPE_BITMAP;
        g_arenaservers.down.generic.flags                       = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS|QMF_MOUSEONLY;
        g_arenaservers.down.generic.callback            = ArenaServers_Event;
        g_arenaservers.down.generic.id                          = ID_SCROLL_DOWN;
        g_arenaservers.down.generic.x                           = 512+48;
        g_arenaservers.down.generic.y                           = 240+16;
        g_arenaservers.down.width                                       = 64;
        g_arenaservers.down.height                                      = 64;
        g_arenaservers.down.focuspic                            = ART_ARROWS_DOWN;
*/
// END

        y = 376;
        g_arenaservers.status.generic.type              = MTYPE_TEXT;
        g_arenaservers.status.generic.x                 = 320;
        g_arenaservers.status.generic.y                 = y;
        g_arenaservers.status.string                    = statusbuffer;
        g_arenaservers.status.style                             = UI_CENTER|UI_SMALLFONT;
        g_arenaservers.status.color                             = menu_text_color;

        y += SMALLCHAR_HEIGHT;
        g_arenaservers.statusbar.generic.type   = MTYPE_TEXT;
        g_arenaservers.statusbar.generic.x          = 320;
        g_arenaservers.statusbar.generic.y          = y;
        g_arenaservers.statusbar.string         = "";
        g_arenaservers.statusbar.style          = UI_CENTER|UI_SMALLFONT;
        g_arenaservers.statusbar.color          = text_color_normal;

// STONELANCE
/*
        g_arenaservers.remove.generic.type              = MTYPE_BITMAP;
        g_arenaservers.remove.generic.name              = ART_REMOVE0;
        g_arenaservers.remove.generic.flags             = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.remove.generic.callback  = ArenaServers_Event;
        g_arenaservers.remove.generic.id                = ID_REMOVE;
        g_arenaservers.remove.generic.x                 = 450;
        g_arenaservers.remove.generic.y                 = 86;
        g_arenaservers.remove.width                             = 96;
        g_arenaservers.remove.height                    = 48;
        g_arenaservers.remove.focuspic                  = ART_REMOVE1;

        g_arenaservers.back.generic.type                = MTYPE_BITMAP;
        g_arenaservers.back.generic.name                = ART_BACK0;
        g_arenaservers.back.generic.flags               = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.back.generic.callback    = ArenaServers_Event;
        g_arenaservers.back.generic.id                  = ID_BACK;
        g_arenaservers.back.generic.x                   = 0;
        g_arenaservers.back.generic.y                   = 480-64;
        g_arenaservers.back.width                               = 128;
        g_arenaservers.back.height                              = 64;
        g_arenaservers.back.focuspic                    = ART_BACK1;

        g_arenaservers.specify.generic.type         = MTYPE_BITMAP;
        g_arenaservers.specify.generic.name             = ART_SPECIFY0;
        g_arenaservers.specify.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.specify.generic.callback = ArenaServers_Event;
        g_arenaservers.specify.generic.id           = ID_SPECIFY;
        g_arenaservers.specify.generic.x                = 128;
        g_arenaservers.specify.generic.y                = 480-64;
        g_arenaservers.specify.width                = 128;
        g_arenaservers.specify.height               = 64;
        g_arenaservers.specify.focuspic         = ART_SPECIFY1;

        g_arenaservers.refresh.generic.type             = MTYPE_BITMAP;
        g_arenaservers.refresh.generic.name             = ART_REFRESH0;
        g_arenaservers.refresh.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.refresh.generic.callback = ArenaServers_Event;
        g_arenaservers.refresh.generic.id               = ID_REFRESH;
        g_arenaservers.refresh.generic.x                = 256;
        g_arenaservers.refresh.generic.y                = 480-64;
        g_arenaservers.refresh.width                    = 128;
        g_arenaservers.refresh.height                   = 64;
        g_arenaservers.refresh.focuspic                 = ART_REFRESH1;

        g_arenaservers.create.generic.type              = MTYPE_BITMAP;
        g_arenaservers.create.generic.name              = ART_CREATE0;
        g_arenaservers.create.generic.flags             = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.create.generic.callback  = ArenaServers_Event;
        g_arenaservers.create.generic.id                = ID_CREATE;
        g_arenaservers.create.generic.x                 = 384;
        g_arenaservers.create.generic.y                 = 480-64;
        g_arenaservers.create.width                             = 128;
        g_arenaservers.create.height                    = 64;
        g_arenaservers.create.focuspic                  = ART_CREATE1;

        g_arenaservers.go.generic.type                  = MTYPE_BITMAP;
        g_arenaservers.go.generic.name                  = ART_CONNECT0;
        g_arenaservers.go.generic.flags                 = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.go.generic.callback              = ArenaServers_Event;
        g_arenaservers.go.generic.id                    = ID_CONNECT;
        g_arenaservers.go.generic.x                             = 640;
        g_arenaservers.go.generic.y                             = 480-64;
        g_arenaservers.go.width                                 = 128;
        g_arenaservers.go.height                                = 64;
        g_arenaservers.go.focuspic                              = ART_CONNECT1;
*/
        g_arenaservers.remove.generic.type              = MTYPE_PTEXT;
        g_arenaservers.remove.generic.flags             = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.remove.generic.callback  = ArenaServers_Event;
        g_arenaservers.remove.generic.id                = ID_REMOVE;
        g_arenaservers.remove.generic.x                 = 480;
        g_arenaservers.remove.generic.y                 = 86;
        g_arenaservers.remove.string                    = "<DELETE>";
        g_arenaservers.remove.color                             = text_color_normal;
        g_arenaservers.remove.style                             = UI_LEFT | UI_SMALLFONT;

        g_arenaservers.save.generic.type                = MTYPE_PTEXT;
        g_arenaservers.save.generic.flags               = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.save.generic.callback            = ArenaServers_Event;
        g_arenaservers.save.generic.id                  = ID_SAVE;
        g_arenaservers.save.generic.x                   = 480;
        g_arenaservers.save.generic.y                   = 87;
        g_arenaservers.save.string                      = "<SAVE>";
        g_arenaservers.save.color                             = text_color_normal;
        g_arenaservers.save.style                             = UI_LEFT | UI_SMALLFONT;

        g_arenaservers.back.generic.type                = MTYPE_PTEXT;
        g_arenaservers.back.generic.flags               = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.back.generic.x                   = 20;
        g_arenaservers.back.generic.y                   = 480 - 50;
        g_arenaservers.back.generic.id                  = ID_BACK;
        g_arenaservers.back.generic.callback    = ArenaServers_Event;
        g_arenaservers.back.string                              = "Back";
        g_arenaservers.back.color                               = text_color_normal;
        g_arenaservers.back.style                               = UI_LEFT | UI_SMALLFONT;

        g_arenaservers.specify.generic.type         = MTYPE_PTEXT;
        g_arenaservers.specify.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.specify.generic.x                = 160 - 32;
        g_arenaservers.specify.generic.y                = 480-50;
        g_arenaservers.specify.generic.id           = ID_SPECIFY;
        g_arenaservers.specify.generic.callback = ArenaServers_Event;
        g_arenaservers.specify.string                   = "<SPECIFY>";
        g_arenaservers.specify.color                    = text_color_normal;
        g_arenaservers.specify.style                    = UI_LEFT | UI_SMALLFONT;

        g_arenaservers.refresh.generic.type             = MTYPE_PTEXT;
        g_arenaservers.refresh.generic.flags    = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.refresh.generic.x                = 320 - 52;
        g_arenaservers.refresh.generic.y                = 480 - 50;
        g_arenaservers.refresh.generic.id               = ID_REFRESH;
        g_arenaservers.refresh.generic.callback = ArenaServers_Event;
        g_arenaservers.refresh.string                   = "<REFRESH>";
        g_arenaservers.refresh.color                    = text_color_normal;
        g_arenaservers.refresh.style                    = UI_LEFT | UI_SMALLFONT;

        g_arenaservers.create.generic.type              = MTYPE_PTEXT;
        g_arenaservers.create.generic.flags             = QMF_LEFT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.create.generic.x                 = 460 - 56;
        g_arenaservers.create.generic.y                 = 480 - 50;
        g_arenaservers.create.generic.id                = ID_CREATE;
        g_arenaservers.create.generic.callback  = ArenaServers_Event;
        g_arenaservers.create.string                    = "<CREATE>";
        g_arenaservers.create.color                             = text_color_normal;
        g_arenaservers.create.style                             = UI_LEFT | UI_SMALLFONT;

        g_arenaservers.go.generic.type                  = MTYPE_PTEXT;
        g_arenaservers.go.generic.flags                 = QMF_RIGHT_JUSTIFY|QMF_PULSEIFFOCUS;
        g_arenaservers.go.generic.x                             = 640 - 20;
        g_arenaservers.go.generic.y                             = 480 - 50;
        g_arenaservers.go.generic.id                    = ID_CONNECT;
        g_arenaservers.go.generic.callback              = ArenaServers_Event;
        g_arenaservers.go.string                                = "CONNECT >";
        g_arenaservers.go.color                                 = text_color_normal;
        g_arenaservers.go.style                                 = UI_RIGHT | UI_SMALLFONT;
// END

        /* Keep the old menu items as the interaction model, but give every
         * visible control a frontend hitbox and owner-drawn presentation. */
        g_arenaservers.banner.generic.flags = QMF_INACTIVE | QMF_HIDDEN;
        g_arenaservers.grlogo.generic.flags |= QMF_HIDDEN;
        g_arenaservers.league.generic.flags |= QMF_HIDDEN;
        g_arenaservers.practice.generic.flags |= QMF_HIDDEN;
        g_arenaservers.mappic.generic.flags |= QMF_HIDDEN;
        g_arenaservers.status.generic.flags |= QMF_HIDDEN;
        g_arenaservers.statusbar.generic.flags |= QMF_HIDDEN;

        ArenaServers_InitFilter( &g_arenaservers.master.generic, ID_MASTER,
                48, 100, 124 );
        ArenaServers_InitFilter( &g_arenaservers.gametype.generic, ID_GAMETYPE,
                180, 100, 124 );
        ArenaServers_InitFilter( &g_arenaservers.sortkey.generic, ID_SORTKEY,
                312, 100, 124 );
        ArenaServers_InitFilter( &g_arenaservers.showfull.generic, ID_SHOW_FULL,
                48, 132, 124 );
        ArenaServers_InitFilter( &g_arenaservers.showempty.generic, ID_SHOW_EMPTY,
                180, 132, 124 );
        ArenaServers_InitFilter( &g_arenaservers.onlyhumans.generic, ID_ONLY_HUMANS,
                312, 132, 124 );

        g_arenaservers.master.numitems = ARRAY_LEN( master_items ) - 1;
        g_arenaservers.gametype.numitems = ARRAY_LEN( servertype_items ) - 1;
        g_arenaservers.sortkey.numitems = ARRAY_LEN( sortkey_items ) - 1;

        g_arenaservers.list.generic.x = SERVERS_ROW_X + SERVERS_ROW_WIDTH / 2;
        g_arenaservers.list.generic.y = SERVERS_ROW_Y;
        g_arenaservers.list.generic.left = SERVERS_ROW_X;
        g_arenaservers.list.generic.top = SERVERS_ROW_Y;
        g_arenaservers.list.generic.right = SERVERS_ROW_X + SERVERS_ROW_WIDTH;
        g_arenaservers.list.generic.bottom = SERVERS_ROW_Y +
                SERVERS_VISIBLE_ROWS * ( SERVERS_ROW_HEIGHT + SERVERS_ROW_GAP );
        g_arenaservers.list.generic.flags |= QMF_NODEFAULTINIT;
        g_arenaservers.list.generic.ownerdraw = ArenaServers_DrawList;
        g_arenaservers.list.height = SERVERS_VISIBLE_ROWS;

        ArenaServers_InitAction( &g_arenaservers.back, ID_BACK, "Back", UI_FRONTEND_BACK_X );
        ArenaServers_InitAction( &g_arenaservers.save, ID_SAVE, "Save", SERVERS_SECONDARY_X );
        ArenaServers_InitAction( &g_arenaservers.remove, ID_REMOVE, "Delete", SERVERS_SECONDARY_X + SERVERS_ACTION_WIDTH + SERVERS_ACTION_GAP );
        ArenaServers_InitAction( &g_arenaservers.specify, ID_SPECIFY,
                "Specify", SERVERS_SECONDARY_X + 2 * ( SERVERS_ACTION_WIDTH + SERVERS_ACTION_GAP ) );
        ArenaServers_InitAction( &g_arenaservers.refresh, ID_REFRESH,
                "Refresh", SERVERS_SECONDARY_X + 3 * ( SERVERS_ACTION_WIDTH + SERVERS_ACTION_GAP ) );
        ArenaServers_InitAction( &g_arenaservers.create, ID_CREATE,
                "Create", SERVERS_SECONDARY_X + 4 * ( SERVERS_ACTION_WIDTH + SERVERS_ACTION_GAP ) );
        ArenaServers_InitAction( &g_arenaservers.go, ID_CONNECT,
                "Connect", SERVERS_SECONDARY_X + 5 * ( SERVERS_ACTION_WIDTH + SERVERS_ACTION_GAP ) );

        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.banner );

        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.grlogo );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.league );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.practice );

        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.master );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.gametype );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.sortkey );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.showfull);
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.showempty );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.onlyhumans );

        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.remove );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.save );

        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.mappic );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.list );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.status );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.statusbar );
// STONELANCE
/*
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.arrows );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.up );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.down );
*/
// END

        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.back );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.specify );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.refresh );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.create );
        Menu_AddItem( &g_arenaservers.menu, (void*) &g_arenaservers.go );

        ArenaServers_LoadFavorites();

        g_arenaservers.master.curvalue = g_servertype = Com_Clamp( 0, UIAS_NUM_SOURCES-1, ui_browserMaster.integer );

        g_gametype = Com_Clamp( 0, GAMES_NUM_GAMES-1, ui_browserGameType.integer );
        g_arenaservers.gametype.curvalue = g_gametype;

        g_sortkey = Com_Clamp( 0, SORT_NUM_SORTS-1, ui_browserSortKey.integer );
        g_arenaservers.sortkey.curvalue = g_sortkey;

        g_fullservers = Com_Clamp( 0, 1, ui_browserShowFull.integer );
        g_arenaservers.showfull.curvalue = g_fullservers;

        g_emptyservers = Com_Clamp( 0, 1, ui_browserShowEmpty.integer );
        g_arenaservers.showempty.curvalue = g_emptyservers;

        g_arenaservers.onlyhumans.curvalue = Com_Clamp( 0, 1, ui_browserOnlyHumans.integer );
        g_onlyhumans = ui_browserOnlyHumans.integer;

        // force to initial state and refresh
	g_arenaservers.master.curvalue = g_servertype = ArenaServers_SetType(g_servertype);

        trap_Cvar_Register(NULL, "debug_protocol", "", 0 );
}


/*
=================
ArenaServers_Cache
=================
*/
void ArenaServers_Cache( void ) {
// STOENLANCE
/*
        trap_R_RegisterShaderNoMip( ART_BACK0 );
        trap_R_RegisterShaderNoMip( ART_BACK1 );
        trap_R_RegisterShaderNoMip( ART_CREATE0 );
        trap_R_RegisterShaderNoMip( ART_CREATE1 );
        trap_R_RegisterShaderNoMip( ART_SPECIFY0 );
        trap_R_RegisterShaderNoMip( ART_SPECIFY1 );
        trap_R_RegisterShaderNoMip( ART_REFRESH0 );
        trap_R_RegisterShaderNoMip( ART_REFRESH1 );
        trap_R_RegisterShaderNoMip( ART_CONNECT0 );
        trap_R_RegisterShaderNoMip( ART_CONNECT1 );
        trap_R_RegisterShaderNoMip( ART_ARROWS0  );
        trap_R_RegisterShaderNoMip( ART_ARROWS_UP );
        trap_R_RegisterShaderNoMip( ART_ARROWS_DOWN );
*/
// END
        trap_R_RegisterShaderNoMip( ART_UNKNOWNMAP );

        trap_R_RegisterShaderNoMip( GLOBALRANKINGS_LOGO );
}


/*
=================
UI_ArenaServersMenu
=================
*/
void UI_ArenaServersMenu( void ) {
        ArenaServers_MenuInit();
        Frontend_SetBackButton( &g_arenaservers.back.generic );
    UI_PushMenu( &g_arenaservers.menu );
	/* drawn like the WebUI's online screen (ui_rally_online.c) */
	Online_Install( &g_arenaservers.menu );
}


/* Web server browser: keep network discovery and persisted favorites native. */
static char webOnlineSelected[MAX_ADDRESSLENGTH];
static unsigned int webOnlineRevision;
int UI_WebOnlineScreen( void ) { return uis.activemenu == &g_arenaservers.menu; }
static servernode_t *WebOnline_Row( int index ) {
    if ( !UI_WebOnlineScreen() || index < 0 || index >= g_arenaservers.list.numitems || index >= MAX_LISTBOXITEMS ) return NULL;
    return g_arenaservers.table[index].servernode;
}
static int WebOnline_Find( const char *address ) {
    int i; servernode_t *server;
    if ( !address || !address[0] ) return -1;
    for ( i = 0; i < g_arenaservers.list.numitems; i++ ) {
        server = WebOnline_Row( i );
        if ( server && !Q_stricmp( server->adrstr, address ) ) return i;
    }
    return -1;
}
static int WebOnline_Favorite( const char *address ) {
    int i;
    for ( i = 0; i < g_arenaservers.numfavoriteaddresses; i++ )
        if ( !Q_stricmp( g_arenaservers.favoriteaddresses[i], address ) ) return 1;
    return 0;
}
static qboolean WebOnline_AddressValid( const char *address ) {
    int i, count = 0, port = 0;
    const char *colon = NULL, *close;
    if ( !address || !address[0] || strlen( address ) >= MAX_ADDRESSLENGTH ) return qfalse;
    for ( i = 0; address[i]; i++ ) {
        char c = address[i];
        if ( !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == ':' || c == '[' || c == ']') ) return qfalse;
        if ( c == ':' ) { colon = address + i; count++; }
    }
    if ( address[0] == '[' ) {
        close = strchr( address, ']' );
        if ( !close || close == address + 1 || !strchr( address, ':' ) || strchr( close + 1, ']' ) || strchr( address + 1, '[' ) ) return qfalse;
        if ( !close[1] ) return qtrue;
        if ( close[1] != ':' ) return qfalse;
        colon = close + 1;
    } else {
        if ( strchr( address, '[' ) || strchr( address, ']' ) || address[0] == '-' || address[0] == '.' ) return qfalse;
        if ( count > 1 ) return qtrue; /* bare IPv6; NET_StringToAdr validates the literal */
        if ( !colon ) return qtrue;
        if ( colon == address ) return qfalse;
    }
    if ( !colon[1] ) return qfalse;
    for ( colon++; *colon; colon++ ) {
        if ( *colon < '0' || *colon > '9' ) return qfalse;
        port = port * 10 + *colon - '0'; if ( port > 65535 ) return qfalse;
    }
    return port > 0;
}
static void WebOnline_Hash( const void *data, int length ) {
    const unsigned char *bytes = data; int i;
    for ( i = 0; i < length; i++ ) webOnlineRevision = (webOnlineRevision ^ bytes[i]) * 16777619u;
}
void UI_WebOnlineTick( int realtime ) {
    int i, selected;
    servernode_t *server;
    char message[128];
    if ( !UI_WebOnlineScreen() ) return;
    /* Native UI drawing is skipped while CEF is visible. Discovery timeouts
     * still need the current engine time, rather than a frozen UI clock. */
    uis.frametime = realtime - uis.realtime;
    uis.realtime = realtime;
    if ( g_arenaservers.refreshservers ) ArenaServers_DoRefresh();
    selected = WebOnline_Find( webOnlineSelected );
    if ( selected >= 0 ) g_arenaservers.list.curvalue = selected;
    webOnlineRevision = 2166136261u;
    WebOnline_Hash( &g_arenaservers.list.numitems, sizeof( int ) );
    WebOnline_Hash( &g_arenaservers.refreshservers, sizeof( int ) );
    WebOnline_Hash( webOnlineSelected, strlen( webOnlineSelected ) );
    if ( g_arenaservers.status.string ) WebOnline_Hash( g_arenaservers.status.string, strlen( g_arenaservers.status.string ) );
    for ( i = 0; i < g_arenaservers.list.numitems; i++ ) {
        server = WebOnline_Row( i ); if ( server ) WebOnline_Hash( server, sizeof( *server ) );
    }
    WebOnline_Hash( &g_arenaservers.master.curvalue, sizeof( int ) );
    WebOnline_Hash( &g_arenaservers.gametype.curvalue, sizeof( int ) );
    WebOnline_Hash( &g_arenaservers.sortkey.curvalue, sizeof( int ) );
    WebOnline_Hash( &g_arenaservers.showfull.curvalue, sizeof( int ) );
    WebOnline_Hash( &g_arenaservers.showempty.curvalue, sizeof( int ) );
    WebOnline_Hash( &g_arenaservers.onlyhumans.curvalue, sizeof( int ) );
    WebOnline_Hash( g_arenaservers.favoriteaddresses, sizeof( g_arenaservers.favoriteaddresses ) );
    trap_Cvar_VariableStringBuffer( "ui_webonline_message", message, sizeof( message ) );
    WebOnline_Hash( message, strlen( message ) );
}
int UI_WebOnlineNumber( int field, int index ) {
    servernode_t *server = WebOnline_Row( index );
    if ( !UI_WebOnlineScreen() ) return 0;
    switch ( field ) {
    case 0: return (int)webOnlineRevision;
    case 1: return g_arenaservers.list.numitems;
    case 2: return g_arenaservers.master.curvalue;
    case 3: return g_arenaservers.gametype.curvalue;
    case 4: return g_arenaservers.sortkey.curvalue;
    case 5: return g_arenaservers.showfull.curvalue;
    case 6: return g_arenaservers.showempty.curvalue;
    case 7: return g_arenaservers.onlyhumans.curvalue;
    case 8: return g_arenaservers.refreshservers;
    case 9: return server ? server->numclients : 0;
    case 10: return server ? server->maxclients : 0;
    case 11: return server ? server->pingtime : 0;
    case 12: return server ? server->humanclients : 0;
    case 13: return server ? WebOnline_Favorite( server->adrstr ) : 0;
    case 14: return GAMES_NUM_GAMES;
    }
    return 0;
}
int UI_WebOnlineChar( int kind, int index, int character ) {
    servernode_t *server = WebOnline_Row( index );
    const char *text = "";
    char message[128];
    if ( !UI_WebOnlineScreen() ) return 0;
    switch ( kind ) {
    case 0: if ( server ) text = server->hostname[0] ? server->hostname : server->adrstr; break;
    case 1: if ( server ) text = server->adrstr; break;
    case 2: if ( server ) text = server->mapname; break;
    case 3: if ( server ) text = ArenaServers_GametypeShortName( server->gametype ); break;
    case 4: if ( index >= 0 && index < UIAS_NUM_SOURCES ) text = master_items[index]; break;
    case 5: if ( index >= 0 && index < GAMES_NUM_GAMES ) text = servertype_items[index]; break;
    case 6: if ( index >= 0 && index < SORT_NUM_SORTS ) text = sortkey_items[index]; break;
    case 7: text = g_arenaservers.status.string; break;
    case 8: trap_Cvar_VariableStringBuffer( "ui_webonline_message", message, sizeof( message ) ); text = message; break;
    case 9: text = webOnlineSelected; break;
    }
    if ( !text || character < 0 || character >= (int)strlen( text ) ) return 0;
    return (unsigned char)text[character];
}
void UI_WebOnlineAction( int action, int index, int value ) {
    char address[256];
    int row;
    menucommon_s *item = NULL;
    if ( !UI_WebOnlineScreen() ) return;
    uis.transitionIn = uis.transitionOut = 0;
    trap_Cvar_Set( "ui_webonline_message", "" );
    if ( action == 0 ) { ArenaServers_Event( &g_arenaservers.back, QM_ACTIVATED ); return; }
    if ( action == 1 && index >= 0 && index < UIAS_NUM_SOURCES ) {
        ArenaServers_StopRefresh(); g_arenaservers.master.curvalue = index; item = &g_arenaservers.master.generic;
    } else if ( action == 2 && index >= 0 && index < GAMES_NUM_GAMES ) {
        g_arenaservers.gametype.curvalue = index; item = &g_arenaservers.gametype.generic;
    } else if ( action == 3 && index >= 0 && index < SORT_NUM_SORTS ) {
        g_arenaservers.sortkey.curvalue = index; item = &g_arenaservers.sortkey.generic;
    } else if ( action == 4 && index >= 0 && index < 3 && (value == 0 || value == 1) ) {
        menuradiobutton_s *toggle = index == 0 ? &g_arenaservers.showfull : index == 1 ? &g_arenaservers.showempty : &g_arenaservers.onlyhumans;
        toggle->curvalue = value; item = &toggle->generic;
    } else if ( action == 10 ) { ArenaServers_StartRefresh(); }
    else if ( action == 11 ) { ArenaServers_StopRefresh(); }
    else if ( action == 12 ) { ArenaServers_StopRefresh(); ArenaServers_SaveChanges(); UI_StartServerMenu( qtrue ); return; }
    else if ( action >= 5 && action <= 9 ) {
        trap_Cvar_VariableStringBuffer( "ui_webonline_address", address, sizeof( address ) );
        if ( !WebOnline_AddressValid( address ) ) { trap_Cvar_Set( "ui_webonline_message", "Enter a valid server address and port (1-65535)." ); return; }
        if ( action == 9 ) {
            ArenaServers_StopRefresh(); ArenaServers_SaveChanges();
            trap_Cmd_ExecuteText( EXEC_APPEND, va( "connect \"%s\"\n", address ) ); return;
        }
        if ( action == 7 || action == 8 ) ArenaServers_StopRefresh();
        row = WebOnline_Find( address );
        if ( row < 0 ) { trap_Cvar_Set( "ui_webonline_message", "That server is no longer in the current list. Refresh and select it again." ); return; }
        g_arenaservers.list.curvalue = row;
        Q_strncpyz( webOnlineSelected, address, sizeof( webOnlineSelected ) );
        if ( action == 5 ) { ArenaServers_UpdatePicture(); }
        else if ( action == 6 ) { ArenaServers_StopRefresh(); ArenaServers_SaveChanges(); trap_Cmd_ExecuteText( EXEC_APPEND, va( "connect \"%s\"\n", address ) ); }
        else if ( action == 7 ) {
            if ( WebOnline_Favorite( address ) ) trap_Cvar_Set( "ui_webonline_message", "Server is already a favorite." );
            else if ( g_numfavoriteservers >= MAX_FAVORITESERVERS ) trap_Cvar_Set( "ui_webonline_message", "Your favorites list is full." );
            else { ArenaServers_AddToFavorites(); ArenaServers_SaveChanges(); trap_Cvar_Set( "ui_webonline_message", "Favorite saved." ); }
        } else if ( action == 8 && g_servertype == UIAS_FAVORITES ) {
            ArenaServers_RemoveNow(); ArenaServers_UpdateMenu(); ArenaServers_SaveChanges(); webOnlineSelected[0] = 0;
            trap_Cvar_Set( "ui_webonline_message", "Favorite removed." );
        }
    }
    if ( item ) ArenaServers_Event( item, QM_ACTIVATED );
    UI_WebOnlineTick( uis.realtime );
}
