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
Match replays

Every match is recorded on its own (cl_matchReplays, the number kept, 0
off) to demos/replay_<date>_<time>_<map>, without the REC label. The last
cl_matchReplays of them stay; older ones go when a new one is done. To keep
one, "savereplay" (R on the end screen) or "demokeep <file>" (Keep in the
demo archive) drops the replay_ prefix: <date>_<time>_<map>.

Beside each one a .txt in demos/ holds what the archive shows: the info
string cgame put in cl_replayInfo at the end of the match (track, mode,
place), and the date. A recording the player started stays as it is.
===========================================================================
*/

#include "client.h"

#define REPLAY_PREFIX		"replay_"
#define REPLAY_MAX_KEEP		50

cvar_t	*cl_matchReplays;

static struct {
	qboolean	active;			/* the recording going is a match replay */
	qboolean	keep;			/* savereplay: keep it when it ends */
	qboolean	triedMap;		/* started (or not) on this map already */
	char		path[MAX_OSPATH];	/* demos/replay_....dm_NN */
	/* any recording, the player's own too: its label */
	char		recPath[MAX_OSPATH];
	char		date[32];
	int			startTime;		/* cl.snap.serverTime when it started */
} rep;

qboolean CL_Replays_Recording( void ) {
	return rep.active && clc.demorecording;
}

/* demos/x.dm_71 -> demos/x.txt */
static void CL_Replays_InfoPath( const char *demo, char *out, int size ) {
	COM_StripExtension( demo, out, size );
	Q_strcat( out, size, ".txt" );
}

/* a kept name for a replay: the prefix goes */
static qboolean CL_Replays_KeptPath( const char *demo, char *out, int size ) {
	const char *base = COM_SkipPath( (char *)demo );

	if ( Q_stricmpn( base, REPLAY_PREFIX, strlen( REPLAY_PREFIX ) ) )
		return qfalse;
	Com_sprintf( out, size, "demos/%s", base + strlen( REPLAY_PREFIX ) );
	return qtrue;
}

/* demo and its .txt to their kept names; qfalse: not a replay, or taken */
static qboolean CL_Replays_Keep( const char *demo, char *kept, int size ) {
	char from[MAX_OSPATH], to[MAX_OSPATH];

	if ( !CL_Replays_KeptPath( demo, kept, size ) || FS_FileExists( kept ) || !FS_FileExists( demo ) )
		return qfalse;
	FS_Rename( demo, kept );
	if ( !FS_FileExists( kept ) )
		return qfalse;
	CL_Replays_InfoPath( demo, from, sizeof( from ) );
	CL_Replays_InfoPath( kept, to, sizeof( to ) );
	if ( FS_FileExists( from ) )
		FS_Rename( from, to );
	return qtrue;
}

static int QDECL CL_Replays_Compare( const void *a, const void *b ) {
	return Q_stricmp( *(const char **)a, *(const char **)b );
}

/* only the last cl_matchReplays replays stay */
static void CL_Replays_Trim( void ) {
	char ext[32], path[MAX_OSPATH], info[MAX_OSPATH];
	char **files, *replays[1024];
	int count, n = 0, i, keep = cl_matchReplays->integer;

	if ( keep < 1 ) keep = 1;
	if ( keep > REPLAY_MAX_KEEP ) keep = REPLAY_MAX_KEEP;
	Com_sprintf( ext, sizeof( ext ), ".%s%d", DEMOEXT, com_protocol->integer );
	files = FS_ListFiles( "demos", ext, &count );
	for ( i = 0; i < count && n < ARRAY_LEN( replays ); i++ ) {
		if ( !Q_stricmpn( files[i], REPLAY_PREFIX, strlen( REPLAY_PREFIX ) ) )
			replays[n++] = files[i];
	}
	qsort( replays, n, sizeof( replays[0] ), CL_Replays_Compare );	/* the date in the name: oldest first */
	for ( i = 0; i < n - keep; i++ ) {
		Com_sprintf( path, sizeof( path ), "demos/%s", replays[i] );
		CL_Replays_InfoPath( path, info, sizeof( info ) );
		FS_HomeRemove( path );
		if ( FS_FileExists( info ) )
			FS_HomeRemove( info );
	}
	FS_FreeFileList( files );
}

/* the .txt the archive reads: cgame's result, the date and the length */
static void CL_Replays_WriteInfo( const char *demo ) {
	char path[MAX_OSPATH], info[MAX_INFO_STRING];
	fileHandle_t f;
	int length = cl.snap.valid ? ( cl.snap.serverTime - rep.startTime ) / 1000 : 0;

	Cvar_VariableStringBuffer( "cl_replayInfo", info, sizeof( info ) );
	Info_SetValueForKey( info, "date", rep.date );
	if ( length > 0 )
		Info_SetValueForKey( info, "length", va( "%i", length ) );
	{
		char map[MAX_QPATH];
		COM_StripExtension( COM_SkipPath( cl.mapname ), map, sizeof( map ) );
		Info_SetValueForKey( info, "mapfile", map );
	}
	CL_Replays_InfoPath( demo, path, sizeof( path ) );
	f = FS_FOpenFileWrite( path );
	if ( !f )
		return;
	FS_Write( info, strlen( info ), f );
	FS_Write( "\n", 1, f );
	FS_FCloseFile( f );
}

static char final[MAX_OSPATH];	/* the last replay done, where it is now */

const char *CL_Replays_LastPath( void ) {
	return final;
}

/* CL_RecordDemo: a recording started (a replay or the player's own) */
void CL_Replays_RecordStarted( const char *path ) {
	qtime_t now;

	Q_strncpyz( rep.recPath, path, sizeof( rep.recPath ) );
	rep.startTime = cl.snap.valid ? cl.snap.serverTime : cl.serverTime;
	Com_RealTime( &now );
	Com_sprintf( rep.date, sizeof( rep.date ), "%04d-%02d-%02d %02d:%02d", 1900 + now.tm_year, 1 + now.tm_mon,
	             now.tm_mday, now.tm_hour, now.tm_min );
	Cvar_Set( "cl_replayInfo", "" );
}

/* CL_StopRecord_f: a recording is done; its label. A replay: kept or
 * trimmed, and its path returned (NULL for the player's own). */
const char *CL_Replays_Stopped( void ) {
	if ( !rep.active ) {
		if ( rep.recPath[0] && FS_FileExists( rep.recPath ) )
			CL_Replays_WriteInfo( rep.recPath );
		rep.recPath[0] = 0;
		return NULL;
	}
	rep.recPath[0] = 0;
	rep.active = qfalse;
	Cvar_Set( "cl_replayRecording", "0" );
	Q_strncpyz( final, rep.path, sizeof( final ) );
	if ( !FS_FileExists( rep.path ) )
		return NULL;
	CL_Replays_WriteInfo( rep.path );
	if ( rep.keep && CL_Replays_Keep( rep.path, final, sizeof( final ) ) )
		Com_Printf( "Replay kept as %s\n", final );
	CL_Replays_Trim();
	return final;
}

/* a new gamestate: a new map, a new replay */
void CL_Replays_NewMap( void ) {
	if ( CL_Replays_Recording() )
		CL_StopRecord_f();
	rep.triedMap = qfalse;
}

void CL_Replays_Frame( void ) {
	char map[MAX_QPATH], name[MAX_QPATH];
	qtime_t now;

	if ( rep.active && !clc.demorecording ) {
		CL_Replays_Stopped();	/* a write error closed it */
		return;
	}
	if ( rep.active && clc.state != CA_ACTIVE ) {
		CL_StopRecord_f();
		return;
	}
	if ( cl_matchReplays->integer <= 0 || cl_autoRecordDemo->integer || rep.triedMap )
		return;
	if ( clc.state != CA_ACTIVE || clc.demorecording || clc.demoplaying || !cl.mapname[0] )
		return;

	rep.triedMap = qtrue;
	Com_RealTime( &now );
	Q_strncpyz( map, COM_SkipPath( cl.mapname ), sizeof( map ) );
	COM_StripExtension( map, map, sizeof( map ) );
	Com_sprintf( name, sizeof( name ), REPLAY_PREFIX "%04d%02d%02d_%02d%02d%02d_%s", 1900 + now.tm_year,
	             1 + now.tm_mon, now.tm_mday, now.tm_hour, now.tm_min, now.tm_sec, map );
	if ( !CL_RecordDemo( name, qtrue ) )
		return;
	Q_strncpyz( rep.path, CL_RecordingDemoPath(), sizeof( rep.path ) );
	rep.active = qtrue;
	rep.keep = qfalse;
	Cvar_Set( "cl_replayRecording", "1" );
	Cvar_Set( "cl_replaySaved", "0" );
}

void CL_Replays_KeepCurrent( void ) {
	rep.keep = qtrue;
	Cvar_Set( "cl_replaySaved", "1" );
}

/* savereplay: keep the match being recorded */
static void CL_Replays_Save_f( void ) {
	if ( !CL_Replays_Recording() ) {
		Com_Printf( "No match replay is being recorded.\n" );
		return;
	}
	CL_Replays_KeepCurrent();
	Com_Printf( "This match's replay will be kept.\n" );
}

/* demokeep <file>: keep a replay from the archive */
static void CL_Replays_Keep_f( void ) {
	char demo[MAX_OSPATH], kept[MAX_OSPATH];
	const char *arg;

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "demokeep <file in demos/>\n" );
		return;
	}
	arg = Cmd_Argv( 1 );
	if ( strchr( arg, '/' ) || strchr( arg, '\\' ) || strstr( arg, ".." ) )
		return;
	Com_sprintf( demo, sizeof( demo ), "demos/%s", arg );
	if ( CL_Replays_Recording() && !Q_stricmp( demo, rep.path ) ) {
		CL_Replays_Save_f();
		return;
	}
	if ( CL_Replays_Keep( demo, kept, sizeof( kept ) ) )
		Com_Printf( "Replay kept as %s\n", kept );
	else
		Com_Printf( "%s is no replay to keep.\n", arg );
}

/* demodelete <file in demos/>: a recording and its label go */
static void CL_Replays_Delete_f( void ) {
	char demo[MAX_OSPATH], info[MAX_OSPATH];
	const char *arg;

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "demodelete <file in demos/>\n" );
		return;
	}
	arg = Cmd_Argv( 1 );
	if ( !arg[0] || strchr( arg, '/' ) || strchr( arg, '\\' ) || strstr( arg, ".." ) || !strstr( arg, "." DEMOEXT ) )
		return;
	Com_sprintf( demo, sizeof( demo ), "demos/%s", arg );
	if ( !FS_FileExists( demo ) ) {
		Com_Printf( "No recording %s.\n", arg );
		return;
	}
	if ( clc.demorecording && !Q_stricmp( demo, CL_RecordingDemoPath() ) ) {
		Com_Printf( "%s is being recorded.\n", arg );
		return;
	}
	if ( clc.demoplaying ) {
		Com_Printf( "Stop the playback first.\n" );
		return;
	}
	CL_Replays_InfoPath( demo, info, sizeof( info ) );
	FS_HomeRemove( demo );
	if ( FS_FileExists( info ) )
		FS_HomeRemove( info );
	Com_Printf( "Deleted %s\n", arg );
}

void CL_Replays_Init( void ) {
	cl_matchReplays = Cvar_Get( "cl_matchReplays", "5", CVAR_ARCHIVE );
	Cvar_CheckRange( cl_matchReplays, 0, REPLAY_MAX_KEEP, qtrue );
	Cvar_Get( "cl_replayRecording", "0", CVAR_ROM );
	Cvar_Get( "cl_replaySaved", "0", CVAR_ROM );
	Cvar_Get( "cl_replayInfo", "", CVAR_TEMP );
	Cmd_AddCommand( "savereplay", CL_Replays_Save_f );
	Cmd_AddCommand( "demokeep", CL_Replays_Keep_f );
	Cmd_AddCommand( "demodelete", CL_Replays_Delete_f );
}
