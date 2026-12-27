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

#include "cg_local.h"
#include "cg_race_gap.h"
#include "cg_race_result.h"

#define MAX_GHOST_FILE_SIZE ( 2 * 1024 * 1024 )
#define CG_GHOST_SAMPLE_MIN_DISTANCE 72.0f
#define CG_GHOST_SAMPLE_MAX_INTERVAL 150
#define CG_GHOST_SAMPLE_MIN_TURN_INTERVAL 20
#define CG_GHOST_SAMPLE_TURN_DEGREES 8.0f

static cgRaceSplitHistory_t s_raceSplitHistory[MAX_CLIENTS];
/* Also allow clients that joined after the raceTime command to show standings. */
static qboolean s_raceOrderActive = qtrue;

static qboolean CG_LoadGhostFile( const char *path, const char *expectedMap, int expectedTrackLength, int expectedTrackReversed, const char *expectedVehicle, int declaredBestTime,
                ghostRecording_t *target, int *bestTimeOut, char *vehicleOut, int vehicleOutSize, char *pathOut, int pathOutSize );
static qboolean CG_WriteGhostFile( const char *path, const char *mapname, int trackLength, int trackReversed, const char *vehicle, int bestLapTime, qboolean clean, const ghostRecording_t *recording );
static void CG_CleanupPersonalGhostsForVariant( const char *mapname, int trackLength, int trackReversed, const char *vehicle );
static qboolean CG_FindGhostRecyclePathForVariant( const char *mapname, int trackLength, int trackReversed, const char *vehicle, char *pathOut, int pathOutSize );

typedef struct ghostRetentionEntry_s {
        char path[MAX_QPATH];
        int bestTimeMs;
} ghostRetentionEntry_t;

static char s_ghostRetentionFileList[4096];
static ghostRetentionEntry_t s_ghostRetentionEntries[128];
static ghostRecording_t s_ghostRetentionScratchRecording;

static void QDECL CG_GhostDebugPrint( const char *fmt, ... ) {
	va_list argptr;
	char text[1024];

	if ( !cg_ghostDebug.integer ) {
		return;
	}

	va_start( argptr, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, argptr );
	va_end( argptr );

	if (cg_developer.integer) CG_Printf( "CG_GhostDebug: %s\n", text );
}

static void CG_ChopNewline( char *value ) {
	char *cursor;

	if ( !value ) {
		return;
	}

	for ( cursor = value; *cursor; cursor++ ) {
		if ( *cursor == '\n' || *cursor == '\r' ) {
			*cursor = '\0';
			break;
		}
	}
}

static qboolean CG_GhostLineMatchesKey( const char *line, const char *key ) {
        int keyLen;
        char delimiter;

        if ( !line || !key || !key[0] ) {
                return qfalse;
        }

        keyLen = strlen( key );
        if ( Q_stricmpn( line, key, keyLen ) ) {
                return qfalse;
        }

        delimiter = line[keyLen];
        return delimiter == '\0' || delimiter == ' ' || delimiter == '\t' || delimiter == '\n' || delimiter == '\r';
}


static void CG_GetGhostTrackVariant( int *trackLengthOut, int *trackReversedOut ) {
        const char *serverInfo = CG_ConfigString( CS_SERVERINFO );
        int trackLength = atoi( Info_ValueForKey( serverInfo, "g_trackLength" ) );
        int trackReversed = atoi( Info_ValueForKey( serverInfo, "g_trackReversed" ) );

        if ( trackLength < 0 || trackLength > 2 ) {
                trackLength = 0;
        }

        if ( trackReversed ) {
                trackReversed = 1;
        }

        if ( trackLengthOut ) {
                *trackLengthOut = trackLength;
        }

        if ( trackReversedOut ) {
                *trackReversedOut = trackReversed;
        }
}

static qboolean CG_GhostFilenameMatchesVariant( const char *filenameNoExt, const char *mapname, int trackLength, int trackReversed ) {
        int mapLen;
        char variantPrefix[32];

        if ( !filenameNoExt || !filenameNoExt[0] || !mapname || !mapname[0] ) {
                return qfalse;
        }

        mapLen = strlen( mapname );

        if ( Q_stricmpn( filenameNoExt, mapname, mapLen ) ) {
                return qfalse;
        }

        Com_sprintf( variantPrefix, sizeof( variantPrefix ), "_tl%d_rev%d_", trackLength, trackReversed );
        return !Q_stricmpn( filenameNoExt + mapLen, variantPrefix, strlen( variantPrefix ) );
}

static int CG_GhostRetentionCompare( const ghostRetentionEntry_t *a, const ghostRetentionEntry_t *b ) {
        if ( a->bestTimeMs <= 0 && b->bestTimeMs <= 0 ) {
                return Q_stricmp( a->path, b->path );
        }
        if ( a->bestTimeMs <= 0 ) {
                return 1;
        }
        if ( b->bestTimeMs <= 0 ) {
                return -1;
        }
        if ( a->bestTimeMs < b->bestTimeMs ) {
                return -1;
        }
        if ( a->bestTimeMs > b->bestTimeMs ) {
                return 1;
        }
        return Q_stricmp( a->path, b->path );
}

static int CG_CollectGhostRetentionEntriesForVariant( const char *mapname, int trackLength, int trackReversed, const char *vehicle ) {
        int fileCount;
        int offset;
        int i;
        int entryCount = 0;

        if ( !mapname || !mapname[0] ) {
                return 0;
        }

        fileCount = trap_FS_GetFileList( "ghosts", ".ghost", s_ghostRetentionFileList, sizeof( s_ghostRetentionFileList ) );
        offset = 0;

        for ( i = 0; i < fileCount; ++i ) {
                const char *filename = s_ghostRetentionFileList + offset;
                char cleanName[MAX_QPATH];
                char fullPath[MAX_QPATH];
                int bestTimeMs = 0;

                offset += strlen( filename ) + 1;
                if ( !filename[0] ) {
                        continue;
                }

                Q_strncpyz( cleanName, filename, sizeof( cleanName ) );
                COM_StripExtension( cleanName, cleanName, sizeof( cleanName ) );

                if ( !CG_GhostFilenameMatchesVariant( cleanName, mapname, trackLength, trackReversed ) ) {
                        continue;
                }

                if ( entryCount >= (int)( sizeof( s_ghostRetentionEntries ) / sizeof( s_ghostRetentionEntries[0] ) ) ) {
                        break;
                }

                Com_sprintf( fullPath, sizeof( fullPath ), "ghosts/%s", filename );
                if ( !CG_LoadGhostFile( fullPath, mapname, trackLength, trackReversed, vehicle, 0, &s_ghostRetentionScratchRecording, &bestTimeMs, NULL, 0, NULL, 0 ) ) {
                        continue;
                }

                Q_strncpyz( s_ghostRetentionEntries[entryCount].path, fullPath, sizeof( s_ghostRetentionEntries[entryCount].path ) );
                s_ghostRetentionEntries[entryCount].bestTimeMs = bestTimeMs;
                entryCount++;
        }

        return entryCount;
}

static void CG_SortGhostRetentionEntries( int entryCount ) {
        int i;
        for ( i = 1; i < entryCount; ++i ) {
                int j = i;
                ghostRetentionEntry_t key = s_ghostRetentionEntries[i];
                while ( j > 0 && CG_GhostRetentionCompare( &key, &s_ghostRetentionEntries[j - 1] ) < 0 ) {
                        s_ghostRetentionEntries[j] = s_ghostRetentionEntries[j - 1];
                        --j;
                }
                s_ghostRetentionEntries[j] = key;
        }
}

static void CG_DeactivateGhostFile( const char *path, int bestTimeMs ) {
        fileHandle_t file;
        char line[128];

        if ( !path || !path[0] ) {
                return;
        }

        if ( trap_FS_FOpenFile( path, &file, FS_WRITE ) < 0 ) {
                CG_Printf( "CG_Ghost: failed to deactivate %s\n", path );
                return;
        }

        trap_FS_Write( "map __disabled__\n", 17, file );
        Com_sprintf( line, sizeof( line ), "best_time_ms %d\n", bestTimeMs > 0 ? bestTimeMs : 999999999 );
        trap_FS_Write( line, strlen( line ), file );
        trap_FS_Write( "frames 0\n", 9, file );
        trap_FS_FCloseFile( file );
}

static void CG_CleanupPersonalGhostsForVariant( const char *mapname, int trackLength, int trackReversed, const char *vehicle ) {
        int entryCount;
        int i;

        if ( !mapname || !mapname[0] ) {
                return;
        }

        entryCount = CG_CollectGhostRetentionEntriesForVariant( mapname, trackLength, trackReversed, vehicle );
        CG_SortGhostRetentionEntries( entryCount );

        for ( i = 5; i < entryCount; ++i ) {
                CG_DeactivateGhostFile( s_ghostRetentionEntries[i].path, s_ghostRetentionEntries[i].bestTimeMs );
        }
}

static qboolean CG_FindGhostRecyclePathForVariant( const char *mapname, int trackLength, int trackReversed, const char *vehicle, char *pathOut, int pathOutSize ) {
        int entryCount;

        if ( !pathOut || pathOutSize <= 0 ) {
                return qfalse;
        }
        pathOut[0] = '\0';

        if ( !mapname || !mapname[0] ) {
                return qfalse;
        }

        entryCount = CG_CollectGhostRetentionEntriesForVariant( mapname, trackLength, trackReversed, vehicle );

        if ( entryCount < 5 ) {
                return qfalse;
        }

        CG_SortGhostRetentionEntries( entryCount );

        Q_strncpyz( pathOut, s_ghostRetentionEntries[entryCount - 1].path, pathOutSize );
        return qtrue;
}

static void CG_ResetPersonalGhost( void ) {
        memset( &cg.ghostPlayback, 0, sizeof( cg.ghostPlayback ) );
        cg.personalGhostAvailable = qfalse;
        cg.personalGhostBestTime = 0;
        cg.personalGhostVehicle[0] = '\0';
        cg.personalGhostPath[0] = '\0';
}

static qboolean CG_SelectGhostFrames( ghostRecording_t *recording, int targetOffset, ghostFrame_t **previous, ghostFrame_t **next, float *lerp ) {
        int i;

        if ( !recording || !recording->valid || recording->frameCount <= 0 ) {
                return qfalse;
        }

        *previous = &recording->frames[recording->startIndex];
        *next = *previous;
        *lerp = 0.0f;

        if ( targetOffset <= (*previous)->timeOffset ) {
                return qtrue;
        }

        for ( i = 1; i < recording->frameCount; i++ ) {
                int index = ( recording->startIndex + i ) % MAX_GHOST_FRAMES;
                ghostFrame_t *candidate = &recording->frames[index];

                if ( targetOffset <= candidate->timeOffset ) {
                        *next = candidate;
                        if ( candidate->timeOffset != (*previous)->timeOffset ) {
                                *lerp = (float)( targetOffset - (*previous)->timeOffset ) /
                                        (float)( candidate->timeOffset - (*previous)->timeOffset );
                        }
                        return qtrue;
                }

                *previous = candidate;
        }

        return qtrue;
}

/*
=================
CG_GhostPlaybackMode

Effective ghost playback mode: 0 off, 1 personal, 2 server base,
3 ladder opponent.
Ghosts are only shown in Ghost Race (GT_GHOST); every other gametype races
without a ghost. Laps are still recorded there (personal ghost files feed
the bot routes, the server uploads lap ghosts to the ladder).
cg_ghostPlayback is the player's archived preference and is never rewritten
by the game. A value of 0 means "automatic": the personal ghost for the
current car, falling back to the server base ghost when no personal ghost
exists. A ladder ghost picked in the Ghost Race picker always wins;
cg_ghostPlayback 3 ("ladder opponent") opens the picker like automatic mode
and falls back to it while nothing is picked.
=================
*/
int CG_GhostPlaybackMode( void ) {
        int mode = cg_ghostPlayback.integer;

        if ( cgs.gametype != GT_GHOST ) {
                return 0;
        }

        if ( mode < 0 || mode > 3 ) {
                mode = 0;
        }

        if ( cg.ladderGhostSelected >= 0 ) {
                return 3;
        }

        if ( mode == 0 || mode == 3 ) {
                if ( cg.personalGhostSearchValid && !cg.personalGhostSearchFound && cg.baseGhostAvailable ) {
                        return 2;
                }
                return 1;
        }

        return mode;
}

static ghostRecording_t *CG_GetActiveGhostRecording( void ) {
        switch ( CG_GhostPlaybackMode() ) {
        case 1:
                return cg.ghostPlayback.valid ? &cg.ghostPlayback : NULL;
        case 2:
                return cg.baseGhost.valid ? &cg.baseGhost : NULL;
        case 3:
                return cg.ladderGhost.valid ? &cg.ladderGhost : NULL;
        default:
                return NULL;
        }
}

void CG_ResetBaseGhost( void ) {
        memset( &cg.baseGhost, 0, sizeof( cg.baseGhost ) );
        cg.baseGhostAvailable = qfalse;
        cg.baseGhostStatusKnown = qfalse;
        cg.baseGhostTransferPending = qfalse;
        cg.baseGhostTransferFailed = qfalse;
        cg.baseGhostTransferExpected = 0;
        cg.baseGhostTransferReceived = 0;
        cg.baseGhostTransferFirstTime = 0;
        cg.baseGhostTransferBestTime = 0;
        cg.baseGhostBestTime = 0;
        cg.baseGhostVehicle[0] = '\0';
        cg.baseGhostPath[0] = '\0';
}

void CG_LoadPersonalGhost( void ) {
        static ghostRecording_t candidateRecording;
        char mapname[MAX_QPATH];
        char fileList[4096];
        int fileCount;
        int offset;
        int i;
        int trackLength = 0;
        int trackReversed = 0;
        int bestTime = 0;
        const char *vehicle;
        qboolean foundRecording = qfalse;
        qboolean sameSearchKey;

        if ( !cg.snap || cg.snap->ps.clientNum >= MAX_CLIENTS ) {
                return;
        }

        if ( !cgs.clientinfo[cg.snap->ps.clientNum].infoValid ) {
                return;
        }
        vehicle = cgs.clientinfo[cg.snap->ps.clientNum].modelName;
        if ( !vehicle || !vehicle[0] ) {
                return;
        }

        COM_StripExtension( COM_SkipPath( cgs.mapname ), mapname, sizeof( mapname ) );
        if ( !mapname[0] ) {
                return;
        }

        CG_GetGhostTrackVariant( &trackLength, &trackReversed );

        sameSearchKey = cg.personalGhostSearchValid &&
                !Q_stricmp( cg.personalGhostSearchMap, mapname ) &&
                cg.personalGhostSearchTrackLength == trackLength &&
                cg.personalGhostSearchTrackReversed == trackReversed &&
                !Q_stricmp( cg.personalGhostSearchVehicle, vehicle );
        if ( sameSearchKey ) {
                if ( !cg.personalGhostSearchFound ) {
                        return;
                }
                if ( cg.personalGhostAvailable && cg.ghostPlayback.valid ) {
                        return;
                }

                if ( CG_LoadGhostFile( cg.personalGhostSearchPath, mapname, trackLength, trackReversed,
                        cg.personalGhostSearchVehicle, cg.personalGhostSearchBestTime,
                        &candidateRecording, &bestTime, cg.personalGhostVehicle, sizeof( cg.personalGhostVehicle ),
                        cg.personalGhostPath, sizeof( cg.personalGhostPath ) ) ) {
                        cg.ghostPlayback = candidateRecording;
                        cg.personalGhostAvailable = qtrue;
                        cg.personalGhostBestTime = bestTime;
                        return;
                }

                CG_GhostDebugPrint( "Cached personal ghost unavailable; refreshing lookup for %s/tl%d/rev%d/vehicle=%s",
                        mapname, trackLength, trackReversed, vehicle );
                cg.personalGhostSearchValid = qfalse;
        }

        CG_ResetPersonalGhost();
        cg.personalGhostSearchValid = qtrue;
        cg.personalGhostSearchFound = qfalse;
        cg.personalGhostSearchTrackLength = trackLength;
        cg.personalGhostSearchTrackReversed = trackReversed;
        cg.personalGhostSearchBestTime = 0;
        Q_strncpyz( cg.personalGhostSearchMap, mapname, sizeof( cg.personalGhostSearchMap ) );
        Q_strncpyz( cg.personalGhostSearchVehicle, vehicle, sizeof( cg.personalGhostSearchVehicle ) );
        cg.personalGhostSearchPath[0] = '\0';

        fileCount = trap_FS_GetFileList( "ghosts", ".ghost", fileList, sizeof( fileList ) );
        offset = 0;

        for ( i = 0; i < fileCount; ++i ) {
                const char *filename = fileList + offset;
                char cleanName[MAX_QPATH];
                char path[MAX_QPATH];
                int candidateTime = 0;
                char candidateVehicle[MAX_QPATH] = "";
                char candidatePath[MAX_QPATH] = "";

                offset += strlen( filename ) + 1;

                if ( !filename[0] ) {
                        continue;
                }

                Q_strncpyz( cleanName, filename, sizeof( cleanName ) );
                COM_StripExtension( cleanName, cleanName, sizeof( cleanName ) );

                if ( !CG_GhostFilenameMatchesVariant( cleanName, mapname, trackLength, trackReversed ) ) {
                        continue;
                }

                Com_sprintf( path, sizeof( path ), "ghosts/%s", filename );

                if ( !CG_LoadGhostFile( path, mapname, trackLength, trackReversed, vehicle, 0, &candidateRecording, &candidateTime, candidateVehicle, sizeof( candidateVehicle ), candidatePath, sizeof( candidatePath ) ) ) {
                        continue;
                }

                if ( !foundRecording || ( candidateTime > 0 && ( bestTime <= 0 || candidateTime < bestTime ) ) ) {
                        cg.ghostPlayback = candidateRecording;
                        bestTime = candidateTime;
                        Q_strncpyz( cg.personalGhostVehicle, candidateVehicle, sizeof( cg.personalGhostVehicle ) );
                        Q_strncpyz( cg.personalGhostPath, candidatePath, sizeof( cg.personalGhostPath ) );
                        Q_strncpyz( cg.personalGhostSearchVehicle, candidateVehicle, sizeof( cg.personalGhostSearchVehicle ) );
                        Q_strncpyz( cg.personalGhostSearchPath, candidatePath, sizeof( cg.personalGhostSearchPath ) );
                        cg.personalGhostSearchBestTime = candidateTime;
                        foundRecording = qtrue;
                }
        }

        if ( foundRecording ) {
                cg.personalGhostAvailable = qtrue;
                cg.personalGhostBestTime = bestTime;
                cg.personalGhostSearchFound = qtrue;
        }
}


static qboolean CG_LoadGhostFile( const char *path, const char *expectedMap, int expectedTrackLength, int expectedTrackReversed, const char *expectedVehicle, int declaredBestTime, ghostRecording_t *target, int *bestTimeOut, char *vehicleOut, int vehicleOutSize, char *pathOut, int pathOutSize ) {
	fileHandle_t file;
	int length;
	static char buffer[MAX_GHOST_FILE_SIZE+1];
	char *line;
	char mapName[MAX_QPATH] = "";
	char vehicle[MAX_QPATH] = "";
	int trackLength = -1;
	int trackReversed = -1;
	int bestTimeMs = 0;
//	int expectedFrames = 0;
	int frameCount = 0;
	int lastOffset = 0;
	int lineNumber = 1;

	if ( !target ) {
		return qfalse;
	}

	memset( target, 0, sizeof( *target ) );

	if ( !path || !path[0] ) {
		return qfalse;
	}

	length = trap_FS_FOpenFile( path, &file, FS_READ );
	if ( length <= 0 ) {
		CG_Printf( "CG_Ghost: could not open %s\n", path );
		return qfalse;
	}

	if ( length > MAX_GHOST_FILE_SIZE ) {
		trap_FS_FCloseFile( file );
		CG_Printf( "CG_Ghost: %s too large (%d bytes)\n", path, length );
		return qfalse;
	}

	trap_FS_Read( buffer, length, file );
	buffer[length] = '\0';
	trap_FS_FCloseFile( file );

	CG_GhostDebugPrint( "Loading ghost '%s' (expected map='%s' tl=%d rev=%d vehicle='%s')",
                path, expectedMap ? expectedMap : "", expectedTrackLength, expectedTrackReversed, expectedVehicle ? expectedVehicle : "" );

	line = buffer;

	while ( line && *line ) {
		char *cursor = line;
		char preview[256];

		while ( *cursor == ' ' || *cursor == '\t' ) {
			++cursor;
		}

		if ( cursor[0] == '\xEF' && cursor[1] == '\xBB' && cursor[2] == '\xBF' ) {
			cursor += 3;
		}

		Q_strncpyz( preview, cursor, sizeof( preview ) );
		CG_ChopNewline( preview );

		if ( cg_ghostDebug.integer >= 2 ) {
			CG_GhostDebugPrint( "%s line %d: %s", path, lineNumber, preview );
		}

		if ( cursor[0] == '\0' || cursor[0] == '#' ) {
			goto nextLine;
		}

		if ( CG_GhostLineMatchesKey( cursor, "map" ) ) {
			const char *value = cursor + 3;
			while ( *value == ' ' || *value == '\t' ) {
				++value;
			}
			Q_strncpyz( mapName, value, sizeof( mapName ) );
			CG_ChopNewline( mapName );
			CG_GhostDebugPrint( "%s line %d: map set to '%s'", path, lineNumber, mapName );
			goto nextLine;
		}

		if ( CG_GhostLineMatchesKey( cursor, "vehicle" ) ) {
			const char *value = cursor + 7;
			while ( *value == ' ' || *value == '\t' ) {
				++value;
			}
			Q_strncpyz( vehicle, value, sizeof( vehicle ) );
			CG_ChopNewline( vehicle );
			CG_GhostDebugPrint( "%s line %d: vehicle set to '%s'", path, lineNumber, vehicle );
			goto nextLine;
		}

		if ( CG_GhostLineMatchesKey( cursor, "track_length" ) ) {
			const char *value = cursor + 12;
			while ( *value == ' ' || *value == '\t' ) {
				++value;
			}
			trackLength = atoi( value );
			CG_GhostDebugPrint( "%s line %d: track_length set to %d", path, lineNumber, trackLength );
			goto nextLine;
		}

		if ( CG_GhostLineMatchesKey( cursor, "track_reversed" ) ) {
			const char *value = cursor + 14;
			while ( *value == ' ' || *value == '\t' ) {
				++value;
			}
			trackReversed = atoi( value ) ? 1 : 0;
			CG_GhostDebugPrint( "%s line %d: track_reversed set to %d", path, lineNumber, trackReversed );
			goto nextLine;
		}

		if ( CG_GhostLineMatchesKey( cursor, "best_time_ms" ) ) {
			const char *value = cursor + 12;
			while ( *value == ' ' || *value == '\t' ) {
				++value;
			}
			bestTimeMs = atoi( value );
			CG_GhostDebugPrint( "%s line %d: best_time_ms set to %d", path, lineNumber, bestTimeMs );
			goto nextLine;
		}

		if ( CG_GhostLineMatchesKey( cursor, "frames" ) ) {
			goto nextLine;
		}

                if ( ( cursor[0] >= '0' && cursor[0] <= '9' ) || cursor[0] == '-' ) {
                        ghostFrame_t *frame;
                        float ox = 0.0f, oy = 0.0f, oz = 0.0f;
                        float ax = 0.0f, ay = 0.0f, az = 0.0f;
                        float vx = 0.0f, vy = 0.0f, vz = 0.0f;
                        int buttons = 0, forwardmove = 0, upmove = 0;
                        int parsed = 0;
                        char *parseCursor;
                        qboolean extraTokens = qfalse;

                        if ( frameCount >= MAX_GHOST_FRAMES ) {
                                goto nextLine;
                        }

                        frame = &target->frames[frameCount];
                        frame->required = qfalse;
                        parseCursor = cursor;

                        while ( parsed < 13 ) {
                                char *token = COM_ParseExt( &parseCursor, qfalse );

                                if ( !token[0] ) {
                                        break;
                                }

                                switch ( parsed ) {
                                case 0:
                                        frame->timeOffset = atoi( token );
                                        break;
                                case 1:
                                        ox = atof( token );
                                        break;
                                case 2:
                                        oy = atof( token );
                                        break;
                                case 3:
                                        oz = atof( token );
                                        break;
                                case 4:
                                        ax = atof( token );
                                        break;
                                case 5:
                                        ay = atof( token );
                                        break;
                                case 6:
                                        az = atof( token );
                                        break;
                                case 7:
                                        vx = atof( token );
                                        break;
                                case 8:
                                        vy = atof( token );
                                        break;
                                case 9:
                                        vz = atof( token );
                                        break;
                                case 10:
                                        buttons = atoi( token );
                                        break;
                                case 11:
                                        forwardmove = atoi( token );
                                        break;
                                case 12:
                                        upmove = atoi( token );
                                        break;
                                }

                                parsed++;
                        }

                        if ( parsed == 13 ) {
                                char *extra = COM_ParseExt( &parseCursor, qfalse );

                                if ( extra && extra[0] ) {
                                        extraTokens = qtrue;
                                        parsed++;
                                }
                        }

                        if ( parsed == 13 && !extraTokens ) {
                                VectorSet( frame->origin, ox, oy, oz );
                                VectorSet( frame->angles, ax, ay, az );
                                VectorSet( frame->velocity, vx, vy, vz );
                                frame->buttons = buttons;
                                frame->forwardmove = forwardmove;
                                frame->upmove = upmove;
                                lastOffset = frame->timeOffset;
                                frameCount++;

                                if ( cg_ghostDebug.integer >= 2 || ( cg_ghostDebug.integer && frameCount <= 5 ) ) {
                                        CG_GhostDebugPrint( "%s line %d: frame %d offset %d pos(%.3f %.3f %.3f) ang(%.3f %.3f %.3f) vel(%.3f %.3f %.3f)",
                                                path, lineNumber, frameCount, frame->timeOffset,
                                                frame->origin[0], frame->origin[1], frame->origin[2],
                                                frame->angles[0], frame->angles[1], frame->angles[2],
                                                frame->velocity[0], frame->velocity[1], frame->velocity[2] );
                                }
                        } else {
                                CG_GhostDebugPrint( "%s line %d: could not parse frame (fields=%d) from '%s'",
                                        path, lineNumber, parsed, preview );
                        }
                }
nextLine:
		if ( !line ) {
			break;
		}

		while ( *line && *line != '\n' && *line != '\r' ) {
			line++;
		}

		while ( *line == '\n' || *line == '\r' ) {
			*line = '\0';
			line++;
		}

		lineNumber++;
	}

	CG_GhostDebugPrint( "%s summary: map='%s' tl=%d rev=%d vehicle='%s' frames=%d duration=%d bestTimeMs=%d", path, mapName, trackLength, trackReversed, vehicle, frameCount, lastOffset, bestTimeMs );

	if ( expectedMap && expectedMap[0] && ( !mapName[0] || Q_stricmp( expectedMap, mapName ) ) ) {
			CG_Printf( "CG_Ghost: %s map '%s' does not match '%s'\n", path, mapName, expectedMap );
			return qfalse;
	}

	if ( expectedTrackLength >= 0 && ( trackLength < 0 || trackLength != expectedTrackLength ) ) {
		CG_Printf( "CG_Ghost: %s track_length '%d' does not match '%d'\n", path, trackLength, expectedTrackLength );
		return qfalse;
	}

	if ( expectedTrackReversed >= 0 && ( trackReversed < 0 || trackReversed != expectedTrackReversed ) ) {
		CG_Printf( "CG_Ghost: %s track_reversed '%d' does not match '%d'\n", path, trackReversed, expectedTrackReversed );
		return qfalse;
	}

	if ( expectedVehicle && expectedVehicle[0] && ( !vehicle[0] || Q_stricmp( vehicle, expectedVehicle ) ) ) {
		CG_GhostDebugPrint( "%s vehicle '%s' does not match required vehicle '%s'", path, vehicle[0] ? vehicle : "<missing>", expectedVehicle );
		return qfalse;
	}

	if ( frameCount <= 1 ) {
		CG_Printf( "CG_Ghost: %s has no usable frames\n", path );
		return qfalse;
	}

	target->frameCount = frameCount;
	target->startIndex = 0;
	target->writeIndex = frameCount % MAX_GHOST_FRAMES;
	target->duration = lastOffset;
	target->valid = qtrue;

	if ( bestTimeOut ) {
		*bestTimeOut = declaredBestTime > 0 ? declaredBestTime : bestTimeMs;
	}

	if ( vehicleOut && vehicleOutSize > 0 ) {
		Q_strncpyz( vehicleOut, vehicle[0] ? vehicle : expectedVehicle, vehicleOutSize );
	}

	if ( pathOut && pathOutSize > 0 ) {
		Q_strncpyz( pathOut, path, pathOutSize );
	}

	return qtrue;
}
/*
=================
CG_LoadLadderGhostFile

Loads a cached ladder ghost (ghosts/ladder/...) into cg.ladderGhost. Any
vehicle is accepted: the player picked this ghost on purpose.
=================
*/
qboolean CG_LoadLadderGhostFile( const char *path, int lapMs ) {
        char mapname[MAX_QPATH];
        int trackLength = 0;
        int trackReversed = 0;
        int bestTime = 0;

        COM_StripExtension( COM_SkipPath( cgs.mapname ), mapname, sizeof( mapname ) );
        CG_GetGhostTrackVariant( &trackLength, &trackReversed );
        return CG_LoadGhostFile( path, mapname, trackLength, trackReversed, NULL, lapMs,
                &cg.ladderGhost, &bestTime, NULL, 0, NULL, 0 );
}

qboolean CG_LoadGhostFromFile( const char *path, const char *expectedMap, const char *expectedVehicle, int declaredBestTime ) {
        int trackLength = 0;
        int trackReversed = 0;
        const char *vehicleFilter = expectedVehicle;

        if ( vehicleFilter && !Q_stricmp( vehicleFilter, "any" ) ) {
                vehicleFilter = NULL;
        }

        CG_ResetBaseGhost();

        CG_GetGhostTrackVariant( &trackLength, &trackReversed );

        cg.baseGhostAvailable = CG_LoadGhostFile( path, expectedMap, trackLength, trackReversed, vehicleFilter, declaredBestTime, &cg.baseGhost, &cg.baseGhostBestTime, cg.baseGhostVehicle, sizeof( cg.baseGhostVehicle ), cg.baseGhostPath, sizeof( cg.baseGhostPath ) );
        cg.baseGhostStatusKnown = qtrue;
        cg.baseGhostTransferFailed = !cg.baseGhostAvailable;

        return cg.baseGhostAvailable;
}

static void CG_CompactGhostRecording( void ) {
	int readIndex;
	int writeIndex = 0;
	int ordinaryIndex = 0;
	int originalCount = cg.ghostRecording.frameCount;

	if ( originalCount < 4 ) {
		return;
	}

	for ( readIndex = 0; readIndex < originalCount; ++readIndex ) {
		ghostFrame_t *frame = &cg.ghostRecording.frames[readIndex];
		qboolean keep = frame->required || readIndex == 0 || readIndex == originalCount - 1;

		if ( !keep ) {
			keep = ( ordinaryIndex % 2 == 0 ) ? qtrue : qfalse;
			ordinaryIndex++;
		}

		if ( keep ) {
			if ( writeIndex != readIndex ) {
				cg.ghostRecording.frames[writeIndex] = *frame;
			}
			writeIndex++;
		}
	}

	cg.ghostRecording.frameCount = writeIndex;
	cg.ghostRecording.writeIndex = writeIndex;
	cg.ghostRecording.startIndex = 0;
	cg.ghostRecording.duration = cg.ghostRecording.frames[writeIndex - 1].timeOffset;
}

static qboolean CG_StoreGhostRecordingFrame( int timeOffset, const playerState_t *ps, qboolean required ) {
	usercmd_t cmd;
	ghostFrame_t *frame;

	if ( !ps || cg.ghostRecordingOverflowed ) {
		return qfalse;
	}

	if ( cg.ghostRecording.frameCount >= MAX_GHOST_FRAMES ) {
		CG_CompactGhostRecording();
		if ( cg.ghostRecording.frameCount >= MAX_GHOST_FRAMES ) {
			cg.ghostRecordingOverflowed = qtrue;
			cg.ghostRecording.valid = qfalse;
			CG_Printf( "CG_Ghost: recording buffer full of required anchors; refusing to save an incomplete ghost\n" );
			return qfalse;
		}
	}

	if ( cg.ghostRecording.frameCount > 0 &&
		timeOffset < cg.ghostRecordingLastSampleTime ) {
		timeOffset = cg.ghostRecordingLastSampleTime;
	}

	frame = &cg.ghostRecording.frames[cg.ghostRecording.frameCount];
	frame->timeOffset = timeOffset;
	frame->required = required;
	VectorCopy( ps->origin, frame->origin );
	VectorCopy( ps->viewangles, frame->angles );
	VectorCopy( ps->velocity, frame->velocity );
	trap_GetUserCmd( trap_GetCurrentCmdNumber(), &cmd );
	frame->buttons = cmd.buttons;
	frame->forwardmove = cmd.forwardmove;
	frame->upmove = cmd.upmove;

	cg.ghostRecording.frameCount++;
	cg.ghostRecording.writeIndex = cg.ghostRecording.frameCount;
	cg.ghostRecording.startIndex = 0;
	cg.ghostRecording.duration = timeOffset;
	cg.ghostRecording.valid = cg.ghostRecording.frameCount > 1;
	cg.ghostRecordingHasLastSample = qtrue;
	cg.ghostRecordingLastSampleTime = timeOffset;
	cg.ghostRecordingLastCheckpoint = ps->stats[STAT_NEXT_CHECKPOINT];
	VectorCopy( ps->origin, cg.ghostRecordingLastSampleOrigin );
	VectorCopy( ps->viewangles, cg.ghostRecordingLastSampleAngles );
	return qtrue;
}

/*
=================
CG_TrackGhostIncidents

Remembers resets and teleports (teleport bit or a jump faster than any car)
so a lap containing one is not marked clean.
=================
*/
#define CG_GHOST_INCIDENT_SPEED         6000.0f
#define CG_GHOST_INCIDENT_MIN_DISTANCE  256.0f

static void CG_TrackGhostIncidents( const playerState_t *ps, int timeOffset ) {
	int teleport = ps->eFlags & EF_TELEPORT_BIT;

	if ( cg.ghostIncidentHavePrev ) {
		int dt = timeOffset - cg.ghostIncidentPrevTime;
		float distance = Distance( ps->origin, cg.ghostIncidentPrevOrigin );
		qboolean jump = dt > 0 && distance > CG_GHOST_INCIDENT_MIN_DISTANCE &&
			distance * 1000.0f / (float)dt > CG_GHOST_INCIDENT_SPEED;

		if ( ( teleport != cg.ghostIncidentPrevTeleport || jump ) &&
		     cg.ghostIncidentCount < (int)ARRAY_LEN( cg.ghostIncidentTimes ) ) {
			cg.ghostIncidentTimes[cg.ghostIncidentCount++] = timeOffset;
		} else if ( teleport != cg.ghostIncidentPrevTeleport || jump ) {
			/* List full: the newest slot stands for "something later". */
			cg.ghostIncidentTimes[ARRAY_LEN( cg.ghostIncidentTimes ) - 1] = timeOffset;
		}
	}
	cg.ghostIncidentHavePrev = qtrue;
	cg.ghostIncidentPrevTime = timeOffset;
	cg.ghostIncidentPrevTeleport = teleport;
	VectorCopy( ps->origin, cg.ghostIncidentPrevOrigin );
}

/* Clean = recorded in Ghost Race (no other cars to touch) without a reset. */
static qboolean CG_GhostLapIsClean( int lapStartOffset, int lapEndOffset ) {
	int i;

	if ( cgs.gametype != GT_GHOST ) {
		return qfalse;
	}
	for ( i = 0; i < cg.ghostIncidentCount; i++ ) {
		if ( cg.ghostIncidentTimes[i] >= lapStartOffset && cg.ghostIncidentTimes[i] <= lapEndOffset ) {
			return qfalse;
		}
	}
	return qtrue;
}

void CG_BeginGhostRecording( int startTime ) {
	memset( &cg.ghostRecording, 0, sizeof( cg.ghostRecording ) );
	cg.ghostRecordingHasLastSample = qfalse;
	cg.ghostRecordingOverflowed = qfalse;
	cg.ghostRecordingLastSampleTime = 0;
	cg.ghostRecordingLastCheckpoint = -1;
	VectorClear( cg.ghostRecordingLastSampleOrigin );
	VectorClear( cg.ghostRecordingLastSampleAngles );
	cg.ghostRecordingActive = qtrue;
	cg.ghostRecordingStartTime = startTime;
	cg.ghostIncidentCount = 0;
	cg.ghostIncidentHavePrev = qfalse;

	/* Record the grid position as the exact start anchor when a snapshot is ready. */
	if ( cg.snap && cg.snap->ps.clientNum >= 0 && cg.snap->ps.clientNum < MAX_CLIENTS ) {
		CG_StoreGhostRecordingFrame( 0, &cg.predictedPlayerState, qtrue );
	}
}

void CG_EndGhostRecording( int finishTime ) {
	int finishOffset;

	if ( !cg.ghostRecordingActive ) {
		return;
	}

	finishOffset = finishTime - cg.ghostRecordingStartTime;
	if ( finishOffset < cg.ghostRecording.duration ) {
		finishOffset = cg.ghostRecording.duration;
	}

	if ( !cg.ghostRecordingOverflowed && cg.snap &&
		cg.snap->ps.clientNum >= 0 && cg.snap->ps.clientNum < MAX_CLIENTS ) {
		CG_StoreGhostRecordingFrame( finishOffset, &cg.predictedPlayerState, qtrue );
	}

	cg.ghostRecordingActive = qfalse;
	cg.ghostRecording.valid = !cg.ghostRecordingOverflowed && cg.ghostRecording.frameCount > 1;
	if ( cg.ghostRecording.valid ) {
		cg.ghostRecording.duration = finishOffset;
	}
}

void CG_RecordGhostFrame( void ) {
	const playerState_t *ps;
	int timeOffset;
	int elapsed;
	float distance;
	float turn;
	qboolean checkpointChanged;
	qboolean shouldCapture;

	if ( !cg.ghostRecordingActive || cg.ghostRecordingOverflowed || !isRallyRace() ) {
		return;
	}

	if ( !cg.snap || cg.snap->ps.clientNum < 0 || cg.snap->ps.clientNum >= MAX_CLIENTS ||
		cg_entities[cg.snap->ps.clientNum].finishRaceTime || cg.time < cg.ghostRecordingStartTime ) {
		return;
	}

	ps = &cg.predictedPlayerState;
	timeOffset = cg.time - cg.ghostRecordingStartTime;
	CG_TrackGhostIncidents( ps, timeOffset );
	if ( !cg.ghostRecordingHasLastSample ) {
		CG_StoreGhostRecordingFrame( timeOffset, ps, qtrue );
		return;
	}

	elapsed = timeOffset - cg.ghostRecordingLastSampleTime;
	if ( elapsed <= 0 ) {
		return;
	}

	checkpointChanged = ps->stats[STAT_NEXT_CHECKPOINT] != cg.ghostRecordingLastCheckpoint;
	distance = Distance( ps->origin, cg.ghostRecordingLastSampleOrigin );
	turn = fabs( AngleSubtract( ps->viewangles[YAW], cg.ghostRecordingLastSampleAngles[YAW] ) );
	shouldCapture = checkpointChanged || distance >= CG_GHOST_SAMPLE_MIN_DISTANCE ||
		elapsed >= CG_GHOST_SAMPLE_MAX_INTERVAL ||
		( elapsed >= CG_GHOST_SAMPLE_MIN_TURN_INTERVAL && turn >= CG_GHOST_SAMPLE_TURN_DEGREES );

	if ( shouldCapture ) {
		CG_StoreGhostRecordingFrame( timeOffset, ps, checkpointChanged );
	}
}

void CG_AttemptSavePersonalGhost( int finishTime ) {
        char mapname[MAX_QPATH];
        char vehicle[MAX_QPATH];
        char path[MAX_QPATH];
        char recyclePath[MAX_QPATH];
        char timestamp[32];
        qtime_t now;
        int bestLapTime;
        int retentionEntryCount;
        int worstQualifiedBestTime;
        int lapStartOffset;
        int lapEndOffset;
        int trackLength = 0;
        int trackReversed = 0;
        int i;
        static ghostRecording_t lapRecording;
        ghostFrame_t *previousFrame;
        qboolean qualifiesTop5 = qtrue;
        const char *top5Result = "saved";
        const char *top5Reason = "eligible";

        if ( !cg.snap || cg.snap->ps.clientNum >= MAX_CLIENTS ) {
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: invalid snapshot/client (bestLapTime=%d personalBest=%d variant=unknown/unknown/unknown top5=skipped:invalid-client)",
                        0, cg.personalGhostBestTime );
                return;
        }

        if ( !cg.ghostRecording.valid || cg.ghostRecording.frameCount <= 1 ) {
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: recording invalid (bestLapTime=%d personalBest=%d variant=unknown/unknown/unknown top5=skipped:invalid-recording)",
                        0, cg.personalGhostBestTime );
                return;
        }

        if ( !cg_entities[cg.snap->ps.clientNum].startRaceTime || finishTime <= cg_entities[cg.snap->ps.clientNum].startRaceTime ) {
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: missing/invalid race time (bestLapTime=%d personalBest=%d variant=unknown/unknown/unknown top5=skipped:invalid-race-time)",
                        0, cg.personalGhostBestTime );
                return;
        }

        if ( !cgs.clientinfo[cg.snap->ps.clientNum].infoValid ) {
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: client info invalid (bestLapTime=%d personalBest=%d variant=unknown/unknown/unknown top5=skipped:invalid-clientinfo)",
                        0, cg.personalGhostBestTime );
                return;
        }

        bestLapTime = cg_entities[cg.snap->ps.clientNum].bestLapTime;
        if ( bestLapTime <= 0 ) {
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: best lap <= 0 (bestLapTime=%d personalBest=%d variant=unknown/unknown/unknown top5=skipped:invalid-bestlap)",
                        bestLapTime, cg.personalGhostBestTime );
                return;
        }

        lapStartOffset = cg_entities[cg.snap->ps.clientNum].bestLapStartTime - cg_entities[cg.snap->ps.clientNum].startRaceTime;
        lapEndOffset = lapStartOffset + bestLapTime;

        if ( lapStartOffset < 0 || lapEndOffset > cg.ghostRecording.duration ) {
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: lap offsets out of range (bestLapTime=%d personalBest=%d variant=unknown/unknown/unknown top5=skipped:invalid-lap-window)",
                        bestLapTime, cg.personalGhostBestTime );
                return;
        }

        COM_StripExtension( COM_SkipPath( cgs.mapname ), mapname, sizeof( mapname ) );
        Q_strncpyz( vehicle, cgs.clientinfo[cg.snap->ps.clientNum].modelName, sizeof( vehicle ) );
        CG_GetGhostTrackVariant( &trackLength, &trackReversed );

        if ( !mapname[0] || !vehicle[0] ) {
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: map/vehicle missing (bestLapTime=%d personalBest=%d variant=%s/tl%d/rev%d top5=skipped:missing-map-or-vehicle)",
                        bestLapTime, cg.personalGhostBestTime, mapname[0] ? mapname : "<empty>", trackLength, trackReversed );
                return;
        }

        retentionEntryCount = CG_CollectGhostRetentionEntriesForVariant( mapname, trackLength, trackReversed, vehicle );
        if ( retentionEntryCount >= 5 ) {
                worstQualifiedBestTime = 0;

                CG_SortGhostRetentionEntries( retentionEntryCount );

                for ( i = retentionEntryCount - 1; i >= 0; --i ) {
                        if ( s_ghostRetentionEntries[i].bestTimeMs > 0 ) {
                                worstQualifiedBestTime = s_ghostRetentionEntries[i].bestTimeMs;
                                break;
                        }
                }

                if ( worstQualifiedBestTime > 0 && bestLapTime >= worstQualifiedBestTime ) {
                        qualifiesTop5 = qfalse;
                        top5Result = "skipped";
                        top5Reason = "top5-gate";
                        CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: top-5 qualification failed (bestLapTime=%d personalBest=%d variant=%s/tl%d/rev%d top5=%s:%s worstQualified=%d retentionEntries=%d)",
                                bestLapTime, cg.personalGhostBestTime, mapname, trackLength, trackReversed, top5Result, top5Reason,
                                worstQualifiedBestTime, retentionEntryCount );
                        return;
                }
        }

        memset( &lapRecording, 0, sizeof( lapRecording ) );
        previousFrame = NULL;

        for ( i = 0; i < cg.ghostRecording.frameCount; i++ ) {
                int index = ( cg.ghostRecording.startIndex + i ) % MAX_GHOST_FRAMES;
                ghostFrame_t *frame = &cg.ghostRecording.frames[index];
                qboolean addedStartFromCurrent = qfalse;
                int j;

                if ( frame->timeOffset < lapStartOffset ) {
                        previousFrame = frame;
                        continue;
                }

                if ( lapRecording.frameCount == 0 ) {
                        if ( previousFrame && previousFrame->timeOffset < lapStartOffset && frame->timeOffset > lapStartOffset ) {
                                float lerp = (float)( lapStartOffset - previousFrame->timeOffset ) /
                                        (float)( frame->timeOffset - previousFrame->timeOffset );
                                ghostFrame_t *target = &lapRecording.frames[lapRecording.frameCount++];

                                target->timeOffset = 0;
                                for ( j = 0; j < 3; j++ ) {
                                        target->origin[j] = previousFrame->origin[j] + lerp * ( frame->origin[j] - previousFrame->origin[j] );
                                        target->angles[j] = previousFrame->angles[j] + lerp * AngleSubtract( frame->angles[j], previousFrame->angles[j] );
                                        target->velocity[j] = previousFrame->velocity[j] + lerp * ( frame->velocity[j] - previousFrame->velocity[j] );
                                }
                                target->buttons = previousFrame->buttons;
                                target->forwardmove = previousFrame->forwardmove;
                                target->upmove = previousFrame->upmove;
                        } else {
                                ghostFrame_t *target = &lapRecording.frames[lapRecording.frameCount++];
                                *target = *frame;
                                target->timeOffset = frame->timeOffset - lapStartOffset;
                                addedStartFromCurrent = qtrue;
                        }
                }

                if ( lapRecording.frameCount >= MAX_GHOST_FRAMES ) {
                        break;
                }

                if ( lapRecording.frameCount > 0 ) {
                        if ( addedStartFromCurrent && frame->timeOffset == lapStartOffset ) {
                                previousFrame = frame;
                                continue;
                        }

                        if ( frame->timeOffset > lapEndOffset ) {
                                if ( previousFrame && lapRecording.frameCount < MAX_GHOST_FRAMES ) {
                                        ghostFrame_t *target = &lapRecording.frames[lapRecording.frameCount++];
                                        float lerp = 0.0f;

                                        if ( frame->timeOffset != previousFrame->timeOffset ) {
                                                lerp = (float)( lapEndOffset - previousFrame->timeOffset ) /
                                                        (float)( frame->timeOffset - previousFrame->timeOffset );
                                        }

                                        target->timeOffset = bestLapTime;
                                        for ( j = 0; j < 3; j++ ) {
                                                target->origin[j] = previousFrame->origin[j] + lerp * ( frame->origin[j] - previousFrame->origin[j] );
                                                target->angles[j] = previousFrame->angles[j] + lerp * AngleSubtract( frame->angles[j], previousFrame->angles[j] );
                                                target->velocity[j] = previousFrame->velocity[j] + lerp * ( frame->velocity[j] - previousFrame->velocity[j] );
                                        }
                                        target->buttons = lerp >= 0.5f ? frame->buttons : previousFrame->buttons;
                                        target->forwardmove = lerp >= 0.5f ? frame->forwardmove : previousFrame->forwardmove;
                                        target->upmove = lerp >= 0.5f ? frame->upmove : previousFrame->upmove;
                                }
                                break;
                        }

                        {
                                ghostFrame_t *target = &lapRecording.frames[lapRecording.frameCount++];
                                *target = *frame;
                                target->timeOffset = frame->timeOffset - lapStartOffset;
                        }
                }

                previousFrame = frame;
        }

        if ( lapRecording.frameCount > 0 && lapRecording.frames[lapRecording.frameCount - 1].timeOffset < bestLapTime && lapRecording.frameCount < MAX_GHOST_FRAMES ) {
                ghostFrame_t *source = previousFrame ? previousFrame : &cg.ghostRecording.frames[cg.ghostRecording.startIndex];
                ghostFrame_t *target = &lapRecording.frames[lapRecording.frameCount++];

                *target = *source;
                target->timeOffset = bestLapTime;
        }

        if ( lapRecording.frameCount <= 1 ) {
                top5Result = qualifiesTop5 ? "skipped" : top5Result;
                top5Reason = qualifiesTop5 ? "lap-frame-validation" : top5Reason;
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: lap recording frame validation failed (bestLapTime=%d personalBest=%d variant=%s/tl%d/rev%d top5=%s:%s)",
                        bestLapTime, cg.personalGhostBestTime, mapname, trackLength, trackReversed, top5Result, top5Reason );
                return;
        }

        lapRecording.startIndex = 0;
        lapRecording.writeIndex = lapRecording.frameCount % MAX_GHOST_FRAMES;
        lapRecording.duration = lapRecording.frames[lapRecording.frameCount - 1].timeOffset;
        lapRecording.valid = qtrue;

        trap_RealTime( &now );
        Com_sprintf( timestamp, sizeof( timestamp ), "%04d%02d%02d-%02d%02d%02d",
                1900 + now.tm_year, 1 + now.tm_mon, now.tm_mday,
                now.tm_hour, now.tm_min, now.tm_sec );

        if ( CG_FindGhostRecyclePathForVariant( mapname, trackLength, trackReversed, vehicle, recyclePath, sizeof( recyclePath ) ) ) {
                Q_strncpyz( path, recyclePath, sizeof( path ) );
        } else {
                Com_sprintf( path, sizeof( path ), "ghosts/%s_tl%d_rev%d_%s.ghost", mapname, trackLength, trackReversed, timestamp );
        }

        if ( !CG_WriteGhostFile( path, mapname, trackLength, trackReversed, vehicle, bestLapTime,
                        CG_GhostLapIsClean( lapStartOffset, lapEndOffset ), &lapRecording ) ) {
                top5Result = qualifiesTop5 ? "skipped" : top5Result;
                top5Reason = qualifiesTop5 ? "file-write-failed" : top5Reason;
                CG_GhostDebugPrint( "AttemptSavePersonalGhost skipped: file write failed (bestLapTime=%d personalBest=%d variant=%s/tl%d/rev%d top5=%s:%s path=%s)",
                        bestLapTime, cg.personalGhostBestTime, mapname, trackLength, trackReversed, top5Result, top5Reason, path );
                return;
        }

        top5Result = "saved";
        top5Reason = qualifiesTop5 ? "qualified" : top5Reason;
        CG_GhostDebugPrint( "AttemptSavePersonalGhost saved (bestLapTime=%d personalBest=%d variant=%s/tl%d/rev%d top5=%s:%s path=%s)",
                bestLapTime, cg.personalGhostBestTime, mapname, trackLength, trackReversed, top5Result, top5Reason, path );

        CG_CleanupPersonalGhostsForVariant( mapname, trackLength, trackReversed, vehicle );

        cg.ghostPlayback = lapRecording;
        cg.personalGhostAvailable = qtrue;
        cg.personalGhostBestTime = bestLapTime;
        Q_strncpyz( cg.personalGhostVehicle, vehicle, sizeof( cg.personalGhostVehicle ) );
        Q_strncpyz( cg.personalGhostPath, path, sizeof( cg.personalGhostPath ) );
        cg.personalGhostSearchValid = qtrue;
        cg.personalGhostSearchFound = qtrue;
        cg.personalGhostSearchTrackLength = trackLength;
        cg.personalGhostSearchTrackReversed = trackReversed;
        cg.personalGhostSearchBestTime = bestLapTime;
        Q_strncpyz( cg.personalGhostSearchMap, mapname, sizeof( cg.personalGhostSearchMap ) );
        Q_strncpyz( cg.personalGhostSearchVehicle, vehicle, sizeof( cg.personalGhostSearchVehicle ) );
        Q_strncpyz( cg.personalGhostSearchPath, path, sizeof( cg.personalGhostSearchPath ) );
}

static qboolean CG_WriteGhostFile( const char *path, const char *mapname, int trackLength, int trackReversed, const char *vehicle, int bestLapTime, qboolean clean, const ghostRecording_t *recording ) {
        fileHandle_t file;
        int i;

        if ( trap_FS_FOpenFile( path, &file, FS_WRITE ) < 0 ) {
                CG_Printf( "CG_Ghost: failed to save %s\n", path );
                return qfalse;
        }

        {
                char header[64];

                Com_sprintf( header, sizeof( header ), "map %s\n", mapname );
                trap_FS_Write( header, strlen( header ), file );

                Com_sprintf( header, sizeof( header ), "vehicle %s\n", vehicle );
                trap_FS_Write( header, strlen( header ), file );

                Com_sprintf( header, sizeof( header ), "track_length %d\n", trackLength );
                trap_FS_Write( header, strlen( header ), file );

                Com_sprintf( header, sizeof( header ), "track_reversed %d\n", trackReversed );
                trap_FS_Write( header, strlen( header ), file );

                Com_sprintf( header, sizeof( header ), "best_time_ms %d\n", bestLapTime );
                trap_FS_Write( header, strlen( header ), file );

                /* gametype + clean: g_ghost.c prefers clean Ghost Race laps as
                 * bot routes. Older parsers ignore unknown keys. */
                Com_sprintf( header, sizeof( header ), "gametype %d\n", cgs.gametype );
                trap_FS_Write( header, strlen( header ), file );

                Com_sprintf( header, sizeof( header ), "clean %d\n", clean ? 1 : 0 );
                trap_FS_Write( header, strlen( header ), file );

                Com_sprintf( header, sizeof( header ), "frames %d\n", recording->frameCount );
                trap_FS_Write( header, strlen( header ), file );
        }

        for ( i = 0; i < recording->frameCount; i++ ) {
                int index = ( recording->startIndex + i ) % MAX_GHOST_FRAMES;
                const ghostFrame_t *frame = &recording->frames[index];
                char line[256];

                Com_sprintf( line, sizeof( line ), "%d %f %f %f %f %f %f %f %f %f %d %d %d\n",
                        frame->timeOffset,
                        frame->origin[0], frame->origin[1], frame->origin[2],
                        frame->angles[0], frame->angles[1], frame->angles[2],
                        frame->velocity[0], frame->velocity[1], frame->velocity[2],
                        frame->buttons, frame->forwardmove, frame->upmove );
                trap_FS_Write( line, strlen( line ), file );
        }

        trap_FS_FCloseFile( file );

        return qtrue;
}

static byte CG_GetGhostAlpha( void ) {
	trap_Cvar_Update( &cg_ghostAlpha );

	return (byte)Com_Clamp( 0, 255, cg_ghostAlpha.integer );
}

/*
=================
Ghost vehicle models

A ghost of another car (ladder ghosts) is drawn with that car's body and
wheel models. They are registered once per vehicle, ideally when the ghost
is picked (CG_PrecacheGhostVehicle), so the race itself does not hitch.
Unknown vehicles fall back to the player's own car.
=================
*/
#define MAX_GHOST_VEHICLE_MODELS 8

typedef struct {
        char            vehicle[32];
        qhandle_t       body;
        qhandle_t       wheel;
} ghostVehicleModel_t;

static ghostVehicleModel_t s_ghostVehicleModels[MAX_GHOST_VEHICLE_MODELS];
static int s_ghostVehicleModelCount;

static const ghostVehicleModel_t *CG_GhostVehicleModel( const char *vehicle ) {
        ghostVehicleModel_t *model;
        char safe[32];
        int i, n = 0;

        if ( !vehicle || !vehicle[0] ) {
                return NULL;
        }
        for ( i = 0; vehicle[i] && n < (int)sizeof( safe ) - 1; i++ ) {
                char c = vehicle[i];
                if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) ||
                     c == '_' || c == '-' ) {
                        safe[n++] = tolower( c );
                } else if ( c == '/' ) {
                        break;          /* model/skin: only the model counts */
                } else {
                        return NULL;
                }
        }
        safe[n] = '\0';
        if ( !safe[0] ) {
                return NULL;
        }

        for ( i = 0; i < s_ghostVehicleModelCount; i++ ) {
                if ( !Q_stricmp( s_ghostVehicleModels[i].vehicle, safe ) ) {
                        return s_ghostVehicleModels[i].body ? &s_ghostVehicleModels[i] : NULL;
                }
        }

        if ( s_ghostVehicleModelCount >= MAX_GHOST_VEHICLE_MODELS ) {
                return NULL;
        }
        model = &s_ghostVehicleModels[s_ghostVehicleModelCount++];
        Q_strncpyz( model->vehicle, safe, sizeof( model->vehicle ) );
        model->body = trap_R_RegisterModel( va( "models/players/%s/body.md3", safe ) );
        model->wheel = model->body ? trap_R_RegisterModel( va( "models/players/%s/wheel.md3", safe ) ) : 0;
        if ( !model->body ) {
                CG_Printf( "Ghost: no car model for vehicle '%s', using your own car\n", safe );
                return NULL;
        }
        return model;
}

/* Register the car of a ghost before the race (called on pick). */
void CG_PrecacheGhostVehicle( const char *vehicle ) {
        CG_GhostVehicleModel( vehicle );
}

/* Vehicle of the ghost that is currently played back, "" = own car. */
static const char *CG_ActiveGhostVehicle( void );
const char *CG_GhostRace_Vehicle( void ) {
        return CG_ActiveGhostVehicle();
}

static const char *CG_ActiveGhostVehicle( void ) {
        switch ( CG_GhostPlaybackMode() ) {
        case 3:
                if ( cg.ladderGhostSelected >= 0 && cg.ladderGhostSelected < cg.ladderGhostEntryCount ) {
                        return cg.ladderGhostEntries[cg.ladderGhostSelected].vehicle;
                }
                return "";
        case 1:
                return cg.personalGhostVehicle;
        default:
                return "";      /* server base ghost: vehicle unknown */
        }
}

static void CG_AddGhostWheels( clientInfo_t *ci, refEntity_t *body, int ghostAlpha, qhandle_t wheelModel ) {
        int i;
        char tags[4][12] = { "tag_wheelfl", "tag_wheelfr", "tag_wheelrl", "tag_wheelrr" };

        if ( !ci || !body || !body->hModel || !wheelModel ) {
                return;
        }

        for ( i = 0; i < 4; i++ ) {
                refEntity_t wheel;
                vec3_t wheelAngles;

                if ( !CG_TagExists( body->hModel, tags[i] ) ) {
                        continue;
                }

                memset( &wheel, 0, sizeof( wheel ) );
                VectorClear( wheelAngles );

		wheel.hModel = wheelModel;
		wheel.customSkin = ( wheelModel != ci->wheelModel || CG_TagExists( wheel.hModel, "tag_polygonwheel" ) ) ? 0 : ci->wheelSkin;
		wheel.customShader = cgs.media.ghostShader;
		wheel.shadowPlane = body->shadowPlane;
		wheel.renderfx = body->renderfx;
		VectorCopy( body->lightingOrigin, wheel.lightingOrigin );
                wheel.shaderRGBA[0] = 255;
                wheel.shaderRGBA[1] = 255;
                wheel.shaderRGBA[2] = 255;
                wheel.shaderRGBA[3] = ghostAlpha;

                AnglesToAxis( wheelAngles, wheel.axis );
                CG_PositionRotatedEntityOnTag( &wheel, body, body->hModel, tags[i] );

		if ( ci->wheel3d.base ) {
			/* 3D wheels: the tyre and the rim in the shape of the ghost's wheel */
			refEntity_t parts[RALLY_WHEEL_PARTS];
			vec3_t mins, maxs;
			int n, j;

			trap_R_ModelBounds( wheelModel, mins, maxs );
			n = Rally_WheelEntities( &ci->wheel3d, &wheel, mins, maxs, 0.0f, 0.0f, body->axis[0],
			                         i < 2 ? RALLY_CALIPER_FRONT : RALLY_CALIPER_REAR, parts );
			for ( j = 0; j < n; j++ ) {
				parts[j].shaderRGBA[3] = ghostAlpha;
				trap_R_AddRefEntityToScene( &parts[j] );
			}
			if ( n ) continue;
		}
                trap_R_AddRefEntityToScene( &wheel );
        }
}

void CG_AddGhostEntity( void ) {
        ghostFrame_t *from, *to;
        ghostRecording_t *recording;
        float lerp;
        int offset;
        refEntity_t ghost;
        clientInfo_t *ci;
        vec3_t origin;
        vec3_t angles;
	int i;
	byte ghostAlpha;
	qhandle_t wheelModel;

        if ( CG_GhostPlaybackMode() <= 0 ) {
                return;
        }

        if ( !isRallyRace() ) {
                return;
        }

        if ( CG_GhostPlaybackMode() == 1 && !cg.personalGhostAvailable ) {
                CG_LoadPersonalGhost();
        }

        recording = CG_GetActiveGhostRecording();
        if ( !recording || recording->frameCount <= 0 ) {
                return;
        }

        if ( !cg.snap || cg.snap->ps.clientNum >= MAX_CLIENTS ) {
                return;
	}

	if ( !cg_entities[cg.snap->ps.clientNum].startLapTime || cg_entities[cg.snap->ps.clientNum].finishRaceTime ) {
		return;
	}

	offset = cg.time - cg_entities[cg.snap->ps.clientNum].startLapTime;
        if ( offset < 0 ) {
                return;
        }

        if ( !CG_SelectGhostFrames( recording, offset, &from, &to, &lerp ) ) {
                return;
        }

	ci = &cgs.clientinfo[cg.snap->ps.clientNum];
	if ( !ci->bodyModel ) {
		return;
	}

        for ( i = 0; i < 3; i++ ) {
                origin[i] = from->origin[i] + lerp * ( to->origin[i] - from->origin[i] );
                angles[i] = from->angles[i] + lerp * AngleSubtract( to->angles[i], from->angles[i] );
        }

	ghostAlpha = CG_GetGhostAlpha();

        memset( &ghost, 0, sizeof( ghost ) );
	ghost.hModel = ci->bodyModel;
	ghost.customSkin = ci->bodySkin;
	wheelModel = ci->wheelModel;
	{
		/* A ghost of another car is drawn with that car. */
		const char *vehicle = CG_ActiveGhostVehicle();

		if ( vehicle[0] && Q_stricmp( vehicle, ci->modelName ) ) {
			const ghostVehicleModel_t *model = CG_GhostVehicleModel( vehicle );
			if ( model ) {
				ghost.hModel = model->body;
				ghost.customSkin = 0;
				wheelModel = model->wheel ? model->wheel : ci->wheelModel;
			}
		}
	}
	ghost.customShader = cgs.media.ghostShader;
	VectorCopy( origin, ghost.origin );
	VectorCopy( origin, ghost.lightingOrigin );
        ghost.renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;
        AnglesToAxis( angles, ghost.axis );
        ghost.shaderRGBA[0] = 255;
        ghost.shaderRGBA[1] = 255;
        ghost.shaderRGBA[2] = 255;
        ghost.shaderRGBA[3] = ghostAlpha;

        trap_R_AddRefEntityToScene( &ghost );

        CG_AddGhostWheels( ci, &ghost, ghostAlpha, wheelModel );
}



static qboolean CG_GetCheckpointBounds( const centity_t *checkpoint, vec3_t mins, vec3_t maxs ) {
        if ( !checkpoint || checkpoint->currentState.eType != ET_CHECKPOINT ) {
                return qfalse;
        }

        trap_R_ModelBounds( cgs.inlineDrawModel[checkpoint->currentState.modelindex], mins, maxs );

        if ( checkpoint->currentState.frame == 0 ) {
                VectorAdd( mins, checkpoint->currentState.origin, mins );
                VectorAdd( maxs, checkpoint->currentState.origin, maxs );
        }

        return qtrue;
}

static qboolean CG_PointInsideCheckpointBounds( const centity_t *checkpoint, const vec3_t point ) {
        vec3_t mins, maxs;
        int i;

        if ( !CG_GetCheckpointBounds( checkpoint, mins, maxs ) ) {
                return qfalse;
        }

        for ( i = 0; i < 3; i++ ) {
                if ( point[i] < mins[i] || point[i] > maxs[i] ) {
                        return qfalse;
                }
        }

        return qtrue;
}

static qboolean CG_GetCheckpointCrossingFraction( const centity_t *checkpoint,
        const vec3_t from, const vec3_t to, float *fractionOut ) {
        vec3_t mins, maxs;
        float enterFraction = 0.0f;
        float exitFraction = 1.0f;
        int axis;

        if ( !fractionOut || !CG_GetCheckpointBounds( checkpoint, mins, maxs ) ||
                CG_PointInsideCheckpointBounds( checkpoint, from ) ) {
                return qfalse;
        }

        for ( axis = 0; axis < 3; ++axis ) {
                float start = from[axis];
                float delta = to[axis] - start;
                float first;
                float second;

                if ( fabs( delta ) < 0.001f ) {
                        if ( start < mins[axis] || start > maxs[axis] ) {
                                return qfalse;
                        }
                        continue;
                }

                first = ( mins[axis] - start ) / delta;
                second = ( maxs[axis] - start ) / delta;
                if ( first > second ) {
                        float swap = first;
                        first = second;
                        second = swap;
                }
                if ( first > enterFraction ) {
                        enterFraction = first;
                }
                if ( second < exitFraction ) {
                        exitFraction = second;
                }
                if ( enterFraction > exitFraction ) {
                        return qfalse;
                }
        }

        if ( enterFraction < 0.0f || enterFraction > 1.0f || exitFraction < 0.0f ) {
                return qfalse;
        }

        *fractionOut = enterFraction;
        return qtrue;
}

static centity_t *CG_FindCheckpointEntity( int checkpointNumber ) {
        int i;

        for ( i = 0; i < MAX_GENTITIES; i++ ) {
                centity_t *cent = &cg_entities[i];

                if ( cent->currentState.eType != ET_CHECKPOINT ) {
                        continue;
                }

                if ( cent->currentState.weapon == checkpointNumber ) {
                        return cent;
                }
        }

        return NULL;
}

static qboolean CG_GetGhostCheckpointSplitMs( ghostRecording_t *recording, int checkpointNumber, int *splitMsOut ) {
        int i;
        centity_t *checkpoint;

        if ( !recording || !recording->valid || recording->frameCount <= 0 || !splitMsOut ) {
                return qfalse;
        }

        checkpoint = CG_FindCheckpointEntity( checkpointNumber );
        if ( !checkpoint ) {
                return qfalse;
        }

        for ( i = 1; i < recording->frameCount; i++ ) {
                int previousIndex = ( recording->startIndex + i - 1 ) % MAX_GHOST_FRAMES;
                int currentIndex = ( recording->startIndex + i ) % MAX_GHOST_FRAMES;
                ghostFrame_t *previous = &recording->frames[previousIndex];
                ghostFrame_t *current = &recording->frames[currentIndex];
                float crossingFraction;

                if ( CG_GetCheckpointCrossingFraction( checkpoint, previous->origin, current->origin, &crossingFraction ) ) {
                        *splitMsOut = previous->timeOffset +
                                (int)( ( current->timeOffset - previous->timeOffset ) * crossingFraction + 0.5f );
                        return qtrue;
                }
        }

        return qfalse;
}

static void CG_GhostAnnounce( sfxHandle_t sound ) {
        trap_Cvar_Update( &cg_ghostSplitAudio );
        if ( cg_ghostSplitAudio.integer ) {
                CG_AddBufferedSound( sound );
        }
}

void CG_UpdateGhostSplitDelta( void ) {
        centity_t *cent;
        int nextCheckpoint;
        int startLapTime;
        int crossedCheckpoint;
        ghostRecording_t *recording;
        int ghostSplitMs;
        int localElapsed;
        int deltaMs;
        qboolean wasAhead;

        if ( !cg.snap || cg.snap->ps.clientNum >= MAX_CLIENTS ) {
                return;
        }

        cent = &cg_entities[cg.snap->ps.clientNum];
        nextCheckpoint = cg.snap->ps.stats[STAT_NEXT_CHECKPOINT];
        startLapTime = cent->startLapTime;

        if ( !startLapTime || cent->finishRaceTime || nextCheckpoint <= 0 ) {
                cg.ghostSplitLastNextCheckpoint = nextCheckpoint;
                cg.ghostSplitLastLapStartTime = startLapTime;
                return;
        }

        if ( cg.ghostSplitLastLapStartTime != startLapTime || cg.ghostSplitLastNextCheckpoint <= 0 ) {
                cg.ghostSplitLastLapStartTime = startLapTime;
                cg.ghostSplitLastNextCheckpoint = nextCheckpoint;
                cg.ghostSplitDeltaValid = qfalse;
                return;
        }

        if ( nextCheckpoint == cg.ghostSplitLastNextCheckpoint ) {
                return;
        }

        if ( nextCheckpoint < cg.ghostSplitLastNextCheckpoint ) {
                cg.ghostSplitLastNextCheckpoint = nextCheckpoint;
                return;
        }

        crossedCheckpoint = nextCheckpoint - 1;

        recording = CG_GetActiveGhostRecording();
        if ( !recording || !recording->valid ) {
                cg.ghostSplitLastNextCheckpoint = nextCheckpoint;
                return;
        }

        if ( !CG_GetGhostCheckpointSplitMs( recording, crossedCheckpoint, &ghostSplitMs ) ) {
                cg.ghostSplitLastNextCheckpoint = nextCheckpoint;
                return;
        }

        localElapsed = cg.snap->serverTime - startLapTime;
        if ( localElapsed < 0 ) {
                localElapsed = 0;
        }

        deltaMs = localElapsed - ghostSplitMs;
        wasAhead = cg.ghostSplitDeltaValid && cg.ghostSplitDeltaMs < 0;
        cg.ghostSplitDeltaMs = deltaMs;
        cg.ghostSplitDeltaTime = cg.time;
        cg.ghostSplitDeltaValid = qtrue;

        if ( cg.ghostSplitLapStart != startLapTime ) {
                cg.ghostSplitLapStart = startLapTime;
                cg.ghostSplitCount = 0;
        }
        if ( cg.ghostSplitCount < MAX_GHOST_SPLITS ) {
                cg.ghostSplitCheckpoint[cg.ghostSplitCount] = crossedCheckpoint;
                cg.ghostSplitElapsed[cg.ghostSplitCount] = localElapsed;
                cg.ghostSplitDeltaAt[cg.ghostSplitCount] = deltaMs;
                cg.ghostSplitCount++;
        }

        if ( deltaMs < 0 && !wasAhead ) {
                CG_GhostAnnounce( cgs.media.takenLeadSound );
        } else if ( deltaMs >= 0 && wasAhead ) {
                CG_GhostAnnounce( cgs.media.lostLeadSound );
        }

        cg.ghostSplitLastNextCheckpoint = nextCheckpoint;
}

/* the race for the end screen (cg_race_result.c): every driver's laps,
 * best sector, position at the start */
static cgRaceResult_t s_raceResults[MAX_CLIENTS];

const cgRaceResult_t *CG_RaceResult( int client ) {
	return client >= 0 && client < MAX_CLIENTS ? &s_raceResults[client] : NULL;
}

/* the server's positions: before the start (and until the first one
 * arrives) that is the grid */
void CG_RaceResultPosition( int client, int position ) {
	cgRaceResult_t *r;
	if ( client < 0 || client >= MAX_CLIENTS ) return;
	r = &s_raceResults[client];
	r->position = position;
	if ( !r->present || !r->grid ) r->grid = position;
}

void CG_RecordRaceSplit( int client, int lap, int checkpoint, int time ) {
	if ( client < 0 || client >= MAX_CLIENTS || lap <= 0 ||
	     checkpoint <= 0 || time <= 0 ) {
		return;
	}
	CG_RaceSplitAdd( &s_raceSplitHistory[client], lap, checkpoint, time );
	CG_ResultSplit( &s_raceResults[client], checkpoint, time );
}

/* the gap of a driver to one ahead (cg_race_gap.c): at the last checkpoint
 * both crossed, growing while the one ahead is past the next one */
qboolean CG_GetRaceSplitGap( int aheadClient, int behindClient, int *gapMs ) {
	if ( !gapMs || aheadClient < 0 || aheadClient >= MAX_CLIENTS ||
	     behindClient < 0 || behindClient >= MAX_CLIENTS ||
	     aheadClient == behindClient ) {
		return qfalse;
	}
	return CG_RaceGap( &s_raceSplitHistory[aheadClient], cg_entities[aheadClient].finishRaceTime,
	                   &s_raceSplitHistory[behindClient], cg_entities[behindClient].finishRaceTime,
	                   cg.snap ? cg.snap->serverTime : cg.time, gapMs ) ? qtrue : qfalse;
}

/* a new best lap of ours: keep its splits against the ghost for the end
 * screen (those of the lap just done, before the next one starts) */
static void CG_GhostKeepBestSplits( const centity_t *cent, int lapMs ) {
	int n = cg.ghostSplitLapStart == cent->startLapTime ? cg.ghostSplitCount : 0;
	cg.ghostBestSplitCount = n;
	cg.ghostBestSplitLapMs = lapMs;
	cg.ghostBestSplitLap = cent->currentLap;
	memcpy( cg.ghostBestSplitCheckpoint, cg.ghostSplitCheckpoint, n * sizeof( int ) );
	memcpy( cg.ghostBestSplitDeltaAt, cg.ghostSplitDeltaAt, n * sizeof( int ) );
}

static void CG_GhostAnnounceLap( const centity_t *cent, int time ) {
	char ghostName[40];
	int ghostMs;
	int lapMs = time - cent->startLapTime;

	if ( cent->startLapTime > 0 && lapMs > 0 &&
	     CG_GhostRace_Opponent( ghostName, sizeof( ghostName ), &ghostMs ) && lapMs < ghostMs ) {
		CG_GhostAnnounce( cgs.media.excellentSound );
	}
}

/* a lap record of the player's own: not the car he follows after he is out,
 * and not in Derby, Last Car Standing or Hot Potato, where a car out "finishes"
 * with no lap behind it */
static qboolean CG_OwnLapRecord( int client ) {
	return client == cg.snap->ps.clientNum && !( cg.snap->ps.pm_flags & PMF_FOLLOW ) &&
	       !BG_GametypeIsLastStanding( cgs.gametype );
}

void CG_NewLapTime( int client, int lap, int time ) {
	centity_t	*cent;
	char		*t;

	if ( client < 0 || client >= MAX_CLIENTS || !cg.snap ) {
		return;
	}
	cent = &cg_entities[client];
	CG_ResultLap( &s_raceResults[client], time );
	if ( client == cg.snap->ps.clientNum ) {
		CG_GhostAnnounceLap( cent, time );
	}

        if ((time - cent->startLapTime) < cent->bestLapTime || cent->bestLapTime == 0){
                // New bestlap
                cent->bestLapTime = (time - cent->startLapTime);
                cent->bestLap = cent->currentLap;
                cent->bestLapStartTime = cent->startLapTime;

		if ( CG_OwnLapRecord( client ) ) {
			CG_GhostKeepBestSplits( cent, cent->bestLapTime );
			t = getStringForTime( cent->bestLapTime );

			Com_Printf("You got a personal record lap time of %s!\n", t);
		}
	}

	cent->currentLap = lap;
	cent->lastStartLapTime = cent->startLapTime;
	cent->startLapTime = time;
}

/*
=================
CG_RaceLapStart

Sprint start gates establish the lap timer without completing a lap.
=================
*/
void CG_RaceLapStart( int client, int time ) {
	centity_t *cent;

	if ( client < 0 || client >= MAX_CLIENTS ) {
		return;
	}

	cent = &cg_entities[client];
	cent->lastStartLapTime = cent->startLapTime;
	cent->startLapTime = time;
	if ( cgs.tutorial ) CG_ModernHUD_TutorialClock( client, time );
}

void CG_FinishedRace( int client, int time ) {
	centity_t	*cent;
	char		*t;

	if ( client < 0 || client >= MAX_CLIENTS || !cg.snap ) {
		return;
	}
	cent = &cg_entities[client];
	if ( cgs.gametype == GT_DRAG ) {
		cent->finishRaceTime = time;
		return;
	}

        if ( CG_OwnLapRecord( client )
                && ((time - cent->startLapTime) < cent->bestLapTime || cent->bestLapTime == 0) ){
                // New bestlap
                cent->bestLapTime = (time - cent->startLapTime);
                cent->bestLap = cent->currentLap;
                cent->bestLapStartTime = cent->startLapTime;
		CG_GhostKeepBestSplits( cent, cent->bestLapTime );

		t = getStringForTime( cent->bestLapTime );

		Com_Printf("You got a personal record lap time of %s!\n", t);
	}

        cent->finishRaceTime = time;
	CG_ResultFinish( &s_raceResults[client], time );

        if ( client == cg.snap->ps.clientNum ) {
                CG_GhostAnnounceLap( cent, time );
                if ( isRallyRace() && cgs.gametype != GT_GHOST &&
                        cgs.gametype != GT_ELIMINATION && cgs.gametype != GT_LCS &&
                        cg.snap->ps.stats[STAT_POSITION] > 1 ) {
                        CG_CenterPrint( "RACE FINISHED", SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH );
                }
                /* Before the personal ghost is replaced by this run. */
                CG_GhostRace_EvaluateFinish( cent->bestLapTime );
                CG_EndGhostRecording( time );
                CG_AttemptSavePersonalGhost( time );
        }

        if ( cgs.gametype == GT_ELIMINATION || cgs.gametype == GT_LCS ) {
		int lastClient;
		int remaining;

		remaining = CG_GetPlayersRemaining( &lastClient );
		CG_CheckEliminationWarning( remaining );
	}

	/* Hide the completed race's order until the next start and clear its gaps.
	   Keep cached positions as a seed: the server only sends a new positions
	   command when the order changes, so clearing them here can hide the next
	   race's list indefinitely if the grid order stays the same. */
	if ( isRallyRace() && cgs.gametype != GT_ELIMINATION &&
	     cgs.gametype != GT_LCS && CG_GetPlayersRemaining( NULL ) == 0 ) {
		s_raceOrderActive = qfalse;
		memset( s_raceSplitHistory, 0, sizeof( s_raceSplitHistory ) );
	}
}

void CG_StartRace( int time ) {
	int			i;
	centity_t	*player;

	cg.wrongWayStartTime = 0;
	cg.wrongWayTime = 0;
	s_raceOrderActive = qtrue;
	memset( s_raceSplitHistory, 0, sizeof( s_raceSplitHistory ) );
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		if ( cgs.clientinfo[i].infoValid && cgs.clientinfo[i].team != TEAM_SPECTATOR ) CG_ResultStart( &s_raceResults[i], time );
		else s_raceResults[i].present = 0;
	}
	cg.raceTopSpeed = 0.0f;
	CG_LadderGhost_ClosePicker();
	CG_GhostRace_ResetRace();

        for (i = 0; i < MAX_CLIENTS; i++){
                player = &cg_entities[i];
                if (!player) continue;

                player->startRaceTime = time;
                player->finishRaceTime = 0;
                player->eliminationOut = qfalse;
                player->startLapTime = time;
                player->currentLap = 1;
                player->bestLapTime = 0;
                player->bestLapStartTime = 0;
                player->lastStartLapTime = 0;
        }

        if ( isRallyRace() && cgs.gametype != GT_DRAG ) {
                CG_LoadPersonalGhost();
                CG_BeginGhostRecording( time );
                /* Ghost Race: tell the server which ghost is raced. */
                CG_GhostRace_ReportOpponent();
        } else {
                CG_ResetPersonalGhost();
                cg.ghostRecordingActive = qfalse;
                cg.ghostRecording.valid = qfalse;
        }

        cg.ghostSplitLastNextCheckpoint = 0;
        cg.ghostSplitLastLapStartTime = 0;
        cg.ghostSplitDeltaMs = 0;
        cg.ghostSplitDeltaTime = 0;
        cg.ghostSplitDeltaValid = qfalse;
        cg.ghostSplitLapStart = 0;
        cg.ghostSplitCount = 0;

        cg.eliminationWarningActive = qfalse;
        cg.eliminationWarningTime = 0;
        cg.eliminationPlayersRemaining = CG_GetPlayersRemaining( NULL );
}

/* The world lights, HUD and tones share the server's Drag start sequence.
 * Use any connected participant so spectators and a disqualified driver see
 * the same physical lights as the remaining driver. Personal faults belong
 * in that driver's HUD, not on the common start signal.
 *
 * Returns the countdown start, which identifies the heat (0 when no heat is
 * armed). The server does not reveal the green time in advance: greenTime is
 * 0 until green has happened, and the third red stays lit until then. */
int CG_DragStartLightState( int *reds, qboolean *green, int *greenTime ) {
	int i, heat = 0, elapsed;

	*reds = 0;
	*green = qfalse;
	*greenTime = 0;
	if ( cgs.gametype != GT_DRAG || !cg.snap ||
		cg.snap->ps.pm_type == PM_INTERMISSION ) {
		return 0;
	}
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		const centity_t *driver = &cg_entities[i];
		if ( cgs.clientinfo[i].infoValid && driver->dragPhase >= DRAG_COUNTDOWN &&
			driver->dragCountdownTime > heat ) {
			heat = driver->dragCountdownTime;
		}
	}
	if ( !heat ) {
		return 0;
	}
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		const centity_t *driver = &cg_entities[i];
		if ( cgs.clientinfo[i].infoValid && driver->dragPhase >= DRAG_COUNTDOWN &&
			driver->dragCountdownTime == heat && driver->dragGreenTime > *greenTime ) {
			*greenTime = driver->dragGreenTime;
		}
	}
	if ( *greenTime && cg.time >= *greenTime ) {
		*green = cg.time < *greenTime + 4000;
	} else {
		/* One red per second from the countdown start, as on the server;
		 * the third stays lit through the variable final hold. */
		elapsed = cg.time - heat;
		*reds = elapsed < 0 ? 1 : 1 + elapsed / 1000;
		if ( *reds > 3 ) {
			*reds = 3;
		}
	}
	return heat;
}

void CG_RaceCountDown( const char *str, int secondsLeft ){
	cg.centerPrintTime = 0;
	cg.countDownEnd = cg.time + secondsLeft * 1000;
	Q_strncpyz( cg.countDownPrint, str, sizeof(cg.countDownPrint) );
}

/* Drag start tones follow the same state as the world lights and HUD.
 * Keep this outside drawing: hidden HUDs, rear views and stereo rendering
 * must not suppress or repeat the start signal. */
static int s_dragSoundHeat;
static int s_dragSoundLamp;
static int s_dragSoundTime = -1;
static int s_dragSoundMutedHeat;

void CG_ResetDragStartSounds( void ) {
	s_dragSoundHeat = 0;
	s_dragSoundLamp = 0;
	s_dragSoundTime = -1;
	s_dragSoundMutedHeat = 0;
}

void CG_UpdateDragStartSounds( void ) {
	int heat, reds, lamp, greenTime;
	qboolean green;
	sfxHandle_t sound = 0;

	if ( cgs.gametype != GT_DRAG || !cg.snap || cg_startLightPreview.integer > 0 ) {
		CG_ResetDragStartSounds();
		return;
	}
	heat = CG_DragStartLightState( &reds, &green, &greenTime );
	lamp = green ? 4 : reds;
	if ( cg.time < s_dragSoundTime ) {
		/* A backwards demo seek must not replay a launch cue for this heat. */
		s_dragSoundMutedHeat = heat;
		s_dragSoundHeat = heat;
		s_dragSoundLamp = lamp;
		s_dragSoundTime = cg.time;
		return;
	}
	if ( heat <= 0 ) {
		CG_ResetDragStartSounds();
		return;
	}
	if ( heat != s_dragSoundHeat ) {
		s_dragSoundHeat = heat;
		s_dragSoundLamp = 0;
		/* Joining, seeking or enabling audio after green is not a new GO. */
		if ( greenTime && cg.time >= greenTime ) {
			s_dragSoundLamp = lamp;
			s_dragSoundTime = cg.time;
			return;
		}
	}
	if ( cg.time != s_dragSoundTime && heat != s_dragSoundMutedHeat ) {
		if ( lamp >= 1 && lamp <= 3 && lamp > s_dragSoundLamp ) {
			sound = cgs.media.dragCountdownSound;
		} else if ( lamp == 4 && s_dragSoundLamp >= 1 && s_dragSoundLamp <= 3
			&& cg.time - greenTime <= 250 ) {
			/* Green becomes known only with its announcement, which a lost
			 * snapshot can delay slightly. Skip a stale green after a long
			 * pause or forward demo seek. */
			sound = cgs.media.dragGreenSound;
		}
	}
	s_dragSoundLamp = lamp;
	s_dragSoundTime = cg.time;
	if ( sound ) {
		trap_S_StartLocalSound( sound, CHAN_ANNOUNCER );
	}
}
