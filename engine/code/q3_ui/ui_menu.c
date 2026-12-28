/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2002-2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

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
//
/*
=======================================================================

MAIN MENU

=======================================================================
*/


#include "ui_local.h"
#include "ui_rally_mainlayout.h"
#include "ui_rally_countdown.h"
#include "../game/profile_shared.h"


#define ID_SINGLEPLAYER                 10
#define ID_MULTIPLAYER                  11
#define ID_SETUP                        12
#define ID_DEMOS                        13
#define ID_CINEMATICS                   14
#define ID_MODS                         16
#define ID_RIVALS                       17
#define ID_DOWNLOADS                    19

/* keyboard focus: the navigation, then the garage button below the car */
#define MAIN_FOCUS_NONE                 -1
#define MAIN_FOCUS_GARAGE               MAIN_NAV_COUNT
#define MAIN_FOCUS_COUNT                ( MAIN_NAV_COUNT + 1 )

#define MAIN_VEHICLE_STATUS             "Ready for the next rally"
#define SHOWROOM_FLASH_MS               320

typedef struct {
        qboolean        active;
        int             lastFrame;
        int             seed;
        int             strikeIn;
        int             thunderIn;
        int             flashAge;
        float           position;
        sfxHandle_t     thunder;
} showroomStorm_t;

typedef struct {
        menuframework_s menu;
        mainLayout_t    layout;

        playerInfo_t    playerinfo;
        showroomStorm_t storm;
        char            modelskin[MAX_QPATH];
        char            rimskin[MAX_QPATH];
        char            headskin[MAX_QPATH];
        char            plateskin[MAX_QPATH];
        char            vehicleName[64];

        int             focus;          /* MAIN_FOCUS_*, shown as :focus-visible */
        qboolean        quitOpen;       /* #quit-confirm as a modal dialog */
        int             quitFocus;      /* 0 accept, 1 cancel */
        qboolean        quitFocusVisible;

        qboolean        dragging;       /* OrbitControls on #active-vehicle-3d */
        float           dragX, dragY;
} mainmenu_t;

static mainmenu_t s_main;

/* the showroom camera, kept while the player visits the other menus */
static float s_viewYaw = WS_VIEW_AZIMUTH;
static float s_viewElevation = WS_VIEW_ELEVATION;
static float s_viewDistance = WS_VIEW_DISTANCE;

#define MAIN_RANK_NAME( name, score ) name,
static const char *s_rankNames[] = { PROFILE_RANK_TABLE( MAIN_RANK_NAME ) };
#undef MAIN_RANK_NAME

/*
=================
MainMenu_UpdateModel
=================
*/
static void MainMenu_UpdateModel( void )
{
        vec3_t  viewangles;
        vec3_t  moveangles;
        char    plate[MAX_QPATH];
        char    key[MAX_QPATH];
        char    snowPath[MAX_QPATH];
        char   *slash;

        VectorClear( viewangles );
        VectorClear( moveangles );

        Q_strncpyz( plate, s_main.plateskin, sizeof( plate ) );
        UI_PlayerInfo_SetModel( &s_main.playerinfo, s_main.modelskin, s_main.rimskin, s_main.headskin, plate);
        UI_PlayerInfo_SetInfo( &s_main.playerinfo, LEGS_IDLE, TORSO_STAND, viewangles, moveangles, WP_NONE, qfalse );

        Q_strncpyz( key, s_main.modelskin, sizeof( key ) );
        slash = strchr( key, '/' );
        if ( slash ) {
                *slash = '\0';
        }
        WS_VehicleName( key, s_main.vehicleName, sizeof( s_main.vehicleName ) );
        Com_sprintf( snowPath, sizeof( snowPath ), "models/players/%s/showroom_snow.md3", key );
        if ( trap_FS_FOpenFile( snowPath, NULL, FS_READ ) > 0 ) {
                s_main.playerinfo.showroomSnowModel = trap_R_RegisterModel( snowPath );
        }
}

/*
=================
MainMenu_ReadActiveVehicle
=================
*/
static void MainMenu_ReadActiveVehicle( void )
{
        trap_Cvar_VariableStringBuffer( "model", s_main.modelskin, sizeof( s_main.modelskin ) );

        if ( !s_main.modelskin[0] ) {
                Com_sprintf( s_main.modelskin, sizeof( s_main.modelskin ), "%s/%s", DEFAULT_MODEL, DEFAULT_SKIN );
        } else if ( !strchr( s_main.modelskin, '/' ) ) {
                Q_strcat( s_main.modelskin, sizeof( s_main.modelskin ), "/" DEFAULT_SKIN );
        }
}


/*
=================
MainMenu_Update
=================
*/
void MainMenu_Update( void ){

        MainMenu_ReadActiveVehicle();

        trap_Cvar_VariableStringBuffer( "rim", s_main.rimskin, sizeof( s_main.rimskin ) );
        trap_Cvar_VariableStringBuffer( "head", s_main.headskin, sizeof( s_main.headskin ) );
        trap_Cvar_VariableStringBuffer( "plate", s_main.plateskin, sizeof( s_main.plateskin ) );

        MainMenu_UpdateModel();
}

/*
=================
MainMenu_SyncActiveVehicle

The vehicle can change in the garage while this menu stays on the stack.
=================
*/
static void MainMenu_SyncActiveVehicle( void )
{
        char previousModel[MAX_QPATH];
        char rim[MAX_QPATH];
        char head[MAX_QPATH];
        char plate[MAX_QPATH];

        Q_strncpyz( previousModel, s_main.modelskin, sizeof( previousModel ) );
        MainMenu_ReadActiveVehicle();

        trap_Cvar_VariableStringBuffer( "rim", rim, sizeof( rim ) );
        trap_Cvar_VariableStringBuffer( "head", head, sizeof( head ) );
        trap_Cvar_VariableStringBuffer( "plate", plate, sizeof( plate ) );

        if ( !Q_stricmp( previousModel, s_main.modelskin ) &&
             !Q_stricmp( s_main.rimskin, rim ) &&
             !Q_stricmp( s_main.headskin, head ) &&
             !Q_stricmp( s_main.plateskin, plate ) ) {
                return;
        }

        Q_strncpyz( s_main.rimskin, rim, sizeof( s_main.rimskin ) );
        Q_strncpyz( s_main.headskin, head, sizeof( s_main.headskin ) );
        Q_strncpyz( s_main.plateskin, plate, sizeof( s_main.plateskin ) );
        MainMenu_UpdateModel();
}

/*
=================
MainMenu_Preview

ui_mainMenuPreview "name,rank,points,quit" pins the profile line and the quit
dialog, so the menu can be compared with the WebUI in a given state
(tools/ui_webstyle). Returns qfalse when the cvar is empty.
=================
*/
static qboolean MainMenu_Preview( char *name, int nameSize, int *rank, int *points, qboolean *quit ) {
        char        value[96];
        char       *field;

        trap_Cvar_VariableStringBuffer( "ui_mainMenuPreview", value, sizeof( value ) );
        if ( !value[0] || !( field = strchr( value, ',' ) ) ) {
                return qfalse;
        }
        *field++ = '\0';
        Q_strncpyz( name, value, nameSize );
        *rank = atoi( field );
        *points = 0;
        *quit = qfalse;
        if ( ( field = strchr( field, ',' ) ) != NULL ) {
                *points = atoi( ++field );
                if ( ( field = strchr( field, ',' ) ) != NULL ) {
                        *quit = atoi( field + 1 ) ? qtrue : qfalse;
                }
        }
        return qtrue;
}

/*
=================
MainMenu_ProfileSummary

#profile-summary as frontend.js writes it: name, rank and points.
=================
*/
static void MainMenu_ProfileSummary( char *out, int size ) {
        const profile_stats_t *stats = UI_Profile_GetActiveStats();
        char     name[64];
        int      rank = UI_Profile_UnlockedRank();
        int      points = stats ? stats->playerScore : 0;
        qboolean quit;

        trap_Cvar_VariableStringBuffer( "profile_active", name, sizeof( name ) );
        if ( MainMenu_Preview( name, sizeof( name ), &rank, &points, &quit ) && quit ) {
                s_main.quitOpen = qtrue;
        }
        Com_sprintf( out, size, "%s \xb7 %s \xb7 %d points", name[0] ? name : "Driver",
                     rank >= 0 && rank < (int)ARRAY_LEN( s_rankNames ) ? s_rankNames[rank] : "",
                     points );
}

/*
=================
MainMenu_ExitAction
=================
*/
static void MainMenu_ExitAction( qboolean result ) {
        if( !result ) {
                return;
        }
        UI_PopMenu();

        UI_Rally_CreditMenu();

        UI_CreditMenu();
}

/*
===============
MainMenu_ChangeMenu
===============
*/
void MainMenu_ChangeMenu( int menuId ){

        uis.mainMenu = 0;
        s_main.dragging = qfalse;

        switch( menuId) {
        case ID_SINGLEPLAYER:
                UI_StartServerMenu( qfalse );
                break;

        case ID_MULTIPLAYER:
                UI_ArenaServersMenu();
                break;

        case ID_SETUP:
                UI_SetupMenu();
                break;

        case ID_RIVALS:
                UI_BotsMenu();
                break;

        case ID_DEMOS:
                UI_DemosMenu();
                break;

        case ID_CINEMATICS:
                UI_CinematicsMenu();
                break;

        case ID_MODS:
                UI_ModsMenu();
                break;

        case ID_DOWNLOADS:
                UI_Rally_DownloadsMenu();
                break;
        }
}

/*
===============
MainMenu_Prepare
===============
*/
void MainMenu_Prepare( void ) {

        UI_Profile_MarkStatsDirty();
        MainMenu_Update();

}

/*
===============
MainMenu_Activate

A navigation button or the garage button, clicked or confirmed by key.
===============
*/
static void MainMenu_Activate( int item ) {
        s_main.dragging = qfalse;
        switch ( item ) {
        case MAIN_NAV_OFFLINE:   MainMenu_ChangeMenu( ID_SINGLEPLAYER ); break;
        case MAIN_NAV_ONLINE:    MainMenu_ChangeMenu( ID_MULTIPLAYER ); break;
        case MAIN_NAV_CONFIG:    MainMenu_ChangeMenu( ID_SETUP ); break;
        case MAIN_NAV_RIVALS:    MainMenu_ChangeMenu( ID_RIVALS ); break;
        case MAIN_NAV_DEMOS:     MainMenu_ChangeMenu( ID_DEMOS ); break;
        case MAIN_NAV_DOWNLOADS: MainMenu_ChangeMenu( ID_DOWNLOADS ); break;
        case MAIN_NAV_SCHOOL:
                uis.mainMenu = 0;
                UI_SchoolMenu();
                break;
        case MAIN_NAV_GARAGE:
        case MAIN_FOCUS_GARAGE:
                uis.mainMenu = 0;
                UI_GarageMenu();
                break;
        case MAIN_NAV_PROFILE:
                uis.mainMenu = 0;
                /* the driver page is native now, like the WebUI's */
                UI_WebDriverMenu();
                break;
        case MAIN_NAV_QUIT:
                s_main.quitOpen = qtrue;
                s_main.quitFocus = 1;   /* #quit-cancel has autofocus */
                break;
        }
}

/*
===============
MainMenu_Cursor / MainMenu_Inside

The cursor in screen pixels, the units of the layout.
===============
*/
static void MainMenu_Cursor( float *x, float *y ) {
        *x = uis.cursorx * uis.xscale + uis.bias;
        *y = uis.cursory * uis.yscale;
}

static qboolean MainMenu_Inside( const wsRect_t *r, float x, float y ) {
        return r->w > 0.0f && x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

static int MainMenu_ItemAt( float x, float y ) {
        int i;

        for ( i = 0; i < MAIN_NAV_COUNT; i++ ) {
                if ( MainMenu_Inside( &s_main.layout.nav[i], x, y ) ) return i;
        }
        if ( MainMenu_Inside( &s_main.layout.room.garage, x, y ) ) return MAIN_FOCUS_GARAGE;
        return MAIN_FOCUS_NONE;
}

/*
===============
MainMenu_Orbit

OrbitControls: a drag turns the camera by 2 pi per element height, the
elevation stays between 67.5 and -10 degrees.
===============
*/
static void MainMenu_Orbit( void ) {
        const wsRect_t *car = &s_main.layout.room.car;
        float x, y;

        if ( !s_main.dragging ) return;
        if ( !trap_Key_IsDown( K_MOUSE1 ) ) {
                s_main.dragging = qfalse;
                return;
        }
        MainMenu_Cursor( &x, &y );
        if ( car->h > 0.0f ) {
                s_viewYaw = AngleNormalize360( s_viewYaw + 360.0f * ( x - s_main.dragX ) / car->h );
                s_viewElevation = WS_Clamp( WS_VIEW_MIN_ELEVATION,
                                            s_viewElevation + 360.0f * ( y - s_main.dragY ) / car->h,
                                            WS_VIEW_MAX_ELEVATION );
        }
        s_main.dragX = x;
        s_main.dragY = y;
}

/*
===============
MainMenu_DrawNav

#main-navigation: primary buttons in the accent color, the profile and
quit buttons secondary.
===============
*/
static void MainMenu_DrawNav( const mainLayout_t *l ) {
        char shown[64];
        int  i;

        for ( i = 0; i < MAIN_NAV_COUNT; i++ ) {
                const wsRect_t *b = &l->nav[i];
                /* the driving school: dark like the secondary ones, framed and written in the accent */
                qboolean school = i == MAIN_NAV_SCHOOL;
                qboolean secondary = i >= MAIN_NAV_SCHOOL;
                float x0 = WS_Round( b->x ), y0 = WS_Round( b->y );
                float x1 = WS_Round( b->x + b->w ), y1 = WS_Round( b->y + b->h );

                WS_FillRect( x0, y0, x1 - x0, y1 - y0, school ? wsAccent : secondary ? wsLine : wsAccent );
                WS_FillRect( x0 + 1, y0 + 1, x1 - x0 - 2, y1 - y0 - 2, secondary ? wsSurface : wsAccent );
                WS_Transform( &l->navStyle, mainNavLabels[i], shown, sizeof( shown ) );
                WS_DrawText( &l->navStyle, b->x + l->navTextX, b->y + l->navTextY, shown, strlen( shown ),
                             school ? wsAccent : secondary ? wsWhite : wsButtonText );
                if ( s_main.focus == i ) {
                        /* button:focus-visible { outline: 2px solid #fff; outline-offset: 3px } */
                        WS_FillRect( x0 - 5, y0 - 5, x1 - x0 + 10, 2, wsWhite );
                        WS_FillRect( x0 - 5, y1 + 3, x1 - x0 + 10, 2, wsWhite );
                        WS_FillRect( x0 - 5, y0 - 3, 2, y1 - y0 + 6, wsWhite );
                        WS_FillRect( x1 + 3, y0 - 3, 2, y1 - y0 + 6, wsWhite );
                }
        }
        WS_DrawLines( &l->summaryStyle, l->nav[MAIN_NAV_PROFILE].x + l->navTextX, l->summaryY,
                      l->summary, &l->summaryLines, wsSummary );
}

/*
===============
MainMenu_DrawQuit

#quit-confirm over its ::backdrop (#000b).
===============
*/
static void MainMenu_DrawQuit( const mainLayout_t *l ) {
        static const float backdrop[4] = { 0.0f, 0.0f, 0.0f, 0xbb / 255.0f };
        wsTextStyle_t body;
        float x0 = WS_Round( l->dialog.x ), y0 = WS_Round( l->dialog.y );
        float x1 = WS_Round( l->dialog.x + l->dialog.w ), y1 = WS_Round( l->dialog.y + l->dialog.h );

        WS_BodyStyle( &body );
        WS_FillRect( 0, 0, l->page.width, l->page.height, backdrop );
        WS_FillRect( x0, y0, x1 - x0, y1 - y0, wsAccent );
        WS_FillRect( x0 + 1, y0 + 1, x1 - x0 - 2, y1 - y0 - 2, wsSurface );
        WS_DrawLabel( l->dialogX, l->dialogLabelY, mainQuitLabel, &l->dialogLabelLines );
        WS_DrawLines( &l->dialogTitleStyle, l->dialogX, l->dialogTitleY, mainQuitTitle, &l->dialogTitleLines, wsWhite );
        WS_DrawLines( &body, l->dialogX, l->dialogTextY, mainQuitText, &l->dialogTextLines, wsWhite );
        WS_DrawButton( &l->accept, mainQuitAccept, qfalse, s_main.quitFocusVisible && s_main.quitFocus == 0 );
        WS_DrawButton( &l->cancel, mainQuitCancel, qtrue, s_main.quitFocusVisible && s_main.quitFocus == 1 );
}

/*
===============
MainMenu_DrawVersion

The game version in the header's label type, muted: under the status
label on the right, or after it when the status has its own line.
===============
*/
static void MainMenu_DrawVersion( const wsFrontPage_t *page, const char *status ) {
        wsTextStyle_t label;
        wsLines_t     lines;
        float         x, y;

        WS_LabelStyle( &label );
        WS_Wrap( &label, PRODUCT_VERSION, 1.0e6f, &lines );
        if ( page->statusY == page->pad ) {
                x = page->contentX + page->contentW - lines.width[0];
                y = page->statusY + WS_LABEL_LINE;
        } else {
                x = page->statusX + WS_StyledWidth( &label, status ) + WS_REM;
                y = page->statusY;
        }
        WS_DrawLines( &label, x, y, PRODUCT_VERSION, &lines, wsMuted );
}

/*
===============
MainMenu_DrawCountdown

Q3Rally v1.0 on its 25th birthday (2 March 2027, ui_rally_countdown.h): a
countdown in the header, right-aligned under the status and version, as high
as the h1. "Happy birthday" on the day and for a few weeks after, then
nothing. Only where the header has room beside the h1 (not when the status
has its own line); ui_countdown 0 hides it.
===============
*/
static const char *mainMonths[12] = {
        "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
        "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"
};

static void MainMenu_DrawCountdown( const wsFrontPage_t *page, const qtime_t *now ) {
        wsTextStyle_t label, mono, big, bigEm;
        countdownState_t state;
        char head[64], number[32], unit[16], clock[32], foot[64];
        float left, right, top, bottom, size, width, y;
        int seconds = 0;

        if ( trap_Cvar_VariableValue( "ui_countdown" ) == 0 || now->tm_mon < 0 )
                return;
        state = UI_Countdown( now->tm_year + 1900, now->tm_mon + 1, now->tm_mday,
                              now->tm_hour, now->tm_min, now->tm_sec, &seconds );
        if ( state == COUNTDOWN_NONE || page->statusY != page->pad )
                return;

        WS_LabelStyle( &label );
        mono = label;
        left = page->contentX + page->titleW + 2.0f * WS_REM;
        right = page->contentX + page->contentW;
        top = page->statusY + 2.0f * WS_LABEL_LINE + 0.5f * WS_REM;
        bottom = page->h1Y + page->h1Size;
        size = bottom - top - 2.0f * WS_LABEL_LINE - WS_HEADING_MARGIN;
        if ( size > 0.6f * page->h1Size )
                size = 0.6f * page->h1Size;

        if ( state == COUNTDOWN_RUNNING ) {
                int days = seconds / 86400;
                Com_sprintf( head, sizeof( head ), "Q3RALLY V1.0 / COUNTDOWN" );
                Com_sprintf( number, sizeof( number ), "%d", days );
                Q_strncpyz( unit, days == 1 ? " DAY " : " DAYS ", sizeof( unit ) );
                Com_sprintf( clock, sizeof( clock ), "%02d:%02d:%02d",
                             ( seconds / 3600 ) % 24, ( seconds / 60 ) % 60, seconds % 60 );
                Com_sprintf( foot, sizeof( foot ), "%d %s %d / 25 YEARS OF Q3RALLY",
                             Q3R_BIRTHDAY_DAY, mainMonths[Q3R_BIRTHDAY_MONTH - 1], Q3R_BIRTHDAY_YEAR );
        } else {
                Com_sprintf( head, sizeof( head ), "Q3RALLY V1.0 / %d %s %d",
                             Q3R_BIRTHDAY_DAY, mainMonths[Q3R_BIRTHDAY_MONTH - 1], Q3R_BIRTHDAY_YEAR );
                Q_strncpyz( number, "HAPPY", sizeof( number ) );
                Q_strncpyz( unit, " BIRTHDAY.", sizeof( unit ) );
                clock[0] = 0;
                Com_sprintf( foot, sizeof( foot ), "25 YEARS OF Q3RALLY / %d TO %d",
                             Q3R_FIRST_RELEASE_YEAR, Q3R_BIRTHDAY_YEAR );
        }

        /* the big line in the h1's type, smaller until it fits */
        big.font = WS_CONDENSED;
        big.spacing = 0.0f;
        big.uppercase = qtrue;
        for ( ;; ) {
                big.size = big.lineHeight = size;
                bigEm = big;
                bigEm.font = WS_CONDENSED_ITALIC;
                width = WS_StyledWidth( &big, number ) + WS_StyledWidth( &bigEm, unit ) + WS_StyledWidth( &big, clock );
                if ( width <= right - left || size < 1.5f * WS_REM )
                        break;
                size *= 0.9f;
        }
        if ( size < 1.5f * WS_REM || WS_StyledWidth( &label, head ) > right - left ||
             WS_StyledWidth( &mono, foot ) > right - left )
                return;	/* no room */

        y = top;
        WS_DrawText( &label, right - WS_StyledWidth( &label, head ), y, head, strlen( head ), wsAccent );
        y += WS_LABEL_LINE + WS_HEADING_MARGIN * 0.5f;
        {
                float x = right - width;
                WS_DrawText( &big, x, y, number, strlen( number ), wsWhite );
                x += WS_StyledWidth( &big, number );
                WS_DrawText( &bigEm, x, y, unit, strlen( unit ), wsAccent );
                x += WS_StyledWidth( &bigEm, unit );
                if ( clock[0] )
                        WS_DrawText( &big, x, y, clock, strlen( clock ), wsWhite );
        }
        y += size + WS_HEADING_MARGIN * 0.5f;
        WS_DrawText( &mono, right - WS_StyledWidth( &mono, foot ), y, foot, strlen( foot ), wsMuted );
}

/*
===============
Main_MenuDraw
===============
*/
static void Main_MenuDraw( void );

static const qtime_t *MainMenu_ShowroomDate( void ) {
        static int dateCheckedAt = -1;
        static qtime_t now;

        if ( dateCheckedAt < 0 || uis.realtime < dateCheckedAt || uis.realtime - dateCheckedAt >= 1000 ) {
                now.tm_mon = -1;
                trap_RealTime( &now );
                dateCheckedAt = uis.realtime;
        }
        return &now;
}

static showroomSeason_t MainMenu_ShowroomSeason( const qtime_t *now ) {
        static const char *const names[SHOWROOM_SEASON_COUNT] = {
                "classic", "winter", "spring", "summer", "autumn"
        };
        showroomSeason_t calendarSeason;
        char mode[16];
        int i;

        trap_Cvar_VariableStringBuffer( "ui_showroomSeason", mode, sizeof( mode ) );
        for ( i = 0; i < SHOWROOM_SEASON_COUNT; i++ ) {
                if ( !Q_stricmp( mode, names[i] ) ) return i;
        }

        if ( now->tm_mon < 0 || now->tm_mon >= 12 ) return SHOWROOM_CLASSIC;
        /* tm_mon is zero-based. Start the quarter at December. */
        calendarSeason = SHOWROOM_WINTER + ( ( now->tm_mon + 1 ) % 12 ) / 3;

        /* Keep the prototype's winter toggle for existing configurations. */
        if ( calendarSeason == SHOWROOM_WINTER && !trap_Cvar_VariableValue( "ui_showroomWinter" ) ) {
                return SHOWROOM_CLASSIC;
        }
        return calendarSeason;
}

/* Gregorian Easter Sunday, as a one-based day number starting at March 1.
 * The century corrections are from the Gregorian computus. */
static int MainMenu_EasterSunday( int year ) {
        int golden = year % 19;
        int century = year / 100;
        int withinCentury = year % 100;
        int moon = ( 19 * golden + century - century / 4 - ( century - ( century + 8 ) / 25 + 1 ) / 3 + 15 ) % 30;
        int weekday = ( 32 + 2 * ( century % 4 ) + 2 * ( withinCentury / 4 ) - moon - ( withinCentury % 4 ) ) % 7;
        int correction = ( golden + 11 * moon + 22 * weekday ) / 451;
        return moon + weekday - 7 * correction + 22;
}

static showroomHoliday_t MainMenu_ShowroomHoliday( const qtime_t *now ) {
        char mode[16];
        int day = now->tm_mday;

        trap_Cvar_VariableStringBuffer( "ui_showroomHoliday", mode, sizeof( mode ) );
        if ( !Q_stricmp( mode, "off" ) ) return SHOWROOM_NO_HOLIDAY;
        if ( !Q_stricmp( mode, "christmas" ) ) return SHOWROOM_CHRISTMAS;
        if ( !Q_stricmp( mode, "halloween" ) ) return SHOWROOM_HALLOWEEN;
        if ( !Q_stricmp( mode, "easter" ) ) return SHOWROOM_EASTER;
        if ( !Q_stricmp( mode, "birthday" ) ) return SHOWROOM_ANNIVERSARY;

        if ( now->tm_mon == 11 && day >= 24 && day <= 26 ) return SHOWROOM_CHRISTMAS;
        if ( now->tm_mon == 9 && day == 31 ) return SHOWROOM_HALLOWEEN;
        if ( ( now->tm_mon == 2 || now->tm_mon == 3 ) && now->tm_year >= -317 ) {
                int easter = MainMenu_EasterSunday( now->tm_year + 1900 );
                int marchDay = day + ( now->tm_mon == 3 ? 31 : 0 );
                if ( marchDay >= easter - 2 && marchDay <= easter + 1 ) return SHOWROOM_EASTER;
        }
        /* the birthday party: balloons and a cake from the day itself and for
         * the party weeks after it (the other holidays come first) */
        if ( trap_Cvar_VariableValue( "ui_countdown" ) &&
             UI_Countdown( now->tm_year + 1900, now->tm_mon + 1, day, now->tm_hour, now->tm_min, now->tm_sec, NULL ) == COUNTDOWN_BIRTHDAY )
                return SHOWROOM_ANNIVERSARY;
        return SHOWROOM_NO_HOLIDAY;
}

/* the main menu under a dialog of its own (the driving school's offer) */
void UI_MainMenu_DrawBehind( void ) {
        Main_MenuDraw();
}

static void MainMenu_ShowroomStorm( playerInfo_t *car ) {
        showroomStorm_t *storm = &s_main.storm;
        int elapsed = uis.realtime - storm->lastFrame;

        car->showroomLightning = 0;
        if ( car->showroomWeather != SHOWROOM_WEATHER_STORM || uis.activemenu != &s_main.menu ) {
                storm->active = qfalse;
                return;
        }

        storm->lastFrame = uis.realtime;
        if ( !storm->active || elapsed < 0 || elapsed > 500 ) {
                storm->active = qtrue;
                storm->seed = uis.realtime ^ 0x17a763;
                storm->strikeIn = 6000 + (int)( Q_random( &storm->seed ) * 7000 );
                storm->thunderIn = 0;
                storm->flashAge = SHOWROOM_FLASH_MS;
                return;
        }

        if ( storm->thunderIn > 0 ) {
                storm->thunderIn -= elapsed;
                if ( storm->thunderIn <= 0 ) {
                        if ( !storm->thunder ) {
                                storm->thunder = trap_S_RegisterSound( "sound/weather/showroom_thunder.ogg", qfalse );
                        }
                        if ( storm->thunder ) trap_S_StartLocalSound( storm->thunder, CHAN_LOCAL_SOUND );
                }
        }

        storm->strikeIn -= elapsed;
        if ( storm->flashAge < SHOWROOM_FLASH_MS ) storm->flashAge += elapsed;
        if ( storm->strikeIn <= 0 ) {
                float side = Q_crandom( &storm->seed );
                storm->position = side < 0 ? 0.19f - side * 0.13f : 0.68f + side * 0.13f;
                storm->flashAge = 0;
                storm->thunderIn = 1400 + (int)( Q_random( &storm->seed ) * 1500 );
                storm->strikeIn = 18000 + (int)( Q_random( &storm->seed ) * 22000 );
        }
        if ( storm->flashAge < SHOWROOM_FLASH_MS ) {
                float rise = Com_Clamp( 0, 1, storm->flashAge / 32.0f );
                float fade = 1.0f - storm->flashAge / (float)SHOWROOM_FLASH_MS;
                car->showroomLightning = rise * fade * fade;
                car->showroomLightningPosition = storm->position;
        }
}

static void Main_MenuDraw( void ) {
        mainLayout_t *l = &s_main.layout;
        const qtime_t *now = MainMenu_ShowroomDate();
        playerInfo_t *car = &s_main.playerinfo;
        char showroomMode[16];

        uis.mainMenu = 1;
        MainMenu_SyncActiveVehicle();
        MainMenu_Orbit();

        /* Only accrue snow while the main menu is visible. SetModel clears
         * the old car's cover, and other vehicle previews stay dry. */
        trap_Cvar_VariableStringBuffer( "ui_showroomMode", showroomMode, sizeof( showroomMode ) );
        car->showroomWeather = SHOWROOM_WEATHER_NONE;
        car->showroomNight = qfalse;
        if ( !Q_stricmp( showroomMode, "off" ) ) {
                car->showroomSeason = SHOWROOM_CLASSIC;
                car->showroomHoliday = SHOWROOM_NO_HOLIDAY;
        } else {
                car->showroomSeason = MainMenu_ShowroomSeason( now );
                car->showroomHoliday = MainMenu_ShowroomHoliday( now );
                if ( !Q_stricmp( showroomMode, "live" ) ) {
                        int condition = trap_Cvar_VariableValue( "cl_showroomWeather" );
                        if ( condition >= SHOWROOM_WEATHER_CLEAR && condition <= SHOWROOM_WEATHER_STORM ) {
                                car->showroomWeather = condition;
                                car->showroomNight = trap_Cvar_VariableValue( "cl_showroomWeatherNight" ) != 0;
                                car->showroomSeason = condition == SHOWROOM_WEATHER_SNOW ? SHOWROOM_WINTER : SHOWROOM_CLASSIC;
                        }
                }
        }
        MainMenu_ShowroomStorm( car );
        if ( car->showroomSeason == SHOWROOM_WINTER ) {
                float seconds = Com_Clamp( 1, 3600, trap_Cvar_VariableValue( "ui_showroomSnowSeconds" ) );
                float dt = Com_Clamp( 0, 250, uis.frametime ) * 0.001f;
                car->showroomSnow = Com_Clamp( 0.001f, 1, car->showroomSnow + dt / seconds );
        } else {
                car->showroomSnow = 0;
        }

        Q_strncpyz( l->vehicle, s_main.vehicleName, sizeof( l->vehicle ) );
        Q_strncpyz( l->status, MAIN_VEHICLE_STATUS, sizeof( l->status ) );
        if ( car->showroomWeather != SHOWROOM_WEATHER_NONE ) {
                trap_Cvar_VariableStringBuffer( "cl_showroomWeatherStatus", l->status, sizeof( l->status ) );
        }
        MainMenu_ProfileSummary( l->summary, sizeof( l->summary ) );
        MainMenu_Layout( l, WS_ViewportWidth(), WS_ViewportHeight() );

        WS_DrawBackground( l->pageWidth, l->pageHeight );
        WS_DrawFrontHeader( &l->page, "Ready to ", "race.", "Main menu" );
        MainMenu_DrawVersion( &l->page, "Main menu" );
        MainMenu_DrawCountdown( &l->page, now );
        MainMenu_DrawNav( l );
        WS_DrawShowroom( &l->room, l->vehicle, l->status, &s_main.playerinfo,
                         s_viewYaw, s_viewElevation, s_viewDistance );
        if ( s_main.focus == MAIN_FOCUS_GARAGE ) {
                WS_DrawButton( &l->room.garage, wsGarageButton, qtrue, qtrue );
        }
        if ( s_main.quitOpen ) {
                MainMenu_DrawQuit( l );
        }

        Menu_Draw( &s_main.menu );
}

/*
===============
MainMenu_QuitKey

The modal dialog: Tab and the arrows move between its two buttons, Escape
cancels it like the browser does.
===============
*/
static sfxHandle_t MainMenu_QuitKey( int key ) {
        const mainLayout_t *l = &s_main.layout;
        float x, y;

        switch ( key ) {
        case K_ESCAPE:
        case K_MOUSE2:
        case K_PAD0_B:
                s_main.quitOpen = qfalse;
                return 0;

        case K_TAB:
        case K_LEFTARROW:
        case K_RIGHTARROW:
        case K_KP_LEFTARROW:
        case K_KP_RIGHTARROW:
        case K_PAD0_DPAD_LEFT:
        case K_PAD0_DPAD_RIGHT:
        case K_PAD0_LEFTSTICK_LEFT:
        case K_PAD0_LEFTSTICK_RIGHT:
                s_main.quitFocus = !s_main.quitFocus;
                s_main.quitFocusVisible = qtrue;
                return 0;

        case K_MOUSE1:
                MainMenu_Cursor( &x, &y );
                s_main.quitFocusVisible = qfalse;
                if ( MainMenu_Inside( &l->accept, x, y ) ) {
                        s_main.quitOpen = qfalse;
                        MainMenu_ExitAction( qtrue );
                } else if ( MainMenu_Inside( &l->cancel, x, y ) ) {
                        s_main.quitOpen = qfalse;
                }
                return 0;

        case K_ENTER:
        case K_KP_ENTER:
        case K_SPACE:
        case K_JOY1:
        case K_PAD0_A:
                s_main.quitOpen = qfalse;
                if ( s_main.quitFocus == 0 ) {
                        MainMenu_ExitAction( qtrue );
                }
                return 0;
        }
        return 0;
}

/*
===============
Main_MenuKey

Buttons react to a click, Tab and the arrows move a visible focus, Enter
presses the focused button. Escape does nothing here: this is the top menu.
===============
*/
static sfxHandle_t Main_MenuKey( int key ) {
        const wsRect_t *car = &s_main.layout.room.car;
        float x, y;
        int   item;

        if ( s_main.quitOpen ) {
                return MainMenu_QuitKey( key );
        }

        switch ( key ) {
        case K_MOUSE1:
                MainMenu_Cursor( &x, &y );
                s_main.focus = MAIN_FOCUS_NONE;
                item = MainMenu_ItemAt( x, y );
                if ( item != MAIN_FOCUS_NONE ) {
                        MainMenu_Activate( item );
                } else if ( MainMenu_Inside( car, x, y ) ) {
                        s_main.dragging = qtrue;
                        s_main.dragX = x;
                        s_main.dragY = y;
                }
                return 0;

        case K_MWHEELUP:
        case K_MWHEELDOWN:
                /* OrbitControls zoom: 0.95 per notch, 2.1 to 7 radii */
                MainMenu_Cursor( &x, &y );
                if ( MainMenu_Inside( car, x, y ) ) {
                        s_viewDistance = WS_Clamp( WS_VIEW_MIN_DISTANCE,
                                                   key == K_MWHEELUP ? s_viewDistance * 0.95f : s_viewDistance / 0.95f,
                                                   WS_VIEW_MAX_DISTANCE );
                }
                return 0;

        case K_TAB:
        case K_DOWNARROW:
        case K_KP_DOWNARROW:
        case K_PAD0_DPAD_DOWN:
        case K_PAD0_LEFTSTICK_DOWN:
                s_main.focus = ( s_main.focus + 1 ) % MAIN_FOCUS_COUNT;
                return 0;

        case K_UPARROW:
        case K_KP_UPARROW:
        case K_PAD0_DPAD_UP:
        case K_PAD0_LEFTSTICK_UP:
                s_main.focus = s_main.focus <= 0 ? MAIN_FOCUS_COUNT - 1 : s_main.focus - 1;
                return 0;

        case K_ENTER:
        case K_KP_ENTER:
        case K_SPACE:
        case K_JOY1:
        case K_PAD0_A:
                if ( s_main.focus != MAIN_FOCUS_NONE ) {
                        item = s_main.focus;
                        if ( item == MAIN_NAV_QUIT ) {
                                s_main.quitFocusVisible = qtrue;
                        }
                        MainMenu_Activate( item );
                }
                return 0;
        }
        return 0;
}

/*
===============
UI_StartMenuMusic

Plays one of music/menumusic*.ogg at random.
===============
*/
void UI_StartMenuMusic( void ) {
        int numMusicFiles;
        int selectedMusic;
        char musicFiles[256][MAX_QPATH];
        char musicCommand[MAX_QPATH];

        numMusicFiles = UI_BuildFileList("music", "ogg", "menumusic", qtrue, qfalse, qfalse, 0, musicFiles);

        if (numMusicFiles > 0) {
                selectedMusic = UI_RandomInt( numMusicFiles );
                Com_sprintf(musicCommand, sizeof(musicCommand), "music music/menumusic%s\n", musicFiles[selectedMusic]);
                trap_Cmd_ExecuteText(EXEC_APPEND, musicCommand);
        }
}

/*
===============
UI_MainMenu

The main menu only comes up when not in a game,
so make sure that the attract loop server is down
and that local cinematics are killed
===============
*/
void UI_MainMenu( void ) {
        qboolean returnToConfig;

        returnToConfig = trap_Cvar_VariableValue( "q3r_ui_return_config" ) != 0.0f;
        if ( returnToConfig ) {
                trap_Cvar_Set( "q3r_ui_return_config", "0" );
        }

        if ( uis.menuMusicCarryOver ) {
                /* started by the loading screen - let it play on */
                uis.menuMusicCarryOver = qfalse;
        } else {
                UI_StartMenuMusic();
        }

	trap_Cvar_Set( "sv_killserver", "1" );

	if( !uis.demoversion && !ui_cdkeychecked.integer ) {
		char	key[17];

		trap_GetCDKey( key, sizeof(key) );
		if( trap_VerifyCDKey( key, NULL ) == qfalse ) {
			UI_CDKeyMenu();
			return;
		}
	}

	memset( &s_main, 0 ,sizeof(mainmenu_t) );
        s_main.focus = MAIN_FOCUS_NONE;
        s_viewYaw = WS_VIEW_AZIMUTH;
        s_viewElevation = WS_VIEW_ELEVATION;
        s_viewDistance = WS_VIEW_DISTANCE;
        uis.frontendHandoff = qfalse;

        MainMenu_Prepare();

        /* The draw function paints the whole page and handles every key
         * itself; the framework only draws the cursor. */
        s_main.menu.draw = Main_MenuDraw;
        s_main.menu.key = Main_MenuKey;
        s_main.menu.fullscreen = qtrue;

        trap_Key_SetCatcher( KEYCATCH_UI );
        uis.menusp = 0;

        UI_PushMenu ( &s_main.menu );
        m_entersound = qfalse;

        {
                /* pinned states for screenshots (tools/ui_webstyle), no wizards */
                char preview[32];
                trap_Cvar_VariableStringBuffer( "ui_offlinePreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        UI_StartServerMenu( qfalse );
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_configPreview", preview, sizeof( preview ) );
                if ( !Q_stricmp( preview, "demosave" ) ) {
                        UI_DemoSaveMenu();
                        return;
                }
                if ( !Q_stricmp( preview, "garage" ) ) {
                        UI_GarageMenu();
                        return;
                }
                if ( preview[0] ) {
                        /* the setup page, then the buttons with these item indices ("2,3") */
                        char *press = preview;
                        UI_SetupMenu();
                        while ( press && *press ) {
                                if ( atoi( press ) > 0 || press != preview ) UI_WebConfigAction( 0, atoi( press ), 0 );
                                press = strchr( press, ',' );
                                if ( press ) press++;
                        }
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_driverPreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        UI_WebDriverMenu();
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_onlinePreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        UI_ArenaServersMenu();
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_schoolPreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        UI_SchoolMenu();
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_schoolOfferPreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        trap_Cvar_Set( "ui_schoolOffer", "1" );
                        UI_SchoolOfferMenu( preview );
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_demosPreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        UI_DemosMenu();
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_downloadsPreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        UI_Rally_DownloadsMenu();
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_rivalsPreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        UI_BotsMenu();
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_creditsPreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        UI_CreditMenu();
                        return;
                }
                trap_Cvar_VariableStringBuffer( "ui_mainMenuPreview", preview, sizeof( preview ) );
                if ( preview[0] ) {
                        return;
                }
        }

        /* Profile wizard — must run first. If no active profile exists, this
         * pushes the creation wizard on top of the main menu and blocks all
         * other auto-show logic until the player completes it.
         * UI_ProfileOverlay_MaybeShow and UI_LadderWizard_MaybeShow both
         * check for an active profile internally and will no-op when called
         * from here while the wizard is on screen. */
        /* a benchmark run ended, or a step of the all-presets run: back to
         * its page, without the wizards in between */
        if ( uis.activemenu == &s_main.menu && UI_Benchmark_Resume( qtrue ) ) {
                return;
        }

        UI_ProfileWizard_MaybeShow();

        UI_ProfileOverlay_MaybeShow();

        /* Q3RALLY LADDER: show offline tracking wizard for existing players
         * who update to v0.8 and have not yet registered. */
        UI_LadderWizard_MaybeShow();

        if ( returnToConfig && uis.activemenu == &s_main.menu ) {
                UI_SetupMenu();
        }
}
