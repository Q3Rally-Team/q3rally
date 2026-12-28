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
//
/*
=======================================================================

USER INTERFACE MAIN

=======================================================================
*/


#include "ui_local.h"
#include "ui_rally_config.h"
#include "ui_rally_garage.h"


/*
================
vmMain

This is the only way control passes into the module.
This must be the very first function compiled into the .qvm file
================
*/
Q_EXPORT intptr_t vmMain( int command, int arg0, int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, int arg7, int arg8, int arg9, int arg10, int arg11  ) {
	switch ( command ) {
	case UI_GETAPIVERSION:
		return UI_API_VERSION;

	case UI_INIT:
		UI_Init();
		return 0;

	case UI_SHUTDOWN:
		UI_Shutdown();
		return 0;

	case UI_KEY_EVENT:
		UI_KeyEvent( arg0, arg1 );
		return 0;

	case UI_MOUSE_EVENT:
		UI_MouseEvent( arg0, arg1 );
		return 0;

	case UI_REFRESH:
		UI_Refresh( arg0 );
		return 0;

    case UI_MOUSE_POSITION:
        UI_MouseEvent(arg0 - uis.cursorx, arg1 - uis.cursory);
        return 0;
    case UI_DRAW_CURSOR:
        if (trap_Key_GetCatcher() & KEYCATCH_UI) {
            UI_SetColor(NULL);
            UI_DrawHandlePic(uis.cursorx-16, uis.cursory-16, 32, 32, uis.cursor);
        }
        return 0;
	case UI_IS_FULLSCREEN:
		return UI_IsFullscreen();

	case UI_SET_ACTIVE_MENU:
		UI_SetActiveMenu( arg0 );
		return 0;

	case UI_CONSOLE_COMMAND:
		return UI_ConsoleCommand(arg0);

	case UI_DRAW_CONNECT_SCREEN:
		UI_DrawConnectScreen( arg0 );
		return 0;
	case UI_HASUNIQUECDKEY:				// mod authors need to observe this
// STONELANCE
//		return qtrue;  // change this to qfalse for mods!
		return qfalse;
// END
	}

	return -1;
}


/*
================
cvars
================
*/

typedef struct {
	vmCvar_t	*vmCvar;
	char		*cvarName;
	char		*defaultString;
	int			cvarFlags;
} cvarTable_t;

// STONELANCE
/*
vmCvar_t	ui_ffa_fraglimit;
vmCvar_t	ui_ffa_timelimit;

vmCvar_t	ui_tourney_fraglimit;
vmCvar_t	ui_tourney_timelimit;
*/

vmCvar_t	ui_racing_laplimit;
vmCvar_t	ui_racing_timelimit;

vmCvar_t	ui_team_racing_laplimit;
vmCvar_t	ui_team_racing_timelimit;
vmCvar_t	ui_team_racing_friendly;

vmCvar_t	ui_derby_timelimit;

vmCvar_t	ui_lcs_timelimit;

vmCvar_t	ui_dm_fraglimit;
vmCvar_t	ui_dm_timelimit;

vmCvar_t	ui_racing_tracklength;
vmCvar_t	ui_racing_trackreversed;
// END

vmCvar_t	ui_team_fraglimit;
vmCvar_t	ui_team_timelimit;
vmCvar_t	ui_team_friendly;

vmCvar_t	ui_ctf_capturelimit;
vmCvar_t	ui_ctf_timelimit;
vmCvar_t	ui_ctf_friendly;

// Q3Rally Code Start
vmCvar_t	ui_dom_capturelimit;
vmCvar_t	ui_dom_timelimit;
vmCvar_t	ui_dom_friendly;
vmCvar_t	ui_autoball_capturelimit;
vmCvar_t	ui_autoball_timelimit;
vmCvar_t	ui_autoball_friendly;
vmCvar_t	ui_autoball_balls;
vmCvar_t	ui_autoball_size;
vmCvar_t	ui_autoball_gravity;
vmCvar_t	ui_sigilLocator;
// Q3Rally Code END

vmCvar_t	ui_arenasFile;
vmCvar_t	ui_botsFile;
vmCvar_t	ui_spScores1;
vmCvar_t	ui_spScores2;
vmCvar_t	ui_spScores3;
vmCvar_t	ui_spScores4;
vmCvar_t	ui_spScores5;
vmCvar_t	ui_spAwards;
vmCvar_t	ui_spVideos;
vmCvar_t	ui_spSkill;

vmCvar_t	ui_spSelection;

vmCvar_t	ui_browserMaster;
vmCvar_t	ui_browserGameType;
vmCvar_t	ui_browserSortKey;
vmCvar_t	ui_browserShowFull;
vmCvar_t	ui_browserShowEmpty;
vmCvar_t	ui_browserOnlyHumans;

vmCvar_t	ui_brassTime;
vmCvar_t	ui_drawCrosshair;
vmCvar_t	ui_drawCrosshairNames;
vmCvar_t	ui_marks;

vmCvar_t	ui_server1;
vmCvar_t	ui_server2;
vmCvar_t	ui_server3;
vmCvar_t	ui_server4;
vmCvar_t	ui_server5;
vmCvar_t	ui_server6;
vmCvar_t	ui_server7;
vmCvar_t	ui_server8;
vmCvar_t	ui_server9;
vmCvar_t	ui_server10;
vmCvar_t	ui_server11;
vmCvar_t	ui_server12;
vmCvar_t	ui_server13;
vmCvar_t	ui_server14;
vmCvar_t	ui_server15;
vmCvar_t	ui_server16;

// STONELANCE
vmCvar_t	ui_favoritecar1;
vmCvar_t	ui_favoritecar2;
vmCvar_t	ui_favoritecar3;
vmCvar_t	ui_favoritecar4;

vmCvar_t	ui_trackReversed;


vmCvar_t	ui_metricUnits;
vmCvar_t	ui_controlMode;
vmCvar_t	ui_manualShift;
vmCvar_t	ui_transmissionMode;
vmCvar_t	ui_minSkidLength;
vmCvar_t	ui_drawRearView;
vmCvar_t	ui_checkpointArrowMode;
vmCvar_t	ui_atmosphericLevel;
vmCvar_t	ui_drawPositionSprites;
vmCvar_t	ui_engineSounds;
vmCvar_t	ui_ghostPlayback;
vmCvar_t	ui_ghostShare;
vmCvar_t	ui_useFuel;
vmCvar_t    ui_drawMinimap;
vmCvar_t	ui_controls_showDeveloper;
vmCvar_t	ui_tightCamTracking;
vmCvar_t	ui_rearViewRenderLevel;
vmCvar_t	ui_mainViewRenderLevel;
vmCvar_t	ui_mmap_size;
vmCvar_t	ui_mmap_fov;

vmCvar_t	ui_model;
vmCvar_t	ui_head;
vmCvar_t	ui_rim;
vmCvar_t	ui_plate;
vmCvar_t	ui_clUuid;
// END

vmCvar_t	ui_profileActive;
vmCvar_t	ui_countdown;
vmCvar_t	ui_profileOverlaySeen;
vmCvar_t	ui_cdkeychecked;
vmCvar_t	ui_ioq3;

// Q3RALLY DOWNLOADS START
vmCvar_t	ui_dl_state;
vmCvar_t	ui_dl_progress;
vmCvar_t	ui_dl_filename;
vmCvar_t	ui_dl_error;
vmCvar_t	ui_schoolOffer;
// Q3RALLY DOWNLOADS END

static cvarTable_t		cvarTable[] = {

	{ &ui_racing_laplimit, "ui_racing_laplimit", "3", CVAR_ARCHIVE },
	{ &ui_racing_timelimit, "ui_racing_timelimit", "0", CVAR_ARCHIVE },

	{ &ui_team_racing_laplimit, "ui_team_racing_laplimit", "3", CVAR_ARCHIVE },
	{ &ui_team_racing_timelimit, "ui_team_racing_timelimit", "0", CVAR_ARCHIVE },
	{ &ui_team_racing_friendly, "ui_team_racing_friendly",  "1", CVAR_ARCHIVE },

	{ &ui_derby_timelimit, "ui_derby_timelimit", "10", CVAR_ARCHIVE },

	{ &ui_dm_fraglimit, "ui_dm_fraglimit", "15", CVAR_ARCHIVE },
	{ &ui_dm_timelimit, "ui_dm_timelimit", "10", CVAR_ARCHIVE },

	{ &ui_team_fraglimit, "ui_team_fraglimit", "15", CVAR_ARCHIVE },
	{ &ui_team_timelimit, "ui_team_timelimit", "10", CVAR_ARCHIVE },
	{ &ui_team_friendly, "ui_team_friendly",  "1", CVAR_ARCHIVE },

	{ &ui_ctf_capturelimit, "ui_ctf_capturelimit", "8", CVAR_ARCHIVE },
	{ &ui_ctf_timelimit, "ui_ctf_timelimit", "30", CVAR_ARCHIVE },
	{ &ui_ctf_friendly, "ui_ctf_friendly",  "1", CVAR_ARCHIVE },

	{ &ui_dom_capturelimit, "ui_dom_capturelimit", "300", CVAR_ARCHIVE },
	{ &ui_dom_timelimit, "ui_dom_timelimit", "15", CVAR_ARCHIVE },
	{ &ui_dom_friendly, "ui_dom_friendly", "1", CVAR_ARCHIVE },
	{ &ui_autoball_capturelimit, "ui_autoball_capturelimit", "0", CVAR_ARCHIVE },
	{ &ui_autoball_timelimit, "ui_autoball_timelimit", "5", CVAR_ARCHIVE },
	{ &ui_autoball_friendly, "ui_autoball_friendly", "0", CVAR_ARCHIVE },
	{ &ui_autoball_balls, "ui_autoball_balls", "0", CVAR_ARCHIVE },
	{ &ui_autoball_size, "ui_autoball_size", "0", CVAR_ARCHIVE },
	{ &ui_autoball_gravity, "ui_autoball_gravity", "0", CVAR_ARCHIVE },
	{ &ui_sigilLocator, "cg_sigilLocator", "1", CVAR_ARCHIVE },

	{ &ui_racing_tracklength, "ui_racing_tracklength", "1", CVAR_ARCHIVE },
	{ &ui_racing_trackreversed, "ui_racing_trackreversed",  "0", CVAR_ARCHIVE },

	{ &ui_arenasFile, "g_arenasFile", "", CVAR_INIT|CVAR_ROM },
	{ &ui_botsFile, "g_botsFile", "", CVAR_INIT|CVAR_ROM },
	{ &ui_spScores1, "g_spScores1", "", CVAR_ARCHIVE },
	{ &ui_spScores2, "g_spScores2", "", CVAR_ARCHIVE },
	{ &ui_spScores3, "g_spScores3", "", CVAR_ARCHIVE },
	{ &ui_spScores4, "g_spScores4", "", CVAR_ARCHIVE },
	{ &ui_spScores5, "g_spScores5", "", CVAR_ARCHIVE },
	{ &ui_spAwards, "g_spAwards", "", CVAR_ARCHIVE },
	{ &ui_spVideos, "g_spVideos", "", CVAR_ARCHIVE },
	{ &ui_spSkill, "g_spSkill", "2", CVAR_ARCHIVE | CVAR_LATCH },

	{ &ui_spSelection, "ui_spSelection", "", CVAR_ROM },

	{ &ui_browserMaster, "ui_browserMaster", "0", CVAR_ARCHIVE },
	{ &ui_browserGameType, "ui_browserGameType", "0", CVAR_ARCHIVE },
	{ &ui_browserSortKey, "ui_browserSortKey", "4", CVAR_ARCHIVE },
	{ &ui_browserShowFull, "ui_browserShowFull", "1", CVAR_ARCHIVE },
	{ &ui_browserShowEmpty, "ui_browserShowEmpty", "1", CVAR_ARCHIVE },
	{ &ui_browserOnlyHumans, "ui_browserOnlyHumans", "0", CVAR_ARCHIVE },

	{ &ui_brassTime, "cg_brassTime", "2500", CVAR_ARCHIVE },
	{ &ui_drawCrosshair, "cg_drawCrosshair", "4", CVAR_ARCHIVE },
	{ &ui_drawCrosshairNames, "cg_drawCrosshairNames", "1", CVAR_ARCHIVE },
	{ &ui_marks, "cg_marks", "1", CVAR_ARCHIVE },

	{ &ui_server1, "server1", "", CVAR_ARCHIVE },
	{ &ui_server2, "server2", "", CVAR_ARCHIVE },
	{ &ui_server3, "server3", "", CVAR_ARCHIVE },
	{ &ui_server4, "server4", "", CVAR_ARCHIVE },
	{ &ui_server5, "server5", "", CVAR_ARCHIVE },
	{ &ui_server6, "server6", "", CVAR_ARCHIVE },
	{ &ui_server7, "server7", "", CVAR_ARCHIVE },
	{ &ui_server8, "server8", "", CVAR_ARCHIVE },
	{ &ui_server9, "server9", "", CVAR_ARCHIVE },
	{ &ui_server10, "server10", "", CVAR_ARCHIVE },
	{ &ui_server11, "server11", "", CVAR_ARCHIVE },
	{ &ui_server12, "server12", "", CVAR_ARCHIVE },
	{ &ui_server13, "server13", "", CVAR_ARCHIVE },
	{ &ui_server14, "server14", "", CVAR_ARCHIVE },
	{ &ui_server15, "server15", "", CVAR_ARCHIVE },
	{ &ui_server16, "server16", "", CVAR_ARCHIVE },

// STONELANCE
	{ &ui_favoritecar1, "favoritecar1", "", CVAR_ARCHIVE },
	{ &ui_favoritecar2, "favoritecar2", "", CVAR_ARCHIVE },
	{ &ui_favoritecar3, "favoritecar3", "", CVAR_ARCHIVE },
	{ &ui_favoritecar4, "favoritecar4", "", CVAR_ARCHIVE },

	{ &ui_trackReversed, "g_trackReversed", "0", CVAR_LATCH },

	{ &ui_metricUnits, "cg_metricUnits", "0", CVAR_ARCHIVE },
	{ &ui_controlMode, "cg_controlMode", "0", CVAR_ARCHIVE | CVAR_USERINFO },
	{ &ui_manualShift, "cg_manualShift", "0", CVAR_ARCHIVE | CVAR_USERINFO },
	{ &ui_transmissionMode, "cg_transmissionMode", "0", CVAR_ARCHIVE | CVAR_USERINFO },
	{ &ui_minSkidLength, "cg_minSkidLength", "12", CVAR_ARCHIVE },
	{ &ui_drawRearView, "cg_drawRearView", "0", CVAR_ARCHIVE },
	{ &ui_checkpointArrowMode, "cg_checkpointArrowMode", "2", CVAR_ARCHIVE },
	{ &ui_atmosphericLevel, "cg_atmosphericLevel", "2", CVAR_ARCHIVE },
	{ &ui_drawPositionSprites, "cg_drawPositionSprites", "1", CVAR_ARCHIVE },
        { &ui_engineSounds, "cg_engineSounds", "1", CVAR_ARCHIVE },
        { &ui_ghostPlayback, "cg_ghostPlayback", "0", CVAR_ARCHIVE },
        // sent in userinfo: the server only uploads lap ghosts of drivers who share them
        { &ui_ghostShare, "cg_ghostShare", "1", CVAR_ARCHIVE | CVAR_USERINFO },
        { &ui_useFuel, "g_useFuel", "1", CVAR_ARCHIVE | CVAR_SERVERINFO },
    { &ui_drawMinimap, "cg_drawMMap", "1", CVAR_ARCHIVE },
	{ &ui_controls_showDeveloper, "ui_controls_showDeveloper", "0", CVAR_ARCHIVE },
	{ &ui_tightCamTracking, "cg_tightCamTracking", "1", CVAR_ARCHIVE },
	{ &ui_rearViewRenderLevel, "cg_rearViewRenderLevel", "31", CVAR_ARCHIVE },
	{ &ui_mainViewRenderLevel, "cg_mainViewRenderLevel", "31", CVAR_ARCHIVE },
	{ &ui_mmap_size, "cg_mmap_size", "1.0", CVAR_ARCHIVE },
	{ &ui_mmap_fov, "cg_mmap_fov", "60", CVAR_ARCHIVE },

	{ &ui_model, "model", "alpine/red", CVAR_USERINFO|CVAR_ARCHIVE },
	{ &ui_head, "head", "classic", CVAR_USERINFO|CVAR_ARCHIVE },
	{ &ui_rim, "rim", RALLY_DEFAULT_RIM3D, CVAR_USERINFO|CVAR_ARCHIVE },
	{ &ui_plate, "plate", "usa_california", CVAR_USERINFO|CVAR_ARCHIVE },
	/* Stabiler Spieler-Identifier — wird vom Profil-System befüllt,
	 * nicht vom Spieler editierbar. CVAR_USERINFO sorgt dafür dass
	 * die Engine den Wert automatisch in den Userinfo-String einträgt. */
	{ &ui_clUuid, "cl_uuid", "", CVAR_USERINFO|CVAR_ARCHIVE },
// END

	{ &ui_profileActive, "profile_active", "", CVAR_ARCHIVE },
	{ &ui_countdown, "ui_countdown", "1", CVAR_ARCHIVE },	/* the v1.0 countdown on the main menu */
	{ &ui_schoolOffer, "ui_schoolOffer", "1", CVAR_ARCHIVE },	/* offer the driving school after the first-start wizard */
	{ &ui_profileOverlaySeen, "ui_profileOverlaySeen", "0", CVAR_TEMP },
	{ &ui_cdkeychecked, "ui_cdkeychecked", "0", CVAR_ROM },
	{ &ui_ioq3, "ui_ioq3", "1", CVAR_ROM },

	// Q3RALLY DOWNLOADS START
	// CVAR_TEMP: owned and written by the native engine, read-only from QVM side.
	// ui_dl_action is intentionally absent here - it is write-only from QVM
	// via trap_Cvar_Set() and consumed + cleared by the native download manager.
	{ &ui_dl_state,    "ui_dl_state",    "0", CVAR_TEMP },
	{ &ui_dl_progress, "ui_dl_progress", "0", CVAR_TEMP },
	{ &ui_dl_filename, "ui_dl_filename", "",  CVAR_TEMP },
	{ &ui_dl_error,    "ui_dl_error",    "",  CVAR_TEMP },
	// Q3RALLY DOWNLOADS END
};

static int cvarTableSize = ARRAY_LEN( cvarTable );


/*
=================
UI_RegisterCvars
=================
*/
void UI_RegisterCvars( void ) {
	int			i;
	cvarTable_t	*cv;

	for ( i = 0, cv = cvarTable ; i < cvarTableSize ; i++, cv++ ) {
		trap_Cvar_Register( cv->vmCvar, cv->cvarName, cv->defaultString, cv->cvarFlags );
	}
	trap_Cvar_Register( NULL, "ui_showroomSeason", "auto", CVAR_ARCHIVE );
	trap_Cvar_Register( NULL, "ui_showroomMode", "seasons", CVAR_ARCHIVE );
	trap_Cvar_Register( NULL, "ui_showroomLocation", "", CVAR_ARCHIVE );
	trap_Cvar_Register( NULL, "ui_showroomHoliday", "auto", CVAR_ARCHIVE );
	trap_Cvar_Register( NULL, "ui_showroomWinter", "1", CVAR_ARCHIVE );
	trap_Cvar_Register( NULL, "ui_showroomSnowSeconds", "180", CVAR_ARCHIVE );
	UI_Benchmark_Register();
}

/*
=================
UI_UpdateCvars
=================
*/
void UI_UpdateCvars( void ) {
	int			i;
	cvarTable_t	*cv;

	for ( i = 0, cv = cvarTable ; i < cvarTableSize ; i++, cv++ ) {
		trap_Cvar_Update( cv->vmCvar );
	}
}
