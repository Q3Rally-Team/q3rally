#ifndef PROFILE_SHARED_H
#define PROFILE_SHARED_H

#include "../qcommon/q_shared.h"

#define PROFILE_MAX_NAME 32
#define PROFILE_MAX_GENDER 16
#define PROFILE_MAX_BIRTHDATE 16
#define PROFILE_MAX_AVATAR 64
#define PROFILE_MAX_COUNTRY 32
#define PROFILE_MAX_VEHICLE 64
#define PROFILE_MAX_FAVORITE_CARS 4
#define PROFILE_MAX_FAVORITE_FIELD MAX_QPATH

/* UUID v4 als null-terminierter String: "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx" = 36 Zeichen + '\0' */
#define PROFILE_MAX_UUID 37

/* Version of the counting rules behind the stats block ("statsRevision").
 * 1: won Racing / Racing DM races count as completed. Profiles written
 *    before that only counted lost races there, so on load the wins are
 *    added to the completed counters once. Every writer stores the current
 *    revision, so the correction cannot be applied twice. */
#define PROFILE_STATS_REVISION 1

typedef struct profile_rank_def_s {
    const char *name;
    int minimumScore;
} profile_rank_def_t;

#define PROFILE_RANK_TABLE( ENTRY )       \
    ENTRY( "Rookie Driver", 0 )          \
    ENTRY( "Street Newbie", 50 )         \
    ENTRY( "Weekend Racer", 150 )        \
    ENTRY( "Track Learner", 350 )        \
    ENTRY( "Amateur Racer", 700 )        \
    ENTRY( "Street Racer", 1200 )        \
    ENTRY( "Semi-Pro Driver", 2000 )     \
    ENTRY( "Pro Racer", 3200 )           \
    ENTRY( "Elite Driver", 5000 )        \
    ENTRY( "Track Dominator", 7500 )     \
    ENTRY( "Master of Speed", 11000 )    \
    ENTRY( "Racing Legend", 16000 )      \
    ENTRY( "Asphalt King", 22000 )       \
    ENTRY( "Grand Champion", 30000 )     \
    ENTRY( "Q3Rally Icon", 40000 )

typedef struct profile_stats_s {
    /* ── Allgemein ───────────────────────────────────────────────────────── */
    double distanceKm;
    double fuelUsed;
    int    bestLapMs;
    int    kills;
    int    deaths;
    int    wins;
    int    playerScore;
    int    sprintWins;
    int    losses;
    int    flagCaptures;
    int    flagAssists;
    int    accuracyAwards;
    int    excellentAwards;
    int    impressiveAwards;
    int    perfectAwards;
    double topSpeedKph;
    int    damageDealt;
    int    damageTaken;
    char   mostUsedVehicle[PROFILE_MAX_VEHICLE];
    int    mostUsedVehicleTimeMs;
    int    gamesPlayed;

    /* ── GT_RACING ───────────────────────────────────────────────────────── */
    int    racingWins;
    int    racingPodiums;
    int    racingCompleted;
    int    racingTotalMs;

    /* ── GT_RACING_DM ────────────────────────────────────────────────────── */
    int    racingDmWins;
    int    racingDmPodiums;
    int    racingDmCompleted;
    int    racingDmTotalMs;

    /* ── GT_SPRINT ───────────────────────────────────────────────────────── */
    int    sprintCompleted;
    int    sprintBestMs;

    /* GT_DRAG: completed counts valid finishes, including solo practice. */
    int    dragWins;
    int    dragCompleted;
    int    dragBestMs;
    int    dragBestReactionMs;
    int    dragBestElapsedMs;

    /* ── GT_ELIMINATION ──────────────────────────────────────────────────── */
    int    eliminationWins;
    int    eliminationCompleted;
    int    eliminationTotalRoundsLasted;

    /* ── GT_LCS ──────────────────────────────────────────────────────────── */
    int    lcsWins;
    int    lcsCompleted;
    int    lcsTotalSurvivalMs;

    /* ── GT_HOTPOTATO ────────────────────────────────────────────────────── */
    int    hotPotatoWins;
    int    hotPotatoCompleted;
    int    hotPotatoPasses;     /* bombs handed on by ramming */

    /* ── GT_DERBY ────────────────────────────────────────────────────────── */
    int    derbyWins;
    int    derbyCompleted;
    int    derbyKills;

    /* ── GT_DEATHMATCH ───────────────────────────────────────────────────── */
    int    dmWins;
    int    dmCompleted;
    int    dmKills;

    /* ── GT_CTF ──────────────────────────────────────────────────────────── */
    int    ctfWins;
    int    ctfCompleted;
    int    ctfCaptures;

    /* ── GT_CTF4 ─────────────────────────────────────────────────────────── */
    int    ctf4Wins;
    int    ctf4Completed;
    int    ctf4Captures;

    /* ── GT_TEAM ─────────────────────────────────────────────────────────── */
    int    teamWins;
    int    teamCompleted;
    int    teamKills;

    /* ── GT_TEAM_RACING ──────────────────────────────────────────────────── */
    int    teamRacingWins;
    int    teamRacingCompleted;
    int    teamRacingPodiums;

    /* ── GT_TEAM_RACING_DM ───────────────────────────────────────────────── */
    int    teamRacingDmWins;
    int    teamRacingDmCompleted;
    int    teamRacingDmPodiums;

    /* ── GT_DOMINATION ───────────────────────────────────────────────────── */
    int    dominationWins;
    int    dominationCompleted;
    int    dominationZoneHoldMs;

    /* ── GT_KOTH ─────────────────────────────────────────────────────────── */
    int    kothWins;
    int    kothCompleted;
    int    kothZoneHoldMs;

    /* ── GT_AUTOBALL ─────────────────────────────────────────────────────── */
    int    autoballWins;
    int    autoballCompleted;
    int    autoballGoals;

    /* ── v0.9 achievements ───────────────────────────────────────────────── */
    int    nosUsedMs;         /* NOS burned, all modes */
    int    schoolGoldMask;    /* the driving school: bit n-1 = gold in lesson n */
    int    ghostBeaten;       /* Ghost Races finished faster than the ghost */
} profile_stats_t;

typedef struct profile_favorite_car_s {
    char model[PROFILE_MAX_FAVORITE_FIELD];
    char skin[PROFILE_MAX_FAVORITE_FIELD];
    char rim[PROFILE_MAX_FAVORITE_FIELD];
    char head[PROFILE_MAX_FAVORITE_FIELD];
    char plate[PROFILE_MAX_FAVORITE_FIELD];
} profile_favorite_car_t;

typedef struct profile_info_s {
    /* Stabiler Identifier — wird einmalig beim Erstellen des Profils generiert
     * und danach nie mehr verändert. Format: RFC 4122 UUID v4,
     * z.B. "a3f7c821-4b2e-4d9f-b1e0-9c8d7e6f5a4b" (36 Zeichen + '\0'). */
    char uuid[PROFILE_MAX_UUID];

    char name[PROFILE_MAX_NAME];
    char gender[PROFILE_MAX_GENDER];
    char birthDate[PROFILE_MAX_BIRTHDATE];
    char avatar[PROFILE_MAX_AVATAR];
    char country[PROFILE_MAX_COUNTRY];
    int  currentRank;
    int  highestRank;
    profile_favorite_car_t favoriteCars[PROFILE_MAX_FAVORITE_CARS];
} profile_info_t;

typedef struct profile_rank_s {
    int index;
    const profile_rank_def_t *current;
    const profile_rank_def_t *next;
} profile_rank_t;

#ifndef PROFILE_SHARED_IMPLEMENTATION
qboolean Profile_GetRankForScore( const profile_stats_t *stats,
                                 const profile_rank_def_t *rankDefs,
                                 int rankDefCount,
                                 profile_rank_t *outRank );
#endif

#ifdef PROFILE_SHARED_IMPLEMENTATION
static ID_INLINE qboolean Profile_GetRankForScore( const profile_stats_t *stats,
                                                  const profile_rank_def_t *rankDefs,
                                                  int rankDefCount,
                                                  profile_rank_t *outRank ) {
    int i;
    const profile_rank_def_t *current;
    const profile_rank_def_t *next;
    int currentIndex;

    if ( !stats || !rankDefs || rankDefCount <= 0 || !outRank ) {
        return qfalse;
    }

    current = &rankDefs[0];
    next = NULL;
    currentIndex = 0;

    for ( i = 0; i < rankDefCount; ++i ) {
        if ( stats->playerScore >= rankDefs[i].minimumScore ) {
            current = &rankDefs[i];
            currentIndex = i;
        } else {
            next = &rankDefs[i];
            break;
        }
    }

    outRank->index = currentIndex;
    outRank->current = current;
    outRank->next = next;

    return qtrue;
}
#endif /* PROFILE_SHARED_IMPLEMENTATION */

#endif /* PROFILE_SHARED_H */
