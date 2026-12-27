/*
==========================================================================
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
==========================================================================
*/
// sv_ladder.c -- ladder upload interface

/* Must be defined before any header that includes profile_shared.h */
#define PROFILE_SHARED_IMPLEMENTATION
#include "server.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _MSC_VER
#include <float.h>
#endif

#define LADDER_SPOOL_LIMIT_DEFAULT       8
#define LADDER_SPOOL_LIMIT_MIN           1
#define LADDER_SPOOL_LIMIT_MAX           64
#define LADDER_JSON_INITIAL_CAPACITY    (16 * 1024)
#define LADDER_BACKOFF_BASE_MS          5000
#define LADDER_BACKOFF_MAX_MS           300000
#define LADDER_RESPONSE_LIMIT           512
#define LADDER_SPOOL_MAX_SIZE           (512 * 1024)
#define LADDER_MATCH_ID_FALLBACK        "pending"
#define LADDER_REGISTER_KEY_MAX         128  /* hex key is 64 chars + margin  */

#ifdef USE_CURL
#ifdef USE_LOCAL_HEADERS
#include "../curl-8.22.0/include/curl/curl.h"
#else
#include <curl/curl.h>
#endif
#ifdef USE_CURL_DLOPEN
#include "../sys/sys_loadlib.h"
#endif
#endif

typedef struct ladderJsonBuilder_s {
        char            *data;
        size_t  length;
        size_t  capacity;
} ladderJsonBuilder_t;

typedef struct ladderRequest_s {
        struct ladderRequest_s *next;
        qboolean        isGhost;                /* POST to .../ghosts instead of .../matches */
        ladderMatchPayload_t    payload;
        char            *json;
        size_t  jsonLength;
        char            matchId[LADDER_MAX_MATCH_ID];
        char            profileName[PROFILE_MAX_NAME];
        char            apiKey[LADDER_REGISTER_KEY_MAX];
        char            serverName[68];
        char            spoolPath[MAX_OSPATH];
        char            spoolName[64];
        int             attempt;
        int             nextAttemptTime;
#ifdef USE_CURL
        CURL            *easy;
        struct curl_slist *headers;
        char            errorBuffer[CURL_ERROR_SIZE];
        char            response[LADDER_RESPONSE_LIMIT];
        size_t  responseLength;
#endif
} ladderRequest_t;

/* ── Registration state ─────────────────────────────────────────────────────
 * The registration request runs on its own easy handle, completely separate
 * from the match-upload multi handle.  This avoids any interaction with the
 * upload queue and lets us fire it even before sv_ladderEnabled is set.
 * ──────────────────────────────────────────────────────────────────────────── */
#define LADDER_REGISTER_BODY_MAX        1024
#define LADDER_REGISTER_RESPONSE_MAX    2048  /* JSON response is ~60 bytes; 2 KB gives ample margin */
#define LADDER_REGISTER_URL_MAX         256

typedef struct {
        qboolean        active;                                 /* request in flight    */
#ifdef USE_CURL
        CURL            *easy;
        struct curl_slist *headers;
        char            errorBuffer[CURL_ERROR_SIZE];
#endif
        char            body[LADDER_REGISTER_BODY_MAX];         /* form-encoded POST    */
        size_t          bodyLength;
        char            url[LADDER_REGISTER_URL_MAX];
        char            serverName[68];                         /* registered server name */
        char            profileName[PROFILE_MAX_NAME];
        char            profileId[37];                          /* non-empty for player registration */
        char            response[LADDER_REGISTER_RESPONSE_MAX];
        size_t          responseLength;
} svLadderRegState_t;

typedef struct {
        qboolean        initialized;
        qboolean        spoolReady;
        qboolean        warnedNoCurl;
        qboolean        warnedNoUrl;
        qboolean        warnedInvalidUrl;
        int             maxQueue;
        int             queueSize;
        int             nextFileId;
        char            spoolDirectory[MAX_OSPATH];
        ladderRequest_t *head;
        ladderRequest_t *tail;
        ladderRequest_t *active;
#ifdef USE_CURL
        qboolean        curlLoaded;
        CURLM           *multi;
#endif
        svLadderRegState_t reg;                                 /* registration sub-state */
} svLadderState_t;

static svLadderState_t sv_ladder;

static unsigned int SV_LadderProfileHash( const char *profileName ) {
        unsigned int hash = 2166136261u;

        while ( profileName && *profileName ) {
                unsigned char c = (unsigned char)*profileName++;
                if ( c >= 'A' && c <= 'Z' ) {
                        c = (unsigned char)( c + ( 'a' - 'A' ) );
                }
                hash ^= c;
                hash *= 16777619u;
        }

        return hash;
}

static void SV_LadderProfileCvarNames( const char *profileName,
                                       char *identityCvar, size_t identitySize,
                                       char *keyCvar, size_t keySize,
                                       char *serverCvar, size_t serverSize ) {
        unsigned int hash = SV_LadderProfileHash( profileName );

        Com_sprintf( identityCvar, identitySize, "sv_ladderProfile_%08x_profile", hash );
        Com_sprintf( keyCvar, keySize, "sv_ladderProfile_%08x_key", hash );
        Com_sprintf( serverCvar, serverSize, "sv_ladderProfile_%08x_server", hash );
}

static void SV_LadderStoreProfileCredentials( const char *profileName,
                                               const char *apiKey,
                                               const char *serverName ) {
        char identityCvar[64];
        char keyCvar[64];
        char serverCvar[64];

        if ( !profileName || !profileName[0] || !apiKey || !apiKey[0] ||
             !serverName || !serverName[0] ) {
                return;
        }

        SV_LadderProfileCvarNames( profileName,
                                   identityCvar, sizeof( identityCvar ),
                                   keyCvar, sizeof( keyCvar ),
                                   serverCvar, sizeof( serverCvar ) );
        Cvar_Get( identityCvar, "", CVAR_ARCHIVE );
        Cvar_Get( keyCvar, "", CVAR_ARCHIVE | CVAR_PROTECTED );
        Cvar_Get( serverCvar, "", CVAR_ARCHIVE );
        Cvar_Set( identityCvar, profileName );
        Cvar_Set( keyCvar, apiKey );
        Cvar_Set( serverCvar, serverName );
}

static qboolean SV_LadderLoadProfileCredentials( const char *profileName,
                                                 char *apiKey, size_t apiKeySize,
                                                 char *serverName, size_t serverSize ) {
        char identityCvar[64];
        char keyCvar[64];
        char serverCvar[64];
        char storedProfile[PROFILE_MAX_NAME];

        if ( apiKey && apiKeySize ) {
                apiKey[0] = '\0';
        }
        if ( serverName && serverSize ) {
                serverName[0] = '\0';
        }
        if ( !profileName || !profileName[0] || !apiKey || apiKeySize <= 0 ||
             !serverName || serverSize <= 0 ) {
                return qfalse;
        }

        SV_LadderProfileCvarNames( profileName,
                                   identityCvar, sizeof( identityCvar ),
                                   keyCvar, sizeof( keyCvar ),
                                   serverCvar, sizeof( serverCvar ) );
        Cvar_VariableStringBuffer( identityCvar, storedProfile, sizeof( storedProfile ) );
        if ( Q_stricmp( storedProfile, profileName ) != 0 ) {
                return qfalse;
        }

        Cvar_VariableStringBuffer( keyCvar, apiKey, apiKeySize );
        Cvar_VariableStringBuffer( serverCvar, serverName, serverSize );
        if ( !apiKey[0] || !serverName[0] ) {
                apiKey[0] = '\0';
                serverName[0] = '\0';
                return qfalse;
        }

        return qtrue;
}

qboolean SV_LadderGalleryCredential( char *key, size_t keySize ) {
        char serverName[68];
        return SV_LadderLoadProfileCredentials( Cvar_VariableString( "profile_active" ),
                                                key, keySize, serverName, sizeof( serverName ) );
}

static qboolean SV_LadderLegacyProfileWasRegistered( const char *profileName ) {
        char registeredProfiles[1024];
        const char *cursor;

        Cvar_VariableStringBuffer( "ladder_wizard_profiles",
                                   registeredProfiles, sizeof( registeredProfiles ) );
        if ( registeredProfiles[0] ) {
                cursor = registeredProfiles;
                while ( *cursor ) {
                        const char *separator = strchr( cursor, ',' );
                        int tokenLength = separator ? (int)( separator - cursor ) : (int)strlen( cursor );
                        if ( tokenLength == (int)strlen( profileName ) &&
                             Q_stricmpn( cursor, profileName, tokenLength ) == 0 ) {
                                return qtrue;
                        }
                        if ( !separator ) {
                                break;
                        }
                        cursor = separator + 1;
                }
                return qfalse;
        }

        /* Compatibility with builds that only stored a global completion bit. */
        return Cvar_VariableIntegerValue( "ladder_wizard_completed" ) ? qtrue : qfalse;
}

static void SV_LadderApplyProfileCredentials( const char *profileName ) {
        char apiKey[LADDER_REGISTER_KEY_MAX];
        char registeredName[68];

        if ( !profileName || !profileName[0] ) {
                Cvar_Set( "sv_ladderApiKey", "" );
                Cvar_Set( "sv_ladderEnabled", "0" );
                Cvar_Set( "sv_ladderProfileReady", "0" );
                return;
        }

        if ( !SV_LadderLoadProfileCredentials( profileName,
                                               apiKey, sizeof( apiKey ),
                                               registeredName, sizeof( registeredName ) ) ) {
                char expectedName[68];
                char currentKey[LADDER_REGISTER_KEY_MAX];
                char currentName[68];

                /* Migrate only a legacy key whose hostname and old profile-
                 * registration marker agree. Never inherit a previous
                 * profile's global key just because it happens to exist. */
                Com_sprintf( expectedName, sizeof( expectedName ), "%s_OFFLINE", profileName );
                Cvar_VariableStringBuffer( "sv_ladderApiKey", currentKey, sizeof( currentKey ) );
                Cvar_VariableStringBuffer( "sv_hostname", currentName, sizeof( currentName ) );
                if ( currentKey[0] && Q_stricmp( currentName, expectedName ) == 0 &&
                     SV_LadderLegacyProfileWasRegistered( profileName ) ) {
                        SV_LadderStoreProfileCredentials( profileName, currentKey, currentName );
                        Cbuf_AddText( "writeconfig\n" );
                        Q_strncpyz( apiKey, currentKey, sizeof( apiKey ) );
                        Q_strncpyz( registeredName, currentName, sizeof( registeredName ) );
                } else {
                        Cvar_Set( "sv_ladderApiKey", "" );
                        Cvar_Set( "sv_ladderEnabled", "0" );
                        Cvar_Set( "sv_hostname", expectedName );
                        Cvar_Set( "sv_ladderProfileReady", "0" );
                        return;
                }
        }

        Cvar_Set( "sv_ladderApiKey", apiKey );
        Cvar_Set( "sv_ladderEnabled", "1" );
        Cvar_Set( "sv_hostname", registeredName );
        Cvar_Set( "sv_ladderProfileReady", "1" );
}

static void SV_LadderProfileActivate_f( void ) {
        char profileName[PROFILE_MAX_NAME];

        if ( Cmd_Argc() < 2 ) {
                Com_Printf( "Usage: ladder_profile_activate <profile>\n" );
                return;
        }

        Cmd_ArgvBuffer( 1, profileName, sizeof( profileName ) );
        SV_LadderApplyProfileCredentials( profileName );
}

static void SV_LadderRemoveProfileFromList( const char *cvarName,
                                            const char *profileName ) {
        char list[1024];
        char updated[1024];
        char token[PROFILE_MAX_NAME];
        const char *cursor;

        updated[0] = '\0';
        Cvar_VariableStringBuffer( cvarName, list, sizeof( list ) );
        cursor = list;
        while ( *cursor ) {
                const char *separator = strchr( cursor, ',' );
                int tokenLength = separator ? (int)( separator - cursor ) : (int)strlen( cursor );
                if ( tokenLength > 0 && tokenLength < sizeof( token ) ) {
                        Q_strncpyz( token, cursor, tokenLength + 1 );
                        if ( Q_stricmp( token, profileName ) != 0 ) {
                                if ( updated[0] ) {
                                        Q_strcat( updated, sizeof( updated ), "," );
                                }
                                Q_strcat( updated, sizeof( updated ), token );
                        }
                }
                if ( !separator ) {
                        break;
                }
                cursor = separator + 1;
        }
        Cvar_Set( cvarName, updated );
}

static void SV_LadderProfileForget_f( void ) {
        char profileName[PROFILE_MAX_NAME];
        char activeProfile[PROFILE_MAX_NAME];
        char identityCvar[64];
        char keyCvar[64];
        char serverCvar[64];

        if ( Cmd_Argc() < 2 ) {
                Com_Printf( "Usage: ladder_profile_forget <profile>\n" );
                return;
        }

        Cmd_ArgvBuffer( 1, profileName, sizeof( profileName ) );
        if ( !profileName[0] ) {
                return;
        }

        SV_LadderProfileCvarNames( profileName,
                                   identityCvar, sizeof( identityCvar ),
                                   keyCvar, sizeof( keyCvar ),
                                   serverCvar, sizeof( serverCvar ) );
        Cvar_Set( identityCvar, "" );
        Cvar_Set( keyCvar, "" );
        Cvar_Set( serverCvar, "" );
        SV_LadderRemoveProfileFromList( "ladder_wizard_profiles", profileName );
        SV_LadderRemoveProfileFromList( "ladder_wizard_dismissed_profiles", profileName );

        Cvar_VariableStringBuffer( "profile_active", activeProfile, sizeof( activeProfile ) );
        if ( Q_stricmp( activeProfile, profileName ) == 0 ) {
                Cvar_Set( "sv_ladderApiKey", "" );
                Cvar_Set( "sv_ladderEnabled", "0" );
                Cvar_Set( "sv_ladderProfileReady", "0" );
        }
        Cbuf_AddText( "writeconfig\n" );
}

#ifdef USE_CURL
#ifdef USE_CURL_DLOPEN
static void *sv_curlLib;
static CURL* (*sv_curl_easy_init)(void);
static CURLcode (*sv_curl_easy_setopt)(CURL *curl, CURLoption option, ...);
static CURLcode (*sv_curl_easy_getinfo)(CURL *curl, CURLINFO info, ...);
static void (*sv_curl_easy_cleanup)(CURL *curl);
static const char *(*sv_curl_easy_strerror)(CURLcode errornum);
static CURLM* (*sv_curl_multi_init)(void);
static CURLMcode (*sv_curl_multi_add_handle)(CURLM *multi_handle, CURL *curl_handle);
static CURLMcode (*sv_curl_multi_remove_handle)(CURLM *multi_handle, CURL *curl_handle);
static CURLMcode (*sv_curl_multi_perform)(CURLM *multi_handle, int *running_handles);
static CURLMcode (*sv_curl_multi_cleanup)(CURLM *multi_handle);
static CURLMsg *(*sv_curl_multi_info_read)(CURLM *multi_handle, int *msgs_in_queue);
static const char *(*sv_curl_multi_strerror)(CURLMcode errornum);
static struct curl_slist *(*sv_curl_slist_append)(struct curl_slist *list, const char *string);
static void (*sv_curl_slist_free_all)(struct curl_slist *list);
#else
#define sv_curl_easy_init curl_easy_init
#define sv_curl_easy_setopt curl_easy_setopt
#define sv_curl_easy_getinfo curl_easy_getinfo
#define sv_curl_easy_cleanup curl_easy_cleanup
#define sv_curl_easy_strerror curl_easy_strerror
#define sv_curl_multi_init curl_multi_init
#define sv_curl_multi_add_handle curl_multi_add_handle
#define sv_curl_multi_remove_handle curl_multi_remove_handle
#define sv_curl_multi_perform curl_multi_perform
#define sv_curl_multi_cleanup curl_multi_cleanup
#define sv_curl_multi_info_read curl_multi_info_read
#define sv_curl_multi_strerror curl_multi_strerror
#define sv_curl_slist_append curl_slist_append
#define sv_curl_slist_free_all curl_slist_free_all
#endif
#endif

static int SV_LadderClampQueueLimit( int value ) {
        if ( value < LADDER_SPOOL_LIMIT_MIN ) {
                return LADDER_SPOOL_LIMIT_MIN;
        }
        if ( value > LADDER_SPOOL_LIMIT_MAX ) {
                return LADDER_SPOOL_LIMIT_MAX;
        }
        return value;
}

#define LADDER_RANK_ENTRY( name, minimumScore ) { name, minimumScore },
static const profile_rank_def_t sv_ladderRankTable[] = {
        PROFILE_RANK_TABLE( LADDER_RANK_ENTRY )
};
#undef LADDER_RANK_ENTRY
#define SV_LADDER_RANK_COUNT ( sizeof( sv_ladderRankTable ) / sizeof( sv_ladderRankTable[0] ) )

static qboolean SV_LadderGetRankForScore( int playerScore, profile_rank_t *outRank ) {
        profile_stats_t stats;

        if ( !outRank ) {
                return qfalse;
        }

        Com_Memset( &stats, 0, sizeof( stats ) );
        stats.playerScore = playerScore;

        return Profile_GetRankForScore( &stats, sv_ladderRankTable, SV_LADDER_RANK_COUNT, outRank );
}

static qboolean SV_LadderLooksLikeMatchEndpoint( const char *url ) {
        const char *matches;

        if ( !url || !url[0] ) {
                return qfalse;
        }

        matches = strstr( url, "/matches" );
        if ( !matches ) {
                return qfalse;
        }

        matches += 8;
        return ( *matches == '\0' || *matches == '?' || *matches == '#' );
}

static void SV_LadderRefreshQueueLimit( void ) {
        int requested = LADDER_SPOOL_LIMIT_DEFAULT;

        if ( sv_telemetryMaxBatch ) {
                requested = sv_telemetryMaxBatch->integer;
        }

        sv_ladder.maxQueue = SV_LadderClampQueueLimit( requested );
}

static qboolean SV_LadderJsonInit( ladderJsonBuilder_t *builder, size_t capacity ) {
        builder->length = 0;
        builder->capacity = capacity;
        builder->data = Z_Malloc( builder->capacity );
        if ( !builder->data ) {
                builder->capacity = 0;
                return qfalse;
        }
        builder->data[0] = '\0';
        return qtrue;
}

static qboolean SV_LadderJsonEnsure( ladderJsonBuilder_t *builder, size_t extra ) {
        size_t required;
        char *newData;

        if ( !builder->data ) {
                return qfalse;
        }

        required = builder->length + extra + 1;
        if ( required <= builder->capacity ) {
                return qtrue;
        }

        while ( builder->capacity < required ) {
                builder->capacity *= 2;
        }

        newData = Z_Malloc( builder->capacity );
        if ( !newData ) {
                return qfalse;
        }

        Com_Memcpy( newData, builder->data, builder->length + 1 );
        Z_Free( builder->data );
        builder->data = newData;
        return qtrue;
}

static qboolean SV_LadderJsonAppendRaw( ladderJsonBuilder_t *builder, const char *text, size_t length ) {
        if ( !SV_LadderJsonEnsure( builder, length ) ) {
                return qfalse;
        }

        Com_Memcpy( builder->data + builder->length, text, length );
        builder->length += length;
        builder->data[builder->length] = '\0';
        return qtrue;
}

static qboolean SV_LadderJsonAppendChar( ladderJsonBuilder_t *builder, char ch ) {
        if ( !SV_LadderJsonEnsure( builder, 1 ) ) {
                return qfalse;
        }

        builder->data[builder->length++] = ch;
        builder->data[builder->length] = '\0';
        return qtrue;
}

static qboolean SV_LadderJsonAppendString( ladderJsonBuilder_t *builder, const char *text ) {
        const unsigned char *cursor;

        if ( !SV_LadderJsonAppendChar( builder, '\"' ) ) {
                return qfalse;
        }

        if ( !text ) {
                text = "";
        }

        cursor = (const unsigned char *)text;
        while ( *cursor ) {
                unsigned char c = *cursor++;

                switch ( c ) {
                case '\\':
                        if ( !SV_LadderJsonAppendRaw( builder, "\\\\", 2 ) ) {
                                return qfalse;
                        }
                        break;
                case '\"':
                        if ( !SV_LadderJsonAppendRaw( builder, "\\\"", 2 ) ) {
                                return qfalse;
                        }
                        break;
                case '\b':
                        if ( !SV_LadderJsonAppendRaw( builder, "\\b", 2 ) ) {
                                return qfalse;
                        }
                        break;
                case '\f':
                        if ( !SV_LadderJsonAppendRaw( builder, "\\f", 2 ) ) {
                                return qfalse;
                        }
                        break;
                case '\n':
                        if ( !SV_LadderJsonAppendRaw( builder, "\\n", 2 ) ) {
                                return qfalse;
                        }
                        break;
                case '\r':
                        if ( !SV_LadderJsonAppendRaw( builder, "\\r", 2 ) ) {
                                return qfalse;
                        }
                        break;
                case '\t':
                        if ( !SV_LadderJsonAppendRaw( builder, "\\t", 2 ) ) {
                                return qfalse;
                        }
                        break;
                default:
                        if ( c < 0x20 ) {
                                char buffer[7];
                                Com_sprintf( buffer, sizeof( buffer ), "\\u%04x", c );
                                if ( !SV_LadderJsonAppendRaw( builder, buffer, strlen( buffer ) ) ) {
                                        return qfalse;
                                }
                        } else {
                                if ( !SV_LadderJsonEnsure( builder, 1 ) ) {
                                        return qfalse;
                                }
                                builder->data[builder->length++] = (char)c;
                        }
                        break;
                }
        }

        if ( !SV_LadderJsonAppendChar( builder, '\"' ) ) {
                return qfalse;
        }

        return qtrue;
}

static qboolean SV_LadderJsonAppendInt( ladderJsonBuilder_t *builder, int value ) {
        char buffer[32];

        Com_sprintf( buffer, sizeof( buffer ), "%d", value );
        return SV_LadderJsonAppendRaw( builder, buffer, strlen( buffer ) );
}

static qboolean SV_LadderIsFinite( float value ) {
#if defined(_MSC_VER)
        return _finite( value ) != 0;
#else
        return isfinite( value );
#endif
}

static qboolean SV_LadderJsonAppendFloat( ladderJsonBuilder_t *builder, float value ) {
        char buffer[48];

        if ( Q_isnan( value ) || !SV_LadderIsFinite( value ) ) {
                value = 0.0f;
        }

        Com_sprintf( buffer, sizeof( buffer ), "%.3f", value );
        return SV_LadderJsonAppendRaw( builder, buffer, strlen( buffer ) );
}

static qboolean SV_LadderJsonAppendBoolean( ladderJsonBuilder_t *builder, qboolean value ) {
        if ( value ) {
                return SV_LadderJsonAppendRaw( builder, "true", 4 );
        }
        return SV_LadderJsonAppendRaw( builder, "false", 5 );
}

static const char *SV_LadderTeamName( int team ) {
        switch ( team ) {
        case TEAM_RED:
                return "red";
        case TEAM_BLUE:
                return "blue";
        case TEAM_GREEN:
                return "green";
        case TEAM_YELLOW:
                return "yellow";
        case TEAM_SPECTATOR:
                return "spectator";
        default:
                break;
        }

        return "free";
}

static qboolean G_LadderGametypeHasRaceFields( int gametype ) {
        return ( gametype == GT_RACING ||
                 gametype == GT_RACING_DM ||
                 gametype == GT_SPRINT ||
                 gametype == GT_DRAG ||
                 gametype == GT_TEAM_RACING ||
                 gametype == GT_TEAM_RACING_DM ||
                 gametype == GT_ELIMINATION );
}

qboolean G_LadderValidatePayload( ladderMatchPayload_t *payload, qboolean blockOnHardErrors ) {
        int i;
        qboolean hasRaceFields;
        qboolean killSemantics;
        qboolean hasHardErrors;

        if ( !payload ) {
                return qfalse;
        }

        payload->validationWarnings = 0;
        payload->validationErrors = 0;
        payload->validationReason[0] = '\0';

        if ( !payload->matchId[0] || !payload->mode[0] || !payload->mapName[0] ) {
                payload->validationErrors |= LADDER_PAYLOAD_ERR_MISSING_REQUIRED;
                Q_strncpyz( payload->validationReason, "missing_required_fields", sizeof( payload->validationReason ) );
        }

        if ( payload->durationSeconds < 0 || payload->startEpoch < 0 || payload->endEpoch < 0 ) {
                payload->validationErrors |= LADDER_PAYLOAD_ERR_VALUE_RANGE;
                Q_strncpyz( payload->validationReason, "negative_match_timing", sizeof( payload->validationReason ) );
        }

        hasRaceFields = G_LadderGametypeHasRaceFields( payload->gametype );
        if ( hasRaceFields ) {
                if ( payload->gametype != GT_DRAG && payload->numberOfLaps <= 0 ) {
                        payload->validationErrors |= LADDER_PAYLOAD_ERR_MISSING_REQUIRED;
                        Q_strncpyz( payload->validationReason, "numberOfLaps_required_for_race_mode", sizeof( payload->validationReason ) );
                }
        } else if ( payload->numberOfLaps != 0 || payload->raceStartTime != 0 || payload->raceEndTime != 0 ) {
                payload->validationWarnings |= LADDER_PAYLOAD_WARN_FORBIDDEN_MODE_FIELDS;
        }

        killSemantics = ( payload->gametype == GT_DEATHMATCH ||
                          payload->gametype == GT_TEAM ||
                          payload->gametype == GT_DERBY ||
                          payload->gametype == GT_LCS ||
                          payload->gametype == GT_ELIMINATION ||
                          payload->gametype == GT_RACING_DM ||
                          payload->gametype == GT_TEAM_RACING_DM ||
                          payload->gametype == GT_CTF ||
                          payload->gametype == GT_CTF4 ||
                          payload->gametype == GT_DOMINATION ||
                          payload->gametype == GT_KOTH );

        if ( payload->playerCount < 0 || payload->playerCount > MAX_CLIENTS ) {
                payload->validationErrors |= LADDER_PAYLOAD_ERR_VALUE_RANGE;
                Q_strncpyz( payload->validationReason, "playerCount_out_of_range", sizeof( payload->validationReason ) );
                if ( payload->playerCount < 0 ) {
                        payload->playerCount = 0;
                } else if ( payload->playerCount > MAX_CLIENTS ) {
                        payload->playerCount = MAX_CLIENTS;
                }
                payload->validationWarnings |= LADDER_PAYLOAD_WARN_LAPCOUNT_REPAIRED;
        }

        for ( i = 0; i < payload->playerCount; ++i ) {
                ladderPlayerPayload_t *player = &payload->players[i];
                int expectedLapCount;
                int j;
                float expectedKdRatio;

                if ( payload->gametype == GT_DRAG ) {
                        qboolean finished = !strcmp( player->dragStatus, "finished" );
                        qboolean invalid = !strcmp( player->dragStatus, "false_start" ) || !strcmp( player->dragStatus, "dnf" );
                        qboolean bad = !finished && !invalid;
                        if ( payload->numberOfLaps != 0 || payload->trackReversed ||
                                payload->playerCount < 1 || payload->playerCount > 2 ||
                                payload->dragDuel != ( payload->playerCount == 2 ) ||
                                ( !payload->dragDuel && payload->winnerClientNum != -1 ) ) bad = qtrue;
                        /* A bot may race the second lane, as in the other modes. */
                        if ( player->team != TEAM_FREE || player->bestLapMs ||
                                player->lapCount || player->kills || player->deaths || player->survivalMs ) bad = qtrue;
                        if ( player->reactionMs < 0 || player->reactionMs > 120000 ||
                                player->elapsedMs < 0 || player->elapsedMs > 120000 ||
                                player->totalRaceMs < 0 || player->totalRaceMs > 120000 ||
                                !SV_LadderIsFinite( player->trapSpeedKph ) || player->trapSpeedKph < 0.0f || player->trapSpeedKph > 1000.0f ) bad = qtrue;
                        /* Heats per match are odd; a heat win needs a valid finish. */
                        if ( payload->dragBestOf < 0 || payload->dragBestOf > 7 ||
                                ( payload->dragBestOf && !( payload->dragBestOf & 1 ) ) ||
                                player->dragHeatWins < 0 || player->dragHeatWins > 7 ||
                                ( !finished && player->dragHeatWins ) ) bad = qtrue;
                        if ( finished ) {
                                /* A faster reaction is a false start in the game rules. */
                                if ( player->reactionMs < DRAG_MIN_REACTION_MS ) bad = qtrue;
                                if ( player->elapsedMs <= 0 || player->totalRaceMs != player->reactionMs + player->elapsedMs ||
                                        player->position < 1 || player->position > payload->playerCount || player->finishRaceTime <= 0 ) bad = qtrue;
                        } else if ( player->reactionMs || player->elapsedMs || player->totalRaceMs ||
                                player->trapSpeedKph != 0.0f || player->finishRaceTime || player->position ) bad = qtrue;
                        if ( bad ) {
                                payload->validationErrors |= LADDER_PAYLOAD_ERR_INTERNAL_CONSISTENCY;
                                Q_strncpyz( payload->validationReason, "invalid_drag_result", sizeof( payload->validationReason ) );
                        }
                }

                if ( player->team < TEAM_FREE || player->team > TEAM_SPECTATOR ) {
                        payload->validationErrors |= LADDER_PAYLOAD_ERR_VALUE_RANGE;
                        Q_strncpyz( payload->validationReason, "invalid_team_id", sizeof( payload->validationReason ) );
                }
                if ( player->bestLapMs < 0 || player->totalRaceMs < 0 || player->finishRaceTime < 0 || player->deaths < 0 ) {
                        payload->validationErrors |= LADDER_PAYLOAD_ERR_VALUE_RANGE;
                        Q_strncpyz( payload->validationReason, "negative_player_timing_or_deaths", sizeof( payload->validationReason ) );
                }

                expectedLapCount = player->lapCount;
                if ( expectedLapCount < 0 ) {
                        expectedLapCount = 0;
                }
                if ( expectedLapCount > LADDER_MAX_LAP_TIMES ) {
                        expectedLapCount = LADDER_MAX_LAP_TIMES;
                }
                if ( hasRaceFields && payload->numberOfLaps > 0 && expectedLapCount > payload->numberOfLaps ) {
                        payload->validationWarnings |= LADDER_PAYLOAD_WARN_LAPCOUNT_REPAIRED;
                }
                if ( expectedLapCount != player->lapCount ) {
                        payload->validationWarnings |= LADDER_PAYLOAD_WARN_LAPCOUNT_REPAIRED;
                        player->lapCount = expectedLapCount;
                }

                for ( j = 0; j < player->lapCount; ++j ) {
                        if ( player->lapTimes[j] <= 0 ) {
                                payload->validationErrors |= LADDER_PAYLOAD_ERR_INTERNAL_CONSISTENCY;
                                Q_strncpyz( payload->validationReason, "lapCount_lapTimes_inconsistent", sizeof( payload->validationReason ) );
                                break;
                        }
                }

                if ( killSemantics ) {
                        if ( player->deaths > 0 ) {
                                expectedKdRatio = (float)player->kills / (float)player->deaths;
                        } else {
                                expectedKdRatio = (float)player->kills;
                        }
                        if ( fabsf( expectedKdRatio - player->kdRatio ) > 0.01f ) {
                                payload->validationWarnings |= LADDER_PAYLOAD_WARN_KD_RATIO_REPAIRED;
                                player->kdRatio = expectedKdRatio;
                        }
                }
        }

        hasHardErrors = payload->validationErrors != 0;
        if ( hasHardErrors && blockOnHardErrors ) {
                payload->valid = qfalse;
        }

        return hasHardErrors ? qfalse : qtrue;
}

static qboolean SV_LadderJsonAppendKey( ladderJsonBuilder_t *builder, const char *key, qboolean *first ) {
        if ( !SV_LadderJsonEnsure( builder, 1 ) ) {
                return qfalse;
        }

        if ( !*first ) {
                if ( !SV_LadderJsonAppendChar( builder, ',' ) ) {
                        return qfalse;
                }
        } else {
                *first = qfalse;
        }

        if ( !SV_LadderJsonAppendString( builder, key ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendChar( builder, ':' ) ) {
                return qfalse;
        }
        return qtrue;
}

static qboolean SV_LadderJsonAppendTeamArray( ladderJsonBuilder_t *builder, const int *values, int count ) {
        int i;

        if ( !SV_LadderJsonAppendChar( builder, '[' ) ) {
                return qfalse;
        }
        for ( i = 0; i < count; ++i ) {
                if ( i > 0 ) {
                        if ( !SV_LadderJsonAppendChar( builder, ',' ) ) {
                                return qfalse;
                        }
                }
                if ( !SV_LadderJsonAppendInt( builder, values[i] ) ) {
                        return qfalse;
                }
        }
        if ( !SV_LadderJsonAppendChar( builder, ']' ) ) {
                return qfalse;
        }
        return qtrue;
}

static qboolean SV_LadderJsonAppendLapArray( ladderJsonBuilder_t *builder, const ladderPlayerPayload_t *player ) {
        int count = player->lapCount;
        int i;

        if ( count < 0 ) {
                count = 0;
        }
        if ( count > RACE_MAX_RECORDED_LAPS ) {
                count = RACE_MAX_RECORDED_LAPS;
        }

        if ( !SV_LadderJsonAppendChar( builder, '[' ) ) {
                return qfalse;
        }
        for ( i = 0; i < count; ++i ) {
                if ( i > 0 ) {
                        if ( !SV_LadderJsonAppendChar( builder, ',' ) ) {
                                return qfalse;
                        }
                }
                if ( !SV_LadderJsonAppendInt( builder, player->lapTimes[i] ) ) {
                        return qfalse;
                }
        }
        if ( !SV_LadderJsonAppendChar( builder, ']' ) ) {
                return qfalse;
        }
        return qtrue;
}

static qboolean SV_LadderJsonAppendPlayer( ladderJsonBuilder_t *builder,
        const ladderPlayerPayload_t *player, qboolean isKoth, qboolean isAutoball, qboolean isDrag,
        qboolean isHotPotato ) {
        qboolean first = qtrue;
        const char *teamName = SV_LadderTeamName( player->team );

        if ( !SV_LadderJsonAppendChar( builder, '{' ) ) {
                return qfalse;
        }

        if ( !SV_LadderJsonAppendKey( builder, "clientNum", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->clientNum ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "playerId", &first ) ||
             !SV_LadderJsonAppendString( builder, player->playerId ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "guid", &first ) ||
             !SV_LadderJsonAppendString( builder, player->guid ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "name", &first ) ||
             !SV_LadderJsonAppendString( builder, player->name ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "cleanName", &first ) ||
             !SV_LadderJsonAppendString( builder, player->cleanName ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "displayName", &first ) ||
             !SV_LadderJsonAppendString( builder, player->cleanName ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "model", &first ) ||
             !SV_LadderJsonAppendString( builder, player->model ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "vehicle", &first ) ||
             !SV_LadderJsonAppendString( builder, player->vehicle ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "team", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->team ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "teamName", &first ) ||
             !SV_LadderJsonAppendString( builder, teamName ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "isBot", &first ) ||
             !SV_LadderJsonAppendBoolean( builder, player->isBot ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "score", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->score ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "rawScore", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->score ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "playerScore", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->score ) ) {
                return qfalse;
        }
        {
                profile_rank_t rank;

                if ( SV_LadderGetRankForScore( player->score, &rank ) ) {
                        if ( !SV_LadderJsonAppendKey( builder, "rankTier", &first ) ||
                             !SV_LadderJsonAppendInt( builder, rank.index ) ) {
                                return qfalse;
                        }
                        if ( !SV_LadderJsonAppendKey( builder, "rankName", &first ) ||
                             !SV_LadderJsonAppendString( builder, rank.current ? rank.current->name : "" ) ) {
                                return qfalse;
                        }
                }
        }
        if ( !SV_LadderJsonAppendKey( builder, "ping", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->ping ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "time", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->time ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "scoreFlags", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->scoreFlags ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "powerUps", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->powerUps ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "accuracy", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->accuracy ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "impressiveCount", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->impressiveCount ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "impressiveTelefragCount", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->impressiveTelefragCount ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "excellentCount", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->excellentCount ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "gauntletCount", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->gauntletCount ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "defendCount", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->defendCount ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "assistCount", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->assistCount ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "perfect", &first ) ||
             !SV_LadderJsonAppendBoolean( builder, player->perfect ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "captures", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->captures ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "damageDealt", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->damageDealt ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "damageTaken", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->damageTaken ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "position", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->position ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "bestLapMs", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->bestLapMs ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "totalRaceMs", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->totalRaceMs ) ) {
                return qfalse;
        }
        if ( isDrag &&
             ( !SV_LadderJsonAppendKey( builder, "dragStatus", &first ) ||
               !SV_LadderJsonAppendString( builder, player->dragStatus ) ||
               !SV_LadderJsonAppendKey( builder, "reactionMs", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->reactionMs ) ||
               !SV_LadderJsonAppendKey( builder, "elapsedMs", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->elapsedMs ) ||
               !SV_LadderJsonAppendKey( builder, "trapSpeedKph", &first ) ||
               !SV_LadderJsonAppendFloat( builder, player->trapSpeedKph ) ||
               !SV_LadderJsonAppendKey( builder, "dragHeatWins", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->dragHeatWins ) ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "lapCount", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->lapCount ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "lapTimes", &first ) ||
             !SV_LadderJsonAppendLapArray( builder, player ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "kills", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->kills ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "deaths", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->deaths ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "zoneHoldMs", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->zoneHoldMs ) ) {
                return qfalse;
        }
        if ( isKoth &&
             ( !SV_LadderJsonAppendKey( builder, "kothContestTimeMs", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->kothContestTimeMs ) ) ) {
                return qfalse;
        }
        if ( isAutoball &&
             ( !SV_LadderJsonAppendKey( builder, "autoballGoals", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->autoballGoals ) ||
               !SV_LadderJsonAppendKey( builder, "autoballAssists", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->autoballAssists ) ||
               !SV_LadderJsonAppendKey( builder, "autoballSaves", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->autoballSaves ) ||
               !SV_LadderJsonAppendKey( builder, "autoballShots", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->autoballShots ) ||
               !SV_LadderJsonAppendKey( builder, "autoballDemos", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->autoballDemos ) ) ) {
                return qfalse;
        }
        if ( isHotPotato &&
             ( !SV_LadderJsonAppendKey( builder, "hotPotatoPasses", &first ) ||
               !SV_LadderJsonAppendInt( builder, player->hotPotatoPasses ) ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "zoneActiveSigil", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->zoneActiveSigil ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "survivalMs", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->survivalMs ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "eliminationRound", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->eliminationRound ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "eliminationPlayersRemaining", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->eliminationPlayersRemaining ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "eliminationMetric", &first ) ||
             !SV_LadderJsonAppendFloat( builder, player->eliminationMetric ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "finishRaceTime", &first ) ||
             !SV_LadderJsonAppendInt( builder, player->finishRaceTime ) ) {
                return qfalse;
        }
        if ( !SV_LadderJsonAppendKey( builder, "kdRatio", &first ) ||
             !SV_LadderJsonAppendFloat( builder, player->kdRatio ) ) {
                return qfalse;
        }

        /* Career profile snapshot */
        if ( player->profileAttached ) {
                const ladderProfileSnapshot_t *snap = &player->profile;
                qboolean profFirst = qtrue;
                int i;

                if ( !SV_LadderJsonAppendKey( builder, "profile", &first ) ||
                     !SV_LadderJsonAppendChar( builder, '{' ) ) {
                        return qfalse;
                }

#define SNAP_INT(key, field) \
                if ( !SV_LadderJsonAppendKey( builder, key, &profFirst ) || \
                     !SV_LadderJsonAppendInt( builder, snap->field ) ) { return qfalse; }
#define SNAP_FLT(key, field) \
                if ( !SV_LadderJsonAppendKey( builder, key, &profFirst ) || \
                     !SV_LadderJsonAppendFloat( builder, (float)snap->field ) ) { return qfalse; }
#define SNAP_STR(key, field) \
                if ( !SV_LadderJsonAppendKey( builder, key, &profFirst ) || \
                     !SV_LadderJsonAppendString( builder, snap->field ) ) { return qfalse; }

                if ( !SV_LadderJsonAppendKey( builder, "valid", &profFirst ) ||
                     !SV_LadderJsonAppendBoolean( builder, snap->valid ) ) {
                        return qfalse;
                }

                if ( !snap->valid ) {
                        if ( !SV_LadderJsonAppendChar( builder, '}' ) ) {
                                return qfalse;
                        }
                } else {
                        SNAP_INT( "snapshotEpoch",    snapshotEpoch    )
                        SNAP_INT( "snapshotRevision", snapshotRevision )
                        SNAP_INT( "playerScore",      playerScore      )
                        SNAP_INT( "currentRank",      currentRank      )
                        SNAP_INT( "highestRank",      highestRank      )
                        SNAP_INT( "wins",             wins             )
                        SNAP_INT( "losses",           losses           )
                        SNAP_INT( "kills",            kills            )
                        SNAP_INT( "deaths",           deaths           )
                        SNAP_INT( "flagCaptures",     flagCaptures     )
                        SNAP_INT( "flagAssists",      flagAssists      )
                        SNAP_INT( "bestLapMs",        bestLapMs        )
                        SNAP_INT( "accuracyAwards",   accuracyAwards   )
                        SNAP_INT( "excellentAwards",  excellentAwards  )
                        SNAP_INT( "impressiveAwards", impressiveAwards )
                        SNAP_INT( "perfectAwards",    perfectAwards    )
                        SNAP_INT( "damageDealt",      damageDealt      )
                        SNAP_INT( "damageTaken",      damageTaken      )
                        SNAP_FLT( "distanceKm",       distanceKm       )
                        SNAP_FLT( "topSpeedKph",      topSpeedKph      )
                        SNAP_FLT( "fuelUsed",         fuelUsed         )
                        SNAP_STR( "mostUsedVehicle",  mostUsedVehicle  )
                        SNAP_INT( "gamesPlayed",      gamesPlayed      )

                        /* ── GT_RACING ── */
                        SNAP_INT( "racingWins",       racingWins       )
                        SNAP_INT( "racingPodiums",    racingPodiums    )
                        SNAP_INT( "racingCompleted",  racingCompleted  )
                        SNAP_INT( "racingTotalMs",    racingTotalMs    )

                        /* ── GT_RACING_DM ── */
                        SNAP_INT( "racingDmWins",       racingDmWins       )
                        SNAP_INT( "racingDmPodiums",    racingDmPodiums    )
                        SNAP_INT( "racingDmCompleted",  racingDmCompleted  )
                        SNAP_INT( "racingDmTotalMs",    racingDmTotalMs    )

                        /* ── GT_SPRINT ── */
                        SNAP_INT( "sprintWins",       sprintWins       )
                        SNAP_INT( "sprintCompleted",  sprintCompleted  )
                        SNAP_INT( "sprintBestMs",     sprintBestMs     )

                        SNAP_INT( "dragWins",           dragWins           )
                        SNAP_INT( "dragCompleted",      dragCompleted      )
                        SNAP_INT( "dragBestMs",         dragBestMs         )
                        SNAP_INT( "dragBestReactionMs", dragBestReactionMs )
                        SNAP_INT( "dragBestElapsedMs",  dragBestElapsedMs  )

                        /* ── GT_ELIMINATION ── */
                        SNAP_INT( "eliminationWins",              eliminationWins              )
                        SNAP_INT( "eliminationCompleted",         eliminationCompleted         )
                        SNAP_INT( "eliminationTotalRoundsLasted", eliminationTotalRoundsLasted )

                        /* ── GT_LCS ── */
                        SNAP_INT( "lcsWins",             lcsWins            )
                        SNAP_INT( "lcsCompleted",        lcsCompleted       )
                        SNAP_INT( "lcsTotalSurvivalMs",  lcsTotalSurvivalMs )

                        /* ── GT_DERBY ── */
                        SNAP_INT( "derbyWins",       derbyWins       )
                        SNAP_INT( "derbyCompleted",  derbyCompleted  )
                        SNAP_INT( "derbyKills",      derbyKills      )

                        /* ── GT_DEATHMATCH ── */
                        SNAP_INT( "dmWins",       dmWins       )
                        SNAP_INT( "dmCompleted",  dmCompleted  )
                        SNAP_INT( "dmKills",      dmKills      )

                        /* ── GT_CTF ── */
                        SNAP_INT( "ctfWins",       ctfWins       )
                        SNAP_INT( "ctfCompleted",  ctfCompleted  )
                        SNAP_INT( "ctfCaptures",   ctfCaptures   )

                        /* ── GT_CTF4 ── */
                        SNAP_INT( "ctf4Wins",       ctf4Wins       )
                        SNAP_INT( "ctf4Completed",  ctf4Completed  )
                        SNAP_INT( "ctf4Captures",   ctf4Captures   )

                        /* ── GT_TEAM ── */
                        SNAP_INT( "teamWins",       teamWins       )
                        SNAP_INT( "teamCompleted",  teamCompleted  )
                        SNAP_INT( "teamKills",      teamKills      )

                        /* ── GT_TEAM_RACING ── */
                        SNAP_INT( "teamRacingWins",       teamRacingWins       )
                        SNAP_INT( "teamRacingCompleted",  teamRacingCompleted  )
                        SNAP_INT( "teamRacingPodiums",    teamRacingPodiums    )

                        /* ── GT_TEAM_RACING_DM ── */
                        SNAP_INT( "teamRacingDmWins",       teamRacingDmWins       )
                        SNAP_INT( "teamRacingDmCompleted",  teamRacingDmCompleted  )
                        SNAP_INT( "teamRacingDmPodiums",    teamRacingDmPodiums    )

                        /* ── GT_DOMINATION ── */
                        SNAP_INT( "dominationWins",        dominationWins        )
                        SNAP_INT( "dominationCompleted",   dominationCompleted   )
                        SNAP_INT( "dominationZoneHoldMs",  dominationZoneHoldMs  )

                        /* ── GT_KOTH ── */
                        SNAP_INT( "kothWins",        kothWins        )
                        SNAP_INT( "kothCompleted",   kothCompleted   )
                        SNAP_INT( "kothZoneHoldMs",  kothZoneHoldMs  )

                        /* ── GT_AUTOBALL ── */
                        SNAP_INT( "autoballWins",       autoballWins       )
                        SNAP_INT( "autoballCompleted",  autoballCompleted  )
                        SNAP_INT( "autoballGoals",      autoballGoals      )

                        /* ── GT_HOTPOTATO ── */
                        SNAP_INT( "hotPotatoWins",       hotPotatoWins       )
                        SNAP_INT( "hotPotatoCompleted",  hotPotatoCompleted  )
                        SNAP_INT( "hotPotatoPasses",     hotPotatoPasses     )

                        if ( !SV_LadderJsonAppendKey( builder, "achievementTiers", &profFirst ) ||
                             !SV_LadderJsonAppendChar( builder, '[' ) ) {
                                return qfalse;
                        }
                        for ( i = 0; i < (int)( sizeof( snap->achievementTiers ) / sizeof( snap->achievementTiers[0] ) ); ++i ) {
                                if ( i > 0 && !SV_LadderJsonAppendChar( builder, ',' ) ) {
                                        return qfalse;
                                }
                                if ( !SV_LadderJsonAppendInt( builder, snap->achievementTiers[i] ) ) {
                                        return qfalse;
                                }
                        }
                        if ( !SV_LadderJsonAppendChar( builder, ']' ) ||
                             !SV_LadderJsonAppendChar( builder, '}' ) ) {
                                return qfalse;
                        }
                }
        }
#undef SNAP_INT
#undef SNAP_FLT
#undef SNAP_STR

        if ( !SV_LadderJsonAppendChar( builder, '}' ) ) {
                return qfalse;
        }

        return qtrue;
}

static char *SV_LadderSerializeMatch( const ladderMatchPayload_t *payload, size_t *lengthOut ) {
        ladderJsonBuilder_t builder;
        qboolean first = qtrue;
        int i;

        if ( !payload || !payload->valid ) {
                return NULL;
        }

        if ( !SV_LadderJsonInit( &builder, LADDER_JSON_INITIAL_CAPACITY ) ) {
                return NULL;
        }

        if ( !SV_LadderJsonAppendChar( &builder, '{' ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        if ( !SV_LadderJsonAppendKey( &builder, "matchId", &first ) ||
             !SV_LadderJsonAppendString( &builder, payload->matchId ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "serverMatchSeq", &first ) ||
             !SV_LadderJsonAppendInt( &builder, payload->serverMatchSeq ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "validationWarnings", &first ) ||
             !SV_LadderJsonAppendInt( &builder, payload->validationWarnings ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "validationErrors", &first ) ||
             !SV_LadderJsonAppendInt( &builder, payload->validationErrors ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "validationReason", &first ) ||
             !SV_LadderJsonAppendString( &builder, payload->validationReason ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        if ( !SV_LadderJsonAppendKey( &builder, "mode", &first ) ||
             !SV_LadderJsonAppendString( &builder, payload->mode ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        if ( !SV_LadderJsonAppendKey( &builder, "gametype", &first ) ||
             !SV_LadderJsonAppendInt( &builder, payload->gametype ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        if ( !SV_LadderJsonAppendKey( &builder, "map", &first ) ||
             !SV_LadderJsonAppendString( &builder, payload->mapName ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        if ( !SV_LadderJsonAppendKey( &builder, "startTime", &first ) ||
             !SV_LadderJsonAppendString( &builder, payload->startTimeIso ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "endTime", &first ) ||
             !SV_LadderJsonAppendString( &builder, payload->endTimeIso ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "duration", &first ) ||
             !SV_LadderJsonAppendString( &builder, payload->durationIso ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "startEpoch", &first ) ||
             !SV_LadderJsonAppendInt( &builder, payload->startEpoch ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "endEpoch", &first ) ||
             !SV_LadderJsonAppendInt( &builder, payload->endEpoch ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "durationSeconds", &first ) ||
             !SV_LadderJsonAppendInt( &builder, payload->durationSeconds ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        if ( !SV_LadderJsonAppendKey( &builder, "server", &first ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendChar( &builder, '{' ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        {
                qboolean serverFirst = qtrue;
                if ( !SV_LadderJsonAppendKey( &builder, "name", &serverFirst ) ||
                     !SV_LadderJsonAppendString( &builder, payload->serverName ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "host", &serverFirst ) ||
                     !SV_LadderJsonAppendString( &builder, payload->serverHost ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "build", &serverFirst ) ||
                     !SV_LadderJsonAppendString( &builder, payload->serverBuild ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "dedicated", &serverFirst ) ||
                     !SV_LadderJsonAppendBoolean( &builder, payload->isDedicated ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
        }
        if ( !SV_LadderJsonAppendChar( &builder, '}' ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        if ( !SV_LadderJsonAppendKey( &builder, "settings", &first ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendChar( &builder, '{' ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        {
                qboolean settingsFirst = qtrue;
                if ( !SV_LadderJsonAppendKey( &builder, "g_gametype", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->gametype ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "levelStartTime", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->levelStartTime ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "levelEndTime", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->levelEndTime ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "raceStartTime", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->raceStartTime ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "raceEndTime", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->raceEndTime ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "finishRaceTime", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->finishRaceTime ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "winnerClientNum", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->winnerClientNum ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( payload->gametype == GT_DRAG &&
                     ( !SV_LadderJsonAppendKey( &builder, "dragDuel", &settingsFirst ) ||
                       !SV_LadderJsonAppendBoolean( &builder, payload->dragDuel ) ||
                       !SV_LadderJsonAppendKey( &builder, "dragBestOf", &settingsFirst ) ||
                       !SV_LadderJsonAppendInt( &builder, payload->dragBestOf > 0 ? payload->dragBestOf : 1 ) ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "numberOfLaps", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->numberOfLaps ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "trackReversed", &settingsFirst ) ||
                     !SV_LadderJsonAppendBoolean( &builder, payload->trackReversed ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "eliminationStartDelay", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->eliminationStartDelay ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "eliminationInterval", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->eliminationInterval ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "eliminationWarning", &settingsFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->eliminationWarning ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
        }
        if ( !SV_LadderJsonAppendChar( &builder, '}' ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        /* Q3Rally: the weather of the match */
        {
                qboolean weatherFirst = qtrue;

                if ( !SV_LadderJsonAppendKey( &builder, "weather", &first ) ||
                     !SV_LadderJsonAppendChar( &builder, '{' ) ||
                     !SV_LadderJsonAppendKey( &builder, "condition", &weatherFirst ) ||
                     !SV_LadderJsonAppendString( &builder, payload->weatherCondition[0] ? payload->weatherCondition : "dry" ) ||
                     !SV_LadderJsonAppendKey( &builder, "mode", &weatherFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->weatherMode ) ||
                     !SV_LadderJsonAppendKey( &builder, "wetPct", &weatherFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->weatherWetPct ) ||
                     !SV_LadderJsonAppendKey( &builder, "snowPct", &weatherFirst ) ||
                     !SV_LadderJsonAppendInt( &builder, payload->weatherSnowPct ) ||
                     !SV_LadderJsonAppendKey( &builder, "map", &weatherFirst ) ||
                     !SV_LadderJsonAppendString( &builder, payload->weatherMap[0] ? payload->weatherMap : "none" ) ||
                     !SV_LadderJsonAppendChar( &builder, '}' ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
        }

        if ( !SV_LadderJsonAppendKey( &builder, "teamScores", &first ) ||
             !SV_LadderJsonAppendTeamArray( &builder, payload->teamScores, TEAM_NUM_TEAMS ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( !SV_LadderJsonAppendKey( &builder, "teamTimes", &first ) ||
             !SV_LadderJsonAppendTeamArray( &builder, payload->teamTimes, TEAM_NUM_TEAMS ) ) {
                Z_Free( builder.data );
                return NULL;
        }
        if ( payload->gametype == GT_KOTH &&
             ( !SV_LadderJsonAppendKey( &builder, "teamHoldMs", &first ) ||
               !SV_LadderJsonAppendTeamArray( &builder, payload->teamHoldMs, TEAM_NUM_TEAMS ) ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        {
                int playerCount = payload->playerCount;
                if ( playerCount < 0 ) {
                        playerCount = 0;
                } else if ( playerCount > MAX_CLIENTS ) {
                        Com_Printf( "Ladder: clamping playerCount from %d to %d\n",
                                payload->playerCount, MAX_CLIENTS );
                        playerCount = MAX_CLIENTS;
                }
                if ( !SV_LadderJsonAppendKey( &builder, "playerCount", &first ) ||
                     !SV_LadderJsonAppendInt( &builder, playerCount ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }

                if ( !SV_LadderJsonAppendKey( &builder, "players", &first ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                if ( !SV_LadderJsonAppendChar( &builder, '[' ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
                for ( i = 0; i < playerCount; ++i ) {
                        if ( i > 0 ) {
                                if ( !SV_LadderJsonAppendChar( &builder, ',' ) ) {
                                        Z_Free( builder.data );
                                        return NULL;
                                }
                        }
                        if ( !SV_LadderJsonAppendPlayer( &builder, &payload->players[i],
                                payload->gametype == GT_KOTH ? qtrue : qfalse,
                                payload->gametype == GT_AUTOBALL ? qtrue : qfalse,
                                payload->gametype == GT_DRAG ? qtrue : qfalse,
                                payload->gametype == GT_HOTPOTATO ? qtrue : qfalse ) ) {
                                Z_Free( builder.data );
                                return NULL;
                        }
                }
                if ( !SV_LadderJsonAppendChar( &builder, ']' ) ) {
                        Z_Free( builder.data );
                        return NULL;
                }
        }

        if ( !SV_LadderJsonAppendChar( &builder, '}' ) ) {
                Z_Free( builder.data );
                return NULL;
        }

        if ( lengthOut ) {
                *lengthOut = builder.length;
        }
        return builder.data;
}

static void SV_LadderSanitizeComponent( const char *input, char *output, size_t outputSize ) {
        size_t written = 0;

        if ( outputSize == 0 ) {
                return;
        }

        if ( !input ) {
                input = LADDER_MATCH_ID_FALLBACK;
        }

        while ( *input && written + 1 < outputSize ) {
                char c = *input++;
                if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) ||
                     ( c >= '0' && c <= '9' ) || c == '-' || c == '_' ) {
                        output[written++] = c;
                }
        }

        if ( written == 0 ) {
                Q_strncpyz( output, LADDER_MATCH_ID_FALLBACK, outputSize );
        } else {
                output[written] = '\0';
        }
}

static void SV_LadderBuildSpoolName( ladderRequest_t *request ) {
        char safeId[32];
        int id;

        SV_LadderSanitizeComponent( request->matchId, safeId, sizeof( safeId ) );
        id = sv_ladder.nextFileId++;
        /* The prefix tells SV_LadderLoadSpool which endpoint a stored request
         * belongs to. */
        Com_sprintf( request->spoolName, sizeof( request->spoolName ),
                "%s-%08x-%02d-%s.json", request->isGhost ? "ghost" : "match",
                Sys_Milliseconds(), id & 0xff, safeId );
}

/* Request kind for log messages. */
static const char *SV_LadderRequestKind( const ladderRequest_t *request ) {
        return ( request && request->isGhost ) ? "ghost" : "match";
}

/* sv_ladderUrl points at .../matches; ghosts go to the sibling .../ghosts. */
static void SV_LadderBuildRequestUrl( const ladderRequest_t *request, char *out, size_t outSize ) {
        const char *base = sv_ladderUrl ? sv_ladderUrl->string : "";
        const char *found = NULL;
        const char *cursor = base;

        if ( !request || !request->isGhost ) {
                Q_strncpyz( out, base, outSize );
                return;
        }

        while ( ( cursor = strstr( cursor, "/matches" ) ) != NULL ) {
                found = cursor;
                cursor += 8;
        }

        if ( !found ) {
                Q_strncpyz( out, base, outSize );
                return;
        }

        Com_sprintf( out, outSize, "%.*s/ghosts%s", (int)( found - base ), base, found + 8 );
}

static qboolean SV_LadderEnsureSpoolDirectory( void ) {
        char home[MAX_OSPATH];
        char path[MAX_OSPATH];
        const char *homePath;

        sv_ladder.spoolReady = qfalse;
        sv_ladder.spoolDirectory[0] = '\0';

        homePath = Cvar_VariableString( "fs_homepath" );
        if ( !homePath || !homePath[0] ) {
                        return qfalse;
        }

        Q_strncpyz( home, homePath, sizeof( home ) );

        Com_sprintf( path, sizeof( path ), "%s%ctelemetry", home, PATH_SEP );
        if ( !Sys_Mkdir( path ) ) {
                Com_Printf( "Ladder: failed to create directory '%s' (%s)\n", path, strerror( errno ) );
                return qfalse;
        }

        Com_sprintf( path, sizeof( path ), "%s%ctelemetry%coutbox", home, PATH_SEP, PATH_SEP );
        if ( !Sys_Mkdir( path ) ) {
                Com_Printf( "Ladder: failed to create directory '%s' (%s)\n", path, strerror( errno ) );
                return qfalse;
        }

        Q_strncpyz( sv_ladder.spoolDirectory, path, sizeof( sv_ladder.spoolDirectory ) );
        sv_ladder.spoolReady = qtrue;
        return qtrue;
}

static void SV_LadderExtractMatchIdFromJson( ladderRequest_t *request ) {
        const char *needle = request->isGhost ? "\"ghostId\":\"" : "\"matchId\":\"";
        char *found;

        if ( !request->json ) {
                return;
        }

        found = strstr( request->json, needle );
        if ( found ) {
                char *cursor = found + strlen( needle );
                size_t length = 0;
                while ( *cursor && *cursor != '\"' && length + 1 < sizeof( request->matchId ) ) {
                        request->matchId[length++] = *cursor++;
                }
                request->matchId[length] = '\0';
        }
}

static void SV_LadderExtractServerNameFromJson( ladderRequest_t *request ) {
        const char *needle = "\"server\":{\"name\":\"";
        char *found;

        if ( !request || !request->json ) {
                return;
        }

        found = strstr( request->json, needle );
        if ( found ) {
                char *cursor = found + strlen( needle );
                size_t length = 0;
                while ( *cursor && *cursor != '"' && length + 1 < sizeof( request->serverName ) ) {
                        if ( *cursor == '\\' && cursor[1] ) {
                                ++cursor;
                        }
                        request->serverName[length++] = *cursor++;
                }
                request->serverName[length] = '\0';
        }
}

static void SV_LadderBuildSpoolProfilePath( const ladderRequest_t *request,
                                            char *path, size_t pathSize ) {
        Com_sprintf( path, pathSize, "%s.profile", request->spoolPath );
}

static qboolean SV_LadderWriteSpoolProfile( const ladderRequest_t *request ) {
        char path[MAX_OSPATH];
        FILE *file;
        size_t nameLength;

        if ( !request->profileName[0] ) {
                return qtrue;
        }

        nameLength = strlen( request->profileName );
        if ( nameLength == 0 || nameLength >= sizeof( request->profileName ) ) {
                return qfalse;
        }

        SV_LadderBuildSpoolProfilePath( request, path, sizeof( path ) );
        file = Sys_FOpen( path, "wb" );
        if ( !file ) {
                return qfalse;
        }
        if ( fwrite( request->profileName, 1, nameLength, file ) != nameLength ) {
                fclose( file );
                remove( path );
                return qfalse;
        }
        fclose( file );
        return qtrue;
}

static void SV_LadderReadSpoolProfile( ladderRequest_t *request ) {
        char path[MAX_OSPATH];
        FILE *file;
        size_t length;
        size_t i;

        if ( !request || !request->spoolPath[0] ) {
                return;
        }

        SV_LadderBuildSpoolProfilePath( request, path, sizeof( path ) );
        file = Sys_FOpen( path, "rb" );
        if ( !file ) {
                return;
        }

        length = fread( request->profileName, 1,
                        sizeof( request->profileName ) - 1, file );
        fclose( file );
        request->profileName[length] = '\0';
        while ( length > 0 && ( request->profileName[length - 1] == '\r' ||
                                request->profileName[length - 1] == '\n' ) ) {
                request->profileName[--length] = '\0';
        }
        for ( i = 0; i < length; ++i ) {
                char c = request->profileName[i];
                if ( !( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) ||
                        ( c >= '0' && c <= '9' ) || c == '_' || c == '-' ) ) {
                        request->profileName[0] = '\0';
                        return;
                }
        }
}

static qboolean SV_LadderResolveRequestApiKey( ladderRequest_t *request ) {
        char activeProfile[PROFILE_MAX_NAME];
        char apiKey[LADDER_REGISTER_KEY_MAX];
        char registeredName[68];
        char currentName[68];

        if ( !request ) {
                return qfalse;
        }
        if ( request->apiKey[0] ) {
                return qtrue;
        }

        Cvar_VariableStringBuffer( "profile_active", activeProfile, sizeof( activeProfile ) );
        if ( request->profileName[0] ) {
                if ( !SV_LadderLoadProfileCredentials( request->profileName,
                                                       apiKey, sizeof( apiKey ),
                                                       registeredName, sizeof( registeredName ) ) ||
                     ( request->serverName[0] && Q_stricmp( request->serverName, registeredName ) != 0 ) ) {
                        return qfalse;
                }
                Q_strncpyz( request->apiKey, apiKey, sizeof( request->apiKey ) );
                return qtrue;
        }

        /* Legacy outbox entries have no profile sidecar. Resolve them only
         * when the active profile's registered name matches the report. */
        if ( activeProfile[0] ) {
                if ( !SV_LadderLoadProfileCredentials( activeProfile,
                                                       apiKey, sizeof( apiKey ),
                                                       registeredName, sizeof( registeredName ) ) ||
                     !request->serverName[0] ||
                     Q_stricmp( request->serverName, registeredName ) != 0 ) {
                        return qfalse;
                }
                Q_strncpyz( request->profileName, activeProfile, sizeof( request->profileName ) );
                Q_strncpyz( request->apiKey, apiKey, sizeof( request->apiKey ) );
                return qtrue;
        }

        Cvar_VariableStringBuffer( "sv_hostname", currentName, sizeof( currentName ) );
        if ( request->serverName[0] && Q_stricmp( request->serverName, currentName ) != 0 ) {
                return qfalse;
        }
        if ( sv_ladderApiKey && sv_ladderApiKey->string[0] ) {
                Q_strncpyz( request->apiKey, sv_ladderApiKey->string, sizeof( request->apiKey ) );
                return qtrue;
        }
        return qfalse;
}

static qboolean SV_LadderWriteSpool( ladderRequest_t *request ) {
        char pathCopy[MAX_OSPATH];
        FILE *file;
        size_t written;

        if ( !sv_ladder.spoolReady || !request->json || !request->jsonLength ) {
                return qfalse;
        }

        if ( !request->spoolName[0] ) {
                SV_LadderBuildSpoolName( request );
        }

        Com_sprintf( request->spoolPath, sizeof( request->spoolPath ),
                "%s%c%s", sv_ladder.spoolDirectory, PATH_SEP, request->spoolName );

        Q_strncpyz( pathCopy, request->spoolPath, sizeof( pathCopy ) );
        if ( FS_CreatePath( pathCopy ) ) {
                Com_Printf( "Ladder: failed to prepare spool path '%s'\n", request->spoolPath );
                return qfalse;
        }

        if ( !SV_LadderWriteSpoolProfile( request ) ) {
                Com_Printf( "Ladder: failed to store profile identity for queued match %s\n",
                        request->matchId[0] ? request->matchId : "<unknown>" );
                return qfalse;
        }

        file = Sys_FOpen( request->spoolPath, "wb" );
        if ( !file ) {
                Com_Printf( "Ladder: failed to open spool file '%s' (%s)\n", request->spoolPath, strerror( errno ) );
                if ( request->profileName[0] ) {
                        char profilePath[MAX_OSPATH];
                        SV_LadderBuildSpoolProfilePath( request, profilePath, sizeof( profilePath ) );
                        remove( profilePath );
                }
                return qfalse;
        }

        written = fwrite( request->json, 1, request->jsonLength, file );
        fclose( file );

        if ( written != request->jsonLength ) {
                Com_Printf( "Ladder: failed to write spool file '%s' (%s)\n", request->spoolPath, strerror( errno ) );
                remove( request->spoolPath );
                if ( request->profileName[0] ) {
                        char profilePath[MAX_OSPATH];
                        SV_LadderBuildSpoolProfilePath( request, profilePath, sizeof( profilePath ) );
                        remove( profilePath );
                }
                return qfalse;
        }

        return qtrue;
}

static void SV_LadderQueuePush( ladderRequest_t *request ) {
        request->next = NULL;

        if ( !sv_ladder.tail ) {
                sv_ladder.head = request;
                sv_ladder.tail = request;
        } else {
                sv_ladder.tail->next = request;
                sv_ladder.tail = request;
        }
        sv_ladder.queueSize++;
}

static ladderRequest_t *SV_LadderQueuePop( void ) {
        ladderRequest_t *request = sv_ladder.head;

        if ( !request ) {
                return NULL;
        }

        sv_ladder.head = request->next;
        if ( !sv_ladder.head ) {
                sv_ladder.tail = NULL;
        }
        request->next = NULL;
        if ( sv_ladder.queueSize > 0 ) {
                sv_ladder.queueSize--;
        }
        return request;
}

static void SV_LadderFreeRequest( ladderRequest_t *request, qboolean keepSpool ) {
        if ( !request ) {
                return;
        }
#ifdef USE_CURL
        if ( request->headers ) {
                sv_curl_slist_free_all( request->headers );
                request->headers = NULL;
        }
        if ( request->easy ) {
                if ( sv_ladder.multi ) {
                        sv_curl_multi_remove_handle( sv_ladder.multi, request->easy );
                }
                sv_curl_easy_cleanup( request->easy );
                request->easy = NULL;
        }
#endif
        if ( request->json ) {
                Z_Free( request->json );
                request->json = NULL;
        }

        if ( request->spoolPath[0] && !keepSpool ) {
                if ( remove( request->spoolPath ) != 0 && errno != ENOENT ) {
                        Com_DPrintf( "Ladder: failed to remove spool file '%s' (%s)\n",
                                request->spoolPath, strerror( errno ) );
            }
                {
                        char profilePath[MAX_OSPATH];
                        SV_LadderBuildSpoolProfilePath( request, profilePath, sizeof( profilePath ) );
                        if ( remove( profilePath ) != 0 && errno != ENOENT ) {
                                Com_DPrintf( "Ladder: failed to remove profile metadata for spool file (%s)\n",
                                        strerror( errno ) );
                        }
                }
        }

        Z_Free( request );
}

static ladderRequest_t *SV_LadderAllocRequest( void ) {
        ladderRequest_t *request = Z_Malloc( sizeof( ladderRequest_t ) );
        if ( request ) {
                Com_Memset( request, 0, sizeof( *request ) );
        }
        return request;
}

static void SV_LadderLoadSpool( void ) {
        char **files;
        int count;
        int loaded = 0;

        if ( !sv_ladder.spoolReady ) {
                return;
        }

        SV_LadderRefreshQueueLimit();

        files = Sys_ListFiles( sv_ladder.spoolDirectory, ".json", NULL, &count, qfalse );
        if ( !files || count <= 0 ) {
                if ( files ) {
                        Sys_FreeFileList( files );
                }
                return;
        }

        qsort( files, count, sizeof( char * ), (int (*)( const void *, const void * ))strcmp );

        for ( int i = 0; i < count; ++i ) {
                char path[MAX_OSPATH];
                FILE *file;
                long size;
                ladderRequest_t *request;

                if ( !files[i] || !files[i][0] ) {
                        continue;
                }

                if ( sv_ladder.queueSize + ( sv_ladder.active ? 1 : 0 ) >= sv_ladder.maxQueue ) {
                        break;
                }

                if ( files[i][0] == '.' ) {
                        continue;
                }

                request = SV_LadderAllocRequest();
                if ( !request ) {
                        break;
                }

                Q_strncpyz( request->spoolName, files[i], sizeof( request->spoolName ) );
                request->isGhost = ( Q_stricmpn( files[i], "ghost-", 6 ) == 0 ) ? qtrue : qfalse;
                Com_sprintf( path, sizeof( path ), "%s%c%s", sv_ladder.spoolDirectory, PATH_SEP, files[i] );
                Q_strncpyz( request->spoolPath, path, sizeof( request->spoolPath ) );

                file = Sys_FOpen( path, "rb" );
                if ( !file ) {
                        Com_Printf( "Ladder: unable to open spool file '%s' (%s)\n", path, strerror( errno ) );
                        SV_LadderFreeRequest( request, qfalse );
                        continue;
                }

                if ( fseek( file, 0, SEEK_END ) != 0 ) {
                        fclose( file );
                        SV_LadderFreeRequest( request, qfalse );
                        continue;
                }

                size = ftell( file );
                if ( size <= 0 || size > LADDER_SPOOL_MAX_SIZE ) {
                        fclose( file );
                        Com_Printf( "Ladder: skipping spool file '%s' (invalid size)\n", path );
                        SV_LadderFreeRequest( request, qfalse );
                        continue;
                }

                if ( fseek( file, 0, SEEK_SET ) != 0 ) {
                        fclose( file );
                        SV_LadderFreeRequest( request, qfalse );
                        continue;
                }

                request->json = Z_Malloc( size + 1 );
                if ( !request->json ) {
                        fclose( file );
                        SV_LadderFreeRequest( request, qfalse );
                        break;
                }

                request->jsonLength = fread( request->json, 1, size, file );
                fclose( file );

                if ( request->jsonLength != (size_t)size ) {
                        SV_LadderFreeRequest( request, qfalse );
                        continue;
                }
                request->json[request->jsonLength] = '\0';

                SV_LadderExtractMatchIdFromJson( request );
                SV_LadderExtractServerNameFromJson( request );
                SV_LadderReadSpoolProfile( request );

                SV_LadderQueuePush( request );
                loaded++;
        }

        Sys_FreeFileList( files );

        sv_ladder.nextFileId += loaded;

        if ( loaded > 0 ) {
                Com_Printf( "Ladder: queued %d stored match%s from spool\n",
                        loaded, loaded == 1 ? "" : "es" );
        }
}

#ifdef USE_CURL
static int SV_LadderComputeBackoff( int attempt ) {
        int delay = LADDER_BACKOFF_BASE_MS;
        int i;

        if ( attempt <= 1 ) {
                return delay;
        }

        for ( i = 1; i < attempt; ++i ) {
                if ( delay >= LADDER_BACKOFF_MAX_MS / 2 ) {
                        delay = LADDER_BACKOFF_MAX_MS;
                        break;
                }
                delay *= 2;
        }

        if ( delay > LADDER_BACKOFF_MAX_MS ) {
                delay = LADDER_BACKOFF_MAX_MS;
        }
        return delay;
}

#endif

#ifdef USE_CURL
#ifdef USE_CURL_DLOPEN
#ifdef WIN32
#define LADDER_DEFAULT_CURL_LIB "libcurl-4.dll"
#define LADDER_ALTERNATE_CURL_LIB "libcurl-3.dll"
#elif defined(__APPLE__)
#define LADDER_DEFAULT_CURL_LIB "libcurl.dylib"
#else
#define LADDER_DEFAULT_CURL_LIB "libcurl.so.4"
#define LADDER_ALTERNATE_CURL_LIB "libcurl.so.3"
#endif

static void *SV_LadderGPA( const char *symbol ) {
        void *func = Sys_LoadFunction( sv_curlLib, symbol );
        if ( !func ) {
                Com_Printf( "Ladder: missing curl symbol %s\n", symbol );
                return NULL;
        }
        return func;
}

static qboolean SV_LadderLoadCurlLibrary( void ) {
        if ( sv_ladder.curlLoaded ) {
                return qtrue;
        }

        if ( !sv_curlLib ) {
                sv_curlLib = Sys_LoadDll( LADDER_DEFAULT_CURL_LIB, qtrue );
#ifdef LADDER_ALTERNATE_CURL_LIB
                if ( !sv_curlLib ) {
                        sv_curlLib = Sys_LoadDll( LADDER_ALTERNATE_CURL_LIB, qtrue );
                }
#endif
                if ( !sv_curlLib ) {
                        if ( !sv_ladder.warnedNoCurl ) {
                                Com_Printf( "Ladder: unable to load %s\n", LADDER_DEFAULT_CURL_LIB );
                                sv_ladder.warnedNoCurl = qtrue;
                        }
                        return qfalse;
                }
        }

        sv_curl_easy_init = SV_LadderGPA( "curl_easy_init" );
        sv_curl_easy_setopt = SV_LadderGPA( "curl_easy_setopt" );
        sv_curl_easy_getinfo = SV_LadderGPA( "curl_easy_getinfo" );
        sv_curl_easy_cleanup = SV_LadderGPA( "curl_easy_cleanup" );
        sv_curl_easy_strerror = SV_LadderGPA( "curl_easy_strerror" );
        sv_curl_multi_init = SV_LadderGPA( "curl_multi_init" );
        sv_curl_multi_add_handle = SV_LadderGPA( "curl_multi_add_handle" );
        sv_curl_multi_remove_handle = SV_LadderGPA( "curl_multi_remove_handle" );
        sv_curl_multi_perform = SV_LadderGPA( "curl_multi_perform" );
        sv_curl_multi_cleanup = SV_LadderGPA( "curl_multi_cleanup" );
        sv_curl_multi_info_read = SV_LadderGPA( "curl_multi_info_read" );
        sv_curl_multi_strerror = SV_LadderGPA( "curl_multi_strerror" );
        sv_curl_slist_append = SV_LadderGPA( "curl_slist_append" );
        sv_curl_slist_free_all = SV_LadderGPA( "curl_slist_free_all" );

        if ( !sv_curl_easy_init || !sv_curl_easy_setopt || !sv_curl_easy_getinfo ||
             !sv_curl_easy_cleanup || !sv_curl_easy_strerror ||
             !sv_curl_multi_init ||
             !sv_curl_multi_add_handle || !sv_curl_multi_remove_handle ||
             !sv_curl_multi_perform || !sv_curl_multi_cleanup || !sv_curl_multi_info_read ||
             !sv_curl_multi_strerror || !sv_curl_slist_append || !sv_curl_slist_free_all ) {
                Com_Printf( "Ladder: failed to resolve required curl symbols\n" );
                sv_ladder.warnedNoCurl = qtrue;
                return qfalse;
        }

        sv_ladder.curlLoaded = qtrue;
        sv_ladder.warnedNoCurl = qfalse;
        return qtrue;
}
#else
static qboolean SV_LadderLoadCurlLibrary( void ) {
        sv_ladder.curlLoaded = qtrue;
        return qtrue;
}
#endif

static qboolean SV_LadderEnsureCurl( void ) {
        if ( !SV_LadderLoadCurlLibrary() ) {
                return qfalse;
        }

        if ( !sv_ladder.multi ) {
                sv_ladder.multi = sv_curl_multi_init();
                if ( !sv_ladder.multi ) {
                        Com_Printf( "Ladder: failed to initialize curl multi interface\n" );
                        return qfalse;
                }
        }

        return qtrue;
}

static void SV_LadderFetchShutdown( void );

static void SV_LadderShutdownCurl( void ) {
        SV_LadderFetchShutdown();
        if ( sv_ladder.multi ) {
                sv_curl_multi_cleanup( sv_ladder.multi );
                sv_ladder.multi = NULL;
        }

#ifdef USE_CURL_DLOPEN
        if ( sv_curlLib ) {
                Sys_UnloadLibrary( sv_curlLib );
                sv_curlLib = NULL;
        }
        sv_curl_easy_init = NULL;
        sv_curl_easy_setopt = NULL;
        sv_curl_easy_getinfo = NULL;
        sv_curl_easy_cleanup = NULL;
        sv_curl_easy_strerror = NULL;
        sv_curl_multi_init = NULL;
        sv_curl_multi_add_handle = NULL;
        sv_curl_multi_remove_handle = NULL;
        sv_curl_multi_perform = NULL;
        sv_curl_multi_cleanup = NULL;
        sv_curl_multi_info_read = NULL;
        sv_curl_multi_strerror = NULL;
        sv_curl_slist_append = NULL;
        sv_curl_slist_free_all = NULL;
#endif

        sv_ladder.curlLoaded = qfalse;
}

/* Ladder requests and their redirects use http/https only (no file://,
 * ftp://, ... via a redirect). The *_STR options exist since libcurl
 * 7.85; an older system libcurl (dlopen) gets the bit masks. */
#if defined( __GNUC__ )
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"     /* the bit mask fallback */
#endif
static void SV_LadderRestrictProtocols( CURL *easy ) {
        if ( sv_curl_easy_setopt( easy, CURLOPT_PROTOCOLS_STR, "http,https" ) != CURLE_OK ) {
                sv_curl_easy_setopt( easy, CURLOPT_PROTOCOLS, (long)( CURLPROTO_HTTP | CURLPROTO_HTTPS ) );
        }
        if ( sv_curl_easy_setopt( easy, CURLOPT_REDIR_PROTOCOLS_STR, "http,https" ) != CURLE_OK ) {
                sv_curl_easy_setopt( easy, CURLOPT_REDIR_PROTOCOLS, (long)( CURLPROTO_HTTP | CURLPROTO_HTTPS ) );
        }
}
#if defined( __GNUC__ )
#pragma GCC diagnostic pop
#endif

static size_t SV_LadderCurlWriteCallback( void *buffer, size_t size, size_t nmemb, void *userdata ) {
        ladderRequest_t *request = (ladderRequest_t *)userdata;
        size_t bytes = size * nmemb;
        size_t remaining;
        size_t toCopy;

        if ( !request ) {
                return bytes;
        }

        if ( request->responseLength >= sizeof( request->response ) - 1 ) {
                return bytes;
        }

        remaining = sizeof( request->response ) - 1 - request->responseLength;
        toCopy = bytes;
        if ( toCopy > remaining ) {
                toCopy = remaining;
        }

        if ( toCopy > 0 ) {
                Com_Memcpy( request->response + request->responseLength, buffer, toCopy );
                request->responseLength += toCopy;
                request->response[request->responseLength] = '\0';
        }

        return bytes;
}

static qboolean SV_LadderStartRequest( ladderRequest_t *request ) {
        CURL *easy;
        CURLcode code;
        struct curl_slist *headers = NULL;
        char authHeader[256];
        char url[MAX_STRING_CHARS];
        const char *apiKey;

        SV_LadderBuildRequestUrl( request, url, sizeof( url ) );
        if ( !url[0] ) {
                return qfalse;
        }

        if ( !SV_LadderResolveRequestApiKey( request ) ) {
                return qfalse;
        }
        apiKey = request->apiKey;

        if ( !SV_LadderEnsureCurl() ) {
                return qfalse;
        }

        easy = sv_curl_easy_init();
        if ( !easy ) {
                return qfalse;
        }

        request->easy = easy;
        request->errorBuffer[0] = '\0';
        request->response[0] = '\0';
        request->responseLength = 0;

        code = sv_curl_easy_setopt( easy, CURLOPT_URL, url );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_POST, 1L );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_POSTFIELDS, request->json );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_POSTFIELDSIZE, (long)request->jsonLength );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_ERRORBUFFER, request->errorBuffer );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_WRITEFUNCTION, SV_LadderCurlWriteCallback );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_WRITEDATA, request );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_FOLLOWLOCATION, 1L );
        if ( code != CURLE_OK ) {
                return qfalse;
        }
        SV_LadderRestrictProtocols( easy );

        code = sv_curl_easy_setopt( easy, CURLOPT_MAXREDIRS, 5L );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_CONNECTTIMEOUT, 10L );
        if ( code != CURLE_OK ) {
                        return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_TIMEOUT, 30L );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_NOSIGNAL, 1L );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        code = sv_curl_easy_setopt( easy, CURLOPT_USERAGENT, Q3_VERSION );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        headers = sv_curl_slist_append( headers, "Content-Type: application/json" );
        headers = sv_curl_slist_append( headers, "Accept: application/json" );

        if ( apiKey && apiKey[0] ) {
                Com_sprintf( authHeader, sizeof( authHeader ), "Authorization: Bearer %s", apiKey );
                headers = sv_curl_slist_append( headers, authHeader );
        }

        if ( headers ) {
                code = sv_curl_easy_setopt( easy, CURLOPT_HTTPHEADER, headers );
                if ( code != CURLE_OK ) {
                        sv_curl_slist_free_all( headers );
                        return qfalse;
                }
        }

        request->headers = headers;

        code = sv_curl_easy_setopt( easy, CURLOPT_PRIVATE, request );
        if ( code != CURLE_OK ) {
                return qfalse;
        }

        if ( sv_curl_multi_add_handle( sv_ladder.multi, easy ) != CURLM_OK ) {
                return qfalse;
        }

        return qtrue;
}

static void SV_LadderLogSubmitSnapshot( const ladderMatchPayload_t *payload ) {
        int i;

        if ( !payload ) {
                return;
        }

        for ( i = 0; i < payload->playerCount; ++i ) {
                const ladderPlayerPayload_t *player = &payload->players[i];
                int snapshotRevision = 0;
                int snapshotEpoch = 0;

                if ( !player->profileAttached ) {
                        continue;
                }

                if ( player->profile.valid ) {
                        snapshotRevision = player->profile.snapshotRevision;
                        snapshotEpoch = player->profile.snapshotEpoch;
                }

                Com_Printf(
                        "[ladder-pipeline] sv-submit matchId=%s mode=%s playerId(local)=%s snapshotRevision=%d snapshotEpoch=%d\n",
                        payload->matchId[0] ? payload->matchId : "<unknown>",
                        payload->mode[0] ? payload->mode : "<unknown>",
                        player->playerId[0] ? player->playerId : "<unknown>",
                        snapshotRevision,
                        snapshotEpoch
                );
        }
}

static void SV_LadderHandleFailure( ladderRequest_t *request, const char *reason, long responseCode, qboolean retry ) {
        if ( retry ) {
                int delay = SV_LadderComputeBackoff( ++request->attempt );
                request->nextAttemptTime = Sys_Milliseconds() + delay;
                Com_Printf( "Ladder: upload failed for %s %s (%s, HTTP %ld), retrying in %.1f s\n",
                        SV_LadderRequestKind( request ),
                        request->matchId[0] ? request->matchId : "<unknown>",
                        reason ? reason : "error", responseCode, delay / 1000.0f );
                SV_LadderQueuePush( request );
        } else {
                Com_Printf( "Ladder: upload dropped for %s %s (%s, HTTP %ld)\n",
                        SV_LadderRequestKind( request ),
                        request->matchId[0] ? request->matchId : "<unknown>",
                        reason ? reason : "error", responseCode );
                SV_LadderFreeRequest( request, qfalse );
        }
}

static void SV_LadderCompleteRequest( ladderRequest_t *request, CURLcode result, long responseCode ) {
        const char *errorMsg = NULL;
        qboolean retry = qfalse;

        if ( result == CURLE_OK && responseCode >= 200 && responseCode < 300 ) {
                Com_Printf( "Ladder: uploaded %s %s (HTTP %ld)\n",
                        SV_LadderRequestKind( request ),
                        request->matchId[0] ? request->matchId : "<unknown>", responseCode );
                SV_LadderFreeRequest( request, qfalse );
                return;
        }

        if ( result != CURLE_OK ) {
                errorMsg = request->errorBuffer[0] ? request->errorBuffer : sv_curl_easy_strerror( result );
                retry = qtrue;
        } else if ( responseCode >= 500 || responseCode == 0 ) {
                errorMsg = request->response[0] ? request->response : "server error";
                retry = qtrue;
        } else {
                errorMsg = request->response[0] ? request->response : "client error";
                retry = qfalse;
        }

        SV_LadderHandleFailure( request, errorMsg, responseCode, retry );
}

#endif

#ifdef USE_CURL
static void SV_LadderActivateNext( void ) {
        int pending;

        if ( sv_ladder.active ) {
                return;
        }

        if ( !sv_ladder.multi ) {
                if ( !SV_LadderEnsureCurl() ) {
                        return;
                }
        }

        pending = sv_ladder.queueSize;
        while ( pending-- > 0 ) {
                ladderRequest_t *request = SV_LadderQueuePop();
                if ( !request ) {
                        break;
                }

                if ( request->nextAttemptTime > Sys_Milliseconds() ) {
                        SV_LadderQueuePush( request );
                        continue;
                }

                if ( SV_LadderStartRequest( request ) ) {
                        sv_ladder.active = request;
                        return;
                }

                request->nextAttemptTime = Sys_Milliseconds() + SV_LadderComputeBackoff( ++request->attempt );
                SV_LadderQueuePush( request );
        }
}

/* Forward declarations – defined after SV_LadderPollActive */
#ifdef USE_CURL
static void SV_LadderAbortRegister( void );
static void SV_LadderFinishRegister( CURLcode result, long responseCode );
#endif

static void SV_LadderPollActive( void ) {
        CURLMsg *msg;
        int messages;

        if ( !sv_ladder.multi ) {
                return;
        }

        {
                int running = 0;
                CURLMcode mcode = sv_curl_multi_perform( sv_ladder.multi, &running );
                if ( mcode != CURLM_OK && !sv_ladder.warnedNoCurl ) {
                        Com_Printf( "Ladder: curl_multi_perform failed: %s\n",
                                    sv_curl_multi_strerror( mcode ) );
                        sv_ladder.warnedNoCurl = qtrue;
                }
                if ( sv_ladder.reg.active ) {
                        Com_DPrintf( "Ladder[reg]: multi_perform running=%d mcode=%d\n",
                                     running, (int)mcode );
                }
        }

        while ( ( msg = sv_curl_multi_info_read( sv_ladder.multi, &messages ) ) != NULL ) {
                if ( msg->msg == CURLMSG_DONE ) {
                        void *priv        = NULL;
                        long  responseCode = 0;
                        CURL *easy        = msg->easy_handle;

                        sv_curl_easy_getinfo( easy, CURLINFO_PRIVATE,       (char **)&priv );
                        sv_curl_easy_getinfo( easy, CURLINFO_RESPONSE_CODE, &responseCode );

                        sv_curl_multi_remove_handle( sv_ladder.multi, easy );

                        if ( priv == (void *)&sv_ladder.reg ) {
                                /* ── Registration response ─────────────── */
                                svLadderRegState_t *reg = &sv_ladder.reg;
                                CURLcode result = msg->data.result;

                                Com_Printf( "Ladder[reg]: transfer done – curl=%d http=%ld\n",
                                            (int)result, responseCode );

                                sv_curl_easy_cleanup( easy );
                                reg->easy = NULL;
                                if ( reg->headers ) {
                                        sv_curl_slist_free_all( reg->headers );
                                        reg->headers = NULL;
                                }
                                reg->active = qfalse;
                                SV_LadderFinishRegister( result, responseCode );
                        } else {
                                /* ── Match-upload response ──────────────── */
                                ladderRequest_t *request = (ladderRequest_t *)priv;

                                sv_curl_easy_cleanup( easy );

                                if ( request ) {
                                        if ( sv_ladder.active == request ) {
                                                sv_ladder.active = NULL;
                                        }
                                        request->easy = NULL;
                                        if ( request->headers ) {
                                                sv_curl_slist_free_all( request->headers );
                                                request->headers = NULL;
                                        }
                                        SV_LadderCompleteRequest( request, msg->data.result,
                                                                   responseCode );
                                }
                        }
                }
        }
}
#endif

static void SV_LadderClearQueue( qboolean keepSpool ) {
        ladderRequest_t *request;

        while ( ( request = SV_LadderQueuePop() ) != NULL ) {
                SV_LadderFreeRequest( request, keepSpool );
        }
}

static void SV_LadderResetState( void ) {
        sv_ladder.queueSize = 0;
        sv_ladder.head = NULL;
        sv_ladder.tail = NULL;
        sv_ladder.active = NULL;
        sv_ladder.warnedNoCurl = qfalse;
        sv_ladder.warnedNoUrl = qfalse;
        sv_ladder.warnedInvalidUrl = qfalse;
        sv_ladder.nextFileId = 1;
        SV_LadderRefreshQueueLimit();
}

/* ── URL helper: derive register.php URL from sv_ladderUrl ───────────────── */

static void SV_LadderBuildRegisterUrl( char *out, size_t outSize, const char *endpoint ) {
        const char *matchUrl;
        const char *tail;
        size_t      baseLen;

        out[0] = '\0';

        matchUrl = ( sv_ladderUrl && sv_ladderUrl->string[0] )
                   ? sv_ladderUrl->string
                   : "https://ladder.q3rally.com/index.php/matches";

        /* Strip /index.php/matches (or just /matches) off the end, then
         * append the registration endpoint.
         * Accepted suffixes (case-sensitive):
         *   /index.php/matches
         *   /matches             */
        tail = strstr( matchUrl, "/index.php/matches" );
        if ( tail ) {
                baseLen = (size_t)( tail - matchUrl );
        } else {
                tail = strstr( matchUrl, "/matches" );
                if ( tail ) {
                        baseLen = (size_t)( tail - matchUrl );
                } else {
                        /* Fallback: use the URL as-is up to the last '/' */
                        const char *lastSlash = strrchr( matchUrl, '/' );
                        baseLen = lastSlash ? (size_t)( lastSlash - matchUrl ) : strlen( matchUrl );
                }
        }

        if ( baseLen + strlen( endpoint ) + 1 > outSize ) {
                return;
        }

        Com_Memcpy( out, matchUrl, baseLen );
        out[baseLen] = '\0';
        Q_strcat( out, outSize, endpoint );
}

#ifdef USE_CURL
static qboolean SV_LadderValidRegistrationId( const char *id ) {
        int i;

        if ( strlen( id ) != 36 || id[14] != '4' || !strchr( "89abAB", id[19] ) ) {
                return qfalse;
        }
        for ( i = 0; i < 36; ++i ) {
                if ( i == 8 || i == 13 || i == 18 || i == 23 ) {
                        if ( id[i] != '-' ) {
                                return qfalse;
                        }
                } else if ( !strchr( "0123456789abcdefABCDEF", id[i] ) ) {
                        return qfalse;
                }
        }
        return qtrue;
}

static qboolean SV_LadderRegistrationToken( const char *profileId, const char *url, char token[65] ) {
        static const char hex[] = "0123456789abcdef";
        char cvarName[80];
        char saved[LADDER_REGISTER_URL_MAX + 65];
        byte random[32];
        size_t i;

        Com_sprintf( cvarName, sizeof( cvarName ), "sv_ladderRegistration_%s_%08x",
                     profileId, SV_LadderProfileHash( url ) );
        Cvar_Get( cvarName, "", CVAR_ARCHIVE | CVAR_PROTECTED );
        Cvar_VariableStringBuffer( cvarName, saved, sizeof( saved ) );
        /* Verify the full endpoint as well as the hash in the cvar name. */
        if ( strspn( saved, hex ) == 64 && saved[64] == ' ' && strcmp( saved + 65, url ) == 0 ) {
                Q_strncpyz( token, saved, 65 );
                return qtrue;
        }
        if ( !Sys_RandomBytes( random, sizeof( random ) ) ) {
                return qfalse;
        }
        for ( i = 0; i < sizeof( random ); ++i ) {
                token[i * 2] = hex[random[i] >> 4];
                token[i * 2 + 1] = hex[random[i] & 15];
        }
        token[64] = '\0';
        Com_sprintf( saved, sizeof( saved ), "%s %s", token, url );
        Cvar_Set( cvarName, saved );
        Com_WriteConfiguration();
        return qtrue;
}

static qboolean SV_LadderSecureRegistrationUrl( const char *url ) {
        const char *port;

        if ( Q_stricmpn( url, "https://", 8 ) == 0 ) {
                return qtrue;
        }
        /* Permit local integration tests and local service installations. */
        if ( strncmp( url, "http://127.0.0.1", 16 ) != 0 ) {
                return qfalse;
        }
        port = url + 16;
        if ( *port == ':' ) {
                ++port;
                if ( *port < '0' || *port > '9' ) {
                        return qfalse;
                }
                port += strspn( port, "0123456789" );
        }
        return *port == '/' ? qtrue : qfalse;
}
#endif

/* ── Simple percent-encoding for form values ─────────────────────────────── */

static void SV_LadderUrlEncode( const char *src, char *dst, size_t dstSize ) {
        static const char hex[] = "0123456789ABCDEF";
        size_t j = 0;

        if ( !dst || !dstSize ) return;

        for ( ; *src && j + 4 < dstSize; ++src ) {
                unsigned char c = (unsigned char)*src;

                if ( ( c >= 'A' && c <= 'Z' ) ||
                     ( c >= 'a' && c <= 'z' ) ||
                     ( c >= '0' && c <= '9' ) ||
                     c == '-' || c == '_' || c == '.' || c == '~' ) {
                        dst[j++] = (char)c;
                } else if ( c == ' ' ) {
                        dst[j++] = '+';
                } else {
                        dst[j++] = '%';
                        dst[j++] = hex[c >> 4];
                        dst[j++] = hex[c & 0x0F];
                }
        }

        dst[j] = '\0';
}

/* ── cURL write callback for the register response ───────────────────────── */

#ifdef USE_CURL
static size_t SV_LadderRegWriteCallback( void *buffer, size_t size, size_t nmemb, void *userdata ) {
        svLadderRegState_t *reg   = (svLadderRegState_t *)userdata;
        size_t              bytes = size * nmemb;
        size_t              remaining;
        size_t              toCopy;

        if ( !reg ) return bytes;

        remaining = sizeof( reg->response ) - 1 - reg->responseLength;
        toCopy    = bytes < remaining ? bytes : remaining;

        if ( toCopy > 0 ) {
                Com_Memcpy( reg->response + reg->responseLength, buffer, toCopy );
                reg->responseLength += toCopy;
                reg->response[reg->responseLength] = '\0';
        }

        return bytes;
}
#endif /* USE_CURL */

/* ── Extract the value of a JSON string field (shallow, no full parser) ───── *
 * Sufficient for the compact {"status":"pending","key":"<hex>"} response.    */

static void SV_LadderExtractJsonString( const char *json,
                                        const char *key,
                                        char       *out,
                                        size_t      outSize ) {
        const char *p, *field, *end;
        size_t      i;
        size_t      keyLength;

        if ( !out || !outSize ) return;
        out[0] = '\0';
        if ( !json || !key ) return;
        keyLength = strlen( key );

        /* Match a property name, not the same text inside a string value.
           In {"status":"error","error":"..."}, strstr("error") finds
           the status value first and used to discard the actual message. */
        p = json;
        while ( *p ) {
                if ( *p++ != '"' ) continue;
                field = p;
                while ( *p && *p != '"' ) {
                        if ( *p == '\\' && p[1] ) ++p;
                        ++p;
                }
                if ( !*p ) return;
                end = p++;
                while ( *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' ) ++p;
                if ( *p == ':' && (size_t)(end - field) == keyLength &&
                     !strncmp( field, key, keyLength ) ) break;
        }
        if ( !*p ) return;
        ++p;
        while ( *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' ) ++p;
        if ( *p != '"' ) return;
        ++p; /* skip opening quote */

        for ( i = 0; *p && *p != '"' && i + 1 < outSize; ++p ) {
                if ( *p == '\\' && *(p+1) ) { ++p; }  /* skip simple escapes */
                out[i++] = *p;
        }
        out[i] = '\0';
}

/* ── SV_LadderRegister_f ─────────────────────────────────────────────────── *
 *
 * Console command:  ladder_register "<ownerName>" "<ownerEmail>" "<serverName>" "agree"
 *
 * Sends a synchronous (blocking) HTTP POST to register.php using an
 * independent curl easy handle so it doesn't touch the upload queue.
 * On success  → fires  "ladder_register_result ok"  into the cmd buffer.
 * On failure  → fires  "ladder_register_result err <message>".
 *
 * The UI module picks both up via UI_ConsoleCommand.
 * ──────────────────────────────────────────────────────────────────────────── */

/* ── SV_LadderAbortRegister ──────────────────────────────────────────────── *
 * Tears down an in-flight registration handle.  Safe to call at any time.   */
#ifdef USE_CURL
static void SV_LadderAbortRegister( void ) {
        svLadderRegState_t *reg = &sv_ladder.reg;

        if ( !reg->active ) return;

        if ( reg->easy ) {
                if ( sv_ladder.multi ) {
                        sv_curl_multi_remove_handle( sv_ladder.multi, reg->easy );
                }
                sv_curl_easy_cleanup( reg->easy );
                reg->easy = NULL;
        }

        if ( reg->headers ) {
                sv_curl_slist_free_all( reg->headers );
                reg->headers = NULL;
        }

        reg->active         = qfalse;
        reg->responseLength = 0;
        reg->response[0]    = '\0';
        reg->errorBuffer[0] = '\0';
}
#endif /* USE_CURL */

/* ── SV_LadderFinishRegister ─────────────────────────────────────────────── *
 * Called from SV_LadderPollActive once the transfer is done.
 * Parses the JSON, fires the Cbuf command.                                  */
#ifdef USE_CURL
static void SV_LadderFinishRegister( CURLcode result, long responseCode ) {
        svLadderRegState_t *reg = &sv_ladder.reg;
        char                cbufCmd[256];
        char                apiKey[LADDER_REGISTER_KEY_MAX];
        char                errMsg[128];
        qboolean            playerRegistration = reg->profileId[0] != '\0';

        /* ── cURL transport error ────────────────────────────────────── */
        if ( result != CURLE_OK ) {
                const char *curlErr = reg->errorBuffer[0]
                                      ? reg->errorBuffer
                                      : sv_curl_easy_strerror( result );
                Com_Printf( "Ladder: registration request failed: %s\n", curlErr );
                Com_sprintf( cbufCmd, sizeof( cbufCmd ),
                             "ladder_register_result err \"%s\"\n", curlErr );
                Cbuf_AddText( cbufCmd );
                return;
        }

        /* ── HTTP error ──────────────────────────────────────────────── */
        if ( responseCode < 200 || responseCode >= 300 ) {
                Com_Printf( "Ladder: registration HTTP %ld\n", responseCode );
                if ( playerRegistration && responseCode == 429 ) {
                        Q_strncpyz( errMsg, "Too many registrations. Please try again later.", sizeof( errMsg ) );
                } else if ( playerRegistration && responseCode == 404 ) {
                        Q_strncpyz( errMsg, "The Ladder service does not support player activation yet.", sizeof( errMsg ) );
                } else if ( playerRegistration && responseCode == 409 ) {
                        Q_strncpyz( errMsg, "Player registration is inactive. Contact a Ladder admin.", sizeof( errMsg ) );
                } else {
                        Com_sprintf( errMsg, sizeof( errMsg ), "HTTP %ld", responseCode );
                }
                Com_sprintf( cbufCmd, sizeof( cbufCmd ),
                             "ladder_register_result err \"%s\"\n", errMsg );
                Cbuf_AddText( cbufCmd );
                return;
        }

        /* ── Parse JSON ──────────────────────────────────────────────── *
         * Expected:  {"status":"pending","key":"<64 hex>"}
         * On error:  {"status":"error","error":"<message>"}             */
        {
                char statusField[16];
                char errorField[128];

                apiKey[0] = '\0';
                SV_LadderExtractJsonString( reg->response, "status",
                                            statusField, sizeof( statusField ) );

                if ( Q_stricmp( statusField, "active" ) != 0 &&
                     ( playerRegistration || Q_stricmp( statusField, "pending" ) != 0 ) ) {
                        if ( playerRegistration ) {
                                Cbuf_AddText( "ladder_register_result err \"Player activation was not confirmed.\"\n" );
                                return;
                        }
                        SV_LadderExtractJsonString( reg->response, "error",
                                                    errorField, sizeof( errorField ) );
                        if ( !errorField[0] ) {
                                Q_strncpyz( errorField, "Unexpected server response.",
                                            sizeof( errorField ) );
                        }
                        Com_Printf( "Ladder: registration failed: %s\n", errorField );
                        Com_sprintf( cbufCmd, sizeof( cbufCmd ),
                                     "ladder_register_result err \"%s\"\n", errorField );
                        Cbuf_AddText( cbufCmd );
                        return;
                }

                SV_LadderExtractJsonString( reg->response, "key",
                                            apiKey, sizeof( apiKey ) );
        }

        if ( !apiKey[0] ) {
                Com_Printf( "Ladder: registration response missing key field.\n" );
                Cbuf_AddText( "ladder_register_result err \"No API key in response.\"\n" );
                return;
        }

        if ( playerRegistration ) {
                char profileId[37];
                char profileName[PROFILE_MAX_NAME];
                char serverName[sizeof( reg->serverName )];

                if ( strlen( apiKey ) != 64 || strspn( apiKey, "0123456789abcdef" ) != 64 ) {
                        Cbuf_AddText( "ladder_register_result err \"Invalid API key in response.\"\n" );
                        return;
                }
                Cvar_VariableStringBuffer( "cl_uuid", profileId, sizeof( profileId ) );
                Cvar_VariableStringBuffer( "profile_active", profileName, sizeof( profileName ) );
                if ( Q_stricmp( profileId, reg->profileId ) || Q_stricmp( profileName, reg->profileName ) ) {
                        Cbuf_AddText( "ladder_register_result err \"The active profile changed. Please retry.\"\n" );
                        return;
                }
                SV_LadderExtractJsonString( reg->response, "serverName", serverName, sizeof( serverName ) );
                if ( !serverName[0] || strlen( serverName ) > 64 ) {
                        Cbuf_AddText( "ladder_register_result err \"Invalid server name in response.\"\n" );
                        return;
                }
                Q_strncpyz( reg->serverName, serverName, sizeof( reg->serverName ) );
        } else {
                /* Keep the legacy endpoint compatible with older server setups. */
                size_t i;
                for ( i = 0; apiKey[i]; ++i ) {
                        char c = apiKey[i];
                        if ( !( ( c >= '0' && c <= '9' ) ||
                                ( c >= 'a' && c <= 'f' ) ||
                                ( c >= 'A' && c <= 'F' ) ) ) {
                                apiKey[i] = '\0';
                                break;
                        }
                }
        }

        /* Set the ladder cvars from engine code – the UI VM does not have
         * write permission for protected server cvars.                      */
        if ( reg->profileName[0] ) {
                SV_LadderStoreProfileCredentials( reg->profileName, apiKey,
                                                  reg->serverName );
        }
        if ( sv_ladderApiKey ) {
                Cvar_Set( "sv_ladderApiKey", apiKey );
        }
        if ( sv_ladderEnabled ) {
                Cvar_Set( "sv_ladderEnabled", "1" );
        }
        /* Set sv_ladderUrl to the default match endpoint only when not yet
         * configured – preserves a custom URL set by the operator.          */
        if ( !sv_ladderUrl || !sv_ladderUrl->string[0] ) {
                Cvar_Set( "sv_ladderUrl",
                          "https://ladder.q3rally.com/index.php/matches" );
        }
        /* sv_hostname also needs engine-side write (CVAR_SERVERINFO).       */
        if ( sv_ladder.reg.serverName[0] ) {
                Cvar_Set( "sv_hostname", sv_ladder.reg.serverName );
        }

        if ( reg->profileName[0] ) {
                char activeProfile[PROFILE_MAX_NAME];
                Cvar_VariableStringBuffer( "profile_active", activeProfile,
                                           sizeof( activeProfile ) );
                if ( Q_stricmp( activeProfile, reg->profileName ) == 0 ) {
                        Cvar_Set( "sv_ladderProfileReady", "1" );
                } else {
                        SV_LadderApplyProfileCredentials( activeProfile );
                }
        } else {
                Cvar_Set( "sv_ladderProfileReady", "0" );
        }

        /* Persist all cvar changes to q3config.cfg.  This runs in engine
         * code before the UI VM receives ladder_register_result, so there
         * is no risk of a VM reload tearing the wizard stack.               */
        Cbuf_AddText( "writeconfig\n" );

        Com_sprintf( cbufCmd, sizeof( cbufCmd ),
                     "ladder_register_result ok\n" );
        Cbuf_AddText( cbufCmd );
}
#endif /* USE_CURL */

/* ── SV_LadderRegisterAbort_f ────────────────────────────────────────────── *
 * Console command: ladder_register_abort
 * Cancels an in-flight registration request.                                */
void SV_LadderRegisterAbort_f( void ) {
#ifdef USE_CURL
        if ( sv_ladder.reg.active ) {
                Com_Printf( "Ladder: registration aborted by user.\n" );
                SV_LadderAbortRegister();
        }
#endif
}

/* ── SV_LadderRegister_f ─────────────────────────────────────────────────── *
 * Console command:  ladder_register "<ownerName>" "<ownerEmail>" "<serverName>" "agree"
 *
 * Sets up an async HTTP POST to register.php via the existing multi handle.
 * Returns immediately – SV_LadderPollActive (called each frame) drives it
 * to completion and fires "ladder_register_result ok/err ..." into Cbuf.    */
void SV_LadderRegister_f( void ) {
#ifndef USE_CURL
        Com_Printf( "Ladder: built without libcurl support, cannot register.\n" );
        Cbuf_AddText( "ladder_register_result err \"No libcurl support.\"\n" );
        return;
#else
        svLadderRegState_t *reg = &sv_ladder.reg;
        char                ownerName[64];
        char                ownerEmail[128];
        char                serverName[68];
        char                agree[16];
        char                encName[192];
        char                encEmail[384];
        char                encServer[204];
        char                registrationToken[65];
        qboolean            playerRegistration = Q_stricmp( Cmd_Argv( 0 ), "ladder_register_player" ) == 0;
        CURL               *easy;
        struct curl_slist  *headers = NULL;

        /* ── Guard: only one registration at a time ──────────────────── */
        if ( reg->active ) {
                Com_Printf( "Ladder: registration already in progress.\n" );
                return;
        }

        /* ── Argument validation ─────────────────────────────────────── */
        if ( Cmd_Argc() < ( playerRegistration ? 4 : 5 ) ) {
                Com_Printf( "Usage: ladder_register_player <ownerName> <serverName> agree\n"
                            "       ladder_register <ownerName> <ownerEmail> <serverName> agree\n" );
                Cbuf_AddText( "ladder_register_result err \"Missing arguments.\"\n" );
                return;
        }

        Q_strncpyz( ownerName,  Cmd_Argv( 1 ), sizeof( ownerName  ) );
        Q_strncpyz( ownerEmail, playerRegistration ? "" : Cmd_Argv( 2 ), sizeof( ownerEmail ) );
        Q_strncpyz( serverName, Cmd_Argv( playerRegistration ? 2 : 3 ), sizeof( serverName ) );
        Q_strncpyz( agree, Cmd_Argv( playerRegistration ? 3 : 4 ), sizeof( agree ) );

        if ( !ownerName[0] || ( !playerRegistration && !ownerEmail[0] ) || !serverName[0] ) {
                Cbuf_AddText( "ladder_register_result err \"Empty field.\"\n" );
                return;
        }

        if ( Q_stricmp( agree, "agree" ) != 0 ) {
                Cbuf_AddText( "ladder_register_result err \"Agreement not confirmed.\"\n" );
                return;
        }

        /* ── Build URL and POST body ─────────────────────────────────── */
        SV_LadderBuildRegisterUrl( reg->url, sizeof( reg->url ),
                                   playerRegistration ? "/register_player.php" : "/register.php" );
        if ( !reg->url[0] ) {
                Cbuf_AddText( "ladder_register_result err \"Internal URL error.\"\n" );
                return;
        }

        Q_strncpyz( reg->serverName, serverName, sizeof( reg->serverName ) );
        reg->profileName[0] = '\0';
        Cvar_VariableStringBuffer( "profile_active", reg->profileName,
                                   sizeof( reg->profileName ) );

        SV_LadderUrlEncode( ownerName,  encName,   sizeof( encName   ) );
        SV_LadderUrlEncode( serverName, encServer, sizeof( encServer ) );

        reg->profileId[0] = '\0';
        if ( playerRegistration ) {
                if ( !SV_LadderSecureRegistrationUrl( reg->url ) ) {
                        Cbuf_AddText( "ladder_register_result err \"Player registration requires HTTPS.\"\n" );
                        return;
                }
                Cvar_VariableStringBuffer( "cl_uuid", reg->profileId, sizeof( reg->profileId ) );
                if ( !reg->profileName[0] || !SV_LadderValidRegistrationId( reg->profileId ) ) {
                        Cbuf_AddText( "ladder_register_result err \"Select a player profile first.\"\n" );
                        return;
                }
                if ( !SV_LadderRegistrationToken( reg->profileId, reg->url, registrationToken ) ) {
                        Cbuf_AddText( "ladder_register_result err \"Could not initialize player registration.\"\n" );
                        return;
                }
                Com_sprintf( reg->body, sizeof( reg->body ),
                             "server_name=%s&owner_name=%s&player_id=%s&registration_token=%s&agree=1",
                             encServer, encName, reg->profileId, registrationToken );
        } else {
                SV_LadderUrlEncode( ownerEmail, encEmail, sizeof( encEmail ) );
                Com_sprintf( reg->body, sizeof( reg->body ),
                             "server_name=%s&owner_name=%s&owner_email=%s&agree=1",
                             encServer, encName, encEmail );
        }

        /* ── Initialise cURL ─────────────────────────────────────────── */
        if ( !SV_LadderEnsureCurl() ) {
                Cbuf_AddText( "ladder_register_result err \"libcurl unavailable.\"\n" );
                return;
        }

        easy = sv_curl_easy_init();
        if ( !easy ) {
                Cbuf_AddText( "ladder_register_result err \"curl_easy_init failed.\"\n" );
                return;
        }

        reg->easy           = easy;
        reg->responseLength = 0;
        reg->response[0]    = '\0';
        reg->errorBuffer[0] = '\0';

        sv_curl_easy_setopt( easy, CURLOPT_URL,            reg->url );
        sv_curl_easy_setopt( easy, CURLOPT_POST,           1L );
        sv_curl_easy_setopt( easy, CURLOPT_POSTFIELDS,     reg->body );
        sv_curl_easy_setopt( easy, CURLOPT_POSTFIELDSIZE,  (long)strlen( reg->body ) );
        sv_curl_easy_setopt( easy, CURLOPT_WRITEFUNCTION,  SV_LadderRegWriteCallback );
        sv_curl_easy_setopt( easy, CURLOPT_WRITEDATA,      reg );
        sv_curl_easy_setopt( easy, CURLOPT_FOLLOWLOCATION, playerRegistration ? 0L : 1L );
        sv_curl_easy_setopt( easy, CURLOPT_MAXREDIRS,      5L );
        SV_LadderRestrictProtocols( easy );
        sv_curl_easy_setopt( easy, CURLOPT_CONNECTTIMEOUT, 15L );
        sv_curl_easy_setopt( easy, CURLOPT_TIMEOUT,        30L );
        sv_curl_easy_setopt( easy, CURLOPT_NOSIGNAL,       1L );
        sv_curl_easy_setopt( easy, CURLOPT_USERAGENT,      Q3_VERSION );
        sv_curl_easy_setopt( easy, CURLOPT_ERRORBUFFER,    reg->errorBuffer );
        sv_curl_easy_setopt( easy, CURLOPT_PRIVATE,        reg );

        headers = sv_curl_slist_append( headers,
                  "Content-Type: application/x-www-form-urlencoded" );
        headers = sv_curl_slist_append( headers, "Accept: application/json" );
        if ( headers ) {
                sv_curl_easy_setopt( easy, CURLOPT_HTTPHEADER, headers );
        }
        reg->headers = headers;

        if ( sv_curl_multi_add_handle( sv_ladder.multi, easy ) != CURLM_OK ) {
                sv_curl_slist_free_all( headers );
                sv_curl_easy_cleanup( easy );
                reg->easy    = NULL;
                reg->headers = NULL;
                Cbuf_AddText( "ladder_register_result err \"curl_multi_add failed.\"\n" );
                return;
        }

        reg->active = qtrue;
        Com_Printf( "Ladder: registration request started (%s).\n", reg->url );
        Com_Printf( "Ladder: multi=%p easy=%p initialized=%d\n",
                    (void *)sv_ladder.multi, (void *)easy,
                    (int)sv_ladder.initialized );
#endif /* USE_CURL */
}


void SV_LadderInit( void ) {
        static qboolean commandsAdded = qfalse;
        static svLadderRegState_t savedReg;
#ifdef USE_CURL
        CURLM    *savedMulti;
        qboolean  savedCurlLoaded;
#endif

        if ( sv_ladder.initialized ) {
                SV_LadderShutdown();
        }

        /* A registration started from the menu (after a server shutdown)
         * runs before the ladder state is re-initialised; keep it and the
         * curl handles instead of wiping them with the rest of the state. */
        savedReg = sv_ladder.reg;
#ifdef USE_CURL
        savedMulti = sv_ladder.multi;
        savedCurlLoaded = sv_ladder.curlLoaded;
#endif
        Com_Memset( &sv_ladder, 0, sizeof( sv_ladder ) );
        sv_ladder.reg = savedReg;
#ifdef USE_CURL
        sv_ladder.multi = savedMulti;
        sv_ladder.curlLoaded = savedCurlLoaded;
#endif
        SV_LadderRefreshQueueLimit();
        sv_ladder.initialized = qtrue;
        Cvar_Get( "sv_ladderProfileReady", "0", 0 );

        /* The profile/registration commands are used by the menu at any
         * time, also after a server shutdown, so they stay registered for
         * the lifetime of the engine (SV_LadderShutdown keeps them). */
        if ( !commandsAdded ) {
                Cmd_AddCommand( "ladder_register",       SV_LadderRegister_f );
                Cmd_AddCommand( "ladder_register_player", SV_LadderRegister_f );
                Cmd_AddCommand( "ladder_register_abort", SV_LadderRegisterAbort_f );
                Cmd_AddCommand( "ladder_profile_activate", SV_LadderProfileActivate_f );
                Cmd_AddCommand( "ladder_profile_forget",   SV_LadderProfileForget_f );
                commandsAdded = qtrue;
        }

        if ( SV_LadderEnsureSpoolDirectory() ) {
                SV_LadderLoadSpool();
        }
}

void SV_LadderShutdown( void ) {
        if ( !sv_ladder.initialized ) {
                return;
        }

#ifdef USE_CURL
        SV_LadderAbortRegister();

        if ( sv_ladder.active ) {
                SV_LadderFreeRequest( sv_ladder.active, qtrue );
                sv_ladder.active = NULL;
        }
#endif
        SV_LadderClearQueue( qtrue );
#ifdef USE_CURL
        SV_LadderShutdownCurl();
#endif
        sv_ladder.initialized = qfalse;
        SV_LadderResetState();
}

#ifndef USE_CURL
/* The submit log lives in the curl part; builds without curl skip it. */
static void SV_LadderLogSubmitSnapshot( const ladderMatchPayload_t *payload ) {
        (void)payload;
}
#endif

void SV_LadderSubmit( const ladderMatchPayload_t *payload ) {
        ladderRequest_t *request;
        ladderMatchPayload_t validatedPayload;
        char activeProfile[PROFILE_MAX_NAME];
        char profileApiKey[LADDER_REGISTER_KEY_MAX];
        char registeredServerName[68];
        char *json;
        size_t length = 0;
        int total;

        if ( !sv_ladder.initialized ) {
                SV_LadderInit();
        }

        if ( !sv_ladder.initialized ) {
                return;
        }

        if ( !sv_ladderEnabled || !sv_ladderEnabled->integer ) {
                return;
        }

        if ( !payload || !payload->valid ) {
                return;
        }

        Com_Memcpy( &validatedPayload, payload, sizeof( validatedPayload ) );
        Cvar_VariableStringBuffer( "profile_active", activeProfile,
                                   sizeof( activeProfile ) );
        profileApiKey[0] = '\0';
        registeredServerName[0] = '\0';
        if ( activeProfile[0] ) {
                char previousServerName[68];

                if ( !SV_LadderLoadProfileCredentials( activeProfile,
                                                       profileApiKey, sizeof( profileApiKey ),
                                                       registeredServerName, sizeof( registeredServerName ) ) ) {
                        Com_Printf( "Ladder: no registered credentials for active profile; skipping match %s\n",
                                validatedPayload.matchId[0] ? validatedPayload.matchId : "<unknown>" );
                        return;
                }

                Q_strncpyz( previousServerName, validatedPayload.serverName,
                            sizeof( previousServerName ) );
                Q_strncpyz( validatedPayload.serverName, registeredServerName,
                            sizeof( validatedPayload.serverName ) );
                if ( Q_stricmp( validatedPayload.serverHost, previousServerName ) == 0 ) {
                        Q_strncpyz( validatedPayload.serverHost, registeredServerName,
                                    sizeof( validatedPayload.serverHost ) );
                }
        }

        if ( !G_LadderValidatePayload( &validatedPayload, qtrue ) ) {
                Com_Printf( "Ladder: blocking submit for match %s (errors=%d reason=%s)\n",
                        validatedPayload.matchId[0] ? validatedPayload.matchId : "<unknown>",
                        validatedPayload.validationErrors,
                        validatedPayload.validationReason[0] ? validatedPayload.validationReason : "validation_failed" );
                return;
        }

        SV_LadderLogSubmitSnapshot( &validatedPayload );

        if ( sv_ladderUrl && sv_ladderUrl->string[0] ) {
                sv_ladder.warnedNoUrl = qfalse;
        } else {
                if ( !sv_ladder.warnedNoUrl ) {
                        Com_Printf( "Ladder: sv_ladderUrl is not set, dropping payload\n" );
                        sv_ladder.warnedNoUrl = qtrue;
                }
                return;
        }

        if ( SV_LadderLooksLikeMatchEndpoint( sv_ladderUrl->string ) ) {
                sv_ladder.warnedInvalidUrl = qfalse;
        } else if ( !sv_ladder.warnedInvalidUrl ) {
                Com_Printf( "Ladder: sv_ladderUrl \"%s\" does not look like a match endpoint (expected .../matches)\n",
                        sv_ladderUrl->string );
                sv_ladder.warnedInvalidUrl = qtrue;
        }

        SV_LadderRefreshQueueLimit();

        total = sv_ladder.queueSize + ( sv_ladder.active ? 1 : 0 );
        if ( total >= sv_ladder.maxQueue ) {
                Com_Printf( "Ladder: queue full, dropping match %s\n",
                        validatedPayload.matchId[0] ? validatedPayload.matchId : "<unknown>" );
                return;
        }

        json = SV_LadderSerializeMatch( &validatedPayload, &length );
        if ( !json || !length ) {
                        Com_Printf( "Ladder: failed to serialize match payload\n" );
                if ( json ) {
                        Z_Free( json );
                }
                return;
        }

        request = SV_LadderAllocRequest();
        if ( !request ) {
                Z_Free( json );
                return;
        }

        Com_Memcpy( &request->payload, &validatedPayload, sizeof( validatedPayload ) );
        request->json = json;
        request->jsonLength = length;
        Q_strncpyz( request->matchId, validatedPayload.matchId, sizeof( request->matchId ) );
        Q_strncpyz( request->profileName, activeProfile, sizeof( request->profileName ) );
        Q_strncpyz( request->serverName, validatedPayload.serverName, sizeof( request->serverName ) );
        if ( activeProfile[0] ) {
                Q_strncpyz( request->apiKey, profileApiKey, sizeof( request->apiKey ) );
        } else if ( sv_ladderApiKey && sv_ladderApiKey->string[0] ) {
                Q_strncpyz( request->apiKey, sv_ladderApiKey->string, sizeof( request->apiKey ) );
        }
        request->nextAttemptTime = 0;
        request->attempt = 0;

        if ( sv_ladder.spoolReady ) {
                if ( !SV_LadderWriteSpool( request ) ) {
                        request->spoolName[0] = '\0';
                        request->spoolPath[0] = '\0';
                }
        }

#ifndef USE_CURL
        if ( !sv_ladder.warnedNoCurl ) {
                Com_Printf( "Ladder: built without libcurl support, dropping match %s\n",
                        validatedPayload.matchId[0] ? validatedPayload.matchId : "<unknown>" );
                sv_ladder.warnedNoCurl = qtrue;
        }
        SV_LadderFreeRequest( request, qfalse );
        return;
#else
        SV_LadderQueuePush( request );
        SV_LadderActivateNext();
#endif
}

/*
=================
SV_LadderSerializeGhost

JSON body for POST .../ghosts. The ghost text (regular .ghost format) is sent
as the "data" string.
=================
*/
static char *SV_LadderSerializeGhost( const ladderGhostMeta_t *meta, const char *data,
                                      const char *serverName, size_t *lengthOut ) {
        ladderJsonBuilder_t builder;
        qboolean ok;

        if ( !SV_LadderJsonInit( &builder, (size_t)meta->dataLength + 4096 ) ) {
                return NULL;
        }

        ok = SV_LadderJsonAppendRaw( &builder, "{\"ghostId\":", 11 )
                && SV_LadderJsonAppendString( &builder, meta->ghostId )
                && SV_LadderJsonAppendRaw( &builder, ",\"server\":{\"name\":", 18 )
                && SV_LadderJsonAppendString( &builder, serverName )
                && SV_LadderJsonAppendRaw( &builder, ",\"dedicated\":", 13 )
                && SV_LadderJsonAppendBoolean( &builder, ( com_dedicated && com_dedicated->integer ) ? qtrue : qfalse )
                && SV_LadderJsonAppendRaw( &builder, ",\"build\":", 9 )
                && SV_LadderJsonAppendString( &builder, Q3_VERSION )
                && SV_LadderJsonAppendRaw( &builder, "},\"player\":{\"id\":", 17 )
                && SV_LadderJsonAppendString( &builder, meta->playerId )
                && SV_LadderJsonAppendRaw( &builder, ",\"name\":", 8 )
                && SV_LadderJsonAppendString( &builder, meta->playerName )
                && SV_LadderJsonAppendRaw( &builder, "},\"map\":", 8 )
                && SV_LadderJsonAppendString( &builder, meta->map )
                && SV_LadderJsonAppendRaw( &builder, ",\"vehicle\":", 11 )
                && SV_LadderJsonAppendString( &builder, meta->vehicle )
                && SV_LadderJsonAppendRaw( &builder, ",\"trackLength\":", 15 )
                && SV_LadderJsonAppendInt( &builder, meta->trackLength )
                && SV_LadderJsonAppendRaw( &builder, ",\"trackReversed\":", 17 )
                && SV_LadderJsonAppendInt( &builder, meta->trackReversed )
                && SV_LadderJsonAppendRaw( &builder, ",\"lapMs\":", 9 )
                && SV_LadderJsonAppendInt( &builder, meta->lapMs )
                && SV_LadderJsonAppendRaw( &builder, ",\"frames\":", 10 )
                && SV_LadderJsonAppendInt( &builder, meta->frameCount )
                && SV_LadderJsonAppendRaw( &builder, ",\"gametype\":", 12 )
                && SV_LadderJsonAppendInt( &builder, meta->gametype )
                && SV_LadderJsonAppendRaw( &builder, ",\"physicsVersion\":", 18 )
                && SV_LadderJsonAppendInt( &builder, meta->physicsVersion )
                && SV_LadderJsonAppendRaw( &builder, ",\"mapChecksum\":", 15 )
                && SV_LadderJsonAppendInt( &builder, meta->mapChecksum )
                && SV_LadderJsonAppendRaw( &builder, ",\"courseLengthUnits\":", 21 )
                && SV_LadderJsonAppendInt( &builder, meta->courseLengthUnits )
                && SV_LadderJsonAppendRaw( &builder, ",\"sprintTrack\":", 15 )
                && SV_LadderJsonAppendBoolean( &builder, meta->sprintTrack ? qtrue : qfalse )
                && SV_LadderJsonAppendRaw( &builder, ",\"data\":", 8 )
                && SV_LadderJsonAppendString( &builder, data )
                && SV_LadderJsonAppendChar( &builder, '}' );

        if ( !ok ) {
                Z_Free( builder.data );
                return NULL;
        }

        *lengthOut = builder.length;
        return builder.data;
}

/*
=================
SV_LadderSubmitGhost

Queues a lap ghost recorded by the game module. Uses the same credentials,
queue, spool and retry logic as match reports.
=================
*/
void SV_LadderSubmitGhost( const ladderGhostMeta_t *meta, const char *data ) {
        ladderRequest_t *request;
        char activeProfile[PROFILE_MAX_NAME];
        char profileApiKey[LADDER_REGISTER_KEY_MAX];
        char serverName[68];
        char *text;
        char *json;
        size_t length = 0;
        size_t dataLength;
        int total;

        if ( !sv_ladder.initialized ) {
                SV_LadderInit();
        }
        if ( !sv_ladder.initialized || !sv_ladderEnabled || !sv_ladderEnabled->integer ) {
                return;
        }
        if ( !meta || !meta->valid || !data ) {
                return;
        }
        if ( meta->dataLength <= 0 || meta->dataLength >= LADDER_GHOST_MAX_DATA ) {
                Com_Printf( "Ladder: ghost %s has an invalid size, dropped\n", meta->ghostId );
                return;
        }
        if ( !sv_ladderUrl || !sv_ladderUrl->string[0] ) {
                return;
        }

        /* Same credential rules as SV_LadderSubmit: the active (offline)
         * profile's registered key, otherwise the server key. */
        Cvar_VariableStringBuffer( "profile_active", activeProfile, sizeof( activeProfile ) );
        profileApiKey[0] = '\0';
        if ( activeProfile[0] ) {
                if ( !SV_LadderLoadProfileCredentials( activeProfile,
                                                       profileApiKey, sizeof( profileApiKey ),
                                                       serverName, sizeof( serverName ) ) ) {
                        Com_DPrintf( "Ladder: no registered credentials for active profile; skipping ghost %s\n",
                                meta->ghostId );
                        return;
                }
        } else {
                if ( !sv_ladderApiKey || !sv_ladderApiKey->string[0] ) {
                        return;
                }
                Cvar_VariableStringBuffer( "sv_hostname", serverName, sizeof( serverName ) );
        }

        SV_LadderRefreshQueueLimit();
        total = sv_ladder.queueSize + ( sv_ladder.active ? 1 : 0 );
        if ( total >= sv_ladder.maxQueue ) {
                Com_Printf( "Ladder: queue full, dropping ghost %s\n", meta->ghostId );
                return;
        }

        /* Copy the ghost text out of game memory, bounded and terminated. */
        dataLength = (size_t)meta->dataLength;
        text = Z_Malloc( dataLength + 1 );
        if ( !text ) {
                return;
        }
        Com_Memcpy( text, data, dataLength );
        text[dataLength] = '\0';

        json = SV_LadderSerializeGhost( meta, text, serverName, &length );
        Z_Free( text );
        if ( !json || !length ) {
                Com_Printf( "Ladder: failed to serialize ghost %s\n", meta->ghostId );
                if ( json ) {
                        Z_Free( json );
                }
                return;
        }

        request = SV_LadderAllocRequest();
        if ( !request ) {
                Z_Free( json );
                return;
        }

        request->isGhost = qtrue;
        request->json = json;
        request->jsonLength = length;
        Q_strncpyz( request->matchId, meta->ghostId, sizeof( request->matchId ) );
        Q_strncpyz( request->profileName, activeProfile, sizeof( request->profileName ) );
        Q_strncpyz( request->serverName, serverName, sizeof( request->serverName ) );
        if ( activeProfile[0] ) {
                Q_strncpyz( request->apiKey, profileApiKey, sizeof( request->apiKey ) );
        } else {
                Q_strncpyz( request->apiKey, sv_ladderApiKey->string, sizeof( request->apiKey ) );
        }

        if ( sv_ladder.spoolReady ) {
                if ( !SV_LadderWriteSpool( request ) ) {
                        request->spoolName[0] = '\0';
                        request->spoolPath[0] = '\0';
                }
        }

#ifndef USE_CURL
        SV_LadderFreeRequest( request, qfalse );
        return;
#else
        SV_LadderQueuePush( request );
        SV_LadderActivateNext();
#endif
}

/*
===============================================================================

GHOST DOWNLOAD

The game module (Ghost Race) asks for the ghost ranking of the current map and
for single ghosts. Requests run one after another on their own curl multi
handle; SV_LadderPollActive treats every handle on sv_ladder.multi as an
upload or a registration, so downloads stay away from it.

Results land in the ghosts/ladder/ cache below the game directory:
  list   ghosts/ladder/<map>_tl<n>_rev<r>.list  (path chosen by the game)
         one line per ghost: cacheFile<TAB>ghostId<TAB>lapMs<TAB>vehicle<TAB>name
  ghost  ghosts/ladder/<map>/<hash>.ghost       (cacheFile from the list)
The cache file name depends on ghost id and lap time, so a faster ghost of the
same player gets a new file and old files never go stale.

===============================================================================
*/

#define LADDER_FETCH_QUEUE_MAX          8
#define LADDER_FETCH_BODY_MAX           ( 512 * 1024 )  /* PHP: .ghost data <= 480000 bytes */
#define LADDER_FETCH_STATUS_KEEP        LADDER_FETCH_QUEUE_MAX
#define LADDER_FETCH_CACHE_KEEP         64    /* .ghost files per map before pruning */
#define LADDER_FETCH_LIST_MAX_ENTRIES   100
#define LADDER_FETCH_LIST_LINE_MAX      ( MAX_QPATH + LADDER_FETCH_MAX_ID + 128 )

typedef struct {
        ladderGhostFetch_t      queue[LADDER_FETCH_QUEUE_MAX];
        int                     queueCount;
        qboolean                active;
        ladderGhostFetch_t      current;
        char                    *body;
        size_t                  bodyLength;
        size_t                  bodyCapacity;
        qboolean                bodyOverflow;
#ifdef USE_CURL
        CURLM                   *multi;
        CURL                    *easy;
        char                    errorBuffer[CURL_ERROR_SIZE];
#endif
} svLadderFetchState_t;

static svLadderFetchState_t sv_ladderFetch;

static unsigned int SV_LadderFetchHash( const char *text, unsigned int hash ) {
        while ( *text ) {
                hash ^= (unsigned char)*text++;
                hash *= 16777619u;
        }
        return hash;
}

#define LADDER_FETCH_CACHE_MAP_MAX 24

/* ghosts/ladder/<map>/<16 hex>.ghost for one ghost id + lap time. */
static void SV_LadderFetchCacheName( const char *map, const char *ghostId, int lapMs,
                                     char *out, size_t outSize ) {
        char safeMap[MAX_QPATH];
        char key[LADDER_FETCH_MAX_ID + 16];

        SV_LadderSanitizeComponent( map, safeMap, sizeof( safeMap ) );
        /* "ghosts/ladder/" + map + "/" + 16 hex + ".ghost" must fit MAX_QPATH:
         * long map names become "<prefix>~<8 hex hash of the full name>". */
        if ( strlen( safeMap ) > LADDER_FETCH_CACHE_MAP_MAX ) {
                unsigned int mapHash = SV_LadderFetchHash( safeMap, 2166136261u );
                Com_sprintf( safeMap + LADDER_FETCH_CACHE_MAP_MAX - 9,
                             sizeof( safeMap ) - ( LADDER_FETCH_CACHE_MAP_MAX - 9 ),
                             "~%08x", mapHash );
        }
        Com_sprintf( key, sizeof( key ), "%s|%d", ghostId, lapMs );
        Com_sprintf( out, outSize, "ghosts/ladder/%s/%08x%08x.ghost", safeMap,
                SV_LadderFetchHash( key, 2166136261u ),
                SV_LadderFetchHash( key, 0x9e3779b9u ) );
}

static qboolean SV_LadderFetchIsIdChar( char c ) {
        return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) ||
               ( c >= '0' && c <= '9' ) || c == '-' || c == '_' || c == '.';
}

/* Copies one tab separated field; quotes, backslashes, semicolons and
 * control characters are dropped so the game can pass names on in server
 * commands without further escaping. */
static const char *SV_LadderFetchField( const char *cursor, const char *lineEnd,
                                        char *out, size_t outSize ) {
        size_t written = 0;

        while ( cursor < lineEnd && *cursor != '\t' ) {
                char c = *cursor++;
                if ( (unsigned char)c < 0x20 || (unsigned char)c > 0x7e ||
                     c == '"' || c == '\\' || c == ';' ) {
                        continue;
                }
                if ( written + 1 < outSize ) {
                        out[written++] = c;
                }
        }
        out[written] = '\0';
        if ( cursor < lineEnd && *cursor == '\t' ) {
                cursor++;
        }
        return cursor;
}

/* Converts the text ranking from GET /ghosts?format=text into the list file.
 * Returns the number of usable entries, -1 when the output buffer is too
 * small. */
static int SV_LadderFetchBuildList( const char *map, const char *body,
                                    char *out, size_t outSize ) {
        const char *cursor = body ? body : "";
        size_t used = 0;
        int count = 0;

        if ( !out || !outSize ) {
                return -1;
        }
        out[0] = '\0';

        while ( *cursor && count < LADDER_FETCH_LIST_MAX_ENTRIES ) {
                const char *lineEnd = cursor;
                const char *field;
                char ghostId[LADDER_FETCH_MAX_ID];
                char lapText[16];
                char vehicle[64];
                char name[64];
                char cacheName[MAX_QPATH];
                char line[LADDER_FETCH_LIST_LINE_MAX];
                int lapMs;
                int length;
                int i;
                qboolean validId;

                while ( *lineEnd && *lineEnd != '\n' ) {
                        lineEnd++;
                }

                field = SV_LadderFetchField( cursor, lineEnd, ghostId, sizeof( ghostId ) );
                field = SV_LadderFetchField( field, lineEnd, lapText, sizeof( lapText ) );
                field = SV_LadderFetchField( field, lineEnd, vehicle, sizeof( vehicle ) );
                SV_LadderFetchField( field, lineEnd, name, sizeof( name ) );

                cursor = *lineEnd ? lineEnd + 1 : lineEnd;

                validId = ghostId[0] != '\0';
                for ( i = 0; ghostId[i]; i++ ) {
                        if ( !SV_LadderFetchIsIdChar( ghostId[i] ) ) {
                                validId = qfalse;
                                break;
                        }
                }
                lapMs = atoi( lapText );
                if ( !validId || lapMs <= 0 || !vehicle[0] ) {
                        continue;
                }
                for ( i = 0; vehicle[i]; i++ ) {
                        if ( vehicle[i] == ' ' ) {
                                vehicle[i] = '_';
                        }
                }
                if ( !name[0] ) {
                        Q_strncpyz( name, "Player", sizeof( name ) );
                }

                SV_LadderFetchCacheName( map, ghostId, lapMs, cacheName, sizeof( cacheName ) );
                length = Com_sprintf( line, sizeof( line ), "%s\t%s\t%d\t%s\t%s\n",
                        cacheName, ghostId, lapMs, vehicle, name );
                if ( length <= 0 || used + (size_t)length + 1 > outSize ) {
                        return -1;
                }
                Com_Memcpy( out + used, line, (size_t)length );
                used += (size_t)length;
                out[used] = '\0';
                count++;
        }

        return count;
}

/* GET URL for one request; empty when sv_ladderUrl has no /matches part. */
static void SV_LadderFetchBuildUrl( const ladderGhostFetch_t *request, char *out, size_t outSize ) {
        const char *base = sv_ladderUrl ? sv_ladderUrl->string : "";
        const char *found = NULL;
        const char *cursor = base;
        char root[MAX_STRING_CHARS];
        char encoded[LADDER_FETCH_MAX_ID * 3 + 1];

        out[0] = '\0';
        if ( !request || !base[0] ) {
                return;
        }

        while ( ( cursor = strstr( cursor, "/matches" ) ) != NULL ) {
                found = cursor;
                cursor += 8;
        }
        if ( !found ) {
                return;
        }
        Com_sprintf( root, sizeof( root ), "%.*s/ghosts", (int)( found - base ), base );

        if ( request->kind == LADDER_FETCH_LIST ) {
                SV_LadderUrlEncode( request->map, encoded, sizeof( encoded ) );
                Com_sprintf( out, outSize,
                        "%s?map=%s&tl=%d&rev=%d&physics=%d&checksum=%d&perVehicle=5&limit=%d&format=text",
                        root, encoded, request->trackLength, request->trackReversed ? 1 : 0,
                        request->physicsVersion, request->mapChecksum, LADDER_FETCH_LIST_MAX_ENTRIES );
        } else if ( request->kind == LADDER_FETCH_GHOST ) {
                SV_LadderUrlEncode( request->ghostId, encoded, sizeof( encoded ) );
                Com_sprintf( out, outSize, "%s/%s?format=raw", root, encoded );
        }
}

/* Only paths below ghosts/ladder/ without ".." may be written. */
static qboolean SV_LadderFetchTargetIsSafe( const char *target ) {
        if ( !target || Q_stricmpn( target, "ghosts/ladder/", 14 ) ) {
                return qfalse;
        }
        if ( strstr( target, ".." ) || strchr( target, ':' ) || strchr( target, '\\' ) ) {
                return qfalse;
        }
        return qtrue;
}

static qboolean SV_LadderFetchWriteFile( const char *path, const char *data, size_t length ) {
        fileHandle_t f;
        int written = 0;

        if ( !SV_LadderFetchTargetIsSafe( path ) ) {
                return qfalse;
        }
        f = FS_FOpenFileWrite( path );
        if ( !f ) {
                return qfalse;
        }
        if ( length > 0 ) {
                written = FS_Write( data, (int)length, f );
        }
        FS_FCloseFile( f );
        return written == (int)length;
}

/* A ghost body must look like a .ghost file before it reaches the cache. */
static qboolean SV_LadderFetchLooksLikeGhost( const char *body ) {
        return body && strstr( body, "\nframes " ) != NULL && strstr( body, "map " ) != NULL;
}

/* Status cvars hold "<requestId> ok|fail <count>" entries separated by ';',
 * newest first. Ghost downloads keep the last LADDER_FETCH_STATUS_KEEP
 * results, so a queued download does not overwrite the result of the one
 * before it before the game has read it. */
static void SV_LadderFetchSetStatus( const ladderGhostFetch_t *request, qboolean ok, int count ) {
        const char *cvarName = request->kind == LADDER_FETCH_LIST ? "sv_ladderGhostList" : "sv_ladderGhostFile";
        char previous[MAX_CVAR_VALUE_STRING];
        char value[MAX_CVAR_VALUE_STRING];
        const char *cursor;
        int kept = 1;

        Com_sprintf( value, sizeof( value ), "%d %s %d", request->requestId, ok ? "ok" : "fail", count );
        if ( request->kind != LADDER_FETCH_LIST ) {
                Cvar_VariableStringBuffer( cvarName, previous, sizeof( previous ) );
                cursor = previous;
                while ( *cursor && kept < LADDER_FETCH_STATUS_KEEP ) {
                        const char *end = strchr( cursor, ';' );
                        int length = end ? (int)( end - cursor ) : (int)strlen( cursor );

                        /* An older result of the same request is replaced. */
                        if ( length > 0 && atoi( cursor ) != request->requestId &&
                             (int)strlen( value ) + 1 + length < (int)sizeof( value ) ) {
                                Q_strcat( value, sizeof( value ), ";" );
                                Q_strncpyz( value + strlen( value ), cursor, length + 1 );
                                kept++;
                        }
                        if ( !end ) {
                                break;
                        }
                        cursor = end + 1;
                }
        }
        Cvar_Set( cvarName, value );
}

/* Keeps the per-map ghost cache bounded: once a map directory holds more than
 * LADDER_FETCH_CACHE_KEEP ghosts, every ghost the fresh ranking list does not
 * reference is removed (a faster ghost of the same player gets a new file, so
 * replaced ghosts would otherwise stay forever). Removed ghosts of other
 * track variants are simply downloaded again when picked. */
static void SV_LadderFetchPruneCache( const char *map, const char *list ) {
        char cacheName[MAX_QPATH];
        char directory[MAX_QPATH];
        char path[MAX_QPATH];
        char **files;
        char *slash;
        int count;
        int i;

        SV_LadderFetchCacheName( map, "x", 1, cacheName, sizeof( cacheName ) );
        slash = strrchr( cacheName, '/' );
        if ( !slash ) {
                return;
        }
        *slash = '\0';
        Q_strncpyz( directory, cacheName, sizeof( directory ) );

        files = FS_ListFiles( directory, ".ghost", &count );
        if ( !files ) {
                return;
        }
        if ( count > LADDER_FETCH_CACHE_KEEP ) {
                int removed = 0;

                for ( i = 0; i < count; i++ ) {
                        Com_sprintf( path, sizeof( path ), "%s/%s", directory, files[i] );
                        if ( strstr( list, va( "%s\t", path ) ) ) {
                                continue;
                        }
                        if ( SV_LadderFetchTargetIsSafe( path ) ) {
                                FS_HomeRemove( path );
                                removed++;
                        }
                }
                Com_DPrintf( "Ladder: pruned %d cached ghosts in %s\n", removed, directory );
        }
        FS_FreeFileList( files );
}

/* Handles a finished download; body may be NULL on transport errors. */
static void SV_LadderFetchFinish( const ladderGhostFetch_t *request, const char *body, long responseCode ) {
        if ( responseCode != 200 || !body ) {
                Com_Printf( "Ladder: ghost %s download failed (HTTP %ld)\n",
                        request->kind == LADDER_FETCH_LIST ? "list" : "data", responseCode );
                SV_LadderFetchSetStatus( request, qfalse, 0 );
                return;
        }

        if ( request->kind == LADDER_FETCH_LIST ) {
                size_t outSize = (size_t)LADDER_FETCH_LIST_MAX_ENTRIES * LADDER_FETCH_LIST_LINE_MAX + 1;
                char *list = Z_Malloc( (int)outSize );
                int count;

                if ( !list ) {
                        SV_LadderFetchSetStatus( request, qfalse, 0 );
                        return;
                }
                count = SV_LadderFetchBuildList( request->map, body, list, outSize );
                if ( count < 0 || !SV_LadderFetchWriteFile( request->target, list, strlen( list ) ) ) {
                        Z_Free( list );
                        SV_LadderFetchSetStatus( request, qfalse, 0 );
                        return;
                }
                SV_LadderFetchPruneCache( request->map, list );
                Z_Free( list );
                Com_DPrintf( "Ladder: %d ladder ghosts listed for %s\n", count, request->map );
                SV_LadderFetchSetStatus( request, qtrue, count );
                return;
        }

        if ( !SV_LadderFetchLooksLikeGhost( body ) ||
             !SV_LadderFetchWriteFile( request->target, body, strlen( body ) ) ) {
                Com_Printf( "Ladder: ghost %s could not be stored\n", request->ghostId );
                SV_LadderFetchSetStatus( request, qfalse, 0 );
                return;
        }
        Com_DPrintf( "Ladder: ghost %s cached as %s\n", request->ghostId, request->target );
        SV_LadderFetchSetStatus( request, qtrue, 1 );
}

#ifdef USE_CURL
static size_t SV_LadderFetchWriteCallback( void *buffer, size_t size, size_t nmemb, void *userdata ) {
        size_t bytes = size * nmemb;
        (void)userdata;

        if ( sv_ladderFetch.bodyOverflow ) {
                return 0;
        }
        if ( sv_ladderFetch.bodyLength + bytes + 1 > LADDER_FETCH_BODY_MAX ) {
                sv_ladderFetch.bodyOverflow = qtrue;
                return 0;
        }
        if ( sv_ladderFetch.bodyLength + bytes + 1 > sv_ladderFetch.bodyCapacity ) {
                size_t capacity = sv_ladderFetch.bodyCapacity ? sv_ladderFetch.bodyCapacity : 16 * 1024;
                char *grown;

                while ( capacity < sv_ladderFetch.bodyLength + bytes + 1 ) {
                        capacity *= 2;
                }
                if ( capacity > LADDER_FETCH_BODY_MAX ) {
                        capacity = LADDER_FETCH_BODY_MAX;
                }
                /* Heap, not the zone: ghost bodies are large and short-lived. */
                grown = realloc( sv_ladderFetch.body, capacity );
                if ( !grown ) {
                        sv_ladderFetch.bodyOverflow = qtrue;
                        return 0;
                }
                sv_ladderFetch.body = grown;
                sv_ladderFetch.bodyCapacity = capacity;
        }

        Com_Memcpy( sv_ladderFetch.body + sv_ladderFetch.bodyLength, buffer, bytes );
        sv_ladderFetch.bodyLength += bytes;
        sv_ladderFetch.body[sv_ladderFetch.bodyLength] = '\0';
        return bytes;
}

static void SV_LadderFetchReleaseHandle( void ) {
        if ( sv_ladderFetch.easy ) {
                if ( sv_ladderFetch.multi ) {
                        sv_curl_multi_remove_handle( sv_ladderFetch.multi, sv_ladderFetch.easy );
                }
                sv_curl_easy_cleanup( sv_ladderFetch.easy );
                sv_ladderFetch.easy = NULL;
        }
        free( sv_ladderFetch.body );
        sv_ladderFetch.body = NULL;
        sv_ladderFetch.bodyLength = 0;
        sv_ladderFetch.bodyCapacity = 0;
        sv_ladderFetch.bodyOverflow = qfalse;
        sv_ladderFetch.active = qfalse;
}

static qboolean SV_LadderFetchStart( const ladderGhostFetch_t *request ) {
        char url[MAX_STRING_CHARS];
        CURL *easy;

        SV_LadderFetchBuildUrl( request, url, sizeof( url ) );
        if ( !url[0] ) {
                return qfalse;
        }
        if ( !SV_LadderLoadCurlLibrary() ) {
                return qfalse;
        }
        if ( !sv_ladderFetch.multi ) {
                sv_ladderFetch.multi = sv_curl_multi_init();
                if ( !sv_ladderFetch.multi ) {
                        return qfalse;
                }
        }

        easy = sv_curl_easy_init();
        if ( !easy ) {
                return qfalse;
        }
        sv_ladderFetch.easy = easy;
        sv_ladderFetch.current = *request;
        sv_ladderFetch.errorBuffer[0] = '\0';
        sv_ladderFetch.bodyLength = 0;
        sv_ladderFetch.bodyOverflow = qfalse;

        if ( sv_curl_easy_setopt( easy, CURLOPT_URL, url ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_HTTPGET, 1L ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_ERRORBUFFER, sv_ladderFetch.errorBuffer ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_WRITEFUNCTION, SV_LadderFetchWriteCallback ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_WRITEDATA, &sv_ladderFetch ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_FOLLOWLOCATION, 1L ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_MAXREDIRS, 5L ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_CONNECTTIMEOUT, 8L ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_TIMEOUT, 20L ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_NOSIGNAL, 1L ) != CURLE_OK ||
             sv_curl_easy_setopt( easy, CURLOPT_USERAGENT, Q3_VERSION ) != CURLE_OK ||
             sv_curl_multi_add_handle( sv_ladderFetch.multi, easy ) != CURLM_OK ) {
                sv_curl_easy_cleanup( easy );
                sv_ladderFetch.easy = NULL;
                return qfalse;
        }

        SV_LadderRestrictProtocols( easy );
        sv_ladderFetch.active = qtrue;
        Com_DPrintf( "Ladder: fetching %s\n", url );
        return qtrue;
}

static void SV_LadderFetchPoll( void ) {
        CURLMsg *msg;
        int messages;
        int running = 0;

        while ( !sv_ladderFetch.active && sv_ladderFetch.queueCount > 0 ) {
                ladderGhostFetch_t next = sv_ladderFetch.queue[0];

                sv_ladderFetch.queueCount--;
                memmove( &sv_ladderFetch.queue[0], &sv_ladderFetch.queue[1],
                        sizeof( sv_ladderFetch.queue[0] ) * sv_ladderFetch.queueCount );
                if ( !SV_LadderFetchStart( &next ) ) {
                        SV_LadderFetchSetStatus( &next, qfalse, 0 );
                }
        }

        if ( !sv_ladderFetch.active || !sv_ladderFetch.multi ) {
                return;
        }

        sv_curl_multi_perform( sv_ladderFetch.multi, &running );
        while ( ( msg = sv_curl_multi_info_read( sv_ladderFetch.multi, &messages ) ) != NULL ) {
                long responseCode = 0;
                ladderGhostFetch_t request;

                if ( msg->msg != CURLMSG_DONE || msg->easy_handle != sv_ladderFetch.easy ) {
                        continue;
                }
                request = sv_ladderFetch.current;
                sv_curl_easy_getinfo( sv_ladderFetch.easy, CURLINFO_RESPONSE_CODE, &responseCode );
                if ( msg->data.result != CURLE_OK ) {
                        Com_Printf( "Ladder: ghost download error: %s\n",
                                sv_ladderFetch.errorBuffer[0] ? sv_ladderFetch.errorBuffer :
                                sv_curl_easy_strerror( msg->data.result ) );
                        SV_LadderFetchFinish( &request, NULL, responseCode );
                } else {
                        SV_LadderFetchFinish( &request,
                                sv_ladderFetch.body ? sv_ladderFetch.body : "", responseCode );
                }
                SV_LadderFetchReleaseHandle();
                break;
        }
}

static void SV_LadderFetchShutdown( void ) {
        SV_LadderFetchReleaseHandle();
        if ( sv_ladderFetch.multi ) {
                sv_curl_multi_cleanup( sv_ladderFetch.multi );
                sv_ladderFetch.multi = NULL;
        }
        sv_ladderFetch.queueCount = 0;
        sv_ladderFetch.active = qfalse;
}
#endif

void SV_LadderFetchGhosts( const ladderGhostFetch_t *request ) {
        ladderGhostFetch_t copy;

        if ( !request ) {
                return;
        }
        copy = *request;
        copy.map[sizeof( copy.map ) - 1] = '\0';
        copy.ghostId[sizeof( copy.ghostId ) - 1] = '\0';
        copy.target[sizeof( copy.target ) - 1] = '\0';

        if ( ( copy.kind != LADDER_FETCH_LIST && copy.kind != LADDER_FETCH_GHOST ) ||
             !SV_LadderFetchTargetIsSafe( copy.target ) ) {
                Com_Printf( "Ladder: rejected ghost download request\n" );
                SV_LadderFetchSetStatus( &copy, qfalse, 0 );
                return;
        }

#ifndef USE_CURL
        SV_LadderFetchSetStatus( &copy, qfalse, 0 );
#else
        if ( !sv_ladder.initialized ) {
                SV_LadderInit();
        }
        if ( sv_ladderFetch.queueCount >= LADDER_FETCH_QUEUE_MAX ) {
                SV_LadderFetchSetStatus( &copy, qfalse, 0 );
                return;
        }
        sv_ladderFetch.queue[sv_ladderFetch.queueCount++] = copy;
        SV_LadderFetchPoll();
#endif
}

void SV_LadderFrame( void ) {
        if ( !sv_ladder.initialized ) {
                /* Initialise early if a registration is pending so the
                 * multi handle exists to drive it to completion. */
                if ( sv_ladder.reg.active ) {
                        Com_Printf( "Ladder[frame]: not initialized but reg.active – calling Init\n" );
                        SV_LadderInit();
                }
                if ( !sv_ladder.initialized ) {
                        return;
                }
        }

        /* Drive the multi handle unconditionally so a pending registration
         * completes even when sv_ladderEnabled is still 0.
         * SV_LadderPollActive now handles both reg and match-upload handles
         * via CURLINFO_PRIVATE – no separate PollRegister needed.           */
#ifdef USE_CURL
        if ( sv_ladder.reg.active || sv_ladder.active ) {
                Com_DPrintf( "Ladder[frame]: polling – reg.active=%d match.active=%d\n",
                             (int)sv_ladder.reg.active,
                             (int)( sv_ladder.active != NULL ) );
                SV_LadderPollActive();
        }

        /* Ghost downloads are public reads and run without sv_ladderEnabled. */
        if ( sv_ladderFetch.active || sv_ladderFetch.queueCount > 0 ) {
                SV_LadderFetchPoll();
        }
#endif

        if ( !sv_ladderEnabled || !sv_ladderEnabled->integer ) {
                return;
        }

#ifdef USE_CURL
        SV_LadderActivateNext();
        SV_LadderPollActive();
        if ( !sv_ladder.active ) {
                SV_LadderActivateNext();
        }
#endif
}
