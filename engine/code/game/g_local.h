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
// g_local.h -- local definitions for game module

#include "../qcommon/q_shared.h"
#include "../qcommon/rally_physics.h"
#include "bg_public.h"
#include "bg_ladder.h"
#include "profile_shared.h"
#include "g_public.h"
#include "g_profile_speed.h"

//==================================================================

// the "gameversion" client command will print this plus compile date
#define	GAMEVERSION	BASEGAME

#define BODY_QUEUE_SIZE		8

#define INFINITE			1000000

#define	FRAMETIME			100					// msec
#define	EVENT_VALID_MSEC	300
#define	CARNAGE_REWARD_TIME	3000
#define REWARD_SPRITE_TIME	2500

#define	INTERMISSION_DELAY_TIME	1000
#define	SP_INTERMISSION_DELAY_TIME	5000

// gentity->flags
#define	FL_GODMODE				0x00000010
#define	FL_NOTARGET				0x00000020
#define	FL_TEAMSLAVE			0x00000400	// not the first on the team
#define FL_NO_KNOCKBACK			0x00000800
#define FL_DROPPED_ITEM			0x00001000
#define FL_NO_BOTS				0x00002000	// spawn point not for bot use
#define FL_NO_HUMANS			0x00004000	// spawn point just for bots
#define FL_FORCE_GESTURE		0x00008000	// force gesture on client
// STONELANCE
#define FL_EXTRA_BBOX			0x00010000


// scripted map object type
#define	SMOT_GENERIC			0
#define	SMOT_EXPLOSIVE			1
#define	SMOT_POISONOUS			2
#define	SMOT_BIOHAZARDOUS		3
#define	SMOT_FLAMABLE			4
#define	SMOT_OIL				5
#define	SMOT_PYLON				6
// END

// movers are things like doors, plats, buttons, etc
typedef enum {
	MOVER_POS1,
	MOVER_POS2,
	MOVER_1TO2,
	MOVER_2TO1,

	// Rotating Doors
	ROTATOR_POS1,
	ROTATOR_POS2,
	ROTATOR_1TO2,
	ROTATOR_2TO1
} moverState_t;

typedef enum {
	RACE_STATE_NONE = 0,
	RACE_STATE_INTRO_CAM,
	RACE_STATE_COUNTDOWN,
	RACE_STATE_RUNNING
} raceState_t;

#define SP_PODIUM_MODEL		"models/mapobjects/podium/podium4.md3"

//============================================================================

typedef struct gentity_s gentity_t;
typedef struct gclient_s gclient_t;

typedef enum {
	RALLY_OBJECT_INERTIA_BOX = 0,
	RALLY_OBJECT_INERTIA_SPHERE,
	RALLY_OBJECT_INERTIA_CYLINDER_X,
	RALLY_OBJECT_INERTIA_CYLINDER_Y,
	RALLY_OBJECT_INERTIA_CYLINDER_Z
} rallyObjectInertiaShape_t;

struct gentity_s {
	entityState_t	s;				// communicated by server to clients
	entityShared_t	r;				// shared by both the server system and game

	// DO NOT MODIFY ANYTHING ABOVE THIS, THE SERVER
	// EXPECTS THE FIELDS IN THAT ORDER!
	//================================

	struct gclient_s	*client;			// NULL if not a client

	qboolean	inuse;
	qboolean	bpdLoaded;             // this checkpoint was populated from the map's BPD file
	int			bpdIndex;               // stable authored checkpoint id; unlike number, not reversed at race setup

	char		*classname;			// set in QuakeEd
	int			spawnflags;			// set in QuakeEd

	qboolean	neverFree;			// if true, FreeEntity will only unlink
									// bodyque uses this

	int			flags;				// FL_* variables

	char		*model;
	char		*model2;
	int			freetime;			// level.time when the object was freed
	
	int			eventTime;			// events will be cleared EVENT_VALID_MSEC after set
	qboolean	freeAfterEvent;
	qboolean	unlinkAfterEvent;

	qboolean	physicsObject;		// if true, it can be pushed by movers and fall off edges
									// all game items are physicsObjects, 
	float		physicsBounce;		// 1.0 = continuous bounce, 0.0 = no bounce
	int			clipmask;			// brushes with this content value will be collided against
									// when moving.  items and corpses do not collide against
									// players, for instance

	// movers
	moverState_t moverState;
	int			soundPos1;
	int			sound1to2;
	int			sound2to1;
	int			soundPos2;
	int			soundLoop;
	gentity_t	*parent;
	gentity_t	*nextTrain;
	gentity_t	*prevTrain;
	vec3_t		pos1, pos2;

	char		*message;

	int			timestamp;		// body queue sinking, etc

	char		*target;
	char		*target2;
	char		*targetname;
	char		*team;
	char		*targetShaderName;
	char		*targetShaderNewName;
	gentity_t	*target_ent;

	float		speed;
	vec3_t		movedir;

	int			nextthink;
	void		(*think)(gentity_t *self);
	void		(*reached)(gentity_t *self);	// movers call this when hitting endpoint
	void		(*blocked)(gentity_t *self, gentity_t *other);
	void		(*touch)(gentity_t *self, gentity_t *other, trace_t *trace);
	void		(*use)(gentity_t *self, gentity_t *other, gentity_t *activator);
	void		(*pain)(gentity_t *self, gentity_t *attacker, int damage);
	void		(*die)(gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int mod);

	int			pain_debounce_time;
	int			fly_sound_debounce_time;	// wind tunnel
	int			last_move_time;

	int			health;

	qboolean	takedamage;

	int			damage;
	int			breakableDamageFilter;	// func_breakable damage filter bitmask (0 = allow all)
	int			breakableMaxHealth;	// func_breakable baseline health for stage calculations
	int			breakableStages;		// number of pre-break stages to emit (0 disables staged destruction)
	int			breakableStageEffects;	// staged effect bitmask (1=debris pulse, 2=explosion pulse)
	int			splashDamage;	// quad will increase this without increasing radius
	int			splashRadius;
	int			methodOfDeath;
	int			splashMethodOfDeath;

	int			count;

	gentity_t	*chain;
	gentity_t	*enemy;
	gentity_t	*activator;
	gentity_t	*teamchain;		// next entity in team
	gentity_t	*teammaster;	// master of the team

#ifdef MISSIONPACK
	int			kamikazeTime;
	int			kamikazeShockTime;
#endif

	int			watertype;
	int			waterlevel;

	int			noise_index;

	// timing variables
	float		wait;
	float		random;
	float   distance;    // Rotating Doors

	gitem_t		*item;			// for bonus items

// STONELANCE
	// map object variables
	int			number;			// for checkpoints
	int			laps;			// for startfinish

	// hazard variables
	int			freeAfterTime;

	// UPDATE - move these to client?
	// race variables
	int			currentLap;		// go into client?
//	int			currentPosition;// changed to a stat
//	int			finishRaceTime;	// move to client
	int			updateTime;		// go into client?
	gentity_t	*carBehind;		// go into client?
	qboolean	ready;			// ready to race, UPDATE - use ready for map restart instead?
	qboolean	raceObserver;	// go into client?
	int			spotflags;

	/* the tutorial (g_rally_tutorial.c): a station's card, a trigger's test */
	int			tutorialStation, tutorialGot, tutorialSince, tutorialLast;
	float		tutorialMin, tutorialMax;
	char		*tutorialTitle, *tutorialText, *tutorialWhat, *tutorialStatus, *tutorialSpotName;
	int			tutorialNextCheckpoint;

	// physics
	int			pDebug;

	// physics for scripted objects
	vec3_t		angularMomentum;
	vec3_t		lastNonZeroVelocity;
	vec3_t		netForce;
	vec3_t		netMoment;
	int			physicsAccumulatorMsec;
	int			physicsQuietSince;
	int			scriptedDebugImpactLogTime;
	int			scriptedDebugTraceLogTime;
	int			scriptedDebugGroundLogTime;
	qboolean	physicsSleeping;
	qboolean	physicsGrounded;

	qboolean	replayCopy;		// an end-screen replay copy (g_replay.c)

	// general scripted objects
	qboolean	moveable;
	int			mass;
	rallyObjectInertiaShape_t inertiaShape;
	float		elasticity;
	float		friction;
	float		rollingFriction;
	float		spinningFriction;
	float		vehicleImpactScale;
	float		weaponImpactScale;
	/* Autoball / ball-style scripted objects (Bullet backend) */
	int			collisionShape;		/* rallyPhysicsShape_t */
	float		ballRadius;			/* sphere radius in units, 0 = unused */
	qboolean	neverSleep;			/* keep the body awake permanently */
	float		maxSpeed;			/* linear speed cap in units/s, 0 = none */
	float		vehicleLift;		/* minimum upward share of a car contact, 0..1 */
	float		vehicleVerticalScale;	/* scales the upward share of a car contact, 1 = unchanged */
	vec3_t		ballHome;			/* reset position (kick-off spot) */
	int			ballLastToucher;	/* client number of the last car touch, -1 = none */
	int			ballLastTouchTime;	/* level.time of that touch */
	int			ballTouchClient[4];	/* recent distinct touchers, newest first, -1 = empty */
	int			ballTouchTime[4];
	int			ballPendingClient;	/* touch whose shot/save result is judged next frame */
	int			ballPendingTime;
	int			ballPendingThreat;	/* goal (defending team) the ball was heading for before it */
	int			ballHitSoundTime;
	vec3_t		ballPrevVelocity;	/* last frame, for wall/floor bounce sounds */
	int			ballStillSince;		/* level.time since no car touched it (away from its spot), 0 = active */
	int			ballSolidSince;		/* level.time its centre got stuck in solid, 0 = free */
	int			ballRescueTime;		/* level.time of its last rescue */
	int			ballDebugLogTime;	/* rate limit for g_autoballDebug */
	/* scripted props (roadside objects): sounds, hazards, reset */
	int			propHitSound;		/* sound index played on impacts, 0 = none */
	int			propDestroySound;	/* sound index played when destroyed, 0 = none */
	int			propHitSoundTime;	/* no further hit sound before this level.time */
	int			propContactTime;	/* last car contact (level.time) */
	float		propContactSoundSpeed;	/* impact speed of the last car hit sound */
	int			propDamageTime;		/* no further ramming damage before this level.time */
	vec3_t		propPrevVelocity;	/* last frame, for bounce sounds */
	int			propLastTouchTime;	/* level.time of the last car or weapon contact */
	int			propLastAttacker;	/* client that last hit it, -1 = none */
	int			propHazard;			/* hazard_t released when hit or destroyed */
	int			propLeakUntil;		/* leaking hazard until this level.time */
	int			propLeakNext;		/* next hazard drop while leaking */
	int			propPoisonNext;		/* next poison damage tick while leaking */
	qboolean	propMoveable;		/* physics mode at spawn (destruction clears moveable) */
	qboolean	propHomeSet;		/* home captured; it settles once after spawn */
	qboolean	propHomeSettled;
	vec3_t		propHome;			/* where the reset puts it back */
	vec3_t		propHomeAngles;
	int			propResetMs;		/* back home after resting this long away from it, 0 = never */
	int			propRespawnMs;		/* destroyed props come back after this, 0 = never */
	int			propRestSince;		/* level.time since it rests away from home, 0 = not resting */
	int			propDeadSince;		/* level.time it was destroyed */
	int			propSpawnTime;		/* level.time it spawned */
	vec3_t		*collisionHullVerts;
	int		collisionHullVertCount;
	vec3_t	collisionHullMins;
	vec3_t	collisionHullMaxs;
	char		*script;
	int			maxHealth;

	// scripted object sounds
	int			hitSound;
	int			destroySound;
	int			postSoundLoop;
	int			preSoundLoop;

	// collision detection
	gentity_t	*frontBounds;
	gentity_t	*rearBounds;
// END
};


typedef enum {
        CON_DISCONNECTED,
        CON_CONNECTING,
        CON_CONNECTED
} clientConnected_t;

typedef struct ghostRecord_s {
        char    vehicleClass[MAX_QPATH];
        char    path[MAX_QPATH];
        int     bestTimeMs;
        qboolean hasVariantData;
        qboolean ambiguousLegacy;
        qboolean clean;         // "clean 1": Ghost Race lap without reset (preferred route)
        qboolean hasPhysicsVersion;
        qboolean hasMapChecksum;
        int physicsVersion;
        int mapChecksum;
} ghostRecord_t;

#define MAX_GHOST_BOT_WAYPOINTS 4096
#define MAX_BOT_PATH_NODES 4096
#define MAX_BOT_PATH_ROUTES 64

typedef struct ghostWaypoint_s {
	vec3_t	origin;
	int	timeOffset;
	qboolean required;	// start, finish, or interpolated checkpoint crossing
} ghostWaypoint_t;

typedef enum {
	GHOST_LINE_BASE = 0,
	GHOST_LINE_RACE,
	GHOST_LINE_DEFENSIVE,
	GHOST_LINE_SAFE,
	GHOST_LINE_FAMILY_COUNT
} ghostRouteLineFamily_t;

typedef struct ghostRouteLineProfile_s {
	float speedScale;
} ghostRouteLineProfile_t;

typedef struct ghostRouteSegment_s {
	int nextCheckpoint;       // active course gate; prevents skipping a missed gate
	float recommendedSpeed;
	float curvature;
	ghostRouteLineProfile_t lines[GHOST_LINE_FAMILY_COUNT];
} ghostRouteSegment_t;

typedef struct ghostBotRoute_s {
	char	path[MAX_QPATH];
	int	bestTimeMs;
	int	numWaypoints;
	int	numSegments;
	qboolean valid;
	qboolean clean;
	qboolean closed;           // driving topology; playback samples stay unchanged
	qboolean fromMapPath;
	qboolean fromBezierPath;
	float corridorWidth;       // zero: unknown, require runtime traces for offsets
	ghostWaypoint_t waypoints[MAX_GHOST_BOT_WAYPOINTS];
	ghostRouteSegment_t segments[MAX_GHOST_BOT_WAYPOINTS - 1];
} ghostBotRoute_t;

// The active BPD path uses the sampled-route shape also used by Ghost playback.
typedef ghostBotRoute_t botRaceRoute_t;
typedef struct {
	int segment;
	int targetIndex;
	vec3_t target;
	vec3_t tangent;
	float distance;
	float targetSpeed;
	float curvature;
} botRaceGuidance_t;

typedef struct botPathNode_s {
	vec3_t	origin;
	float	width;
	float	targetSpeed;
	float	effectiveWidth;
} botPathNode_t;

typedef struct botPathSegment_s {
	vec3_t	direction;
	float	length;
	float	curvature;
	float	recommendedSpeed;
	float	width;
} botPathSegment_t;

typedef struct botPathRoute_s {
	char	name[MAX_QPATH];
	int	numNodes;
	int	numSegments;
	qboolean valid;
	botPathNode_t nodes[MAX_BOT_PATH_NODES];
	botPathSegment_t segments[MAX_BOT_PATH_NODES - 1];
} botPathRoute_t;

typedef enum {
	SPECTATOR_NOT,
	SPECTATOR_FREE,
	SPECTATOR_FOLLOW,
// STONELANCE
	SPECTATOR_OBSERVE,
// END
	SPECTATOR_SCOREBOARD
} spectatorState_t;

typedef enum {
	TEAM_BEGIN,		// Beginning a team game, spawn at base
	TEAM_ACTIVE		// Now actively playing
} playerTeamStateState_t;

typedef struct {
	playerTeamStateState_t	state;

	int			location;

	int			captures;
	int			basedefense;
	int			carrierdefense;
	int			flagrecovery;
	int			fragcarrier;
	int			assists;

	float		lasthurtcarrier;
	float		lastreturnedflag;
	float		flagsince;
	float		lastfraggedcarrier;
} playerTeamState_t;

// client data that stays across multiple levels or tournament restarts
// this is achieved by writing all the data to cvar strings at game shutdown
// time and reading them back at connection time.  Anything added here
// MUST be dealt with in G_InitSessionData() / G_ReadSessionData() / G_WriteSessionData()
typedef struct {
	team_t		sessionTeam;
	int			spectatorNum;		// for determining next-in-line to play
	spectatorState_t	spectatorState;
// STOENLANCE
	qboolean	spectatorWilling;	// for determining if the spectator should remain
									// a spectator at the beginning of the next race
// END
	int			spectatorClient;	// for chasecam and follow mode
	int			wins, losses;		// tournament stats
	qboolean	teamLeader;			// true when this client is a team leader
	qboolean	headlights;			// headlight state persists across restarts
} clientSession_t;

//
#define MAX_NETNAME			36
#define	MAX_VOTE_COUNT		3

// client data that stays across multiple respawns, but is cleared
// on each level change or team change at ClientBegin()
typedef struct {
	clientConnected_t	connected;	
	usercmd_t	cmd;				// we would lose angles if not persistant
	qboolean	localClient;		// true if "ip" info key is "localhost"
	qboolean	initialSpawn;		// the first spawn should be at a cool location
	qboolean	predictItemPickup;	// based on cg_predictItems userinfo
	qboolean	pmoveFixed;			//
	char		netname[MAX_NETNAME];
	int			maxHealth;			// for handicapping
	int			enterTime;			// level.time the client entered the game
	playerTeamState_t teamState;	// status in teamplay games
	int			voteCount;			// to prevent people from constantly calling votes
	int			lastVoteTime;		// level.time of the last vote this client called (g_voteDelay)
	int			teamVoteCount;		// to prevent people from constantly calling votes
	qboolean	teamInfo;			// send team overlay updates?
// STONELANCE
	int			controlMode;		// control mode
    int         autoDrop;           // autodrop
	qboolean	manualShift;		// shift manually?
	int			transmissionMode;	// automatic/manual gearbox mode
	char                    vehicleClass[MAX_QPATH];
	vec3_t                  vehicleCollisionMins;
	vec3_t                  vehicleCollisionMaxs;
	qboolean                vehicleCollisionBoundsFromMD3;
        qboolean        profileRacePlacementPenalized; // profile penalty for poor race placement already applied
        qboolean        profileRacePlacementRecorded;  // race placement score/podium already processed for this match
        qboolean        profileMatchOutcomeRecorded;   // win/loss scoring already processed for this match
        char            uuid[PROFILE_MAX_UUID];         // cl_uuid aus dem Userinfo; leer wenn kein UUID-Client
// END
	// Autoball match stats and rate limits (survive respawns, reset per map)
	int			autoballGoals;
	int			autoballAssists;
	int			autoballSaves;
	int			autoballShots;
	int			autoballDemos;
	int			autoballTouchPointTime;	// last time a ball touch earned points
	int			autoballShotTime;		// last shot award
	int			autoballSaveTime;		// last save award
	int			autoballBestShot;		// hardest ball speed after a touch, km/h
	/* the tutorial (g_rally_tutorial.c): kept through respawns */
	int			tutorialStart;			// level.time at the start line
	int			tutorialPausedMs;		// time spent on the station cards
	int			tutorialPauseStart;		// a station's card is up: the car stands still
	int			tutorialDone;			// that card's target_tutorial (entity number), 0: none
	int			tutorialSpot;			// the next station's start for ClientSpawn, 0: none
	float		lessonScore;			// a driving school lesson: the measured value (speed, stop)
	qboolean	lessonScored;
} clientPersistant_t;


// this structure is cleared on each ClientSpawn(),
// except for 'client->pers' and 'client->sess'
struct gclient_s {
	// ps MUST be the first element, because the server expects it
	playerState_t	ps;				// communicated by server to clients

	// the rest of the structure is private to game
	clientPersistant_t	pers;
	clientSession_t		sess;

	qboolean	readyToExit;		// wishes to leave the intermission
	qboolean	introCamSkipSent;	// prevents repeated client skip commands while Fire is held

	qboolean	noclip;

	int			lastCmdTime;		// level.time of last usercmd_t, for EF_CONNECTION
									// we can't just use pers.lastCommand.time, because
									// of the g_sycronousclients case
	int			buttons;
	int			oldbuttons;
	int			latched_buttons;

	vec3_t		oldOrigin;

	// Exact zone and applied amount of the strongest Derby car impact this frame.
	carHitZone_t derbyDamageZone;
	int derbyDamageZoneDamage;
	int derbyLastRamTime;
	int potatoPasses;		// Hot Potato: bombs this car handed on
	/* following copies the followed car's playerState for the snapshot. His
	 * score, kills and place go in only at the very end of the frame
	 * (G_FollowShowFollowed), after the exit rules; the follower's own wait
	 * here until the next frame puts them back (G_FollowRestoreOwn) */
	qboolean followShow;		// SpectatorClientEndFrame copied followShowClient
	int followShowClient;
	qboolean followOwnSaved;
	int followOwnPersistant[MAX_PERSISTANT];
	int followOwnPosition;
	int derbyNoRamWarningSecond;
	/* the hits this driver dealt, sent to him as "derbyHit" (the HUD's
	 * notification), at most every DERBY_HIT_SEND_MS: hits on the same car in
	 * between add up */
	int derbyHitVictim;		/* -1: none pending */
	int derbyHitZone;
	int derbyHitDamage;
	int derbyHitBonus;
	int derbyHitSentTime;

	// sum up damage over an entire frame, so
	// shotgun blasts give a single big kick
	int			damage_armor;            // damage absorbed by armor
	int			damage_blood;            // damage taken out of health
	int			damage_knockback;        // impact damage
	vec3_t		damage_from;             // origin for vector calculation
	qboolean	damage_fromWorld;        // if true, don't use the damage_from vector

	int			accurateCount;		     // for "impressive" reward sound
    int         accurateCountTelefrag;   // for "telefragimpressive" reward sound
    
	int			accuracy_shots;		     // total number of shots
	int			accuracy_hits;		     // total number of hits

	//
	int			lastkilled_client;	     // last client that this client killed
	int			lasthurt_client;	     // last client that damaged this client
	int			lasthurt_mod;		     // type of damage the client did

	// watching (a spectator or a driver who is out)
	qboolean	followBomb;			     // Hot Potato: the camera goes with the bomb
	int			spectatorMoveSign;	     // last forward/back key, for the next/previous edge
	qboolean	tvCam;				     // following from the TV cameras, not the chase camera
	qboolean	director;			     // the director picks whom to follow (G_SpectatorDirector)
	int			directorSwitch;		     // level time of the director's last cut
	int			directorCheck;		     // level time of its next look round

	// timers
	int			respawnTime;		     // can respawn when time > this, force after g_forcerespwan
	int			ghostSpawnTime;		     // level.time when bot last spawned, for DMNet forward-init phase
	int			inactivityTime;		     // kick players when time > this
	qboolean	inactivityWarning;	     // qtrue if the five seoond warning has been given
	int			rewardTime;			     // clear the EF_AWARD_IMPRESSIVE, etc when time > this

	int			airOutTime;

	int			lastKillTime;		     // for multiple kill rewards

	qboolean	fireHeld;			     // used for hook
	gentity_t	*hook;				     // grapple hook if out

	int			switchTeamTime;		     // time the player switched teams

	// timeResidual is used to handle events that happen every second
	// like health / armor countdowns and regeneration
	int			timeResidual;

#ifdef MISSIONPACK
	gentity_t	*persistantPowerup;
	int			portalID;
	int			ammoTimes[WP_NUM_WEAPONS];
	int			invulnerabilityTime;
#endif

// STONELANCE
	car_t		car;
	gentity_t	*carPoints[4];

	int			frameNum;
	float		pmoveTime;

	// race variables
	int			finishRaceTime;
	int			tutorialSpeed, tutorialNeed;	/* the tutorial: the last speed trap (km/h) and what it wanted */
	qboolean	tutorialComplete;
	int			eliminationRound;
	int			eliminationPlayersRemaining;
	float		eliminationMetric;

	int			horn_sound_time;

	int			lastCheckpointTime;
	int			checkpointWarningTime;
	qboolean	cleanCheckpointSegment;
	int			lapStartTime;
	int			bestLapMs;
	int			lapTimes[LADDER_MAX_LAP_TIMES];
	int			lapTimeCount;
	int			recordedLaps[LADDER_MAX_LAP_TIMES];
	int			recordedLapCount;
// END

	profile_speed_window_t profileSpeedWindow;
	vec3_t		profileLastOrigin;
	qboolean	profileHasLastOrigin;

	int			profileLastTime;        // NEU: für Zeit-Tracking unabhängig von Framerate

	/* Q3Rally KOTH post-match stats */
	int			kothHillKills;
	int			kothContestTimeMs;
	int			kothHoldTimeMs;
	int			dominationZoneHoldMs;   /* cumulative ms a player held any sigil zone (GT_DOMINATION) */

	// profileLastCmdTime wird nicht mehr benötigt - kann entfernt werden
	// int		profileLastCmdTime;
	// qboolean	profileHasLastCmdTime;

	char		*areabits;
};


//
// this structure is cleared as each map is entered
//
#define	MAX_SPAWN_VARS			64
#define	MAX_SPAWN_VARS_CHARS	4096

typedef struct {
	struct gclient_s	*clients;		// [maxclients]

	struct gentity_s	*gentities;
	int			gentitySize;
	int			num_entities;		// MAX_CLIENTS <= num_entities <= ENTITYNUM_MAX_NORMAL

	int			warmupTime;			// restart match at this time

	fileHandle_t	logFile;

	// store latched cvars here that we want to get at often
	int			maxclients;

	int			framenum;
	/* Pairwise frame stamps prevent duplicate Derby collision damage when both
	 * drivers' Pmoves report the same contact, including crowded multi-car hits. */
	int			vehicleCollisionDamageFrame[MAX_CLIENTS][MAX_CLIENTS];
	/* Last impact frame per pair; consecutive contacts form one ram event. */
	int			vehicleCollisionImpactFrame[MAX_CLIENTS][MAX_CLIENTS];
	int			time;					// in msec
	int			previousTime;			// so movers can back up when blocked

	int			startTime;				// level.time the map was started

	int			teamScores[TEAM_NUM_TEAMS];
	// Autoball match flow (g_autoball.c)
	int			autoballState;			// autoballState_t
	int			autoballStateEnd;		// level.time the goal celebration ends
	int			autoballKickoffEnd;		// cars are released at this server time
	int			autoballCountdown;		// last countdown second announced
	int			autoballBallNum;		// entity number of the match ball, -1 = none
	int			autoballGoalTeam;		// team that scored the last goal
	int			autoballScorer;			// client who scored it, -1 = none / own goal
	int			autoballGoalSpeed;		// ball speed at the goal in km/h
	int			autoballPublished;		// ball number last sent to clients
	int			autoballRamLogTime;		// g_autoballDebug rate limit
	int			autoballIntroDone;		// the first kick-off (with intro flight) happened
	int			autoballIntroEnd;		// level.time the intro flight ends, 0 = no intro
	int			autoballClockStarted;	// the match clock was restarted at the first whistle
	qboolean	matchOutcomeRecorded;	// G_RecordMatchOutcome ran for this match
	int			kothTeamHoldTimeMs[TEAM_NUM_TEAMS];
	qboolean	kothMapInvalid;
// STONELANCE
	int			teamTimes[TEAM_NUM_TEAMS];
// END
	int			lastTeamLocationTime;		// last time of client team location update

	qboolean	newSession;				// don't use any old session data, because
										// we changed gametype

	qboolean	restarted;				// waiting for a map_restart to fire

	int			numConnectedClients;
	int			numNonSpectatorClients;	// includes connecting clients
	int			numPlayingClients;		// connected, non-spectators
	int			sortedClients[MAX_CLIENTS];		// sorted by score
	int			follow1, follow2;		// clientNums for auto-follow spectators

	int			snd_fry;				// sound index for standing in lava

	int			warmupModificationCount;	// for detecting if g_warmup is changed

	// voting state
	char		voteString[MAX_STRING_CHARS];
	char		voteDisplayString[MAX_STRING_CHARS];
	int			voteTime;				// level.time vote was called
	int			voteExecuteTime;		// time the vote is executed
	int			voteYes;
	int			voteNo;
	int			numVotingClients;		// set by CalculateRanks

	// team voting state
	char		teamVoteString[2][MAX_STRING_CHARS];
	int			teamVoteTime[2];		// level.time vote was called
	int			teamVoteYes[2];
	int			teamVoteNo[2];
	int			numteamVotingClients[2];// set by CalculateRanks

	// spawn variables
	qboolean	spawning;				// the G_Spawn*() functions are valid
	int			numSpawnVars;
	char		*spawnVars[MAX_SPAWN_VARS][2];	// key / value pairs
	int			numSpawnVarChars;
	char		spawnVarChars[MAX_SPAWN_VARS_CHARS];

	// intermission state
	int			intermissionQueued;		// intermission was qualified, but
										// wait INTERMISSION_DELAY_TIME before
										// actually going there so the last
										// frag can be watched.  Disable future
										// kills during this delay
	int			intermissiontime;		// time the intermission was started
	char		*changemap;
	qboolean	readyToExit;			// at least one client wants to exit
	int			exitTime;
	vec3_t		intermission_origin;	// also used for spectator spawns
	vec3_t		intermission_angle;

	qboolean	locationLinked;			// target_locations get linked
	gentity_t	*locationHead;			// head of the location list
	int			bodyQueIndex;			// dead bodies
	gentity_t	*bodyQue[BODY_QUEUE_SIZE];
#ifdef MISSIONPACK
	int			portalSequence;
#endif
// STONELANCE
	// physics
	car_t		*cars[MAX_CLIENTS];

	// race variables
	raceState_t	raceState;
	int			raceIntroEndTime;
	int			raceIntroDurationMs;
	qboolean		raceIntroHasRoute;
	char		raceIntroRoute[MAX_QPATH];
	char		bpdPath[MAX_QPATH];		// BPD file loaded for this track length; empty if none
	qboolean	trackHasLengthVariants;	// a rally_checkpoint is limited by onlyTrackLength
	qboolean		raceIntroFallback;
	int			startRaceTime;
	int			finishRaceTime;
	int			winnerNumber;
	int			derbyStartPlayerCount;	// number of active players when the Derby/LCS race started
	/* Hot Potato (g_hotpotato.c) */
	qboolean	potatoStarted;
	int			potatoCarrier;		// client with the bomb, -1 none
	int			potatoFuseEnd;		// level time it goes off
	int			potatoFuseLength;	// msec the bomb had when it was handed out
	int			potatoNextBomb;		// level time the next one is handed out, 0 none due
	int			potatoRound;		// bombs handed out so far
	int			potatoLastGiver;	// who passed it last, -1 none
	int			potatoPassTime;		// when
	int			potatoShieldEnd[MAX_CLIENTS];	// level time a car's bomb shield runs out, 0 none
	int			potatoShieldBombs[4];	// the bombs during which a shield pickup appears (G_HotPotato_PlanShields)
	int			potatoShieldsPlanned, potatoShieldsSpawned;
	int			potatoShieldSpawnTime;	// level time the next pickup appears, 0 none due
	struct gentity_s	*potatoShieldItem;	// the pickup on the map, NULL none
	qboolean	trackIsReversable;
	int			eliminationRound;
	int			eliminationPlayersRemaining;
	int			eliminationInitialPlayers;
	qboolean	eliminationSetupComplete;
	int			numberOfLaps;

	// map variables
	int			numCheckpoints;

        float                   cpDist[MAX_GENTITIES];
        gentity_t       *checkpoints[MAX_GENTITIES];
        float                   trackLength;
        float                   sprintFinishDistance; // final checkpoint-to-finish leg for A2B sprint
        gentity_t               *startEnt;            // separate rally_start for A2B sprint
        qboolean                sprintTrack;          // map has a separate rally_start (A2B layout), any gametype
        qboolean                tutorial;             // worldspawn "tutorial": the tutorial map (g_rally_tutorial.c)
        int                     tutorialStations;
        int                     lesson;               // a driving school lesson (its arena's "lesson"), 0: none
        int                     lessonKind;           // LESSON_TIME .. LESSON_PLACE: what the medals measure
        float                   lessonGold, lessonSilver;
        char                    lessonNext[MAX_QPATH];  // the next lesson's map, "": the last one
        char                    lessonBots[MAX_STRING_CHARS];   // a race lesson: its bots' names ("bots")
        int                     lessonBotCount, lessonBotSkill;
        qboolean                lessonBotsAdded;
        gentity_t               *finishEnt;     // rally_startfinish or rally_finish entity, cached in Think_StartFinish

        qtime_t         ladderStartTime;
        int                     ladderStartEpoch;
        char            ladderMatchId[LADDER_MAX_MATCH_ID];

        int                     testModelID;
// END
} level_locals_t;


//
// g_spawn.c
//
qboolean	G_SpawnString( const char *key, const char *defaultString, char **out );
// spawn string returns a temporary reference, you must CopyString() if you want to keep it
qboolean	G_SpawnFloat( const char *key, const char *defaultString, float *out );
qboolean	G_SpawnInt( const char *key, const char *defaultString, int *out );
qboolean	G_SpawnVector( const char *key, const char *defaultString, float *out );
void		G_SpawnEntitiesFromString( void );
char *G_NewString( const char *string );

extern void SP_team_CTF_redplayer( gentity_t *ent );
extern void SP_team_CTF_blueplayer( gentity_t *ent );
extern void SP_team_CTF_greenplayer( gentity_t *ent );
extern void SP_team_CTF_yellowplayer( gentity_t *ent );

extern void SP_team_CTF_redspawn( gentity_t *ent );
extern void SP_team_CTF_bluespawn( gentity_t *ent );
extern void SP_team_CTF_greenspawn( gentity_t *ent );
extern void SP_team_CTF_yellowspawn( gentity_t *ent );

extern void SP_team_CTF_redflag( gentity_t *ent );
extern void SP_team_CTF_blueflag( gentity_t *ent );
extern void SP_team_CTF_greenflag( gentity_t *ent );
extern void SP_team_CTF_yellowflag( gentity_t *ent );


//
// g_cmds.c
//
void Cmd_Score_f (gentity_t *ent);
int ClientNumberFromString( gentity_t *to, char *s, qboolean checkNums, qboolean checkNames );
void StopFollowing( gentity_t *ent );
void G_FollowRestoreOwn( gclient_t *client );
qboolean G_HasFollowers( int clientNum );
int G_SendToFollowers( int clientNum, const char *cmd );
void G_FollowShowFollowed( void );
const int *G_ClientOwnPersistant( const gclient_t *client );
int G_ClientOwnPosition( const gclient_t *client );
void BroadcastTeamChange( gclient_t *client, int oldTeam );
void SetTeam( gentity_t *ent, const char *s );
void Cmd_FollowCycle_f( gentity_t *ent, int dir );

//
// g_items.c
//
void G_CheckTeamItems( void );
void G_RunItem( gentity_t *ent );
void RespawnItem( gentity_t *ent );

void UseHoldableItem( gentity_t *ent );
void PrecacheItem (gitem_t *it);
gentity_t *Drop_Item( gentity_t *ent, gitem_t *item, float angle );
void G_DropHoldable( gentity_t *ent, gitem_t *item );
void G_UseTrunkItem( gentity_t *ent, holdable_t tag );
void G_DropFuelCan( gentity_t *ent );
gentity_t *LaunchItem( gitem_t *item, vec3_t origin, vec3_t velocity );
void SetRespawn (gentity_t *ent, float delay);
void G_SpawnItem (gentity_t *ent, gitem_t *item);
void FinishSpawningItem( gentity_t *ent );
void Think_Weapon (gentity_t *ent);
int ArmorIndex (gentity_t *ent);
void	Add_Ammo (gentity_t *ent, int weapon, int count);
void Touch_Item (gentity_t *ent, gentity_t *other, trace_t *trace);

void ClearRegisteredItems( void );
void RegisterItem( gitem_t *item );
void SaveRegisteredItems( void );

//
// g_utils.c
//
// STONELANCE
int		G_ScriptIndex( char *name );
void	Rally_Sound( gentity_t *ent, int event, int channel, int soundIndex );
void	Rally_PlayerAnnouncerSound( gentity_t *ent, gentity_t *player, int soundIndex );
// END
int		G_ModelIndex( char *name );
int		G_SoundIndex( char *name );
void	G_TeamCommand( team_t team, char *cmd );
void	G_KillBox (gentity_t *ent);
gentity_t *G_Find (gentity_t *from, int fieldofs, const char *match);
gentity_t *G_PickTarget (char *targetname);
void	G_UseTargets (gentity_t *ent, gentity_t *activator);
void	G_UseTargets2 (gentity_t *ent, gentity_t *activator);

//
// g_rally_tutorial.c
//
void	G_Tutorial_ReadMap( void );
qboolean G_Tutorial_Finish( gentity_t *finish, gentity_t *player );
void	G_Tutorial_ClientBegin( gentity_t *player );
void	G_Tutorial_Next( gentity_t *player );
const char *G_GetArenaInfoForMap( const char *map );
int G_NumArenas( void );
const char *G_GetArenaInfoByNumber( int num );

//
// g_rally_vote.c
//
qboolean G_ArenaHasGametype( const char *info, int gametype );
void Cmd_CallVote_f( gentity_t *ent );
void G_UpdateVoteOptions( qboolean force );
void G_PodiumVoteReset( void );
void G_PodiumVoteStart( void );
void Cmd_PodiumVote_f( gentity_t *ent );
qboolean G_PodiumVoteHolding( void );
qboolean G_PodiumVoteExit( void );
void	G_Lesson_Start( gentity_t *player );
void	G_Lesson_Next( gentity_t *player );
void	G_Lesson_Again( gentity_t *player );
void	G_Tutorial_Goto( gentity_t *player, const char *name );
int	G_Tutorial_StartLine( gentity_t *player );
#define LESSON_START_WAIT		0
#define LESSON_START_NOW		1
#define LESSON_START_COUNTDOWN	2
int		G_Lesson_Starter( gentity_t *starter );
void	G_Lesson_RaceStart( void );
void	G_Lesson_RaceFinish( gentity_t *finish, gentity_t *player );
void	G_Tutorial_RearFire( gentity_t *player );
qboolean G_Tutorial_SpawnSpot( gentity_t *player, vec3_t origin, vec3_t angles );
void	SP_target_tutorial( gentity_t *ent );
void	SP_trigger_tutorial( gentity_t *ent );
void	G_SetMovedir ( vec3_t angles, vec3_t movedir);

void	G_InitGentity( gentity_t *e );
gentity_t	*G_Spawn (void);
gentity_t *G_TempEntity( vec3_t origin, int event );
void	G_Sound( gentity_t *ent, int channel, int soundIndex );
void	G_FreeEntity( gentity_t *e );
qboolean	G_EntitiesFree( void );

void	G_TouchTriggers (gentity_t *ent);

float	*tv (float x, float y, float z);
// STONELANCE - moved to q_shared
// char	*vtos( const vec3_t v );
// float vectoyaw( const vec3_t vec );
// END

void G_AddPredictableEvent( gentity_t *ent, int event, int eventParm );
void G_AddEvent( gentity_t *ent, int event, int eventParm );
void G_SetOrigin( gentity_t *ent, vec3_t origin );
void AddRemap(const char *oldShader, const char *newShader, float timeOffset);
const char *BuildShaderStateConfig( void );

int PickDebrisType( int spawnflags );

//
// g_combat.c
//
qboolean CanDamage (gentity_t *targ, vec3_t origin);
void G_Damage (gentity_t *targ, gentity_t *inflictor, gentity_t *attacker, vec3_t dir, vec3_t point, int damage, int dflags, int mod);
qboolean G_RadiusDamage (vec3_t origin, gentity_t *attacker, float damage, float radius, gentity_t *ignore, int mod);
// STONELANCE
qboolean G_RadiusDamage_NoKnockBack ( vec3_t origin, gentity_t *attacker, float damage, float radius,
			gentity_t *ignore, int mod);
// END
int G_InvulnerabilityEffect( gentity_t *targ, vec3_t dir, vec3_t point, vec3_t impactpoint, vec3_t bouncedir );
void body_die( gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int meansOfDeath );
void TossClientItems( gentity_t *self );
#ifdef MISSIONPACK
void TossClientPersistantPowerups( gentity_t *self );
#endif
void TossClientCubes( gentity_t *self );

// damage flags
// STONELANCE - moved to bg_physics
/*
#define DAMAGE_RADIUS				0x00000001	// damage was indirect
#define DAMAGE_NO_ARMOR				0x00000002	// armour does not protect from this damage
#define DAMAGE_NO_KNOCKBACK			0x00000004	// do not affect velocity, just view angles
#define DAMAGE_NO_PROTECTION		0x00000008  // armor, shields, invulnerability, and godmode have no effect
#ifdef MISSIONPACK
#define DAMAGE_NO_TEAM_PROTECTION	0x00000010  // armor, shields, invulnerability, and godmode have no effect
#endif
*/
// END

//
// g_missile.c
//
void G_RunMissile( gentity_t *ent );

gentity_t *fire_plasma (gentity_t *self, vec3_t start, vec3_t aimdir);
gentity_t *fire_grenade (gentity_t *self, vec3_t start, vec3_t aimdir);
gentity_t *fire_cluster_grenade (gentity_t *self, vec3_t start, vec3_t aimdir);
gentity_t *fire_cluster_grenade2 (gentity_t *self, vec3_t start, vec3_t aimdir);
gentity_t *fire_rocket (gentity_t *self, vec3_t start, vec3_t dir);
gentity_t *fire_homing_rocket (gentity_t *self, vec3_t start, vec3_t dir);
gentity_t *fire_bfg (gentity_t *self, vec3_t start, vec3_t dir);
// Q3Rally Code Start
// gentity_t *fire_grapple (gentity_t *self, vec3_t start, vec3_t dir);
gentity_t *fire_mine( gentity_t *self, vec3_t start, vec3_t dir);
gentity_t *fire_plasma_bounce (gentity_t *self, vec3_t start, vec3_t aimdir); //TBB
// Q3Rally Code END

#ifdef MISSIONPACK
gentity_t *fire_nail( gentity_t *self, vec3_t start, vec3_t forward, vec3_t right, vec3_t up );
gentity_t *fire_prox( gentity_t *self, vec3_t start, vec3_t aimdir );
#endif


//
// g_mover.c
//
void G_RunMover( gentity_t *ent );
void Touch_DoorTrigger( gentity_t *ent, gentity_t *other, trace_t *trace );
void Break_Breakable(gentity_t *ent, gentity_t *other);
void Breakable_EmitStageEffects( gentity_t *ent );

//
// g_trigger.c
//
void trigger_teleporter_touch (gentity_t *self, gentity_t *other, trace_t *trace );


//
// g_misc.c
//
//void TelefragPlayer( gentity_t *player, vec3_t origin );
void TelefragPlayer( gentity_t *player, vec3_t origin, vec3_t angles );
void TeleportPlayer( gentity_t *player, vec3_t origin, vec3_t angles );
#ifdef MISSIONPACK
void DropPortalSource( gentity_t *ent );
void DropPortalDestination( gentity_t *ent );
#endif


//
// g_weapon.c
//
qboolean LogAccuracyHit( gentity_t *target, gentity_t *attacker );
void CalcMuzzlePoint ( gentity_t *ent, vec3_t forward, vec3_t right, vec3_t up, vec3_t muzzlePoint );
void SnapVectorTowards( vec3_t v, vec3_t to );
qboolean CheckGauntletAttack( gentity_t *ent );
void weapon_telefrag_fire (gentity_t *ent, vec3_t muzzle, vec3_t forward, vec3_t right, vec3_t up);



//
// g_client.c
//
int TeamCount( int ignoreClientNum, team_t team );
int TeamLeader( int team );
team_t PickTeam( int ignoreClientNum );
void SetClientViewAngle( gentity_t *ent, vec3_t angle );
gentity_t *SelectSpawnPoint (vec3_t avoidPoint, vec3_t origin, vec3_t angles, qboolean isbot);
void CopyToBodyQue( gentity_t *ent );
void ClientRespawn(gentity_t *ent);
void BeginIntermission (void);
void InitBodyQue (void);
void ClientSpawn( gentity_t *ent );
void player_die (gentity_t *self, gentity_t *inflictor, gentity_t *attacker, int damage, int mod);
void AddScore( gentity_t *ent, vec3_t origin, int score );
qboolean AddScoreWithoutRankUpdate( gentity_t *ent, vec3_t origin, int score );
void CalculateRanks( void );
qboolean SpotWouldTelefrag( gentity_t *spot );

//
// g_svcmds.c
//
qboolean	ConsoleCommand( void );
void G_ProcessIPBans(void);
qboolean G_FilterPacket (char *from);

//
// g_weapon.c
//
void FireWeapon( gentity_t *ent );
void FireAltWeapon( gentity_t *ent );
#ifdef MISSIONPACK
void G_StartKamikaze( gentity_t *ent );
#endif


// STONELANCE
//
// g_rally_observer_cams.c
//

// spawn flags for observer cams
#define		OBSERVERCAM_NOZOOM	0
#define		OBSERVERCAM_ZOOM	1
#define		OBSERVERCAM_FIXED	2

gentity_t *FindBestObserverSpot( gentity_t *self, gentity_t *target, vec3_t spot, vec3_t angles);
void UpdateObserverSpot( gentity_t *ent, qboolean forceUpdate );
void G_RallyIntroRoute_Init( void );
void G_RallyIntroRoute_SetPending( qboolean pending );
void G_RallyIntroRoute_UpdateDuration( void );

//
// g_rally_mapobjects.c
//
void DropToFloor( gentity_t *self );

//
// g_rally_tools.c
//
qboolean loadBezierPathFile(char *filename);
void G_GetPointOnCurveBetweenCheckpoints( gentity_t *start, gentity_t *end, float f, vec3_t origin );
void G_GetDervOnCurveBetweenCheckpoints( gentity_t *start, gentity_t *end, float f, vec3_t vec );
void G_Get2ndDervOnCurveBetweenCheckpoints( gentity_t *start, gentity_t *end, float f, vec3_t vec );

qboolean G_FrictionCalc( const carPoint_t *point, float *sCOF, float *kCOF );
gentity_t *G_TempRallyEntity( vec3_t origin, int event );
void G_ResetCar( gentity_t *ent );
void G_DropRearWeapon( gentity_t *ent );
void CenterPrint_All( const char *s );
qboolean isRallyRace( void );
qboolean isRallyNonDMRace( void );
qboolean isRallyDMRace( void );
qboolean G_IsSprintTrack( void );

// g_ghost_record.c -- server-side best-lap ghost recording for the ladder
void G_GhostRecord_Init( void );
void G_GhostRecord_ClientFrame( gentity_t *ent );
void G_GhostRecord_LapComplete( gentity_t *ent, int lapStartTime, int timestamp );
void G_GhostRecord_ClientDisconnect( int clientNum );

// g_ghost_ladder.c
void G_GhostLadder_Init( void );
void G_GhostLadder_Frame( void );
void G_GhostLadder_ClientBegin( int clientNum );
void G_GhostLadder_ClientDisconnect( int clientNum );
qboolean G_GhostLadder_ClientCommand( gentity_t *ent, const char *cmd );
void G_GhostLadder_ClientFinished( gentity_t *ent );

// g_ladder_rules.c -- ladder results only with standard rules
const char *G_LadderRulesViolation( void );
void G_LadderRules_Init( void );
void G_LadderRules_ClientBegin( int clientNum );
const char *G_CvarDefault( const char *name );     // g_main.c
qboolean isRaceObserver( int clientNum );
void G_PrintMapStats( gentity_t *player, qboolean generateArenaFile, char *longname );
void G_Ghost_InitForMap( const char *mapname );
void G_Ghost_BuildBotRoutes( void );
const ghostRecord_t *G_Ghost_FindBestRecord( void );
void G_Ghost_AnnounceForClient( gentity_t *ent );
void G_Ghost_RequestRouteForClient( gentity_t *ent );
void G_Ghost_ProcessClientTransfers( void );
qboolean G_Ghost_GetBotRoute( const ghostBotRoute_t **outRoute );
void G_RaceRoute_Reset( void );
qboolean G_RaceRoute_Get( const botRaceRoute_t **outRoute );
qboolean G_RaceRoute_ValidateGhost( ghostBotRoute_t *route );
qboolean G_RaceRoute_Guidance( const botRaceRoute_t *route, const vec3_t origin,
	int hint, qboolean allowWrap, int nextCheckpoint, float actualSpeed, botRaceGuidance_t *out );
int G_Ghost_SelectClosestWaypoint( const ghostBotRoute_t *route, const vec3_t origin, int hintIndex, int hintWindow );
void G_BotPath_ClearAllRoutes( void );
int G_BotPath_RegisterRoute( const char *name, const botPathNode_t *nodes, int numNodes );
int G_BotPath_GetRouteCount( void );
const botPathRoute_t *G_BotPath_GetRouteByIndex( int routeIndex );
const botPathRoute_t *G_BotPath_GetRouteByName( const char *name );
int G_BotPath_SelectClosestNode( const botPathRoute_t *route, const vec3_t origin, int hintIndex, int hintWindow );
int G_BotPath_SelectLookAheadNode( const botPathRoute_t *route, const vec3_t origin, int hintIndex, int hintWindow, int lookAheadNodes );

#ifdef UNIT_TEST
int G_Ghost_Test_GetLevelGhostCount( void );
const ghostRecord_t *G_Ghost_Test_GetLevelGhost( int index );
#endif

//
// g_rally_racetools.c
//
int GetTeamAtRank( int rank );
void CreateRallyStarter( void );
void CalculatePlayerPositions( void );
void Cmd_RacePositions_f( void );
void Cmd_Times_f( gentity_t *ent );
gentity_t *SelectLastMarkerForSpawn( gentity_t *ent, vec3_t origin, vec3_t angles, qboolean isbot );
gentity_t *SelectGridPositionSpawn( gentity_t *ent, vec3_t origin, vec3_t angles, qboolean isbot );
void G_RallyIntroCountdownHandover( void );

//
// g_rally_rearweapon.c
//
void FireRearWeapon( gentity_t *ent );

//
// g_rally_hazards.c
//
void CreateFireHazard (gentity_t *owner, vec3_t origin);
void CreateBioHazard (gentity_t *owner, vec3_t origin);
void CheckForOil(vec3_t origin, float radius);
void CreateOilHazard (gentity_t *owner, vec3_t origin);
void CreatePoisonHazard (gentity_t *owner, vec3_t origin);
void CreatePoisonCloudHazard (gentity_t *owner, vec3_t origin);
void CreateSmokeHazard (gentity_t *owner, vec3_t origin);
//
// g_rally_object_physics.c
//
void G_RallyObject_ApplyForce( gentity_t *self, vec3_t force, vec3_t at );
qboolean G_RallyObject_ApplyCollision( gentity_t *self, vec3_t at, vec3_t normal,
		float elasticity, float *normalImpulseMagnitude );
qboolean G_RallyObject_ApplyCollisionScaled( gentity_t *self, vec3_t at, vec3_t normal,
		float elasticity, float impulseScale, float *normalImpulseMagnitude );
qboolean G_RallyObject_ApplyCollisionWithOtherInverseMass( gentity_t *self, vec3_t at,
		vec3_t normal, float elasticity, float impulseScale, float otherInverseMass,
		float *normalImpulseMagnitude );
void G_RallyObject_ApplyContactFriction( gentity_t *self, vec3_t at, vec3_t normal,
		float normalImpulseMagnitude, float friction );
void G_RallyObject_ApplyAngularContactResistance( gentity_t *self, vec3_t normal,
		float normalImpulseMagnitude );
void G_RallyObject_SupportContact( gentity_t *self, vec3_t origin, vec3_t normal, vec3_t contact );
qboolean G_RallyObject_ApplyGroundSupport( gentity_t *self, float time );
void G_RallyObject_Wake( gentity_t *self );
void G_RallyObject_TracePhysics( gentity_t *self, float time );
void G_RallyObject_IntegratePhysics( gentity_t *self, float time );
void G_RallyObject_ResetCollisionCache( void );
void G_ScriptedObject_TouchWithVelocity( gentity_t *self, gentity_t *other, trace_t *trace, vec3_t vehicleVelocity );
void G_RallyPhysics_Init( void );
void G_RallyPhysics_Shutdown( void );
void G_RallyPhysics_RunFrame( void );
qboolean G_RallyPhysics_Enabled( void );
qboolean G_RallyPhysics_CreateEntity( gentity_t *ent );
void G_ScriptedObject_ApplyWeaponImpact( gentity_t *target, gentity_t *inflictor,
	gentity_t *attacker, const vec3_t direction, const vec3_t point, int damage );
qboolean G_ParseScriptedObject( gentity_t *ent );
void G_ApplyScriptedObjectMapProperties( gentity_t *ent );
void G_ScriptedObject_FinishSpawn( gentity_t *ent );
void G_ScriptedObjects_RunFrame( void );
void G_ScriptedObject_Disturb( gentity_t *ent, gentity_t *attacker, float strength );
qboolean G_ScriptedObject_SpawnPreset( gentity_t *ent );
// END

//
// g_autoball.c
//
void SP_autoball_ball( gentity_t *ent );
gentity_t *G_Autoball_SpawnBall( const vec3_t origin );
void G_Autoball_ResetBall( gentity_t *ball );
void G_Autoball_RemoveBall( gentity_t *ball );
void Cmd_BallSpawn_f( gentity_t *ent );
void Cmd_BallReset_f( gentity_t *ent );
void Cmd_BallRemove_f( gentity_t *ent );
void Svcmd_BallSpawnAt_f( void );
void Svcmd_BallKick_f( void );
void Svcmd_BallInfo_f( void );
void Svcmd_BallTouch_f( void );
void Svcmd_BallTurbo_f( void );
void G_Autoball_RunFrame( void );
void G_Autoball_InitGame( void );
void G_Autoball_BallTouched( gentity_t *ball, gentity_t *other );
void G_Autoball_BallHit( gentity_t *ball, gentity_t *other, const vec3_t impulse );
void G_Autoball_VehicleContact( gentity_t *self, const vehicleCollisionContact_t *contact );
qboolean G_Autoball_BlockDamage( gentity_t *targ, int mod );

//
// g_hotpotato.c
//
void G_HotPotato_Init( void );
void G_HotPotato_Frame( void );

// g_replay.c
void G_Replay_Init( void );
void G_Replay_Frame( void );
void G_Replay_Begin( void );
qboolean G_Replay_Playing( void );
int G_HotPotato_FuseSeconds( int alive );
qboolean G_HotPotato_Shielded( int clientNum );
void G_Spectator_BombPassed( int giver, int taker );	// g_active.c: the bomb cam follows the pass	// the bomb shield protects this car
void G_HotPotato_VehicleContact( gentity_t *self, const vehicleCollisionContact_t *contact );
qboolean G_HotPotato_BlockDamage( gentity_t *targ, int mod );
qboolean G_HotPotato_ItemDisabled( gitem_t *item );
void G_HotPotato_ClientSpawn( gentity_t *ent );
void G_Profile_RecordHotPotatoPass( gclient_t *client );
qboolean G_Autoball_ForceRespawn( gentity_t *ent );
void G_Autoball_ClientSpawn( gentity_t *ent );
qboolean G_Autoball_CarsFrozen( int serverTime );
void G_Autoball_ForgetClient( int clientNum );
qboolean G_Autoball_HoldMatchEnd( void );
void G_Autoball_FullTime( void );
int G_Autoball_EndDelay( void );
qboolean G_Autoball_ItemDisabled( gitem_t *item );
void SP_autoball_goal( gentity_t *ent );
void SP_autoball_reset( gentity_t *ent );
void Svcmd_BallGoalAdd_f( void );


//
// g_cmds.c
//
void DeathmatchScoreboardMessage( gentity_t *ent );

//
// g_main.c
//
void MoveClientToIntermission( gentity_t *ent );
void FindIntermissionPoint( void );
void SetLeader(int team, int client);
void CheckTeamLeader( int team );
void G_RunThink (gentity_t *ent);
void AddTournamentQueue(gclient_t *client);
void QDECL G_LogPrintf( const char *fmt, ... ) __attribute__ ((format (printf, 1, 2)));
// STONELANCE
void QDECL G_DebugLogPrintf( const char *fmt, ... ) __attribute__ ((format (printf, 1, 2)));
// END
void SendScoreboardMessageToAllClients( void );
void QDECL G_Printf( const char *fmt, ... ) __attribute__ ((format (printf, 1, 2)));
void QDECL G_Error( const char *fmt, ... ) __attribute__ ((noreturn, format (printf, 1, 2)));

//
// g_client.c
//
char *ClientConnect( int clientNum, qboolean firstTime, qboolean isBot );
void ClientUserinfoChanged( int clientNum );
void ClientDisconnect( int clientNum );
void ClientBegin( int clientNum );
void G_ResetClientLapData( gclient_t *client );
void ClientCommand( int clientNum );
// STONELANCE
gentity_t *SelectSpectatorSpawnPoint( vec3_t origin, vec3_t angles );
// END

//
// g_active.c
//
void ClientThink( int clientNum );
void ClientEndFrame( gentity_t *ent );
void G_RunClient( gentity_t *ent );

//
// g_team.c
//
qboolean OnSameTeam( gentity_t *ent1, gentity_t *ent2 );
void Team_CheckDroppedItem( gentity_t *dropped );
qboolean CheckObeliskAttack( gentity_t *obelisk, gentity_t *attacker );
void KOTH_Think( void ); /* Q3Rally KOTH */
qboolean KOTH_HandleOvertime( void ); /* Q3Rally KOTH */
qboolean KOTH_IsClientInHill( int clientNum ); /* Q3Rally KOTH */
qboolean KOTH_MapHasValidHill( void ); /* exactly one non-degenerate hill brush */

//
// g_mem.c
//
void *G_Alloc( int size );
void G_InitMemory( void );
void Svcmd_GameMem_f( void );

//
// g_session.c
//
void G_ReadSessionData( gclient_t *client );
void G_InitSessionData( gclient_t *client, char *userinfo );

void G_InitWorldSession( void );
void G_WriteSessionData( void );

//
// g_arenas.c
//
void UpdateTournamentInfo( void );
void SpawnModelsOnVictoryPads( void );
void Svcmd_AbortPodium_f( void );

//
// g_bot.c
//
void G_InitBots( qboolean restart );
char *G_GetBotInfoByNumber( int num );
const char *G_DragNextRivalName( const char *previous );
const char *G_DragTourneyBotName( int index );
char *G_GetBotInfoByName( const char *name );
void G_CheckBotSpawn( void );
void G_RemoveQueuedBotBegin( int clientNum );
qboolean G_BotConnect( int clientNum, qboolean restart );
void Svcmd_AddBot_f( void );
void Svcmd_BotList_f( void );
void BotInterbreedEndMatch( void );

// ai_main.c
#define MAX_FILEPATH			144

//bot settings
typedef struct bot_settings_s
{
	char characterfile[MAX_FILEPATH];
	char personality[32];
	char favoriteweapon[32];
	float skill;
} bot_settings_t;

int BotAISetup( int restart );
int BotAIShutdown( int restart );
int BotAILoadMap( int restart );
int BotAISetupClient(int client, struct bot_settings_s *settings, qboolean restart);
int BotAIShutdownClient( int client, qboolean restart );
int BotAIStartFrame( int time );
void BotTestAAS(vec3_t origin);

#include "g_team.h" // teamplay specific stuff


extern	level_locals_t	level;
extern	gentity_t		g_entities[MAX_GENTITIES];

#define	FOFS(x) ((size_t)&(((gentity_t *)0)->x))

extern	vmCvar_t	g_gametype;
extern	vmCvar_t	g_dedicated;
extern	vmCvar_t	g_cheats;
extern	vmCvar_t	g_maxclients;			// allow this many total, including spectators
extern	vmCvar_t	g_maxGameClients;		// allow this many active
extern	vmCvar_t	g_restarted;

extern	vmCvar_t	g_dmflags;
extern	vmCvar_t	g_fraglimit;
// STONELANCE
extern	vmCvar_t	g_laplimit;
extern	vmCvar_t	g_timeTrialLaps;
extern	vmCvar_t	g_eliminationStartDelay;
extern	vmCvar_t	g_eliminationInterval;
extern	vmCvar_t	g_eliminationWarning;
extern	vmCvar_t	g_eliminationWeapons;
// END
extern	vmCvar_t	g_timelimit;
extern	vmCvar_t	g_capturelimit;
extern	vmCvar_t	g_friendlyFire;
extern	vmCvar_t	g_password;
extern	vmCvar_t	g_needpass;
extern	vmCvar_t	g_gravity;
extern	vmCvar_t	g_speed;
extern	vmCvar_t	g_knockback;
extern	vmCvar_t	g_quadfactor;
extern	vmCvar_t	g_forcerespawn;
extern	vmCvar_t	g_kothScoreWin;
extern	vmCvar_t	g_kothCaptureTime;
extern	vmCvar_t	g_kothRespawnWave;
extern	vmCvar_t	g_kothPtsTick;
extern	vmCvar_t	g_kothPtsCapture;
extern	vmCvar_t	g_kothPtsDefend;
extern	vmCvar_t	g_kothOvertime;
extern	vmCvar_t	g_kothOvertimeHoldTime;
extern	vmCvar_t	g_inactivity;
extern	vmCvar_t	g_debugMove;
extern	vmCvar_t	g_debugAlloc;
extern	vmCvar_t	g_debugDamage;
extern	vmCvar_t	g_weaponRespawn;
extern	vmCvar_t	g_weaponTeamRespawn;
extern	vmCvar_t	g_synchronousClients;
extern	vmCvar_t	g_motd;
extern	vmCvar_t	g_warmup;
extern	vmCvar_t	g_doWarmup;
extern	vmCvar_t	g_blood;
extern	vmCvar_t	g_allowVote;
extern	vmCvar_t	g_voteAllow;
extern	vmCvar_t	g_voteMaps;
extern	vmCvar_t	g_voteDelay;
extern	vmCvar_t	g_podiumVote;
extern	vmCvar_t	g_podiumVoteTime;
extern	vmCvar_t	g_teamAutoJoin;
extern	vmCvar_t	g_teamForceBalance;
extern	vmCvar_t	g_banIPs;
extern	vmCvar_t	g_filterBan;
extern	vmCvar_t	g_obeliskHealth;
extern	vmCvar_t	g_obeliskRegenPeriod;
extern	vmCvar_t	g_obeliskRegenAmount;
extern	vmCvar_t	g_obeliskRespawnDelay;
extern	vmCvar_t	g_cubeTimeout;
extern	vmCvar_t	g_redteam;
extern	vmCvar_t	g_blueteam;
extern	vmCvar_t	g_smoothClients;
extern	vmCvar_t	pmove_fixed;
extern	vmCvar_t	pmove_msec;
extern	vmCvar_t	g_rankings;
extern	vmCvar_t	g_enableDust;
extern	vmCvar_t	g_tutorial;
extern  vmCvar_t    g_enableSnow;
extern	vmCvar_t	g_weather;
extern	vmCvar_t	g_enableBreath;
extern	vmCvar_t	g_singlePlayer;
extern	vmCvar_t	g_proxMineTimeout;
extern	vmCvar_t	g_localTeamPref;
extern  vmCvar_t	g_humanplayers;
// STONELANCE
extern	vmCvar_t	g_forceEngineStart;
extern	vmCvar_t	g_finishRaceDelay;
extern	vmCvar_t	g_timeTrialFinishDelay;
extern	vmCvar_t	g_trackReversed;
extern	vmCvar_t	g_trackLength;
extern	vmCvar_t	g_developer;
extern	vmCvar_t	g_rallyReadyCheck;
extern	vmCvar_t	g_derbyMinPlayers;
extern	vmCvar_t	g_rallyIntroEnabled;
extern	vmCvar_t	g_rallyIntroCamClients;
extern	vmCvar_t	g_debugIntroCam;
void G_RallyUpdateAllTeamTimes( void );
extern	vmCvar_t	g_rallyIgnoreBots;
extern	vmCvar_t	g_ghostUpload;
extern	vmCvar_t	g_ghostDownload;
extern	vmCvar_t	g_aiDmnetDebugExport;
extern	vmCvar_t	g_aiDmnetDebugExportPath;
extern	vmCvar_t	g_botRaceUseTurbo;
extern	vmCvar_t	g_ladderMatchSeq;
extern	vmCvar_t	g_damageScale;
extern	vmCvar_t	g_vehicleDamageScale;
extern  vmCvar_t        g_vehicleDamageOffset;
extern	vmCvar_t	g_vehicleHealth;
extern  vmCvar_t        g_derbyDamageFactor;
extern  vmCvar_t        g_derbyIgnoreDamageScale;
extern  vmCvar_t        g_derbyCollisionFrontWeight;
extern  vmCvar_t        g_derbyCollisionSideWeight;
extern  vmCvar_t        g_derbyCollisionRearWeight;
extern  vmCvar_t        g_derbyCollisionLog;
extern  vmCvar_t        g_derbyHitFuelReward;
extern  vmCvar_t        g_derbyHitNosReward;
extern  vmCvar_t        g_autoballDebug;
extern  vmCvar_t        g_autoballImpactScale;
extern  vmCvar_t        g_autoballVerticalScale;
extern  vmCvar_t        g_autoballLift;
extern  vmCvar_t        g_autoballMass;
extern  vmCvar_t        g_autoballElasticity;
extern  vmCvar_t        g_autoballKickoffDelay;
extern  vmCvar_t        g_autoballGoalDelay;
extern  vmCvar_t        g_autoballEndDelay;
extern  vmCvar_t        g_autoballStartTurbo;
extern  vmCvar_t        g_autoballWeapons;
extern  vmCvar_t        g_hotPotatoWeapons;
extern  vmCvar_t        g_hotPotatoFusePerCar;
extern  vmCvar_t        g_hotPotatoMinFuse;
extern  vmCvar_t        g_hotPotatoRandomFuse;
extern  vmCvar_t        g_hotPotatoRandomFuseMin;
extern  vmCvar_t        g_hotPotatoRandomFuseMax;
extern  vmCvar_t        g_hotPotatoShields;
extern  vmCvar_t        g_endReplay;
extern  vmCvar_t        g_hotPotatoShieldTime;
extern  vmCvar_t        g_autoballDemoSpeed;
extern  vmCvar_t        g_autoballGoalPush;
extern  vmCvar_t        g_autoballBalls;
extern  vmCvar_t        g_autoballBallScale;
extern  vmCvar_t        g_autoballBallGravity;
extern  vmCvar_t        g_autoballStats;
extern  vmCvar_t        g_autoballIntro;
extern  vmCvar_t        g_autoballRescueTime;
extern  vmCvar_t        g_derbyNoRamTime;
extern  vmCvar_t        g_fuelKillReward;
extern  vmCvar_t        g_useFuel;

// car variables
extern	vmCvar_t	car_spring;
extern	vmCvar_t	car_shock_up;
extern	vmCvar_t	car_shock_down;
extern	vmCvar_t	car_swaybar;
extern	vmCvar_t	car_wheel;
extern	vmCvar_t	car_wheel_damp;

extern	vmCvar_t	car_frontweight_dist;
extern	vmCvar_t	car_IT_xScale;
extern	vmCvar_t	car_IT_yScale;
extern	vmCvar_t	car_IT_zScale;
extern	vmCvar_t	car_body_elasticity;

extern	vmCvar_t	car_air_cof;
extern	vmCvar_t	car_air_frac_to_df;
extern	vmCvar_t	car_friction_scale;
//
// g_weather.c
//
void	G_WeatherBuildGrid( void );
void	G_WeatherReadMap( void );
void	G_WeatherLegacyZone( int type );
void	G_InitWeather( void );
void	G_RunWeather( void );
float	G_WeatherPointWet( const vec3_t point );
float	G_WeatherPointSnow( const vec3_t point );
void	G_WeatherMatchReport( char *condition, int conditionSize, int *mode, int *wetPct, int *snowPct,
			char *mapWeather, int mapWeatherSize );

extern	vmCvar_t	g_carImpactTransfer;
extern	vmCvar_t	g_carImpactElasticity;
extern	vmCvar_t	g_slipstream;
extern	vmCvar_t	g_dragBestOf;
extern	vmCvar_t	g_dragTournament;
extern	vmCvar_t	g_dragTournamentSize;
extern	vmCvar_t	g_slipstreamStrength;
extern	vmCvar_t	g_slipstreamDistance;
// END

void	trap_Print( const char *text );
void	trap_Error( const char *text ) __attribute__((noreturn));
int		trap_Milliseconds( void );
// Shared text buffer for ghost files (g_ghost.c, g_ghost_record.c,
// g_ghost_ladder.c). Each user fills and consumes it within one call,
// never across frames, so one 2 MB buffer serves all three.
#define G_GHOST_TEXT_BUFFER_SIZE ( 2 * 1024 * 1024 + 1 )
extern char g_ghostTextBuffer[G_GHOST_TEXT_BUFFER_SIZE];

int	trap_RealTime( qtime_t *qtime );
int		trap_Argc( void );
void	trap_Argv( int n, char *buffer, int bufferLength );
void	trap_Args( char *buffer, int bufferLength );
int		trap_FS_FOpenFile( const char *qpath, fileHandle_t *f, fsMode_t mode );
void	trap_FS_Read( void *buffer, int len, fileHandle_t f );
void	trap_FS_Write( const void *buffer, int len, fileHandle_t f );
void	trap_FS_FCloseFile( fileHandle_t f );
int		trap_FS_GetFileList( const char *path, const char *extension, char *listbuf, int bufsize );
int		trap_FS_Seek( fileHandle_t f, long offset, int origin ); // fsOrigin_t
void	trap_LadderSubmit( const ladderMatchPayload_t *payload );
void	trap_LadderSubmitGhost( const ladderGhostMeta_t *meta, const char *data );
void	trap_LadderFetchGhosts( const ladderGhostFetch_t *request );
void	trap_SendConsoleCommand( int exec_when, const char *text );
void	trap_Cvar_Register( vmCvar_t *cvar, const char *var_name, const char *value, int flags );
void	trap_Cvar_Update( vmCvar_t *cvar );
void	trap_Cvar_Set( const char *var_name, const char *value );
int		trap_Cvar_VariableIntegerValue( const char *var_name );
float	trap_Cvar_VariableValue( const char *var_name );
void	trap_Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );
void	trap_LocateGameData( gentity_t *gEnts, int numGEntities, int sizeofGEntity_t, playerState_t *gameClients, int sizeofGameClient );
void	trap_DropClient( int clientNum, const char *reason );
void	trap_SendServerCommand( int clientNum, const char *text );
void	trap_SetConfigstring( int num, const char *string );
void	trap_GetConfigstring( int num, char *buffer, int bufferSize );
void	trap_GetUserinfo( int num, char *buffer, int bufferSize );
void	trap_SetUserinfo( int num, const char *buffer );
void	trap_GetServerinfo( char *buffer, int bufferSize );
void	trap_SetBrushModel( gentity_t *ent, const char *name );
	void	trap_Trace( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask );
	void	trap_TraceConvex( trace_t *results, const vec3_t start, const vec3_t end,
		const vec3_t mins, const vec3_t maxs, vec3_t *vertices, int numVertices,
		const vec3_t angles, int passEntityNum, int contentmask );
void trap_RallyPhysicsInit( float gravity );
void trap_RallyPhysicsShutdown( void );
void trap_RallyPhysicsStep( float frameSeconds );
qboolean trap_RallyPhysicsCreateBody( int entityNum,
	const rallyPhysicsBodyDesc_t *desc, const vec3_t *vertices, int numVertices );
void trap_RallyPhysicsRemoveBody( int entityNum );
qboolean trap_RallyPhysicsGetBodyState( int entityNum, rallyPhysicsBodyState_t *state );
void trap_RallyPhysicsVehicleContact( int entityNum, const vec3_t point,
	const vec3_t normal, const vec3_t vehicleVelocity, float vehicleMass,
	float impactScale, vec3_t objectImpulse );
void trap_RallyPhysicsApplyImpulse( int entityNum, const vec3_t point,
	const vec3_t impulse );
void trap_RallyPhysicsResetBody( int entityNum, const vec3_t origin,
	const vec3_t angles, const vec3_t linearVelocity );
// STONELANCE
void	trap_TraceCapsule( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask );
// END
int		trap_PointContents( const vec3_t point, int passEntityNum );
qboolean trap_InPVS( const vec3_t p1, const vec3_t p2 );
qboolean trap_InPVSIgnorePortals( const vec3_t p1, const vec3_t p2 );
void	trap_AdjustAreaPortalState( gentity_t *ent, qboolean open );
qboolean trap_AreasConnected( int area1, int area2 );
void	trap_LinkEntity( gentity_t *ent );
void	trap_UnlinkEntity( gentity_t *ent );
int		trap_EntitiesInBox( const vec3_t mins, const vec3_t maxs, int *entityList, int maxcount );
qboolean trap_EntityContact( const vec3_t mins, const vec3_t maxs, const gentity_t *ent );
int		trap_BotAllocateClient( void );
void	trap_BotFreeClient( int clientNum );
void	trap_GetUsercmd( int clientNum, usercmd_t *cmd );
qboolean	trap_GetEntityToken( char *buffer, int bufferSize );

int		trap_DebugPolygonCreate(int color, int numPoints, vec3_t *points);
void	trap_DebugPolygonDelete(int id);

int		trap_BotLibSetup( void );
int		trap_BotLibShutdown( void );
int		trap_BotLibVarSet(char *var_name, char *value);
int		trap_BotLibVarGet(char *var_name, char *value, int size);
int		trap_BotLibDefine(char *string);
int		trap_BotLibStartFrame(float time);
int		trap_BotLibLoadMap(const char *mapname);
int		trap_BotLibUpdateEntity(int ent, void /* struct bot_updateentity_s */ *bue);
int		trap_BotLibTest(int parm0, char *parm1, vec3_t parm2, vec3_t parm3);

int		trap_BotGetSnapshotEntity( int clientNum, int sequence );
int		trap_BotGetServerCommand(int clientNum, char *message, int size);
void	trap_BotUserCommand(int client, usercmd_t *ucmd);

int		trap_AAS_BBoxAreas(vec3_t absmins, vec3_t absmaxs, int *areas, int maxareas);
int		trap_AAS_AreaInfo( int areanum, void /* struct aas_areainfo_s */ *info );
void	trap_AAS_EntityInfo(int entnum, void /* struct aas_entityinfo_s */ *info);

int		trap_AAS_Initialized(void);
void	trap_AAS_PresenceTypeBoundingBox(int presencetype, vec3_t mins, vec3_t maxs);
float	trap_AAS_Time(void);

int		trap_AAS_PointAreaNum(vec3_t point);
int		trap_AAS_PointReachabilityAreaIndex(vec3_t point);
int		trap_AAS_TraceAreas(vec3_t start, vec3_t end, int *areas, vec3_t *points, int maxareas);

int		trap_AAS_PointContents(vec3_t point);
int		trap_AAS_NextBSPEntity(int ent);
int		trap_AAS_ValueForBSPEpairKey(int ent, char *key, char *value, int size);
int		trap_AAS_VectorForBSPEpairKey(int ent, char *key, vec3_t v);
int		trap_AAS_FloatForBSPEpairKey(int ent, char *key, float *value);
int		trap_AAS_IntForBSPEpairKey(int ent, char *key, int *value);

int		trap_AAS_AreaReachability(int areanum);

int		trap_AAS_AreaTravelTimeToGoalArea(int areanum, vec3_t origin, int goalareanum, int travelflags);
int		trap_AAS_EnableRoutingArea( int areanum, int enable );
int		trap_AAS_PredictRoute(void /*struct aas_predictroute_s*/ *route, int areanum, vec3_t origin,
							int goalareanum, int travelflags, int maxareas, int maxtime,
							int stopevent, int stopcontents, int stoptfl, int stopareanum);

int		trap_AAS_AlternativeRouteGoals(vec3_t start, int startareanum, vec3_t goal, int goalareanum, int travelflags,
										void /*struct aas_altroutegoal_s*/ *altroutegoals, int maxaltroutegoals,
										int type);
int		trap_AAS_Swimming(vec3_t origin);
int		trap_AAS_PredictClientMovement(void /* aas_clientmove_s */ *move, int entnum, vec3_t origin, int presencetype, int onground, vec3_t velocity, vec3_t cmdmove, int cmdframes, int maxframes, float frametime, int stopevent, int stopareanum, int visualize);


void	trap_EA_Say(int client, char *str);
void	trap_EA_SayTeam(int client, char *str);
void	trap_EA_Command(int client, char *command);

void	trap_EA_Action(int client, int action);
void	trap_EA_Gesture(int client);
void	trap_EA_Talk(int client);
void	trap_EA_Attack(int client);
void	trap_EA_Use(int client);
void	trap_EA_Respawn(int client);
void	trap_EA_Crouch(int client);
void	trap_EA_MoveUp(int client);
void	trap_EA_MoveDown(int client);
void	trap_EA_MoveForward(int client);
void	trap_EA_MoveBack(int client);
void	trap_EA_MoveLeft(int client);
void	trap_EA_MoveRight(int client);
void	trap_EA_SelectWeapon(int client, int weapon);
void	trap_EA_Jump(int client);
void	trap_EA_DelayedJump(int client);
void	trap_EA_Move(int client, vec3_t dir, float speed);
void	trap_EA_View(int client, vec3_t viewangles);

void	trap_EA_EndRegular(int client, float thinktime);
void	trap_EA_GetInput(int client, float thinktime, void /* struct bot_input_s */ *input);
void	trap_EA_ResetInput(int client);


int		trap_BotLoadCharacter(char *charfile, float skill);
void	trap_BotFreeCharacter(int character);
float	trap_Characteristic_Float(int character, int index);
float	trap_Characteristic_BFloat(int character, int index, float min, float max);
int		trap_Characteristic_Integer(int character, int index);
int		trap_Characteristic_BInteger(int character, int index, int min, int max);
void	trap_Characteristic_String(int character, int index, char *buf, int size);

int		trap_BotAllocChatState(void);
void	trap_BotFreeChatState(int handle);
void	trap_BotQueueConsoleMessage(int chatstate, int type, char *message);
void	trap_BotRemoveConsoleMessage(int chatstate, int handle);
int		trap_BotNextConsoleMessage(int chatstate, void /* struct bot_consolemessage_s */ *cm);
int		trap_BotNumConsoleMessages(int chatstate);
void	trap_BotInitialChat(int chatstate, char *type, int mcontext, char *var0, char *var1, char *var2, char *var3, char *var4, char *var5, char *var6, char *var7 );
int		trap_BotNumInitialChats(int chatstate, char *type);
int		trap_BotReplyChat(int chatstate, char *message, int mcontext, int vcontext, char *var0, char *var1, char *var2, char *var3, char *var4, char *var5, char *var6, char *var7 );
int		trap_BotChatLength(int chatstate);
void	trap_BotEnterChat(int chatstate, int client, int sendto);
void	trap_BotGetChatMessage(int chatstate, char *buf, int size);
int		trap_StringContains(char *str1, char *str2, int casesensitive);
int		trap_BotFindMatch(char *str, void /* struct bot_match_s */ *match, unsigned long int context);
void	trap_BotMatchVariable(void /* struct bot_match_s */ *match, int variable, char *buf, int size);
void	trap_UnifyWhiteSpaces(char *string);
void	trap_BotReplaceSynonyms(char *string, unsigned long int context);
int		trap_BotLoadChatFile(int chatstate, char *chatfile, char *chatname);
void	trap_BotSetChatGender(int chatstate, int gender);
void	trap_BotSetChatName(int chatstate, char *name, int client);
void	trap_BotResetGoalState(int goalstate);
void	trap_BotRemoveFromAvoidGoals(int goalstate, int number);
void	trap_BotResetAvoidGoals(int goalstate);
void	trap_BotPushGoal(int goalstate, void /* struct bot_goal_s */ *goal);
void	trap_BotPopGoal(int goalstate);
void	trap_BotEmptyGoalStack(int goalstate);
void	trap_BotDumpAvoidGoals(int goalstate);
void	trap_BotDumpGoalStack(int goalstate);
void	trap_BotGoalName(int number, char *name, int size);
int		trap_BotGetTopGoal(int goalstate, void /* struct bot_goal_s */ *goal);
int		trap_BotGetSecondGoal(int goalstate, void /* struct bot_goal_s */ *goal);
int		trap_BotChooseLTGItem(int goalstate, vec3_t origin, int *inventory, int travelflags);
int		trap_BotChooseNBGItem(int goalstate, vec3_t origin, int *inventory, int travelflags, void /* struct bot_goal_s */ *ltg, float maxtime);
int		trap_BotTouchingGoal(vec3_t origin, void /* struct bot_goal_s */ *goal);
int		trap_BotItemGoalInVisButNotVisible(int viewer, vec3_t eye, vec3_t viewangles, void /* struct bot_goal_s */ *goal);
int		trap_BotGetNextCampSpotGoal(int num, void /* struct bot_goal_s */ *goal);
int		trap_BotGetMapLocationGoal(char *name, void /* struct bot_goal_s */ *goal);
int		trap_BotGetLevelItemGoal(int index, char *classname, void /* struct bot_goal_s */ *goal);
float	trap_BotAvoidGoalTime(int goalstate, int number);
void	trap_BotSetAvoidGoalTime(int goalstate, int number, float avoidtime);
void	trap_BotInitLevelItems(void);
void	trap_BotUpdateEntityItems(void);
int		trap_BotLoadItemWeights(int goalstate, char *filename);
void	trap_BotFreeItemWeights(int goalstate);
void	trap_BotInterbreedGoalFuzzyLogic(int parent1, int parent2, int child);
void	trap_BotSaveGoalFuzzyLogic(int goalstate, char *filename);
void	trap_BotMutateGoalFuzzyLogic(int goalstate, float range);
int		trap_BotAllocGoalState(int state);
void	trap_BotFreeGoalState(int handle);

void	trap_BotResetMoveState(int movestate);
void	trap_BotMoveToGoal(void /* struct bot_moveresult_s */ *result, int movestate, void /* struct bot_goal_s */ *goal, int travelflags);
int		trap_BotMoveInDirection(int movestate, vec3_t dir, float speed, int type);
void	trap_BotResetAvoidReach(int movestate);
void	trap_BotResetLastAvoidReach(int movestate);
int		trap_BotReachabilityArea(vec3_t origin, int testground);
int		trap_BotMovementViewTarget(int movestate, void /* struct bot_goal_s */ *goal, int travelflags, float lookahead, vec3_t target);
int		trap_BotPredictVisiblePosition(vec3_t origin, int areanum, void /* struct bot_goal_s */ *goal, int travelflags, vec3_t target);
int		trap_BotAllocMoveState(void);
void	trap_BotFreeMoveState(int handle);
void	trap_BotInitMoveState(int handle, void /* struct bot_initmove_s */ *initmove);
void	trap_BotAddAvoidSpot(int movestate, vec3_t origin, float radius, int type);

int		trap_BotChooseBestFightWeapon(int weaponstate, int *inventory);
void	trap_BotGetWeaponInfo(int weaponstate, int weapon, void /* struct weaponinfo_s */ *weaponinfo);
int		trap_BotLoadWeaponWeights(int weaponstate, char *filename);
int		trap_BotAllocWeaponState(void);
void	trap_BotFreeWeaponState(int weaponstate);
void	trap_BotResetWeaponState(int weaponstate);

int		trap_GeneticParentsAndChildSelection(int numranks, float *ranks, int *parent1, int *parent2, int *child);

void	trap_SnapVector( float *v );

gentity_t *findradius (gentity_t *from, vec3_t org, float rad);
qboolean visible( gentity_t *ent1, gentity_t *ent2 );

#include "g_drag.h"
