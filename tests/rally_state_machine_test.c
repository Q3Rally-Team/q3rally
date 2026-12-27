#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "../engine/code/game/g_rally_racetools.c"

// Globals required by included code
level_locals_t level;
gentity_t g_entities[MAX_GENTITIES];
gclient_t levelClients[MAX_CLIENTS];
vmCvar_t g_gametype;
vmCvar_t g_forceEngineStart;
vmCvar_t g_rallyReadyCheck;
vmCvar_t g_rallyIgnoreBots;

// Additional globals referenced elsewhere
vmCvar_t g_eliminationStartDelay;
vmCvar_t g_eliminationInterval;
vmCvar_t g_eliminationWarning;
vmCvar_t g_derbyMinPlayers;
vmCvar_t g_debugIntroCam;

static char lastCvarName[64];
static char lastCvarValue[64];
static char commandLog[16][128];
static int commandLogCount;
static int lastSoundIndex;
static qboolean rallyMode = qtrue;

/* Drag has its own production harness. Existing race paths must not delegate. */
void G_DragStarterThink(gentity_t *starter) {
    (void)starter;
    assert(!"Unexpected Drag start in a normal race");
}
int G_DragCompare(int a, int b) {
    (void)a; (void)b;
    assert(!"Unexpected Drag ranking in a normal race");
    return 0;
}

static const char *centerPrintLog[16];
static int centerPrintCount;
static vec3_t mockPlayerMins = {-16.0f, -16.0f, -24.0f};
static vec3_t mockPlayerMaxs = {16.0f, 16.0f, 40.0f};
static qboolean mockGroundAvailable = qtrue;
static float mockGroundMaxX = 999999.0f;
static float mockGroundZ = 0.0f;
static float mockGroundNormalZ = 1.0f;
static qboolean mockTraceStartSolid = qfalse;

static char vaBuffer[4][256];
static int vaIndex;

/* Intro route bookkeeping lives in g_rally_observer_cams.c. */
static int introRoutePendingCalls;
static qboolean introRoutePending;
static int introRouteDurationUpdates;
void G_RallyIntroRoute_SetPending( qboolean pending ) {
    introRoutePendingCalls++;
    introRoutePending = pending;
}
void G_RallyIntroRoute_UpdateDuration( void ) {
    introRouteDurationUpdates++;
}

char *va(char *format, ... ) {
    va_list args;
    vaIndex = (vaIndex + 1) % 4;
    va_start(args, format);
    vsnprintf(vaBuffer[vaIndex], sizeof(vaBuffer[vaIndex]), format, args);
    va_end(args);
    return vaBuffer[vaIndex];
}

int Com_sprintf(char *dest, int size, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(dest, size, fmt, args);
    va_end(args);
    return written;
}

void Q_strncpyz(char *dest, const char *src, int destsize) {
    if (destsize <= 0) {
        return;
    }
    strncpy(dest, src, destsize - 1);
    dest[destsize - 1] = '\0';
}

void G_SetOrigin(gentity_t *ent, vec3_t origin) {
    VectorCopy(origin, ent->r.currentOrigin);
    VectorCopy(origin, ent->s.pos.trBase);
}

void SetClientViewAngle(gentity_t *ent, vec3_t angle) {
    VectorCopy(angle, ent->client->ps.viewangles);
    VectorCopy(angle, ent->client->ps.damageAngles);
}

void G_RallyUpdateAllTeamTimes(void) {
}

int TeamCount(int ignoreClientNum, team_t team) {
    (void)ignoreClientNum;
    (void)team;
    return 0;
}

qboolean isRallyRace(void) {
    return rallyMode;
}

qboolean BG_GametypeIsLastStanding( int gametype ) {
    return gametype == GT_DERBY || gametype == GT_LCS || gametype == GT_HOTPOTATO;
}

qboolean isRaceObserver( int clientNum ) {
    (void)clientNum;
    return qfalse;
}

void trap_Cvar_Set( const char *var_name, const char *value ) {
    strncpy(lastCvarName, var_name, sizeof(lastCvarName) - 1);
    lastCvarName[sizeof(lastCvarName) - 1] = '\0';
    strncpy(lastCvarValue, value, sizeof(lastCvarValue) - 1);
    lastCvarValue[sizeof(lastCvarValue) - 1] = '\0';
}

void trap_SendServerCommand( int clientNum, const char *text ) {
    if (commandLogCount < 16) {
        snprintf(commandLog[commandLogCount], sizeof(commandLog[commandLogCount]), "%d:%s", clientNum, text);
        commandLogCount++;
    }
}

void trap_Trace( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask ) {
    (void)maxs;
    (void)passEntityNum;
    (void)contentmask;

    memset(results, 0, sizeof(*results));
    results->fraction = 1.0f;
    VectorCopy(end, results->endpos);

    if (start[0] == end[0] && start[1] == end[1] && start[2] == end[2]) {
        results->startsolid = mockTraceStartSolid;
        results->allsolid = mockTraceStartSolid;
        return;
    }

    /* only a trace straight down finds the ground; one along it (is a slot
     * in reach of the grid) runs free */
    if (start[0] != end[0] || start[1] != end[1]) {
        return;
    }

    if (!mockGroundAvailable || start[0] > mockGroundMaxX) {
        return;
    }

    results->fraction = 0.5f;
    VectorCopy(start, results->endpos);
    results->endpos[2] = mockGroundZ - (mins ? mins[2] : 0.0f);
    VectorSet(results->plane.normal, 0.0f, 0.0f, mockGroundNormalZ);
}

void G_LogPrintf(const char *fmt, ...) {
    (void)fmt;
}

void CenterPrint_All(const char *message) {
    if (centerPrintCount < 16) {
        centerPrintLog[centerPrintCount++] = message;
    }
}

void G_FreeEntity(gentity_t *ent) {
    if (ent) {
        ent->inuse = qfalse;
    }
}

gentity_t *SelectSpawnPoint(vec3_t avoidPoint, vec3_t origin, vec3_t angles, qboolean isbot) {
    (void)avoidPoint;
    (void)origin;
    (void)angles;
    (void)isbot;
    return NULL;
}

void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up ) {
    (void)angles;
    if ( forward ) {
        VectorSet( forward, 1.0f, 0.0f, 0.0f );
    }
    if ( right ) {
        VectorSet( right, 0.0f, 1.0f, 0.0f );
    }
    if ( up ) {
        VectorSet( up, 0.0f, 0.0f, 1.0f );
    }
}

void G_Printf(const char *fmt, ...) {
    (void)fmt;
}

void Rally_Sound( gentity_t *ent, int event, int channel, int soundIndex ) {
    (void)ent;
    (void)event;
    (void)channel;
    lastSoundIndex = soundIndex;
}

/* the driving school's starter (g_rally_tutorial.c): not a lesson here */
int G_Lesson_Starter( gentity_t *starter ) {
	(void)starter;
	return LESSON_START_NOW;
}

void G_Lesson_RaceStart( void ) {
}

int G_SoundIndex( char *name ) {
    (void)name;
    static int next = 1;
    return next++;
}

static gentity_t checkpoint;

gentity_t *G_Find (gentity_t *from, int fieldofs, const char *match) {
    (void)fieldofs;
    int start = 0;

    if (match && strcmp(match, "rally_checkpoint") == 0) {
        return checkpoint.inuse ? &checkpoint : NULL;
    }

    if (from) {
        start = (int)(from - g_entities) + 1;
    }

    for (int i = start; i < MAX_GENTITIES; ++i) {
        gentity_t *candidate = &g_entities[i];
        if (!candidate->inuse) {
            continue;
        }
        if (candidate->classname && match && strcmp(candidate->classname, match) == 0) {
            return candidate;
        }
    }

    return NULL;
}

qboolean SpotWouldTelefrag(gentity_t *spot) {
    vec3_t mins;
    vec3_t maxs;
    VectorAdd( spot->s.origin, mockPlayerMins, mins );
    VectorAdd( spot->s.origin, mockPlayerMaxs, maxs );

    for (int i = 0; i < MAX_GENTITIES; ++i) {
        gentity_t *other = &g_entities[i];
        if (!other->inuse || !other->client) {
            continue;
        }

        vec3_t otherMins;
        vec3_t otherMaxs;
        VectorAdd( other->s.origin, mockPlayerMins, otherMins );
        VectorAdd( other->s.origin, mockPlayerMaxs, otherMaxs );

        if (mins[0] <= otherMaxs[0] && maxs[0] >= otherMins[0]
            && mins[1] <= otherMaxs[1] && maxs[1] >= otherMins[1]
            && mins[2] <= otherMaxs[2] && maxs[2] >= otherMins[2]) {
            return qtrue;
        }
    }

    return qfalse;
}

void reset_environment(void) {
    memset(&level, 0, sizeof(level));
    memset(g_entities, 0, sizeof(g_entities));
    memset(levelClients, 0, sizeof(levelClients));
    memset(lastCvarName, 0, sizeof(lastCvarName));
    memset(lastCvarValue, 0, sizeof(lastCvarValue));
    commandLogCount = 0;
    centerPrintCount = 0;
    lastSoundIndex = 0;
    rallyMode = qtrue;
    mockGroundAvailable = qtrue;
    mockGroundMaxX = 999999.0f;
    mockGroundZ = 0.0f;
    mockGroundNormalZ = 1.0f;
    mockTraceStartSolid = qfalse;
    checkpoint.number = 1;
    checkpoint.classname = "rally_checkpoint";
    checkpoint.inuse = qtrue;
    level.clients = levelClients;
    level.maxclients = MAX_CLIENTS;
    level.gentities = g_entities;
    g_rallyReadyCheck.integer = 1;
    g_rallyIgnoreBots.integer = 0;
}

void test_elimination_configuration_initial_setup(void) {
    reset_environment();
    g_gametype.integer = GT_ELIMINATION;
    g_forceEngineStart.integer = 10;

    G_RallyConfigureElimination(4);

    assert(level.eliminationSetupComplete == qtrue);
    assert(level.eliminationInitialPlayers == 4);
    assert(level.eliminationPlayersRemaining == 4);
    assert(level.eliminationRound == 0);
    assert(strcmp(lastCvarName, "laplimit") == 0);
    assert(strcmp(lastCvarValue, "3") == 0);
}

void test_elimination_configuration_minimum_laps(void) {
    reset_environment();
    g_gametype.integer = GT_ELIMINATION;

    G_RallyConfigureElimination(0);
    assert(level.numberOfLaps == 1);
    assert(strcmp(lastCvarValue, "1") == 0);
}

void test_race_countdown_sequence(void) {
    reset_environment();
    g_gametype.integer = GT_RACING;
    g_forceEngineStart.integer = 30;

    gentity_t starter = {0};
    starter.think = RallyStarter_Think;
    starter.number = 0;
    starter.classname = "rally_starter";

    g_entities[0].inuse = qtrue;
    g_entities[0].client = &levelClients[0];
    g_entities[0].classname = "player";
    g_entities[0].ready = qtrue;
    g_entities[0].client->sess.sessionTeam = TEAM_RED;

    level.clients = levelClients;
    level.maxclients = MAX_CLIENTS;
    level.gentities = g_entities;
    level.time = 8000;
    level.startTime = 0;

    RallyStarter_Think(&starter);
    assert(starter.number == 3);
    assert(starter.pain_debounce_time == level.time);
    assert(commandLogCount == 0);

    int base_time = starter.pain_debounce_time;

    level.time = base_time + 2001;
    RallyStarter_Think(&starter);
    assert(commandLogCount >= 1);
    assert(strstr(commandLog[0], "rc \"3\" 3") != NULL);

    level.time = base_time + 3005;
    RallyStarter_Think(&starter);
    assert(strstr(commandLog[1], "rc \"2\" 2") != NULL);

    level.time = base_time + 4005;
    RallyStarter_Think(&starter);
    assert(strstr(commandLog[2], "rc \"1\" 1") != NULL);

    level.time = base_time + 5005;
    RallyStarter_Think(&starter);
    assert(level.startRaceTime == level.time);
    assert(starter.think == RallyRace_Think);
    assert(strstr(commandLog[3], "raceTime") != NULL);
    assert(strstr(commandLog[4], "rc \"GO!\" 0") != NULL);
    assert(lastSoundIndex != 0);
}

void test_race_positions_remain_unique_after_sorted_insertions(void) {
    int client;
    int expectedPositions[4] = { 3, 1, 2, 4 };
    float distances[4] = { 100.0f, 0.0f, 40.0f, 150.0f };

    reset_environment();
    g_gametype.integer = GT_ELIMINATION;
    VectorClear(checkpoint.s.origin);

    for (client = 0; client < 4; ++client) {
        g_entities[client].inuse = qtrue;
        g_entities[client].classname = "player";
        g_entities[client].number = 1;
        g_entities[client].currentLap = 1;
        g_entities[client].s.clientNum = client;
        g_entities[client].client = &levelClients[client];
        g_entities[client].client->sess.sessionTeam = TEAM_FREE;
        g_entities[client].client->ps.stats[STAT_POSITION] = 0;
        VectorSet(g_entities[client].r.currentOrigin, distances[client], 0.0f, 0.0f);
    }

    /* An eliminated driver must leave no stale link in the live order. */
    g_entities[4].inuse = qtrue;
    g_entities[4].classname = "player";
    g_entities[4].client = &levelClients[4];
    g_entities[4].client->sess.sessionTeam = TEAM_FREE;
    g_entities[4].client->finishRaceTime = 1000;
    g_entities[4].client->ps.stats[STAT_POSITION] = 5;
    g_entities[4].carBehind = &g_entities[0];

    CalculatePlayerPositions();

    for (client = 0; client < 4; ++client) {
        assert(g_entities[client].client->ps.stats[STAT_POSITION] == expectedPositions[client]);
    }
    assert(g_entities[4].carBehind == NULL);
    assert(g_entities[4].client->ps.stats[STAT_POSITION] == 5);
}

void test_single_player_skips_ready_check(void) {
    reset_environment();
    g_gametype.integer = GT_SINGLE_PLAYER;
    g_forceEngineStart.integer = 30;
    g_rallyReadyCheck.integer = 0;

    gentity_t starter = {0};
    starter.think = RallyStarter_Think;
    starter.number = 0;
    starter.classname = "rally_starter";

    g_entities[0].inuse = qtrue;
    g_entities[0].client = &levelClients[0];
    g_entities[0].classname = "player";
    g_entities[0].ready = qfalse;
    g_entities[0].client->sess.sessionTeam = TEAM_RED;

    level.time = 8000;
    level.startTime = 0;

    RallyStarter_Think(&starter);

    assert(starter.number == 3);
    assert(starter.pain_debounce_time == level.time);
}

void test_ignoring_bots_prevents_ready_count(void) {
    reset_environment();
    g_gametype.integer = GT_RACING;
    g_forceEngineStart.integer = 30;
    g_rallyIgnoreBots.integer = 1;

    gentity_t starter = {0};
    starter.think = RallyStarter_Think;
    starter.number = 0;
    starter.classname = "rally_starter";

    g_entities[0].inuse = qtrue;
    g_entities[0].client = &levelClients[0];
    g_entities[0].classname = "player";
    g_entities[0].ready = qtrue;
    g_entities[0].r.svFlags |= SVF_BOT;
    g_entities[0].client->sess.sessionTeam = TEAM_RED;

    level.time = 8000;
    level.startTime = 0;

    RallyStarter_Think(&starter);

    assert(starter.number == 0);
    assert(starter.pain_debounce_time == 0);
}

void test_checkpointless_map_waits_for_player_before_start(void) {
    reset_environment();
    g_gametype.integer = GT_RACING;
    g_forceEngineStart.integer = 30;
    checkpoint.inuse = qfalse;

    gentity_t starter = {0};
    starter.think = RallyStarter_Think;
    starter.number = 0;
    starter.classname = "rally_starter";

    level.time = 9000;
    level.startTime = 0;

    RallyStarter_Think(&starter);

    assert(level.startRaceTime == 0);
    assert(commandLogCount == 0);
}

void test_checkpointless_map_starts_with_non_spectator_even_if_marked_observer(void) {
    reset_environment();
    g_gametype.integer = GT_RACING;
    g_forceEngineStart.integer = 30;
    checkpoint.inuse = qfalse;

    g_entities[0].inuse = qtrue;
    g_entities[0].client = &levelClients[0];
    g_entities[0].classname = "player";
    g_entities[0].client->sess.sessionTeam = TEAM_RED;
    g_entities[0].raceObserver = qtrue;

    gentity_t starter = {0};
    starter.think = RallyStarter_Think;
    starter.number = 0;
    starter.classname = "rally_starter";

    level.time = 9000;
    level.startTime = 0;

    RallyStarter_Think(&starter);

    assert(level.startRaceTime == level.time);
    assert(commandLogCount >= 1);
}

void test_overflow_grid_spawn_lines_up_behind_the_grid(void) {
    reset_environment();
    g_gametype.integer = GT_RACING;

    // Define two grid spots that are both occupied to force overflow placement
    g_entities[1].inuse = qtrue;
    g_entities[1].classname = "info_player_start";
    g_entities[1].number = 1;
    VectorSet(g_entities[1].s.origin, 0.0f, 0.0f, 0.0f);
    VectorSet(g_entities[1].s.angles, 0.0f, 0.0f, 0.0f);

    g_entities[2].inuse = qtrue;
    g_entities[2].classname = "info_player_start";
    g_entities[2].number = 2;
    VectorSet(g_entities[2].s.origin, 0.0f, 192.0f, 0.0f);
    VectorSet(g_entities[2].s.angles, 0.0f, 0.0f, 0.0f);

    g_entities[3].inuse = qtrue;
    g_entities[3].classname = "player";
    g_entities[3].client = &levelClients[3];
    VectorSet(g_entities[3].s.origin, 0.0f, 0.0f, 0.0f);

    g_entities[4].inuse = qtrue;
    g_entities[4].classname = "player";
    g_entities[4].client = &levelClients[4];
    VectorSet(g_entities[4].s.origin, 0.0f, 192.0f, 0.0f);

    g_entities[5].inuse = qtrue;
    g_entities[5].classname = "player";
    g_entities[5].client = &levelClients[5];

    vec3_t origin;
    vec3_t angles;
    gentity_t *selected = SelectGridPositionSpawn(&g_entities[5], origin, angles, qfalse);

    assert(selected != &g_entities[1]);
    assert(selected != &g_entities[2]);
    assert(SpotWouldTelefrag(selected) == qfalse);
    // no centre print for the driver
    assert(commandLogCount == 0);

    // one row behind the grid, in one of its two lanes
    assert(origin[0] < -100.0f);
    assert(origin[1] == 0.0f || origin[1] == 192.0f);
}

void test_overflow_grid_spawn_skips_slots_without_ground(void) {
    reset_environment();
    g_gametype.integer = GT_RACING;

    g_entities[1].inuse = qtrue;
    g_entities[1].classname = "info_player_start";
    g_entities[1].number = 1;
    VectorSet(g_entities[1].s.origin, 0.0f, 0.0f, 0.0f);
    VectorSet(g_entities[1].s.angles, 0.0f, 0.0f, 0.0f);

    g_entities[2].inuse = qtrue;
    g_entities[2].classname = "info_player_start";
    g_entities[2].number = 2;
    VectorSet(g_entities[2].s.origin, 0.0f, 192.0f, 0.0f);
    VectorSet(g_entities[2].s.angles, 0.0f, 0.0f, 0.0f);

    g_entities[3].inuse = qtrue;
    g_entities[3].classname = "player";
    g_entities[3].client = &levelClients[3];
    VectorSet(g_entities[3].s.origin, 0.0f, 0.0f, 0.0f);

    g_entities[4].inuse = qtrue;
    g_entities[4].classname = "player";
    g_entities[4].client = &levelClients[4];
    VectorSet(g_entities[4].s.origin, 0.0f, 192.0f, 0.0f);

    g_entities[5].inuse = qtrue;
    g_entities[5].classname = "player";
    g_entities[5].client = &levelClients[5];

    mockGroundMaxX = -300.0f;

    vec3_t origin;
    vec3_t angles;
    gentity_t *selected = SelectGridPositionSpawn(&g_entities[5], origin, angles, qfalse);

    assert(selected != NULL);
    assert(origin[0] <= -300.0f);
    assert(origin[2] > mockGroundZ);
}

void test_unnumbered_grid_starts_use_map_order_before_overflow(void) {
    reset_environment();
    g_gametype.integer = GT_RACING;

    g_entities[1].inuse = qtrue;
    g_entities[1].classname = "info_player_start";
    VectorSet(g_entities[1].s.origin, 0.0f, 0.0f, 0.0f);
    VectorSet(g_entities[1].s.angles, 0.0f, 180.0f, 0.0f);

    g_entities[2].inuse = qtrue;
    g_entities[2].classname = "info_player_start";
    VectorSet(g_entities[2].s.origin, 192.0f, 0.0f, 0.0f);
    VectorSet(g_entities[2].s.angles, 0.0f, 180.0f, 0.0f);

    g_entities[3].inuse = qtrue;
    g_entities[3].classname = "info_player_start";
    VectorSet(g_entities[3].s.origin, 384.0f, 0.0f, 0.0f);
    VectorSet(g_entities[3].s.angles, 0.0f, 180.0f, 0.0f);

    g_entities[4].inuse = qtrue;
    g_entities[4].classname = "player";
    g_entities[4].client = &levelClients[4];
    VectorSet(g_entities[4].s.origin, 0.0f, 0.0f, 0.0f);

    g_entities[5].inuse = qtrue;
    g_entities[5].classname = "player";
    g_entities[5].client = &levelClients[5];

    vec3_t origin;
    vec3_t angles;
    gentity_t *selected = SelectGridPositionSpawn(&g_entities[5], origin, angles, qfalse);

    assert(selected == &g_entities[2]);
    assert(origin[0] == g_entities[2].s.origin[0]);
    assert(commandLogCount == 0);
}

static void test_intro_handover_levels_camera_on_sloped_grid(void) {
    gclient_t *client;
    reset_environment();
    level.maxclients = 1;
    g_entities[0].inuse = qtrue;
    g_entities[0].client = client = &levelClients[0];
    client->sess.sessionTeam = TEAM_FREE;
    VectorSet(client->ps.viewangles, 12, 90, 9);
    VectorSet(client->ps.origin, 100, 200, 50);
    client->pers.cmd.angles[PITCH] = 123;
    client->pers.cmd.angles[ROLL] = 456;
    G_RallySnapshotIntroGridPositions();
    VectorSet(client->ps.origin, 900, 900, 900);
    G_RallyIntroCountdownHandover();
    assert(client->ps.origin[0] == 100);
    assert(client->ps.viewangles[PITCH] == 12 && client->ps.viewangles[ROLL] == 9);
    assert(client->ps.damageAngles[PITCH] == 0 && client->ps.damageAngles[ROLL] == 0);
    assert(client->ps.damageAngles[YAW] == 90);
    assert(client->ps.delta_angles[PITCH] + client->pers.cmd.angles[PITCH] == 0);
    assert(client->ps.delta_angles[ROLL] + client->pers.cmd.angles[ROLL] == 0);
}

int main(void) {
    test_intro_handover_levels_camera_on_sloped_grid();
    test_elimination_configuration_initial_setup();
    test_elimination_configuration_minimum_laps();
    test_race_countdown_sequence();
    test_race_positions_remain_unique_after_sorted_insertions();
    test_single_player_skips_ready_check();
    test_ignoring_bots_prevents_ready_count();
    test_checkpointless_map_waits_for_player_before_start();
    test_checkpointless_map_starts_with_non_spectator_even_if_marked_observer();
    test_overflow_grid_spawn_lines_up_behind_the_grid();
    test_overflow_grid_spawn_skips_slots_without_ground();
    test_unnumbered_grid_starts_use_map_order_before_overflow();
    printf("ok\n");
    return 0;
}
vec3_t vec3_origin = {0, 0, 0};

qboolean isRallyNonDMRace(void) {
    return rallyMode;
}

void CalculateRanks(void) {}

gentity_t *G_Spawn(void) {
    static gentity_t dummy;
    memset(&dummy, 0, sizeof(dummy));
    return &dummy;
}

void G_UpdatePlayerAchievementProgress(int clientNum, int achievementId, float progress) {
    // Mock implementation for testing
}
