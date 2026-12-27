#include "../game/garage_unlocks.h"
#define PROFILE_SHARED_IMPLEMENTATION
#include "../game/profile_shared.h"
#include "../qcommon/profile_format.h"
#include "ui_local.h"
#include "ui_rally_frontend.h"

#define MAX_PROFILE_FILES   64
#define PROFILE_STATUS_LINES 1

#define ID_PROFILE_LIST      200
#define ID_PROFILE_CREATE    201
#define ID_PROFILE_DELETE    202
#define ID_PROFILE_SELECT    203
#define ID_PROFILE_NAME      204

#define PROFILE_OVERLAY_SCREEN_WIDTH     640
#define PROFILE_OVERLAY_SCREEN_HEIGHT    480
#define PROFILE_OVERLAY_PANEL_WIDTH      420
#define PROFILE_OVERLAY_PANEL_HEIGHT     320
#define PROFILE_OVERLAY_PANEL_X          ( ( PROFILE_OVERLAY_SCREEN_WIDTH - PROFILE_OVERLAY_PANEL_WIDTH ) / 2 )
#define PROFILE_OVERLAY_PANEL_Y          ( ( PROFILE_OVERLAY_SCREEN_HEIGHT - PROFILE_OVERLAY_PANEL_HEIGHT ) / 2 )

#define PROFILE_OVERLAY_TITLE_OFFSET            -10
#define PROFILE_OVERLAY_SECTION_OFFSET          46
#define PROFILE_OVERLAY_LIST_OFFSET             82
#define PROFILE_OVERLAY_NAMEFIELD_OFFSET        82
#define PROFILE_OVERLAY_CREATE_BUTTON_OFFSET    190
#define PROFILE_OVERLAY_LIST_ACTION_OFFSET      190
#define PROFILE_OVERLAY_DELETE_BUTTON_OFFSET    214
#define PROFILE_OVERLAY_STATUS_OFFSET           276
#define PROFILE_OVERLAY_CONTENT_SPAN            PROFILE_OVERLAY_STATUS_OFFSET
#define PROFILE_OVERLAY_STATUS_TIMEOUT_MS       1800

/* Modern profile selector layout. Keep the interaction model below intact,
 * but give the screen the same dashboard-like composition as the main menu. */
#define PROFILE_FRONTEND_PANEL_X        48
#define PROFILE_FRONTEND_PANEL_Y        32
#define PROFILE_FRONTEND_PANEL_W        544
#define PROFILE_FRONTEND_PANEL_H        416
#define PROFILE_FRONTEND_LIST_X         72
#define PROFILE_FRONTEND_LIST_Y         112
#define PROFILE_FRONTEND_LIST_W         270
#define PROFILE_FRONTEND_LIST_H         272
#define PROFILE_FRONTEND_CREATE_X       360
#define PROFILE_FRONTEND_CREATE_Y       112
#define PROFILE_FRONTEND_CREATE_W       208
#define PROFILE_FRONTEND_CREATE_H       272
#define PROFILE_FRONTEND_ROW_X          86
#define PROFILE_FRONTEND_ROW_Y          158
#define PROFILE_FRONTEND_ROW_W          242
#define PROFILE_FRONTEND_ROW_H          24
#define PROFILE_FRONTEND_ROW_GAP        5
#define PROFILE_FRONTEND_LIST_ACTION_GAP 8
#define PROFILE_FRONTEND_BUTTON_H       UI_FRONTEND_BUTTON_HEIGHT
#define PROFILE_FRONTEND_STATUS_Y       414
#define PROFILE_FRONTEND_HINT_Y         432

static vec4_t overlayBackgroundColor = UI_FRONTEND_COLOR_SCRIM;
static vec4_t statusNormalColor = UI_FRONTEND_COLOR_MUTED;
static vec4_t statusErrorColor  = { 1.0f, 0.3f, 0.3f, 1.0f };
static vec4_t statusInfoColor   = UI_FRONTEND_COLOR_ACCENT;
static vec4_t profileTextColor  = UI_FRONTEND_COLOR_TEXT;
static vec4_t profileMutedColor = UI_FRONTEND_COLOR_MUTED;
static vec4_t profileAccentColor = UI_FRONTEND_COLOR_ACCENT;

#define UI_PROFILE_RANK_ENTRY( name, threshold ) { name, threshold },
static const profile_rank_def_t s_uiProfileRanks[] = {
    PROFILE_RANK_TABLE( UI_PROFILE_RANK_ENTRY )
};
#undef UI_PROFILE_RANK_ENTRY
#define UI_PROFILE_RANK_COUNT ( sizeof( s_uiProfileRanks ) / sizeof( s_uiProfileRanks[0] ) )

static const char *emptyProfileList[] = { "No profiles", NULL };

typedef struct {
    menuframework_s menu;
    menutext_s      title;
    menulist_s      list;
    menufield_s     nameField;
    menutext_s      createButton;
    menutext_s      deleteButton;
    menutext_s      selectButton;
    char            profileNames[MAX_PROFILE_FILES][PROFILE_MAX_NAME];
    char            profileDisplayNames[MAX_PROFILE_FILES][PROFILE_MAX_NAME + 16];
    const char     *listItems[MAX_PROFILE_FILES + 1];
    int             profileCount;
    int             contentBaseY;

    char            statusLine[128];
    vec4_t          statusColor;
    int             statusExpireTime;
    qboolean        forcingSelection;
} profileOverlay_t;

static profileOverlay_t s_profileOverlay;
static char s_profileDeleteName[PROFILE_MAX_NAME];
//static qboolean s_profileOverlaySessionInitialized = qfalse;

static void UI_ProfileOverlay_Draw( void );
static sfxHandle_t UI_ProfileOverlay_Key( int key );
static void UI_ProfileOverlay_FocusNameField( void );
static void UI_ProfileOverlay_DrawNameField( void *self );
static void UI_ProfileOverlay_DrawList( void *self );
static void UI_ProfileOverlay_DrawAction( void *self );
static void UI_ProfileOverlay_EnsureSelectionVisible( void );
static int UI_ProfileOverlay_RecentRank( const char *name );
static void UI_ProfileOverlay_RememberRecent( const char *name );
qboolean UI_Profile_WriteFile( const char *name, const profile_info_t *info, const profile_stats_t *stats );
static void UI_Profile_ParseString( const char *buffer, const char *key, char *out, int outSize, const char *defaultValue );
qboolean UI_Profile_GetRank( const profile_stats_t *stats, profile_rank_t *outRank );
static qboolean UI_Profile_FavoritesEmpty( const profile_info_t *info ) {
    int i;

    if ( !info ) {
        return qtrue;
    }

    for ( i = 0; i < PROFILE_MAX_FAVORITE_CARS; ++i ) {
        if ( info->favoriteCars[i].model[0] && info->favoriteCars[i].skin[0] ) {
            return qfalse;
        }
    }

    return qtrue;
}

static qboolean UI_Profile_IsValidUUID( const char *s ) {
    int i;

    if ( !s || strlen( s ) != 36 ) {
        return qfalse;
    }

    for ( i = 0; i < 36; ++i ) {
        char c = s[i];
        if ( i == 8 || i == 13 || i == 18 || i == 23 ) {
            if ( c != '-' ) {
                return qfalse;
            }
        } else if ( !( ( c >= '0' && c <= '9' ) ||
                       ( c >= 'a' && c <= 'f' ) ||
                       ( c >= 'A' && c <= 'F' ) ) ) {
            return qfalse;
        }
    }

    return qtrue;
}

/*
 * UUID-Ereignisse in profiles/uuid_history.log anhängen. qconsole.log wird bei
 * jedem Start überschrieben; diese Datei bleibt, damit ein Wechsel der
 * Spieler-ID (neue Ladder-Identität) später nachvollziehbar ist.
 */
void UI_Profile_LogUuidEvent( const char *event, const char *name, const char *uuid ) {
    fileHandle_t file;
    char line[192];
    int len;

    trap_FS_FOpenFile( "profiles/uuid_history.log", &file, FS_APPEND );
    if ( !file ) {
        return;
    }
    len = Com_sprintf( line, sizeof( line ), "ui t=%d %s profile=\"%s\" uuid=%s\n",
                       trap_Milliseconds(), event ? event : "?",
                       name ? name : "", ( uuid && uuid[0] ) ? uuid : "-" );
    if ( len > 0 ) {
        trap_FS_Write( line, len, file );
    }
    trap_FS_FCloseFile( file );
}

/*
 * Sucht ein vorhandenes (nicht gelöschtes) Profil mit gleichem Namen,
 * ohne Groß-/Kleinschreibung. out bekommt die Schreibweise auf der Platte.
 */
qboolean UI_Profile_FindExisting( const char *name, char *out, int outSize ) {
    static char fileBuffer[4096];
    char *ptr;
    int total;
    int i;

    if ( out && outSize > 0 ) {
        out[0] = '\0';
    }
    if ( !name || !name[0] ) {
        return qfalse;
    }

    total = trap_FS_GetFileList( "profiles", ".json", fileBuffer, sizeof( fileBuffer ) );
    ptr = fileBuffer;
    for ( i = 0; i < total; ++i ) {
        char existing[MAX_QPATH];
        int len = strlen( ptr );

        if ( len <= 0 ) {
            ptr++;
            continue;
        }
        COM_StripExtension( ptr, existing, sizeof( existing ) );
        ptr += len + 1;

        if ( !Q_stricmp( existing, name ) ) {
            fileHandle_t file;
            int fileLen = trap_FS_FOpenFile( va( "profiles/%s.json", existing ), &file, FS_READ );
            if ( file ) {
                trap_FS_FCloseFile( file );
            }
            if ( fileLen > 0 ) {
                if ( out && outSize > 0 ) {
                    Q_strncpyz( out, existing, outSize );
                }
                return qtrue;
            }
        }
    }

    return qfalse;
}

static qboolean UI_Profile_GetArchivedUUID( char *out, int outSize ) {
    char uuid[PROFILE_MAX_UUID];

    if ( !out || outSize < PROFILE_MAX_UUID ) {
        return qfalse;
    }

    out[0] = '\0';
    trap_Cvar_VariableStringBuffer( "cl_uuid", uuid, sizeof( uuid ) );
    if ( !UI_Profile_IsValidUUID( uuid ) ) {
        return qfalse;
    }

    Q_strncpyz( out, uuid, outSize );
    return qtrue;
}

qboolean UI_Profile_GetRank( const profile_stats_t *stats, profile_rank_t *outRank ) {
    return Profile_GetRankForScore( stats, s_uiProfileRanks, UI_PROFILE_RANK_COUNT, outRank );
}

static qboolean UI_Profile_ParseFavoriteCvar( int index, profile_favorite_car_t *outFavorite ) {
    char cvarName[16];
    char favoriteValue[MAX_CVAR_VALUE_STRING];
    char *cursor;
    char *slash;

    if ( !outFavorite ) {
        return qfalse;
    }

    Com_Memset( outFavorite, 0, sizeof( *outFavorite ) );

    Com_sprintf( cvarName, sizeof( cvarName ), "favoritecar%d", index + 1 );
    trap_Cvar_VariableStringBuffer( cvarName, favoriteValue, sizeof( favoriteValue ) );

    if ( !favoriteValue[0] ) {
        return qfalse;
    }

    cursor = favoriteValue;

    slash = strchr( cursor, '/' );
    if ( !slash ) {
        return qfalse;
    }
    *slash = '\0';
    Q_strncpyz( outFavorite->model, cursor, sizeof( outFavorite->model ) );
    cursor = slash + 1;

    slash = strchr( cursor, '/' );
    if ( !slash ) {
        return qfalse;
    }
    *slash = '\0';
    Q_strncpyz( outFavorite->skin, cursor, sizeof( outFavorite->skin ) );
    cursor = slash + 1;

    slash = strchr( cursor, '/' );
    if ( slash ) {
        *slash = '\0';
        Q_strncpyz( outFavorite->rim, cursor, sizeof( outFavorite->rim ) );
        Q_strncpyz( outFavorite->head, slash + 1, sizeof( outFavorite->head ) );
    } else {
        Q_strncpyz( outFavorite->rim, cursor, sizeof( outFavorite->rim ) );
    }

    return (qboolean)( outFavorite->model[0] && outFavorite->skin[0] );
}

static qboolean UI_Profile_MigrateFavoriteCvars( const char *profileName, profile_info_t *info, const profile_stats_t *stats ) {
    int i;
    qboolean cvarFound = qfalse;
    qboolean migrated = qfalse;

    if ( !profileName || !profileName[0] || !info || UI_Profile_FavoritesEmpty( info ) == qfalse ) {
        return qfalse;
    }

    for ( i = 0; i < PROFILE_MAX_FAVORITE_CARS; ++i ) {
        char cvarName[16];
        char favoriteValue[MAX_CVAR_VALUE_STRING];

        Com_sprintf( cvarName, sizeof( cvarName ), "favoritecar%d", i + 1 );
        trap_Cvar_VariableStringBuffer( cvarName, favoriteValue, sizeof( favoriteValue ) );

        if ( favoriteValue[0] ) {
            cvarFound = qtrue;
            break;
        }
    }

    if ( !cvarFound ) {
        return qfalse;
    }

    for ( i = 0; i < PROFILE_MAX_FAVORITE_CARS; ++i ) {
        profile_favorite_car_t migratedFavorite;

        if ( UI_Profile_ParseFavoriteCvar( i, &migratedFavorite ) ) {
            info->favoriteCars[i] = migratedFavorite;
            migrated = qtrue;
        } else {
            Com_Memset( &info->favoriteCars[i], 0, sizeof( info->favoriteCars[i] ) );
        }
    }

    if ( migrated ) {
        UI_Profile_WriteFile( profileName, info, stats );

        for ( i = 0; i < PROFILE_MAX_FAVORITE_CARS; ++i ) {
            char cvarName[16];

            Com_sprintf( cvarName, sizeof( cvarName ), "favoritecar%d", i + 1 );
            trap_Cvar_Set( cvarName, "" );
        }
    }

    return migrated;
}
static int UI_Profile_ParseFavoriteCars( const char *buffer, profile_info_t *info ) {
    const char *favoritesStart;
    const char *cursor;
    int parsedFavorites = 0;

    if ( !buffer || !info ) {
        return 0;
    }

    favoritesStart = strstr( buffer, "\"favoriteCars\"" );
    if ( !favoritesStart ) {
        return 0;
    }

    favoritesStart = strchr( favoritesStart, '[' );
    if ( !favoritesStart ) {
        return 0;
    }

    cursor = favoritesStart + 1;

    while ( *cursor && *cursor != ']' && parsedFavorites < PROFILE_MAX_FAVORITE_CARS ) {
        const char *objectStart = strchr( cursor, '{' );
        const char *objectEnd;
        char objectBuffer[512];
        int objectLength;

        if ( !objectStart ) {
            break;
        }

        objectEnd = strchr( objectStart, '}' );
        if ( !objectEnd || objectEnd <= objectStart ) {
            break;
        }

        objectLength = objectEnd - objectStart + 1;
        if ( objectLength >= (int)sizeof( objectBuffer ) ) {
            objectLength = sizeof( objectBuffer ) - 1;
        }

        Com_Memcpy( objectBuffer, objectStart, objectLength );
        objectBuffer[objectLength] = '\0';

        UI_Profile_ParseString( objectBuffer, "model", info->favoriteCars[parsedFavorites].model, sizeof( info->favoriteCars[parsedFavorites].model ), "" );
        UI_Profile_ParseString( objectBuffer, "skin", info->favoriteCars[parsedFavorites].skin, sizeof( info->favoriteCars[parsedFavorites].skin ), "" );
        UI_Profile_ParseString( objectBuffer, "rim", info->favoriteCars[parsedFavorites].rim, sizeof( info->favoriteCars[parsedFavorites].rim ), "" );
        UI_Profile_ParseString( objectBuffer, "head", info->favoriteCars[parsedFavorites].head, sizeof( info->favoriteCars[parsedFavorites].head ), "" );
        UI_Profile_ParseString( objectBuffer, "plate", info->favoriteCars[parsedFavorites].plate, sizeof( info->favoriteCars[parsedFavorites].plate ), "" );

        parsedFavorites++;
        cursor = objectEnd + 1;
    }

    return parsedFavorites;
}

static void UI_Profile_SetFavoriteCvars( const profile_info_t *info ) {
    int i;

    if ( !info ) {
        return;
    }

    for ( i = 0; i < PROFILE_MAX_FAVORITE_CARS; ++i ) {
        char cvarName[16];

        Com_sprintf( cvarName, sizeof( cvarName ), "favoritecar%d", i + 1 );

        if ( info->favoriteCars[i].model[0] && info->favoriteCars[i].skin[0] ) {
            char favoriteValue[MAX_QPATH * 4];

            Com_sprintf( favoriteValue, sizeof( favoriteValue ), "%s/%s/%s/%s",
                         info->favoriteCars[i].model,
                         info->favoriteCars[i].skin,
                         info->favoriteCars[i].rim,
                         info->favoriteCars[i].head );
            trap_Cvar_Set( cvarName, favoriteValue );
        } else {
            trap_Cvar_Set( cvarName, "" );
        }
    }
}

static void UI_ProfileOverlay_SetStatus( const char *text, const vec4_t color ) {
    if ( text ) {
        Q_strncpyz( s_profileOverlay.statusLine, text, sizeof( s_profileOverlay.statusLine ) );
        s_profileOverlay.statusExpireTime = uis.realtime + PROFILE_OVERLAY_STATUS_TIMEOUT_MS;
    } else {
        s_profileOverlay.statusLine[0] = '\0';
        s_profileOverlay.statusExpireTime = 0;
    }
    if ( color ) {
        Vector4Copy( color, s_profileOverlay.statusColor );
    } else {
        Vector4Copy( statusNormalColor, s_profileOverlay.statusColor );
    }
}

static int UI_ProfileOverlay_RecentRank( const char *name ) {
    int i;

    if ( !name || !name[0] ) {
        return 9999;
    }

    for ( i = 0; i < 4; ++i ) {
        char cvarName[20];
        char cvarValue[PROFILE_MAX_NAME];

        Com_sprintf( cvarName, sizeof( cvarName ), "profile_recent%d", i + 1 );
        trap_Cvar_VariableStringBuffer( cvarName, cvarValue, sizeof( cvarValue ) );

        if ( cvarValue[0] && !Q_stricmp( cvarValue, name ) ) {
            return i;
        }
    }

    return 9999;
}

static void UI_ProfileOverlay_RememberRecent( const char *name ) {
    char recent[4][PROFILE_MAX_NAME];
    int i;
    int writeIndex = 1;

    if ( !name || !name[0] ) {
        return;
    }

    for ( i = 0; i < 4; ++i ) {
        char cvarName[20];

        Com_sprintf( cvarName, sizeof( cvarName ), "profile_recent%d", i + 1 );
        trap_Cvar_VariableStringBuffer( cvarName, recent[i], sizeof( recent[i] ) );
    }

    trap_Cvar_Set( "profile_recent1", name );

    for ( i = 0; i < 4 && writeIndex < 4; ++i ) {
        char cvarName[20];

        if ( !recent[i][0] || !Q_stricmp( recent[i], name ) ) {
            continue;
        }

        Com_sprintf( cvarName, sizeof( cvarName ), "profile_recent%d", writeIndex + 1 );
        trap_Cvar_Set( cvarName, recent[i] );
        writeIndex++;
    }

    while ( writeIndex < 4 ) {
        char cvarName[20];

        Com_sprintf( cvarName, sizeof( cvarName ), "profile_recent%d", writeIndex + 1 );
        trap_Cvar_Set( cvarName, "" );
        writeIndex++;
    }
}

static void UI_ProfileOverlay_TrimName( char *name ) {
    char *start;
    char *end;

    if ( !name ) {
        return;
    }

    start = name;
    while ( *start && Q_IsColorString( start ) ) {
        start += 2;
    }

    while ( *start == ' ' || *start == '\t' ) {
        start++;
    }

    if ( start != name ) {
        memmove( name, start, strlen( start ) + 1 );
    }

    end = name + strlen( name );
    while ( end > name && ( end[-1] == ' ' || end[-1] == '\t' ) ) {
        *--end = '\0';
    }
}

static void UI_ProfileOverlay_NormalizeName( const char *in, char *out, size_t outSize ) {
    const char *cursor;
    size_t outIndex = 0;
    qboolean sawNonWhitespace = qfalse;
    qboolean pendingSpace = qfalse;

    if ( !out || outSize == 0 ) {
        return;
    }

    out[0] = '\0';
    if ( !in || !in[0] ) {
        return;
    }

    cursor = in;

    while ( *cursor && outIndex + 1 < outSize ) {
        unsigned char ch;

        if ( Q_IsColorString( cursor ) ) {
            cursor += 2;
            continue;
        }

        ch = (unsigned char)*cursor;
        if ( isspace( ch ) ) {
            if ( sawNonWhitespace ) {
                pendingSpace = qtrue;
            }
            cursor++;
            continue;
        }

        if ( pendingSpace && outIndex > 0 && outIndex + 1 < outSize ) {
            out[outIndex++] = ' ';
        }

        out[outIndex++] = (char)tolower( ch );
        sawNonWhitespace = qtrue;
        pendingSpace = qfalse;
        cursor++;
    }

    out[outIndex] = '\0';
}

static qboolean UI_Profile_NameIsValid( const char *name, char *error, int errorSize ) {
    int length;
    int i;

    if ( !name ) {
        if ( error && errorSize > 0 ) {
            Q_strncpyz( error, "Invalid profile name", errorSize );
        }
        return qfalse;
    }

    length = strlen( name );
    if ( length <= 0 ) {
        if ( error && errorSize > 0 ) {
            Q_strncpyz( error, "Name cannot be empty", errorSize );
        }
        return qfalse;
    }

    if ( length >= PROFILE_MAX_NAME ) {
        if ( error && errorSize > 0 ) {
            Q_strncpyz( error, "Name is too long", errorSize );
        }
        return qfalse;
    }

    for ( i = 0; i < length; ++i ) {
        char c = name[i];
        if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) ) {
            continue;
        }
        if ( c == '_' || c == '-' ) {
            continue;
        }
        if ( error && errorSize > 0 ) {
            Q_strncpyz( error, "Use letters, numbers, '-' or '_' only", errorSize );
        }
        return qfalse;
    }

    return qtrue;
}

static double UI_Profile_ParseDouble( const char *buffer, const char *key, double defaultValue ) {
    char pattern[64];
    const char *cursor;

    Com_sprintf( pattern, sizeof( pattern ), "\"%s\"", key );
    cursor = strstr( buffer, pattern );
    if ( !cursor ) {
        return defaultValue;
    }

    cursor = strchr( cursor, ':' );
    if ( !cursor ) {
        return defaultValue;
    }

    cursor++;
    while ( *cursor == ' ' || *cursor == '\t' ) {
        cursor++;
    }

    return atof( cursor );
}

static int UI_Profile_ParseInt( const char *buffer, const char *key, int defaultValue ) {
    char pattern[64];
    const char *cursor;

    Com_sprintf( pattern, sizeof( pattern ), "\"%s\"", key );
    cursor = strstr( buffer, pattern );
    if ( !cursor ) {
        return defaultValue;
    }

    cursor = strchr( cursor, ':' );
    if ( !cursor ) {
        return defaultValue;
    }

    cursor++;
    while ( *cursor == ' ' || *cursor == '\t' ) {
        cursor++;
    }

    return atoi( cursor );
}

static void UI_Profile_ParseString( const char *buffer, const char *key, char *out, int outSize, const char *defaultValue ) {
    char pattern[64];
    const char *cursor;
    const char *start;
    int length;

    if ( !out || outSize <= 0 ) {
        return;
    }

    out[0] = '\0';
    if ( defaultValue ) {
        Q_strncpyz( out, defaultValue, outSize );
    }

    if ( !buffer || !key ) {
        return;
    }

    Com_sprintf( pattern, sizeof( pattern ), "\"%s\"", key );
    cursor = strstr( buffer, pattern );
    if ( !cursor ) {
        return;
    }

    cursor = strchr( cursor, ':' );
    if ( !cursor ) {
        return;
    }
    cursor++;

    while ( *cursor == ' ' || *cursor == '\t' ) {
        cursor++;
    }

    if ( *cursor != '"' ) {
        return;
    }

    cursor++;
    start = cursor;

    while ( *cursor && *cursor != '"' ) {
        if ( *cursor == '\\' && cursor[1] ) {
            cursor += 2;
            continue;
        }
        cursor++;
    }

    length = cursor - start;
    if ( length >= outSize ) {
        length = outSize - 1;
    }

    Com_Memcpy( out, start, length );
    out[length] = '\0';

    // unescape in-place
    {
        char *dst = out;
        char *src = out;

        while ( *src ) {
            if ( *src == '\\' && src[1] ) {
                src++;
            }
            *dst++ = *src++;
        }
        *dst = '\0';
    }
}

static void UI_Profile_FormatJsonString( char *out, int outSize, const char *value ) {
    const char *src;
    char *dst;

    if ( !out || outSize <= 0 ) {
        return;
    }

    if ( !value ) {
        value = "";
    }

    dst = out;
    src = value;

    while ( *src && ( dst - out ) < outSize - 1 ) {
        if ( (*src == '"' || *src == '\\') && ( dst - out ) < outSize - 2 ) {
            *dst++ = '\\';
        }

        if ( ( dst - out ) >= outSize - 1 ) {
            break;
        }

        *dst++ = *src++;
    }

    *dst = '\0';
}

/*
=================
Avatar presets

Pictures shipped in gfx/avatars/preset/. Profiles that still point at the
retired driver_01..09 set are moved to the new set when they are read.
=================
*/
const uiAvatarPreset_t uiAvatarPresets[] = {
	{ "gfx/avatars/preset/helmet_13", "Helmet 13" },
	{ "gfx/avatars/preset/helmet_07", "Helmet 07" },
	{ "gfx/avatars/preset/helmet_27", "Helmet 27" },
	{ "gfx/avatars/preset/helmet_44", "Helmet 44" },
	{ "gfx/avatars/preset/helmet_88", "Helmet 88" },
	{ "gfx/avatars/preset/helmet_01", "Helmet 01" },
	{ "gfx/avatars/preset/steering", "Steering wheel" },
	{ "gfx/avatars/preset/flags", "Checkered flags" },
	{ "gfx/avatars/preset/tyre", "Tyre" },
	{ "gfx/avatars/preset/shifter", "Shifter" },
	{ "gfx/avatars/preset/tacho", "Tachometer" },
	{ "gfx/avatars/preset/rocket", "Rocket" }
};
const int uiAvatarPresetCount = sizeof( uiAvatarPresets ) / sizeof( uiAvatarPresets[0] );

int UI_AvatarPresetIndex( const char *path ) {
	char clean[MAX_QPATH];
	int i;

	if ( !path || !path[0] ) {
		return -1;
	}
	COM_StripExtension( path, clean, sizeof( clean ) );
	for ( i = 0; i < uiAvatarPresetCount; i++ ) {
		if ( !Q_stricmp( clean, uiAvatarPresets[i].path ) ) {
			return i;
		}
	}
	return -1;
}

static void UI_Profile_MigrateAvatar( char *avatar, int size ) {
	static const char legacy[] = "gfx/avatars/preset/driver_";
	int n;

	if ( Q_stricmpn( avatar, legacy, sizeof( legacy ) - 1 ) ) {
		return;
	}
	n = atoi( avatar + sizeof( legacy ) - 1 );
	if ( n < 1 ) {
		n = 1;
	}
	Q_strncpyz( avatar, uiAvatarPresets[( n - 1 ) % uiAvatarPresetCount].path, size );
}

/*
Secret skins unlock with every second profile rank. The skin files carry the
same name on every car (models/players/<car>/<skin>.skin), so one table covers
all vehicles. The lock lives in the UI only: it keeps the paints as a reward,
it is not a copy protection.
*/
#define GARAGE_UNLOCK_ENTRY( id, name, rank ) { id, name, rank },
const uiSecretSkin_t uiSecretSkins[] = {
	GARAGE_SKIN_UNLOCKS( GARAGE_UNLOCK_ENTRY )
};
const int uiSecretSkinCount = sizeof( uiSecretSkins ) / sizeof( uiSecretSkins[0] );

int UI_SecretSkinIndex( const char *skin ) {
	char clean[MAX_QPATH];
	const char *slash;
	int i;

	if ( !skin || !skin[0] ) {
		return -1;
	}
	slash = strrchr( skin, '/' );
	COM_StripExtension( slash ? slash + 1 : skin, clean, sizeof( clean ) );
	for ( i = 0; i < uiSecretSkinCount; i++ ) {
		if ( !Q_stricmp( clean, uiSecretSkins[i].skin ) ) {
			return i;
		}
	}
	return -1;
}

const char *UI_Profile_RankName( int index ) {
	if ( index < 0 ) {
		index = 0;
	}
	if ( index >= (int)UI_PROFILE_RANK_COUNT ) {
		index = UI_PROFILE_RANK_COUNT - 1;
	}
	return s_uiProfileRanks[index].name;
}

/* the name in a developer unlock the client checked (cl_devunlock.c), or "" */
const char *UI_DevUnlock( void ) {
	static char name[64];
	trap_Cvar_VariableStringBuffer( "cl_devUnlock", name, sizeof( name ) );
	return name;
}

int UI_Profile_UnlockedRank( void ) {
	const profile_info_t *info;
	const profile_stats_t *stats;
	profile_rank_t rank;
	int best;

	if ( !UI_Profile_HasActiveProfile() ) {
		return -1;
	}
	if ( UI_DevUnlock()[0] ) {
		return (int)UI_PROFILE_RANK_COUNT - 1;
	}
	best = 0;
	info = UI_Profile_GetActiveInfo();
	if ( info && info->highestRank > best ) {
		best = info->highestRank;
	}
	stats = UI_Profile_GetActiveStats();
	if ( stats && UI_Profile_GetRank( stats, &rank ) && rank.index > best ) {
		best = rank.index;
	}
	return best;
}

qboolean UI_SkinUnlocked( const char *skin ) {
	int idx;

	idx = UI_SecretSkinIndex( skin );
	if ( idx < 0 ) {
		return qtrue;
	}
	return (qboolean)( UI_Profile_UnlockedRank() >= uiSecretSkins[idx].rank );
}

/*
Secret cars unlock with the odd profile ranks, between the secret paints, in
order from the oldest to the newest car. Like the paints, the lock lives in
the UI only: bots and servers can use every car.
*/
const uiSecretCar_t uiSecretCars[] = {
	GARAGE_CAR_UNLOCKS( GARAGE_UNLOCK_ENTRY )
};
#undef GARAGE_UNLOCK_ENTRY
const int uiSecretCarCount = sizeof( uiSecretCars ) / sizeof( uiSecretCars[0] );

int UI_SecretCarIndex( const char *model ) {
	char car[MAX_QPATH];
	char *slash;
	int i;

	if ( !model || !model[0] ) {
		return -1;
	}
	Q_strncpyz( car, model, sizeof( car ) );
	slash = strchr( car, '/' );
	if ( slash ) {
		*slash = '\0';
	}
	for ( i = 0; i < uiSecretCarCount; i++ ) {
		if ( !Q_stricmp( car, uiSecretCars[i].car ) ) {
			return i;
		}
	}
	return -1;
}

/*
The Paintshop and the rims (garage_unlocks.h): rank 0 is open to everyone,
also without a profile.
*/
qboolean UI_RankUnlocked( int rank ) {
	return (qboolean)( rank <= 0 || UI_Profile_UnlockedRank() >= rank );
}

int UI_RimDesignRank( const char *design ) {
#define GARAGE_RIM_ENTRY( key, rank ) if ( design && !Q_stricmp( design, key ) ) return rank;
	GARAGE_RIM_UNLOCKS( GARAGE_RIM_ENTRY )
#undef GARAGE_RIM_ENTRY
	return 0;
}

int UI_RimFinishRank( int finish ) {
	return finish == RALLY_FINISH_MATTE ? GARAGE_RANK_RIM_MATTE : finish == RALLY_FINISH_BRUSHED ? GARAGE_RANK_RIM_BRUSHED :
	       finish == RALLY_FINISH_CHROME ? GARAGE_RANK_RIM_CHROME : 0;
}

int UI_PaintFinishRank( int finish ) {
	return finish == PAINTSHOP_FINISH_METALLIC ? GARAGE_RANK_PAINT_METALLIC :
	       finish == PAINTSHOP_FINISH_PEARL ? GARAGE_RANK_PAINT_PEARL : 0;
}

/* drops from a rim what the profile has not unlocked: the design falls back
 * to the default rim, finish, lip, caliper and size to the factory ones;
 * returns what it dropped first ("Matte rims unlock", for "... at <rank>."),
 * NULL when all is open */
const char *UI_UnlockRim( rallyRim_t *rim, int *rank ) {
	const char *dropped = NULL;
	int need = 0;
#define UI_UNLOCK_DROP( locked, r, label, reset ) \
	if ( !UI_RankUnlocked( r ) && ( locked ) ) { if ( !dropped ) { dropped = label; need = r; } reset; }
	UI_UNLOCK_DROP( qtrue, UI_RimDesignRank( rim->design ), "This rim unlocks", Q_strncpyz( rim->design, RALLY_DEFAULT_RIM3D, sizeof( rim->design ) ) )
	UI_UNLOCK_DROP( qtrue, UI_RimFinishRank( rim->finish ), va( "%s rims unlock", Rally_FinishName( rim->finish ) ), rim->finish = RALLY_FINISH_GLOSS )
	UI_UNLOCK_DROP( rim->caliper >= 0, GARAGE_RANK_CALIPER_COLOR, "Caliper colors unlock", rim->caliper = -1 )
	UI_UNLOCK_DROP( rim->lip >= 0, GARAGE_RANK_LIP_COLOR, "Lip colors unlock", rim->lip = -1 )
	UI_UNLOCK_DROP( rim->size != 0, GARAGE_RANK_WHEEL_SIZE, "Other wheel sizes unlock", rim->size = 0 )
#undef UI_UNLOCK_DROP
	if ( rank ) *rank = need;
	return dropped;
}

/* the same for a rim string; qtrue when it changed */
qboolean UI_UnlockRimString( const char *in, char *out, int outSize ) {
	rallyRim_t rim;
	char was[MAX_QPATH];

	Q_strncpyz( was, in, sizeof( was ) );
	Rally_ParseRimEx( was, &rim );
	if ( !UI_UnlockRim( &rim, NULL ) ) {
		Q_strncpyz( out, was, outSize );
		return qfalse;
	}
	Rally_ComposeRimEx( &rim, out, outSize );
	return qtrue;
}

qboolean UI_CarUnlocked( const char *model ) {
	int idx;

	idx = UI_SecretCarIndex( model );
	if ( idx < 0 ) {
		return qtrue;
	}
	return (qboolean)( UI_Profile_UnlockedRank() >= uiSecretCars[idx].rank );
}

/*
The paint a car starts with: DEFAULT_SKIN where the car has it, otherwise its
own default (the Bountyhunter has no red paint) or the first regular paint.
*/
void UI_CarDefaultSkin( const char *car, char *out, int outSize ) {
	static const char *carDefaults[][2] = {
		{ "bountyhunter", "sheriff" }
	};
	char list[4096];
	char name[MAX_QPATH];
	char *p;
	fileHandle_t f;
	int i, n, len;

	Q_strncpyz( out, DEFAULT_SKIN, outSize );
	if ( !car || !car[0] ) {
		return;
	}
	len = trap_FS_FOpenFile( va( "models/players/%s/%s.skin", car, DEFAULT_SKIN ), &f, FS_READ );
	if ( f ) {
		trap_FS_FCloseFile( f );
	}
	if ( len > 0 ) {
		return;
	}
	for ( i = 0; i < (int)( sizeof( carDefaults ) / sizeof( carDefaults[0] ) ); i++ ) {
		if ( !Q_stricmp( car, carDefaults[i][0] ) ) {
			Q_strncpyz( out, carDefaults[i][1], outSize );
			return;
		}
	}
	n = trap_FS_GetFileList( va( "models/players/%s", car ), "skin", list, sizeof( list ) );
	for ( i = 0, p = list; i < n; i++, p += len + 1 ) {
		len = strlen( p );
		COM_StripExtension( p, name, sizeof( name ) );
		if ( name[0] && UI_SecretSkinIndex( name ) < 0 ) {
			Q_strncpyz( out, name, outSize );
			return;
		}
	}
}

/*
A locked secret car in the model cvars falls back to the default car, a
locked secret paint to the car's default paint.
*/
void UI_EnforceSkinLocks( void ) {
	static const char *names[] = { "model", "headmodel", "team_model", "team_headmodel" };
	char value[MAX_QPATH];
	char fixed[MAX_QPATH];
	char skin[MAX_QPATH];
	char *slash;
	int i;

	if ( !UI_Profile_HasActiveProfile() ) {
		return;
	}
	/* the rims: a locked design, finish, colour or size goes back to the factory one */
	trap_Cvar_VariableStringBuffer( "rim", value, sizeof( value ) );
	if ( UI_UnlockRimString( value, fixed, sizeof( fixed ) ) ) {
		trap_Cvar_Set( "rim", fixed );
	}
	for ( i = 0; i < (int)( sizeof( names ) / sizeof( names[0] ) ); i++ ) {
		trap_Cvar_VariableStringBuffer( names[i], value, sizeof( value ) );
		if ( !UI_CarUnlocked( value ) ) {
			Com_sprintf( fixed, sizeof( fixed ), "%s/%s", DEFAULT_MODEL, DEFAULT_SKIN );
			trap_Cvar_Set( names[i], fixed );
			continue;
		}
		if ( UI_SkinUnlocked( value ) ) {
			continue;
		}
		slash = strchr( value, '/' );
		if ( slash ) {
			*slash = '\0';
		}
		UI_CarDefaultSkin( value, skin, sizeof( skin ) );
		Com_sprintf( fixed, sizeof( fixed ), "%s/%s", value, skin );
		trap_Cvar_Set( names[i], fixed );
	}
}

qboolean UI_Profile_ReadData( const char *name, profile_info_t *outInfo, profile_stats_t *outStats ) {
    fileHandle_t file;
    char path[MAX_QPATH];
    static char buffer[PROFILE_JSON_MAX];
    int length;
    int format;

    if ( !name || !name[0] ) {
        return qfalse;
    }

    Com_sprintf( path, sizeof( path ), "profiles/%s.json", name );
    length = trap_FS_FOpenFile( path, &file, FS_READ );
    if ( length <= 0 ) {
        if ( file ) {
            trap_FS_FCloseFile( file );
        }
        return qfalse;
    }

    if ( length >= (int)sizeof( buffer ) ) {
        trap_FS_FCloseFile( file );
        return qfalse;
    }

    trap_FS_Read( buffer, length, file );
    buffer[length] = '\0';
    trap_FS_FCloseFile( file );
    format = Profile_FormatClassify( buffer );
    if ( format < 0 ) return qfalse;

        if ( outStats ) {
        Com_Memset( outStats, 0, sizeof( *outStats ) );
        if ( format == PROFILE_FILE_VERSION ) {
        /* ── General ──────────────────────────────────────────────────── */
            outStats->distanceKm          = UI_Profile_ParseDouble( buffer, "distanceKm", 0.0 );
            outStats->fuelUsed            = UI_Profile_ParseDouble( buffer, "fuelUsed", 0.0 );
            outStats->bestLapMs           = UI_Profile_ParseInt( buffer, "bestLapMs", 0 );
            outStats->kills               = UI_Profile_ParseInt( buffer, "kills", 0 );
            outStats->deaths              = UI_Profile_ParseInt( buffer, "deaths", 0 );
            outStats->wins                = UI_Profile_ParseInt( buffer, "wins", 0 );
            outStats->playerScore         = UI_Profile_ParseInt( buffer, "playerScore", 0 );
            outStats->sprintWins          = UI_Profile_ParseInt( buffer, "sprintWins", 0 );
            outStats->losses              = UI_Profile_ParseInt( buffer, "losses", 0 );
            outStats->flagCaptures        = UI_Profile_ParseInt( buffer, "flagCaptures", 0 );
            outStats->flagAssists         = UI_Profile_ParseInt( buffer, "flagAssists", 0 );
            outStats->accuracyAwards      = UI_Profile_ParseInt( buffer, "accuracyAwards", 0 );
            outStats->excellentAwards     = UI_Profile_ParseInt( buffer, "excellentAwards", 0 );
            outStats->impressiveAwards    = UI_Profile_ParseInt( buffer, "impressiveAwards", 0 );
            outStats->perfectAwards       = UI_Profile_ParseInt( buffer, "perfectAwards", 0 );
            outStats->topSpeedKph         = UI_Profile_ParseDouble( buffer, "topSpeedKph", 0.0 );
            outStats->damageDealt         = UI_Profile_ParseInt( buffer, "damageDealt", 0 );
            outStats->damageTaken         = UI_Profile_ParseInt( buffer, "damageTaken", 0 );
            UI_Profile_ParseString( buffer, "mostUsedVehicle", outStats->mostUsedVehicle, sizeof( outStats->mostUsedVehicle ), "" );
            outStats->mostUsedVehicleTimeMs = UI_Profile_ParseInt( buffer, "mostUsedVehicleTimeMs", 0 );
            outStats->gamesPlayed         = UI_Profile_ParseInt( buffer, "gamesPlayed", 0 );
        /* ── GT_RACING ──────────────────────────────────────────────── */
            outStats->racingWins          = UI_Profile_ParseInt( buffer, "racingWins", 0 );
            outStats->racingPodiums       = UI_Profile_ParseInt( buffer, "racingPodiums", 0 );
            outStats->racingCompleted     = UI_Profile_ParseInt( buffer, "racingCompleted", 0 );
            outStats->racingTotalMs       = UI_Profile_ParseInt( buffer, "racingTotalMs", 0 );
        /* ── GT_RACING_DM ────────────────────────────────────────────── */
            outStats->racingDmWins        = UI_Profile_ParseInt( buffer, "racingDmWins", 0 );
            outStats->racingDmPodiums     = UI_Profile_ParseInt( buffer, "racingDmPodiums", 0 );
            outStats->racingDmCompleted   = UI_Profile_ParseInt( buffer, "racingDmCompleted", 0 );
            outStats->racingDmTotalMs     = UI_Profile_ParseInt( buffer, "racingDmTotalMs", 0 );
            /* Older profiles counted only lost races as completed; add the wins once.
             * UI_Profile_WriteFile stores the revision, so this runs a single time. */
            if ( UI_Profile_ParseInt( buffer, "statsRevision", 0 ) < PROFILE_STATS_REVISION ) {
                outStats->racingCompleted   += outStats->racingWins;
                outStats->racingDmCompleted += outStats->racingDmWins;
            }
        /* ── GT_SPRINT ───────────────────────────────────────────────── */
            outStats->sprintCompleted     = UI_Profile_ParseInt( buffer, "sprintCompleted", 0 );
            outStats->sprintBestMs        = UI_Profile_ParseInt( buffer, "sprintBestMs", 0 );
            outStats->dragWins = UI_Profile_ParseInt( buffer, "dragWins", 0 );
            outStats->dragCompleted = UI_Profile_ParseInt( buffer, "dragCompleted", 0 );
            outStats->dragBestMs = UI_Profile_ParseInt( buffer, "dragBestMs", 0 );
            outStats->dragBestReactionMs = UI_Profile_ParseInt( buffer, "dragBestReactionMs", 0 );
            outStats->dragBestElapsedMs = UI_Profile_ParseInt( buffer, "dragBestElapsedMs", 0 );
        /* ── GT_ELIMINATION ──────────────────────────────────────────── */
            outStats->eliminationWins              = UI_Profile_ParseInt( buffer, "eliminationWins", 0 );
            outStats->eliminationCompleted         = UI_Profile_ParseInt( buffer, "eliminationCompleted", 0 );
            outStats->eliminationTotalRoundsLasted = UI_Profile_ParseInt( buffer, "eliminationTotalRoundsLasted", 0 );
        /* ── GT_LCS ──────────────────────────────────────────────────── */
            outStats->lcsWins             = UI_Profile_ParseInt( buffer, "lcsWins", 0 );
            outStats->lcsCompleted        = UI_Profile_ParseInt( buffer, "lcsCompleted", 0 );
            outStats->lcsTotalSurvivalMs  = UI_Profile_ParseInt( buffer, "lcsTotalSurvivalMs", 0 );
        /* ── GT_HOTPOTATO ────────────────────────────────────────────── */
            outStats->hotPotatoWins       = UI_Profile_ParseInt( buffer, "hotPotatoWins", 0 );
            outStats->hotPotatoCompleted  = UI_Profile_ParseInt( buffer, "hotPotatoCompleted", 0 );
            outStats->hotPotatoPasses     = UI_Profile_ParseInt( buffer, "hotPotatoPasses", 0 );
        /* ── GT_DERBY ─────────────────────────────────────────────────── */
            outStats->derbyWins           = UI_Profile_ParseInt( buffer, "derbyWins", 0 );
            outStats->derbyCompleted      = UI_Profile_ParseInt( buffer, "derbyCompleted", 0 );
            outStats->derbyKills          = UI_Profile_ParseInt( buffer, "derbyKills", 0 );
        /* ── GT_DEATHMATCH ───────────────────────────────────────────── */
            outStats->dmWins              = UI_Profile_ParseInt( buffer, "dmWins", 0 );
            outStats->dmCompleted         = UI_Profile_ParseInt( buffer, "dmCompleted", 0 );
            outStats->dmKills             = UI_Profile_ParseInt( buffer, "dmKills", 0 );
        /* ── GT_CTF ───────────────────────────────────────────────────── */
            outStats->ctfWins             = UI_Profile_ParseInt( buffer, "ctfWins", 0 );
            outStats->ctfCompleted        = UI_Profile_ParseInt( buffer, "ctfCompleted", 0 );
            outStats->ctfCaptures         = UI_Profile_ParseInt( buffer, "ctfCaptures", 0 );
        /* ── GT_CTF4 ──────────────────────────────────────────────────── */
            outStats->ctf4Wins            = UI_Profile_ParseInt( buffer, "ctf4Wins", 0 );
            outStats->ctf4Completed       = UI_Profile_ParseInt( buffer, "ctf4Completed", 0 );
            outStats->ctf4Captures        = UI_Profile_ParseInt( buffer, "ctf4Captures", 0 );
        /* ── GT_TEAM ──────────────────────────────────────────────────── */
            outStats->teamWins            = UI_Profile_ParseInt( buffer, "teamWins", 0 );
            outStats->teamCompleted       = UI_Profile_ParseInt( buffer, "teamCompleted", 0 );
            outStats->teamKills           = UI_Profile_ParseInt( buffer, "teamKills", 0 );
        /* ── GT_TEAM_RACING ───────────────────────────────────────────── */
            outStats->teamRacingWins      = UI_Profile_ParseInt( buffer, "teamRacingWins", 0 );
            outStats->teamRacingCompleted = UI_Profile_ParseInt( buffer, "teamRacingCompleted", 0 );
            outStats->teamRacingPodiums   = UI_Profile_ParseInt( buffer, "teamRacingPodiums", 0 );
        /* ── GT_TEAM_RACING_DM ────────────────────────────────────────── */
            outStats->teamRacingDmWins      = UI_Profile_ParseInt( buffer, "teamRacingDmWins", 0 );
            outStats->teamRacingDmCompleted = UI_Profile_ParseInt( buffer, "teamRacingDmCompleted", 0 );
            outStats->teamRacingDmPodiums   = UI_Profile_ParseInt( buffer, "teamRacingDmPodiums", 0 );
        /* ── GT_DOMINATION ────────────────────────────────────────────── */
            outStats->dominationWins          = UI_Profile_ParseInt( buffer, "dominationWins", 0 );
            outStats->dominationCompleted     = UI_Profile_ParseInt( buffer, "dominationCompleted", 0 );
            outStats->dominationZoneHoldMs    = UI_Profile_ParseInt( buffer, "dominationZoneHoldMs", 0 );
        /* ── GT_KOTH ──────────────────────────────────────────────────── */
            outStats->kothWins            = UI_Profile_ParseInt( buffer, "kothWins", 0 );
            outStats->kothCompleted       = UI_Profile_ParseInt( buffer, "kothCompleted", 0 );
            outStats->kothZoneHoldMs      = UI_Profile_ParseInt( buffer, "kothZoneHoldMs", 0 );
        /* ── GT_AUTOBALL ──────────────────────────────────────────────── */
            outStats->autoballWins        = UI_Profile_ParseInt( buffer, "autoballWins", 0 );
            outStats->autoballCompleted   = UI_Profile_ParseInt( buffer, "autoballCompleted", 0 );
            outStats->autoballGoals       = UI_Profile_ParseInt( buffer, "autoballGoals", 0 );
        /* ── v0.9 achievements ────────────────────────────────────────── */
            outStats->nosUsedMs           = UI_Profile_ParseInt( buffer, "nosUsedMs", 0 );
            outStats->schoolGoldMask      = UI_Profile_ParseInt( buffer, "schoolGoldMask", 0 ) & 0xff;
            outStats->ghostBeaten         = UI_Profile_ParseInt( buffer, "ghostBeaten", 0 );
        }
        }

    if ( outInfo ) {
        Com_Memset( outInfo, 0, sizeof( *outInfo ) );
        UI_Profile_ParseString( buffer, "uuid", outInfo->uuid, sizeof( outInfo->uuid ), "" );
        UI_Profile_ParseString( buffer, "name", outInfo->name, sizeof( outInfo->name ), name );
        UI_Profile_ParseString( buffer, "gender", outInfo->gender, sizeof( outInfo->gender ), "" );
        UI_Profile_ParseString( buffer, "birthDate", outInfo->birthDate, sizeof( outInfo->birthDate ), "" );
        UI_Profile_ParseString( buffer, "avatar", outInfo->avatar, sizeof( outInfo->avatar ), "" );
        UI_Profile_MigrateAvatar( outInfo->avatar, sizeof( outInfo->avatar ) );
        UI_Profile_ParseString( buffer, "country", outInfo->country, sizeof( outInfo->country ), "" );
        outInfo->currentRank = format == PROFILE_FILE_VERSION ? UI_Profile_ParseInt( buffer, "currentRank", 0 ) : 0;
        outInfo->highestRank = format == PROFILE_FILE_VERSION ? UI_Profile_ParseInt( buffer, "highestRank", 0 ) : 0;
        UI_Profile_ParseFavoriteCars( buffer, outInfo );
    }

    if ( format == 0 && outInfo && outStats && UI_Profile_IsValidUUID( outInfo->uuid ) ) {
        if ( !UI_Profile_WriteFile( name, outInfo, outStats ) ) return qfalse;
        trap_Print( va( "Profile '%s': identity retained, old progress reset for v0.8.\n", name ) );
    }
    return qtrue;
}

qboolean UI_Profile_WriteFile( const char *name, const profile_info_t *info, const profile_stats_t *stats ) {
    fileHandle_t file;
    char path[MAX_QPATH];
    static char buffer[PROFILE_JSON_MAX];
    static char existing[PROFILE_JSON_MAX];
    static char vehicles[PROFILE_JSON_MAX];
    int existingLength;
    char gender[PROFILE_MAX_GENDER * 2];
    char birthDate[PROFILE_MAX_BIRTHDATE * 2];
    char avatar[PROFILE_MAX_AVATAR * 2];
    char country[PROFILE_MAX_COUNTRY * 2];
    char favoriteCarsJson[4096];
    char favoriteField[PROFILE_MAX_FAVORITE_FIELD * 2];
    char uuid[PROFILE_MAX_UUID];
    profile_stats_t zeroStats;
    profile_info_t emptyInfo;
    int length;
    int written;
    int favoriteIndex;

    if ( !name || !name[0] ) {
        return qfalse;
    }

    Com_sprintf( path, sizeof( path ), "profiles/%s.json", name );
    Q_strncpyz( vehicles, "[]", sizeof( vehicles ) );
    existingLength = trap_FS_FOpenFile( path, &file, FS_READ );
    if ( existingLength > 0 ) {
        if ( existingLength >= sizeof(existing) ) { trap_FS_FCloseFile(file); return qfalse; }
        trap_FS_Read(existing, existingLength, file); existing[existingLength]=0;
        trap_FS_FCloseFile(file);
        if ( Profile_FormatClassify(existing) < 0 ) return qfalse;
        if ( Profile_FormatClassify(existing) == PROFILE_FILE_VERSION &&
             !Profile_FormatVehicles(existing,vehicles,sizeof(vehicles)) ) return qfalse;
    } else if ( file ) trap_FS_FCloseFile(file);


    if ( !info ) {
        Com_Memset( &emptyInfo, 0, sizeof( emptyInfo ) );
        info = &emptyInfo;
    }

    if ( !stats ) {
        Com_Memset( &zeroStats, 0, sizeof( zeroStats ) );
        stats = &zeroStats;
    }

    uuid[0] = '\0';
    if ( info ) {
        Q_strncpyz( uuid, info->uuid, sizeof( uuid ) );
    }
    if ( !UI_Profile_IsValidUUID( uuid ) &&
         !UI_Profile_GetArchivedUUID( uuid, sizeof( uuid ) ) ) {
        trap_Print( va( "Q3Rally Profile: refusing to write '%s' without a valid UUID\n", name ) );
        return qfalse;
    }

    UI_Profile_FormatJsonString( gender, sizeof( gender ), info->gender );
    UI_Profile_FormatJsonString( birthDate, sizeof( birthDate ), info->birthDate );
    UI_Profile_FormatJsonString( avatar, sizeof( avatar ), info->avatar );
    UI_Profile_FormatJsonString( country, sizeof( country ), info->country );

    length = 0;
    written = Com_sprintf( favoriteCarsJson + length, sizeof( favoriteCarsJson ) - length, "[\n" );
        if ( written < 0 || length + written >= (int)sizeof(favoriteCarsJson) ) return qfalse;
        length += written;
    for ( favoriteIndex = 0; favoriteIndex < PROFILE_MAX_FAVORITE_CARS; ++favoriteIndex ) {
        if ( favoriteIndex > 0 ) {
            written = Com_sprintf( favoriteCarsJson + length, sizeof( favoriteCarsJson ) - length, ",\n" );
        if ( written < 0 || length + written >= (int)sizeof(favoriteCarsJson) ) return qfalse;
        length += written;
        }

        UI_Profile_FormatJsonString( favoriteField, sizeof( favoriteField ), info->favoriteCars[favoriteIndex].model );
        written = Com_sprintf( favoriteCarsJson + length, sizeof( favoriteCarsJson ) - length,
                               "\t\t\t{\"model\": \"%s\", ", favoriteField );
        if ( written < 0 || length + written >= (int)sizeof(favoriteCarsJson) ) return qfalse;
        length += written;

        UI_Profile_FormatJsonString( favoriteField, sizeof( favoriteField ), info->favoriteCars[favoriteIndex].skin );
        written = Com_sprintf( favoriteCarsJson + length, sizeof( favoriteCarsJson ) - length,
                               "\"skin\": \"%s\", ", favoriteField );
        if ( written < 0 || length + written >= (int)sizeof(favoriteCarsJson) ) return qfalse;
        length += written;

        UI_Profile_FormatJsonString( favoriteField, sizeof( favoriteField ), info->favoriteCars[favoriteIndex].rim );
        written = Com_sprintf( favoriteCarsJson + length, sizeof( favoriteCarsJson ) - length,
                               "\"rim\": \"%s\", ", favoriteField );
        if ( written < 0 || length + written >= (int)sizeof(favoriteCarsJson) ) return qfalse;
        length += written;

        UI_Profile_FormatJsonString( favoriteField, sizeof( favoriteField ), info->favoriteCars[favoriteIndex].head );
        written = Com_sprintf( favoriteCarsJson + length, sizeof( favoriteCarsJson ) - length,
                               "\"head\": \"%s\"%s", favoriteField,
                               info->favoriteCars[favoriteIndex].plate[0] ? ", " : "}" );
        if ( written < 0 || length + written >= (int)sizeof(favoriteCarsJson) ) return qfalse;
        length += written;
        if ( info->favoriteCars[favoriteIndex].plate[0] ) {
            UI_Profile_FormatJsonString( favoriteField, sizeof( favoriteField ), info->favoriteCars[favoriteIndex].plate );
            written = Com_sprintf( favoriteCarsJson + length, sizeof( favoriteCarsJson ) - length,
                                   "\"plate\": \"%s\"}", favoriteField );
            if ( written < 0 || length + written >= (int)sizeof(favoriteCarsJson) ) return qfalse;
            length += written;
        }
    }
    Com_sprintf( favoriteCarsJson + length, sizeof( favoriteCarsJson ) - length, "\n\t\t]" );

    /* Build the JSON in small Com_sprintf chunks so the Q3ASM argument
     * stack (256-byte limit) is never exceeded.  Each call has at most
     * 8 arguments.  We accumulate into buffer[] and track the offset. */
    {
        int off = 0;
        char tmp[128];

        off = Profile_FormatPrefix( buffer, sizeof(buffer), uuid,
            info->name[0] ? info->name : name, info, favoriteCarsJson );
        if ( off < 0 ) return qfalse;

        /* General */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"distanceKm\": %.6f,\n\t\t\"fuelUsed\": %.3f,\n\t\t\"bestLapMs\": %d,\n",
            stats->distanceKm, stats->fuelUsed, stats->bestLapMs );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"kills\": %d,\n\t\t\"deaths\": %d,\n\t\t\"wins\": %d,\n\t\t\"playerScore\": %d,\n",
            stats->kills, stats->deaths, stats->wins, stats->playerScore );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"sprintWins\": %d,\n\t\t\"losses\": %d,\n\t\t\"flagCaptures\": %d,\n\t\t\"flagAssists\": %d,\n",
            stats->sprintWins, stats->losses, stats->flagCaptures, stats->flagAssists );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"accuracyAwards\": %d,\n\t\t\"excellentAwards\": %d,\n\t\t\"impressiveAwards\": %d,\n\t\t\"perfectAwards\": %d,\n",
            stats->accuracyAwards, stats->excellentAwards, stats->impressiveAwards, stats->perfectAwards );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"topSpeedKph\": %.2f,\n\t\t\"damageDealt\": %d,\n\t\t\"damageTaken\": %d,\n",
            stats->topSpeedKph, stats->damageDealt, stats->damageTaken );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"mostUsedVehicle\": \"%s\",\n\t\t\"mostUsedVehicleTimeMs\": %d,\n\t\t\"gamesPlayed\": %d,\n",
            stats->mostUsedVehicle, stats->mostUsedVehicleTimeMs, stats->gamesPlayed );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"statsRevision\": %d,\n", PROFILE_STATS_REVISION );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_RACING */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"racingWins\": %d,\n\t\t\"racingPodiums\": %d,\n\t\t\"racingCompleted\": %d,\n\t\t\"racingTotalMs\": %d,\n",
            stats->racingWins, stats->racingPodiums, stats->racingCompleted, stats->racingTotalMs );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_RACING_DM */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"racingDmWins\": %d,\n\t\t\"racingDmPodiums\": %d,\n\t\t\"racingDmCompleted\": %d,\n\t\t\"racingDmTotalMs\": %d,\n",
            stats->racingDmWins, stats->racingDmPodiums, stats->racingDmCompleted, stats->racingDmTotalMs );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_SPRINT */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"sprintCompleted\": %d,\n\t\t\"sprintBestMs\": %d,\n",
            stats->sprintCompleted, stats->sprintBestMs );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_DRAG */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"dragWins\": %d,\n\t\t\"dragCompleted\": %d,\n"
            "\t\t\"dragBestMs\": %d,\n\t\t\"dragBestReactionMs\": %d,\n"
            "\t\t\"dragBestElapsedMs\": %d,\n",
            stats->dragWins, stats->dragCompleted, stats->dragBestMs,
            stats->dragBestReactionMs, stats->dragBestElapsedMs );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_ELIMINATION */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"eliminationWins\": %d,\n\t\t\"eliminationCompleted\": %d,\n\t\t\"eliminationTotalRoundsLasted\": %d,\n",
            stats->eliminationWins, stats->eliminationCompleted, stats->eliminationTotalRoundsLasted );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_LCS */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"lcsWins\": %d,\n\t\t\"lcsCompleted\": %d,\n\t\t\"lcsTotalSurvivalMs\": %d,\n",
            stats->lcsWins, stats->lcsCompleted, stats->lcsTotalSurvivalMs );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_HOTPOTATO */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"hotPotatoWins\": %d,\n\t\t\"hotPotatoCompleted\": %d,\n\t\t\"hotPotatoPasses\": %d,\n",
            stats->hotPotatoWins, stats->hotPotatoCompleted, stats->hotPotatoPasses );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_DERBY */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"derbyWins\": %d,\n\t\t\"derbyCompleted\": %d,\n\t\t\"derbyKills\": %d,\n",
            stats->derbyWins, stats->derbyCompleted, stats->derbyKills );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_DEATHMATCH */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"dmWins\": %d,\n\t\t\"dmCompleted\": %d,\n\t\t\"dmKills\": %d,\n",
            stats->dmWins, stats->dmCompleted, stats->dmKills );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_CTF */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"ctfWins\": %d,\n\t\t\"ctfCompleted\": %d,\n\t\t\"ctfCaptures\": %d,\n",
            stats->ctfWins, stats->ctfCompleted, stats->ctfCaptures );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_CTF4 */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"ctf4Wins\": %d,\n\t\t\"ctf4Completed\": %d,\n\t\t\"ctf4Captures\": %d,\n",
            stats->ctf4Wins, stats->ctf4Completed, stats->ctf4Captures );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_TEAM */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"teamWins\": %d,\n\t\t\"teamCompleted\": %d,\n\t\t\"teamKills\": %d,\n",
            stats->teamWins, stats->teamCompleted, stats->teamKills );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_TEAM_RACING */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"teamRacingWins\": %d,\n\t\t\"teamRacingCompleted\": %d,\n\t\t\"teamRacingPodiums\": %d,\n",
            stats->teamRacingWins, stats->teamRacingCompleted, stats->teamRacingPodiums );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_TEAM_RACING_DM */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"teamRacingDmWins\": %d,\n\t\t\"teamRacingDmCompleted\": %d,\n\t\t\"teamRacingDmPodiums\": %d,\n",
            stats->teamRacingDmWins, stats->teamRacingDmCompleted, stats->teamRacingDmPodiums );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_DOMINATION */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"dominationWins\": %d,\n\t\t\"dominationCompleted\": %d,\n\t\t\"dominationZoneHoldMs\": %d,\n",
            stats->dominationWins, stats->dominationCompleted, stats->dominationZoneHoldMs );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_KOTH */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"kothWins\": %d,\n\t\t\"kothCompleted\": %d,\n\t\t\"kothZoneHoldMs\": %d,\n",
            stats->kothWins, stats->kothCompleted, stats->kothZoneHoldMs );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* GT_AUTOBALL */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"autoballWins\": %d,\n\t\t\"autoballCompleted\": %d,\n\t\t\"autoballGoals\": %d,\n",
            stats->autoballWins, stats->autoballCompleted, stats->autoballGoals );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        /* v0.9 achievements */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off,
            "\t\t\"nosUsedMs\": %d,\n\t\t\"schoolGoldMask\": %d,\n\t\t\"ghostBeaten\": %d,\n",
            stats->nosUsedMs, stats->schoolGoldMask, stats->ghostBeaten );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;

        written = Com_sprintf( buffer + off, sizeof(buffer) - off, "\t\t\"vehicles\": %s\n", vehicles );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;
        /* Close stats, progress and root object. */
        written = Com_sprintf( buffer + off, sizeof(buffer) - off, "\t}\n\t}\n}\n" );
        if ( written < 0 || off + written >= (int)sizeof(buffer) ) return qfalse;
        off += written;
        length = off;
        (void)tmp; /* suppress unused warning */
    }

    if ( length <= 0 || length >= sizeof(buffer) || Profile_FormatClassify(buffer) != PROFILE_FILE_VERSION ) return qfalse;
    trap_FS_FOpenFile( path, &file, FS_WRITE );
    if ( file <= 0 ) {
        return qfalse;
    }

    trap_FS_Write( buffer, length, file );
    trap_FS_FCloseFile( file );
    return qtrue;
}

qboolean UI_Profile_WriteDefaultFile( const char *name ) {
    profile_info_t  info;
    profile_stats_t stats;
    /* UUID generation for the UI side.
     *
     * We cannot call Com_RandomBytes here — the UI VM does not have access
     * to it. Instead we seed rand() from trap_Milliseconds() XOR'd with a
     * hash of the profile name, then apply the same RFC 4122 v4 bit-masking
     * used in G_Profile_GenerateUUID.
     *
     * Quality note: this is weaker than the server-side Com_RandomBytes path,
     * but is only ever used for the initial profile creation in the wizard.
     * G_Profile_Init will overwrite the UUID with a Com_RandomBytes-generated
     * one on the next map load IF the uuid field is missing or invalid —
     * but since we write a valid UUID here, that code path won't trigger,
     * and the client-generated UUID is preserved permanently.              */
    static const char hex[] = "0123456789abcdef";
    unsigned char b[16];
    int i;
    unsigned int seed;
    const char *p;

    if ( !name || !name[0] ) {
        return qfalse;
    }

    /* Never overwrite an existing profile: that would replace its UUID
     * (= Ladder identity) and reset all stats. */
    if ( UI_Profile_FindExisting( name, NULL, 0 ) ) {
        trap_Print( va( "Q3Rally Profile: '%s' already exists, not overwriting it\n", name ) );
        return qfalse;
    }

    Com_Memset( &info,  0, sizeof( info  ) );
    Com_Memset( &stats, 0, sizeof( stats ) );

    /* Build seed: millisecond timer XOR name hash */
    seed = (unsigned int)trap_Milliseconds();
    for ( p = name; *p; ++p ) {
        seed ^= (unsigned int)( *p ) * 2654435761u;  /* Knuth multiplicative hash */
    }
    srand( seed );

    for ( i = 0; i < 16; ++i ) {
        b[i] = (unsigned char)( ( rand() ^ ( rand() << 8 ) ) & 0xFF );
    }

    /* RFC 4122 §4.4 */
    b[6] = ( b[6] & 0x0F ) | 0x40;  /* version = 4 */
    b[8] = ( b[8] & 0x3F ) | 0x80;  /* variant = 10xx */

    Com_sprintf( info.uuid, sizeof( info.uuid ),
        "%c%c%c%c%c%c%c%c-%c%c%c%c-%c%c%c%c-%c%c%c%c-%c%c%c%c%c%c%c%c%c%c%c%c",
        hex[b[ 0]>>4], hex[b[ 0]&0xF],
        hex[b[ 1]>>4], hex[b[ 1]&0xF],
        hex[b[ 2]>>4], hex[b[ 2]&0xF],
        hex[b[ 3]>>4], hex[b[ 3]&0xF],
        hex[b[ 4]>>4], hex[b[ 4]&0xF],
        hex[b[ 5]>>4], hex[b[ 5]&0xF],
        hex[b[ 6]>>4], hex[b[ 6]&0xF],
        hex[b[ 7]>>4], hex[b[ 7]&0xF],
        hex[b[ 8]>>4], hex[b[ 8]&0xF],
        hex[b[ 9]>>4], hex[b[ 9]&0xF],
        hex[b[10]>>4], hex[b[10]&0xF],
        hex[b[11]>>4], hex[b[11]&0xF],
        hex[b[12]>>4], hex[b[12]&0xF],
        hex[b[13]>>4], hex[b[13]&0xF],
        hex[b[14]>>4], hex[b[14]&0xF],
        hex[b[15]>>4], hex[b[15]&0xF]
    );

    if ( !UI_Profile_WriteFile( name, &info, &stats ) ) {
        return qfalse;
    }
    UI_Profile_LogUuidEvent( "created", name, info.uuid );
    return qtrue;
}

static void UI_ProfileOverlay_EnsureSelectionVisible( void ) {
    int viewSize;
    int count;

    count = s_profileOverlay.profileCount;
    if ( count <= 0 ) {
        s_profileOverlay.list.top = 0;
        s_profileOverlay.list.curvalue = 0;
        s_profileOverlay.list.oldvalue = 0;
        return;
    }

    if ( s_profileOverlay.list.curvalue < 0 ) {
        s_profileOverlay.list.curvalue = 0;
    } else if ( s_profileOverlay.list.curvalue >= count ) {
        s_profileOverlay.list.curvalue = count - 1;
    }

    viewSize = s_profileOverlay.list.height;
    if ( viewSize <= 0 ) {
        viewSize = 1;
    }
    if ( viewSize > count ) {
        viewSize = count;
    }

    if ( s_profileOverlay.list.top < 0 ) {
        s_profileOverlay.list.top = 0;
    }
    if ( s_profileOverlay.list.top > count - viewSize ) {
        s_profileOverlay.list.top = count - viewSize;
    }
    if ( s_profileOverlay.list.top < 0 ) {
        s_profileOverlay.list.top = 0;
    }

    if ( s_profileOverlay.list.curvalue < s_profileOverlay.list.top ) {
        s_profileOverlay.list.top = s_profileOverlay.list.curvalue;
    } else if ( s_profileOverlay.list.curvalue >= s_profileOverlay.list.top + viewSize ) {
        s_profileOverlay.list.top = s_profileOverlay.list.curvalue - ( viewSize - 1 );
    }

    if ( s_profileOverlay.list.top < 0 ) {
        s_profileOverlay.list.top = 0;
    }
    if ( s_profileOverlay.list.top > count - viewSize ) {
        s_profileOverlay.list.top = count - viewSize;
        if ( s_profileOverlay.list.top < 0 ) {
            s_profileOverlay.list.top = 0;
        }
    }

    s_profileOverlay.list.oldvalue = s_profileOverlay.list.curvalue;
}

static void UI_ProfileOverlay_LoadProfiles( void ) {
    char fileBuffer[4096];
    char activeName[PROFILE_MAX_NAME];
    char *ptr;
    int total;
    int index;
    int i;

    s_profileOverlay.profileCount = 0;
    trap_Cvar_VariableStringBuffer( "profile_active", activeName, sizeof( activeName ) );

    total = trap_FS_GetFileList( "profiles", ".json", fileBuffer, sizeof( fileBuffer ) );
    ptr = fileBuffer;

    for ( i = 0; i < total && s_profileOverlay.profileCount < MAX_PROFILE_FILES; ++i ) {
        char name[MAX_QPATH];
        int len = strlen( ptr );
        int fileLen;
        fileHandle_t file;

        if ( len <= 0 ) {
            ptr++;
            continue;
        }

        COM_StripExtension( ptr, name, sizeof( name ) );
        if ( !UI_Profile_NameIsValid( name, NULL, 0 ) ) {
            ptr += len + 1;
            continue;
        }

        // ignore zero-length files (treated as deleted)
        fileLen = trap_FS_FOpenFile( va( "profiles/%s.json", name ), &file, FS_READ );
        if ( fileLen <= 0 ) {
            if ( file ) {
                trap_FS_FCloseFile( file );
            }
            ptr += len + 1;
            continue;
        }
        trap_FS_FCloseFile( file );

        Q_strncpyz( s_profileOverlay.profileNames[s_profileOverlay.profileCount], name, PROFILE_MAX_NAME );
        s_profileOverlay.profileCount++;
        ptr += len + 1;
    }

    if ( s_profileOverlay.profileCount > 1 ) {
        for ( i = 0; i < s_profileOverlay.profileCount - 1; ++i ) {
            int j;

            for ( j = i + 1; j < s_profileOverlay.profileCount; ++j ) {
                const char *left = s_profileOverlay.profileNames[i];
                const char *right = s_profileOverlay.profileNames[j];
                int leftRank = UI_ProfileOverlay_RecentRank( left );
                int rightRank = UI_ProfileOverlay_RecentRank( right );

                if ( rightRank < leftRank || ( rightRank == leftRank && Q_stricmp( right, left ) < 0 ) ) {
                    char swap[PROFILE_MAX_NAME];

                    Q_strncpyz( swap, s_profileOverlay.profileNames[i], sizeof( swap ) );
                    Q_strncpyz( s_profileOverlay.profileNames[i], s_profileOverlay.profileNames[j], PROFILE_MAX_NAME );
                    Q_strncpyz( s_profileOverlay.profileNames[j], swap, PROFILE_MAX_NAME );
                }
            }
        }
    }

    for ( i = 0; i < s_profileOverlay.profileCount; ++i ) {
        /* Selection is now represented by the active row treatment instead
         * of a legacy '>' prefix in the profile name itself. */
        Q_strncpyz( s_profileOverlay.profileDisplayNames[i],
                    s_profileOverlay.profileNames[i],
                    sizeof( s_profileOverlay.profileDisplayNames[i] ) );

        s_profileOverlay.listItems[i] = s_profileOverlay.profileDisplayNames[i];
    }
    s_profileOverlay.listItems[s_profileOverlay.profileCount] = NULL;

    s_profileOverlay.list.generic.flags &= ~QMF_GRAYED;
    s_profileOverlay.list.generic.flags &= ~QMF_HIDDEN;
    s_profileOverlay.deleteButton.generic.flags &= ~QMF_GRAYED;
    s_profileOverlay.selectButton.generic.flags &= ~QMF_GRAYED;

    if ( s_profileOverlay.profileCount <= 0 ) {
        s_profileOverlay.list.itemnames = emptyProfileList;
        s_profileOverlay.list.numitems = 1;
        s_profileOverlay.list.curvalue = 0;
        s_profileOverlay.list.top = 0;
        s_profileOverlay.list.oldvalue = 0;
        s_profileOverlay.list.generic.flags |= QMF_GRAYED;
        s_profileOverlay.deleteButton.generic.flags |= QMF_GRAYED;
        s_profileOverlay.selectButton.generic.flags |= QMF_GRAYED;
        UI_ProfileOverlay_SetStatus( "Create a new profile to continue", statusInfoColor );
        if ( uis.profileOverlayShown ) {
            UI_ProfileOverlay_FocusNameField();
        }
        return;
    }

    s_profileOverlay.list.itemnames = s_profileOverlay.listItems;
    s_profileOverlay.list.numitems = s_profileOverlay.profileCount;

    index = 0;
    if ( activeName[0] ) {
        for ( i = 0; i < s_profileOverlay.profileCount; ++i ) {
            if ( !Q_stricmp( s_profileOverlay.profileNames[i], activeName ) ) {
                index = i;
                break;
            }
        }
    }
    s_profileOverlay.list.curvalue = index;
    UI_ProfileOverlay_EnsureSelectionVisible();
    UI_ProfileOverlay_SetStatus( "Select a profile to continue", statusNormalColor );
}

static void UI_ProfileOverlay_DrawList( void *self ) {
    menulist_s *list;
    int row;

    list = (menulist_s *)self;

    if ( s_profileOverlay.profileCount <= 0 ) {
        Frontend_DrawText( PROFILE_FRONTEND_ROW_X, PROFILE_FRONTEND_ROW_Y,
                           "No profiles found", UI_LEFT | UI_SMALLFONT,
                           profileMutedColor );
        return;
    }

    for ( row = 0; row < list->height; ++row ) {
        int index;
        int rowY;
        qboolean active;

        index = list->top + row;
        if ( index >= list->numitems ) {
            break;
        }

        rowY = PROFILE_FRONTEND_ROW_Y + row *
               ( PROFILE_FRONTEND_ROW_H + PROFILE_FRONTEND_ROW_GAP );
        active = ( index == list->curvalue );
        Frontend_DrawNavButton( PROFILE_FRONTEND_ROW_X, rowY,
                                PROFILE_FRONTEND_ROW_W,
                                PROFILE_FRONTEND_ROW_H,
                                list->itemnames[index], 1.0f,
                                active,
                                UI_FRONTEND_TEXT_LEFT );
    }
}

static void UI_ProfileOverlay_DrawAction( void *self ) {
    menutext_s *button;
    qboolean focus;
    vec4_t disabledColor;
    int x;
    int y;
    int width;

    button = (menutext_s *)self;
    focus = ( Menu_ItemAtCursor( button->generic.parent ) == button );
    x = button->generic.left;
    y = button->generic.top;
    width = button->generic.right - button->generic.left;

    if ( button->generic.flags & QMF_GRAYED ) {
        Vector4Copy( profileMutedColor, disabledColor );
        disabledColor[3] = 0.35f;
        Frontend_DrawText( x + width / 2, y + 7, button->string,
                           UI_CENTER | UI_SMALLFONT, disabledColor );
        return;
    }

    Frontend_DrawButton( x, y, width, PROFILE_FRONTEND_BUTTON_H,
                         button->string, 1.0f, focus,
                         UI_FRONTEND_TEXT_CENTER );
}

static void UI_ProfileOverlay_MenuEvent( void *ptr, int event );
static qboolean UI_ProfileOverlay_HandleCreate( void );
static qboolean UI_ProfileOverlay_HandleDelete( void );
static qboolean UI_ProfileOverlay_DeleteNow( const char *name );
static void UI_ProfileOverlay_DeleteConfirmAction( qboolean result );
static qboolean UI_ProfileOverlay_HandleSelect( void );

static void UI_ProfileOverlay_SetupMenu( void ) {
    profileOverlay_t *overlay = &s_profileOverlay;

    Com_Memset( overlay, 0, sizeof( *overlay ) );

    overlay->menu.fullscreen = qtrue;
    overlay->menu.wrapAround = qfalse;
    overlay->menu.draw = UI_ProfileOverlay_Draw;
    overlay->menu.key = UI_ProfileOverlay_Key;

    overlay->contentBaseY = PROFILE_FRONTEND_PANEL_Y;

    overlay->title.generic.type = MTYPE_PTEXT;
    overlay->title.generic.flags = QMF_INACTIVE;
    overlay->title.generic.x = PROFILE_FRONTEND_PANEL_X + 24;
    overlay->title.generic.y = PROFILE_FRONTEND_PANEL_Y + 24;
    overlay->title.string = "Profile select";
    overlay->title.color = text_color_normal;
    overlay->title.style = UI_CENTER | UI_SMALLFONT;

    overlay->list.generic.type = MTYPE_SCROLLLIST;
    overlay->list.generic.flags = QMF_PULSEIFFOCUS | QMF_SMALLFONT;
    overlay->list.generic.id = ID_PROFILE_LIST;
    overlay->list.generic.callback = UI_ProfileOverlay_MenuEvent;
    overlay->list.generic.x = PROFILE_FRONTEND_ROW_X;
    overlay->list.generic.y = PROFILE_FRONTEND_ROW_Y;
    overlay->list.curvalue = 0;
    overlay->list.itemnames = overlay->listItems;
    overlay->list.width = PROFILE_FRONTEND_ROW_W / SMALLCHAR_WIDTH;
    overlay->list.height = 6;
    overlay->list.columns = 1;
    overlay->list.separation = PROFILE_FRONTEND_ROW_GAP / SMALLCHAR_WIDTH;

    overlay->nameField.generic.type = MTYPE_FIELD;
    overlay->nameField.generic.id = ID_PROFILE_NAME;
    overlay->nameField.generic.flags = QMF_SMALLFONT | QMF_PULSEIFFOCUS | QMF_NODEFAULTINIT;
    overlay->nameField.generic.x = PROFILE_FRONTEND_CREATE_X + 28;
    overlay->nameField.generic.y = PROFILE_FRONTEND_CREATE_Y + 86;
    overlay->nameField.generic.name = "Profile name";
    overlay->nameField.generic.callback = NULL;
    overlay->nameField.generic.ownerdraw = UI_ProfileOverlay_DrawNameField;
    overlay->nameField.generic.statusbar = NULL;
    overlay->nameField.field.widthInChars = 22;
    overlay->nameField.field.maxchars = PROFILE_MAX_NAME - 1;

    MenuField_Init( &overlay->nameField );

    overlay->nameField.field.cursor = 0;
    overlay->nameField.field.scroll = 0;
    overlay->nameField.field.buffer[0] = '\0';

    overlay->createButton.generic.type = MTYPE_PTEXT;
    overlay->createButton.generic.flags = QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
    overlay->createButton.generic.id = ID_PROFILE_CREATE;
    overlay->createButton.generic.callback = UI_ProfileOverlay_MenuEvent;
    overlay->createButton.generic.x = PROFILE_FRONTEND_CREATE_X + PROFILE_FRONTEND_CREATE_W / 2;
    overlay->createButton.generic.y = PROFILE_FRONTEND_CREATE_Y + 128;
    overlay->createButton.string = "Create";
    overlay->createButton.style = UI_CENTER | UI_SMALLFONT;
    overlay->createButton.color = text_color_normal;

    overlay->deleteButton.generic.type = MTYPE_PTEXT;
    overlay->deleteButton.generic.flags = QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
    overlay->deleteButton.generic.id = ID_PROFILE_DELETE;
    overlay->deleteButton.generic.callback = UI_ProfileOverlay_MenuEvent;
    overlay->deleteButton.generic.x = PROFILE_FRONTEND_LIST_X + 198;
    overlay->deleteButton.generic.y = PROFILE_FRONTEND_LIST_Y + 230;
    overlay->deleteButton.string = "Delete";
    overlay->deleteButton.style = UI_CENTER | UI_SMALLFONT;
    overlay->deleteButton.color = text_color_normal;

    overlay->selectButton.generic.type = MTYPE_PTEXT;
    overlay->selectButton.generic.flags = QMF_CENTER_JUSTIFY | QMF_PULSEIFFOCUS;
    overlay->selectButton.generic.id = ID_PROFILE_SELECT;
    overlay->selectButton.generic.callback = UI_ProfileOverlay_MenuEvent;
    overlay->selectButton.generic.x = PROFILE_FRONTEND_LIST_X + 76;
    overlay->selectButton.generic.y = PROFILE_FRONTEND_LIST_Y + 230;
    overlay->selectButton.string = "Select";
    overlay->selectButton.style = UI_CENTER | UI_SMALLFONT;
    overlay->selectButton.color = text_color_normal;

    UI_ProfileOverlay_LoadProfiles();

    Menu_AddItem( &overlay->menu, &overlay->list );
    Menu_AddItem( &overlay->menu, &overlay->nameField );
    Menu_AddItem( &overlay->menu, &overlay->createButton );
    Menu_AddItem( &overlay->menu, &overlay->deleteButton );
    Menu_AddItem( &overlay->menu, &overlay->selectButton );

    overlay->list.generic.ownerdraw = UI_ProfileOverlay_DrawList;
    overlay->nameField.generic.ownerdraw = UI_ProfileOverlay_DrawNameField;
    overlay->createButton.generic.ownerdraw = UI_ProfileOverlay_DrawAction;
    overlay->deleteButton.generic.ownerdraw = UI_ProfileOverlay_DrawAction;
    overlay->selectButton.generic.ownerdraw = UI_ProfileOverlay_DrawAction;

    /* Owner-drawn rows are taller than the legacy 8px list cells. Expand the
     * hit rectangle while keeping keyboard navigation handled by ScrollList. */
    overlay->list.generic.left = PROFILE_FRONTEND_ROW_X;
    overlay->list.generic.top = PROFILE_FRONTEND_ROW_Y;
    overlay->list.generic.right = PROFILE_FRONTEND_ROW_X + PROFILE_FRONTEND_ROW_W;
    overlay->list.generic.bottom = PROFILE_FRONTEND_ROW_Y +
        overlay->list.height * ( PROFILE_FRONTEND_ROW_H + PROFILE_FRONTEND_ROW_GAP );

    overlay->nameField.generic.left = PROFILE_FRONTEND_CREATE_X + 20;
    overlay->nameField.generic.top = PROFILE_FRONTEND_CREATE_Y + 72;
    overlay->nameField.generic.right = PROFILE_FRONTEND_CREATE_X + PROFILE_FRONTEND_CREATE_W - 20;
    overlay->nameField.generic.bottom = overlay->nameField.generic.top + 34;

    overlay->createButton.generic.left = PROFILE_FRONTEND_CREATE_X +
        ( PROFILE_FRONTEND_CREATE_W - UI_FRONTEND_ACTION_WIDTH ) / 2;
    overlay->createButton.generic.top = PROFILE_FRONTEND_CREATE_Y + 128;
    overlay->createButton.generic.right = overlay->createButton.generic.left +
        UI_FRONTEND_ACTION_WIDTH;
    overlay->createButton.generic.bottom = overlay->createButton.generic.top + PROFILE_FRONTEND_BUTTON_H;

    overlay->selectButton.generic.left = PROFILE_FRONTEND_LIST_X +
        ( PROFILE_FRONTEND_LIST_W - 2 * UI_FRONTEND_ACTION_WIDTH -
          PROFILE_FRONTEND_LIST_ACTION_GAP ) / 2;
    overlay->selectButton.generic.top = PROFILE_FRONTEND_LIST_Y + 230;
    overlay->selectButton.generic.right = overlay->selectButton.generic.left +
        UI_FRONTEND_ACTION_WIDTH;
    overlay->selectButton.generic.x = ( overlay->selectButton.generic.left +
        overlay->selectButton.generic.right ) / 2;
    overlay->selectButton.generic.bottom = overlay->selectButton.generic.top + PROFILE_FRONTEND_BUTTON_H;

    overlay->deleteButton.generic.left = overlay->selectButton.generic.right +
        PROFILE_FRONTEND_LIST_ACTION_GAP;
    overlay->deleteButton.generic.top = PROFILE_FRONTEND_LIST_Y + 230;
    overlay->deleteButton.generic.right = overlay->deleteButton.generic.left +
        UI_FRONTEND_ACTION_WIDTH;
    overlay->deleteButton.generic.x = ( overlay->deleteButton.generic.left +
        overlay->deleteButton.generic.right ) / 2;
    overlay->deleteButton.generic.bottom = overlay->deleteButton.generic.top + PROFILE_FRONTEND_BUTTON_H;
}

static void UI_ProfileOverlay_MenuEvent( void *ptr, int event ) {
    menucommon_s *item;

    if ( event != QM_ACTIVATED ) {
        return;
    }

    item = (menucommon_s *)ptr;
    switch ( item->id ) {
        case ID_PROFILE_LIST:
            UI_ProfileOverlay_HandleSelect();
            break;
        case ID_PROFILE_CREATE:
            UI_ProfileOverlay_HandleCreate();
            break;
        case ID_PROFILE_DELETE:
            UI_ProfileOverlay_HandleDelete();
            break;
        case ID_PROFILE_SELECT:
            UI_ProfileOverlay_HandleSelect();
            break;
    }
}

static qboolean UI_ProfileOverlay_HandleCreate( void ) {
    char name[PROFILE_MAX_NAME];
    char normalizedInput[PROFILE_MAX_NAME];
    char error[64];
    int i;

    Q_strncpyz( name, s_profileOverlay.nameField.field.buffer, sizeof( name ) );
    UI_ProfileOverlay_TrimName( name );

    if ( !UI_Profile_NameIsValid( name, error, sizeof( error ) ) ) {
        UI_ProfileOverlay_SetStatus( error, statusErrorColor );
        return qfalse;
    }

    UI_ProfileOverlay_NormalizeName( name, normalizedInput, sizeof( normalizedInput ) );

    for ( i = 0; i < s_profileOverlay.profileCount; ++i ) {
        char normalizedExisting[PROFILE_MAX_NAME];

        UI_ProfileOverlay_NormalizeName( s_profileOverlay.profileNames[i], normalizedExisting, sizeof( normalizedExisting ) );
        if ( !Q_stricmp( normalizedExisting, normalizedInput ) ) {
            UI_ProfileOverlay_SetStatus( "Profile already exists", statusErrorColor );
            return qfalse;
        }
    }

    if ( !UI_Profile_WriteDefaultFile( name ) ) {
        UI_ProfileOverlay_SetStatus( "Failed to create profile", statusErrorColor );
        return qfalse;
    }

    s_profileOverlay.nameField.field.buffer[0] = '\0';
    s_profileOverlay.nameField.field.cursor = 0;
    s_profileOverlay.nameField.field.scroll = 0;
    UI_ProfileOverlay_LoadProfiles();

    if ( uis.profileOverlayShown ) {
        UI_ProfileOverlay_FocusNameField();
    }

    for ( i = 0; i < s_profileOverlay.profileCount; ++i ) {
        if ( !Q_stricmp( s_profileOverlay.profileNames[i], name ) ) {
            s_profileOverlay.list.curvalue = i;
            UI_ProfileOverlay_EnsureSelectionVisible();
            break;
        }
    }

    /* A newly-created profile is the user's next active identity. Activate it
     * immediately so its UUID, settings and ladder state are all associated
     * with the new profile rather than the previously selected one. The
    * ladder wizard is profile-scoped and will now open for this profile. */
    UI_Profile_ActivateProfile( name );
    UI_PopMenu();
    UI_LadderWizard_MaybeShow();
    return qtrue;
}

static qboolean UI_ProfileOverlay_DeleteNow( const char *name ) {
    char path[MAX_QPATH];
    fileHandle_t file;

    if ( !name || !name[0] ) {
        UI_ProfileOverlay_SetStatus( "Invalid selection", statusErrorColor );
        return qfalse;
    }

    Com_sprintf( path, sizeof( path ), "profiles/%s.json", name );
    trap_FS_FOpenFile( path, &file, FS_WRITE );
    if ( file < 0 ) {
        UI_ProfileOverlay_SetStatus( "Unable to remove profile", statusErrorColor );
        return qfalse;
    }
    trap_FS_FCloseFile( file );

    trap_Cmd_ExecuteText( EXEC_NOW,
                          va( "ladder_profile_forget \"%s\"\n", name ) );

    if ( !Q_stricmp( uis.activeProfile, name ) ) {
        uis.activeProfile[0] = '\0';
        trap_Cvar_Set( "profile_active", "" );
        trap_Cvar_Set( "cl_uuid", "" );
        trap_Cvar_Update( &ui_profileActive );
        UI_Profile_MarkStatsDirty();
    }

    UI_ProfileOverlay_LoadProfiles();
    UI_ProfileOverlay_SetStatus( "Profile deleted", statusInfoColor );
    return qtrue;
}

static void UI_ProfileOverlay_DeleteConfirmAction( qboolean result ) {
    if ( result ) {
        UI_ProfileOverlay_DeleteNow( s_profileDeleteName );
    }
    s_profileDeleteName[0] = '\0';
}

static qboolean UI_ProfileOverlay_HandleDelete( void ) {
    const char *name;

    if ( s_profileOverlay.profileCount <= 0 ) {
        UI_ProfileOverlay_SetStatus( "Nothing to delete", statusErrorColor );
        return qfalse;
    }

    name = s_profileOverlay.profileNames[ s_profileOverlay.list.curvalue ];
    if ( !name || !name[0] ) {
        UI_ProfileOverlay_SetStatus( "Invalid selection", statusErrorColor );
        return qfalse;
    }

    Q_strncpyz( s_profileDeleteName, name, sizeof( s_profileDeleteName ) );
    UI_ConfirmMenu( va( "DELETE PROFILE %s?", name ), NULL,
                    UI_ProfileOverlay_DeleteConfirmAction );
    return qtrue;
}

static void UI_Profile_ApplyLadderState( const char *name ) {
    char command[PROFILE_MAX_NAME + 48];
    char safeName[PROFILE_MAX_NAME];

    if ( !name || !UI_Profile_NameIsValid( name, NULL, 0 ) ) {
        safeName[0] = '\0';
    } else {
        Q_strncpyz( safeName, name, sizeof( safeName ) );
    }

    Com_sprintf( command, sizeof( command ), "ladder_profile_activate \"%s\"\n",
                 safeName );
    trap_Cmd_ExecuteText( EXEC_NOW, command );
}

void UI_Profile_ActivateProfile( const char *name ) {
    profile_info_t  info;
    profile_stats_t stats;

    if ( !name || !name[0] ) {
        return;
    }

    Com_Memset( &info,  0, sizeof( info  ) );
    Com_Memset( &stats, 0, sizeof( stats ) );
    if ( !UI_Profile_ReadData( name, &info, &stats ) ) {
        trap_Print( va( "Q3Rally Profile: failed to activate unreadable profile '%s'\n", name ) );
        return;
    }

    trap_Cvar_Set( "profile_active", name );
    UI_Profile_ApplyLadderState( name );
    trap_Cvar_Update( &ui_profileActive );
    Q_strncpyz( uis.activeProfile, name, sizeof( uis.activeProfile ) );
    uis.profileOverlayShown = qtrue;
    UI_Profile_MarkStatsDirty();
    UI_ProfileOverlay_RememberRecent( name );
    MainMenu_Prepare();

    /* Read UUID immediately and push into cl_uuid so it is present in the
     * Userinfo string before the player connects to any server. Without this
     * the UUID would only reach cl_uuid after EnsureDataFresh is called
     * (e.g. when opening the profile settings page), which may be too late. */
    if ( UI_Profile_IsValidUUID( info.uuid ) ) {
        trap_Cvar_Set( "cl_uuid", info.uuid );
    } else {
        trap_Cvar_Set( "cl_uuid", "" );
    }

    UI_EnforceSkinLocks();
}

static qboolean UI_ProfileOverlay_HandleSelect( void ) {
    const char *name;

    if ( s_profileOverlay.profileCount <= 0 ) {
        UI_ProfileOverlay_SetStatus( "Create a profile first", statusErrorColor );
        return qfalse;
    }

    name = s_profileOverlay.profileNames[ s_profileOverlay.list.curvalue ];
    if ( !name || !name[0] ) {
        UI_ProfileOverlay_SetStatus( "Invalid profile", statusErrorColor );
        return qfalse;
    }

    UI_Profile_ActivateProfile( name );
    UI_ProfileOverlay_SetStatus( "Profile selected", statusInfoColor );

    UI_PopMenu();

    /* Q3RALLY LADDER: show wizard after profile is activated.
     * Wizard runs modal/fullscreen and draws its own dimmed backdrop. */
    UI_LadderWizard_MaybeShow();

    return qtrue;
}

static void UI_ProfileOverlay_Draw( void ) {
    vec4_t scrimColor;
    vec4_t headerColor;
    vec4_t mutedColor;
    vec4_t statusColor;

    Vector4Copy( overlayBackgroundColor, scrimColor );
    Vector4Copy( profileTextColor, headerColor );
    Vector4Copy( profileMutedColor, mutedColor );
    Vector4Copy( s_profileOverlay.statusColor, statusColor );

    Frontend_DrawBackground( scrimColor );

    Frontend_DrawPanel( PROFILE_FRONTEND_PANEL_X, PROFILE_FRONTEND_PANEL_Y,
                        PROFILE_FRONTEND_PANEL_W, PROFILE_FRONTEND_PANEL_H,
                        1.0f, UI_FRONTEND_STYLE_FRAME );
    Frontend_DrawText( PROFILE_FRONTEND_PANEL_X + 24,
                       PROFILE_FRONTEND_PANEL_Y + 24,
                       "Profile select", UI_LEFT | UI_BIGFONT,
                       headerColor );
    Frontend_DrawText( PROFILE_FRONTEND_PANEL_X + 24,
                       PROFILE_FRONTEND_PANEL_Y + 48,
                       "Choose a driver profile or create a new one",
                       UI_LEFT | UI_SMALLFONT, mutedColor );
    Frontend_DrawText( PROFILE_FRONTEND_PANEL_X + 24, PROFILE_FRONTEND_PANEL_Y + 46,
                       "Web profile: not linked (available in v0.9)", UI_LEFT | UI_SMALLFONT, mutedColor );
    Frontend_DrawStatusChip( PROFILE_FRONTEND_PANEL_X +
                             PROFILE_FRONTEND_PANEL_W - 104,
                             PROFILE_FRONTEND_PANEL_Y + 26,
                             "Profiles", profileAccentColor, 1.0f );

    Frontend_DrawCard( PROFILE_FRONTEND_LIST_X, PROFILE_FRONTEND_LIST_Y,
                       PROFILE_FRONTEND_LIST_W, PROFILE_FRONTEND_LIST_H,
                       1.0f, qfalse );
    Frontend_DrawCard( PROFILE_FRONTEND_CREATE_X, PROFILE_FRONTEND_CREATE_Y,
                       PROFILE_FRONTEND_CREATE_W, PROFILE_FRONTEND_CREATE_H,
                       1.0f, qfalse );
    Frontend_DrawText( PROFILE_FRONTEND_LIST_X + 14,
                       PROFILE_FRONTEND_LIST_Y + 14,
                       "Available profiles", UI_LEFT | UI_SMALLFONT,
                       mutedColor );
    Frontend_DrawText( PROFILE_FRONTEND_CREATE_X + 16,
                       PROFILE_FRONTEND_CREATE_Y + 18,
                       "New profile", UI_LEFT | UI_BIGFONT,
                       headerColor );
    Frontend_DrawText( PROFILE_FRONTEND_CREATE_X + 16,
                       PROFILE_FRONTEND_CREATE_Y + 42,
                       "Create a fresh driver identity",
                       UI_LEFT | UI_SMALLFONT, mutedColor );
    Frontend_DrawText( PROFILE_FRONTEND_CREATE_X + 16,
                       PROFILE_FRONTEND_CREATE_Y + 178,
                       "Names are stored locally",
                       UI_LEFT | UI_SMALLFONT, mutedColor );

    Menu_Draw( &s_profileOverlay.menu );

    if ( s_profileOverlay.statusLine[0] ) {
        if ( s_profileOverlay.statusExpireTime > 0 &&
             uis.realtime >= s_profileOverlay.statusExpireTime ) {
            UI_ProfileOverlay_SetStatus( NULL, NULL );
        } else {
            Frontend_DrawText( PROFILE_FRONTEND_PANEL_X + 24,
                               PROFILE_FRONTEND_STATUS_Y,
                               s_profileOverlay.statusLine,
                               UI_LEFT | UI_SMALLFONT, statusColor );
        }
    }

    Frontend_DrawText( PROFILE_FRONTEND_PANEL_X + 24,
                       PROFILE_FRONTEND_HINT_Y,
                       "Enter select     Tab navigate     Esc back",
                       UI_LEFT | UI_SMALLFONT, mutedColor );
}

static void UI_ProfileOverlay_DrawNameField( void *self ) {
    menufield_s *f;
    qboolean focus;
    vec4_t textColor;
    vec4_t placeholderColor;
    char visible[64];
    char prefix[64];
    int start;
    int count;
    int cursor;
    int i;
    int fieldX;
    int fieldY;
    int fieldW;

    f = (menufield_s *)self;
    focus = ( Menu_ItemAtCursor( f->generic.parent ) == f );
    fieldX = f->generic.x;
    fieldY = f->generic.y;
    fieldW = 176;

    Vector4Copy( focus ? profileAccentColor : profileTextColor, textColor );
    Vector4Copy( profileMutedColor, placeholderColor );
    placeholderColor[3] = 0.75f;

    Frontend_DrawText( fieldX, fieldY - 24, "Profile name",
                       UI_LEFT | UI_SMALLFONT, profileMutedColor );
    Frontend_DrawPanel( fieldX - 8, fieldY, fieldW, 28, 1.0f,
                        focus ? UI_FRONTEND_STYLE_ACTIVE : UI_FRONTEND_STYLE_CARD );

    start = f->field.scroll;
    if ( start < 0 ) {
        start = 0;
    }
    cursor = f->field.cursor;
    if ( cursor < start ) {
        start = cursor;
    }
    while ( cursor > start + 22 ) {
        start++;
    }
    f->field.scroll = start;

    visible[0] = '\0';
    count = 0;
    while ( f->field.buffer[start + count] && count < (int)sizeof( visible ) - 1 ) {
        visible[count] = f->field.buffer[start + count];
        visible[count + 1] = '\0';
        if ( Frontend_TextWidth( visible, UI_LEFT | UI_SMALLFONT ) > fieldW - 20 ) {
            visible[count] = '\0';
            break;
        }
        count++;
    }

    if ( !visible[0] ) {
        Frontend_DrawText( fieldX, fieldY + 7, "Enter a profile name",
                           UI_LEFT | UI_SMALLFONT, placeholderColor );
    } else {
        Frontend_DrawText( fieldX, fieldY + 7, visible,
                           UI_LEFT | UI_SMALLFONT, textColor );
    }

    if ( focus && ( ( uis.realtime / 400 ) & 1 ) ) {
        prefix[0] = '\0';
        for ( i = start; i < cursor && i < (int)sizeof( prefix ) - 1; ++i ) {
            prefix[i - start] = f->field.buffer[i];
            prefix[i - start + 1] = '\0';
        }
        UI_FillRect( fieldX + Frontend_TextWidth( prefix, UI_LEFT | UI_SMALLFONT ),
                     fieldY + 6, 1, 13, profileAccentColor );
    }
}

static qboolean UI_ProfileOverlay_CanDismiss( void ) {
    return (qboolean)!s_profileOverlay.forcingSelection;
}

static qboolean UI_ProfileOverlay_HandleListMouse( void ) {
    int row;
    int index;

    if ( !UI_CursorInRect( PROFILE_FRONTEND_ROW_X,
                           PROFILE_FRONTEND_ROW_Y,
                           PROFILE_FRONTEND_ROW_W,
                           s_profileOverlay.list.height *
                               ( PROFILE_FRONTEND_ROW_H + PROFILE_FRONTEND_ROW_GAP ) ) ) {
        return qfalse;
    }

    row = ( uis.cursory - PROFILE_FRONTEND_ROW_Y ) /
          ( PROFILE_FRONTEND_ROW_H + PROFILE_FRONTEND_ROW_GAP );
    index = s_profileOverlay.list.top + row;
    if ( index < 0 || index >= s_profileOverlay.profileCount ) {
        return qtrue;
    }

    if ( s_profileOverlay.list.curvalue != index ) {
        s_profileOverlay.list.oldvalue = s_profileOverlay.list.curvalue;
        s_profileOverlay.list.curvalue = index;
        UI_ProfileOverlay_EnsureSelectionVisible();
        return qtrue;
    }

    return qtrue;
}

static sfxHandle_t UI_ProfileOverlay_Key( int key ) {
    menucommon_s *item;

    if ( key == K_ESCAPE ) {
        if ( UI_ProfileOverlay_CanDismiss() ) {
            uis.profileOverlayShown = qtrue;
            UI_PopMenu();
            return menu_out_sound;
        }
        return menu_buzz_sound;
    }

    item = Menu_ItemAtCursor( &s_profileOverlay.menu );

    if ( key == K_MOUSE1 && item == (menucommon_s *)&s_profileOverlay.list ) {
        if ( UI_ProfileOverlay_HandleListMouse() ) {
            return menu_move_sound;
        }
    }

    if ( item == (menucommon_s *)&s_profileOverlay.nameField ) {
        if ( key == K_ENTER || key == K_KP_ENTER ) {
            return UI_ProfileOverlay_HandleCreate() ? menu_move_sound : menu_buzz_sound;
        }
    }

    // Spezial-Handling für ENTER auf der Liste
    if ( ( key == K_ENTER || key == K_KP_ENTER ) && item == (menucommon_s *)&s_profileOverlay.list ) {
        return UI_ProfileOverlay_HandleSelect() ? menu_move_sound : menu_buzz_sound;
    }

    // Spezial-Handling für DEL auf der Liste
    if ( ( key == K_DEL || key == K_KP_DEL ) && item == (menucommon_s *)&s_profileOverlay.list ) {
        return UI_ProfileOverlay_HandleDelete() ? menu_move_sound : menu_buzz_sound;
    }

    // Alle anderen Keys an das Standard-Menu-System übergeben
    return Menu_DefaultKey( &s_profileOverlay.menu, key );
}

void UI_ProfileOverlay_InitSession( void ) {
    profile_info_t  info;
    profile_stats_t stats;

    trap_Cvar_Update( &ui_profileOverlaySeen );

    uis.profileOverlayShown = ( ui_profileOverlaySeen.integer != 0 );
    uis.activeProfile[0] = '\0';
    uis.activeProfileStatsValid = qfalse;
    uis.activeProfileLastRead = 0;
    uis.activeProfileInfoValid = qfalse;
    uis.activeProfileInfoLastRead = 0;

    trap_Cvar_Update( &ui_profileActive );
    if ( ui_profileActive.string[0] ) {
        Q_strncpyz( uis.activeProfile, ui_profileActive.string, sizeof( uis.activeProfile ) );
    } else {
        trap_Cvar_VariableStringBuffer( "profile_active", uis.activeProfile, sizeof( uis.activeProfile ) );
    }

    /* Push UUID into cl_uuid immediately on startup so it is present in the
     * Userinfo before the player connects to a server.
     * If the UUID is empty (legacy profile created before UUID support),
     * generate one now and write it back to disk — preserving existing stats. */
    if ( uis.activeProfile[0] ) {
        Com_Memset( &info,  0, sizeof( info  ) );
        Com_Memset( &stats, 0, sizeof( stats ) );
        if ( UI_Profile_ReadData( uis.activeProfile, &info, &stats ) ) {
            if ( !UI_Profile_IsValidUUID( info.uuid ) ) {
                /* Legacy profile — generate UUID inline and write back */
                char archivedUuid[PROFILE_MAX_UUID];
                if ( UI_Profile_GetArchivedUUID( archivedUuid, sizeof( archivedUuid ) ) ) {
                    Q_strncpyz( info.uuid, archivedUuid, sizeof( info.uuid ) );
                    UI_Profile_WriteFile( uis.activeProfile, &info, &stats );
                    UI_Profile_LogUuidEvent( "restored-from-cl_uuid", uis.activeProfile, info.uuid );
                } else {
                    static const char hex[] = "0123456789abcdef";
                    unsigned char b[16];
                    int j;
                    unsigned int seed;
                    const char *q;

                    seed = (unsigned int)trap_Milliseconds();
                    for ( q = uis.activeProfile; *q; ++q )
                        seed ^= (unsigned int)( *q ) * 2654435761u;
                    srand( seed );
                    for ( j = 0; j < 16; ++j )
                        b[j] = (unsigned char)( ( rand() ^ ( rand() << 8 ) ) & 0xFF );
                    b[6] = ( b[6] & 0x0F ) | 0x40;
                    b[8] = ( b[8] & 0x3F ) | 0x80;
                    Com_sprintf( info.uuid, sizeof( info.uuid ),
                    "%c%c%c%c%c%c%c%c-%c%c%c%c-%c%c%c%c-%c%c%c%c-%c%c%c%c%c%c%c%c%c%c%c%c",
                    hex[b[ 0]>>4],hex[b[ 0]&0xF], hex[b[ 1]>>4],hex[b[ 1]&0xF],
                    hex[b[ 2]>>4],hex[b[ 2]&0xF], hex[b[ 3]>>4],hex[b[ 3]&0xF],
                    hex[b[ 4]>>4],hex[b[ 4]&0xF], hex[b[ 5]>>4],hex[b[ 5]&0xF],
                    hex[b[ 6]>>4],hex[b[ 6]&0xF], hex[b[ 7]>>4],hex[b[ 7]&0xF],
                    hex[b[ 8]>>4],hex[b[ 8]&0xF], hex[b[ 9]>>4],hex[b[ 9]&0xF],
                    hex[b[10]>>4],hex[b[10]&0xF], hex[b[11]>>4],hex[b[11]&0xF],
                    hex[b[12]>>4],hex[b[12]&0xF], hex[b[13]>>4],hex[b[13]&0xF],
                    hex[b[14]>>4],hex[b[14]&0xF], hex[b[15]>>4],hex[b[15]&0xF] );
                    trap_Print( va( "^3Q3Rally Profile: '%s' had no valid UUID, generated a NEW one (new Ladder identity)\n",
                                    uis.activeProfile ) );
                    UI_Profile_WriteFile( uis.activeProfile, &info, &stats );
                    UI_Profile_LogUuidEvent( "generated", uis.activeProfile, info.uuid );
                }
            }
            if ( UI_Profile_IsValidUUID( info.uuid ) ) {
                trap_Cvar_Set( "cl_uuid", info.uuid );
                trap_Print( va( "Q3Rally Profile: startup UUID %s for '%s'\n",
                                info.uuid, uis.activeProfile ) );
            }
        }
    }

    /* Restore the active profile's Ladder key before any game or pending
     * outbox request can be submitted. An empty profile intentionally clears
     * the previous profile's global server key. */
    UI_Profile_ApplyLadderState( uis.activeProfile );

    /* a secret paint the profile has not unlocked falls back to the default skin */
    UI_EnforceSkinLocks();
}

void UI_ProfileOverlay_ClearState( void ) {
    Com_Memset( &s_profileOverlay, 0, sizeof( s_profileOverlay ) );
}

void UI_ProfileOverlay_Open( qboolean forceSelection ) {
    UI_ProfileOverlay_SetupMenu();
    s_profileOverlay.forcingSelection = forceSelection;

    trap_Cvar_Set( "ui_profileOverlaySeen", "1" );
    trap_Cvar_Update( &ui_profileOverlaySeen );
    uis.profileOverlayShown = qtrue;
    UI_PushMenu( &s_profileOverlay.menu );

    // The overlay does not use the regular menu transition system. When it is
    // shown while another menu is still transitioning in, the global
    // transition timer stays active and blocks all key input (see
    // UI_KeyEvent). Clear the timers explicitly so text input becomes
    // available immediately.
    uis.transitionIn = 0;
    uis.transitionOut = 0;

    UI_ProfileOverlay_FocusNameField();
}

void UI_ProfileOverlay_MaybeShow( void ) {
    if ( UI_ProfileWizard_IsActive() ) {
        return;
    }

    if ( UI_Profile_HasActiveProfile() ) {
        return;
    }

    UI_ProfileOverlay_Open( qtrue );
}

static void UI_ProfileOverlay_FocusNameField( void ) {
    Menu_SetCursorToItem( &s_profileOverlay.menu, &s_profileOverlay.nameField );
}

void UI_Profile_MarkStatsDirty( void ) {
    uis.activeProfileStatsValid = qfalse;
    uis.activeProfileInfoValid = qfalse;
}

const char *UI_Profile_GetActiveName( void ) {
    return uis.activeProfile;
}

qboolean UI_Profile_HasActiveProfile( void ) {
    return ( qboolean )( uis.activeProfile[0] != '\0' );
}

static qboolean UI_Profile_EnsureDataFresh( void ) {
    profile_stats_t stats;
    profile_info_t info;
    char archivedUuid[PROFILE_MAX_UUID];

    if ( !uis.activeProfile[0] ) {
        return qfalse;
    }

    if ( !uis.activeProfileStatsValid || !uis.activeProfileInfoValid ||
         uis.realtime - uis.activeProfileLastRead > 1000 ||
         uis.realtime - uis.activeProfileInfoLastRead > 1000 ) {
        if ( !UI_Profile_ReadData( uis.activeProfile, &info, &stats ) ) {
            return qfalse;
        }

        UI_Profile_MigrateFavoriteCvars( uis.activeProfile, &info, &stats );

        if ( !UI_Profile_IsValidUUID( info.uuid ) &&
             UI_Profile_GetArchivedUUID( archivedUuid, sizeof( archivedUuid ) ) ) {
            Q_strncpyz( info.uuid, archivedUuid, sizeof( info.uuid ) );
            UI_Profile_WriteFile( uis.activeProfile, &info, &stats );
            UI_Profile_LogUuidEvent( "restored-from-cl_uuid", uis.activeProfile, info.uuid );
        }

        uis.activeProfileStats = stats;
        uis.activeProfileInfo = info;
        uis.activeProfileStatsValid = qtrue;
        uis.activeProfileInfoValid = qtrue;
        uis.activeProfileLastRead = uis.realtime;
        uis.activeProfileInfoLastRead = uis.realtime;

        UI_Profile_SetFavoriteCvars( &uis.activeProfileInfo );

        if ( uis.activeProfileInfo.name[0] ) {
            trap_Cvar_Set( "name", uis.activeProfileInfo.name );
        } else if ( uis.activeProfile[0] ) {
            trap_Cvar_Set( "name", uis.activeProfile );
        }

        /* cl_uuid in den Userinfo schreiben damit der Server die stabile
         * PlayerID des Spielers kennt. Nur setzen wenn valide UUID vorhanden —
         * Legacy-Profile ohne UUID lassen den Cvar leer (Server fällt auf
         * cl_guid / IP zurück, wie bisher). */
        if ( UI_Profile_IsValidUUID( uis.activeProfileInfo.uuid ) ) {
            trap_Cvar_Set( "cl_uuid", uis.activeProfileInfo.uuid );
        }
    }

    return qtrue;
}

const profile_stats_t *UI_Profile_GetActiveStats( void ) {
    if ( !UI_Profile_EnsureDataFresh() ) {
        return NULL;
    }

    return &uis.activeProfileStats;
}

const profile_info_t *UI_Profile_GetActiveInfo( void ) {
    if ( !UI_Profile_EnsureDataFresh() ) {
        return NULL;
    }

    return &uis.activeProfileInfo;
}

qboolean UI_Profile_SaveActiveInfo( const profile_info_t *info ) {
    profile_stats_t statsCopy;
    profile_info_t infoCopy;
    const profile_stats_t *stats;

    if ( !UI_Profile_HasActiveProfile() || !info ) {
        return qfalse;
    }

    stats = UI_Profile_GetActiveStats();
    if ( stats ) {
        statsCopy = *stats;
    } else {
        Com_Memset( &statsCopy, 0, sizeof( statsCopy ) );
    }

    infoCopy = *info;
    if ( !UI_Profile_IsValidUUID( infoCopy.uuid ) ) {
        char archivedUuid[PROFILE_MAX_UUID];
        if ( UI_Profile_GetArchivedUUID( archivedUuid, sizeof( archivedUuid ) ) ) {
            Q_strncpyz( infoCopy.uuid, archivedUuid, sizeof( infoCopy.uuid ) );
        }
    }
    if ( !UI_Profile_IsValidUUID( infoCopy.uuid ) ) {
        return qfalse;
    }

    if ( !UI_Profile_WriteFile( uis.activeProfile, &infoCopy, &statsCopy ) ) {
        return qfalse;
    }

    uis.activeProfileInfo = infoCopy;
    uis.activeProfileInfoValid = qtrue;
    uis.activeProfileInfoLastRead = uis.realtime;
    uis.activeProfileLastRead = uis.realtime;

    return qtrue;
}

qboolean UI_Profile_GetFavorite( int slot, profile_favorite_car_t *favorite ) {
    const profile_info_t *info;

    if ( slot < 0 || slot >= PROFILE_MAX_FAVORITE_CARS ) return qfalse;
    info = UI_Profile_GetActiveInfo();
    if ( info ) {
        *favorite = info->favoriteCars[slot];
        return favorite->model[0] && favorite->skin[0];
    }
    return UI_Profile_ParseFavoriteCvar( slot, favorite );
}

qboolean UI_Profile_SaveFavorite( int slot, const profile_favorite_car_t *favorite ) {
    const profile_info_t *active;
    profile_info_t info;

    if ( slot < 0 || slot >= PROFILE_MAX_FAVORITE_CARS ) return qfalse;
    active = UI_Profile_GetActiveInfo();
    if ( !active || !UI_CarUnlocked( favorite->model ) || !UI_SkinUnlocked( favorite->skin ) ) return qfalse;
    info = *active;
    info.favoriteCars[slot] = *favorite;
    if ( !UI_Profile_SaveActiveInfo( &info ) ) return qfalse;
    UI_Profile_SetFavoriteCvars( &info );
    return qtrue;
}

/* The web editor uses the same profile writer and activation path as the UI. */
int UI_WebProfileMutation( int action ) {
    char expectedUuid[PROFILE_MAX_UUID];
    char payload[1024], name[PROFILE_MAX_NAME], existing[PROFILE_MAX_NAME], error[96];
    char avatar[PROFILE_MAX_AVATAR], gender[PROFILE_MAX_GENDER], birth[PROFILE_MAX_BIRTHDATE], country[PROFILE_MAX_COUNTRY];
    const profile_info_t *active;
    profile_info_t info;
    int i, year, month, day, days;
    qboolean validAvatar = qfalse;
    trap_Cvar_Set( "ui_webdriver_ok", "0" );
    trap_Cvar_VariableStringBuffer( "ui_webdriver_payload", payload, sizeof( payload ) );
    trap_Cvar_Set( "ui_webdriver_payload", "" );
    UI_Profile_ParseString( payload, "name", name, sizeof( name ), "" );
    if ( action == 5 || action == 6 ) {
        if ( !UI_Profile_NameIsValid( name, error, sizeof( error ) ) ) {
            trap_Cvar_Set( "ui_webdriver_message", error ); return 0;
        }
        if ( action == 5 ) {
            if ( UI_Profile_FindExisting( name, NULL, 0 ) ) {
                trap_Cvar_Set( "ui_webdriver_message", "Profile already exists." ); return 0;
            }
            if ( !UI_Profile_WriteDefaultFile( name ) ) {
                trap_Cvar_Set( "ui_webdriver_message", "Could not create profile." ); return 0;
            }
        } else {
            if ( !UI_Profile_FindExisting( name, existing, sizeof( existing ) ) || !UI_Profile_ReadData( existing, &info, NULL ) ) {
                trap_Cvar_Set( "ui_webdriver_message", "Profile is unavailable." ); return 0;
            }
            Q_strncpyz( name, existing, sizeof( name ) );
        }
        UI_Profile_ActivateProfile( name );
        trap_Cvar_Set( "ui_webdriver_message", action == 5 ? "Profile created and selected." : "Profile selected." );
    } else if ( action == 4 ) {
        active = UI_Profile_GetActiveInfo();
        if ( !UI_Profile_HasActiveProfile() || !active ) {
            trap_Cvar_Set( "ui_webdriver_message", "Select a profile first." ); return 0;
        }
        UI_Profile_ParseString( payload, "uuid", expectedUuid, sizeof( expectedUuid ), "" );
        if ( strcmp( expectedUuid, active->uuid ) ) {
            trap_Cvar_Set( "ui_webdriver_message", "The active profile changed. Reopen the editor." ); return 0;
        }
        info = *active;
        UI_Profile_ParseString( payload, "avatar", avatar, sizeof( avatar ), "" );
        UI_Profile_ParseString( payload, "gender", gender, sizeof( gender ), "" );
        UI_Profile_ParseString( payload, "birthDate", birth, sizeof( birth ), "" );
        UI_Profile_ParseString( payload, "country", country, sizeof( country ), "" );
        /* Preserve existing custom avatars, but only accept shipped presets as new selections. */
        validAvatar = !strcmp( avatar, info.avatar );
        for ( i = 0; i < uiAvatarPresetCount; i++ ) {
            if ( !strcmp( avatar, uiAvatarPresets[i].path ) ) validAvatar = qtrue;
        }
        if ( !validAvatar ) { trap_Cvar_Set( "ui_webdriver_message", "Choose a valid avatar." ); return 0; }
        if ( gender[0] && strcmp( gender, "Female" ) && strcmp( gender, "Male" ) && strcmp( gender, "Non-binary" ) && strcmp( gender, "Other" ) ) {
            trap_Cvar_Set( "ui_webdriver_message", "Choose a valid gender." ); return 0;
        }
        if ( country[0] && (strlen( country ) != 2 || country[0] < 'A' || country[0] > 'Z' || country[1] < 'A' || country[1] > 'Z') ) {
            trap_Cvar_Set( "ui_webdriver_message", "Use a two-letter country code." ); return 0;
        }
        if ( birth[0] ) {
            year = month = day = 0;
            /* QVM sscanf does not consume literal separators and returns zero.
             * Parse the browser's YYYY-MM-DD value without libc scanning. */
            if ( strlen( birth ) == 10 && birth[4] == '-' && birth[7] == '-' ) {
                for ( i = 0; i < 10; i++ ) {
                    if ( i == 4 || i == 7 ) continue;
                    if ( birth[i] < '0' || birth[i] > '9' ) break;
                }
                if ( i == 10 ) {
                    year = (birth[0]-'0')*1000 + (birth[1]-'0')*100 + (birth[2]-'0')*10 + birth[3]-'0';
                    month = (birth[5]-'0')*10 + birth[6]-'0';
                    day = (birth[8]-'0')*10 + birth[9]-'0';
                }
            }
            if ( year < 1900 || year > 9999 || month < 1 || month > 12 ) {
                trap_Cvar_Set( "ui_webdriver_message", "Enter a valid birth date." ); return 0;
            }
            days = month == 2 ? (28 + (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))) : ((month == 4 || month == 6 || month == 9 || month == 11) ? 30 : 31);
            if ( day < 1 || day > days ) { trap_Cvar_Set( "ui_webdriver_message", "Enter a valid birth date." ); return 0; }
        }
        Q_strncpyz( info.avatar, avatar, sizeof( info.avatar ) );
        Q_strncpyz( info.gender, gender, sizeof( info.gender ) );
        Q_strncpyz( info.birthDate, birth, sizeof( info.birthDate ) );
        Q_strncpyz( info.country, country, sizeof( info.country ) );
        if ( !UI_Profile_SaveActiveInfo( &info ) ) { trap_Cvar_Set( "ui_webdriver_message", "Could not save driver." ); return 0; }
        trap_Cvar_Set( "ui_webdriver_message", "Driver saved." );
    } else return 0;
    trap_Cvar_Set( "ui_webdriver_ok", "1" );
    return 1;
}
