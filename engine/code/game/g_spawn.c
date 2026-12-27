/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2002-2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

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

#include "g_local.h"

typedef struct {
	int		pathId;
	int		order;
	float	targetSpeed;
	float	width;
	int		trackLengthMask;
	int		trackLengthMaskRaw;
	int		reversedMode;
	qboolean	trackLengthMaskValid;
	qboolean	reversedValueValid;
	char		reversedValueRaw[16];
	vec3_t	origin;
} botPathNodeSpawn_t;

#include "g_botpath_spawn_helpers.h"
#include "bg_bpd_path.h"

#define BOT_PATH_ROUTE_MIN_NODES	2
#define BOT_PATH_SEGMENT_OUTLIER_MIN	64.0f
#define BOT_PATH_SEGMENT_OUTLIER_MAX	16384.0f
#define BOT_PATH_SEGMENT_OUTLIER_RATIO	6.0f

static botPathNodeSpawn_t	s_botPathNodeSpawns[MAX_BOT_PATH_NODES];
static int			s_botPathNodeSpawnCount;
static botPathNodeSpawn_t	s_routeSpawnsScratch[MAX_BOT_PATH_NODES];
static botPathNode_t		s_routeNodesScratch[MAX_BOT_PATH_NODES];

static void G_ResetBotPathNodeSpawns( void ) {
	s_botPathNodeSpawnCount = 0;
}

static void G_CollectBotPathNodeSpawn( gentity_t *ent ) {
	botPathNodeSpawn_t *node;
	int pathId;
	int order;
	float targetSpeed;
	float width;
	int trackLengthMask;
	char *reversedValue;
	int reversedMode;
	vec3_t origin;

	if ( s_botPathNodeSpawnCount >= MAX_BOT_PATH_NODES ) {
		G_Printf( "bot_path_node ignored: MAX_BOT_PATH_NODES (%d) reached\n", MAX_BOT_PATH_NODES );
		return;
	}

	G_SpawnInt( "pathId", "0", &pathId );
	pathId = G_BotPath_ClampPathId( pathId );

	G_SpawnInt( "order", "0", &order );
	order = G_BotPath_ClampOrder( order );

	G_SpawnFloat( "targetSpeed", "-1", &targetSpeed );
	targetSpeed = G_BotPath_ClampTargetSpeed( targetSpeed );

	G_SpawnFloat( "width", "256", &width );
	width = G_BotPath_ClampWidth( width );

	G_SpawnInt( "trackLengthMask", "7", &trackLengthMask );
	node = &s_botPathNodeSpawns[s_botPathNodeSpawnCount++];
	node->trackLengthMaskRaw = trackLengthMask;
	trackLengthMask = G_BotPath_NormalizeTrackLengthMask( trackLengthMask, &node->trackLengthMaskValid );

	G_SpawnString( "reversed", "0", &reversedValue );
	reversedMode = G_BotPath_ParseReversedMode( reversedValue, &node->reversedValueValid );

	G_SpawnVector( "origin", "0 0 0", origin );
	if ( ent ) {
		VectorCopy( ent->s.origin, origin );
	}

	node->pathId = pathId;
	node->order = order;
	node->targetSpeed = targetSpeed;
	node->width = width;
	node->trackLengthMask = trackLengthMask;
	node->reversedMode = reversedMode;
	Q_strncpyz( node->reversedValueRaw, reversedValue, sizeof( node->reversedValueRaw ) );
	VectorCopy( origin, node->origin );
}

static int G_BotPathNodeSpawnOrderCmp( const void *left, const void *right ) {
	const botPathNodeSpawn_t *a = (const botPathNodeSpawn_t *)left;
	const botPathNodeSpawn_t *b = (const botPathNodeSpawn_t *)right;

	if ( a->order < b->order ) {
		return -1;
	}
	if ( a->order > b->order ) {
		return 1;
	}
	return 0;
}

static qboolean G_BotPathNodeMatchesTrackLength( const botPathNodeSpawn_t *node ) {
	if ( !node ) {
		return qfalse;
	}
	return G_BotPath_NodeMatchesTrackLengthMask( node->trackLengthMask, g_trackLength.integer );
}

static qboolean G_BotPathNodeMatchesReverseMode( const botPathNodeSpawn_t *node ) {
	if ( !node ) {
		return qfalse;
	}
	return G_BotPath_NodeMatchesReversedMode( node->reversedMode, g_trackReversed.integer, level.trackIsReversable );
}

static qboolean G_BotPathHasSegmentLengthOutlier( const botPathNodeSpawn_t *nodes, int nodeCount, int pathId ) {
	int i;
	float minLen = 0.0f;
	float maxLen = 0.0f;

	if ( !nodes || nodeCount < 2 ) {
		return qtrue;
	}

	for ( i = 0; i < nodeCount - 1; ++i ) {
		vec3_t seg;
		float length;

		VectorSubtract( nodes[i + 1].origin, nodes[i].origin, seg );
		length = VectorLength( seg );
		if ( i == 0 || length < minLen ) {
			minLen = length;
		}
		if ( i == 0 || length > maxLen ) {
			maxLen = length;
		}

		if ( length < BOT_PATH_SEGMENT_OUTLIER_MIN || length > BOT_PATH_SEGMENT_OUTLIER_MAX ) {
			G_Printf( "G_BotPath: critical validation error pathId=%d segment[%d]=%.1f outside [%0.1f..%0.1f]\n",
				pathId, i, length, BOT_PATH_SEGMENT_OUTLIER_MIN, BOT_PATH_SEGMENT_OUTLIER_MAX );
			return qtrue;
		}
	}

	if ( minLen <= 0.0f ) {
		G_Printf( "G_BotPath: critical validation error pathId=%d invalid segment min length %.1f\n",
			pathId, minLen );
		return qtrue;
	}

	if ( maxLen / minLen > BOT_PATH_SEGMENT_OUTLIER_RATIO ) {
		G_Printf( "G_BotPath: critical validation error pathId=%d segment outlier ratio %.2f (max=%.1f min=%.1f)\n",
			pathId, maxLen / minLen, maxLen, minLen );
		return qtrue;
	}

	return qfalse;
}

static void G_BuildBotPathRoutesFromSpawnNodes( void ) {
	int pathId;
	int totalRoutesBuilt = 0;
	int totalNodesKept = 0;
	int totalNodesRejected = 0;

	G_BotPath_ClearAllRoutes();

	for ( pathId = 0; pathId < MAX_BOT_PATH_ROUTES; ++pathId ) {
		char routeName[32];
		int i;
		int filteredCount = 0;
		int uniqueCount = 0;
		qboolean hasCriticalValidationError = qfalse;
		int registeredIndex;

		for ( i = 0; i < s_botPathNodeSpawnCount; ++i ) {
			const botPathNodeSpawn_t *node = &s_botPathNodeSpawns[i];

			if ( node->pathId != pathId ) {
				continue;
			}
			if ( !node->trackLengthMaskValid ) {
				G_Printf( "G_BotPath: critical validation error pathId=%d order=%d invalid trackLengthMask=%d\n",
					pathId, node->order, node->trackLengthMaskRaw );
				hasCriticalValidationError = qtrue;
			}
			if ( !node->reversedValueValid ) {
				G_Printf( "G_BotPath: critical validation error pathId=%d order=%d invalid reversed='%s'\n",
					pathId, node->order, node->reversedValueRaw );
				hasCriticalValidationError = qtrue;
			}
			if ( !G_BotPathNodeMatchesTrackLength( node ) ) {
				totalNodesRejected++;
				continue;
			}
			if ( !G_BotPathNodeMatchesReverseMode( node ) ) {
				totalNodesRejected++;
				continue;
			}

			if ( filteredCount >= MAX_BOT_PATH_NODES ) {
				G_Printf( "G_BotPath: validation error pathId=%d has too many nodes after filtering (max=%d)\n",
					pathId, MAX_BOT_PATH_NODES );
				break;
			}

			s_routeSpawnsScratch[filteredCount++] = *node;
		}

		if ( filteredCount <= 0 ) {
			continue;
		}

		qsort( s_routeSpawnsScratch, filteredCount, sizeof( s_routeSpawnsScratch[0] ), G_BotPathNodeSpawnOrderCmp );

		for ( i = 0; i < filteredCount; ++i ) {
			if ( uniqueCount > 0 && s_routeSpawnsScratch[i].order == s_routeSpawnsScratch[uniqueCount - 1].order ) {
				G_Printf( "G_BotPath: critical validation error pathId=%d duplicate order=%d\n",
					pathId, s_routeSpawnsScratch[i].order );
				hasCriticalValidationError = qtrue;
			}
		}
		uniqueCount = G_BotPath_CompressUniqueOrdersInPlace( s_routeSpawnsScratch, filteredCount );

		if ( uniqueCount < BOT_PATH_ROUTE_MIN_NODES ) {
			G_Printf( "G_BotPath: critical validation error pathId=%d discarded, not enough nodes after filtering (%d < %d)\n",
				pathId, uniqueCount, BOT_PATH_ROUTE_MIN_NODES );
			continue;
		}

		if ( G_BotPathHasSegmentLengthOutlier( s_routeSpawnsScratch, uniqueCount, pathId ) ) {
			hasCriticalValidationError = qtrue;
		}

		if ( hasCriticalValidationError ) {
			G_Printf( "G_BotPath: discarded route pathId=%d due to critical validation error(s)\n", pathId );
			continue;
		}

		for ( i = 0; i < uniqueCount; ++i ) {
			VectorCopy( s_routeSpawnsScratch[i].origin, s_routeNodesScratch[i].origin );
			s_routeNodesScratch[i].width = s_routeSpawnsScratch[i].width;
			s_routeNodesScratch[i].targetSpeed = s_routeSpawnsScratch[i].targetSpeed;
			s_routeNodesScratch[i].effectiveWidth = s_routeSpawnsScratch[i].width;
		}

		Com_sprintf( routeName, sizeof( routeName ), "path_%d", pathId );
		registeredIndex = G_BotPath_RegisterRoute( routeName, s_routeNodesScratch, uniqueCount );
		if ( registeredIndex < 0 ) {
			G_Printf( "G_BotPath: failed to register route pathId=%d (%d nodes)\n", pathId, uniqueCount );
			continue;
		}

		totalRoutesBuilt++;
		totalNodesKept += uniqueCount;
		G_Printf( "G_BotPath: loaded map route=%s nodes=%d\n", routeName, uniqueCount );
	}

	G_Printf( "G_BotPath: build complete, routes=%d keptNodes=%d rejectedNodes=%d collectedNodes=%d; optional fallback for shared racing guidance\n",
		totalRoutesBuilt, totalNodesKept, totalNodesRejected, s_botPathNodeSpawnCount );
}

qboolean	G_SpawnString( const char *key, const char *defaultString, char **out ) {
	int		i;

	if ( !level.spawning ) {
		*out = (char *)defaultString;
//		G_Error( "G_SpawnString() called while not spawning" );
	}

	for ( i = 0 ; i < level.numSpawnVars ; i++ ) {
		if ( !Q_stricmp( key, level.spawnVars[i][0] ) ) {
			*out = level.spawnVars[i][1];
			return qtrue;
		}
	}

	*out = (char *)defaultString;
	return qfalse;
}

qboolean	G_SpawnFloat( const char *key, const char *defaultString, float *out ) {
	char		*s;
	qboolean	present;

	present = G_SpawnString( key, defaultString, &s );
	*out = atof( s );
	return present;
}

qboolean	G_SpawnInt( const char *key, const char *defaultString, int *out ) {
	char		*s;
	qboolean	present;

	present = G_SpawnString( key, defaultString, &s );
	*out = atoi( s );
	return present;
}

qboolean	G_SpawnVector( const char *key, const char *defaultString, float *out ) {
	char		*s;
	qboolean	present;

	present = G_SpawnString( key, defaultString, &s );
	sscanf( s, "%f %f %f", &out[0], &out[1], &out[2] );
	return present;
}



//
// fields are needed for spawning from the entity string
//
typedef enum {
	F_INT,
	F_FLOAT,
	F_STRING,
	F_VECTOR,
	F_ANGLEHACK
} fieldtype_t;

typedef struct
{
	char	*name;
	size_t	ofs;
	fieldtype_t	type;
} field_t;

field_t fields[] = {
	{"classname", FOFS(classname), F_STRING},
	{"origin", FOFS(s.origin), F_VECTOR},
	{"model", FOFS(model), F_STRING},
	{"model2", FOFS(model2), F_STRING},
	{"spawnflags", FOFS(spawnflags), F_INT},
	{"speed", FOFS(speed), F_FLOAT},
	{"target", FOFS(target), F_STRING},
	{"target2", FOFS(target2), F_STRING},
	{"targetname", FOFS(targetname), F_STRING},
	{"message", FOFS(message), F_STRING},
	{"team", FOFS(team), F_STRING},
	{"wait", FOFS(wait), F_FLOAT},
	{"random", FOFS(random), F_FLOAT},
	{"count", FOFS(count), F_INT},
	{"health", FOFS(health), F_INT},
	{"dmg", FOFS(damage), F_INT},
	{"angles", FOFS(s.angles), F_VECTOR},
	{"angle", FOFS(s.angles), F_ANGLEHACK},
	{"targetShaderName", FOFS(targetShaderName), F_STRING},
	{"targetShaderNewName", FOFS(targetShaderNewName), F_STRING},
// STONELANCE
	{"number", FOFS(number), F_INT},
	{"laps", FOFS(laps), F_INT},
	{"script", FOFS(script), F_STRING},
	{"bezierPos", FOFS(s.origin2), F_VECTOR},
	{"bezierDir", FOFS(s.angles2), F_VECTOR},
// END
	{"distance", FOFS(distance), F_FLOAT},	// Rotating Doors

	{NULL}
};


typedef struct {
	char	*name;
	void	(*spawn)(gentity_t *ent);
} spawn_t;

void SP_info_player_start (gentity_t *ent);
void SP_info_player_deathmatch (gentity_t *ent);
void SP_info_player_intermission (gentity_t *ent);

void SP_func_plat (gentity_t *ent);
void SP_func_static (gentity_t *ent);
void SP_func_breakable (gentity_t *ent);
void SP_func_rotating (gentity_t *ent);
void SP_func_bobbing (gentity_t *ent);
void SP_func_pendulum( gentity_t *ent );
void SP_func_button (gentity_t *ent);
void SP_func_door (gentity_t *ent);
void SP_func_train (gentity_t *ent);
void SP_func_timer (gentity_t *self);

void SP_trigger_always (gentity_t *ent);
void SP_trigger_multiple (gentity_t *ent);
void SP_trigger_push (gentity_t *ent);
void SP_trigger_teleport (gentity_t *ent);
void SP_trigger_hurt (gentity_t *ent);
void SP_trigger_fuel (gentity_t *ent);
// Q3Rally Code Start - KOTH
void SP_trigger_koth_hill (gentity_t *ent);
// Q3Rally Code END - KOTH

void SP_target_remove_powerups( gentity_t *ent );
void SP_target_give (gentity_t *ent);
void SP_target_delay (gentity_t *ent);
void SP_target_speaker (gentity_t *ent);
void SP_target_print (gentity_t *ent);
void SP_target_laser (gentity_t *self);
void SP_target_score( gentity_t *ent );
void SP_target_teleporter( gentity_t *ent );
void SP_target_relay (gentity_t *ent);
void SP_target_kill (gentity_t *ent);
void SP_target_position (gentity_t *ent);
void SP_target_location (gentity_t *ent);
void SP_target_push (gentity_t *ent);
void SP_target_gravity (gentity_t *ent);
void SP_target_earthquake (gentity_t *ent);

void SP_light (gentity_t *self);
void SP_info_null (gentity_t *self);
void SP_info_notnull (gentity_t *self);
void SP_info_camp (gentity_t *self);
void SP_path_corner (gentity_t *self);

void SP_misc_teleporter_dest (gentity_t *self);
void SP_misc_model(gentity_t *ent);
void SP_misc_portal_camera(gentity_t *ent);
void SP_misc_portal_surface(gentity_t *ent);

void SP_shooter_rocket( gentity_t *ent );
void SP_shooter_plasma( gentity_t *ent );
void SP_shooter_grenade( gentity_t *ent );

void SP_team_CTF_redflag( gentity_t *ent );
void SP_team_CTF_blueflag( gentity_t *ent );
void SP_team_CTF_greenflag( gentity_t *ent );
void SP_team_CTF_yellowflag( gentity_t *ent );
// Q3Rally Code Start - KOTH spawn points
void SP_team_KOTH_redplayer( gentity_t *ent );
void SP_team_KOTH_blueplayer( gentity_t *ent );
void SP_team_KOTH_redspawn( gentity_t *ent );
void SP_team_KOTH_bluespawn( gentity_t *ent );
// Q3Rally Code END - KOTH spawn points


void SP_func_door_rotating( gentity_t *ent );	// Rotating Doors


#ifdef MISSIONPACK
void SP_team_blueobelisk( gentity_t *ent );
void SP_team_redobelisk( gentity_t *ent );
void SP_team_neutralobelisk( gentity_t *ent );
#endif
void SP_item_botroam( gentity_t *ent ) { }

// STONELANCE
void SP_rally_startfinish( gentity_t *ent );
void SP_rally_start( gentity_t *ent );
void SP_rally_finish( gentity_t *ent );
void SP_rally_checkpoint( gentity_t *ent );

void SP_rally_sun( gentity_t *ent );
void SP_info_observer_spot( gentity_t *ent );

// weather
void SP_rally_weather_rain( gentity_t *ent );
void SP_rally_weather_snow( gentity_t *ent );

// scripted map object
void SP_rally_scripted_object( gentity_t *ent );
void SP_autoball_ball( gentity_t *ent );
void SP_autoball_goal( gentity_t *ent );
void SP_autoball_reset( gentity_t *ent );
// END

spawn_t	spawns[] = {
	// info entities don't do anything at all, but provide positional
	// information for things controlled by other processes
	{"info_player_start", SP_info_player_start},
	{"info_player_deathmatch", SP_info_player_deathmatch},
	{"info_player_intermission", SP_info_player_intermission},
// STONELANCE
	{"info_observer_spot", SP_info_observer_spot},
// END
	{"info_null", SP_info_null},
	{"info_notnull", SP_info_notnull},		// use target_position instead
	{"info_camp", SP_info_camp},

	{"func_plat", SP_func_plat},
	{"func_button", SP_func_button},
	{"func_door", SP_func_door},
	{"func_static", SP_func_static},
	{"func_rotating", SP_func_rotating},
	{"func_bobbing", SP_func_bobbing},
	{"func_pendulum", SP_func_pendulum},
	{"func_train", SP_func_train},
	{"func_group", SP_info_null},
	{"func_timer", SP_func_timer},			// rename trigger_timer?
	{"func_breakable", SP_func_breakable},

	// Triggers are brush objects that cause an effect when contacted
	// by a living player, usually involving firing targets.
	// While almost everything could be done with
	// a single trigger class and different targets, triggered effects
	// could not be client side predicted (push and teleport).
	{"trigger_always", SP_trigger_always},
	{"trigger_multiple", SP_trigger_multiple},
        {"trigger_push", SP_trigger_push},
        {"trigger_teleport", SP_trigger_teleport},
        {"trigger_hurt", SP_trigger_hurt},
        {"trigger_fuel", SP_trigger_fuel},
        {"trigger_tutorial", SP_trigger_tutorial},
        // Q3Rally Code Start - KOTH
        {"trigger_koth_hill", SP_trigger_koth_hill},
        // Q3Rally Code END - KOTH

	// targets perform no action by themselves, but must be triggered
	// by another entity
	{"target_give", SP_target_give},
	{"target_remove_powerups", SP_target_remove_powerups},
	{"target_delay", SP_target_delay},
	{"target_speaker", SP_target_speaker},
	{"target_print", SP_target_print},
	{"target_tutorial", SP_target_tutorial},
	{"target_laser", SP_target_laser},
	{"target_score", SP_target_score},
	{"target_teleporter", SP_target_teleporter},
	{"target_relay", SP_target_relay},
	{"target_kill", SP_target_kill},
	{"target_position", SP_target_position},
	{"target_location", SP_target_location},
	{"target_push", SP_target_push},
	{"target_gravity", SP_target_gravity},
	{"target_earthquake", SP_target_earthquake},

	{"light", SP_light},
	{"path_corner", SP_path_corner},

	{"misc_teleporter_dest", SP_misc_teleporter_dest},
	{"misc_model", SP_misc_model},
	{"misc_portal_surface", SP_misc_portal_surface},
	{"misc_portal_camera", SP_misc_portal_camera},

	{"shooter_rocket", SP_shooter_rocket},
	{"shooter_grenade", SP_shooter_grenade},
	{"shooter_plasma", SP_shooter_plasma},

	{"team_CTF_redplayer", SP_team_CTF_redplayer},
	{"team_CTF_blueplayer", SP_team_CTF_blueplayer},
	{"team_CTF_greenplayer", SP_team_CTF_greenplayer},
	{"team_CTF_yellowplayer", SP_team_CTF_yellowplayer},

	{"team_CTF_redspawn", SP_team_CTF_redspawn},
	{"team_CTF_bluespawn", SP_team_CTF_bluespawn},
	{"team_CTF_greenspawn", SP_team_CTF_greenspawn},
	{"team_CTF_yellowspawn", SP_team_CTF_yellowspawn},
	// Q3Rally Code Start - KOTH spawn points
	{"team_KOTH_redplayer", SP_team_KOTH_redplayer},
	{"team_KOTH_blueplayer", SP_team_KOTH_blueplayer},
	{"team_KOTH_redspawn", SP_team_KOTH_redspawn},
	{"team_KOTH_bluespawn", SP_team_KOTH_bluespawn},
	// Q3Rally Code END - KOTH spawn points

    {"team_CTF_redflag", SP_team_CTF_redflag},
    {"team_CTF_blueflag", SP_team_CTF_blueflag},
	{"team_CTF_greenflag", SP_team_CTF_greenflag},
	{"team_CTF_yellowflag", SP_team_CTF_yellowflag},

	{"func_door_rotating", SP_func_door_rotating},	// Rotating Doors


#ifdef MISSIONPACK
	{"team_redobelisk", SP_team_redobelisk},
	{"team_blueobelisk", SP_team_blueobelisk},
	{"team_neutralobelisk", SP_team_neutralobelisk},
#endif
	{"item_botroam", SP_item_botroam},

// STONELANCE
{"rally_start", SP_rally_start},
{"rally_finish", SP_rally_finish},
{"rally_startfinish", SP_rally_startfinish},
{"rally_checkpoint", SP_rally_checkpoint},

	{"rally_sun", SP_rally_sun},

	{"rally_weather_rain", SP_rally_weather_rain},
	{"rally_weather_snow", SP_rally_weather_snow},

	// client-side map effects, cgame reads them from the entity string
	{"rally_fx_spray", SP_info_null},
	{"rally_startlight", SP_info_null},	// Q3Rally: start light, drawn by cgame (cg_rally_fx.c)
	{"misc_ferris_wheel", SP_info_null},	// Q3Rally: ferris wheel with hanging gondolas, drawn by cgame (cg_rally_fx.c)
	{"rally_scoreboard", SP_info_null},

	{"rally_scripted_object", SP_rally_scripted_object},
	{"autoball_ball", SP_autoball_ball},
	{"autoball_goal", SP_autoball_goal},
	{"autoball_reset", SP_autoball_reset},
// END

	{NULL, 0}
};

/*
===============
G_CallSpawn

Finds the spawn function for the entity and calls it,
returning qfalse if not found
===============
*/
qboolean G_CallSpawn( gentity_t *ent ) {
	spawn_t	*s;
	gitem_t	*item;

	if ( !ent->classname ) {
		G_Printf ("G_CallSpawn: NULL classname\n");
		return qfalse;
	}
    
// Q3Rally Code Start	
	if (g_gametype.integer == GT_DOMINATION)
	{
      RegisterItem(BG_FindItemForPowerup(PW_SIGILWHITE));
      RegisterItem(BG_FindItemForPowerup(PW_SIGILRED));
      RegisterItem(BG_FindItemForPowerup(PW_SIGILBLUE));
      RegisterItem(BG_FindItemForPowerup(PW_SIGILGREEN));
      RegisterItem(BG_FindItemForPowerup(PW_SIGILYELLOW));
  }
// Q3Rally Code END    

	// check item spawn functions
	for ( item=bg_itemlist+1 ; item->classname ; item++ ) {
		if ( !strcmp(item->classname, ent->classname) ) {
// Q3Rally Code Start
			if (isRallyNonDMRace() || g_gametype.integer == GT_DERBY){
				if (item->giType == IT_WEAPON || item->giType == IT_RFWEAPON
					|| item->giType == IT_AMMO || item->giTag == PW_QUAD
					|| item->giTag == PW_HASTE || item->giTag == PW_SHIELD ){
					return qfalse;
					
                }
            }
      if ( item->giType == IT_TEAM && g_gametype.integer == GT_DOMINATION ) {
          item = BG_FindItemForPowerup(PW_SIGILWHITE);
          ent->classname = item->classname;
          ent->r.svFlags = SVF_BROADCAST;
			}

			G_SpawnItem( ent, item );
			return qtrue;
		}
	}

// Q3Rally Code END

	// check normal spawn functions
	for ( s=spawns ; s->name ; s++ ) {
		if ( !strcmp(s->name, ent->classname) ) {
			// found it
			s->spawn(ent);
			return qtrue;
		}
	}
	// Q3Rally: ready-made roadside objects (rally_prop_*, legacy rally_misc_*)
	if ( G_ScriptedObject_SpawnPreset( ent ) )
		return qtrue;
	G_Printf ("%s doesn't have a spawn function\n", ent->classname);
	return qfalse;
}

/*
=============
G_NewString

Builds a copy of the string, translating \n to real linefeeds
so message texts can be multi-line
=============
*/
char *G_NewString( const char *string ) {
	char	*newb, *new_p;
	int		i,l;
	
	l = strlen(string) + 1;

	newb = G_Alloc( l );

	new_p = newb;

	// turn \n into a real linefeed
	for ( i=0 ; i< l ; i++ ) {
		if (string[i] == '\\' && i < l-1) {
			i++;
			if (string[i] == 'n') {
				*new_p++ = '\n';
			} else {
				*new_p++ = '\\';
			}
		} else {
			*new_p++ = string[i];
		}
	}
	
	return newb;
}




/*
===============
G_ParseField

Takes a key/value pair and sets the binary values
in a gentity
===============
*/
void G_ParseField( const char *key, const char *value, gentity_t *ent ) {
	field_t	*f;
	byte	*b;
	float	v;
	vec3_t	vec;

	for ( f=fields ; f->name ; f++ ) {
		if ( !Q_stricmp(f->name, key) ) {
			// found it
			b = (byte *)ent;

			switch( f->type ) {
			case F_STRING:
				*(char **)(b+f->ofs) = G_NewString (value);
				break;
			case F_VECTOR:
				sscanf (value, "%f %f %f", &vec[0], &vec[1], &vec[2]);
				((float *)(b+f->ofs))[0] = vec[0];
				((float *)(b+f->ofs))[1] = vec[1];
				((float *)(b+f->ofs))[2] = vec[2];
				break;
			case F_INT:
				*(int *)(b+f->ofs) = atoi(value);
				break;
			case F_FLOAT:
				*(float *)(b+f->ofs) = atof(value);
				break;
			case F_ANGLEHACK:
				v = atof(value);
				((float *)(b+f->ofs))[0] = 0;
				((float *)(b+f->ofs))[1] = v;
				((float *)(b+f->ofs))[2] = 0;
				break;
			}
			return;
		}
	}
}

#define ADJUST_AREAPORTAL() \
	if(ent->s.eType == ET_MOVER) \
	{ \
		trap_LinkEntity(ent); \
		trap_AdjustAreaPortalState(ent, qtrue); \
	}

/*
===================
G_SpawnGEntityFromSpawnVars

Spawn an entity and fill in all of the level fields from
level.spawnVars[], then call the class specific spawn function
===================
*/
void G_SpawnGEntityFromSpawnVars( void ) {
	int			i;
	gentity_t	*ent;
	char		*s, *value, *gametypeName;
	// UPDATE : change these
// STONELANCE
//	static char *gametypeNames[] = {"ffa", "tournament", "single", "team", "ctf", "oneflag", "obelisk", "harvester"};
	// Q3Rally Fix: gametype entity names come from BG_GametypeEntityName().
	// The old array was indexed by g_gametype but did not follow the explicit
	// GT_* values (wrong names from GT_SINGLE_PLAYER on, out of bounds for
	// team modes).
// END

	// get the next free entity
	ent = G_Spawn();

	for ( i = 0 ; i < level.numSpawnVars ; i++ ) {
		G_ParseField( level.spawnVars[i][0], level.spawnVars[i][1], ent );
	}

	// A checkpoint that exists only for some track lengths means each length
	// needs its own BPD; checked before any filter can free the entity.
	if ( ent->classname && !Q_stricmp( ent->classname, "rally_checkpoint" ) ) {
		G_SpawnString( "onlyTrackLength", "012", &value );
		if ( BG_BpdIsLengthRestricted( value ) ) {
			level.trackHasLengthVariants = qtrue;
		}
	}

	// check for "notsingle" flag
	if ( g_gametype.integer == GT_SINGLE_PLAYER ) {
		G_SpawnInt( "notsingle", "0", &i );
		if ( i ) {
			ADJUST_AREAPORTAL();
			G_FreeEntity( ent );
			return;
		}
	}
	// check for "notteam" flag (GT_FFA, GT_TOURNAMENT, GT_SINGLE_PLAYER)
	if ( g_gametype.integer >= GT_TEAM ) {
		G_SpawnInt( "notteam", "0", &i );
		if ( i ) {
			ADJUST_AREAPORTAL();
			G_FreeEntity( ent );
			return;
		}
	} else {
		G_SpawnInt( "notfree", "0", &i );
		if ( i ) {
			ADJUST_AREAPORTAL();
			G_FreeEntity( ent );
			return;
		}
	}

	if( G_SpawnString( "gametype", NULL, &value ) ) {
// STONELANCE - removed gametype
//		if( g_gametype.integer >= GT_FFA && g_gametype.integer < GT_MAX_GAME_TYPE ) {
		if( g_gametype.integer >= GT_RACING && g_gametype.integer < GT_MAX_GAME_TYPE ) {
// END
			gametypeName = (char *)BG_GametypeEntityName( g_gametype.integer );

			s = gametypeName ? strstr( value, gametypeName ) : NULL;
			if( !s ) {
				ADJUST_AREAPORTAL();
				G_FreeEntity( ent );
				return;
			}
		}
	}

// STONELANCE
	// entities for different length tracks
	if (g_trackReversed.integer && level.trackIsReversable){
		G_SpawnInt( "notreversed", "0", &i );
		if ( i ) {
			G_FreeEntity( ent );
			return;
		}
	}
	else {
		G_SpawnInt( "notforward", "0", &i );
		if ( i ) {
			G_FreeEntity( ent );
			return;
		}
	}

	// entities for different length tracks
	G_SpawnString( "onlyTrackLength", "012", &value );
	if ( g_trackLength.integer == 0 && !strchr(value, '0') ){ // short track
//		G_SpawnInt( "onlytracklength", "0", &i );
//		if (i != 0){ // dont spawn non short track entities
			G_FreeEntity( ent );
			return;
//		}
	}
	else if ( g_trackLength.integer == 1 && !strchr(value, '1') ){ // medium track
//		G_SpawnInt( "onlytracklength", "1", &i );
//		if (i != 1){ // dont spawn non medium track entities
			G_FreeEntity( ent );
			return;
//		}
	}
	else if ( g_trackLength.integer == 2 && !strchr(value, '2') ){ // long track
//		G_SpawnInt( "onlytracklength", "2", &i );
//		if (i != 2){ // dont spawn non long track entities
			G_FreeEntity( ent );
			return;
//		}
	}
	// END

	if ( ent->classname && !Q_stricmp( ent->classname, "bot_path_node" ) ) {
		G_CollectBotPathNodeSpawn( ent );
		G_FreeEntity( ent );
		return;
	}

	// move editor origin to pos
	VectorCopy( ent->s.origin, ent->s.pos.trBase );
	VectorCopy( ent->s.origin, ent->r.currentOrigin );

	// if we didn't get a classname, don't bother spawning anything
	if ( !G_CallSpawn( ent ) ) {
		G_FreeEntity( ent );
	}
}



/*
====================
G_AddSpawnVarToken
====================
*/
char *G_AddSpawnVarToken( const char *string ) {
	int		l;
	char	*dest;

	l = strlen( string );
	if ( level.numSpawnVarChars + l + 1 > MAX_SPAWN_VARS_CHARS ) {
		G_Error( "G_AddSpawnVarToken: MAX_SPAWN_VARS_CHARS" );
	}

	dest = level.spawnVarChars + level.numSpawnVarChars;
	memcpy( dest, string, l+1 );

	level.numSpawnVarChars += l + 1;

	return dest;
}

/*
====================
G_ParseSpawnVars

Parses a brace bounded set of key / value pairs out of the
level's entity strings into level.spawnVars[]

This does not actually spawn an entity.
====================
*/
qboolean G_ParseSpawnVars( void ) {
	char		keyname[MAX_TOKEN_CHARS];
	char		com_token[MAX_TOKEN_CHARS];

	level.numSpawnVars = 0;
	level.numSpawnVarChars = 0;

	// parse the opening brace
	if ( !trap_GetEntityToken( com_token, sizeof( com_token ) ) ) {
		// end of spawn string
		return qfalse;
	}
	if ( com_token[0] != '{' ) {
		G_Error( "G_ParseSpawnVars: found %s when expecting {",com_token );
	}

	// go through all the key / value pairs
	while ( 1 ) {	
		// parse key
		if ( !trap_GetEntityToken( keyname, sizeof( keyname ) ) ) {
			G_Error( "G_ParseSpawnVars: EOF without closing brace" );
		}

		if ( keyname[0] == '}' ) {
			break;
		}
		
		// parse value	
		if ( !trap_GetEntityToken( com_token, sizeof( com_token ) ) ) {
			G_Error( "G_ParseSpawnVars: EOF without closing brace" );
		}

		if ( com_token[0] == '}' ) {
			G_Error( "G_ParseSpawnVars: closing brace without data" );
		}
		if ( level.numSpawnVars == MAX_SPAWN_VARS ) {
			G_Error( "G_ParseSpawnVars: MAX_SPAWN_VARS" );
		}
		level.spawnVars[ level.numSpawnVars ][0] = G_AddSpawnVarToken( keyname );
		level.spawnVars[ level.numSpawnVars ][1] = G_AddSpawnVarToken( com_token );
		level.numSpawnVars++;
	}

	return qtrue;
}



static qboolean G_BpdFileExists( const char *path ) {
	fileHandle_t f;
	int len = trap_FS_FOpenFile( path, &f, FS_READ );

	if ( f ) {
		trap_FS_FCloseFile( f );
	}
	return len > 0 ? qtrue : qfalse;
}

void LoadBezierPathFile_Think(gentity_t *ent) {
	char			serverinfo[MAX_INFO_STRING];
	char			basemap[MAX_QPATH];
	const char		*mapname;
	char			mapname_copy[MAX_QPATH];
	char			lengthPath[MAX_QPATH];
	char			genericPath[MAX_QPATH];
	qboolean		hasLengthPath, hasGenericPath, validLengthPath;
	const char		*path = NULL;

	trap_GetServerinfo( serverinfo, sizeof(serverinfo) );
	mapname = Info_ValueForKey( serverinfo, "mapname" );
	Q_strncpyz(mapname_copy, mapname, sizeof(mapname_copy));
	COM_StripExtension(COM_SkipPath(mapname_copy), basemap, sizeof(basemap));

	/* maps/<map>_tl<n>.bpd for the active length wins; maps/<map>.bpd is only
	   valid when every checkpoint is shared by all lengths (bg_bpd_path.h). */
	level.bpdPath[0] = '\0';
	validLengthPath = BG_BpdLengthPath( lengthPath, sizeof( lengthPath ), basemap, g_trackLength.integer );
	hasLengthPath = validLengthPath && G_BpdFileExists( lengthPath );
	hasGenericPath = BG_BpdGenericPath( genericPath, sizeof( genericPath ), basemap )
		&& G_BpdFileExists( genericPath );
	switch ( BG_BpdSelectSource( hasLengthPath, hasGenericPath, level.trackHasLengthVariants ) ) {
	case BPD_SOURCE_LENGTH:
		path = lengthPath;
		break;
	case BPD_SOURCE_GENERIC:
		path = genericPath;
		break;
	default:
		if ( hasGenericPath ) {
			G_Printf( "[BPD] %s ignored: this map has track length variants and needs %s\n",
				genericPath, validLengthPath ? lengthPath : "a BPD per track length" );
		} else if ( level.trackHasLengthVariants && validLengthPath ) {
			G_Printf( "[BPD] no Bezier path for this track length (%s)\n", lengthPath );
		} else {
			G_Printf( "[BPD] no Bezier path file for this map\n" );
		}
		break;
	}
	if ( path && loadBezierPathFile( (char *)path ) ) {
		Q_strncpyz( level.bpdPath, path, sizeof( level.bpdPath ) );
	}
	/* The checkpoint setup thinks run at 100 ms. Build both consumers only
	   after those entities have their final checkpoint order and BPD handles. */
	G_RaceRoute_Reset();
	G_RallyIntroRoute_Init();

	G_FreeEntity(ent);
}

// Q3Rally Code Start - KOTH
/*QUAKED trigger_koth_hill (.5 .5 .5) ?
Marks the King of the Hill control zone.
Place a brush entity covering the hill area.
KOTH_Think() detects player presence via bounding box overlap.
"indicatorHeight" vertical offset above hill top for HUD/world indicator origin (default 24)
*/
void SP_trigger_koth_hill( gentity_t *ent ) {
	if ( g_gametype.integer != GT_KOTH ) {
		G_FreeEntity( ent );
		return;
	}

	// SetBrushModel first, then override contents (SetBrushModel overwrites r.contents)
	trap_SetBrushModel( ent, ent->model );
	ent->r.contents = CONTENTS_TRIGGER;	// passthrough volume, not solid
	ent->r.svFlags = SVF_NOCLIENT;		// invisible to clients, no physical collision

	// mapper-configurable vertical indicator offset above hill top
	if ( !G_SpawnFloat( "indicatorHeight", "24", &ent->speed ) ) {
		ent->speed = 24.0f;
	}
	trap_LinkEntity( ent );

	G_Printf( "^2KOTH: trigger_koth_hill spawned at (%.0f %.0f %.0f), indicatorHeight=%.1f\n",
		ent->s.origin[0], ent->s.origin[1], ent->s.origin[2], ent->speed );
}
// Q3Rally Code END - KOTH

/*QUAKED worldspawn (0 0 0) ?

Every map should have exactly one worldspawn.
"music"		music wav file
"gravity"	800 is default gravity
"message"	Text to print during connection process
*/
void SP_worldspawn( void ) {
	char	*s;
// STONELANCE
	char	*pstr;
	char	image[MAX_QPATH];
	int		allowTrack[3];
	gentity_t *thinker;
// END

	G_SpawnString( "classname", "", &s );
	if ( Q_stricmp( s, "worldspawn" ) ) {
		G_Error( "SP_worldspawn: The first entity isn't 'worldspawn'" );
	}

	// make some data visible to connecting client
	trap_SetConfigstring( CS_GAME_VERSION, GAME_VERSION );

	trap_SetConfigstring( CS_LEVEL_START_TIME, va("%i", level.startTime ) );

	G_SpawnString( "music", "", &s );
	trap_SetConfigstring( CS_MUSIC, s );

	G_SpawnString( "message", "", &s );
	trap_SetConfigstring( CS_MESSAGE, s );				// map specific message

	G_WeatherReadMap();		// Q3Rally: weather, weatherChance, weatherCycle, weatherStrength
	G_Tutorial_ReadMap();	// Q3Rally: "tutorial" "1"

	trap_SetConfigstring( CS_MOTD, g_motd.string );		// message of the day

// STONELANCE
//	G_SpawnString( "gravity", "800", &s );
	G_SpawnString( "gravity", "1400", &s );
// END
	trap_Cvar_Set( "g_gravity", s );

	G_SpawnString( "enableDust", "0", &s );
	trap_Cvar_Set( "g_enableDust", s );
    
    G_SpawnString( "enableSnow", "0", &s );
    trap_Cvar_Set( "g_enableSnow", s );
    
	G_SpawnString( "enableBreath", "0", &s );
	trap_Cvar_Set( "g_enableBreath", s );

// STONELANCE
	if ( isRallyRace() ){
		G_SpawnString( "allowShortTrack", "1", &s );
		allowTrack[0] = atoi(s);
		G_SpawnString( "allowMediumTrack", "1", &s );
		allowTrack[1] = atoi(s);
		G_SpawnString( "allowLongTrack", "1", &s );
		allowTrack[2] = atoi(s);

		if ( !allowTrack[0] && !allowTrack[1] && !allowTrack[2] )
			G_Error( "This race map does not support any length of track." );

		if ( g_trackLength.integer < 0 || g_trackLength.integer > 2 )
			g_trackLength.integer = 0;

		while ( !allowTrack[ g_trackLength.integer ] ){
			g_trackLength.integer = (g_trackLength.integer + 1) % 3;
		}

		trap_Cvar_Set( "g_trackLength", va( "%i", g_trackLength.integer ) );
	}

	G_SpawnString( "reflectionImage", "/textures/reflect/chrometest2", &s );

	Q_strncpyz(image, s, sizeof(image));
	pstr = strchr(image, '.');
	if (pstr)
		*pstr = '\0';
	Q_strcat(image, sizeof(image), ".jpg");

	trap_SetConfigstring( CS_REFLECTION_IMAGE, image );

	// allow the track to be raced in reverse
	G_SpawnString( "reversable", "0", &s );
	level.trackIsReversable = atoi(s);
// END

	g_entities[ENTITYNUM_WORLD].s.number = ENTITYNUM_WORLD;
	g_entities[ENTITYNUM_WORLD].r.ownerNum = ENTITYNUM_NONE;
	g_entities[ENTITYNUM_WORLD].classname = "worldspawn";

	g_entities[ENTITYNUM_NONE].s.number = ENTITYNUM_NONE;
	g_entities[ENTITYNUM_NONE].r.ownerNum = ENTITYNUM_NONE;
	g_entities[ENTITYNUM_NONE].classname = "nothing";

	// see if we want a warmup time
	trap_SetConfigstring( CS_WARMUP, "" );
	if ( g_restarted.integer ) {
		trap_Cvar_Set( "g_restarted", "0" );
		level.warmupTime = 0;
	} else if ( g_doWarmup.integer ) { // Turn it on
		level.warmupTime = -1;
		trap_SetConfigstring( CS_WARMUP, va("%i", level.warmupTime) );
		G_LogPrintf( "Warmup:\n" );
	}

// STONELANCE
	if (isRallyRace() || g_gametype.integer == GT_DERBY || g_gametype.integer == GT_LCS || g_gametype.integer == GT_SINGLE_PLAYER){
		CreateRallyStarter();

		thinker = G_Spawn();
		thinker->think = LoadBezierPathFile_Think;
		thinker->nextthink = level.time + (FRAMETIME * 10);
	}
// END
}


/*
================
G_ValidateSigils
================
*/
void G_ValidateSigils( void )
  {
      gentity_t       *it_ent;
      
      it_ent = G_Spawn();
      it_ent->think = ValidateSigilsInMap;
      it_ent->nextthink = level.time + 500;
  }

/*
===========================================================================
G_SpawnEntitiesFromString

Parses textual entity definitions out of an entstring and spawns gentities.
===========================================================================
*/
void G_SpawnEntitiesFromString( void ) {
	// allow calls to G_Spawn*()
	level.spawning = qtrue;
	level.numSpawnVars = 0;
	G_ResetBotPathNodeSpawns();

	// the worldspawn is not an actual entity, but it still
	// has a "spawn" function to perform any global setup
	// needed by a level (setting configstrings or cvars, etc)
	if ( !G_ParseSpawnVars() ) {
		G_Error( "SpawnEntities: no entities" );
	}
	SP_worldspawn();

	// parse ents
	while( G_ParseSpawnVars() ) {
		G_SpawnGEntityFromSpawnVars();
	}	

	G_BuildBotPathRoutesFromSpawnNodes();

// make sure Domination maps have a 3rd sigil
if (g_gametype.integer == GT_DOMINATION)
    G_ValidateSigils();
    
    
	level.spawning = qfalse;			// any future calls to G_Spawn*() will be errors
}
