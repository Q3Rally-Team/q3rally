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
// cg_servercmds.c -- reliably sequenced text commands sent by the server
// these are processed at snapshot transition time, so there will definitely
// be a valid snapshot this frame

#include "cg_local.h"
#include "../game/profile_shared.h"
#ifdef MISSIONPACK
#include "../../ui/menudef.h"

typedef struct {
	const char *order;
	int taskNum;
} orderTask_t;

static const orderTask_t validOrders[] = {
	{ VOICECHAT_GETFLAG,						TEAMTASK_OFFENSE },
	{ VOICECHAT_OFFENSE,						TEAMTASK_OFFENSE },
	{ VOICECHAT_DEFEND,							TEAMTASK_DEFENSE },
	{ VOICECHAT_DEFENDFLAG,					TEAMTASK_DEFENSE },
	{ VOICECHAT_PATROL,							TEAMTASK_PATROL },
	{ VOICECHAT_CAMP,								TEAMTASK_CAMP },
	{ VOICECHAT_FOLLOWME,						TEAMTASK_FOLLOW },
	{ VOICECHAT_RETURNFLAG,					TEAMTASK_RETRIEVE },
	{ VOICECHAT_FOLLOWFLAGCARRIER,	TEAMTASK_ESCORT }
};

static const int numValidOrders = ARRAY_LEN(validOrders);

static int CG_ValidOrder(const char *p) {
        int i;
        for (i = 0; i < numValidOrders; i++) {
                if (Q_stricmp(p, validOrders[i].order) == 0) {
                        return validOrders[i].taskNum;
                }
        }
        return -1;
}
#endif

#define CG_PROFILE_RANK_ENTRY( name, threshold ) { name, threshold },
static const profile_rank_def_t cgProfileRanks[] = {
        PROFILE_RANK_TABLE( CG_PROFILE_RANK_ENTRY )
};
#undef CG_PROFILE_RANK_ENTRY

#define CG_PROFILE_RANK_COUNT ( sizeof( cgProfileRanks ) / sizeof( cgProfileRanks[0] ) )

static const profile_rank_def_t *CG_GetRankDef( int index ) {
        if ( index < 0 || index >= CG_PROFILE_RANK_COUNT ) {
                return NULL;
        }

        return &cgProfileRanks[index];
}

/*
=================
CG_ParseScores

=================
*/
static void CG_ParseScores( void ) {
	int		i, powerups, availableScores;

	cg.numScores = atoi( CG_Argv( 1 ) );
	if ( cg.numScores < 0 ) {
		cg.numScores = 0;
	}
	if ( cg.numScores > MAX_CLIENTS ) {
		cg.numScores = MAX_CLIENTS;
	}
	availableScores = ( trap_Argc() - 6 ) / SCOREBOARD_FIELDS_PER_CLIENT;
	if ( availableScores < 0 ) {
		availableScores = 0;
	}
	if ( cg.numScores > availableScores ) {
		CG_Printf( "^3CG_ParseScores: scoreboard says %d rows, but command contains only %d complete rows\n",
			cg.numScores, availableScores );
		cg.numScores = availableScores;
	}

	cg.teamScores[0] = atoi( CG_Argv( 2 ) );
	cg.teamScores[1] = atoi( CG_Argv( 3 ) );
// Q3Rally Code Start
	cg.teamScores[2] = atoi( CG_Argv( 4 ) );
	cg.teamScores[3] = atoi( CG_Argv( 5 ) );
// END

	memset( cg.scores, 0, sizeof( cg.scores ) );
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		cg.scores[i].integrity = -1;
	}
	for ( i = 0 ; i < cg.numScores ; i++ ) {
//
// Current server command format: SCOREBOARD_FIELDS_PER_CLIENT fields per player.
cg.scores[i].client = atoi( CG_Argv( i * SCOREBOARD_FIELDS_PER_CLIENT + 6 ) );
cg.scores[i].score = atoi( CG_Argv( i * SCOREBOARD_FIELDS_PER_CLIENT + 7 ) );
cg.scores[i].ping = atoi( CG_Argv( i * SCOREBOARD_FIELDS_PER_CLIENT + 8 ) );
cg.scores[i].time = atoi( CG_Argv( i * SCOREBOARD_FIELDS_PER_CLIENT + 9 ) );
cg.scores[i].scoreFlags = atoi( CG_Argv( i * SCOREBOARD_FIELDS_PER_CLIENT + 10 ) );
powerups = atoi( CG_Argv( i * SCOREBOARD_FIELDS_PER_CLIENT + 11 ) );
cg.scores[i].accuracy = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 12));
cg.scores[i].impressiveCount = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 13));
cg.scores[i].impressiveTelefragCount = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 14));
cg.scores[i].excellentCount = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 15));
cg.scores[i].guantletCount = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 16));
cg.scores[i].defendCount = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 17));
cg.scores[i].assistCount = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 18));
cg.scores[i].perfect = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 19));
cg.scores[i].captures = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 20));
// END
// Extended combat and KOTH statistics.
cg.scores[i].damageDealt = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 21));
cg.scores[i].damageTaken = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 22));
cg.scores[i].position = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 23));
cg.scores[i].kothHillKills = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 24));
cg.scores[i].kothContestTimeMs = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 25));
cg.scores[i].rankTier = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 26));
cg.scores[i].kothTeamHoldTimeMs = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 27));
cg.scores[i].kothHoldTimeMs = atoi(CG_Argv(i * SCOREBOARD_FIELDS_PER_CLIENT + 28));
// END

		if ( cg.scores[i].client < 0 || cg.scores[i].client >= MAX_CLIENTS ) {
			CG_Printf( "^3CG_ParseScores: dropping row %d with invalid client %d\n",
				i, cg.scores[i].client );
			cg.numScores = i;
			break;
		}
		cgs.clientinfo[ cg.scores[i].client ].score = cg.scores[i].score;
		cgs.clientinfo[ cg.scores[i].client ].powerups = powerups;
		// Q3Rally Code Start
		cgs.clientinfo[ cg.scores[i].client ].position = cg.scores[i].position;
		// END

		cg.scores[i].team = cgs.clientinfo[cg.scores[i].client].team;
	}

	// Q3Rally Code Start
	/* Zero out unused score slots so stale data is never displayed.
	   Do NOT write back into cgs.clientinfo here: client==-1 gets clamped to 0,
	   which would silently zero out client 0's cached score/position/powerups on
	   every score packet even when client 0 is a real, active player. */
	for ( ; i < MAX_CLIENTS ; i++ ) {
		cg.scores[i].client = -1;
		cg.scores[i].score = 0;
		cg.scores[i].ping = 0;
		cg.scores[i].time = 0;
		cg.scores[i].scoreFlags = -1;
		cg.scores[i].integrity = -1;
		cg.scores[i].position = -1;
		cg.scores[i].rankTier = -1;
	}
	// END

#ifdef MISSIONPACK
	CG_SetScoreSelection(NULL);
#endif

	CG_ModernHUD_CombatScores();	/* the combat end screen's minutes */
}

/* "abStats <count> (<client> <goals> <assists> <saves> <shots> <demos> <bestShotKmh>)*" */
static void CG_ParseAutoballStats( void ) {
	int count, i, clientNum, scoreIndex, base;

	if ( trap_Argc() < 2 ) return;
	count = atoi( CG_Argv( 1 ) );
	if ( count < 0 ) return;
	if ( count > ( trap_Argc() - 2 ) / 7 ) {
		count = ( trap_Argc() - 2 ) / 7;
	}
	for ( i = 0; i < count; i++ ) {
		base = i * 7 + 2;
		clientNum = atoi( CG_Argv( base ) );
		if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) continue;
		for ( scoreIndex = 0; scoreIndex < cg.numScores; scoreIndex++ ) {
			score_t *score = &cg.scores[scoreIndex];
			if ( score->client != clientNum ) continue;
			score->autoballGoals = atoi( CG_Argv( base + 1 ) );
			score->autoballAssists = atoi( CG_Argv( base + 2 ) );
			score->autoballSaves = atoi( CG_Argv( base + 3 ) );
			score->autoballShots = atoi( CG_Argv( base + 4 ) );
			score->autoballDemos = atoi( CG_Argv( base + 5 ) );
			score->autoballBestShot = atoi( CG_Argv( base + 6 ) );
			break;
		}
	}
}

static void CG_ParseDerbyIntegrity( void ) {
	int count, i, clientNum, integrity, scoreIndex;

	if ( trap_Argc() < 2 ) return;
	count = atoi( CG_Argv( 1 ) );
	if ( count < 0 ) return;
	if ( count > ( trap_Argc() - 2 ) / 2 ) {
		count = ( trap_Argc() - 2 ) / 2;
	}

	for ( i = 0; i < count; i++ ) {
		clientNum = atoi( CG_Argv( i * 2 + 2 ) );
		integrity = atoi( CG_Argv( i * 2 + 3 ) );
		if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) continue;
		if ( integrity < 0 ) integrity = 0;
		if ( integrity > 100 ) integrity = 100;

		for ( scoreIndex = 0; scoreIndex < cg.numScores; scoreIndex++ ) {
			if ( cg.scores[scoreIndex].client == clientNum ) {
				cg.scores[scoreIndex].integrity = integrity;
				break;
			}
		}
	}
}

/*
=================
CG_ParseTeamInfo

=================
*/
static void CG_ParseTeamInfo( void ) {
	int		i;
	int		client;

	numSortedTeamPlayers = atoi( CG_Argv( 1 ) );
	if( numSortedTeamPlayers < 0 || numSortedTeamPlayers > TEAM_MAXOVERLAY )
	{
		CG_Error( "CG_ParseTeamInfo: numSortedTeamPlayers out of range (%d)",
				numSortedTeamPlayers );
		return;
	}

	for ( i = 0 ; i < numSortedTeamPlayers ; i++ ) {
		client = atoi( CG_Argv( i * 6 + 2 ) );
		if( client < 0 || client >= MAX_CLIENTS )
		{
		  CG_Error( "CG_ParseTeamInfo: bad client number: %d", client );
		  return;
		}

		sortedTeamPlayers[i] = client;

		cgs.clientinfo[ client ].location = atoi( CG_Argv( i * 6 + 3 ) );
		cgs.clientinfo[ client ].health = atoi( CG_Argv( i * 6 + 4 ) );
		cgs.clientinfo[ client ].armor = atoi( CG_Argv( i * 6 + 5 ) );
		cgs.clientinfo[ client ].curWeapon = atoi( CG_Argv( i * 6 + 6 ) );
		cgs.clientinfo[ client ].powerups = atoi( CG_Argv( i * 6 + 7 ) );
	}
}


/*
================
CG_ParseServerinfo

This is called explicitly when the gamestate is first received,
and whenever the server updates any serverinfo flagged cvars
================
*/
void CG_ParseServerinfo( void ) {
	const char	*info;
	const char	*sysinfo;
	const char	*tutorial;
	char	*mapname;

	info = CG_ConfigString( CS_SERVERINFO );
	// vehicle physics params are in SYSTEMINFO (too large for the 1024-byte SERVERINFO string)
	sysinfo = CG_ConfigString( CS_SYSTEMINFO );
	cgs.gametype = atoi( Info_ValueForKey( info, "g_gametype" ) );
	trap_Cvar_Set("g_gametype", va("%i", cgs.gametype));
	cgs.dmflags = atoi( Info_ValueForKey( info, "dmflags" ) );
	cgs.teamflags = atoi( Info_ValueForKey( info, "teamflags" ) );
	cgs.fraglimit = atoi( Info_ValueForKey( info, "fraglimit" ) );
// Q3Rally Code Start
	cgs.laplimit = atoi( Info_ValueForKey( info, "laplimit" ) );
// END
	cgs.capturelimit = atoi( Info_ValueForKey( info, "capturelimit" ) );
	cgs.timelimit = atoi( Info_ValueForKey( info, "timelimit" ) );
	cgs.maxclients = atoi( Info_ValueForKey( info, "sv_maxclients" ) );
	mapname = Info_ValueForKey( info, "mapname" );
	Com_sprintf( cgs.mapname, sizeof( cgs.mapname ), "maps/%s.bsp", mapname );
	Q_strncpyz( cgs.redTeam, Info_ValueForKey( info, "g_redTeam" ), sizeof(cgs.redTeam) );
	trap_Cvar_Set("g_redTeam", cgs.redTeam);
	Q_strncpyz( cgs.blueTeam, Info_ValueForKey( info, "g_blueTeam" ), sizeof(cgs.blueTeam) );
	trap_Cvar_Set("g_blueTeam", cgs.blueTeam);
	cgs.eliminationWeapons = atoi( Info_ValueForKey( info, "g_eliminationWeapons" ) );
	tutorial = Info_ValueForKey( info, "g_tutorial" );
	/* If serverinfo runs out of room, keep the state learned from a tutorial card. */
	if ( *tutorial ) cgs.tutorial = atoi( tutorial ) ? qtrue : qfalse;

	cgs.car_spring = atof( Info_ValueForKey( sysinfo, "car_spring" ) );
	if ( cgs.car_spring <= 0.0f ) {
		cgs.car_spring = 120.0f;
	}

	cgs.car_shock_up = atof( Info_ValueForKey( sysinfo, "car_shock_up" ) );
	if ( cgs.car_shock_up <= 0.0f ) {
		cgs.car_shock_up = 12.0f;
	}

	cgs.car_shock_down = atof( Info_ValueForKey( sysinfo, "car_shock_down" ) );
	if ( cgs.car_shock_down <= 0.0f ) {
		cgs.car_shock_down = 11.0f;
	}

	cgs.car_swaybar = atof( Info_ValueForKey( sysinfo, "car_swaybar" ) );
	if ( cgs.car_swaybar <= 0.0f ) {
		cgs.car_swaybar = 20.0f;
	}

	cgs.car_wheel = atof( Info_ValueForKey( sysinfo, "car_wheel" ) );
	if ( cgs.car_wheel <= 0.0f ) {
		cgs.car_wheel = 2400.0f;
	}

	cgs.car_wheel_damp = atof( Info_ValueForKey( sysinfo, "car_wheel_damp" ) );
	if ( cgs.car_wheel_damp <= 0.0f ) {
		cgs.car_wheel_damp = 140.0f;
	}

	cgs.car_frontweight_dist = atof( Info_ValueForKey( sysinfo, "car_frontweight_dist" ) );
	if ( cgs.car_frontweight_dist <= 0.0f || cgs.car_frontweight_dist >= 1.0f ) {
		cgs.car_frontweight_dist = 0.5f;
	}

	cgs.car_IT_xScale = atof( Info_ValueForKey( sysinfo, "car_IT_xScale" ) );
	if ( cgs.car_IT_xScale <= 0.0f ) {
		cgs.car_IT_xScale = 1.0f;
	}

	cgs.car_IT_yScale = atof( Info_ValueForKey( sysinfo, "car_IT_yScale" ) );
	if ( cgs.car_IT_yScale <= 0.0f ) {
		cgs.car_IT_yScale = 1.0f;
	}

	cgs.car_IT_zScale = atof( Info_ValueForKey( sysinfo, "car_IT_zScale" ) );
	if ( cgs.car_IT_zScale <= 0.0f ) {
		cgs.car_IT_zScale = 1.0f;
	}

	cgs.car_body_elasticity = atof( Info_ValueForKey( sysinfo, "car_body_elasticity" ) );
	if ( cgs.car_body_elasticity <= 0.0f ) {
		cgs.car_body_elasticity = 0.05f;
	}

	cgs.car_air_cof = atof( Info_ValueForKey( sysinfo, "car_air_cof" ) );
	if ( cgs.car_air_cof <= 0.0f ) {
		cgs.car_air_cof = 0.31f;
	}

	cgs.car_air_frac_to_df = atof( Info_ValueForKey( sysinfo, "car_air_frac_to_df" ) );
	if ( cgs.car_air_frac_to_df <= 0.0f ) {
		cgs.car_air_frac_to_df = 0.5f;
	}

	cgs.car_friction_scale = atof( Info_ValueForKey( sysinfo, "car_friction_scale" ) );
	if ( cgs.car_friction_scale <= 0.0f ) {
		cgs.car_friction_scale = 1.1f;
	}
}

/*
==================
CG_ParseWarmup
==================
*/
static void CG_ParseWarmup( void ) {
	const char	*info;
	int			warmup;

	info = CG_ConfigString( CS_WARMUP );

	warmup = atoi( info );
	cg.warmupCount = -1;

	if ( warmup == 0 && cg.warmup ) {

	} else if ( warmup > 0 && cg.warmup <= 0 ) {
#ifdef MISSIONPACK
		if (cgs.gametype >= GT_CTF && cgs.gametype <= GT_HARVESTER) {
			trap_S_StartLocalSound( cgs.media.countPrepareTeamSound, CHAN_ANNOUNCER );
		} else
#endif
		{
			trap_S_StartLocalSound( cgs.media.countPrepareSound, CHAN_ANNOUNCER );
		}
	}

	cg.warmup = warmup;
}

/*
===================
CG_ParseSigilStatus
===================
*/
static void CG_ParseSigilStatus( void ) {
	const char *str;
	int i;

	str = CG_ConfigString( CS_SIGILSTATUS );

	for ( i = 0; i < MAX_SIGILS; i++ ) {
		if ( str[i] == 0 ) {
			break;
		}
		cgs.sigil[i] = str[i] - '0';
	}
	for (/**/; i < MAX_SIGILS; i++ ) {
		cgs.sigil[i] = SIGIL_NONE;
	}
}

// Q3Rally Code Start - KOTH
static qboolean CG_ParseNextKothInt( const char **cursor, int *out ) {
	char *endptr;
	long value;

	if ( !cursor || !*cursor || !out ) {
		return qfalse;
	}

	while ( **cursor == ' ' ) {
		( *cursor )++;
	}

	if ( **cursor == '\0' ) {
		return qfalse;
	}

	value = strtol( *cursor, &endptr, 10 );
	if ( endptr == *cursor ) {
		return qfalse;
	}

	*out = (int)value;
	*cursor = endptr;
	return qtrue;
}

static qboolean CG_ParseNextKothFloat( const char **cursor, float *out ) {
	char *endptr;
	double value;

	if ( !cursor || !*cursor || !out ) {
		return qfalse;
	}

	while ( **cursor == ' ' ) {
		( *cursor )++;
	}

	if ( **cursor == '\0' ) {
		return qfalse;
	}

	value = strtod( *cursor, &endptr );
	if ( endptr == *cursor ) {
		return qfalse;
	}

	*out = (float)value;
	*cursor = endptr;
	return qtrue;
}

static void CG_ParseKothStatus( void ) {
	const char *str;
	const char *cursor;
	int owner;
	int contested;
	int capturePct;
	float hillX, hillY, hillZ, hillRadius;
	float halfX, halfY;
	int capturer, presence;
	qboolean haveHillOrigin;
	qboolean haveHillRadius;
	int oldOwner;
	int oldContested;
	int localTeam;
	qboolean hadSnapshot;

	hadSnapshot = ( cg.snap != NULL );
	oldOwner = cgs.kothOwner;
	oldContested = cgs.kothContested;
	localTeam = TEAM_FREE;
	if ( hadSnapshot ) {
		localTeam = cg.snap->ps.persistant[PERS_TEAM];
	}

	str = CG_ConfigString( CS_KOTHSTATUS );
	cursor = str;
	if ( !CG_ParseNextKothInt( &cursor, &owner ) ) {
		return;
	}
	if ( !CG_ParseNextKothInt( &cursor, &contested ) ) {
		return;
	}
	if ( !CG_ParseNextKothInt( &cursor, &capturePct ) ) {
		return;
	}

	cgs.kothOwner = owner;
	cgs.kothContested = contested;
	cgs.kothCapturePct = capturePct;

	/* Optional hill origin payload: "owner contested pct x y z" */
	cgs.kothHillOriginValid = qfalse;
	haveHillOrigin = CG_ParseNextKothFloat( &cursor, &hillX ) &&
		CG_ParseNextKothFloat( &cursor, &hillY ) &&
		CG_ParseNextKothFloat( &cursor, &hillZ );
	if ( haveHillOrigin ) {
		cgs.kothHillOrigin[0] = hillX;
		cgs.kothHillOrigin[1] = hillY;
		cgs.kothHillOrigin[2] = hillZ;
		cgs.kothHillOriginValid = qtrue;

		haveHillRadius = CG_ParseNextKothFloat( &cursor, &hillRadius );
		if ( haveHillRadius ) {
			cgs.kothHillRadius = hillRadius;
		}
	}
	/* Optional: capturing team and half extents of the zone (newer servers) */
	cgs.kothCapturingTeam = TEAM_FREE;
	if ( CG_ParseNextKothInt( &cursor, &capturer ) ) {
		cgs.kothCapturingTeam = capturer;
		if ( CG_ParseNextKothFloat( &cursor, &halfX ) && CG_ParseNextKothFloat( &cursor, &halfY ) ) {
			cgs.kothHillHalf[0] = halfX;
			cgs.kothHillHalf[1] = halfY;
		}
	}
	/* Optional: the players of each team on the hill */
	cgs.kothPresence[0] = cgs.kothPresence[1] = -1;
	if ( CG_ParseNextKothInt( &cursor, &presence ) ) {
		cgs.kothPresence[0] = presence;
		if ( CG_ParseNextKothInt( &cursor, &presence ) ) cgs.kothPresence[1] = presence;
		else cgs.kothPresence[0] = -1;
	}
	if ( cg.kothStatusInitialized && oldOwner != cgs.kothOwner ) {
		cg.kothOwnerChangeTime = cg.time;	/* crown hop, also for spectators */
	}
	if ( cgs.kothHillRadius <= 0.0f ) {
		cgs.kothHillRadius = 128.0f;	/* safe fallback */
	}

	if ( !cg.kothStatusInitialized ) {
		cg.kothStatusInitialized = qtrue;
		cg.kothLastOwner = cgs.kothOwner;
		cg.kothLastContested = cgs.kothContested;
		return;
	}

	if ( !hadSnapshot || localTeam == TEAM_SPECTATOR ) {
		cg.kothLastOwner = cgs.kothOwner;
		cg.kothLastContested = cgs.kothContested;
		return;
	}

	if ( !oldContested && cgs.kothContested ) {
		trap_S_StartLocalSound( cgs.media.takenOpponentSound, CHAN_ANNOUNCER );
	}

	if ( oldContested && !cgs.kothContested ) {
		trap_S_StartLocalSound( cgs.media.returnYourTeamSound, CHAN_ANNOUNCER );
	}

	if ( oldOwner != cgs.kothOwner ) {
		if ( cgs.kothOwner != TEAM_FREE ) {
			trap_S_StartLocalSound( cgs.media.captureOpponentSound, CHAN_ANNOUNCER );
			if ( oldOwner == localTeam ) {
				cg.kothLossFlashUntil = cg.time + 600;
			}
		}
	}

	cg.kothLastOwner = cgs.kothOwner;
	cg.kothLastContested = cgs.kothContested;
}
// Q3Rally Code END - KOTH

/*
===============================================================
CG_SetConfigValues

Called on load to set the initial values from configure strings
===============================================================
*/
void CG_SetConfigValues( void ) {
	const char *s;

	cgs.scores1 = atoi( CG_ConfigString( CS_SCORES1 ) );
	cgs.scores2 = atoi( CG_ConfigString( CS_SCORES2 ) );
// Q3Rally Code Start
cgs.scores3 = atoi( CG_ConfigString( CS_SCORES3 ) );
cgs.scores4 = atoi( CG_ConfigString( CS_SCORES4 ) );
// END
cgs.levelStartTime = atoi( CG_ConfigString( CS_LEVEL_START_TIME ) );
CG_ParseTrackLength( CG_ConfigString( CS_TRACKLENGTH ) );
// Q3Rally Code Start - Intro Camera
CG_IntroCam_ParseConfigstring();
// Q3Rally Code END
if( cgs.gametype == GT_CTF ) {
		s = CG_ConfigString( CS_FLAGSTATUS );
		cgs.redflag = s[0] - '0';
		cgs.blueflag = s[1] - '0';
	}
	else if ( cgs.gametype == GT_CTF4 ) {
		s = CG_ConfigString( CS_FLAGSTATUS );
		cgs.redflag = s[0] - '0';
		cgs.blueflag = s[1] - '0';
		cgs.greenflag = s[2] - '0';
		cgs.yellowflag = s[3] - '0';
	}

	else if ( cgs.gametype == GT_DOMINATION ) {
		CG_ParseSigilStatus();
	}
	// Q3Rally Code Start - KOTH
	else if ( cgs.gametype == GT_KOTH ) {
		CG_ParseKothStatus();
	}
	// Q3Rally Code END - KOTH
	else if ( cgs.gametype == GT_AUTOBALL ) {
		CG_ParseAutoballStatus();
	}
	else if ( cgs.gametype == GT_HOTPOTATO ) {
		CG_ParseHotPotatoStatus();
	}
	CG_Replay_Parse();

#ifdef MISSIONPACK
	else if( cgs.gametype == GT_1FCTF ) {
		s = CG_ConfigString( CS_FLAGSTATUS );
		cgs.flagStatus = s[0] - '0';
	}
#endif
	cg.warmup = atoi( CG_ConfigString( CS_WARMUP ) );
}

/*
=====================
CG_ShaderStateChanged
=====================
*/
void CG_ShaderStateChanged(void) {
	char originalShader[MAX_QPATH];
	char newShader[MAX_QPATH];
	char timeOffset[16];
	const char *o;
	char *n,*t;

	o = CG_ConfigString( CS_SHADERSTATE );
	while (o && *o) {
		n = strstr(o, "=");
		if (n && *n) {
			Q_strncpyz(originalShader, o, n-o+1);
			n++;
			t = strstr(n, ":");
			if (t && *t) {
				Q_strncpyz(newShader, n, t-n+1);
			} else {
				break;
			}
			t++;
			o = strstr(t, "@");
			if (o) {
				Q_strncpyz(timeOffset, t, o-t+1);
				o++;
				trap_R_RemapShader( originalShader, newShader, timeOffset );
			}
		} else {
			break;
		}
	}
}

/*
================
CG_ConfigStringModified

================
*/
static void CG_ConfigStringModified( void ) {
	const char	*str;
	int		num;

	num = atoi( CG_Argv( 1 ) );

	// get the gamestate from the client system, which will have the
	// new configstring already integrated
	trap_GetGameState( &cgs.gameState );

	// look up the individual string that was modified
	str = CG_ConfigString( num );

	// do something with it if necessary
	if ( num == CS_MUSIC ) {
		CG_StartMusic();
	} else if ( num == CS_SERVERINFO ) {
		CG_ParseServerinfo();
	} else if ( num == CS_WARMUP ) {
		CG_ParseWarmup();
	} else if ( num == CS_SCORES1 ) {
		cgs.scores1 = atoi( str );
	} else if ( num == CS_SCORES2 ) {
		cgs.scores2 = atoi( str );
// Q3Rally Code Start
	} else if ( num == CS_SCORES3 ) {
		cgs.scores3 = atoi( str );
	} else if ( num == CS_SCORES4 ) {
		cgs.scores4 = atoi( str );
// END
	} else if ( num == CS_TRACKLENGTH ) {
		CG_ParseTrackLength( str );
	} else if ( num == CS_LEVEL_START_TIME ) {
		cgs.levelStartTime = atoi( str );
	} else if ( num == CS_VOTE_TIME ) {
		cgs.voteTime = atoi( str );
		cgs.voteModified = qtrue;
	} else if ( num == CS_VOTE_YES ) {
		cgs.voteYes = atoi( str );
		cgs.voteModified = qtrue;
	} else if ( num == CS_VOTE_NO ) {
		cgs.voteNo = atoi( str );
		cgs.voteModified = qtrue;
	} else if ( num == CS_VOTE_STRING ) {
		Q_strncpyz( cgs.voteString, str, sizeof( cgs.voteString ) );
#ifdef MISSIONPACK
		trap_S_StartLocalSound( cgs.media.voteNow, CHAN_ANNOUNCER );
#endif //MISSIONPACK
	} else if ( num >= CS_TEAMVOTE_TIME && num <= CS_TEAMVOTE_TIME + 1) {
		cgs.teamVoteTime[num-CS_TEAMVOTE_TIME] = atoi( str );
		cgs.teamVoteModified[num-CS_TEAMVOTE_TIME] = qtrue;
	} else if ( num >= CS_TEAMVOTE_YES && num <= CS_TEAMVOTE_YES + 1) {
		cgs.teamVoteYes[num-CS_TEAMVOTE_YES] = atoi( str );
		cgs.teamVoteModified[num-CS_TEAMVOTE_YES] = qtrue;
	} else if ( num >= CS_TEAMVOTE_NO && num <= CS_TEAMVOTE_NO + 1) {
		cgs.teamVoteNo[num-CS_TEAMVOTE_NO] = atoi( str );
		cgs.teamVoteModified[num-CS_TEAMVOTE_NO] = qtrue;
	} else if ( num >= CS_TEAMVOTE_STRING && num <= CS_TEAMVOTE_STRING + 1) {
		Q_strncpyz( cgs.teamVoteString[num-CS_TEAMVOTE_STRING], str, sizeof( cgs.teamVoteString[0] ) );
#ifdef MISSIONPACK
		trap_S_StartLocalSound( cgs.media.voteNow, CHAN_ANNOUNCER );
#endif
	} else if ( num == CS_INTERMISSION ) {
		cg.intermissionStarted = atoi( str );
	} else if ( num >= CS_MODELS && num < CS_MODELS+MAX_MODELS ) {
		cgs.gameModels[ num-CS_MODELS ] = trap_R_RegisterModel( str );
	} else if ( num >= CS_SOUNDS && num < CS_SOUNDS+MAX_SOUNDS ) {
		if ( str[0] != '*' ) {	// player specific sounds don't register here
			cgs.gameSounds[ num-CS_SOUNDS] = trap_S_RegisterSound( str, qfalse );
		}
	} else if ( num >= CS_PLAYERS && num < CS_PLAYERS+MAX_CLIENTS ) {
		CG_NewClientInfo( num - CS_PLAYERS );
		CG_BuildSpectatorString();
	} else if ( num == CS_FLAGSTATUS ) {
		if( cgs.gametype == GT_CTF ) {
			// format is rb where its red/blue, 0 is at base, 1 is taken, 2 is dropped
			cgs.redflag = str[0] - '0';
			cgs.blueflag = str[1] - '0';
		} else if ( cgs.gametype == GT_CTF4 ) {
			cgs.redflag = str[0] - '0';
			cgs.blueflag = str[1] - '0';
			cgs.greenflag = str[2] - '0';
			cgs.yellowflag = str[3] - '0';
		}
#ifdef MISSIONPACK
		else if( cgs.gametype == GT_1FCTF ) {
			cgs.flagStatus = str[0] - '0';
		}
#endif
	}
	else if ( num == CS_SIGILSTATUS ) {
		if( cgs.gametype == GT_DOMINATION ) {
			CG_ParseSigilStatus();
		}
	}
	// Q3Rally Code Start - KOTH
	else if ( num == CS_KOTHSTATUS ) {
		if ( cgs.gametype == GT_KOTH ) {
			CG_ParseKothStatus();
		} else if ( cgs.gametype == GT_AUTOBALL ) {
			/* CS_AUTOBALLSTATUS shares this slot */
			CG_ParseAutoballStatus();
		} else if ( cgs.gametype == GT_HOTPOTATO ) {
			CG_ParseHotPotatoStatus();	/* and CS_HOTPOTATO */
		}
	}
	// Q3Rally Code END - KOTH
	// Q3Rally Code Start - Intro Camera
	else if ( num == CS_INTRO_ROUTE ) {
		CG_IntroCam_ParseConfigstring();
	}
	else if ( num == CS_WEATHER ) {
		CG_WeatherConfigStringModified();
	}
	else if ( num == CS_WEATHERNEXT ) {
		CG_WeatherNextModified();
	}
	else if ( num == CS_REPLAY ) {
		CG_Replay_Parse();
	}
	// Q3Rally Code END - Intro Camera
	else if ( num == CS_SHADERSTATE ) {
		CG_ShaderStateChanged();
	}
		
}


/*
=======================
CG_AddToTeamChat

=======================
*/
static void CG_AddToTeamChat( const char *str ) {
	int len = 0;
	char *p, *ls;
	int lastcolor;
	int chatHeight;

	if (cg_teamChatHeight.integer < TEAMCHAT_HEIGHT) {
		chatHeight = cg_teamChatHeight.integer;
	} else {
		chatHeight = TEAMCHAT_HEIGHT;
	}

	if (chatHeight <= 0 || cg_teamChatTime.integer <= 0) {
		// team chat disabled, dump into normal chat
		cgs.teamChatPos = cgs.teamLastChatPos = 0;
		return;
	}



	p = cgs.teamChatMsgs[cgs.teamChatPos % chatHeight];
	*p = 0;

	lastcolor = '7';

	ls = NULL;
	while (*str) {
		if (len > TEAMCHAT_WIDTH - 1) {
			if (ls) {
				str -= (p - ls);
				str++;
				p -= (p - ls);
			}
			*p = 0;

			cgs.teamChatMsgTimes[cgs.teamChatPos % chatHeight] = cg.time;

			cgs.teamChatPos++;
			p = cgs.teamChatMsgs[cgs.teamChatPos % chatHeight];
			*p = 0;
			*p++ = Q_COLOR_ESCAPE;
			*p++ = lastcolor;
			len = 0;
			ls = NULL;
		}

		if ( Q_IsColorString( str ) ) {
			*p++ = *str++;
			lastcolor = *str;
			*p++ = *str++;
			continue;
		}
		if (*str == ' ') {
			ls = p;
		}
		*p++ = *str++;
		len++;
	}
	*p = 0;

	cgs.teamChatMsgTimes[cgs.teamChatPos % chatHeight] = cg.time;
	cgs.teamChatPos++;

	if (cgs.teamChatPos - cgs.teamLastChatPos > chatHeight)
		cgs.teamLastChatPos = cgs.teamChatPos - chatHeight;
}

/*
===============
CG_MapRestart

The server has issued a map_restart, so the next snapshot
is completely new and should not be interpolated to.

A tournement restart will clear everything, but doesn't
require a reload of all the media
===============
*/
/* A new heat of a Drag match: per-car race state from the last heat goes. */
static void CG_DragNewHeat( void ) {
	centity_t *cent;
	int i;
	cg.countDownPrint[0] = '\0';
	cg.countDownEnd = 0;
	CG_ResetDragStartSounds();
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		cent = &cg_entities[i];
		cent->finishRaceTime = 0;
		cent->startRaceTime = 0;
		cent->currentPosition = 0;
		cent->dragPhase = DRAG_WAITING;
		cent->dragCountdownTime = 0;
		cent->dragGreenTime = 0;
		cent->dragLaunchTime = 0;
		cent->dragFinishTime = 0;
		cent->dragTrapSpeed = 0;
	}
}

static void CG_MapRestart( void ) {
// Q3Rally Code Start
	int			i;
	centity_t	*cent;
// END

	if ( cg_showmiss.integer ) {
		CG_Printf( "CG_MapRestart\n" );
	}

	CG_InitLocalEntities();
	CG_InitMarkPolys();
	CG_ClearParticles ();

	// make sure end-of-round announcer state does not leak into the next round
	cg.fraglimitWarnings = 0;
	cg.timelimitWarnings = 0;
	cgs.scores1 = SCORE_NOT_PRESENT;
	cgs.scores2 = SCORE_NOT_PRESENT;
	cgs.scores3 = SCORE_NOT_PRESENT;
	cgs.scores4 = SCORE_NOT_PRESENT;
	// Immediately reload scores from configstrings.  The server only transmits
	// configstring updates when the value *changes*, so if CS_SCORES3/4 were
	// already "0" from the previous round they will not be re-sent and
	// scores3/4 would stay at SCORE_NOT_PRESENT (-9999) until the first
	// capture event.
	CG_SetConfigValues();
	cg.intermissionStarted = qfalse;
	cg.levelShot = qfalse;
	cg.hudToastQueueCount = 0;
	cg.soundBufferIn = 0;
	cg.soundBufferOut = 0;
	cg.soundTime = 0;
	cg.countDownPrint[0] = '\0';
	cg.countDownEnd = 0;
	CG_ResetDragStartSounds();
	memset( cg.soundBuffer, 0, sizeof( cg.soundBuffer ) );
	memset( cg.hudToastQueue, 0, sizeof( cg.hudToastQueue ) );

	cgs.voteTime = 0;

        cg.mapRestart = qtrue;
        CG_ResetElimination();

	cg.ghostRecordingActive = qfalse;
	cg.ghostRecording.valid = qfalse;
	cg.ghostPlayback.valid = qfalse;
        cg.personalGhostAvailable = qfalse;
        cg.personalGhostBestTime = 0;
        cg.personalGhostVehicle[0] = '\0';
        cg.personalGhostPath[0] = '\0';

	CG_StartMusic();

	trap_S_ClearLoopingSounds(qtrue);

	// we really should clear more parts of cg here and stop sounds

// Q3Rally Code Start
	// play the "fight" sound if this is a restart without warmup
/*
	if ( cg.warmup == 0 && cgs.gametype == GT_TOURNAMENT) {
		trap_S_StartLocalSound( cgs.media.countFightSound, CHAN_ANNOUNCER );
		CG_CenterPrint( "FIGHT!", 120, GIANTCHAR_WIDTH*2 );
	}
*/

	for(i = 0; i < MAX_CLIENTS; i++){
		cent = &cg_entities[i];
		if (!cent) continue;

		cent->currentLap = 0;
		cent->bestLapTime = 0;
		cent->bestLap = 0;
		cent->currentPosition = 0;
		cent->finishRaceTime = 0;
		cent->startRaceTime = 0;
		cent->startLapTime = 0;
		cent->lastStartLapTime = 0;
		cent->dragPhase = DRAG_WAITING;
		cent->dragCountdownTime = 0;
		cent->dragGreenTime = 0;
		cent->dragLaunchTime = 0;
		cent->dragFinishTime = 0;
		cent->dragTrapSpeed = 0;
	}
	memset( &cgs.dragMatch, 0, sizeof( cgs.dragMatch ) );
	CG_DragLogReset( &cgs.dragLog );
// END

#ifdef MISSIONPACK
	if (cg_singlePlayerActive.integer) {
		trap_Cvar_Set("ui_matchStartTime", va("%i", cg.time));
		if (cg_recordSPDemo.integer && *cg_recordSPDemoName.string) {
			trap_SendConsoleCommand(va("set g_synchronousclients 1 ; record %s \n", cg_recordSPDemoName.string));
		}
	}
#endif
// Q3Rally Code Start
//	trap_Cvar_Set("cg_thirdPerson", "0");
// END
}

#ifdef MISSIONPACK

#define MAX_VOICEFILESIZE	16384
#define MAX_VOICEFILES		8
#define MAX_VOICECHATS		64
#define MAX_VOICESOUNDS		64
#define MAX_CHATSIZE		64
#define MAX_HEADMODELS		64

typedef struct voiceChat_s
{
	char id[64];
	int numSounds;
	sfxHandle_t sounds[MAX_VOICESOUNDS];
	char chats[MAX_VOICESOUNDS][MAX_CHATSIZE];
} voiceChat_t;

typedef struct voiceChatList_s
{
	char name[64];
	int gender;
	int numVoiceChats;
	voiceChat_t voiceChats[MAX_VOICECHATS];
} voiceChatList_t;

typedef struct headModelVoiceChat_s
{
	char headmodel[64];
	int voiceChatNum;
} headModelVoiceChat_t;

voiceChatList_t voiceChatLists[MAX_VOICEFILES];
headModelVoiceChat_t headModelVoiceChat[MAX_HEADMODELS];

/*
=================
CG_ParseVoiceChats
=================
*/
int CG_ParseVoiceChats( const char *filename, voiceChatList_t *voiceChatList, int maxVoiceChats ) {
	int	len, i;
	fileHandle_t f;
	char buf[MAX_VOICEFILESIZE];
	char **p, *ptr;
	char *token;
	voiceChat_t *voiceChats;
	qboolean compress;
	sfxHandle_t sound;
	const char *soundName;

	compress = qtrue;
	if (cg_buildScript.integer) {
		compress = qfalse;
	}

	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( !f ) {
		trap_Print( va( S_COLOR_RED "voice chat file not found: %s\n", filename ) );
		return qfalse;
	}
	if ( len >= MAX_VOICEFILESIZE ) {
		trap_Print( va( S_COLOR_RED "voice chat file too large: %s is %i, max allowed is %i\n", filename, len, MAX_VOICEFILESIZE ) );
		trap_FS_FCloseFile( f );
		return qfalse;
	}

	trap_FS_Read( buf, len, f );
	buf[len] = 0;
	trap_FS_FCloseFile( f );

	ptr = buf;
	p = &ptr;

	Com_sprintf(voiceChatList->name, sizeof(voiceChatList->name), "%s", filename);
	voiceChats = voiceChatList->voiceChats;
	for ( i = 0; i < maxVoiceChats; i++ ) {
		voiceChats[i].id[0] = 0;
	}
	token = COM_ParseExt(p, qtrue);
	if (!token[0]) {
		return qtrue;
	}
	if (!Q_stricmp(token, "female")) {
		voiceChatList->gender = GENDER_FEMALE;
	}
	else if (!Q_stricmp(token, "male")) {
		voiceChatList->gender = GENDER_MALE;
	}
	else if (!Q_stricmp(token, "neuter")) {
		voiceChatList->gender = GENDER_NEUTER;
	}
	else {
		trap_Print( va( S_COLOR_RED "expected gender not found in voice chat file: %s\n", filename ) );
		return qfalse;
	}

	voiceChatList->numVoiceChats = 0;
	while ( 1 ) {
		token = COM_ParseExt(p, qtrue);
		if (!token[0]) {
			return qtrue;
		}
		Com_sprintf(voiceChats[voiceChatList->numVoiceChats].id, sizeof( voiceChats[voiceChatList->numVoiceChats].id ), "%s", token);
		token = COM_ParseExt(p, qtrue);
		if (Q_stricmp(token, "{")) {
			trap_Print( va( S_COLOR_RED "expected { found %s in voice chat file: %s\n", token, filename ) );
			return qfalse;
		}
		voiceChats[voiceChatList->numVoiceChats].numSounds = 0;
		while(1) {
			token = COM_ParseExt(p, qtrue);
			if (!token[0]) {
				return qtrue;
			}
			if (!Q_stricmp(token, "}"))
				break;
			soundName = token;
			sound = trap_S_RegisterSound( soundName, compress );
			token = COM_ParseExt(p, qtrue);
			if (!token[0]) {
				return qtrue;
			}
			if ( sound ) {
				voiceChats[voiceChatList->numVoiceChats].sounds[voiceChats[voiceChatList->numVoiceChats].numSounds] = sound;
				Com_sprintf(voiceChats[voiceChatList->numVoiceChats].chats[
							voiceChats[voiceChatList->numVoiceChats].numSounds], MAX_CHATSIZE, "%s", token);
				voiceChats[voiceChatList->numVoiceChats].numSounds++;
				if (voiceChats[voiceChatList->numVoiceChats].numSounds >= MAX_VOICESOUNDS)
					break;
			} else {
				trap_Print( va( S_COLOR_RED "Failed to load voice chat sound %s in %s\n", soundName, filename ) );
			}
		}
		voiceChatList->numVoiceChats++;
		if (voiceChatList->numVoiceChats >= maxVoiceChats)
			return qtrue;
	}
	return qtrue;
}

/*
=================
CG_LoadVoiceChats
=================
*/
void CG_LoadVoiceChats( void ) {
	int size;

	size = trap_MemoryRemaining();
	CG_ParseVoiceChats( "scripts/female1.voice", &voiceChatLists[0], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/female2.voice", &voiceChatLists[1], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/female3.voice", &voiceChatLists[2], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/male1.voice", &voiceChatLists[3], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/male2.voice", &voiceChatLists[4], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/male3.voice", &voiceChatLists[5], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/male4.voice", &voiceChatLists[6], MAX_VOICECHATS );
	CG_ParseVoiceChats( "scripts/male5.voice", &voiceChatLists[7], MAX_VOICECHATS );
	if (cg_developer.integer) CG_Printf("voice chat memory size = %d\n", size - trap_MemoryRemaining());
}

/*
=================
CG_HeadModelVoiceChats
=================
*/
int CG_HeadModelVoiceChats( char *filename ) {
	int	len, i;
	fileHandle_t f;
	char buf[MAX_VOICEFILESIZE];
	char **p, *ptr;
	char *token;

	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( !f ) {
		//trap_Print( va( "voice chat file not found: %s\n", filename ) );
		return -1;
	}
	if ( len >= MAX_VOICEFILESIZE ) {
		trap_Print( va( S_COLOR_RED "voice chat file too large: %s is %i, max allowed is %i\n", filename, len, MAX_VOICEFILESIZE ) );
		trap_FS_FCloseFile( f );
		return -1;
	}

	trap_FS_Read( buf, len, f );
	buf[len] = 0;
	trap_FS_FCloseFile( f );

	ptr = buf;
	p = &ptr;

	token = COM_ParseExt(p, qtrue);
	if ( !token[0] ) {
		return -1;
	}

	for ( i = 0; i < MAX_VOICEFILES; i++ ) {
		if ( !Q_stricmp(token, voiceChatLists[i].name) ) {
			return i;
		}
	}

	//FIXME: maybe try to load the .voice file which name is stored in token?

	return -1;
}


/*
=================
CG_GetVoiceChat
=================
*/
int CG_GetVoiceChat( voiceChatList_t *voiceChatList, const char *id, sfxHandle_t *snd, char **chat) {
	int i, rnd;

	for ( i = 0; i < voiceChatList->numVoiceChats; i++ ) {
		if ( !Q_stricmp( id, voiceChatList->voiceChats[i].id ) ) {
			rnd = random() * voiceChatList->voiceChats[i].numSounds;
			*snd = voiceChatList->voiceChats[i].sounds[rnd];
			*chat = voiceChatList->voiceChats[i].chats[rnd];
			return qtrue;
		}
	}
	return qfalse;
}

/*
=================
CG_VoiceChatListForClient
=================
*/
voiceChatList_t *CG_VoiceChatListForClient( int clientNum ) {
	clientInfo_t *ci;
	int voiceChatNum, i, j, k, gender;
	char filename[MAX_QPATH], headModelName[MAX_QPATH];

	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		clientNum = 0;
	}
	ci = &cgs.clientinfo[ clientNum ];

	for ( k = 0; k < 2; k++ ) {
// Q3Rally Code Start
/*
		if ( k == 0 ) {
			if (ci->headModelName[0] == '*') {
				Com_sprintf( headModelName, sizeof(headModelName), "%s/%s", ci->headModelName+1, ci->headSkinName );
			}
			else {
				Com_sprintf( headModelName, sizeof(headModelName), "%s/%s", ci->headModelName, ci->headSkinName );
			}
		}
		else {
*/
// END
			if (ci->headModelName[0] == '*') {
				Com_sprintf( headModelName, sizeof(headModelName), "%s", ci->headModelName+1 );
			}
			else {
				Com_sprintf( headModelName, sizeof(headModelName), "%s", ci->headModelName );
			}
// Q3Rally Code Start
//		}
// END
		// find the voice file for the head model the client uses
		for ( i = 0; i < MAX_HEADMODELS; i++ ) {
			if (!Q_stricmp(headModelVoiceChat[i].headmodel, headModelName)) {
				break;
			}
		}
		if (i < MAX_HEADMODELS) {
			return &voiceChatLists[headModelVoiceChat[i].voiceChatNum];
		}
		// find a <headmodelname>.vc file
		for ( i = 0; i < MAX_HEADMODELS; i++ ) {
			if (!strlen(headModelVoiceChat[i].headmodel)) {
				Com_sprintf(filename, sizeof(filename), "scripts/%s.vc", headModelName);
				voiceChatNum = CG_HeadModelVoiceChats(filename);
				if (voiceChatNum == -1)
					break;
				Com_sprintf(headModelVoiceChat[i].headmodel, sizeof ( headModelVoiceChat[i].headmodel ),
							"%s", headModelName);
				headModelVoiceChat[i].voiceChatNum = voiceChatNum;
				return &voiceChatLists[headModelVoiceChat[i].voiceChatNum];
			}
		}
	}
	gender = ci->gender;
	for (k = 0; k < 2; k++) {
		// just pick the first with the right gender
		for ( i = 0; i < MAX_VOICEFILES; i++ ) {
			if (strlen(voiceChatLists[i].name)) {
				if (voiceChatLists[i].gender == gender) {
					// store this head model with voice chat for future reference
					for ( j = 0; j < MAX_HEADMODELS; j++ ) {
						if (!strlen(headModelVoiceChat[j].headmodel)) {
							Com_sprintf(headModelVoiceChat[j].headmodel, sizeof ( headModelVoiceChat[j].headmodel ),
									"%s", headModelName);
							headModelVoiceChat[j].voiceChatNum = i;
							break;
						}
					}
					return &voiceChatLists[i];
				}
			}
		}
		// fall back to male gender because we don't have neuter in the mission pack
		if (gender == GENDER_MALE)
			break;
		gender = GENDER_MALE;
	}
	// store this head model with voice chat for future reference
	for ( j = 0; j < MAX_HEADMODELS; j++ ) {
		if (!strlen(headModelVoiceChat[j].headmodel)) {
			Com_sprintf(headModelVoiceChat[j].headmodel, sizeof ( headModelVoiceChat[j].headmodel ),
					"%s", headModelName);
			headModelVoiceChat[j].voiceChatNum = 0;
			break;
		}
	}
	// just return the first voice chat list
	return &voiceChatLists[0];
}

#define MAX_VOICECHATBUFFER		32

typedef struct bufferedVoiceChat_s
{
	int clientNum;
	sfxHandle_t snd;
	int voiceOnly;
	char cmd[MAX_SAY_TEXT];
	char message[MAX_SAY_TEXT];
} bufferedVoiceChat_t;

bufferedVoiceChat_t voiceChatBuffer[MAX_VOICECHATBUFFER];

/*
=================
CG_PlayVoiceChat
=================
*/
void CG_PlayVoiceChat( bufferedVoiceChat_t *vchat ) {
	// if we are going into the intermission, don't start any voices
	if ( cg.intermissionStarted ) {
		return;
	}

	if ( !cg_noVoiceChats.integer ) {
		if ( vchat->snd ) {
			trap_S_StartLocalSound( vchat->snd, CHAN_VOICE);
		}
		if (vchat->clientNum != cg.snap->ps.clientNum) {
			int orderTask = CG_ValidOrder(vchat->cmd);
			if (orderTask > 0) {
				cgs.acceptOrderTime = cg.time + 5000;
				Q_strncpyz(cgs.acceptVoice, vchat->cmd, sizeof(cgs.acceptVoice));
				cgs.acceptTask = orderTask;
				cgs.acceptLeader = vchat->clientNum;
			}
			// see if this was an order
			CG_ShowResponseHead();
		}
	}
	if (!vchat->voiceOnly && !cg_noVoiceText.integer) {
		CG_AddToTeamChat( vchat->message );
		CG_Printf( "%s\n", vchat->message );
	}
	voiceChatBuffer[cg.voiceChatBufferOut].snd = 0;
}

/*
=====================
CG_PlayBufferedVoieChats
=====================
*/
void CG_PlayBufferedVoiceChats( void ) {
	if ( cg.voiceChatTime < cg.time ) {
		if (cg.voiceChatBufferOut != cg.voiceChatBufferIn && voiceChatBuffer[cg.voiceChatBufferOut].snd) {
			//
			CG_PlayVoiceChat(&voiceChatBuffer[cg.voiceChatBufferOut]);
			//
			cg.voiceChatBufferOut = (cg.voiceChatBufferOut + 1) % MAX_VOICECHATBUFFER;
			cg.voiceChatTime = cg.time + 1000;
		}
	}
}

/*
=====================
CG_AddBufferedVoiceChat
=====================
*/
void CG_AddBufferedVoiceChat( bufferedVoiceChat_t *vchat ) {
	// if we are going into the intermission, don't start any voices
	if ( cg.intermissionStarted ) {
		return;
	}

	memcpy(&voiceChatBuffer[cg.voiceChatBufferIn], vchat, sizeof(bufferedVoiceChat_t));
	cg.voiceChatBufferIn = (cg.voiceChatBufferIn + 1) % MAX_VOICECHATBUFFER;
	if (cg.voiceChatBufferIn == cg.voiceChatBufferOut) {
		CG_PlayVoiceChat( &voiceChatBuffer[cg.voiceChatBufferOut] );
		cg.voiceChatBufferOut++;
	}
}

/*
=================
CG_VoiceChatLocal
=================
*/
void CG_VoiceChatLocal( int mode, qboolean voiceOnly, int clientNum, int color, const char *cmd ) {
	char *chat;
	voiceChatList_t *voiceChatList;
	clientInfo_t *ci;
	sfxHandle_t snd;
	bufferedVoiceChat_t vchat;

	// if we are going into the intermission, don't start any voices
	if ( cg.intermissionStarted ) {
		return;
	}

	if ( mode == SAY_ALL && cgs.gametype >= GT_TEAM && cg_teamChatsOnly.integer ) {
		return;
	}

	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		clientNum = 0;
	}
	ci = &cgs.clientinfo[ clientNum ];

	cgs.currentVoiceClient = clientNum;

	voiceChatList = CG_VoiceChatListForClient( clientNum );

	if ( CG_GetVoiceChat( voiceChatList, cmd, &snd, &chat ) ) {
		vchat.clientNum = clientNum;
		vchat.snd = snd;
		vchat.voiceOnly = voiceOnly;
		Q_strncpyz(vchat.cmd, cmd, sizeof(vchat.cmd));
		if ( mode == SAY_TELL ) {
			Com_sprintf(vchat.message, sizeof(vchat.message), "[%s]: %c%c%s", ci->name, Q_COLOR_ESCAPE, color, chat);
		}
		else if ( mode == SAY_TEAM ) {
			Com_sprintf(vchat.message, sizeof(vchat.message), "(%s): %c%c%s", ci->name, Q_COLOR_ESCAPE, color, chat);
		}
		else {
			Com_sprintf(vchat.message, sizeof(vchat.message), "%s: %c%c%s", ci->name, Q_COLOR_ESCAPE, color, chat);
		}
		CG_AddBufferedVoiceChat(&vchat);
	}
}

/*
=================
CG_VoiceChat
=================
*/
void CG_VoiceChat( int mode ) {
	const char *cmd;
	int clientNum, color;
	qboolean voiceOnly;

	voiceOnly = atoi(CG_Argv(1));
	clientNum = atoi(CG_Argv(2));
	color = atoi(CG_Argv(3));
	cmd = CG_Argv(4);

	if (cg_noTaunt.integer != 0) {
		if (!strcmp(cmd, VOICECHAT_KILLINSULT)  || !strcmp(cmd, VOICECHAT_TAUNT) || \
			!strcmp(cmd, VOICECHAT_DEATHINSULT) || !strcmp(cmd, VOICECHAT_KILLGAUNTLET) || \
			!strcmp(cmd, VOICECHAT_PRAISE)) {
			return;
		}
	}

	CG_VoiceChatLocal( mode, voiceOnly, clientNum, color, cmd );
}
#endif // MISSIONPACK

/*
=================
CG_RemoveChatEscapeChar
=================
*/
static void CG_RemoveChatEscapeChar( char *text ) {
	int i, l;

	l = 0;
	for ( i = 0; text[i]; i++ ) {
		if (text[i] == '\x19')
			continue;
		text[l++] = text[i];
	}
	text[l] = '\0';
}


// Q3Rally Code Start
/*
=================
CG_ParseTimes

=================
*/
static void CG_ParseTimes( void ) {
	int		i;
	cg.teamTimes[0] = atoi( CG_Argv( 1 ) );
	cg.teamTimes[1] = atoi( CG_Argv( 2 ) );
	cg.teamTimes[2] = atoi( CG_Argv( 3 ) );
	cg.teamTimes[3] = atoi( CG_Argv( 4 ) );

	for(i = 0; i < 4; i++){
		if(!cg.teamTimes[i]){
			cg.teamTimes[i] = 1<<30;
		}
	}
}


/*
=================
CG_ParsePositions

=================
*/
static void CG_ParsePositions( void ) {
	int		i;
	int		clients, client, newPos;

	clients = atoi(CG_Argv(1));
	for ( i = 0 ; i < clients ; i++ ) {
		client = atoi(CG_Argv(i*2 + 2));
		newPos = atoi(CG_Argv(i*2 + 3));

		CG_RaceResultPosition( client, newPos );
		if (cg_entities[client].currentPosition != newPos){
			cg_entities[client].currentPosition = newPos;
			cg_entities[client].positionChangeTime = cg.time;
		}

//		Com_Printf("Client, %s, set to position %i\n",
//			cgs.clientinfo[atoi(CG_Argv(i*2 + 2))].name, atoi(CG_Argv(i*2 + 3)));
	}
}

static void CG_ParseRaceSplit( void ) {
	if ( trap_Argc() < 5 ) {
		return;
	}

	CG_RecordRaceSplit( atoi( CG_Argv( 1 ) ), atoi( CG_Argv( 2 ) ),
	                    atoi( CG_Argv( 3 ) ), atoi( CG_Argv( 4 ) ) );
}
// END


static void CG_ParseAchievementUnlock( void ) {
        int categoryIndex;
        int tierIndex;

	if ( trap_Argc() < 3 ) {
		return;
	}

	categoryIndex = atoi( CG_Argv( 1 ) );
	tierIndex = atoi( CG_Argv( 2 ) );

	if ( categoryIndex < 0 || categoryIndex >= BG_ACHIEVEMENT_CATEGORY_COUNT ) {
		return;
	}

	if ( !BG_AchievementGetTier( categoryIndex, tierIndex ) ) {
		return;
	}

	CG_QueueAchievementToast( (bgAchievementCategory_t) categoryIndex, tierIndex );
}

static void CG_ParseRankUp( void ) {
                int rankIndex;
                const char *name;
                const profile_rank_def_t *rankDef;

                if ( trap_Argc() < 3 ) {
                        return;
                }

                rankIndex = atoi( CG_Argv( 1 ) );

                name = CG_Argv( 2 );
                rankDef = CG_GetRankDef( rankIndex );

                if ( rankDef && rankDef->name ) {
                        name = rankDef->name;
                }

                CG_QueueRankToast( rankIndex, name, qtrue );
}

static void CG_ParseRankDown( void ) {
                int rankIndex;
                const char *name;
                const profile_rank_def_t *rankDef;

                if ( trap_Argc() < 3 ) {
                        return;
                }

                rankIndex = atoi( CG_Argv( 1 ) );

                name = CG_Argv( 2 );
                rankDef = CG_GetRankDef( rankIndex );

                if ( rankDef && rankDef->name ) {
                        name = rankDef->name;
                }

                CG_QueueRankToast( rankIndex, name, qfalse );
}

static void CG_ParseGhostMeta( void ) {
        const char *kind;
        const char *vehicle;
        const char *path;
        int bestTime;
        char mapname[MAX_QPATH];

        CG_GhostRoute_Answered();

        if ( trap_Argc() < 2 ) {
                CG_ResetBaseGhost();
                cg.baseGhostStatusKnown = qtrue;
                cg.baseGhostTransferFailed = qtrue;
                return;
        }

        kind = CG_Argv( 1 );
        if ( !Q_stricmp( kind, "none" ) ) {
                CG_ResetBaseGhost();
                cg.baseGhostStatusKnown = qtrue;
                return;
        }

        if ( !Q_stricmp( kind, "base" ) ) {
                int sampleCount;

                if ( trap_Argc() < 4 ) {
                        CG_ResetBaseGhost();
                        cg.baseGhostStatusKnown = qtrue;
                        cg.baseGhostTransferFailed = qtrue;
                        CG_Printf( "Base ghost transfer failed: incomplete header from server.\n" );
                        return;
                }

                bestTime = atoi( CG_Argv( 2 ) );
                sampleCount = atoi( CG_Argv( 3 ) );
                CG_ResetBaseGhost();
                cg.baseGhostStatusKnown = qtrue;
                if ( sampleCount < 2 || sampleCount > MAX_BASE_GHOST_TRANSFER_FRAMES || bestTime < 0 ) {
                        cg.baseGhostTransferFailed = qtrue;
                        CG_Printf( "Base ghost transfer failed: invalid route size or time.\n" );
                        return;
                }

                cg.baseGhostTransferPending = qtrue;
                cg.baseGhostTransferExpected = sampleCount;
                cg.baseGhostTransferBestTime = bestTime;
                cg.baseGhostBestTime = bestTime;
                Q_strncpyz( cg.baseGhostVehicle, "server", sizeof( cg.baseGhostVehicle ) );
                Q_strncpyz( cg.baseGhostPath, "server route", sizeof( cg.baseGhostPath ) );
                return;
        }

        /* Backward compatibility with servers that still send a local file path. */
        if ( trap_Argc() < 4 ) {
                CG_ResetBaseGhost();
                cg.baseGhostStatusKnown = qtrue;
                cg.baseGhostTransferFailed = qtrue;
                return;
        }

        vehicle = kind;
        bestTime = atoi( CG_Argv( 2 ) );
        path = CG_Argv( 3 );

        COM_StripExtension( COM_SkipPath( cgs.mapname ), mapname, sizeof( mapname ) );

        if ( !vehicle[0] || !path || !path[0] ) {
                CG_ResetBaseGhost();
                cg.baseGhostStatusKnown = qtrue;
                cg.baseGhostTransferFailed = qtrue;
                return;
        }

        if ( CG_LoadGhostFromFile( path, mapname, vehicle, bestTime ) ) {
                if (cg_developer.integer) CG_Printf( "Loaded base ghost for %s (%s) in %d ms\n", mapname, vehicle, cg.baseGhostBestTime );
        }
}

static void CG_FailBaseGhostTransfer( const char *reason ) {
        CG_ResetBaseGhost();
        cg.baseGhostStatusKnown = qtrue;
        cg.baseGhostTransferFailed = qtrue;
        CG_Printf( "Base ghost transfer failed: %s.\n", reason ? reason : "invalid route data" );
}

static void CG_ParseGhostData( void ) {
        int first;
        int count;
        int i;

        if ( !cg.baseGhostTransferPending || trap_Argc() < 3 ) {
                CG_FailBaseGhostTransfer( "unexpected route data" );
                return;
        }

        first = atoi( CG_Argv( 1 ) );
        count = atoi( CG_Argv( 2 ) );
        if ( count < 1 || count > 16 || first != cg.baseGhostTransferReceived ||
             first + count > cg.baseGhostTransferExpected || trap_Argc() != 3 + count * 4 ) {
                CG_FailBaseGhostTransfer( "invalid chunk sequence" );
                return;
        }

        for ( i = 0; i < count; ++i ) {
                int arg = 3 + i * 4;
                ghostFrame_t *frame = &cg.baseGhost.frames[cg.baseGhostTransferReceived];
                int timeOffset = atoi( CG_Argv( arg ) );

                if ( cg.baseGhostTransferReceived == 0 ) {
                        cg.baseGhostTransferFirstTime = timeOffset;
                }
                if ( timeOffset < cg.baseGhostTransferFirstTime ||
                     ( cg.baseGhostTransferReceived > 0 && timeOffset < cg.baseGhost.frames[cg.baseGhostTransferReceived - 1].timeOffset + cg.baseGhostTransferFirstTime ) ) {
                        CG_FailBaseGhostTransfer( "route timestamps are not ordered" );
                        return;
                }

                memset( frame, 0, sizeof( *frame ) );
                frame->timeOffset = timeOffset - cg.baseGhostTransferFirstTime;
                frame->origin[0] = atof( CG_Argv( arg + 1 ) );
                frame->origin[1] = atof( CG_Argv( arg + 2 ) );
                frame->origin[2] = atof( CG_Argv( arg + 3 ) );
                cg.baseGhostTransferReceived++;
        }
}

static void CG_ParseGhostDone( void ) {
        int i;

        if ( !cg.baseGhostTransferPending ||
             cg.baseGhostTransferReceived != cg.baseGhostTransferExpected ||
             cg.baseGhostTransferReceived < 2 ) {
                CG_FailBaseGhostTransfer( "route is incomplete" );
                return;
        }

        for ( i = 0; i < cg.baseGhostTransferReceived; ++i ) {
                vec3_t direction;
                if ( i + 1 < cg.baseGhostTransferReceived ) {
                        VectorSubtract( cg.baseGhost.frames[i + 1].origin, cg.baseGhost.frames[i].origin, direction );
                } else {
                        VectorSubtract( cg.baseGhost.frames[i].origin, cg.baseGhost.frames[i - 1].origin, direction );
                }
                vectoangles( direction, cg.baseGhost.frames[i].angles );
        }

        cg.baseGhost.frameCount = cg.baseGhostTransferReceived;
        cg.baseGhost.startIndex = 0;
        cg.baseGhost.writeIndex = cg.baseGhost.frameCount % MAX_GHOST_FRAMES;
        cg.baseGhost.duration = cg.baseGhost.frames[cg.baseGhost.frameCount - 1].timeOffset;
        cg.baseGhost.valid = qtrue;
        cg.baseGhostBestTime = cg.baseGhostTransferBestTime;
        cg.baseGhostAvailable = qtrue;
        cg.baseGhostStatusKnown = qtrue;
        cg.baseGhostTransferPending = qfalse;
        cg.baseGhostTransferFailed = qfalse;
        if ( cg_developer.integer ) {
                CG_Printf( "Received base ghost from server (%d samples, %d ms).\n",
                        cg.baseGhost.frameCount, cg.baseGhostBestTime );
        }
}


static int cgLastElimStatusTime = -1;

/* a new map: nobody is out */
void CG_ResetElimination( void ) {
	int i;

	CG_ModernHUD_ElimReset();	/* the end screen's record, LCS's "Still in" */
	CG_ModernHUD_TutorialReset();
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		cg_entities[i].eliminationOut = qfalse;
	}
}

/* elim_event <client> <round> <remaining> <time>: someone is out of an
 * elimination race (the end screen orders by it) */
static void CG_ParseEliminationEvent( void ) {
	int clientNum;

	if ( trap_Argc() < 5 ) {
		return;
	}
	clientNum = atoi( CG_Argv( 1 ) );
	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		return;
	}
	CG_ModernHUD_ElimEvent( clientNum, atoi( CG_Argv( 2 ) ), atoi( CG_Argv( 4 ) ) );
}

static void CG_ParseEliminationStatus( void ) {
        int clientNum;
        int remaining;
        int eventType;
        qboolean isLocal;

        if ( trap_Argc() < 4 ) {
                return;
        }

        clientNum = atoi( CG_Argv( 1 ) );
        remaining = atoi( CG_Argv( 2 ) );
        eventType = atoi( CG_Argv( 3 ) );
        isLocal = qfalse;

        if ( remaining < 0 ) {
                remaining = 0;
        }
	if ( eventType == 1 && clientNum >= 0 && clientNum < MAX_CLIENTS ) {
		cg_entities[clientNum].eliminationOut = qtrue;
	}
	if ( eventType == 2 ) {
		CG_ModernHUD_ElimWinner( clientNum );	/* the end screen's order */
	}

        if ( cg.snap && clientNum == cg.snap->ps.clientNum ) {
                isLocal = qtrue;
        }

        cg.eliminationPlayersRemaining = remaining;
        cgLastElimStatusTime = cg.time;

        if ( eventType == 1 ) {
                cg.eliminationWarningActive = qfalse;
                cg.eliminationWarningTime = 0;
                CG_CheckEliminationWarning( cg.eliminationPlayersRemaining );
                if ( !isLocal ) CG_ModernHUD_Eliminated( clientNum, remaining );

                if ( cgs.media.eliminationEliminatedSound && !isLocal ) {
                        trap_S_StartLocalSound( cgs.media.eliminationEliminatedSound, CHAN_ANNOUNCER );
                }
                return;
        }

        if ( eventType == 2 ) {
                cg.eliminationPlayersRemaining = 1;
                cg.eliminationWarningActive = qfalse;
        }
}


/*
=================
CG_ServerCommand

The string has been tokenized and can be retrieved with
Cmd_Argc() / Cmd_Argv()
=================
*/
static void CG_ServerCommand( void ) {
	const char	*cmd;
	char		text[MAX_SAY_TEXT];
	qboolean	shown;
// Q3Rally Code Start
	int			i1, i2;
// END

	cmd = CG_Argv(0);

	if ( !cmd[0] ) {
		// server claimed the command
		return;
	}
	if ( !strcmp( cmd, "cleanSector" ) ) {
		CG_QueueHudToast( HUD_TOAST_CLEAN_SECTOR_ITEM );
		return;
	}

	if ( !strcmp( cmd, "dragTourney" ) ) {
		int size = atoi( CG_Argv( 1 ) ), played, i, arg;
		memset( &cgs.dragTourney, 0, sizeof( cgs.dragTourney ) );
		if ( size != 4 && size != 8 && size != 16 ) return;
		played = atoi( CG_Argv( 3 ) );
		if ( played < 0 || played > size || trap_Argc() < 6 + 2 * size + 3 * played ) return;
		cgs.dragTourney.size = size;
		cgs.dragTourney.bestOf = atoi( CG_Argv( 2 ) );
		cgs.dragTourney.played = played;
		cgs.dragTourney.current[0] = atoi( CG_Argv( 4 ) );
		cgs.dragTourney.current[1] = atoi( CG_Argv( 5 ) );
		for ( i = 0, arg = 6; i < size; i++, arg += 2 ) {
			Q_strncpyz( cgs.dragTourney.name[i], CG_Argv( arg ), sizeof( cgs.dragTourney.name[i] ) );
			cgs.dragTourney.human[i] = atoi( CG_Argv( arg + 1 ) ) ? qtrue : qfalse;
		}
		for ( i = 0; i < played; i++, arg += 3 ) {
			cgs.dragTourney.winner[i] = atoi( CG_Argv( arg ) ) ? 1 : 0;
			cgs.dragTourney.wins[i][0] = atoi( CG_Argv( arg + 1 ) );
			cgs.dragTourney.wins[i][1] = atoi( CG_Argv( arg + 2 ) );
		}
		return;
	}

	/* the tournament's cars: each bot's from its bot file, so the podium can
	 * show it after the server sent the bot away */
	if ( !strcmp( cmd, "dragTourneyCars" ) ) {
		int i;
		memset( cgs.dragTourneyCar, 0, sizeof( cgs.dragTourneyCar ) );
		for ( i = 0; i < 16 && i + 1 < trap_Argc(); i++ ) {
			Q_strncpyz( cgs.dragTourneyCar[i], CG_Argv( i + 1 ), sizeof( cgs.dragTourneyCar[i] ) );
		}
		return;
	}

	if ( !strcmp( cmd, "dragMatch" ) ) {
		static int lastHeatToast;
		int heat, count, i;
		if ( cgs.gametype != GT_DRAG || trap_Argc() < 6 ) return;
		heat = atoi( CG_Argv( 2 ) );
		count = atoi( CG_Argv( 5 ) );
		if ( count < 0 || count > 2 || trap_Argc() != 6 + 2 * count ) return;
		if ( cgs.dragMatch.heat && heat != cgs.dragMatch.heat && !atoi( CG_Argv( 3 ) ) ) {
			CG_DragNewHeat();	/* back on the grid, no map restart */
		}
		cgs.dragMatch.bestOf = atoi( CG_Argv( 1 ) );
		cgs.dragMatch.heat = heat;
		cgs.dragMatch.over = atoi( CG_Argv( 3 ) ) ? qtrue : qfalse;
		cgs.dragMatch.winner = atoi( CG_Argv( 4 ) );
		cgs.dragMatch.count = count;
		for ( i = 0; i < count; i++ ) {
			cgs.dragMatch.client[i] = atoi( CG_Argv( 6 + 2 * i ) );
			cgs.dragMatch.wins[i] = atoi( CG_Argv( 7 + 2 * i ) );
		}
		if ( heat != lastHeatToast && !cgs.dragMatch.over && cgs.dragMatch.bestOf > 1 && heat > 0 ) {
			/* a heat of a match begins: which, and how it stands */
			char title[32], sub[64];
			lastHeatToast = heat;
			Com_sprintf( title, sizeof( title ), "Heat %d of %d", heat, cgs.dragMatch.bestOf );
			Com_sprintf( sub, sizeof( sub ), "BEST OF %d", cgs.dragMatch.bestOf );
			if ( count == 2 && cg.snap ) {
				int me = cgs.dragMatch.client[0] == cg.snap->ps.clientNum ? 0 : cgs.dragMatch.client[1] == cg.snap->ps.clientNum ? 1 : -1;
				int a = cgs.dragMatch.wins[0], b = cgs.dragMatch.wins[1];
				if ( me >= 0 ) {
					int mine = cgs.dragMatch.wins[me], theirs = cgs.dragMatch.wins[1 - me];
					if ( mine > theirs ) Com_sprintf( sub, sizeof( sub ), "YOU LEAD %d - %d", mine, theirs );
					else if ( mine < theirs ) Com_sprintf( sub, sizeof( sub ), "YOU TRAIL %d - %d", mine, theirs );
					else if ( mine ) Com_sprintf( sub, sizeof( sub ), "ALL SQUARE %d - %d", mine, theirs );
				} else if ( a || b ) {
					Com_sprintf( sub, sizeof( sub ), "%d - %d", a, b );
				}
			}
			CG_QueueHeatToast( title, sub );
		}
		return;
	}

	if ( !strcmp( cmd, "dragStatus" ) ) {
		int clientNum, phase;
		centity_t *car;
		if ( cgs.gametype != GT_DRAG || trap_Argc() != 8 ) return;
		clientNum = atoi( CG_Argv( 1 ) );
		phase = atoi( CG_Argv( 2 ) );
		if ( clientNum < 0 || clientNum >= MAX_CLIENTS ||
			phase < DRAG_WAITING || phase > DRAG_DNF ) return;
		car = &cg_entities[clientNum];
		car->dragPhase = phase;
		car->dragCountdownTime = atoi( CG_Argv( 3 ) );
		car->dragGreenTime = atoi( CG_Argv( 4 ) );
		car->dragLaunchTime = atoi( CG_Argv( 5 ) );
		car->dragFinishTime = atoi( CG_Argv( 6 ) );
		car->dragTrapSpeed = atoi( CG_Argv( 7 ) );
		CG_DragLogStatus( &cgs.dragLog, clientNum,
		                  phase == DRAG_FINISHED ? CG_DRAG_DONE : phase == DRAG_FALSE_START ? CG_DRAG_FOUL :
		                  phase == DRAG_DNF ? CG_DRAG_OUT : CG_DRAG_RUNNING,
		                  car->dragCountdownTime, car->dragGreenTime, car->dragLaunchTime, car->dragFinishTime, car->dragTrapSpeed );
		return;
	}

        if ( !strcmp( cmd, "achv" ) ) {
                CG_ParseAchievementUnlock();
                return;
        }

        if ( !strcmp( cmd, "rankup" ) ) {
                CG_ParseRankUp();
                return;
        }

        if ( !strcmp( cmd, "rankdown" ) ) {
                CG_ParseRankDown();
                return;
        }

        if ( !strcmp( cmd, "ghostmeta" ) ) {
                CG_ParseGhostMeta();
                return;
        }

        if ( !Q_stricmpn( cmd, "lghost", 6 ) && CG_LadderGhost_ServerCommand( cmd ) ) {
                return;
        }

        if ( !strcmp( cmd, "ghostdata" ) ) {
                CG_ParseGhostData();
                return;
        }

        if ( !strcmp( cmd, "ghostdone" ) ) {
                CG_ParseGhostDone();
                return;
        }

        if ( !strcmp( cmd, "tut" ) ) {
                CG_ModernHUD_TutorialCommand();
                return;
        }

        if ( !strcmp( cmd, "lesson" ) ) {
                CG_ModernHUD_LessonCommand();
                return;
        }

        if ( !strcmp( cmd, "lessonend" ) ) {
                CG_ModernHUD_LessonEnd();
                return;
        }

        if ( !strcmp( cmd, "elim_status" ) ) {
                CG_ParseEliminationStatus();
                return;
        }

        if ( !strcmp( cmd, "elim_event" ) ) {
                CG_ParseEliminationEvent();
                return;
        }

        if ( !strcmp( cmd, "cp" ) ) {
                const char *message;

                message = CG_Argv(1);
                CG_CenterPrint( message, SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );

                if ( message && ( cgs.gametype == GT_ELIMINATION || cgs.gametype == GT_LCS )
                                && cgLastElimStatusTime != cg.time ) {
                        if ( strstr( message, "You have been eliminated" ) || strstr( message, "You were eliminated" ) ) {
                                cg.eliminationWarningActive = qfalse;
                                cg.eliminationWarningTime = 0;
                                if ( cgs.media.eliminationEliminatedSound ) {
                                        trap_S_StartLocalSound( cgs.media.eliminationEliminatedSound, CHAN_ANNOUNCER );
                                }
                        } else if ( strstr( message, "You won the elimination!" ) ) {
                                cg.eliminationWarningActive = qfalse;
                        }
                }

                return;
        }

	if ( !strcmp( cmd, "cs" ) ) {
		CG_ConfigStringModified();
		return;
	}

	if ( !strcmp( cmd, "print" ) ) {
		const char *message;

		message = CG_Argv(1);
		/* the v0.9 HUD: a line under the card ("Tobias entered the game") */
		CG_Printf( CG_ModernHUD_Notice( message, qfalse ) ? "[skipnotify]%s" : "%s", message );

                if ( message && ( cgs.gametype == GT_ELIMINATION || cgs.gametype == GT_LCS )
                                && cgLastElimStatusTime != cg.time ) {
                        const char *elimText;

                        elimText = strstr( message, " was eliminated" );
                        if ( !elimText ) {
                                elimText = strstr( message, " has been eliminated" );
                        }
                        if ( elimText ) {
                                const char *remainingText;
                                int remaining;
                                char eliminatedName[MAX_NAME_LENGTH];
                                char localName[MAX_NAME_LENGTH];
				qboolean isLocal = qfalse;
				int nameLength;

				remainingText = strchr( message, '(' );
				if ( remainingText ) {
					remaining = atoi( remainingText + 1 );
					if ( remaining < 0 ) {
						remaining = 0;
					}
					cg.eliminationPlayersRemaining = remaining;
				}

				if ( cg.eliminationPlayersRemaining <= 0 ) {
					cg.eliminationPlayersRemaining = CG_GetPlayersRemaining( NULL );
				}

				CG_CheckEliminationWarning( cg.eliminationPlayersRemaining );

				nameLength = elimText - message;
				if ( nameLength >= MAX_NAME_LENGTH ) {
					nameLength = MAX_NAME_LENGTH - 1;
				}
				Q_strncpyz( eliminatedName, message, nameLength + 1 );
				Q_CleanStr( eliminatedName );

				if ( cg.snap ) {
					Q_strncpyz( localName, cgs.clientinfo[cg.snap->ps.clientNum].name, sizeof(localName) );
					Q_CleanStr( localName );
					if ( Q_stricmp( eliminatedName, localName ) == 0 ) {
						isLocal = qtrue;
					}
				}

				if ( !isLocal && cgs.media.eliminationEliminatedSound ) {
					trap_S_StartLocalSound( cgs.media.eliminationEliminatedSound, CHAN_ANNOUNCER );
				}
			} else if ( strstr( message, "won the elimination!" ) ) {
				cg.eliminationPlayersRemaining = 1;
				cg.eliminationWarningActive = qfalse;
			}
		}
#ifdef MISSIONPACK
		cmd = CG_Argv(1);			// yes, this is obviously a hack, but so is the way we hear about
									// votes passing or failing
		if ( !Q_stricmpn( cmd, "vote failed", 11 ) || !Q_stricmpn( cmd, "team vote failed", 16 )) {
			trap_S_StartLocalSound( cgs.media.voteFailed, CHAN_ANNOUNCER );
		} else if ( !Q_stricmpn( cmd, "vote passed", 11 ) || !Q_stricmpn( cmd, "team vote passed", 16 ) ) {
			trap_S_StartLocalSound( cgs.media.votePassed, CHAN_ANNOUNCER );
		}
#endif
		return;
	}

	if ( !strcmp( cmd, "chat" ) ) {
		if ( cgs.gametype >= GT_TEAM && cg_teamChatsOnly.integer ) {
			return;
		}

		trap_S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
		Q_strncpyz( text, CG_Argv(1), MAX_SAY_TEXT );
		/* the v0.9 HUD shows it under the card: then not in the notify lines too */
		shown = CG_ModernHUD_Chat( text, qfalse );
		CG_RemoveChatEscapeChar( text );
		CG_Printf( shown ? "[skipnotify]%s\n" : "%s\n", text );
		return;
	}

	if ( !strcmp( cmd, "tchat" ) ) {
		trap_S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
		Q_strncpyz( text, CG_Argv(1), MAX_SAY_TEXT );
		shown = CG_ModernHUD_Chat( text, qtrue );
		CG_RemoveChatEscapeChar( text );
		CG_AddToTeamChat( text );
		CG_Printf( shown ? "[skipnotify]%s\n" : "%s\n", text );
		return;
	}

#ifdef MISSIONPACK
	if ( !strcmp( cmd, "vchat" ) ) {
		CG_VoiceChat( SAY_ALL );
		return;
	}

	if ( !strcmp( cmd, "vtchat" ) ) {
		CG_VoiceChat( SAY_TEAM );
		return;
	}

	if ( !strcmp( cmd, "vtell" ) ) {
		CG_VoiceChat( SAY_TELL );
		return;
	}
#endif

	if ( !strcmp( cmd, "scores" ) ) {
		CG_ParseScores();
		return;
	}

	/* a hit we dealt: victim, the zone of his car, damage, ram bonus */
	if ( !strcmp( cmd, "derbyHit" ) ) {
		if ( cgs.gametype == GT_DERBY ) {
			CG_QueueDerbyHitToast( atoi( CG_Argv( 1 ) ), atoi( CG_Argv( 2 ) ), atoi( CG_Argv( 3 ) ), atoi( CG_Argv( 4 ) ) != 0 );
		}
		return;
	}

	if ( !strcmp( cmd, "derbyIntegrity" ) ) {
		CG_ParseDerbyIntegrity();
		return;
	}

	if ( !strcmp( cmd, "abStats" ) ) {
		CG_ParseAutoballStats();
		return;
	}

	if ( !strcmp( cmd, "tinfo" ) ) {
		CG_ParseTeamInfo();
		return;
	}

	if ( !strcmp( cmd, "map_restart" ) ) {
		CG_MapRestart();
		return;
	}

	if ( Q_stricmp (cmd, "remapShader") == 0 )
	{
		if (trap_Argc() == 4)
		{
			char shader1[MAX_QPATH];
			char shader2[MAX_QPATH];
			char shader3[MAX_QPATH];

			Q_strncpyz(shader1, CG_Argv(1), sizeof(shader1));
			Q_strncpyz(shader2, CG_Argv(2), sizeof(shader2));
			Q_strncpyz(shader3, CG_Argv(3), sizeof(shader3));

			trap_R_RemapShader(shader1, shader2, shader3);
		}
		
		return;
	}

	// loaddeferred can be both a servercmd and a consolecmd
	if ( !strcmp( cmd, "loaddefered" ) ) {	// FIXME: spelled wrong, but not changing for demo
		CG_LoadDeferredPlayers();
		return;
	}

	// clientLevelShot is sent before taking a special screenshot for
	// the menu system during development
	if ( !strcmp( cmd, "clientLevelShot" ) ) {
		cg.levelShot = qtrue;
		return;
	}

// Q3Rally Code Start
	if ( !strcmp( cmd, "times" ) ) {
		CG_ParseTimes();
		return;
	}

	if ( !strcmp( cmd, "rc" ) ) {
		i1 = atoi(CG_Argv(2));
		CG_RaceCountDown(CG_Argv(1), i1);
		return;
	}

       if ( !strcmp( cmd, "newLapTime" ) ) {
	       int client = atoi(CG_Argv(1));
	       int lap = atoi(CG_Argv(2));
	       int time = atoi(CG_Argv(3));

	       CG_NewLapTime( client, lap, time );
	       return;
       }

	if ( !strcmp( cmd, "raceLapStart" ) ) {
		int client = atoi( CG_Argv( 1 ) );
		int time = atoi( CG_Argv( 2 ) );

		CG_RaceLapStart( client, time );
		return;
	}

	if ( !strcmp( cmd, "positions" ) ) {
		CG_ParsePositions();
		return;
	}

	if ( !strcmp( cmd, "raceSplit" ) ) {
		CG_ParseRaceSplit();
		return;
	}

	if ( !strcmp( cmd, "raceTime" ) ) {
		CG_StartRace( atoi(CG_Argv(1)) );
		return;
	}

	if ( !strcmp( cmd, "raceFinishTime" ) ) {
		i1 = atoi(CG_Argv(1));
		i2 = atoi(CG_Argv(2));
		CG_FinishedRace( i1, i2 );
		return;
	}

	if ( !strcmp( cmd, "introCamStart" ) ) {
		CG_IntroCam_SetStartTime( atoi( CG_Argv( 1 ) ) );
		return;
	}

	if ( !strcmp( cmd, "introCamSkip" ) ) {
		CG_IntroCam_Skip();
		return;
	}
// END

	CG_Printf( "Unknown client game command: %s\n", cmd );
}


/*
====================
CG_ExecuteNewServerCommands

Execute all of the server commands that were received along
with this this snapshot.
====================
*/
void CG_ExecuteNewServerCommands( int latestSequence ) {
	while ( cgs.serverCommandSequence < latestSequence ) {
		if ( trap_GetServerCommand( ++cgs.serverCommandSequence ) ) {
			CG_ServerCommand();
		}
	}
}
