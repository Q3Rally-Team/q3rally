
/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2002-2026 Q3Rally Team (Per Thormann - perle@q3rally.com)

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
#ifndef CG_LOCAL_H
#define CG_LOCAL_H
#include "../qcommon/q_shared.h"
#include "../qcommon/rally_colors.h"
#include "../qcommon/rally_plate_tools.h"
#include "../renderercommon/tr_types.h"
#include "../qcommon/rally_wheels.h"
#include "../game/bg_public.h"
#include "../qcommon/q_engine_sound.h"
#include "../game/bg_achievements.h"
#include "../game/profile_shared.h"
#include "cg_public.h"
#include "cg_race_result.h"
#include "cg_drag_log.h"
#include "cg_drag_bracket.h"
#include "cg_combat_log.h"


// The entire cgame module is unloaded and reloaded on each level change,
// so there is NO persistant data between levels on the client side.
// If you absolutely need something stored, it can either be kept
// by the server in the server stored userinfos, or stashed in a cvar.

#define	POWERUP_BLINKS		5

#define	POWERUP_BLINK_TIME	1000
#define	FADE_TIME			200
#define	PULSE_TIME			200
#define	DAMAGE_DEFLECT_TIME	100
#define	DAMAGE_RETURN_TIME	400
#define DAMAGE_TIME			500
#define	LAND_DEFLECT_TIME	150
#define	LAND_RETURN_TIME	300
#define	STEP_TIME			200
#define	DUCK_TIME			100
#define	PAIN_TWITCH_TIME	200
#define	WEAPON_SELECT_TIME	1400
#define	ITEM_SCALEUP_TIME	1000
#define	ZOOM_TIME			150
#define	ITEM_BLOB_TIME		200
#define	MUZZLE_FLASH_TIME	20
#define	SINK_TIME			1000		// time for fragments to sink into ground before going away
#define	ATTACKER_HEAD_TIME	10000
#define ACHIEVEMENT_LOCKED_TIME         650
#define HUD_TOAST_QUEUE_SIZE            12
/* the side of our car a Derby hit came from, as the HUD draws the car from
 * above with the front up (cg.derbyHitFxDir) */
#define DERBY_HIT_SEG_FRONT		0
#define DERBY_HIT_SEG_LEFT		1
#define DERBY_HIT_SEG_RIGHT		2
#define DERBY_HIT_SEG_REAR		3

#define HUD_TOAST_DISPLAY_TIME          1100
#define HUD_TOAST_FADE_TIME             300
#define HUD_TOAST_ANNOUNCEMENT_TIME     2200
#define HUD_TOAST_CLEAN_SECTOR_ITEM     -1

#define	PULSE_SCALE			1.5			// amount to scale up the icons when activating

#define	MAX_STEP_CHANGE		32


typedef enum {
    CG_HUD_TOAST_PICKUP,
    CG_HUD_TOAST_CLEAN_SECTOR,
    CG_HUD_TOAST_REWARD,
    CG_HUD_TOAST_ACHIEVEMENT,
    CG_HUD_TOAST_RANK,
    CG_HUD_TOAST_MESSAGE,
    CG_HUD_TOAST_HEAT,			/* drag: "Heat 2 of 3", the score under it */
    CG_HUD_TOAST_DERBY_HIT		/* derby: "Rear hit on Josh", the damage under it */
} cgHudToastType_t;

typedef struct {
    cgHudToastType_t type;
    int itemNum;
    int startTime;
    int eventTime;
    int duration;
    int rewardCount;
    qhandle_t iconShader;
    sfxHandle_t sound;
    qboolean soundPlayed;
    bgAchievementCategory_t achievementCategory;
    int achievementTier;
    int rankIndex;
    qboolean rankUp;
    char name[PROFILE_MAX_NAME];
    char message[128];
    int hitClient, hitZone, hitDamage;	/* CG_HUD_TOAST_DERBY_HIT */
    qboolean hitBonus;
} cgHudToast_t;


#define	MAX_VERTS_ON_POLY	10
// Q3Rally Code Start
//#define	MAX_MARK_POLYS		256
#define	MAX_MARK_POLYS		4096
// Q3Rally Code END

#define STAT_MINUS			10	// num frame for '-' stats digit

#define	ICON_SIZE			48
#undef	CHAR_WIDTH				// ignore define from libc
// Q3Rally Code Start
//#define	CHAR_WIDTH			32
//#define	CHAR_HEIGHT			48
#define	CHAR_WIDTH			21 //14
#define	CHAR_HEIGHT			21
// Q3Rally Code END
#define	TEXT_ICON_SPACE		4

#define	TEAMCHAT_WIDTH		80
#define TEAMCHAT_HEIGHT		8

// very large characters
#define	GIANT_WIDTH			22
#define	GIANT_HEIGHT		33

#define	NUM_CROSSHAIRS		10

#define TEAM_OVERLAY_MAXNAME_WIDTH	12
#define TEAM_OVERLAY_MAXLOCATION_WIDTH	16

// Q3Rally Code Start - update to sidepipe
// #define	DEFAULT_MODEL			"sarge"
#define	DEFAULT_MODEL			"sidepipe"
#define	CG_DEFAULT_ENGINE_SOUND	"sound/engines/default"	// used by every car without its own engine.cfg
#define	DEFAULT_SKIN			"red"
// Q3Rally Code END
#ifdef MISSIONPACK
#define	DEFAULT_TEAM_MODEL		"doom"
#define	DEFAULT_TEAM_HEAD		"classic"
#else
// Q3Rally Code Start
// #define	DEFAULT_TEAM_MODEL		"sarge"
// #define	DEFAULT_TEAM_HEAD		"sarge"
#define	DEFAULT_TEAM_MODEL		"sidepipe"
#define	DEFAULT_TEAM_HEAD		"classic"
#endif
#define	DEFAULT_HEAD			"classic"
#define	DEFAULT_RIM				RALLY_DEFAULT_RIM3D
#define	DEFAULT_PLATE			"plate_usa"
#define	DEFAULT_PLATE_SKIN		"usa_california"	// as q3_ui/ui_main.c registers "plate"
#define	DEFAULT_PLAYER_MODEL	"alpine/red"		// the "model" cvar's default (client, ui, cgame)

extern	vec4_t				bgColor; // Q3Rally Code - UPDATE change variable name?
// Q3Rally Code END

#define DEFAULT_REDTEAM_NAME		"Red Devils"
#define DEFAULT_BLUETEAM_NAME		"Blue Angels"
#define DEFAULT_GREENTEAM_NAME      "Green Hornets"
#define DEFAULT_YELLOWTEAM_NAME     "Yellow Beasts"

typedef enum {
	FOOTSTEP_NORMAL,
	FOOTSTEP_BOOT,
	FOOTSTEP_FLESH,
	FOOTSTEP_MECH,
	FOOTSTEP_ENERGY,
	FOOTSTEP_METAL,
	FOOTSTEP_SPLASH,

	FOOTSTEP_TOTAL
} footstep_t;

typedef enum {
	IMPACTSOUND_DEFAULT,
	IMPACTSOUND_METAL,
	IMPACTSOUND_FLESH
} impactSound_t;

//=================================================

// player entities need to track more information
// than any other type of entity.

// note that not every player entity is a client entity,
// because corpses after respawn are outside the normal
// client numbering range

// when changing animation, set animationTime to frameTime + lerping time
// The current lerp will finish out, then it will lerp to the new animation
typedef struct {
	int			oldFrame;
	int			oldFrameTime;		// time when ->oldFrame was exactly on

	int			frame;
	int			frameTime;			// time when ->frame will be exactly on

	float		backlerp;

	float		yawAngle;
	qboolean	yawing;
	float		pitchAngle;
	qboolean	pitching;

	int			animationNumber;	// may include ANIM_TOGGLEBIT
	animation_t	*animation;
	int			animationTime;		// time when the first frame of the animation will be exact
} lerpFrame_t;


typedef struct {
// Q3Rally Code Start( replaced player with car )
	lerpFrame_t		body, flag; // Q3Rally Code UPDATE: still need this body lerp?
//	lerpFrame_t		legs, torso;
// Q3Rally Code END
	int				painTime;
	int				painDirection;	// flip from 0 to 1
	int				lightningFiring;

	int				railFireTime;

	// machinegun spinning
	float			barrelAngle;
	int				barrelTime;
	qboolean		barrelSpinning;

	// Q3Rally: where the roof weapon's muzzle (tag_flash) was last drawn,
	// for effects started by events (Nitro Flamer side burst)
	vec3_t			muzzleOrigin;
	int				muzzleTime;
} playerEntity_t;

//=================================================



// centity_t have a direct corespondence with gentity_t in the game, but
// only the entityState_t is directly communicated to the cgame

// number of gib models that can be registered for a scripted object
#define MAX_SCRIPT_GIBS       5
typedef struct centity_s {
	entityState_t	currentState;	// from cg.frame
	entityState_t	nextState;		// from cg.nextFrame, if available
	qboolean		interpolate;	// true if next is valid to interpolate to
	qboolean		currentValid;	// true if cg.frame holds this entity

	int				muzzleFlashTime;	// move to playerEntity?
	int				previousEvent;
	int				teleportFlag;

	int				trailTime;		// so missile trails can handle dropped initial packets
	int				dustTrailTime;
    int             snowTrailTime;
    int             sandTrailTime;
	int				miscTime;

	int				snapShotTime;	// last time this entity was found in a snapshot

	playerEntity_t	pe;

	int				errorTime;		// decay the error from this time
	vec3_t			errorOrigin;
	vec3_t			errorAngles;
	
	qboolean		extrapolated;	// false if origin / angles is an interpolation
	vec3_t			rawOrigin;
	vec3_t			rawAngles;

	vec3_t			beamEnd;

	// exact interpolated position of entity on this frame
	vec3_t			lerpOrigin;
	vec3_t			lerpAngles;

// Q3Rally Code Start

	// race variables
	int				finishRaceTime;
	int				startRaceTime;
	int				dragPhase;
	int				dragCountdownTime;	// server time the start lights began, 0 if not armed
	int				dragGreenTime;		// server time of green, 0 until green has happened
	int				dragLaunchTime;
	int				dragFinishTime;
	int				dragTrapSpeed;

	int				startLapTime;
	int				lastStartLapTime;
	int				bestLapTime;

	int				bestLapStartTime;

	int				positionChangeTime;
	int				currentPosition;
	int				currentLap;
	int				bestLap;
	qboolean		eliminationOut;

	// variables for car graphics and physics
	float			steeringAngle;
	float			wheelAngles[4];
	float			wheelSpeeds[4];

	qboolean		wheelSkidding[4];

	vec3_t			lastSkidOrigin[4];
	// Q3Rally: skid mark ribbon of each tyre (CG_SkidRibbon)
	qboolean		skidRibbon[4];
	vec3_t			skidRibbonPoint[4];
	vec3_t			skidRibbonSide[4];
	float			skidRibbonDist[4];
	qhandle_t		skidRibbonShader[4];
	int				skidRibbonTime[4];		// last time the tyre skidded
	float			smokeTime[4];
	int				wetSprayTime[4];
	float			engineSmokeTime;
	float			engineSoundFrac;
	qboolean		engineSoundInitialized;
	float			engineLoad;
	float			engineDoppler;
	float			engineLastRpm;
	float			engineLastThrottle;
	int				engineLastGear;
	int				engineCutTime;		// ignition cut after a gear change ends here
	int				enginePopsLeft;
	int				enginePopTime;
	int				engineLastPop;
	int				engineHeardTime;	// last frame this car was handed to the mixer
	int				engineLastShift;
	int				engineNextBurst;	// no new backfire burst before this time

	int				skidSoundTime;
	int				tyreSoundFrame;		// Q3Rally: the tyres of this frame (cg.clientFrame)
	int				tyreSnowContacts;	// tyres on snow or ice
	int				tyreWetContacts;	// tyres on wet ground
	qboolean		tyreHardSkid;		// a tyre squeals (the skid loop plays)
	qboolean		tyreSoftSkid;		// a tyre slides on snow or ice (no squeal)
	int				tyreSamples;		// Q3Rally: tyre samples this frame (cg_cardirt.c)
	float			tyreDirtRate;		// dirt the tyres throw up
	vec3_t			tyreDirtColor;		// its colour, weighted by the rate
	int				tyreMudContacts;	// tyres on wet loose ground
	int				tyreRoadContacts;	// tyres on a road (dry or wet)
	int				tyreDryRoadContacts;	// tyres on a dry road
	int				tyreWaterContacts;	// tyres in water

	// Q3Rally: dirt on the car (cg_cardirt.c), on the entity of the client
	float			dirt;				// 0 clean to 1
	vec3_t			dirtColor;
	float			dirtMud;			// 0 dry dust to 1 wet mud
	float			dirtWet;			// wet paint
	float			dirtSnow;			// snow on the top
	float			dirtRubber;			// tyre rubber and brake dust from the road
	int				dirtTime;			// last update, 0 = not seen yet
	qboolean		dirtDead;			// destroyed at the last update

	// scripted object variables
	qboolean		scriptLoadAttempted;

	qhandle_t		hitSound;
	qhandle_t		preSoundLoop;
	qhandle_t		postSoundLoop;
	qhandle_t		destroySound;

	qhandle_t		modelHandle;
	qhandle_t		deadModelHandle;

	int			numGibModels;
	qhandle_t		gibModels[MAX_SCRIPT_GIBS];
	qhandle_t		gibSounds[MAX_SCRIPT_GIBS];
	qboolean		gibsSpawned;

	vec3_t			bezierDir;
	vec3_t			bezierPos;
	qboolean		bezierInitialized;
// Q3Rally Code END
} centity_t;


//======================================================================

// local entities are created as a result of events or predicted actions,
// and live independently from all server transmitted entities

typedef struct markPoly_s {
	struct markPoly_s	*prevMark, *nextMark;
	int			time;
	qhandle_t	markShader;
	qboolean	alphaFade;		// fade alpha instead of rgb
	int			lifeTime;		// Q3Rally: msec, 0 = MARK_TOTAL_TIME
	float		color[4];
	poly_t		poly;
	polyVert_t	verts[MAX_VERTS_ON_POLY];
} markPoly_t;


typedef enum {
	LE_MARK,
	LE_EXPLOSION,
	LE_SPRITE_EXPLOSION,
	LE_FRAGMENT,
	LE_MOVE_SCALE_FADE,
	LE_FALL_SCALE_FADE,
	LE_FADE_RGB,
	LE_SCALE_FADE,
	LE_SCOREPLUM,
#ifdef MISSIONPACK
	LE_KAMIKAZE,
	LE_INVULIMPACT,
	LE_INVULJUICED,
#endif
	LE_SHOWREFENTITY
} leType_t;

typedef enum {
	LEF_PUFF_DONT_SCALE  = 0x0001,			// do not scale size over time
	LEF_TUMBLE			 = 0x0002,			// tumble over time, used for ejecting shells
	LEF_SOUND1			 = 0x0004,			// sound 1 for kamikaze
	LEF_SOUND2			 = 0x0008,			// sound 2 for kamikaze
// Q3Rally Code Start
	LEF_SCALE_FADE_OUT	 = 0x0010
// Q3Rally Code END
} leFlag_t;

typedef enum {
	LEMT_NONE,
	LEMT_BURN,
// Q3Rally Code Start
	LEMT_OIL,
// Q3Rally Code END
	LEMT_BLOOD
} leMarkType_t;			// fragment local entities can leave marks on walls

typedef enum {
	LEBS_NONE,
	LEBS_BLOOD,
// Q3Rally Code Start
	LEBS_OIL,
	LEBS_DEBRIS,
// Q3Rally Code END
	LEBS_BRASS
} leBounceSoundType_t;	// fragment local entities can make sounds on impacts

typedef enum {
	LETT_NONE,				// does not emit a puff trail
	LETT_BLOOD,				// emits a blood trail
	LETT_DEBRIS_CONCRETE,	// emits a (gray) smoke trail
	LETT_DEBRIS_WOOD		// emits a (brown) dust trail
} leTrailType_t;		// defines bounce behavior and trail on fragment local entities

typedef enum {
        PT_GRAVITY,
        PT_LINEAR_UP,
        PT_LINEAR_DOWN,
        PT_LINEAR_BOTH
} particleType_t;

// ghost playback ---------------------------------------------------------------
#define MAX_GHOST_FRAMES 16384
#define MAX_BASE_GHOST_TRANSFER_FRAMES 512
#define MAX_LADDER_GHOST_ENTRIES 64

// Ghost Race client commands that are repeated until the server answers
#define GHOSTCMD_LIST   0       // lghostlistreq -> lghostlist
#define GHOSTCMD_PICK   1       // lghostpick    -> lghostpickok / lghostmeta / lghostfail
#define GHOSTCMD_OPP    2       // ghostopp      -> lghostoppok
#define GHOSTCMD_ROUTE  3       // ghostroutereq -> ghostmeta (server route for the racing line)
#define GHOSTCMD_KINDS  4

typedef struct ladderGhostEntry_s {
        int                     lapMs;
        char            vehicle[32];
        char            name[40];
        char            cacheFile[MAX_QPATH];
} ladderGhostEntry_t;

typedef struct ghostFrame_s {
        int                     timeOffset;
        qboolean        required;       // recording anchor: start, checkpoint, or finish
        vec3_t          origin;
        vec3_t          angles;
        vec3_t          velocity;
        int                     buttons;
        int                     forwardmove;
        int                     upmove;
} ghostFrame_t;

typedef struct ghostRecording_s {
        ghostFrame_t    frames[MAX_GHOST_FRAMES];
        int                     startIndex;
        int                     writeIndex;
        int                     frameCount;
        int                     duration;
        qboolean        valid;
} ghostRecording_t;

typedef struct localEntity_s {
	struct localEntity_s	*prev, *next;
	leType_t		leType;
	int				leFlags;

	int				startTime;
	int				endTime;
	int				fadeInTime;

	float			lifeRate;			// 1.0 / (endTime - startTime)

	trajectory_t	pos;
	trajectory_t	angles;

	float			bounceFactor;		// 0.0 = no bounce, 1.0 = perfect

	float			color[4];

	float			radius;

	float			light;
	vec3_t			lightColor;

	leMarkType_t		leMarkType;			// mark to leave on fragment impact
	leBounceSoundType_t	leBounceSoundType;	// sound to play on fragment impact
	leTrailType_t		leTrailType;		// trail to show behind fragment

	refEntity_t		refEntity;		

	// Q3Rally: a flying 3D wheel draws these (rally_wheels.h; wheel3d.base 0: none)
	rallyWheel_t	wheel3d;
	vec3_t			wheelMins, wheelMaxs;
	// Q3Rally: a burnt-out wreck also draws its charred inner panels and smokes
	qhandle_t		wreckInner;
	int				wreckSmokeTime;
} localEntity_t;

//======================================================================


typedef struct {
	int				client;
	int				score;
	int				ping;
	int				time;
	int				scoreFlags;
	int				powerUps;
	int				accuracy;
	int				impressiveCount;
	int				impressiveTelefragCount;
	int				excellentCount;
	int				guantletCount;
	int				defendCount;
	int				assistCount;
	int				captures;
	qboolean	    perfect;
	int				team;
	int				damageDealt;
	int				damageTaken;
	int				integrity;
	int				position;
				int				kothHillKills;
				int				kothTeamHoldTimeMs;
				int				kothContestTimeMs;
				int				kothHoldTimeMs;
				int				rankTier;
	/* Autoball, from the "abStats" command */
	int				autoballGoals;
	int				autoballAssists;
	int				autoballSaves;
	int				autoballShots;
	int				autoballDemos;
	int				autoballBestShot;	/* km/h */
} score_t;

// each client has an associated clientInfo_t
// that contains media references necessary to present the
// client model and other color coded effects
// this is regenerated each time a client's configstring changes,
// usually as a result of a userinfo (name, model, etc) change
#define	MAX_CUSTOM_SOUNDS	32

typedef struct {
	qboolean		infoValid;

	char			name[MAX_QPATH];
	team_t			team;

	int				botSkill;		// 0 = not bot, 1-5 = bot

	vec3_t			color1;
	vec3_t			color2;
	
	byte c1RGBA[4];
	byte c2RGBA[4];

	int				score;			// updated by score servercmds
	int				location;		// location index for team mode
	int				health;			// you only get this info about your teammates
	int				armor;
	int				curWeapon;

	int				handicap;
	int				wins, losses;	// in tourney mode

	int				teamTask;		// task in teamplay (offence/defence)
	qboolean		teamLeader;		// true when this is a team leader

	int				powerups;		// so can display quad/flag status

	int				medkitUsageTime;
	int				invulnerabilityStartTime;
	int				invulnerabilityStopTime;

	int				breathPuffTime;

	// when clientinfo is changed, the loading of models/skins/sounds
	// can be deferred until you are dead, to prevent hitches in
	// gameplay
	char			modelName[MAX_QPATH];
	char			skinName[MAX_QPATH];
	char			headModelName[MAX_QPATH];
// Q3Rally Code Start
	char			rimName[MAX_QPATH];
	char			plateName[MAX_QPATH];
	char			plateSkinName[MAX_QPATH];
//	char			headSkinName[MAX_QPATH];
// Q3Rally Code END
	char			redTeam[MAX_TEAMNAME];
	char			blueTeam[MAX_TEAMNAME];
	qboolean		deferred;

	qboolean		newAnims;		// true if using the new mission pack animations
// Q3Rally Code Start
/*
	qboolean		fixedlegs;		// true if legs yaw is always the same as torso yaw
	qboolean		fixedtorso;		// true if torso never changes yaw
*/
// Q3Rally Code END

// Q3Rally Code - UPDATE dont need this headOffset or footsteps and gender maybe?
	vec3_t			headOffset;		// move head in icon views
	footstep_t		footsteps;
	gender_t		gender;			// from model

// Q3Rally Code Start( replaced player with car )
	qhandle_t		bodyModel;
	qhandle_t		bodySkin;

	qhandle_t		wheelModel;
	qhandle_t		wheelSkin;
	rallyWheel_t	wheel3d;		// 3D tyre and rim (rally_wheels.h); wheel3d.base 0: the old flat rim skin
	// Q3Rally: what an exploding car leaves (models/players/<car>/wreck,
	// tools/carbuild/damage/make_wrecks.py); 0 when the car has none
	qhandle_t		wreckModel, wreckInnerModel;
	qhandle_t		panelModels[6];
	vec3_t			wheelMins, wheelMaxs;	// bounds of the car's wheel.md3: size of the 3D wheel
/*
	qhandle_t		legsModel;
	qhandle_t		legsSkin;

	qhandle_t		torsoModel;
	qhandle_t		torsoSkin;
*/
// Q3Rally Code END

	qhandle_t		headModel;
	qhandle_t		headSkin;

// Q3Rally Code Start( add head support and custom rims )
	// other models
	qhandle_t		plateModel;
	qhandle_t		plateShader;

	qhandle_t		suspCModel;
/*
	qhandle_t		suspFModel;
	qhandle_t		suspRModel;
*/

	int				controlMode;
// Q3Rally Code END

	qhandle_t		modelIcon;

// Q3Rally Code UPDATE dont need animations?
	animation_t		animations[MAX_TOTALANIMATIONS];

	sfxHandle_t		sounds[MAX_CUSTOM_SOUNDS];
	int				engineSound;		// Q3Rally engine sound handle, 0 = none
	sfxHandle_t		enginePops[4];		// backfires, sound/.../pop1..4.wav
	int				engineNumPops;
	sfxHandle_t		engineShift[2];		// gear change clack, shift1..2.wav
	int				engineNumShift;

// Q3Rally Code Start
	int				clientNum;
	qboolean		manualShift;
	int				transmissionMode;
	qboolean		oppositeRoll;

	int				position;

// Q3Rally Code END
} clientInfo_t;


// each WP_* weapon enum has an associated weaponInfo_t
// that contains media references necessary to present the
// weapon and its effects
typedef struct weaponInfo_s {
	qboolean		registered;
	gitem_t			*item;

	qhandle_t		handsModel;			// the hands don't actually draw, they just position the weapon
	qhandle_t		weaponModel;
	qhandle_t		barrelModel;
	qhandle_t		flashModel;

	vec3_t			weaponMidpoint;		// so it will rotate centered instead of by tag

	float			flashDlight;
	vec3_t			flashDlightColor;
	sfxHandle_t		flashSound[4];		// fast firing weapons randomly choose

	qhandle_t		weaponIcon;
	qhandle_t		ammoIcon;

	qhandle_t		ammoModel;

	qhandle_t		missileModel;
	sfxHandle_t		missileSound;
	void			(*missileTrailFunc)( centity_t *, const struct weaponInfo_s *wi );
	float			missileDlight;
	vec3_t			missileDlightColor;
	int				missileRenderfx;

	void			(*ejectBrassFunc)( centity_t * );

	float			trailRadius;
	float			wiTrailTime;

	sfxHandle_t		readySound;
	sfxHandle_t		firingSound;
} weaponInfo_t;


// each IT_* item has an associated itemInfo_t
// that constains media references necessary to present the
// item and its effects
typedef struct {
	qboolean		registered;
	qhandle_t		models[MAX_ITEM_MODELS];
	qhandle_t		icon;
} itemInfo_t;


typedef struct {
	int				itemNum;
} powerupInfo_t;


#define MAX_SKULLTRAIL		10

typedef struct {
	vec3_t positions[MAX_SKULLTRAIL];
	int numpositions;
} skulltrail_t;


#define MAX_SOUNDBUFFER		25

// Q3Rally: the lead calls (CG_LeadCalls)
#define LEADCALL_TAKEN		1
#define LEADCALL_TIED		2
#define LEADCALL_LOST		3
#define LEADCALL_HOLD		1500	// the order has to hold this long
#define LEADCALL_GAP		6000	// at most one call this often

//======================================================================

// all cg.stepTime, cg.duckTime, cg.landTime, etc are set to cg.time when the action
// occurs, and they will have visible effects for #define STEP_TIME or whatever msec after

#define MAX_PREDICTED_EVENTS	16
 
typedef struct {
	int			clientFrame;		// incremented each frame

	int			clientNum;
	
	qboolean	demoPlayback;
	qboolean	trunkOpen;
	qboolean	trunkUseHeld;
	int		trunkSelected;
	int		trunkOpenTime;
	qboolean	levelShot;			// taking a level menu screenshot
	int			deferredPlayerLoading;
	qboolean	loading;			// don't defer players at initial startup
	qboolean	intermissionStarted;	// don't play voice rewards, because game will end shortly

	// there are only one or two snapshot_t that are relevant at a time
	int			latestSnapshotNum;	// the number of snapshots the client system has received
	int			latestSnapshotTime;	// the time from latestSnapshotNum, so we don't need to read the snapshot yet

	snapshot_t	*snap;				// cg.snap->serverTime <= cg.time
	snapshot_t	*nextSnap;			// cg.nextSnap->serverTime > cg.time, or NULL
	snapshot_t	activeSnapshots[2];

	float		frameInterpolation;	// (float)( cg.time - cg.frame->serverTime ) / (cg.nextFrame->serverTime - cg.frame->serverTime)

	qboolean	thisFrameTeleport;
	qboolean	nextFrameTeleport;

	int			frametime;		// cg.time - cg.oldTime

	int			time;			// this is the time value that the client
								// is rendering at.
	int			oldTime;		// time at last frame, used for missile trails and prediction checking

	int			physicsTime;	// either cg.snap->time or cg.nextSnap->time

	int			timelimitWarnings;	// 5 min, 1 min, overtime
	int			fraglimitWarnings;

	qboolean	mapRestart;			// set on a map restart to set back the weapon

	qboolean	renderingThirdPerson;		// during deaths, chasecams, etc

	// prediction state
	qboolean	hyperspace;				// true if prediction has hit a trigger_teleport
	playerState_t	predictedPlayerState;
	centity_t		predictedPlayerEntity;
	qboolean	validPPS;				// clear until the first call to CG_PredictPlayerState
	int			predictedErrorTime;
	vec3_t		predictedError;

	int			eventSequence;
	int			predictableEvents[MAX_PREDICTED_EVENTS];

	float		stepChange;				// for stair up smoothing
	int			stepTime;

	float		duckChange;				// for duck viewheight smoothing
	int			duckTime;

	float		landChange;				// for landing hard
	int			landTime;

	// input state sent to server
	int			weaponSelect;

	// auto rotating items
	vec3_t		autoAngles;
	vec3_t		autoAxis[3];
	vec3_t		autoAnglesFast;
	vec3_t		autoAxisFast[3];

	// view rendering
	refdef_t	refdef;
	refdef_t	mirrorRefdef;
	refdef_t	mmapRefdef;	            // minimap rendering
	vec3_t		refdefViewAngles;		// will be converted to refdef.viewaxis
    float		fov;					// either range checked cg_fov or forced value
	float		tvCamFov;				// > 0: the TV camera's zoom this frame (cg_view.c)

	// zoom key
	qboolean	zoomed;
	int			zoomTime;
	float		zoomSensitivity;

	// information screen text during loading
	char		infoScreenText[MAX_STRING_CHARS];

	// scoreboard
	int			scoresRequestTime;
	int			numScores;
	int			selectedScore;
	int			teamScores[4];
	int			teamTimes[4];
	score_t		scores[MAX_CLIENTS];
	qboolean	showScores;
	qboolean	scoreBoardShowing;
	int			scoreFadeTime;
	int			eliminationPlayersRemaining;
	int			eliminationWarningTime;
	qboolean	eliminationWarningActive;
	char		killerName[MAX_NAME_LENGTH];
	char			spectatorList[MAX_STRING_CHARS];		// list of names
	int				spectatorLen;												// length of list
	float			spectatorWidth;											// width in device units
	int				spectatorTime;											// next time to offset
	int				spectatorPaintX;										// current paint x
	int				spectatorPaintX2;										// current paint x
	int				spectatorOffset;										// current offset from start
	int				spectatorPaintLen; 									// current offset from start

	// centerprinting
	int			centerPrintTime;
	int			centerPrintCharWidth;
	int			centerPrintY;
	char		centerPrint[1024];
	int			centerPrintLines;

	char		countDownPrint[16];
	int			countDownEnd;
	int			kothDeathTime;		// serverTime when local player entered PM_DEAD in KOTH
	int			kothRespawnAt;		// serverTime when next KOTH respawn wave should trigger
	int			kothLastOwner;		// previous owner seen from CS_KOTHSTATUS
	int			kothLastContested;	// previous contested flag seen from CS_KOTHSTATUS
	int			kothStatusInitialized;
	int			kothLossFlashUntil;	// local-team-loss tint end time
	int			kothOwnerChangeTime;	// cg.time of the last hill owner change (crown hop)

	// low ammo warning state
	int			lowAmmoWarning;		// 1 = low, 2 = empty

	// crosshair client ID
	int			crosshairClientNum;
	int			crosshairClientTime;

	// powerup active flashing
	int			powerupActive;
	int			powerupTime;

	// attacking player
	int			attackerTime;
	int			voiceTime;

        cgHudToast_t            hudToastQueue[HUD_TOAST_QUEUE_SIZE];
        int                     hudToastQueueCount;

	// sound buffer mainly for announcer sounds
	int			soundBufferIn;
	int			soundBufferOut;
	int			soundTime;
	// Q3Rally: the lead calls, held back until the order settles (cg_playerstate.c)
	int			leadPending;		// LEADCALL_*: the state to call, 0 none
	int			leadPendingTime;	// when it may be called, if it still holds
	int			leadCalled;			// the state last called (or taken silently)
	int			leadNextTime;		// no lead call before this
	qhandle_t	soundBuffer[MAX_SOUNDBUFFER];

	// warmup countdown
	int			warmup;
	int			warmupCount;

	//==========================

	int			itemPickup;
	int			itemPickupTime;
	int			itemPickupBlendTime;	// the pulse around the crosshair is timed separately

	int			weaponSelectTime;
	int			weaponAnimation;
	int			weaponAnimationTime;

	// blend blobs
	float		damageTime;
	float		damageX, damageY, damageValue;
	int			derbyHitFxTime;
	int			derbyHitFxLevel;
	int			derbyHitFxDamage;
	int			derbyHitFxDir;		/* DERBY_HIT_SEG_*: the side hit; -1 unknown, -2 roof or underbody */
	int			derbyLastDamageTaken;	/* previous STAT_DAMAGE_TAKEN for delta detection */

	// status bar head
	float		headYaw;
	float		headEndPitch;
	float		headEndYaw;
	int			headEndTime;
	float		headStartPitch;
	float		headStartYaw;
	int			headStartTime;

	// view movement
	float		v_dmg_time;
	float		v_dmg_pitch;
	float		v_dmg_roll;

	// temp working variables for player view
	float		bobfracsin;
	int			bobcycle;
	float		xyspeed;
	int     nextOrbitTime;

	//qboolean cameraMode;		// if rendering from a loaded camera


	// development tool
	refEntity_t		testModelEntity;
	char			testModelName[MAX_QPATH];
	qboolean		testGun;
	int			wrongWayTime;
	int			wrongWayStartTime;
	car_t		car;
	int			pDebug;
	qboolean	showHUD;
	qboolean	newSnap;
//	int			lastPhysicsCommand;
	int			currentBezierPoint;

	// ghost playback/recording
	ghostRecording_t	ghostRecording;
	ghostRecording_t	ghostPlayback;
	ghostRecording_t	baseGhost;
	qboolean	ghostRecordingActive;
	int			ghostRecordingStartTime;
	qboolean	ghostRecordingHasLastSample;
	qboolean	ghostRecordingOverflowed;
	int			ghostRecordingLastSampleTime;
	int			ghostRecordingLastCheckpoint;
	// resets/teleports during the recording (time offsets): such laps are not
	// "clean" and are not preferred as bot routes
	int			ghostIncidentTimes[16];
	int			ghostIncidentCount;
	qboolean	ghostIncidentHavePrev;
	int			ghostIncidentPrevTime;
	int			ghostIncidentPrevTeleport;
	vec3_t		ghostIncidentPrevOrigin;
	vec3_t		ghostRecordingLastSampleOrigin;
	vec3_t		ghostRecordingLastSampleAngles;
	qboolean	baseGhostAvailable;
	qboolean	baseGhostStatusKnown;
	qboolean	baseGhostTransferPending;
	qboolean	baseGhostTransferFailed;
	int			baseGhostTransferExpected;
	int			baseGhostTransferReceived;
	int			baseGhostTransferFirstTime;
	int			baseGhostTransferBestTime;
	int			baseGhostBestTime;
	char			baseGhostVehicle[MAX_QPATH];
	char			baseGhostPath[MAX_QPATH];

	// Ghost Race: ladder ghost picked as opponent (cg_ghost_picker.c)
	ghostRecording_t	ladderGhost;
	ladderGhostEntry_t	ladderGhostEntries[MAX_LADDER_GHOST_ENTRIES];
	int			ladderGhostEntryCount;
	int			ladderGhostListExpected;
	qboolean	ladderGhostListReady;
	qboolean	ladderGhostListFromCache;
	int			ladderGhostSelected;		// entry index, -1 = none
	qboolean	ladderGhostAvailable;
	qboolean	ladderGhostPending;
	qboolean	ladderGhostFailed;
	int			ladderGhostTransferExpected;
	int			ladderGhostTransferReceived;
	qboolean	ladderPickerOpen;
	// Ghost Race: result of the finished run against the ghost
	qboolean	ghostResultValid;
	qboolean	ghostResultWon;
	int			ghostResultPlayerMs;
	int			ghostResultGhostMs;
	int			ghostResultTime;
	char		ghostResultName[40];
	qboolean	ghostFinishOnly;	// finished without a ghost: neutral banner
	// Ghost Race results of every driver, from the server ("lghostresult")
	struct {
		qboolean	valid;
		qboolean	won;
		int			playerMs;
		int			ghostMs;
		char		name[40];
	} ghostRaceResults[MAX_CLIENTS];
	char		ghostOpponentReported[64];	// last "ghostopp" sent
	// Ghost commands with retry (cg_ghost_picker.c): a dedicated server
	// drops a client command that follows the previous one within a second
	// (sv_floodProtect), e.g. right after the HUD's "score" request.
	struct {
		char		text[96];
		qboolean	pending;		// not answered yet
		qboolean	sent;
		int			sentAt;
		int			tries;
	} ghostCmds[GHOSTCMD_KINDS];
	qboolean	ghostCmdAnySent;
	int			ghostCmdLastSent;
	int			ghostOpponentPendingMs;		// lap time in the unanswered "ghostopp"
	qboolean	ladderGhostPickAcked;		// server took the pick, ghost data follows
	int			ladderGhostPickAckedAt;
	qboolean	ladderPickerManual;		// opened with "ghostpicker": stays open in the race
	qboolean	ladderPickerAutoShown;
	qboolean	ladderPickerAllVehicles;
	int			ladderPickerCursor;
	int			ladderPickerScroll;
	qboolean	personalGhostAvailable;
	int			personalGhostBestTime;
	char			personalGhostVehicle[MAX_QPATH];
	char			personalGhostPath[MAX_QPATH];
	qboolean	personalGhostSearchValid;
	qboolean	personalGhostSearchFound;
	int			personalGhostSearchTrackLength;
	int			personalGhostSearchTrackReversed;
	int			personalGhostSearchBestTime;
	char			personalGhostSearchMap[MAX_QPATH];
	char			personalGhostSearchVehicle[MAX_QPATH];
	char			personalGhostSearchPath[MAX_QPATH];
	int			ghostSplitLastNextCheckpoint;
	int			ghostSplitLastLapStartTime;
	int			ghostSplitDeltaMs;
	int			ghostSplitDeltaTime;
	qboolean	ghostSplitDeltaValid;
	/* this lap's splits against the ghost, for the HUD's split list */
#define MAX_GHOST_SPLITS 64
	int			ghostSplitLapStart;					/* startLapTime they belong to */
	int			ghostSplitCount;
	int			ghostSplitCheckpoint[MAX_GHOST_SPLITS];
	int			ghostSplitElapsed[MAX_GHOST_SPLITS];	/* our time into the lap */
	int			ghostSplitDeltaAt[MAX_GHOST_SPLITS];	/* to the ghost, negative: ahead */
	/* the same for the best lap, for the end screen */
	int			ghostBestSplitCount, ghostBestSplitLapMs, ghostBestSplitLap;
	int			ghostBestSplitCheckpoint[MAX_GHOST_SPLITS];
	int			ghostBestSplitDeltaAt[MAX_GHOST_SPLITS];
	int			ghostPrevPersonalMs;	/* the personal ghost's lap before this run replaced it, 0: none */
	float		raceTopSpeed;		/* the end screen: our top speed in this race (display units) */
} cg_t;


// all of the model, shader, and sound references that are
// loaded at gamestate time are stored in cgMedia_t
// Other media that can be tied to clients, weapons, or items are
// stored in the clientInfo_t, itemInfo_t, weaponInfo_t, and powerupInfo_t
typedef enum {
	RALLY_FONT_ATLAS_256,
	RALLY_FONT_ATLAS_512,
	RALLY_FONT_ATLAS_1024,
	RALLY_FONT_ATLAS_COUNT
} rallyFontAtlas_t;

typedef struct {
	qhandle_t	charsetShader;
	qhandle_t	frontendCharset[RALLY_FONT_ATLAS_COUNT];
	qhandle_t	ingameCharset[RALLY_FONT_ATLAS_COUNT];
	qhandle_t	charsetProp;
	qhandle_t	charsetPropGlow;
	qhandle_t	charsetPropB;
	qhandle_t	whiteShader;
	qhandle_t	flameBallShader;
	qhandle_t	flameExplosionShader;

	qhandle_t	redFlagModel;
	qhandle_t	blueFlagModel;
    qhandle_t   greenFlagModel;
    qhandle_t   yellowFlagModel;
	qhandle_t	neutralFlagModel;
	qhandle_t	pennantShader;		// Q3Rally: pennant of a flag carrier
    qhandle_t   redSigilModel;
    qhandle_t   blueSigilModel;
    qhandle_t   greenSigilModel;
    qhandle_t   yellowSigilModel;
    qhandle_t   neutralSigilModel;
	qhandle_t	flagShader[4];
	/* KOTH hill indicator shaders */
	qhandle_t   kothCrownModel;             /* floating crown above the hill: models/mapobjects/koth/crown.md3 */
	qhandle_t   kothPostModel;              /* bollards on the hill border: models/mapobjects/koth/post.md3 */
	qhandle_t   kothGlowShader;             /* soft additive glow sprite: gfx/misc/koth_glow */
	qhandle_t   potatoBombModel;            /* Hot Potato: the bomb over the carrier */
	qhandle_t   potatoGlowShader;           /* its fuse spark and warning glow */
	sfxHandle_t potatoTickSound;
	sfxHandle_t potatoAlarmSound;           /* you have the bomb */
	qhandle_t   potatoShieldModel;          /* the bomb shield pickup */
	qhandle_t   potatoShieldShell;          /* round a shielded car */
	qhandle_t   medalKothCapture;           /* KOTH hill-capture reward sprite */
	qhandle_t   medalKothDefend;            /* KOTH hill-defend reward sprite */
	qhandle_t	flagPoleModel;
	qhandle_t	flagFlapModel;

	qhandle_t	redFlagFlapSkin;
	qhandle_t	blueFlagFlapSkin;
	qhandle_t	greenFlagFlapSkin;
	qhandle_t	yellowFlagFlapSkin;
	qhandle_t	neutralFlagFlapSkin;

	qhandle_t	redFlagBaseModel;
	qhandle_t	blueFlagBaseModel;
	qhandle_t	neutralFlagBaseModel;

	qhandle_t	armorModel;
	qhandle_t	armorIcon;

	qhandle_t	teamStatusBar;

	qhandle_t	deferShader;

	// gib explosions

	qhandle_t	gibFan;
	qhandle_t	gibHose1;
	qhandle_t	gibHose2;
	qhandle_t	gibMuffler;
	qhandle_t	gibPiston;
	qhandle_t	gibShock;
	qhandle_t	gibSteer;

	qhandle_t	gibAbdomen;
	qhandle_t	gibArm;
	qhandle_t	gibChest;
	qhandle_t	gibFist;
	qhandle_t	gibFoot;
	qhandle_t	gibForearm;
	qhandle_t	gibIntestine;
	qhandle_t	gibLeg;
	qhandle_t	gibSkull;
	qhandle_t	gibBrain;

	// debris explosions
	qhandle_t	debrislight1;
	qhandle_t	debrislight2;
	qhandle_t	debrislight3;
	qhandle_t	debrislight4;
	qhandle_t	debrislight5;
	qhandle_t	debrislight6;
	qhandle_t	debrislight7;
	qhandle_t	debrislight8;

	qhandle_t	debrisdark1;
	qhandle_t	debrisdark2;
	qhandle_t	debrisdark3;
	qhandle_t	debrisdark4;
	qhandle_t	debrisdark5;
	qhandle_t	debrisdark6;
	qhandle_t	debrisdark7;
	qhandle_t	debrisdark8;

	qhandle_t	debrislightlarge1;
	qhandle_t	debrislightlarge2;
	qhandle_t	debrislightlarge3;

	qhandle_t	debrisdarklarge1;
	qhandle_t	debrisdarklarge2;
	qhandle_t	debrisdarklarge3;

	qhandle_t	debriswood1;
	qhandle_t	debriswood2;
	qhandle_t	debriswood3;
	qhandle_t	debriswood4;
	qhandle_t	debriswood5;

	qhandle_t	debrisglass1;
	qhandle_t	debrisglass2;
	qhandle_t	debrisglass3;
	qhandle_t	debrisglass4;
	qhandle_t	debrisglass5;

	qhandle_t	debrisglasslarge1;
	qhandle_t	debrisglasslarge2;
	qhandle_t	debrisglasslarge3;
	qhandle_t	debrisglasslarge4;
	qhandle_t	debrisglasslarge5;
	
	qhandle_t debrisstone1;
	qhandle_t debrisstone2;
	qhandle_t debrisstone3;
	qhandle_t debrisstone4;
	qhandle_t debrisstone5;


	qhandle_t	smoke2;

	qhandle_t	machinegunBrassModel;
	qhandle_t	shotgunBrassModel;

	qhandle_t	railRingsShader;
	qhandle_t	railCoreShader;

	qhandle_t	lightningShader;

	qhandle_t	friendShader;

	qhandle_t	balloonShader;
	qhandle_t	connectionShader;

	qhandle_t	selectShader;
	qhandle_t	select2Shader;
	qhandle_t	viewBloodShader;
	qhandle_t	tracerShader;
	qhandle_t	crosshairShader[NUM_CROSSHAIRS];
	qhandle_t	lagometerShader;
	qhandle_t	backTileShader;
	qhandle_t	noammoShader;

	qhandle_t	smokePuffShader;
	qhandle_t	smokePuffRageProShader;
	qhandle_t	shotgunSmokePuffShader;
	qhandle_t	plasmaBallShader;
	qhandle_t	waterBubbleShader;
	qhandle_t	bloodTrailShader;
  	qhandle_t	glass01;
  	qhandle_t	glass02;
  	qhandle_t	glass03;

  	qhandle_t	wood01;
  	qhandle_t	wood02;
  	qhandle_t	wood03;
  	
  	qhandle_t	metal01;
  	qhandle_t	metal02;
  	qhandle_t	metal03;


	qhandle_t	numberShaders[11];

	qhandle_t	shadowMarkShader;

	qhandle_t	botSkillShaders[5];

	// wall mark shaders
	qhandle_t	wakeMarkShader;
	qhandle_t	bloodMarkShader;
	qhandle_t	bulletMarkShader;
	qhandle_t	bioMarkShader;
	qhandle_t	oilMarkShader;
	qhandle_t	sparkShader;
	qhandle_t	burnMarkShader;
	qhandle_t	holeMarkShader;
	qhandle_t	energyMarkShader;

	// powerup shaders
	qhandle_t	quadShader;
	qhandle_t	redQuadShader;
	qhandle_t	quadWeaponShader;
	qhandle_t	invisShader;
	qhandle_t	ghostShader;
	qhandle_t	regenShader;
	qhandle_t	battleSuitShader;
	qhandle_t	hasteShader;
	qhandle_t	shieldShader;
	qhandle_t	nosShader;		// Q3Rally: shell of a car burning NOS


	qhandle_t	battleWeaponShader;
	qhandle_t	hastePuffShader;
	qhandle_t	SMAsphaltShader;
	qhandle_t	SMDirtShader;
	qhandle_t	SMGrassShader;
	qhandle_t	SMFleshShader;
	qhandle_t	SMSandShader;
	qhandle_t	SMSnowShader;
	qhandle_t	SMIceShader;
	qhandle_t	checkpointArrow;
	qhandle_t	trunkSectorShader[TRUNK_ITEM_COUNT];
	qhandle_t	trunkEdgeShader[TRUNK_ITEM_COUNT];
	qhandle_t	trunkOutlineShader;


	// weapon effect models

	qhandle_t	fireModel;
	qhandle_t	bulletFlashModel;
	qhandle_t	ringFlashModel;
	qhandle_t	dishFlashModel;
	qhandle_t	lightningExplosionModel;

	// weapon effect shaders
	qhandle_t	railExplosionShader;
	qhandle_t	plasmaExplosionShader;
	qhandle_t	bulletExplosionShader;
	qhandle_t	rocketExplosionShader;
	qhandle_t	grenadeExplosionShader;
	qhandle_t	bfgExplosionShader;
	qhandle_t	bloodExplosionShader;

	// special effects models
	qhandle_t	teleportEffectModel;
	qhandle_t	teleportEffectShader;
    qhandle_t	dustPuffShader;
    qhandle_t   snowPuffShader;
    qhandle_t   waterSprayFanShader;
    qhandle_t   waterSprayPuffShader;
    qhandle_t   snowSprayFanShader;
    qhandle_t   snowSprayPuffShader;
    qhandle_t   sandPuffShader;


	// scoreboard headers
	qhandle_t	scoreboardName;
	qhandle_t	scoreboardPing;
	qhandle_t	scoreboardScore;
	qhandle_t	scoreboardTime;

	// medals shown during gameplay
	qhandle_t	medalImpressive;
    qhandle_t   medalImpressiveTelefrag;
	qhandle_t	medalExcellent;
	qhandle_t	medalGauntlet;
	qhandle_t	medalDefend;
	qhandle_t	medalAssist;
	qhandle_t	medalCapture;
        qhandle_t       achievementMedalLocked[BG_ACHIEVEMENT_ICON_COUNT];
        qhandle_t       achievementMedalUnlocked[BG_ACHIEVEMENT_ICON_COUNT];
        qhandle_t       achievementMedalTiers[BG_ACHIEVEMENT_ICON_COUNT][BG_ACHIEVEMENT_MAX_TIERS];
	qhandle_t	headLightGlow;
	qhandle_t	brakeLightGlow;
	qhandle_t	reverseLightGlow;
	qhandle_t	rearviewMirrorShader;
	qhandle_t	MMapShader;

	// sounds
	sfxHandle_t	quadSound;
	sfxHandle_t	tracerSound;
	sfxHandle_t	selectSound;
	sfxHandle_t	useNothingSound;
	sfxHandle_t	wearOffSound;
	sfxHandle_t	turboSound;
	sfxHandle_t	skidSound;
	sfxHandle_t	snowRollSound;		// Q3Rally: tyres rolling and sliding in snow
	sfxHandle_t	wetRollSound;		// Q3Rally: tyres hissing on wet ground
	sfxHandle_t	weatherRainLoopSound;
	sfxHandle_t	weatherSnowLoopSound;
	sfxHandle_t	weatherWindLoopSound;
	sfxHandle_t	thunderNearSound;		// a thunderstorm (cg_atmospheric.c): a crack close by
	sfxHandle_t	thunderMidSound;		// a rumble a mile off
	sfxHandle_t	thunderFarSound;		// further away
	sfxHandle_t	shieldSound;
	sfxHandle_t	sfx_lghit1;
	sfxHandle_t	sfx_lghit2;
	sfxHandle_t	sfx_lghit3;
	sfxHandle_t	sfx_ric1;
	sfxHandle_t	sfx_ric2;
	sfxHandle_t	sfx_ric3;
	sfxHandle_t	sfx_rockexp;
	sfxHandle_t	sfx_plasmaexp;
    sfxHandle_t sfx_flameexp;
	sfxHandle_t	gibSound;
	sfxHandle_t	gibBounce1Sound;
	sfxHandle_t	gibBounce2Sound;
	sfxHandle_t	gibBounce3Sound;
	sfxHandle_t	teleInSound;
	sfxHandle_t	teleOutSound;
	sfxHandle_t	noAmmoSound;
	sfxHandle_t	respawnSound;
	sfxHandle_t talkSound;
	sfxHandle_t landSound;
	sfxHandle_t fallSound;
	sfxHandle_t jumpPadSound;

	sfxHandle_t oneMinuteSound;
	sfxHandle_t fiveMinuteSound;
	sfxHandle_t suddenDeathSound;

	sfxHandle_t threeFragSound;
	sfxHandle_t twoFragSound;
	sfxHandle_t oneFragSound;

	sfxHandle_t hitSound;
	sfxHandle_t hitSoundHighArmor;
	sfxHandle_t hitSoundLowArmor;
	sfxHandle_t hitTeamSound;
	sfxHandle_t impressiveSound;
    sfxHandle_t impressiveTelefragSound;
	sfxHandle_t excellentSound;
	sfxHandle_t deniedSound;
	sfxHandle_t humiliationSound;
	sfxHandle_t assistSound;
	sfxHandle_t defendSound;
	sfxHandle_t kothCaptureRewardSound;     /* KOTH hill-capture reward sound */
	sfxHandle_t kothDefendRewardSound;      /* KOTH hill-defend reward sound */
	sfxHandle_t firstImpressiveSound;
	sfxHandle_t firstExcellentSound;
	sfxHandle_t firstHumiliationSound;

	sfxHandle_t takenLeadSound;
	sfxHandle_t tiedLeadSound;
	sfxHandle_t lostLeadSound;

	sfxHandle_t voteNow;
	sfxHandle_t votePassed;
	sfxHandle_t voteFailed;

	sfxHandle_t watrInSound;
	sfxHandle_t watrOutSound;
	sfxHandle_t watrUnSound;

	sfxHandle_t flightSound;
	sfxHandle_t medkitSound;

	// teamplay sounds
	sfxHandle_t captureAwardSound;
        sfxHandle_t redScoredSound;
        sfxHandle_t blueScoredSound;
        sfxHandle_t greenScoredSound;
        sfxHandle_t yellowScoredSound;
        sfxHandle_t redLeadsSound;
        sfxHandle_t blueLeadsSound;
        sfxHandle_t greenLeadsSound;
        sfxHandle_t yellowLeadsSound;
        sfxHandle_t teamsTiedSound;

	sfxHandle_t	captureYourTeamSound;
	sfxHandle_t	captureOpponentSound;
	sfxHandle_t	returnYourTeamSound;
	sfxHandle_t	returnOpponentSound;
	sfxHandle_t	takenYourTeamSound;
	sfxHandle_t	takenOpponentSound;

sfxHandle_t redFlagReturnedSound;
sfxHandle_t blueFlagReturnedSound;
sfxHandle_t greenFlagReturnedSound;
sfxHandle_t yellowFlagReturnedSound;
#ifdef MISSIONPACK
sfxHandle_t neutralFlagReturnedSound;
#endif
	sfxHandle_t	enemyTookYourFlagSound;
	sfxHandle_t yourTeamTookEnemyFlagSound;
	sfxHandle_t	youHaveFlagSound;
#ifdef MISSIONPACK
	sfxHandle_t	enemyTookTheFlagSound;
	sfxHandle_t yourTeamTookTheFlagSound;
	sfxHandle_t yourBaseIsUnderAttackSound;
#endif
	sfxHandle_t holyShitSound;

	// tournament sounds
	sfxHandle_t	count3Sound;
	sfxHandle_t	count2Sound;
	sfxHandle_t	count1Sound;
	sfxHandle_t	countFightSound;
	sfxHandle_t	countPrepareSound;
	sfxHandle_t	dragCountdownSound;
	sfxHandle_t	dragGreenSound;

#ifdef MISSIONPACK
	// new stuff
	qhandle_t patrolShader;
	qhandle_t assaultShader;
	qhandle_t campShader;
	qhandle_t followShader;
	qhandle_t defendShader;
	qhandle_t teamLeaderShader;
	qhandle_t retrieveShader;
	qhandle_t escortShader;
	qhandle_t flagShaders[3];
	sfxHandle_t	countPrepareTeamSound;

	sfxHandle_t ammoregenSound;
	sfxHandle_t doublerSound;
	sfxHandle_t guardSound;
	sfxHandle_t scoutSound;

	qhandle_t cursor;
	qhandle_t selectCursor;
	qhandle_t sizeCursor;
#endif

	sfxHandle_t	regenSound;
	sfxHandle_t	protectSound;
	sfxHandle_t	n_healthSound;
	sfxHandle_t	hgrenb1aSound;
	sfxHandle_t	hgrenb2aSound;
	sfxHandle_t	wstbimplSound;
	sfxHandle_t	wstbimpmSound;
	sfxHandle_t	wstbimpdSound;
	sfxHandle_t	wstbactvSound;

// Q3Rally Code Start

	// car sounds
	sfxHandle_t	damage100[2];
	sfxHandle_t	damage75[2];
	sfxHandle_t	damage50[2];
	sfxHandle_t	damage25[2];
	sfxHandle_t	scrape[2];

	sfxHandle_t	death[2];
	sfxHandle_t	drown;
	sfxHandle_t	eliminationWarningSound;
	sfxHandle_t	eliminationEliminatedSound;
        sfxHandle_t     achievementUnlockSound;
// Q3Rally Code END

	qhandle_t	tyreModel;		// 3D wheels: the tyre all cars share (rally_wheels.h)
} cgMedia_t;


// The client game static (cgs) structure hold everything
// loaded or calculated from the gamestate.  It will NOT
// be cleared when a tournement restart is done, allowing
// all clients to begin playing instantly
typedef struct {
	gameState_t		gameState;			// gamestate from server
	glconfig_t		glconfig;			// rendering configuration
	float			screenXScale;		// derived from glconfig
	float			screenYScale;
	float			screenXBias;
    float			screenYBias;
	float			screenXScaleStretch;
	float			screenYScaleStretch;

	int				serverCommandSequence;	// reliable command stream counter
	int				processedSnapshotNum;// the number of snapshots cgame has requested

	qboolean		localServer;		// detected on startup by checking sv_running

	// parsed from serverinfo
	gametype_t		gametype;
	int				dmflags;
	int				teamflags;
	int				fraglimit;
// Q3Rally Code Start
	int				laplimit;
// Q3Rally Code END
	int				capturelimit;
	int				timelimit;
	int				maxclients;
	char			mapname[MAX_QPATH];
	char			redTeam[MAX_QPATH];
	char			blueTeam[MAX_QPATH];
	int				eliminationWeapons;
	qboolean		tutorial;		/* g_tutorial: the tutorial map, its stations' cards in the HUD */

	float			car_spring;
	float			car_shock_up;
	float			car_shock_down;
	float			car_swaybar;
	float			car_wheel;
	float			car_wheel_damp;
	float			car_frontweight_dist;
	float			car_IT_xScale;
	float			car_IT_yScale;
	float			car_IT_zScale;
	float			car_body_elasticity;
	float			car_air_cof;
	float			car_air_frac_to_df;
	float			car_friction_scale;

	int				voteTime;
	int				voteYes;
	int				voteNo;
	qboolean		voteModified;			// beep whenever changed
	char			voteString[MAX_STRING_TOKENS];

	int				teamVoteTime[2];
	int				teamVoteYes[2];
	int				teamVoteNo[2];
	qboolean		teamVoteModified[2];	// beep whenever changed
	char			teamVoteString[2][MAX_STRING_TOKENS];

	int				levelStartTime;

	int				scores1, scores2;		// from configstrings
// Q3Rally Code Start
	int				scores3, scores4;		// from configstrings
// Q3Rally Code END
	int				redflag, blueflag, greenflag, yellowflag;		// flag status from configstrings
	int				flagStatus;
    int             sigil[MAX_SIGILS];
    /* Autoball - parsed from CS_AUTOBALLSTATUS */
    int             autoballState;      /* autoballState_t */
    int             autoballKickoffEnd; /* server time the cars are released */
    int             autoballBallNum;    /* match ball entity, -1 = none */
    int             autoballGoalTeam;
    int             autoballScorer;     /* client number, -1 = own goal / unknown */
    int             autoballGoalSpeed;  /* km/h */
    int             autoballGoalTime;   /* cg.time the goal state arrived */
    qboolean        autoballHaveGoals;  /* goal centres below are valid */
    vec3_t          autoballGoal[2];    /* [0] red goal, [1] blue goal (centres) */
    int             autoballIntroEnd;   /* server time the kick-off camera flight ends, 0 = none */
    /* Q3Rally KOTH - parsed from CS_KOTHSTATUS */
    int             kothOwner;      /* TEAM_FREE / TEAM_RED / TEAM_BLUE */
    int             kothContested;  /* qtrue when both teams in hill */
    int             kothCapturePct; /* 0-100 capture progress */
	vec3_t			kothHillOrigin;
	qboolean		kothHillOriginValid;
	float			kothHillRadius;		/* XY radius of the hill brush, from CS_KOTHSTATUS */
	int				kothCapturingTeam;	/* team taking the hill while kothCapturePct runs (TEAM_FREE = none) */
	float			kothHillHalf[2];	/* half extents of the hill zone (0 = unknown, use the radius) */
	int				kothPresence[2];	/* red and blue players on the hill, -1: unknown (older servers) */
	qboolean  newHud;

	//
	// locally derived information from gamestate
	//
	qhandle_t		gameModels[MAX_MODELS];
	sfxHandle_t		gameSounds[MAX_SOUNDS];

	int				numInlineModels;
	qhandle_t		inlineDrawModel[MAX_MODELS];
	vec3_t			inlineModelMidpoints[MAX_MODELS];

	clientInfo_t	clientinfo[MAX_CLIENTS];

	// teamchat width is *3 because of embedded color codes
	char			teamChatMsgs[TEAMCHAT_HEIGHT][TEAMCHAT_WIDTH*3+1];
	int				teamChatMsgTimes[TEAMCHAT_HEIGHT];
	int				teamChatPos;
	int				teamLastChatPos;

	int cursorX;
	int cursorY;
	qboolean eventHandling;
	qboolean mouseCaptured;
	qboolean sizingHud;
	void *capturedItem;
	qhandle_t activeCursor;

	// orders
	int currentOrder;
	qboolean orderPending;
	int orderTime;
	int currentVoiceClient;
	int acceptOrderTime;
	int acceptTask;
	int acceptLeader;
	char acceptVoice[MAX_NAME_LENGTH];

	// media
	cgMedia_t		media;

// Q3Rally Code Start
	int				numRacers;
        float                   trackLength;
        qboolean                sprintTrack;    // A2B course (second token of CS_TRACKLENGTH)
// Q3Rally Code END

	// Q3Rally: the renderer draws real-time sun shadows on this map
	// (r_sunShadowsActive), the blob under the cars is then only a soft
	// contact shadow
	qboolean		sunShadows;

	// Q3Rally: worldspawn "wetness", how wet the ground is without rain
	float			mapWetness;
	/* Drag Race match (dragMatch server command) */
	struct {
		int		bestOf;
		int		heat;		/* current heat, or the last one once over */
		qboolean	over;
		int		winner;
		int		count;
		int		client[2];
		int		wins[2];
	} dragMatch;
	/* Drag Race tournament bracket (dragTourney server command) */
	struct {
		int		size;		/* 0: no tournament */
		int		bestOf;
		int		played;
		int		current[2];	/* entrants of the match up next, -1 when over */
		char	name[16][16];
		qboolean	human[16];
		int		winner[16];	/* play order; size-2 third place, size-1 final */
		int		wins[16][2];
	} dragTourney;
	char			dragTourneyCar[16][MAX_QPATH];	/* each entrant's car ("viper/graphite"), "" for a human (dragTourneyCars) */
	cgDragLog_t		dragLog;	/* the heats of the match, for the end screen */
} cgs_t;

//==============================================================================

extern	cgs_t			cgs;
extern	cg_t			cg;
extern	centity_t		cg_entities[MAX_GENTITIES];
extern	weaponInfo_t	cg_weapons[MAX_WEAPONS];
extern	itemInfo_t		cg_items[MAX_ITEMS];
extern	markPoly_t		cg_markPolys[MAX_MARK_POLYS];

extern	vmCvar_t		cg_centertime;
extern	vmCvar_t		cg_runpitch;
extern	vmCvar_t		cg_runroll;
extern	vmCvar_t		cg_bobup;
extern	vmCvar_t		cg_bobpitch;
extern	vmCvar_t		cg_bobroll;
extern	vmCvar_t		cg_swingSpeed;
extern	vmCvar_t		cg_shadows;
extern	vmCvar_t		cg_gibs;
extern	vmCvar_t		cg_drawTimer;
extern	vmCvar_t		cg_drawFPS;
extern  vmCvar_t        cg_sigilSwitch;
extern	vmCvar_t		cg_drawSnapshot;
extern	vmCvar_t		cg_draw3dIcons;
extern	vmCvar_t		cg_drawIcons;
extern	vmCvar_t		cg_drawAmmoWarning;
extern	vmCvar_t		cg_drawCrosshair;
extern	vmCvar_t		cg_drawCrosshairNames;
extern	vmCvar_t		cg_drawRewards;
extern	vmCvar_t		cg_drawTeamOverlay;
extern	vmCvar_t		cg_drawScores;
extern	vmCvar_t		cg_drawPickups;
extern	vmCvar_t		cg_drawWeaponBar;
extern	vmCvar_t		cg_drawStatusHead;
extern	vmCvar_t		cg_statusScale;
extern	vmCvar_t		cg_fovAspectAdjust;
extern	vmCvar_t		cg_fovGunAdjust;
extern	vmCvar_t		cg_stretch;
extern	vmCvar_t		cg_teamOverlayUserinfo;
extern	vmCvar_t		cg_crosshairX;
extern	vmCvar_t		cg_crosshairY;
extern	vmCvar_t		cg_crosshairSize;
extern	vmCvar_t		cg_crosshairHealth;
extern	vmCvar_t		cg_drawStatus;
extern	vmCvar_t		cg_draw2D;
extern	vmCvar_t		cg_animSpeed;
extern	vmCvar_t		cg_debugAnim;
extern	vmCvar_t		cg_debugPosition;
extern	vmCvar_t		cg_debugEvents;
extern	vmCvar_t		cg_railTrailTime;
extern	vmCvar_t		cg_errorDecay;
extern	vmCvar_t		cg_nopredict;
extern	vmCvar_t		cg_noPlayerAnims;
extern	vmCvar_t		cg_showmiss;
extern	vmCvar_t		cg_footsteps;
extern	vmCvar_t		cg_addMarks;
extern	vmCvar_t		cg_brassTime;
extern	vmCvar_t		cg_gun_frame;
extern	vmCvar_t		cg_gun_x;
extern	vmCvar_t		cg_gun_y;
extern	vmCvar_t		cg_gun_z;
extern	vmCvar_t		cg_drawGun;
extern	vmCvar_t		cg_viewsize;
extern	vmCvar_t		cg_tracerChance;
extern	vmCvar_t		cg_tracerWidth;
extern	vmCvar_t		cg_tracerLength;
extern	vmCvar_t		cg_autoswitch;
extern	vmCvar_t		cg_ignore;
extern	vmCvar_t		cg_simpleItems;
extern	vmCvar_t		cg_fov;
extern	vmCvar_t		cg_zoomFov;
extern	vmCvar_t		cg_thirdPersonRange;
// Q3Rally Code Start
extern	vmCvar_t		cg_thirdPersonHeight;
// Q3Rally Code END
extern	vmCvar_t		cg_thirdPersonAngle;
extern	vmCvar_t		cg_thirdPerson;
extern	vmCvar_t		cg_lagometer;
extern	vmCvar_t		cg_drawAttacker;
extern	vmCvar_t		cg_synchronousClients;
extern	vmCvar_t		cg_teamChatTime;
extern	vmCvar_t		cg_teamChatHeight;
extern	vmCvar_t		cg_stats;
extern	vmCvar_t 		cg_forceModel;
extern	vmCvar_t 		cg_buildScript;
extern	vmCvar_t		cg_paused;
extern	vmCvar_t		cg_blood;
extern	vmCvar_t		cg_predictItems;
extern	vmCvar_t		cg_deferPlayers;
extern	vmCvar_t		cg_drawFriend;
extern	vmCvar_t		cg_teamChatsOnly;
#ifdef MISSIONPACK
extern	vmCvar_t		cg_noVoiceChats;
extern	vmCvar_t		cg_noVoiceText;
#endif
extern  vmCvar_t		cg_scorePlum;
extern	vmCvar_t		cg_smoothClients;
extern	vmCvar_t		pmove_fixed;
extern	vmCvar_t		pmove_msec;
//extern	vmCvar_t		cg_pmove_fixed;
extern	vmCvar_t		cg_cameraOrbit;
extern	vmCvar_t		cg_cameraOrbitDelay;
extern	vmCvar_t		cg_timescaleFadeEnd;
extern	vmCvar_t		cg_timescaleFadeSpeed;
extern	vmCvar_t		cg_timescale;
extern	vmCvar_t		cg_cameraMode;
#ifdef MISSIONPACK
extern  vmCvar_t		cg_smallFont;
extern  vmCvar_t		cg_bigFont;
extern	vmCvar_t		cg_noTaunt;
#endif
extern	vmCvar_t		cg_noProjectileTrail;
extern	vmCvar_t		cg_oldRail;
extern	vmCvar_t		cg_oldPlasma;
extern	vmCvar_t		cg_trueLightning;
extern  vmCvar_t        cg_sigilLocator;
extern	vmCvar_t		cg_enableDust;
extern  vmCvar_t        cg_enableSnow;
extern  vmCvar_t        cg_enableSand;
#ifdef MISSIONPACK
extern	vmCvar_t		cg_redTeamName;
extern	vmCvar_t		cg_blueTeamName;
extern	vmCvar_t		cg_currentSelectedPlayer;
extern	vmCvar_t		cg_currentSelectedPlayerName;
extern	vmCvar_t		cg_singlePlayer;
extern	vmCvar_t		cg_enableBreath;
extern	vmCvar_t		cg_singlePlayerActive;
extern  vmCvar_t		cg_recordSPDemo;
extern  vmCvar_t		cg_recordSPDemoName;
extern	vmCvar_t		cg_obeliskRespawnDelay;
#endif
// Q3Rally Code Start
extern	vmCvar_t		cg_metricUnits;
extern	vmCvar_t		cg_autoballPredict;
extern	vmCvar_t		cg_autoballCam;
extern	vmCvar_t		cg_autoballIndicator;
extern	vmCvar_t		cg_autoballShake;
extern	vmCvar_t		cg_autoballTrail;
extern	vmCvar_t		cg_autoballTVCam;
extern	vmCvar_t		cg_autoballIntro;

//
// cg_autoball.c
//
centity_t *CG_Autoball_FindBall( void );
void CG_ParseAutoballStatus( void );

//
// cg_hotpotato.c
//
int CG_HotPotato_Carrier( void );
int CG_HotPotato_FuseMsec( void );
void CG_ParseHotPotatoStatus( void );
void CG_HotPotato_Frame( void );
void CG_HotPotato_AddSceneEffects( void );

// cg_replay.c
void CG_Replay_Parse( void );
qboolean CG_Replay_Active( void );
qboolean CG_Replay_CalcView( void );
void CG_Replay_DrawFade( void );
centity_t *CG_CarStateEntity( centity_t *cent );
void CG_Replay_NoteResult( const char *title, const char *pos, const char *of );
qboolean CG_Replay_KeyEvent( int key );
qboolean CG_Autoball_ReplayView( centity_t *ball, qboolean restart );

// cg_view.c
qboolean CG_TVCam_Track( int id, const vec3_t origin, const vec3_t velocity, const vec3_t angles, qboolean cut );
void CG_HotPotato_Draw2D( void );
int CG_HotPotato_ShieldMsec( int clientNum );		/* the bomb shield's time left, 0 none */
void CG_HotPotato_ShieldShell( refEntity_t *ent, const entityState_t *state );
void CG_Autoball_FreezeCommand( usercmd_t *cmd );
void CG_Autoball_ToggleCam_f( void );
void CG_Autoball_ApplyBallCam( void );
void CG_Autoball_Draw2D( void );
void CG_Autoball_BallShadow( centity_t *cent );
void CG_Autoball_BallColor( const entityState_t *s, byte *rgba );
void CG_Autoball_GoalExplosion( vec3_t origin, int team );
void CG_Autoball_ApplyShake( void );
void CG_Autoball_BallTrail( centity_t *cent );
void CG_Autoball_AddSceneEffects( void );
int CG_Autoball_FullTimeWinner( void );	/* 0, or the winners (TEAM_FREE a draw) until the end screen */
void CG_Autoball_ClearScoreboards( void );
void CG_Autoball_AddScoreboard( const vec3_t origin, float yaw, int sides, float dist,
	float width, float height, float range );
void CG_Autoball_OverrideView( void );
qboolean CG_Autoball_IntroActive( void );
extern	vmCvar_t		cg_minSkidLength;
extern	vmCvar_t		cg_controlMode;
extern	vmCvar_t		cg_manualShift;
extern	vmCvar_t		cg_transmissionMode;
extern	vmCvar_t		cg_drawRearView;
extern	vmCvar_t		cg_drawMMap; //TBB - minimap
extern	vmCvar_t		cg_mmap_fov;
extern	vmCvar_t		cg_mmap_size;
extern	vmCvar_t		cg_mmap_renderLevel;
extern	vmCvar_t		cg_mmap_rotate;
extern	vmCvar_t		cg_checkpointArrowMode;
extern	vmCvar_t		cg_checkpointSound;
extern      vmCvar_t                cg_distanceFormat;


extern	vmCvar_t		cg_atmosphericLevel;
extern	vmCvar_t		cg_lightning;
extern	vmCvar_t		cg_mapEffects;
extern	vmCvar_t		cg_tireSmoke;
extern	vmCvar_t		cg_weatherAudio;
extern	vmCvar_t		cg_weatherPreview;
extern	vmCvar_t		cg_carDirtDebug;
extern	vmCvar_t		cg_carDamageDebug;
extern	vmCvar_t		cg_startLightPreview;
extern	vmCvar_t		cg_developer;

extern	vmCvar_t		cg_fpsLimit;
extern	vmCvar_t		cg_autodrop;
extern	vmCvar_t		cg_drawPositionSprites;
extern	vmCvar_t		cg_tightCamTracking;
extern	vmCvar_t		cg_rearViewRenderLevel;
extern	vmCvar_t		cg_mainViewRenderLevel;

extern	vmCvar_t		cg_debugpredict;
extern	vmCvar_t		cg_kothRespawnWave;

extern	vmCvar_t		cg_engineSounds;
extern	vmCvar_t		cg_ghostPlayback;
extern	vmCvar_t		cg_ghostDebug;
extern	vmCvar_t		cg_ghostAlpha;
extern	vmCvar_t		cg_racingLine;
extern	vmCvar_t		cg_racingLineDistance;
extern	vmCvar_t		cg_ghostSplitAudio;
extern  vmCvar_t                cg_useFuel;

extern	vmCvar_t		cg_drawBotPaths;
extern	vmCvar_t		cg_jukeboxShuffle;
extern	vmCvar_t		cg_jukeboxRepeatMode;
extern	vmCvar_t		cg_derbyHitFxEnable;
extern	vmCvar_t		cg_derbyHitShakeScale;
extern	vmCvar_t		cg_derbyHitSoundEnable;
extern	vmCvar_t		cg_derbyHitOverlayScale;
extern	vmCvar_t		cg_derbyHitOverlayTime;
extern	vmCvar_t		cg_derbyVehicleHudX;
extern	vmCvar_t		cg_derbyVehicleHudY;
extern	vmCvar_t		cg_derbyVehicleHudScale;
extern	vmCvar_t		cg_derbyVehicleHudRoof;
// Q3Rally Code END

//
// cg_main.c
//
const char *CG_ConfigString( int index );
const char *CG_Argv( int arg );

void QDECL CG_Printf( const char *msg, ... ) __attribute__ ((format (printf, 1, 2)));
void QDECL CG_Error( const char *msg, ... ) __attribute__ ((noreturn, format (printf, 1, 2)));
// Q3Rally Code Start
void QDECL CG_DebugLogPrintf( const char *fmt, ... ) __attribute__ ((format (printf, 1, 2)));
// Q3Rally Code END

void CG_StartMusic( void );

void CG_UpdateCvars( void );

int CG_CrosshairPlayer( void );
int CG_LastAttacker( void );
void CG_LoadMenus(const char *menuFile);
void CG_KeyEvent(int key, qboolean down);
#ifndef MISSIONPACK
qboolean CG_TrunkKeyEvent( int key );
#endif
void CG_MouseEvent(int x, int y);
void CG_EventHandling(int type);
void CG_RankRunFrame( void );
void CG_SetScoreSelection(void *menu);
score_t *CG_GetSelectedScore( void );
void CG_BuildSpectatorString( void );


//
// cg_view.c
//
void CG_TestModel_f (void);
void CG_TestGun_f (void);
void CG_TestModelNextFrame_f (void);
void CG_TestModelPrevFrame_f (void);
void CG_TestModelNextSkin_f (void);
void CG_TestModelPrevSkin_f (void);
void CG_ZoomDown_f( void );
void CG_ZoomUp_f( void );
void CG_AddBufferedSound( sfxHandle_t sfx);

void CG_DrawActiveFrame( int serverTime, stereoFrame_t stereoView, qboolean demoPlayback );


//
// cg_drawtools.c
//
// ugly workaround for having it in cg_local.h and ui_shared.h
#ifndef HAVE_SCREEN_PLACEMENT
#define HAVE_SCREEN_PLACEMENT
typedef enum {
	PLACE_STRETCH,
	PLACE_CENTER,

	// horizontal only
	PLACE_LEFT,
	PLACE_RIGHT,

	// vertical only
	PLACE_TOP,
	PLACE_BOTTOM
} screenPlacement_e;
#endif

void CG_SetScreenPlacement(screenPlacement_e hpos, screenPlacement_e vpos);
void CG_PopScreenPlacement(void);
screenPlacement_e CG_GetScreenHorizontalPlacement(void);
screenPlacement_e CG_GetScreenVerticalPlacement(void);
void CG_AdjustFrom640( float *x, float *y, float *w, float *h );
void CG_FillRect( float x, float y, float width, float height, const float *color );
void CG_DrawPic( float x, float y, float width, float height, qhandle_t hShader );
void CG_DrawString( float x, float y, const char *string, float charWidth, float charHeight, const float *modulate );
void CG_DrawStringExt( int x, int y, const char *string, const float *setColor, qboolean forceColor, qboolean shadow, int charWidth, int charHeight, int maxChars );
void CG_DrawBigString( int x, int y, const char *s, float alpha );
void CG_DrawBigStringColor( int x, int y, const char *s, vec4_t color );
void CG_DrawSmallString( int x, int y, const char *s, float alpha );

int CG_DrawStrlen( const char *str );

float	*CG_FadeColor( int startMsec, int totalMsec );
float *CG_TeamColor( int team );
void CG_TileClear( void );
void CG_ColorForHealth( vec4_t hcolor );
void CG_GetColorForHealth( int health, int armor, vec4_t hcolor );

void UI_DrawProportionalStringScaled( int x, int y, const char* str, int style, vec4_t color, float sizeScale );
void UI_DrawProportionalString( int x, int y, const char* str, int style, vec4_t color );
void CG_DrawRect( float x, float y, float width, float height, float size, const float *color );
void CG_DrawSides(float x, float y, float w, float h, float size);
void CG_DrawTopBottom(float x, float y, float w, float h, float size);


//
// cg_draw.c, cg_newDraw.c
//
extern	int sortedTeamPlayers[TEAM_MAXOVERLAY];
extern	int	numSortedTeamPlayers;
extern	int drawTeamOverlayModificationCount;
extern  char systemChat[256];
extern  char teamChat1[256];
extern  char teamChat2[256];

void CG_AddLagometerFrameInfo( void );
void CG_AddLagometerSnapshotInfo( snapshot_t *snap );
void CG_CenterPrint( const char *str, int y, int charWidth );
void CG_DrawActive( stereoFrame_t stereoView );
void CG_DrawFlagModel( float x, float y, float w, float h, int team, qboolean force2D );
void CG_DrawTeamBackground( int x, int y, int w, int h, float alpha, int team );
void CG_OwnerDraw(float x, float y, float w, float h, float text_x, float text_y, int ownerDraw, int ownerDrawFlags, int align, float special, float scale, vec4_t color, qhandle_t shader, int textStyle);
void CG_Text_Paint(float x, float y, float scale, vec4_t color, const char *text, float adjust, int limit, int style);
int CG_Text_Width(const char *text, float scale, int limit);
int CG_Text_Height(const char *text, float scale, int limit);
void CG_SelectPrevPlayer( void );
void CG_SelectNextPlayer( void );
float CG_GetValue(int ownerDraw);
qboolean CG_OwnerDrawVisible(int flags);
void CG_RunMenuScript(char **args);
void CG_ShowResponseHead( void );
void CG_SetPrintString(int type, const char *p);
void CG_InitTeamChat( void );
void CG_GetTeamColor(vec4_t *color);
const char *CG_GetGameStatusText( void );
const char *CG_GetKillerText( void );
void CG_Draw3DModel(float x, float y, float w, float h, qhandle_t model, qhandle_t skin, vec3_t origin, vec3_t angles);
void CG_Text_PaintChar(float x, float y, float width, float height, float scale, float s, float t, float s2, float t2, qhandle_t hShader);
void CG_CheckOrderPending( void );
const char *CG_GameTypeString( void );
qboolean CG_YourTeamHasFlag( void );
qboolean CG_OtherTeamHasFlag( void );
qhandle_t CG_StatusHandle(int task);



//
// cg_player.c
//
void CG_Player( centity_t *cent );
/* the handles the showroom draws a car with (CG_ShowroomCarOf) */
typedef struct {
	qhandle_t	body, bodySkin, wheel, wheelSkin, plate, plateShader;
	rallyWheel_t	wheel3d;		/* the 3D tyre and rim; base 0: the old flat wheel */
	vec3_t		wheelMins, wheelMaxs;	/* the car's wheel.md3: the 3D wheel's size */
} cgShowroomCar_t;
qboolean CG_ShowroomCarOf( int clientNum, cgShowroomCar_t *car );
qboolean CG_ShowroomCarLoad( const char *name, const char *model, int slot, cgShowroomCar_t *car );
void CG_DrawShowroomModel( float x, float y, float w, float h, const cgShowroomCar_t *car, float yaw );
void CG_DrawShowroomCar( float x, float y, float w, float h, int clientNum, float yaw );
void CG_ResetPlayerEntity( centity_t *cent );
void CG_AddRefEntityWithPowerups( refEntity_t *ent, entityState_t *state, int team );
void CG_NewClientInfo( int clientNum );
sfxHandle_t	CG_CustomSound( int clientNum, const char *soundName );

//
// cg_predict.c
//
// Q3Rally Code Start
void QDECL Com_LogPrintf( const char *fmt, ... ) __attribute__ ((format (printf, 1, 2)));
void CG_UpdateCarFromPS ( playerState_t *ps );
// Q3Rally Code END
void CG_BuildSolidList( void );
int	CG_PointContents( const vec3_t point, int passEntityNum );
void CG_Trace( trace_t *result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, 
					 int skipNumber, int mask );
void CG_PredictPlayerState( void );
void CG_LoadDeferredPlayers( void );

//
// cg_jukebox.c
//
void CG_JukeboxInit( void );
void CG_JukeboxFrame( void );
void CG_JukeboxToggle_f( void );
void CG_JukeboxNext_f( void );
void CG_JukeboxPrev_f( void );
void CG_JukeboxRescan_f( void );
void CG_JukeboxShuffleToggle_f( void );
void CG_JukeboxRepeatCycle_f( void );


//
// cg_events.c
//
void CG_CheckEvents( centity_t *cent );
const char	*CG_PlaceString( int rank );
const char *CG_GetTeamName(team_t team);
void CG_EntityEvent( centity_t *cent, vec3_t position );
void CG_PainEvent( centity_t *cent, int health );


//
// cg_ents.c
//
// Q3Rally Code Start
void CG_AddCEntity( centity_t *cent );
// Q3Rally Code END

void CG_SetEntitySoundPosition( centity_t *cent );
void CG_AddPacketEntities( void );
void CG_EngineSoundFrame( void );
void CG_Beam( centity_t *cent );
void CG_AdjustPositionForMover(const vec3_t in, int moverNum, int fromTime, int toTime, vec3_t out, vec3_t angles_in, vec3_t angles_out);

// Q3Rally Code Start
qboolean CG_TagExists( qhandle_t parentModel, char *tagName );
void CG_GetTagPosition( const refEntity_t *parent, qhandle_t parentModel, char *tagName, vec3_t origin );
// Q3Rally Code END
void CG_PositionEntityOnTag( refEntity_t *entity, const refEntity_t *parent, 
							qhandle_t parentModel, char *tagName );
void CG_PositionRotatedEntityOnTag( refEntity_t *entity, const refEntity_t *parent, 
							qhandle_t parentModel, char *tagName );



//
// cg_weapons.c
//
void CG_NextWeapon_f( void );
void CG_PrevWeapon_f( void );
void CG_Weapon_f( void );

void CG_RegisterWeapon( int weaponNum );
void CG_RegisterItemVisuals( int itemNum );

void CG_FireWeapon( centity_t *cent );
void CG_FireAltWeapon( centity_t *cent );
void CG_MissileHitWall( int weapon, int clientNum, vec3_t origin, vec3_t dir, impactSound_t soundType );
void CG_MissileHitPlayer( int weapon, vec3_t origin, vec3_t dir, int entityNum );
void CG_ShotgunFire( entityState_t *es );
void CG_Bullet( vec3_t origin, int sourceEntityNum, vec3_t normal, qboolean flesh, int fleshEntityNum );

void CG_RailTrail( clientInfo_t *ci, vec3_t start, vec3_t end );
void CG_GrappleTrail( centity_t *ent, const weaponInfo_t *wi );
void CG_AddViewWeapon (playerState_t *ps);
void CG_AddPlayerWeapon( refEntity_t *parent, playerState_t *ps, centity_t *cent, int team );
void CG_DrawWeaponSelect( void );

void CG_OutOfAmmoChange( void );	// should this be in pmove?

//
// cg_marks.c
//
void	CG_InitMarkPolys( void );
void	CG_AddMarks( void );
void	CG_ImpactMark( qhandle_t markShader, 
				    const vec3_t origin, const vec3_t dir, 
					float orientation, 
				    float r, float g, float b, float a, 
					qboolean alphaFade, 
					float radius, qboolean temporary );
// Q3Rally Code Start
void CG_ImpactMark2( qhandle_t markShader,
				   const vec3_t origin, const vec3_t up, 
				   const vec3_t forward,
				   float red, float green, float blue, float alpha,
				   qboolean alphaFade,
				   float radius, qboolean temporary );

void	CG_SkidMark( qhandle_t markShader,
					const vec3_t origin, const vec3_t up, 
					const vec3_t forward,
					float red, float green, float blue, float alpha,
					qboolean alphaFade,
					float width, float length, qboolean temporary );
void	CG_SkidRibbon( centity_t *cent, int tire, qhandle_t shader, const vec3_t point, const vec3_t normal );
void	CG_SkidRibbonStop( centity_t *cent, int tire );
// Q3Rally Code END

//
// cg_localents.c
//
void	CG_InitLocalEntities( void );
localEntity_t	*CG_AllocLocalEntity( void );
void	CG_AddLocalEntities( void );

//
// cg_effects.c
//
localEntity_t *CG_SmokePuff( const vec3_t p, 
				   const vec3_t vel, 
				   float radius,
				   float r, float g, float b, float a,
				   float duration,
				   int startTime,
				   int fadeInTime,
				   int leFlags,
				   qhandle_t hShader );
void CG_BubbleTrail( vec3_t start, vec3_t end, float spacing );
void CG_SpawnEffect( vec3_t org );
#ifdef MISSIONPACK
void CG_KamikazeEffect( vec3_t org );
void CG_ObeliskExplode( vec3_t org, int entityNum );
void CG_ObeliskPain( vec3_t org );
void CG_InvulnerabilityImpact( vec3_t org, vec3_t angles );
void CG_InvulnerabilityJuiced( vec3_t org );
#endif
void CG_LightningBoltBeam( vec3_t start, vec3_t end );
void CG_LightningArc( vec3_t start, vec3_t end );
void CG_ScorePlum( int client, vec3_t org, int score );
void CG_ShowDebris( vec3_t srcOrigin, int count, int evType );
void CG_StartEarthquake(int intensity, int duration);
void CG_Earthquake(void);
void CG_Particles( vec3_t origin, int count, int speed, int lifetime, int radius, int type, byte r, byte g, byte b );
void CG_ParticlesFromEntityState( vec3_t origin, int type, entityState_t *es);


// Q3Rally Code Start
// void CG_GibPlayer( vec3_t playerOrigin );
void CG_CarWreck( centity_t *cent );
void CG_GibPlayer( vec3_t playerOrigin, vec3_t playerVelocity, int client );
// Q3Rally Code END
localEntity_t *CG_LaunchGib( vec3_t origin, vec3_t velocity, qhandle_t hModel, qhandle_t hSkin, float radius, qboolean carPart );
void CG_LaunchDebris( vec3_t origin, vec3_t velocity, qhandle_t hModel );
void CG_BigExplode( vec3_t playerOrigin );
void CG_BreakGlass( vec3_t playerOrigin );
void CG_BREAKWOOD( vec3_t playerOrigin );
void CG_BREAKMETAL( vec3_t playerOrigin );


void CG_Bleed( vec3_t origin, int entityNum );

localEntity_t *CG_MakeExplosion( vec3_t origin, vec3_t dir,
								qhandle_t hModel, qhandle_t shader, int msec,
								qboolean isSprite );

//
// cg_snapshot.c
//
void CG_ProcessSnapshots( void );

//
// cg_info.c
//
void CG_LoadingString( const char *s );
void CG_LoadingItem( int itemNum );
void CG_LoadingClient( int clientNum );
void CG_DrawInformation( void );

//
// cg_consolecmds.c
//
qboolean CG_ConsoleCommand( void );
void CG_InitConsoleCommands( void );

//
// cg_servercmds.c
//
void CG_ExecuteNewServerCommands( int latestSequence );
void CG_ParseServerinfo( void );
void CG_SetConfigValues( void );
void CG_ShaderStateChanged(void);
#ifdef MISSIONPACK
void CG_LoadVoiceChats( void );
void CG_VoiceChatLocal( int mode, qboolean voiceOnly, int clientNum, int color, const char *cmd );
void CG_PlayBufferedVoiceChats( void );
#endif

//
// cg_playerstate.c
//
void CG_Respawn( void );
void CG_TransitionPlayerState( playerState_t *ps, playerState_t *ops );
void CG_ApplyDerbyDamageEvent( const playerState_t *ps, const playerState_t *ops );
void CG_CheckChangedPredictableEvents( playerState_t *ps );
void CG_LeadCalls( void );


// Q3Rally Code Start
//
// cg_rally_fx.c
//
void CG_InitRallyFX( void );
void CG_AddRallyFX( void );

// Q3Rally: kinds of tyre smoke and dust for CG_FX_TireSmoke
typedef enum {
	FX_SMOKE_TIRE,		// burnout on asphalt
	FX_SMOKE_DUST,		// dusty track
	FX_SMOKE_DIRT,
	FX_SMOKE_GRAVEL,
	FX_SMOKE_SAND,
	FX_SMOKE_GRASS,
	FX_SMOKE_SCREEN,	// rear weapon smoke screen: thick, big, long
	FX_SMOKE_BLAST,		// dark smoke of an explosion (mine)
	FX_SPRAY_WET,		// water spray of tyres on a wet road
	FX_SPRAY_SNOW,		// powder snow thrown up by tyres
	FX_SMOKE_NUM_KINDS
} fxSmokeKindNum_t;

void CG_FX_TireSmoke( const vec3_t origin, const vec3_t up, const vec3_t carVel, int kind, float strength );
void CG_FX_Spray( const vec3_t origin, const vec3_t up, const vec3_t throwVel, int kind, float strength );

//
// cg_atmospheric.c
//
void CG_AddAtmosphericEffects( void );
void CG_AddAtmosphericEffectsToView( const refdef_t *view );
void CG_Atmospheric_Init( void );
void CG_Atmospheric_Shutdown( void );
void CG_WeatherInit( void );
void CG_WeatherInfo_f( void );
void CG_WeatherConfigStringModified( void );
void CG_WeatherNextModified( void );
float CG_LightningFlash( void );

/* the HUD's weather panel (CG_WeatherHud) */
typedef enum {
	WEATHERHUD_NONE,
	WEATHERHUD_RAIN,		/* falling on the car */
	WEATHERHUD_SNOW,
	WEATHERHUD_WET,			/* the ground still wet */
	WEATHERHUD_SNOW_COVER,	/* or snowed in */
	WEATHERHUD_FORECAST		/* the next shower, a minute or less away */
} weatherHudKind_t;

typedef struct {
	weatherHudKind_t	kind;
	float	loss;			/* the grip the weather takes, 0 to 1 */
	int		nextType;		/* WEATHER_RAIN or WEATHER_SNOW, for the forecast */
	int		nextMs;			/* until it starts */
} cgWeatherHud_t;

qboolean CG_WeatherHud( cgWeatherHud_t *h );
void CG_WeatherUpdate( void );
void CG_WeatherRefdef( refdef_t *refdef );
qboolean CG_AtmosphericPointInWeather( const vec3_t point, int type );
float CG_AtmosphericPointWet( const vec3_t point );
void CG_UpdateWetness( void );
float CG_AtmosphericPointSnow( const vec3_t point );
void CG_AtmosphericAddLoopingSounds( void );
void CG_WeatherWindAt( const vec3_t point, vec3_t out );
void CG_WeatherFallAt( const vec3_t point, float *rain, float *snowfall );

//
// cg_cardirt.c
//
void CG_CarDirtContact( centity_t *cent, int surfaceFlags, qboolean snowSurface, qboolean wetSurface, qboolean inWater );
void CG_CarDirtUpdate( centity_t *cent, const centity_t *drawn );
void CG_CarDirtApply( const centity_t *cent, refEntity_t *ent, qboolean wheel );
float CG_CarDamage( const centity_t *drawn );
void CG_CarDamageApply( const centity_t *drawn, refEntity_t *ent, float damage );
void CG_CarDirt_f( void );

//
// cg_rally_scripted_objects.c
//
void CG_Scripted_Object( centity_t *cent );

//
// cg_rally_drawtools.c
//
void CG_DrawGiantDigitalString( int x, int y, const char *s, float alpha );
void CG_DrawGiantDigitalStringColor( int x, int y, const char *s, vec4_t color );
void CG_DrawSmallDigitalString( int x, int y, const char *s, float alpha );
void CG_DrawSmallDigitalStringColor( int x, int y, const char *s, vec4_t color );

void CG_DrawTinyString( int x, int y, const char *s, float alpha );
void CG_DrawTinyStringColor( int x, int y, const char *s, vec4_t color );
int  CG_FrontendStringWidth( const char *text, int style, float scale );
void CG_DrawFrontendString( int x, int y, const char *text, int style,
	                        float scale, const float *color );
int  CG_IngameStringWidth( const char *text, int style, float scale );
qboolean CG_DragTourneyDue( void );
void CG_ModernHUD_DrawTourney( void );
void CG_DrawIngameString( int x, int y, const char *text, int style,
	                        float scale, const float *color );
void CG_QueueHudToast( int itemNum );
void CG_QueueRewardToast( qhandle_t icon, sfxHandle_t sound, int rewardCount );
void CG_QueueAchievementToast( bgAchievementCategory_t category, int tierIndex );
void CG_QueueRankToast( int rankIndex, const char *name, qboolean rankUp );
void CG_QueueMessageToast( const char *message );
void CG_QueueHeatToast( const char *title, const char *sub );
void CG_QueueDerbyHitToast( int client, int zone, int damage, qboolean bonus );
/* the HUD's notification and jukebox, for the v0.9 HUD (cg_hud_modern.c) */
typedef struct {
	char		tag[32];		/* "Pickup", "Reward", ... */
	char		title[128];
	char		sub[64];		/* empty: none */
	qhandle_t	icon;
	float		alpha;			/* fading out */
	int			tone;			/* 0 accent, 1 blue (rank up), 2 grey (message) */
} cgHudToastView_t;
qboolean CG_HudToastView( cgHudToastView_t *view );
typedef struct {
	qboolean	playing;
	qboolean	open;			/* for a while after a change */
	char		line[160];		/* "Artist \x9f Title" */
	char		title[64], artist[64], state[24], modes[48];
	char		time[16];		/* elapsed */
	char		times[32];		/* "1:42 / 3:58" */
	float		progress;
} cgJukeboxView_t;
qboolean CG_JukeboxView( cgJukeboxView_t *view );
qboolean CG_ModernHUD_EndActive( void );
void CG_ModernHUD_DrawEnd( void );
qboolean CG_ModernHUD_DrawTab( void );
void CG_ModernHUD_DrawViews( void );
void CG_ModernHUD_Draw( void );
void CG_ModernHUD_DrawStandings( void );
void CG_ModernHUD_DrawMessages( void );
void CG_ModernHUD_DrawSpectator( void );
void CG_ModernHUD_DrawVote( const char *label, const char *subject, int voteTime, int yes, int no,
                            qboolean voted, const char *yesCmd, const char *noCmd );
#define MH_VOTE_CENTRED		0
#define MH_VOTE_END			1
#define MH_VOTE_TABLE		2
void CG_ModernHUD_DrawPodiumVote( int frame );
void CG_ModernHUD_DrawFPS( int fps );
void CG_ModernHUD_DrawFuse( const char *label, const char *text, int msecLeft, float share, qboolean mine,
	int shieldMsec, float shieldShare );
void CG_Minimap_SetupView( const playerState_t *ps );
qboolean CG_PodiumVoteKey( int n );
void CG_ModernHUD_Obituary( int target, int attacker, int mod );
void CG_ModernHUD_CombatScores( void );
void CG_ModernHUD_ElimReset( void );
void CG_ModernHUD_ElimEvent( int client, int round, int time );
void CG_ModernHUD_ElimWinner( int client );
void CG_ModernHUD_ObjectiveFrame( void );
qboolean CG_ModernHUD_Chat( const char *raw, qboolean team );
qboolean CG_ModernHUD_Notice( const char *text, qboolean obituary );
void CG_ModernHUD_DrawChat( void );
void CG_ModernHUD_ChatInputFrame( void );
void CG_ModernHUD_ChatShutdown( void );
void CG_ModernHUD_Goal( int team, int scorer, int speed );
void CG_ModernHUD_Eliminated( int clientNum, int remaining );
void CG_ModernHUD_TutorialCommand( void );
void CG_ModernHUD_LessonCommand( void );
void CG_ModernHUD_TutorialClock( int client, int time );
void CG_ModernHUD_LessonEnd( void );
void CG_ModernHUD_LessonStart( void );
void CG_ModernHUD_TutorialFrame( void );
void CG_ModernHUD_DrawTutorial( void );
void CG_ModernHUD_TutorialReset( void );
void CG_ModernHUD_DrawAmmoWarning( const char *text, qboolean out );

//
// cg_rally_tools.c
//
void CG_DrawCheckpointLinks(void);
void CG_Sparks( const vec3_t origin, const vec3_t normal, const vec3_t direction, const float speed );
qboolean CG_FrictionCalc( const carPoint_t *point, float *sCOF, float *kCOF );
void CG_Hazard( int barrel, vec3_t origin, int radius );
localEntity_t *CreateFireEntity( vec3_t origin, vec3_t dir,
                                                                qhandle_t hModel, qhandle_t shader,
                                                                int msec );

void CreateSmokeCloudEntity(vec3_t origin, vec3_t vel, float speed, int radius, int duration, float r, float g, float b, float a, qhandle_t hShader );
team_t TeamCount( int ignoreClientNum, int team );
int GetTeamAtRank(int rank);
qboolean TiedWinner( void );

qboolean CG_CopyLevelReflectionImage( const char *filename );

void CG_DrawModel( vec3_t start, qhandle_t model );
void CG_Draw3DLine( vec3_t start, vec3_t end, float r, float g, float b, float a );
void CG_Draw3DBezierCurve( vec3_t start, vec3_t startDir, vec3_t end, vec3_t endDir, int numDivisions, float r, float g, float b, float a );

float Q3VelocityToRL(float length);
float Q3DistanceToRL(float length);
qboolean isRallyRace( void );
qboolean isRallyNonDMRace( void );
qboolean CG_IsSprintTrack( void );
int CG_RaceLapLimit( void );
void CG_ParseTrackLength( const char *str );
qboolean isRaceObserver( int clientNum );
int CG_GetPlayersRemaining( int *lastClientNum );
void CG_CheckEliminationWarning( int playersRemaining );
void CG_ResetElimination( void );
qboolean CG_IsActiveCompetitor( int clientNum );

qboolean CG_InsideBox( const vec3_t mins, const vec3_t maxs, const vec3_t pos );


//
// cg_rally_race_tools.c
//
void CG_NewLapTime( int client, int lap, int time );
void CG_RaceLapStart( int client, int time );
void CG_RecordRaceSplit( int client, int lap, int checkpoint, int time );
qboolean CG_GetRaceSplitGap( int aheadClient, int behindClient, int *gapMs );
void CG_UpdateGhostSplitDelta( void );
void CG_FinishedRace( int client, int time );
void CG_StartRace( int time );
void CG_BeginGhostRecording( int startTime );
void CG_EndGhostRecording( int finishTime );
void CG_RecordGhostFrame( void );
void CG_AddGhostEntity( void );
void CG_ResetBaseGhost( void );
qboolean CG_LoadGhostFromFile( const char *path, const char *expectedMap, const char *expectedVehicle, int declaredBestTime );
void CG_LoadPersonalGhost( void );
int CG_GhostPlaybackMode( void );
qboolean CG_LoadLadderGhostFile( const char *path, int lapMs );
void CG_PrecacheGhostVehicle( const char *vehicle );

// cg_rally_racingline.c
void CG_RacingLine_Register( void );
void CG_RacingLine_Reset( void );
void CG_AddRacingLine( void );

// cg_ghost_picker.c
void CG_LadderGhost_Reset( void );
void CG_LadderGhost_RequestList( void );
void CG_LadderGhost_NetFrame( void );
void CG_GhostRoute_Request( void );
void CG_GhostRoute_Answered( void );
void CG_LadderGhost_Pick( int entryIndex );
qboolean CG_LadderGhost_ServerCommand( const char *cmd );
qboolean CG_LadderGhost_PickerIsOpen( void );
void CG_LadderGhost_ClosePicker( void );
void CG_LadderGhost_TogglePicker_f( void );
void CG_LadderGhost_CatcherCleared( void );
qboolean CG_LadderGhost_KeyEvent( int key );
void CG_LadderGhost_DrawPicker( void );
const char *CG_LadderGhost_StatusText( qboolean *isError );
qboolean CG_GhostRace_Opponent( char *name, int nameSize, int *lapMs );
void CG_GhostRace_ResetResult( void );
const char *CG_GhostRace_Vehicle( void );
void CG_GhostRace_ResetRace( void );
void CG_GhostRace_EvaluateFinish( int bestLapMs );
qboolean CG_GhostRace_ScoreboardGhost( char *name, int nameSize, int *ghostMs, int *playerMs, qboolean *finished );
void CG_GhostRace_DrawResultBanner( void );
void CG_GhostRace_ReportOpponent( void );
void CG_AttemptSavePersonalGhost( int finishTime );
int CG_DragStartLightState( int *reds, qboolean *green, int *greenTime );
void CG_RaceResultPosition( int client, int position );
const cgRaceResult_t *CG_RaceResult( int client );
void CG_RaceCountDown( const char *str, int secondsLeft );
void CG_UpdateDragStartSounds( void );
void CG_ResetDragStartSounds( void );

//
// Modular HUD interfaces (cg_hud_core.c and HUD element modules)
//

extern float colors[4][4];
void CG_DrawRearviewMirror( float x, float y, float w, float h);
float CG_DrawUpperRightHUD( float y );
float CG_DrawLowerLeftHUD( float y );
void CG_DrawMMap( float x, float y, float w, float h );
void CG_DrawHUD_DerbyList(float x, float y);
void CG_DrawKOTH_RespawnWave( void ); /* Q3Rally KOTH */


//
// Main HUD dispatcher
//
qboolean CG_DrawHUD( void );

//
// qcommon/rally_plate_tools.c
//
extern int	propMap[128][3];

//
// cg_rally_rearweapons.c
//
void CG_FireRearWeapon( centity_t *cent, int weapon );
void CG_StartSmokeScreen( centity_t *cent );
void CG_DropOil( centity_t *cent );
void CG_StartFlameTrail( centity_t *cent );
void CG_DropBio( centity_t *cent );

//
// cg_rally_intro_cam.c
//
void        CG_IntroCam_ParseConfigstring( void );
void        CG_IntroCam_SetStartTime( int serverTime );
void        CG_IntroCam_Skip( void );
qboolean    CG_IntroCam_IsActive( void );
qboolean    CG_IntroCam_IsRaceIntroPending( void );
int         CG_IntroCam_RemainingSeconds( void );
float       CG_IntroCam_FadeAlpha( void );
qboolean    CG_IntroCam_BezierPointsPath( const char *mapName, char *out, int size );
qboolean    CG_IntroCam_CalcView( vec3_t originOut, vec3_t anglesOut, float *fovOut );

// Q3Rally Code END


//===============================================

//
// system traps
// These functions are how the cgame communicates with the main game system
//

// print message on the local console
void		trap_Print( const char *fmt );

// abort the game
void		trap_Error(const char *fmt) __attribute__((noreturn));

// milliseconds should only be used for performance tuning, never
// for anything game related.  Get time from the CG_DrawActiveFrame parameter
int			trap_Milliseconds( void );

// console variable interaction
void		trap_Cvar_Register( vmCvar_t *vmCvar, const char *varName, const char *defaultValue, int flags );
void		trap_Cvar_Update( vmCvar_t *vmCvar );
void		trap_Cvar_Set( const char *var_name, const char *value );
void		trap_Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );

// ServerCommand and ConsoleCommand parameter access
int			trap_Argc( void );
void		trap_Argv( int n, char *buffer, int bufferLength );
void		trap_Args( char *buffer, int bufferLength );

// filesystem access
// returns length of file
int			trap_FS_FOpenFile( const char *qpath, fileHandle_t *f, fsMode_t mode );
void		trap_FS_Read( void *buffer, int len, fileHandle_t f );
void		trap_FS_Write( const void *buffer, int len, fileHandle_t f );
void		trap_FS_FCloseFile( fileHandle_t f );
int			trap_FS_GetFileList( const char *path, const char *extension, char *listbuf, int bufsize );
int			trap_FS_Seek( fileHandle_t f, long offset, int origin ); // fsOrigin_t

// add commands to the local console as if they were typed in
// for map changing, etc.  The command is not executed immediately,
// but will be executed in order the next time console commands
// are processed
void		trap_SendConsoleCommand( const char *text );

// register a command name so the console can perform command completion.
// FIXME: replace this with a normal console command "defineCommand"?
void		trap_AddCommand( const char *cmdName );
void		trap_RemoveCommand( const char *cmdName );

// send a string to the server over the network
void		trap_SendClientCommand( const char *s );

// force a screen update, only used during gamestate load
void		trap_UpdateScreen( void );

// model collision
void		trap_CM_LoadMap( const char *mapname );
int			trap_CM_NumInlineModels( void );
clipHandle_t trap_CM_InlineModel( int index );		// 0 = world, 1+ = bmodels
clipHandle_t trap_CM_TempBoxModel( const vec3_t mins, const vec3_t maxs );
int			trap_CM_PointContents( const vec3_t p, clipHandle_t model );
int			trap_CM_TransformedPointContents( const vec3_t p, clipHandle_t model, const vec3_t origin, const vec3_t angles );
void		trap_CM_BoxTrace( trace_t *results, const vec3_t start, const vec3_t end,
					  const vec3_t mins, const vec3_t maxs,
					  clipHandle_t model, int brushmask );
void		trap_CM_CapsuleTrace( trace_t *results, const vec3_t start, const vec3_t end,
					  const vec3_t mins, const vec3_t maxs,
					  clipHandle_t model, int brushmask );
void		trap_CM_TransformedBoxTrace( trace_t *results, const vec3_t start, const vec3_t end,
					  const vec3_t mins, const vec3_t maxs,
					  clipHandle_t model, int brushmask,
					  const vec3_t origin, const vec3_t angles );
void		trap_CM_TransformedCapsuleTrace( trace_t *results, const vec3_t start, const vec3_t end,
					  const vec3_t mins, const vec3_t maxs,
					  clipHandle_t model, int brushmask,
					  const vec3_t origin, const vec3_t angles );

// Returns the projection of a polygon onto the solid brushes in the world
int			trap_CM_MarkFragments( int numPoints, const vec3_t *points, 
			const vec3_t projection,
			int maxPoints, vec3_t pointBuffer,
			int maxFragments, markFragment_t *fragmentBuffer );

// normal sounds will have their volume dynamically changed as their entity
// moves and the listener moves
void		trap_S_StartSound( vec3_t origin, int entityNum, int entchannel, sfxHandle_t sfx );
void		trap_S_StopLoopingSound(int entnum);

// a local sound is always played full volume
void		trap_S_StartLocalSound( sfxHandle_t sfx, int channelNum );
void		trap_S_ClearLoopingSounds( qboolean killall );
void		trap_S_AddLoopingSound( int entityNum, const vec3_t origin, const vec3_t velocity, sfxHandle_t sfx );
void		trap_S_AddRealLoopingSound( int entityNum, const vec3_t origin, const vec3_t velocity, sfxHandle_t sfx );
void		trap_S_UpdateEntityPosition( int entityNum, const vec3_t origin );
void		trap_S_SetEntityPitch( int entityNum, float pitch );
void		trap_S_SetEntityVolume( int entityNum, float volume );
int		trap_S_RegisterEngine( const char *dir );
void		trap_S_UpdateEngine( int entityNum, int handle, const engineSoundParams_t *params );
void		trap_S_SetSfxGroup( sfxHandle_t sfx, int group );

// respatialize recalculates the volumes of sound as they should be heard by the
// given entityNum and position
void		trap_S_Respatialize( int entityNum, const vec3_t origin, vec3_t axis[3], int inwater );

sfxHandle_t	trap_S_RegisterSound( const char *sample, qboolean compressed );		// returns buzz if not found


/* Temp Debug Code

#define trap_S_RegisterSound( sample, compressed ) trap_S_RegisterSoundDebug( sample, compressed, __FILE__, __LINE__ )
sfxHandle_t     trap_S_RegisterSoundDebug( const char *sample, qboolean compressed, const char *file, int line );

*/

void		trap_S_StartBackgroundTrack( const char *intro, const char *loop );	// empty name stops music
void	    trap_S_StopBackgroundTrack( void );
int		trap_S_GetStreamLength( const char *filename );
qboolean	trap_S_GetStreamMetadata( const char *filename,
			      char *title, int titleSize,
			      char *artist, int artistSize,
			      char *album, int albumSize );


void		trap_R_LoadWorldMap( const char *mapname );

// all media should be registered during level startup to prevent
// hitches during gameplay
qhandle_t	trap_R_RegisterModel( const char *name );			// returns rgb axis if not found
qhandle_t	trap_R_RegisterSkin( const char *name );			// returns all white if not found
qhandle_t	trap_R_RegisterShader( const char *name );			// returns all white if not found
qhandle_t	trap_R_RegisterShaderNoMip( const char *name );			// returns all white if not found

// a scene is built up by calls to R_ClearScene and the various R_Add functions.
// Nothing is drawn until R_RenderScene is called.
void		trap_R_ClearScene( void );
void		trap_R_AddRefEntityToScene( const refEntity_t *re );

// polys are intended for simple wall marks, not really for doing
// significant construction
void		trap_R_AddPolyToScene( qhandle_t hShader , int numVerts, const polyVert_t *verts );
void		trap_R_AddPolysToScene( qhandle_t hShader , int numVerts, const polyVert_t *verts, int numPolys );
void		trap_R_AddLightToScene( const vec3_t org, float intensity, float r, float g, float b );
void		trap_R_AddAdditiveLightToScene( const vec3_t org, float intensity, float r, float g, float b );
void		trap_R_AddSpotLightToScene( const vec3_t org, const vec3_t dir, float radius, float coneAngle, float r, float g, float b, int flags );
void		trap_R_SetWeatherGrid( const short *heights, int width, int height, const float *params );
int			trap_R_LightForPoint( vec3_t point, vec3_t ambientLight, vec3_t directedLight, vec3_t lightDir );
void		trap_R_RenderScene( const refdef_t *fd );
void		trap_R_SetColor( const float *rgba );	// NULL = 1,1,1,1
void		trap_R_DrawStretchPic( float x, float y, float w, float h, 
			float s1, float t1, float s2, float t2, qhandle_t hShader );
void		trap_R_ModelBounds( clipHandle_t model, vec3_t mins, vec3_t maxs );
int			trap_R_LerpTag( orientation_t *tag, clipHandle_t mod, int startFrame, int endFrame, 
					   float frac, const char *tagName );
void		trap_R_RemapShader( const char *oldShader, const char *newShader, const char *timeOffset );
qboolean	trap_R_inPVS( const vec3_t p1, const vec3_t p2 );

// The glconfig_t will not change during the life of a cgame.
// If it needs to change, the entire cgame will be restarted, because
// all the qhandle_t are then invalid.
void		trap_GetGlconfig( glconfig_t *glconfig );

// the gamestate should be grabbed at startup, and whenever a
// configstring changes
void		trap_GetGameState( gameState_t *gamestate );

// cgame will poll each frame to see if a newer snapshot has arrived
// that it is interested in.  The time is returned separately so that
// snapshot latency can be calculated.
void		trap_GetCurrentSnapshotNumber( int *snapshotNumber, int *serverTime );

// a snapshot get can fail if the snapshot (or the entties it holds) is so
// old that it has fallen out of the client system queue
qboolean	trap_GetSnapshot( int snapshotNumber, snapshot_t *snapshot );

// retrieve a text command from the server stream
// the current snapshot will hold the number of the most recent command
// qfalse can be returned if the client system handled the command
// argc() / argv() can be used to examine the parameters of the command
qboolean	trap_GetServerCommand( int serverCommandNumber );

// returns the most recent command number that can be passed to GetUserCmd
// this will always be at least one higher than the number in the current
// snapshot, and it may be quite a few higher if it is a fast computer on
// a lagged connection
int			trap_GetCurrentCmdNumber( void );	

qboolean	trap_GetUserCmd( int cmdNumber, usercmd_t *ucmd );

// used for the weapon select and zoom
void		trap_SetUserCmdValue( int stateValue, float sensitivityScale );

// aids for VM testing
void		testPrintInt( char *string, int i );
void		testPrintFloat( char *string, float f );

int			trap_MemoryRemaining( void );
void		trap_R_RegisterFont(const char *fontName, int pointSize, fontInfo_t *font);
qboolean	trap_Key_IsDown( int keynum );
int			trap_Key_GetCatcher( void );
void		trap_Key_SetCatcher( int catcher );
int			trap_Key_GetKey( const char *binding );


typedef enum {
  SYSTEM_PRINT,
  CHAT_PRINT,
  TEAMCHAT_PRINT
} q3print_t;


int trap_CIN_PlayCinematic( const char *arg0, int xpos, int ypos, int width, int height, int bits);
e_status trap_CIN_StopCinematic(int handle);
e_status trap_CIN_RunCinematic (int handle);
void trap_CIN_DrawCinematic (int handle);
void trap_CIN_SetExtents (int handle, int x, int y, int w, int h);

int			trap_RealTime(qtime_t *qtime);
void		trap_SnapVector( float *v );

qboolean	trap_loadCamera(const char *name);
void		trap_startCamera(int time);
qboolean	trap_getCameraInfo(int time, vec3_t *origin, vec3_t *angles);

qboolean	trap_GetEntityToken( char *buffer, int bufferSize );

void	CG_ClearParticles (void);
void	CG_AddParticles (void);
void	CG_ParticleSnow (qhandle_t pshader, vec3_t origin, vec3_t origin2, int turb, float range, int snum);
void	CG_ParticleSmoke (qhandle_t pshader, centity_t *cent);
void	CG_AddParticleShrapnel (localEntity_t *le);
void	CG_ParticleSnowFlurry (qhandle_t pshader, centity_t *cent);
void	CG_ParticleBulletDebris (vec3_t	org, vec3_t vel, int duration);
void	CG_ParticleSparks (vec3_t org, vec3_t vel, int duration, float x, float y, float speed);
void	CG_ParticleDust (centity_t *cent, vec3_t origin, vec3_t dir);
void	CG_ParticleMisc (qhandle_t pshader, vec3_t origin, int size, int duration, float alpha);
void	CG_ParticleExplosion (char *animStr, vec3_t origin, vec3_t vel, int duration, int sizeStart, int sizeEnd);
extern qboolean		initparticles;
int CG_NewParticleArea ( int num );

#endif /* CG_LOCAL_H */

qboolean CG_DemoPlayerActive( void );

void CG_DragPredictFirstGear( const centity_t *car, const playerState_t *ps,
    int clientNum, int commandTime );
