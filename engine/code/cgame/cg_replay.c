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
===========================================================================
End-screen replay (the server's side: g_replay.c)

CS_REPLAY "loopStart length moment focus kind": the server's copies of the
cars (EF_REPLAY) act the decisive moment out again behind the end screen,
in a loop. Here: the TV cameras on the copy in focus, which stay on the
spot once a car has blown up or a goal has gone in; a fade in and out of
each run; and a clean scene for every run (the local entities, the wrecks
and debris of the last one, go).
===========================================================================
*/

#include "cg_local.h"
#include "../q3_ui/ui_rally_webstyle.h"

#define REPLAY_FADE			400		/* ms, in and out of a run */
#define REPLAY_HOLD_AFTER	1200	/* ms after a blast or a goal: the camera stays */
#define REPLAY_CAMERA_ID	0x4000	/* the TV camera's id, plus the copy */

static struct {
	qboolean	on;
	int			loopStart, length, moment, focus, kind;
	int			clearedFor;		/* the run the scene was cleared for */
	qboolean	cut;			/* a new camera for the next view */
	qboolean	haveTarget;
	vec3_t		target, targetAngles;
} replay;

void CG_Replay_Parse( void ) {
	const char *info = CG_ConfigString( CS_REPLAY );
	char *p = (char *)info, *token;
	int v[5], i, loopStart, length, moment, focus, kind;

	/* not sscanf: the QVM's counts nothing */
	for ( i = 0; i < 5; i++ ) {
		token = COM_Parse( &p );
		if ( !token[0] )
			break;
		v[i] = atoi( token );
	}
	if ( i < 5 || v[1] <= 0 ) {
		replay.on = qfalse;
		return;
	}
	loopStart = v[0];
	length = v[1];
	moment = v[2];
	focus = v[3];
	kind = v[4];
	replay.on = qtrue;
	if ( cg_developer.integer )
		CG_Printf( "Replay: %s (cg.time %i)\n", info, cg.time );
	replay.loopStart = loopStart;
	replay.length = length;
	replay.moment = moment;
	replay.focus = focus >= MAX_CLIENTS && focus < ENTITYNUM_MAX_NORMAL ? focus : -1;
	replay.kind = kind;
	if ( replay.clearedFor != loopStart ) {
		/* a new run: none of the last one's wrecks and debris (nor the
		 * real ones from the match before the first) */
		replay.clearedFor = loopStart;
		CG_InitLocalEntities();
		replay.cut = qtrue;
		replay.haveTarget = qfalse;
	}
}

qboolean CG_Replay_Active( void ) {
	return replay.on && cg.snap && cg.snap->ps.pm_type == PM_INTERMISSION ? qtrue : qfalse;
}

/* the copy carrying a car's state: a replay copy is its own; otherwise the
 * client's entity (a corpse shares it) */
centity_t *CG_CarStateEntity( centity_t *cent ) {
	if ( cent->currentState.eFlags & EF_REPLAY )
		return cent;
	return &cg_entities[cent->currentState.clientNum];
}

/* a copy in the current snapshot */
static qboolean CG_Replay_InView( const centity_t *cent ) {
	return cent->currentValid && ( cent->currentState.eFlags & EF_REPLAY ) ? qtrue : qfalse;
}

/* without a car in focus: the first car of the replay */
static centity_t *CG_Replay_AnyCar( void ) {
	int i;

	for ( i = 0; i < cg.snap->numEntities; i++ ) {
		centity_t *cent = &cg_entities[cg.snap->entities[i].number];
		if ( cent->currentState.eType == ET_PLAYER && CG_Replay_InView( cent ) )
			return cent;
	}
	return NULL;
}

/* behind the v0.9 end screen (wide screens): the car framed in the free
 * space right of its panels and under the classification, not under them */
#define REPLAY_FRAME_X		0.84f	/* of the screen's width */
#define REPLAY_FRAME_Y		0.60f	/* of its height, from the top */
#define REPLAY_DEG( a )		( (a) * 180.0f / M_PI )

static void CG_Replay_Compose( float fov ) {
	float aspect, tx, ty;

	if ( !CG_ModernHUD_EndActive() || cg.showScores || !cgs.glconfig.vidHeight )
		return;
	if ( cgs.gametype == GT_DRAG && CG_DragTourneyDue() )
		return;
	aspect = (float)cgs.glconfig.vidWidth / (float)cgs.glconfig.vidHeight;
	if ( aspect < 1.5f )
		return;
	/* the horizontal field of view as CG_CalcFov widens it */
	tx = tan( fov * M_PI / 360.0f );
	if ( cg_fovAspectAdjust.integer )
		tx *= 0.75f * aspect;
	ty = tx / aspect;
	cg.refdefViewAngles[YAW] += REPLAY_DEG( atan2( ( REPLAY_FRAME_X - 0.5f ) * 2.0f * tx, 1.0f ) );
	cg.refdefViewAngles[PITCH] -= REPLAY_DEG( atan2( ( REPLAY_FRAME_Y - 0.5f ) * 2.0f * ty, 1.0f ) );
}

qboolean CG_Replay_CalcView( void ) {
	centity_t *cent = NULL;
	vec3_t velocity, fwd, delta;
	int t;
	qboolean hold;

	if ( !CG_Replay_Active() )
		return qfalse;
	t = cg.time - replay.loopStart;
	hold = ( replay.kind == REPLAY_KIND_CRASH || replay.kind == REPLAY_KIND_SCORE ) && replay.moment >= 0 &&
	       t > replay.moment + REPLAY_HOLD_AFTER && cgs.gametype != GT_AUTOBALL;

	if ( replay.focus >= 0 && CG_Replay_InView( &cg_entities[replay.focus] ) )
		cent = &cg_entities[replay.focus];
	else if ( replay.focus < 0 )
		cent = CG_Replay_AnyCar();
	if ( cent && !hold && t >= 0 ) {
		VectorCopy( cent->lerpOrigin, replay.target );
		VectorCopy( cent->lerpAngles, replay.targetAngles );
		VectorCopy( cent->currentState.pos.trDelta, velocity );
		replay.haveTarget = qtrue;
	} else {
		VectorClear( velocity );
	}
	if ( !replay.haveTarget )
		return qfalse;		/* the gap before the first run: the end screen's own view */

	/* Autoball: its sideline and goal cameras on the ball */
	if ( cent && cent->currentState.eType == ET_SCRIPTED && CG_Autoball_ReplayView( cent, replay.cut ) ) {
		replay.cut = qfalse;
		CG_Replay_Compose( 90.0f );
		return qtrue;
	}

	if ( CG_TVCam_Track( REPLAY_CAMERA_ID + replay.focus, replay.target, velocity, replay.targetAngles, replay.cut ) ) {
		replay.cut = qfalse;
		CG_Replay_Compose( cg.tvCamFov );
		return qtrue;
	}
	/* no spot sees it: behind and above it */
	AngleVectors( replay.targetAngles, fwd, NULL, NULL );
	fwd[2] = 0.0f;
	VectorNormalize( fwd );
	VectorMA( replay.target, -260.0f, fwd, cg.refdef.vieworg );
	cg.refdef.vieworg[2] += 90.0f;
	VectorSubtract( replay.target, cg.refdef.vieworg, delta );
	vectoangles( delta, cg.refdefViewAngles );
	CG_Replay_Compose( 90.0f );
	return qtrue;
}

/* black in the gap between two runs, fading in and out of each */
void CG_Replay_DrawFade( void ) {
	static vec4_t black = { 0.0f, 0.0f, 0.0f, 1.0f };
	int t;
	float a;

	if ( !CG_Replay_Active() )
		return;
	t = cg.time - replay.loopStart;
	if ( t < 0 || t > replay.length )
		a = 1.0f;
	else if ( t < REPLAY_FADE )
		a = 1.0f - (float)t / REPLAY_FADE;
	else if ( t > replay.length - REPLAY_FADE )
		a = (float)( t - ( replay.length - REPLAY_FADE ) ) / REPLAY_FADE;
	else
		a = 0.0f;
	if ( a <= 0.0f )
		return;
	black[3] = a > 1.0f ? 1.0f : a;
	WS_FillRect( 0, 0, cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, black );
}

/*
===========================================================================
Match replays (client/cl_replays.c records every match): what the demo
archive shows of this one, and R on the end screen to keep it.
===========================================================================
*/

/* "RACE RESULT" -> "Race" */
static void CG_Replay_ModeName( const char *title, char *out, int size ) {
	const char *end = title ? strstr( title, " RESULT" ) : NULL;
	int i, n = end ? end - title : ( title ? (int)strlen( title ) : 0 );
	qboolean start = qtrue;

	if ( n >= size ) n = size - 1;
	for ( i = 0; i < n; i++ ) {
		char c = title[i];
		out[i] = start ? toupper( c ) : tolower( c );
		start = c == ' ' ? qtrue : qfalse;
	}
	out[i] = 0;
	if ( !Q_stricmp( out, "Racing dm" ) ) Q_strncpyz( out, "Racing DM", size );
	else if ( !Q_stricmp( out, "Team racing dm" ) ) Q_strncpyz( out, "Team Racing DM", size );
}

/* the end screen's result, into cl_replayInfo (track, mode, place) */
void CG_Replay_NoteResult( const char *title, const char *pos, const char *of ) {
	static char last[MAX_INFO_STRING];
	char info[MAX_INFO_STRING], track[64], mode[48], place[24];
	const char *msg = CG_ConfigString( CS_MESSAGE );

	if ( !msg || !msg[0] ) msg = COM_SkipPath( cgs.mapname );
	Q_strncpyz( track, msg, sizeof( track ) );
	Q_CleanStr( track );
	COM_StripExtension( track, track, sizeof( track ) );
	CG_Replay_ModeName( title, mode, sizeof( mode ) );
	place[0] = 0;
	if ( cg.snap && cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR && pos && pos[0] )
		Com_sprintf( place, sizeof( place ), "%s%s%s", pos, of && of[0] ? " " : "", of ? of : "" );
	info[0] = 0;
	Info_SetValueForKey( info, "track", track );
	Info_SetValueForKey( info, "mode", mode );
	if ( place[0] ) Info_SetValueForKey( info, "place", place );
	if ( !strcmp( info, last ) )
		return;
	Q_strncpyz( last, info, sizeof( last ) );
	trap_Cvar_Set( "cl_replayInfo", info );
}

/* R on the end screen (the engine shows cgame every key first): keep it */
qboolean CG_Replay_KeyEvent( int key ) {
	char rec[8];

	if ( ( key != 'r' && key != 'R' ) || !cg.snap || cg.snap->ps.pm_type != PM_INTERMISSION )
		return qfalse;
	if ( trap_Key_GetKey( "savereplay" ) > 0 )
		return qfalse;		/* a key of its own: the binding does it */
	trap_Cvar_VariableStringBuffer( "cl_replayRecording", rec, sizeof( rec ) );
	if ( !atoi( rec ) )
		return qfalse;
	trap_SendConsoleCommand( "savereplay\n" );
	return qtrue;
}
