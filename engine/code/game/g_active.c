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

#include "g_local.h"
#include "g_profile.h"


// STONELANCE
/*
=================
Com_LogPrintf

Print to the logfile
=================
*/
static __attribute__ ((format (printf, 1, 2))) void QDECL Com_LogPrintf( const char *fmt, ... ) {
	va_list			argptr;
	char			string[1024];
	fileHandle_t	logFile;

	trap_FS_FOpenFile( "g_physics.log", &logFile, FS_APPEND );

	va_start( argptr, fmt );
	Q_vsnprintf (string, sizeof(string), fmt, argptr);
	va_end( argptr );

	trap_FS_Write( string, strlen( string ), logFile );

	trap_FS_FCloseFile( logFile );
}

static void G_UpdateCarCollisionBounds( gentity_t *ent ) {
	carBody_t *body;
	vec3_t halfExtents, center, origin;
	float frontOffset, worldExtent;
	int axis;

	if ( !ent || !ent->client )
		return;
	body = &ent->client->car.sBody;
	if ( VectorLengthSquared( body->forward ) < 0.5f ||
		VectorLengthSquared( body->right ) < 0.5f ||
		VectorLengthSquared( body->up ) < 0.5f )
		return;
	for ( axis = 0; axis < 3; axis++ ) {
		halfExtents[axis] = body->collisionHalfExtents[axis];
		if ( halfExtents[axis] <= 0.0f ) {
			VectorSet( halfExtents, CAR_LENGTH * 0.5f,
				CAR_WIDTH * 0.5f, CAR_HEIGHT * 0.5f );
			VectorClear( body->collisionCenterOffset );
			break;
		}
	}

	VectorCopy( body->r, center );
	VectorMA( center, body->collisionCenterOffset[0], body->forward, center );
	VectorMA( center, -body->collisionCenterOffset[1], body->right, center );
	VectorMA( center, body->collisionCenterOffset[2], body->up, center );
	frontOffset = halfExtents[0] - halfExtents[1];

	for ( axis = 0; axis < 3; axis++ ) {
		worldExtent = halfExtents[0] * fabs( body->forward[axis] ) +
			halfExtents[1] * fabs( body->right[axis] ) +
			halfExtents[2] * fabs( body->up[axis] );
		ent->r.mins[axis] = center[axis] - ent->r.currentOrigin[axis] -
			worldExtent;
		ent->r.maxs[axis] = center[axis] - ent->r.currentOrigin[axis] +
			worldExtent;
	}

	if ( ent->frontBounds && ent->frontBounds->inuse ) {
		VectorSet( ent->frontBounds->r.mins,
			-halfExtents[1], -halfExtents[1], -halfExtents[2] );
		VectorSet( ent->frontBounds->r.maxs,
			halfExtents[1], halfExtents[1], halfExtents[2] );
		VectorMA( center, frontOffset, body->forward, origin );
		G_SetOrigin( ent->frontBounds, origin );
		trap_LinkEntity( ent->frontBounds );
	}

	if ( ent->rearBounds && ent->rearBounds->inuse ) {
		VectorSet( ent->rearBounds->r.mins,
			-halfExtents[1], -halfExtents[1], -halfExtents[2] );
		VectorSet( ent->rearBounds->r.maxs,
			halfExtents[1], halfExtents[1], halfExtents[2] );
		VectorMA( center, -frontOffset, body->forward, origin );
		G_SetOrigin( ent->rearBounds, origin );
		trap_LinkEntity( ent->rearBounds );
	}
}

/*
================================================================================
G_DebugDynamics
================================================================================
*/
void G_DebugDynamics( carBody_t *body, carPoint_t *points, int i ){
	Com_LogPrintf("\n");
	Com_LogPrintf("PM_DebugDynamics: point ORIGIN - %.3f, %.3f, %.3f\n", points[i].r[0], points[i].r[1], points[i].r[2]);
	Com_LogPrintf("PM_DebugDynamics: point VELOCITY - %.3f, %.3f, %.3f\n", points[i].v[0], points[i].v[1], points[i].v[2]);

	Com_LogPrintf("PM_DebugDynamics: point ONGROUND - %i\n", points[i].onGround);
	Com_LogPrintf("PM_DebugDynamics: point NORMAL 1- %.3f, %.3f, %.3f\n", points[i].normals[0][0], points[i].normals[0][1], points[i].normals[0][2]);
	Com_LogPrintf("PM_DebugDynamics: point NORMAL 2- %.3f, %.3f, %.3f\n", points[i].normals[1][0], points[i].normals[1][1], points[i].normals[1][2]);
	Com_LogPrintf("PM_DebugDynamics: point NORMAL 3- %.3f, %.3f, %.3f\n", points[i].normals[2][0], points[i].normals[2][1], points[i].normals[2][2]);
//	Com_LogPrintf("PM_DebugDynamics: point MASS - %.3f\n", points[pm->pDebug-1].mass);

	Com_LogPrintf("PM_DebugDynamics: body ORIGIN - %.3f, %.3f, %.3f\n", body->r[0], body->r[1], body->r[2]);
	Com_LogPrintf("PM_DebugDynamics: body VELOCITY - %.3f, %.3f, %.3f\n", body->v[0], body->v[1], body->v[2]);
	Com_LogPrintf("PM_DebugDynamics: body ANG VELOCITY - %.3f, %.3f, %.3f\n", body->w[0], body->w[1], body->w[2]);

//	Com_LogPrintf("PM_DebugDynamics: body COM - %.3f, %.3f, %.3f\n", body->CoM[0], body->CoM[1], body->CoM[2]);
//	Com_LogPrintf("PM_DebugDynamics: body MASS - %.3f\n", body->mass);

	Com_LogPrintf("Direction vectors ----------------------------------------\n");

	Com_LogPrintf("PM_DebugDynamics: body FORWARD - %.3f, %.3f, %.3f\n", body->forward[0], body->forward[1], body->forward[2]);
	Com_LogPrintf("PM_DebugDynamics: body RIGHT - %.3f, %.3f, %.3f\n", body->right[0], body->right[1], body->right[2]);
	Com_LogPrintf("PM_DebugDynamics: body UP - %.3f, %.3f, %.3f\n", body->up[0], body->up[1], body->up[2]);
	Com_LogPrintf("\n");
}


/*
================================================================================
G_DebugForces
================================================================================
*/
void G_DebugForces( carBody_t *body, carPoint_t *points, int i ){
	Com_LogPrintf("\n");
	Com_LogPrintf("PM_DebugForces: point GRAVITY - %.3f, %.3f, %.3f\n", points[i].forces[GRAVITY][0], points[i].forces[GRAVITY][1], points[i].forces[GRAVITY][2]);
	Com_LogPrintf("PM_DebugForces: point NORMAL - %.3f, %.3f, %.3f\n", points[i].forces[NORMAL][0], points[i].forces[NORMAL][1], points[i].forces[NORMAL][2]);
	Com_LogPrintf("PM_DebugForces: point SHOCK - %.3f, %.3f, %.3f\n", points[i].forces[SHOCK][0], points[i].forces[SHOCK][1], points[i].forces[SHOCK][2]);
	Com_LogPrintf("PM_DebugForces: point SPRING - %.3f, %.3f, %.3f\n", points[i].forces[SPRING][0], points[i].forces[SPRING][1], points[i].forces[SPRING][2]);
	Com_LogPrintf("PM_DebugForces: point SWAY_BAR - %.3f, %.3f, %.3f\n", points[i].forces[SWAY_BAR][0], points[i].forces[SWAY_BAR][1], points[i].forces[SWAY_BAR][2]);
	Com_LogPrintf("PM_DebugForces: point ROAD - %.3f, %.3f, %.3f\n", points[i].forces[ROAD][0], points[i].forces[ROAD][1], points[i].forces[ROAD][2]);
	Com_LogPrintf("PM_DebugForces: point INTERNAL - %.3f, %.3f, %.3f\n", points[i].forces[INTERNAL][0], points[i].forces[INTERNAL][1], points[i].forces[INTERNAL][2]);
	Com_LogPrintf("PM_DebugForces: point AIR_FRICTION - %.3f, %.3f, %.3f\n", points[i].forces[AIR_FRICTION][0], points[i].forces[AIR_FRICTION][1], points[i].forces[AIR_FRICTION][2]);

	Com_LogPrintf("PM_DebugForces: point NETFORCE - %.3f, %.3f, %.3f\n", points[i].netForce[0], points[i].netForce[1], points[i].netForce[2]);

	Com_LogPrintf("PM_DebugForces: point fluidDensity - %.6f\n", points[i].fluidDensity);

	Com_LogPrintf("PM_DebugForces: body netForce - %.3f, %.3f, %.3f\n", body->netForce[0], body->netForce[1], body->netForce[2]);
	Com_LogPrintf("PM_DebugForces: body netMoment - %.3f, %.3f, %.3f\n", body->netMoment[0], body->netMoment[1], body->netMoment[2]);
	Com_LogPrintf("\n");
}
// END

/*
===============
G_DamageFeedback

Called just before a snapshot is sent to the given player.
Totals up all damage and generates both the player_state_t
damage values to that client for pain blends and kicks, and
global pain sound events for all clients.
===============
*/
void P_DamageFeedback( gentity_t *player ) {
	gclient_t	*client;
	float	count;
    vec3_t	angles;
// STONELANCE
//	vec3_t	angles;
// END

	client = player->client;
	if ( client->ps.pm_type == PM_DEAD && g_gametype.integer != GT_DERBY ) {
		return;
	}

	// total points of damage shot at the player this frame
	count = client->damage_blood + client->damage_armor;
	if ( count == 0 ) {
		client->derbyDamageZone = CAR_HIT_ZONE_NONE;
		client->derbyDamageZoneDamage = 0;
		return;		// didn't take any damage
	}

	if ( count > 255 ) {
		count = 255;
	}

	/* Derby's cgame uses the damage event for its hit flash and zone marker.
	   Send the actual source direction so impacts can be mapped to the correct
	   vehicle side without guessing from the car's current motion. */
	if ( g_gametype.integer == GT_DERBY ) {
		client->ps.damageZone = client->derbyDamageZone;
		if ( client->damage_fromWorld ) {
			client->ps.damagePitch = 255;
			client->ps.damageYaw = 255;
		} else {
			vectoangles( client->damage_from, angles );
			client->ps.damagePitch = (int)( angles[PITCH] / 360.0f * 256.0f );
			client->ps.damageYaw = (int)( angles[YAW] / 360.0f * 256.0f );
		}
		client->damage_fromWorld = qfalse;
		client->ps.damageCount = (int)count;
		client->ps.damageEvent++;
	}
	client->derbyDamageZone = CAR_HIT_ZONE_NONE;
	client->derbyDamageZoneDamage = 0;

	// send the information to the client

	// world damage (falling, slime, etc) uses a special code
	// to make the blend blob centered instead of positional
// STONELANCE
/*
	if ( client->damage_fromWorld ) {
		client->ps.damagePitch = 255;
		client->ps.damageYaw = 255;

		client->damage_fromWorld = qfalse;
	} else {
		vectoangles( client->damage_from, angles );
		client->ps.damagePitch = angles[PITCH]/360.0 * 256;
		client->ps.damageYaw = angles[YAW]/360.0 * 256;
	}
*/
// END

	// play an appropriate pain sound
	if ( client->ps.pm_type != PM_DEAD &&
	     (level.time > player->pain_debounce_time) && !(player->flags & FL_GODMODE) ) {
		player->pain_debounce_time = level.time + 700;
		G_AddEvent( player, EV_PAIN, player->health );
// STONELANCE
//		client->ps.damageEvent++;
// END
	}

// STONELANCE
//	client->ps.damageCount = count;
// END

	//
	// clear totals
	//
	client->damage_blood = 0;
	client->damage_armor = 0;
	client->damage_knockback = 0;
}



/*
=============
P_WorldEffects

Check for lava / slime contents and drowning
=============
*/
void P_WorldEffects( gentity_t *ent ) {
	qboolean	envirosuit;
	int			waterlevel;

	if ( ent->client->noclip ) {
		ent->client->airOutTime = level.time + 12000;	// don't need air
		return;
	}

	waterlevel = ent->waterlevel;

	envirosuit = ent->client->ps.powerups[PW_BATTLESUIT] > level.time;

	//
	// check for drowning
	//
	if ( waterlevel == 3 ) {
		// envirosuit give air
// STONELANCE envirosuit doesnt help a car
/*
		if ( envirosuit ) {
			ent->client->airOutTime = level.time + 10000;
		}
*/
// END

		// if out of air, start drowning
		if ( ent->client->airOutTime < level.time) {
			// drown!
// STONELANCE - damage a lot fast for a car
//			ent->client->airOutTime += 1000;
			ent->client->airOutTime += 200;
// END
			if ( ent->health > 0 ) {
				// take more damage the longer underwater
				ent->damage += 2;
				if (ent->damage > 15)
					ent->damage = 15;

				// don't play a normal pain sound
				ent->pain_debounce_time = level.time + 200;

				G_Damage (ent, NULL, NULL, NULL, NULL, 
					ent->damage, DAMAGE_NO_ARMOR, MOD_WATER);
			}
		}
	} else {
// STONELANCE
//		ent->client->airOutTime = level.time + 12000;
		ent->client->airOutTime = level.time + 200;
		ent->damage = 2;
// END
	}

	//
	// check for sizzle damage (move to pmove?)
	//
	if (waterlevel && 
		(ent->watertype&(CONTENTS_LAVA|CONTENTS_SLIME)) ) {
		if (ent->health > 0
			&& ent->pain_debounce_time <= level.time	) {

			if ( envirosuit ) {
				G_AddEvent( ent, EV_POWERUP_BATTLESUIT, 0 );
			} else {
				if (ent->watertype & CONTENTS_LAVA) {
					G_Damage (ent, NULL, NULL, NULL, NULL, 
						30*waterlevel, 0, MOD_LAVA);
				}

				if (ent->watertype & CONTENTS_SLIME) {
					G_Damage (ent, NULL, NULL, NULL, NULL, 
						10*waterlevel, 0, MOD_SLIME);
				}
			}
		}
	}
}



/*
===============
G_SetClientSound
===============
*/
void G_SetClientSound( gentity_t *ent ) {
#ifdef MISSIONPACK
	if( ent->s.eFlags & EF_TICKING ) {
		ent->client->ps.loopSound = G_SoundIndex( "sound/weapons/proxmine/wstbtick.wav");
	}
	else
#endif
	if (ent->waterlevel && (ent->watertype&(CONTENTS_LAVA|CONTENTS_SLIME)) ) {
		ent->client->ps.loopSound = level.snd_fry;
	} else {
		ent->client->ps.loopSound = 0;
	}
}



//==============================================================

/*
==============
ClientImpacts
==============
*/
void ClientImpacts( gentity_t *ent, pmove_t *pm ) {
	int		i, j;
	trace_t	trace;
	gentity_t	*other;

	memset( &trace, 0, sizeof( trace ) );
	for (i=0 ; i<pm->numtouch ; i++) {
		for (j=0 ; j<i ; j++) {
			if (pm->touchents[j] == pm->touchents[i] ) {
				break;
			}
		}
		if (j != i) {
			continue;	// duplicated
		}
		other = &g_entities[ pm->touchents[i] ];

// STONELANCE
		if ( other->s.eType == ET_SCRIPTED &&
			VectorLengthSquared( pm->touchNormal[i] ) > 0.0001f ) {
			/* The trace plane points from the prop toward the car; scripted
			 * object impulses need the opposite direction, into the prop. */
			VectorScale( pm->touchNormal[i], -1.0f, trace.plane.normal );
		} else {
			VectorSubtract( other->s.origin, pm->touchPos[i], trace.plane.normal );
		}
		VectorNormalize( trace.plane.normal );
		VectorCopy(pm->touchPos[i], trace.endpos);
// END

		if ( ( ent->r.svFlags & SVF_BOT ) && ( ent->touch ) ) {
			ent->touch( ent, other, &trace );
		}

		if ( !other->touch ) {
			continue;
		}

		if ( other->s.eType == ET_SCRIPTED ) {
			G_ScriptedObject_TouchWithVelocity( other, ent, &trace, pm->touchVelocity[i] );
		} else {
			other->touch( other, ent, &trace );
		}
	}

}

/*
int entitiesInTracedBox( const vec3_t mins, const vec3_t maxs, const vec3_t start, const vec3_t end, int *list, int maxcount )
{
	int			num;
	int			ents[MAX_GENTITIES];
	int			numInMovingBox;
	vec3_t		curMins;
	vec3_t		curMaxs;

	vecCopy( mins, curMins );
	vecCopy( maxs, curMaxs );

	num = trap_EntitiesInBox( curMins, curMaxs, ents, MAX_GENTITIES );
}
*/

/*
============
G_TouchTriggers

Find all trigger entities that ent's current position touches.
Spectators will only interact with teleporters.
============
*/
void	G_TouchTriggers( gentity_t *ent ) {
	int			i, num;
	int			touch[MAX_GENTITIES];
	gentity_t	*hit;
	trace_t		trace;
	vec3_t		mins, maxs;
	static vec3_t	range = { 40, 40, 52 };

	if ( !ent->client ) {
		return;
	}

	// dead clients don't activate triggers!
	if ( ent->client->ps.stats[STAT_HEALTH] <= 0 ) {
		return;
	}

	VectorSubtract( ent->client->ps.origin, range, mins );
	VectorAdd( ent->client->ps.origin, range, maxs );

// STONELANCE
	AddPointToBounds( ent->client->car.tBody.r, mins, maxs );
// END

	num = trap_EntitiesInBox( mins, maxs, touch, MAX_GENTITIES );

	// can't use ent->absmin, because that has a one unit pad
	VectorAdd( ent->client->ps.origin, ent->r.mins, mins );
	VectorAdd( ent->client->ps.origin, ent->r.maxs, maxs );

	for ( i=0 ; i<num ; i++ ) {
		hit = &g_entities[touch[i]];

		if ( !hit->touch && !ent->touch ) {
			continue;
		}
		if ( !( hit->r.contents & CONTENTS_TRIGGER ) ) {
			continue;
		}

		// ignore most entities if a spectator
// STONELANCE
//		if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR
			|| isRaceObserver( ent->s.number ) ) {
// END
			if ( hit->s.eType != ET_TELEPORT_TRIGGER &&
				// this is ugly but adding a new ET_? type will
				// most likely cause network incompatibilities
				hit->touch != Touch_DoorTrigger) {
				continue;
			}
		}

		// use separate code for determining if an item is picked up
		// so you don't have to actually contact its bounding box
		if ( hit->s.eType == ET_ITEM ) {
			if ( !BG_PlayerTouchesItem( &ent->client->ps, &hit->s, level.time ) ) {
				continue;
			}
		} else {
			if ( !trap_EntityContact( mins, maxs, hit ) ) {
				continue;
			}
		}

		memset( &trace, 0, sizeof(trace) );

		if ( hit->touch ) {
			hit->touch (hit, ent, &trace);
		}

		if ( ( ent->r.svFlags & SVF_BOT ) && ( ent->touch ) ) {
			ent->touch( ent, hit, &trace );
		}
	}

	// if we didn't touch a jump pad this pmove frame
	if ( ent->client->ps.jumppad_frame != ent->client->ps.pmove_framecount ) {
		ent->client->ps.jumppad_frame = 0;
		ent->client->ps.jumppad_ent = 0;
	}
}


static qboolean G_IsIntroCamActive( void ) {
	return ( level.raceState == RACE_STATE_INTRO_CAM && level.raceIntroEndTime > level.time );
}

static qboolean G_IsIntroCamPendingHandover( void ) {
	return ( level.raceState == RACE_STATE_INTRO_CAM && level.raceIntroEndTime > 0 );
}

static qboolean G_BlockSpectatorButtonsDuringIntro( gentity_t *ent ) {
	if ( !ent || !ent->client || level.raceState != RACE_STATE_INTRO_CAM ) {
		return qfalse;
	}

	if ( ent->updateTime <= level.time ) {
		trap_SendServerCommand( ent - g_entities, "print \"Track preview active\n\"" );
		ent->updateTime = level.time + 1000;
	}

	return qtrue;
}

static qboolean G_ClientShouldUseIntroCam( gentity_t *ent ) {
	if ( !ent || !ent->client || !G_IsIntroCamPendingHandover() ) {
		return qfalse;
	}

	// Keep bots/AI out of intro camera flow so their vehicle logic remains deterministic.
	if ( ent->r.svFlags & SVF_BOT ) {
		return qfalse;
	}

	if ( isRaceObserver( ent->s.number ) || ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
		return qtrue;
	}

	// Optional mode: include active human players before race start.
	if ( g_rallyIntroCamClients.integer > 0 && !level.startRaceTime ) {
		return qtrue;
	}

	return qfalse;
}

static void G_ApplyIntroInputLock( gentity_t *ent, usercmd_t *ucmd ) {
	if ( !ent || !ent->client || !ucmd || !G_ClientShouldUseIntroCam( ent ) ) {
		return;
	}

	/* Fire skips this client's camera presentation only; the shared race
	 * intro/countdown remains synchronized for everyone else. */
	if ( ( ucmd->buttons & BUTTON_ATTACK ) && !ent->client->introCamSkipSent ) {
		ent->client->introCamSkipSent = qtrue;
		trap_SendServerCommand( ent - g_entities, "introCamSkip" );
	}

	ucmd->buttons &= ~( BUTTON_ATTACK | BUTTON_REARATTACK | BUTTON_USE_HOLDABLE );
	ucmd->forwardmove = 0;
	ucmd->rightmove = 0;
	ucmd->upmove = 0;
	ucmd->weapon = WP_NONE;
}

static void G_DebugIntroCamGuard( gentity_t *ent, const char *context ) {
	if ( !g_debugIntroCam.integer ) {
		return;
	}

	G_Printf( "IntroCamGuard[%s]: client=%d spectatorState=%d raceState=%d end=%d now=%d\n",
		context ? context : "unknown",
		ent ? ent->s.number : -1,
		( ent && ent->client ) ? ent->client->sess.spectatorState : -1,
		level.raceState,
		level.raceIntroEndTime,
		level.time );
}

static void G_DebugRaceStateTransition( gentity_t *ent, const char *context, int oldState, int newState ) {
	if ( !g_debugIntroCam.integer ) {
		return;
	}

	G_Printf( "RaceStateFlip[%s]: clientNum=%d sessionTeam=%d spectatorState=%d pm_flags=%d raceState=%d->%d level.time=%d raceIntroEndTime=%d\n",
		context ? context : "unknown",
		ent ? ent->s.number : -1,
		( ent && ent->client ) ? ent->client->sess.sessionTeam : -1,
		( ent && ent->client ) ? ent->client->sess.spectatorState : -1,
		( ent && ent->client ) ? ent->client->ps.pm_flags : -1,
		oldState,
		newState,
		level.time,
		level.raceIntroEndTime );
}

static void G_DebugClientRaceSnapshot( gentity_t *ent, const char *context ) {
	if ( !g_debugIntroCam.integer ) {
		return;
	}

	G_Printf( "RaceDebug[%s]: clientNum=%d sessionTeam=%d spectatorState=%d pm_flags=%d raceState=%d level.time=%d raceIntroEndTime=%d\n",
		context ? context : "unknown",
		ent ? ent->s.number : -1,
		( ent && ent->client ) ? ent->client->sess.sessionTeam : -1,
		( ent && ent->client ) ? ent->client->sess.spectatorState : -1,
		( ent && ent->client ) ? ent->client->ps.pm_flags : -1,
		level.raceState,
		level.time,
		level.raceIntroEndTime );
}

/*
=================
SpectatorThink
=================
*/
/* a driver a spectator can follow or watch: in the game, not watching himself */
static qboolean G_SpectatorTargetValid( int clientNum ) {
	if ( clientNum < 0 || clientNum >= level.maxclients ) return qfalse;
	if ( level.clients[clientNum].pers.connected != CON_CONNECTED ) return qfalse;
	if ( level.clients[clientNum].sess.sessionTeam == TEAM_SPECTATOR ) return qfalse;
	return !isRaceObserver( clientNum );
}

/*
=================
G_SpectatorAutoTarget

Whom a spectator or a driver who is out watches when nobody is picked or
the one watched drops out: `preferred` if it can be watched (the car that
put a driver out); in Hot Potato the bomb carrier; in a race the
best-placed car still running; otherwise the leader on points, the
nearest of equals. -1: nobody left to watch.
=================
*/
static int G_SpectatorAutoTarget( gentity_t *ent, int preferred ) {
	int self = ent - g_entities, i, best = -1, key, bestKey = 0;
	float d, bestDist = 0.0f;
	qboolean race = isRallyRace();

	if ( preferred != self && G_SpectatorTargetValid( preferred ) )
		return preferred;
	if ( g_gametype.integer == GT_HOTPOTATO && level.potatoCarrier != self && G_SpectatorTargetValid( level.potatoCarrier ) )
		return level.potatoCarrier;
	for ( i = 0; i < level.maxclients; i++ ) {
		if ( i == self || !G_SpectatorTargetValid( i ) )
			continue;
		if ( race ) {
			key = level.clients[i].ps.stats[STAT_POSITION];
			if ( key <= 0 ) key = 1000;	/* no place yet */
		} else {
			key = -level.clients[i].ps.persistant[PERS_SCORE];
		}
		d = Distance( ent->client->ps.origin, level.clients[i].ps.origin );
		if ( best < 0 || key < bestKey || ( key == bestKey && d < bestDist ) ) {
			best = i;
			bestKey = key;
			bestDist = d;
		}
	}
	return best;
}

/* the watching client goes over to a driver, following him */
static void G_SpectatorWatch( gentity_t *ent, int target ) {
	ent->client->sess.spectatorClient = target;
	ent->client->followBomb = ( g_gametype.integer == GT_HOTPOTATO && target == level.potatoCarrier ) ? qtrue : qfalse;
}

/*
=================
G_SpectatorInterest

The director's measure of how worth watching a car is right now:
- a crash coming: another car close and closing in;
- Hot Potato: the bomb carrier, and the cars it is about to reach;
- a race: a fight for a place (the car just ahead close), the leader a bit;
- the leader on points a little everywhere else.
=================
*/
static float G_SpectatorInterest( int c ) {
	gclient_t *cl = &level.clients[c], *o;
	vec3_t d, dv;
	float dist, closing, near = 0.0f, score = 0.0f, gap;
	int i, pos = cl->ps.stats[STAT_POSITION];
	qboolean race = isRallyRace();

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( i == c || !G_SpectatorTargetValid( i ) )
			continue;
		o = &level.clients[i];
		VectorSubtract( o->ps.origin, cl->ps.origin, d );
		dist = VectorNormalize( d );
		VectorSubtract( cl->ps.velocity, o->ps.velocity, dv );
		closing = DotProduct( dv, d );			/* > 0: getting closer */
		if ( dist < 900.0f ) {
			float f = ( 900.0f - dist ) / 900.0f * ( 1.0f + ( closing > 0.0f ? closing / 600.0f : 0.0f ) );
			if ( f > near ) near = f;
		}
		if ( race && pos > 1 && o->ps.stats[STAT_POSITION] == pos - 1 ) {
			gap = dist;
			if ( gap < 500.0f )
				score += 1.5f * ( 500.0f - gap ) / 500.0f;	/* hunting the car ahead */
		}
		if ( g_gametype.integer == GT_HOTPOTATO && i == level.potatoCarrier && dist < 700.0f )
			score += 0.8f * ( 700.0f - dist ) / 700.0f;	/* the bomb is coming */
	}
	score += near;
	if ( g_gametype.integer == GT_HOTPOTATO && c == level.potatoCarrier )
		score += 2.0f;
	if ( race ) {
		if ( pos == 1 ) score += 0.5f;
	} else if ( level.numPlayingClients > 0 && cl->ps.persistant[PERS_RANK] == 0 ) {
		score += 0.4f;
	}
	return score;
}

/*
=================
G_SpectatorDirector

The director: once a second it looks round, and cuts to a car clearly more
worth watching, though never sooner than four seconds after the last cut
(at once if the car followed is out).
=================
*/
#define DIRECTOR_HOLD		4000
#define DIRECTOR_MARGIN		0.35f
#define DIRECTOR_OUT_HOLD	3500	/* a car that was just blown up or crossed the line: watched a while longer */

static void G_SpectatorDirector( gentity_t *ent ) {
	gclient_t *client = ent->client;
	int i, best = -1, cur = client->sess.spectatorClient;
	float s, bestScore = -1.0f, curScore = -1.0f;

	if ( level.time < client->directorCheck && G_SpectatorTargetValid( cur ) )
		return;
	/* the car followed has just gone out (the bomb, a wreck, the finish): stay
	 * on it for the explosion, its wreck stays in the world until it becomes an
	 * observer (RACE_OBSERVER_DELAY) */
	if ( G_SpectatorTargetValid( cur ) && level.clients[cur].finishRaceTime &&
	     level.time - level.clients[cur].finishRaceTime < DIRECTOR_OUT_HOLD )
		return;
	client->directorCheck = level.time + 1000;
	for ( i = 0; i < level.maxclients; i++ ) {
		if ( i == ent->s.number || !G_SpectatorTargetValid( i ) )
			continue;
		s = G_SpectatorInterest( i );
		if ( i == cur ) curScore = s;
		if ( s > bestScore ) {
			bestScore = s;
			best = i;
		}
	}
	if ( best < 0 || best == cur )
		return;
	if ( curScore >= 0.0f && ( level.time - client->directorSwitch < DIRECTOR_HOLD || bestScore < curScore + DIRECTOR_MARGIN ) )
		return;
	client->sess.spectatorClient = best;
	client->followBomb = ( g_gametype.integer == GT_HOTPOTATO && best == level.potatoCarrier ) ? qtrue : qfalse;
	client->directorSwitch = level.time;
}

/*
=================
G_Spectator_BombPassed

Hot Potato's bomb cam: whoever follows the car that hands the bomb on, or
went with the bomb before, follows the new carrier (giver -1: a new bomb).
=================
*/
void G_Spectator_BombPassed( int giver, int taker ) {
	gclient_t *cl;
	int i;

	if ( !G_SpectatorTargetValid( taker ) )
		return;
	for ( i = 0; i < level.maxclients; i++ ) {
		cl = &level.clients[i];
		if ( i == taker || cl->pers.connected != CON_CONNECTED || cl->sess.spectatorState != SPECTATOR_FOLLOW )
			continue;
		if ( cl->sess.sessionTeam != TEAM_SPECTATOR && !isRaceObserver( i ) )
			continue;
		if ( ( giver >= 0 && cl->sess.spectatorClient == giver ) || cl->followBomb ) {
			cl->sess.spectatorClient = taker;
			cl->followBomb = qtrue;
		}
	}
}

void SpectatorThink( gentity_t *ent, usercmd_t *ucmd ) {
	pmove_t	pm;
	gclient_t	*client;
	int		newState;
	vec3_t	origin, angles;
	int		clientNum;

	client = ent->client;

	if ( G_ClientShouldUseIntroCam( ent ) ) {
		G_ApplyIntroInputLock( ent, ucmd );
		/*
		 * Hold spectator movement while cgame evaluates the selected Ghost
		 * route. The server leaves spectator camera state untouched.
		 */
		G_DebugIntroCamGuard( ent, "SpectatorThink early exit" );
		client->oldbuttons = client->buttons;
		client->buttons = ucmd->buttons;
		return;
	}

// STONELANCE
//	if ( client->sess.spectatorState != SPECTATOR_FOLLOW ) {
	if ( client->sess.spectatorState == SPECTATOR_FREE ) {
// END
		if ( client->noclip ) {
			client->ps.pm_type = PM_NOCLIP;
		} else {
			client->ps.pm_type = PM_SPECTATOR;
		}

// STONELANCE
//		client->ps.speed = 400;	// faster than normal
		client->ps.speed = 800;	// faster than normal
// END

		// set up for pmove
		memset (&pm, 0, sizeof(pm));
		pm.ps = &client->ps;
		pm.cmd = *ucmd;
		pm.tracemask = MASK_PLAYERSOLID & ~CONTENTS_BODY;	// spectators can fly through bodies
		pm.trace = trap_Trace;
		pm.traceWheel = trap_TraceCapsule;
		pm.pointcontents = trap_PointContents;

		// perform a pmove
		Pmove (&pm);
		// save results of pmove
		VectorCopy( client->ps.origin, ent->s.origin );

		G_TouchTriggers( ent );
		trap_UnlinkEntity( ent );
	}

// STONELANCE
	if (client->sess.spectatorState == SPECTATOR_OBSERVE)
	{
		client->ps.commandTime = ucmd->serverTime;
		UpdateObserverSpot( ent, qfalse );
	}
// END

	client->oldbuttons = client->buttons;
	client->buttons = ucmd->buttons;

	/* watching a driver: forward/back (W S, the arrows) and the alt fire
	 * button (right mouse) go to the next and the previous one, as fire
	 * does to the next; in the free camera they fly */
	if ( client->sess.spectatorState != SPECTATOR_FREE && level.raceState != RACE_STATE_INTRO_CAM ) {
		int sign = ucmd->forwardmove > 0 ? 1 : ucmd->forwardmove < 0 ? -1 : 0;

		if ( sign && sign != client->spectatorMoveSign ) {
			Cmd_FollowCycle_f( ent, sign );
			client->followBomb = qfalse;
			client->director = qfalse;	/* picked by hand */
		}
		client->spectatorMoveSign = sign;
		if ( ( client->buttons & BUTTON_ALT_ATTACK ) && !( client->oldbuttons & BUTTON_ALT_ATTACK ) ) {
			Cmd_FollowCycle_f( ent, -1 );
			client->followBomb = qfalse;
			client->director = qfalse;
		}
	} else {
		client->spectatorMoveSign = 0;
	}

	// attack button cycles through spectators
// STONELANCE
//	if ( ( client->buttons & BUTTON_ATTACK ) && ! ( client->oldbuttons & BUTTON_ATTACK ) ) {
	if ( ( client->buttons & BUTTON_ATTACK ) && ! ( client->oldbuttons & BUTTON_ATTACK ) 
		&& !(ent->r.svFlags & SVF_BOT) ) {
// END
		G_DebugClientRaceSnapshot( ent, "SpectatorThink Attack edge" );
		if ( G_BlockSpectatorButtonsDuringIntro( ent ) ) {
			return;
		}
		Cmd_FollowCycle_f( ent, 1 );
		client->followBomb = qfalse;
		client->director = qfalse;
	}

// STONELANCE
	/* the view: the rear attack button (keypad 0) or the handbrake (space,
	 * which every keyboard has) */
	if ( ( ( client->buttons & BUTTON_REARATTACK ) && !( client->oldbuttons & BUTTON_REARATTACK ) ) ||
	     ( ( client->buttons & BUTTON_HANDBRAKE ) && !( client->oldbuttons & BUTTON_HANDBRAKE ) ) ) {
		G_DebugClientRaceSnapshot( ent, "SpectatorThink RearAttack edge (before)" );
		if ( G_BlockSpectatorButtonsDuringIntro( ent ) ) {
			return;
		}
		
		/* the views in turn: chase camera -> TV cameras -> the map's track
		 * cameras -> free -> chase camera. A driver who has finished never
		 * gets the free camera (his car is still in the world). */
		if ( client->sess.spectatorState == SPECTATOR_FOLLOW && !client->tvCam ) {
			client->tvCam = qtrue;		/* still following, from the TV cameras (cg_view.c) */
			return;
		}
		client->tvCam = qfalse;
		if ( client->sess.spectatorState == SPECTATOR_FREE )
			newState = SPECTATOR_FOLLOW;
		else if ( client->sess.spectatorState == SPECTATOR_OBSERVE )
			newState = isRaceObserver( ent->s.number ) ? SPECTATOR_FOLLOW : SPECTATOR_FREE;
		else
			newState = SPECTATOR_OBSERVE;

		switch (newState){
		default:
		case SPECTATOR_FOLLOW:
			/* from the free camera: the driver followed last, or the next one */
			if ( client->sess.spectatorState == SPECTATOR_FREE ) {
				if ( !G_SpectatorTargetValid( client->sess.spectatorClient ) )
					Cmd_FollowCycle_f( ent, 1 );
				if ( !G_SpectatorTargetValid( client->sess.spectatorClient ) ) {
					client->sess.spectatorState = SPECTATOR_FREE;
					break;
				}
			}
			client->sess.spectatorState = SPECTATOR_FOLLOW;
			break;

		case SPECTATOR_FREE:
			StopFollowing( ent );
			client->ps.pm_flags &= ~PMF_OBSERVE;
			break;

		case SPECTATOR_OBSERVE:

			StopFollowing( ent );

			clientNum = ent->client->sess.spectatorClient;

			// team follow1 and team follow2 go to whatever clients are playing
			if ( clientNum == -1 ) {
				clientNum = level.follow1;
			} else if ( clientNum == -2 ) {
				clientNum = level.follow2;
			}

			if ( clientNum < 0 && !G_IsIntroCamActive() )
				Cmd_FollowCycle_f( ent, 1 );

			if ( clientNum < 0 )
				break;

			client->sess.spectatorState = SPECTATOR_OBSERVE;
//			ent->s.eType = ET_INVISIBLE;

			if ( FindBestObserverSpot(ent, &g_entities[client->sess.spectatorClient], origin, angles) )
			{
				G_SetOrigin(ent, origin);
				VectorCopy(origin, ent->client->ps.origin);
				VectorCopy(angles, ent->client->ps.viewangles);
			}
			else if ( !isRaceObserver( ent->s.number ) )
			{
				/* no track camera sees him: on to the free camera */
				StopFollowing( ent );
				client->ps.pm_flags &= ~PMF_OBSERVE;
			}
			else
				client->sess.spectatorState = SPECTATOR_FOLLOW;

			break;
		}
		G_DebugClientRaceSnapshot( ent, "SpectatorThink RearAttack edge (after)" );
	}

	if ( ( client->buttons & BUTTON_USE_HOLDABLE ) && !( client->oldbuttons & BUTTON_USE_HOLDABLE ) ) {
		G_DebugClientRaceSnapshot( ent, "SpectatorThink Use edge" );
		if ( G_BlockSpectatorButtonsDuringIntro( ent ) ) {
			return;
		}
		/* the use key (enter) hands the camera to the director, or takes it
		 * back; from the free camera it starts following */
		client->director = !client->director;
		if ( client->director ) {
			client->directorCheck = 0;
			client->directorSwitch = 0;
			if ( client->sess.spectatorState == SPECTATOR_FREE || !G_SpectatorTargetValid( client->sess.spectatorClient ) ) {
				int target = G_SpectatorAutoTarget( ent, -1 );
				if ( target >= 0 ) {
					client->sess.spectatorState = SPECTATOR_FOLLOW;
					client->ps.pm_flags &= ~PMF_OBSERVE;
					G_SpectatorWatch( ent, target );
				} else {
					client->director = qfalse;
				}
			}
		}
	}
// END
}



/*
=================
ClientInactivityTimer

Returns qfalse if the client is dropped
=================
*/
qboolean ClientInactivityTimer( gclient_t *client ) {
	if ( ! g_inactivity.integer ) {
		// give everyone some time, so if the operator sets g_inactivity during
		// gameplay, everyone isn't kicked
		client->inactivityTime = level.time + 60 * 1000;
		client->inactivityWarning = qfalse;
	} else if ( client->pers.cmd.forwardmove || 
		client->pers.cmd.rightmove || 
		client->pers.cmd.upmove ||
		(client->pers.cmd.buttons & BUTTON_ATTACK) ) {
		client->inactivityTime = level.time + g_inactivity.integer * 1000;
		client->inactivityWarning = qfalse;
	} else if ( !client->pers.localClient ) {
		if ( level.time > client->inactivityTime ) {
			trap_DropClient( client - level.clients, "Dropped due to inactivity" );
			return qfalse;
		}
		if ( level.time > client->inactivityTime - 10000 && !client->inactivityWarning ) {
			client->inactivityWarning = qtrue;
			trap_SendServerCommand( client - level.clients, "cp \"Ten seconds until inactivity drop!\n\"" );
		}
	}
	return qtrue;
}

/*
==================
ClientTimerActions

Actions that happen once a second
==================
*/
void ClientTimerActions( gentity_t *ent, int msec ) {
	gclient_t	*client;
#ifdef MISSIONPACK
	int			maxHealth;
#endif

	client = ent->client;
	client->timeResidual += msec;

	while ( client->timeResidual >= 1000 ) {
		client->timeResidual -= 1000;

		// regenerate
#ifdef MISSIONPACK
		if( bg_itemlist[client->ps.stats[STAT_PERSISTANT_POWERUP]].giTag == PW_GUARD ) {
			maxHealth = client->ps.stats[STAT_MAX_HEALTH] / 2;
		}
		else if ( client->ps.powerups[PW_REGEN] ) {
			maxHealth = client->ps.stats[STAT_MAX_HEALTH];
		}
		else {
			maxHealth = 0;
		}
		if( maxHealth ) {
			if ( ent->health < maxHealth ) {
				ent->health += 15;
				if ( ent->health > maxHealth * 1.1 ) {
					ent->health = maxHealth * 1.1;
				}
				G_AddEvent( ent, EV_POWERUP_REGEN, 0 );
			} else if ( ent->health < maxHealth * 2) {
				ent->health += 5;
				if ( ent->health > maxHealth * 2 ) {
					ent->health = maxHealth * 2;
				}
				G_AddEvent( ent, EV_POWERUP_REGEN, 0 );
			}
#else
		if ( client->ps.powerups[PW_REGEN] ) {
			if ( ent->health < client->ps.stats[STAT_MAX_HEALTH]) {
				ent->health += 15;
				if ( ent->health > client->ps.stats[STAT_MAX_HEALTH] * 1.1 ) {
					ent->health = client->ps.stats[STAT_MAX_HEALTH] * 1.1;
				}
				G_AddEvent( ent, EV_POWERUP_REGEN, 0 );
			} else if ( ent->health < client->ps.stats[STAT_MAX_HEALTH] * 2) {
				ent->health += 5;
				if ( ent->health > client->ps.stats[STAT_MAX_HEALTH] * 2 ) {
					ent->health = client->ps.stats[STAT_MAX_HEALTH] * 2;
				}
				G_AddEvent( ent, EV_POWERUP_REGEN, 0 );
			}
#endif
		} else {
			// count down health when over max
// STONELANCE
//			if ( ent->health > client->ps.stats[STAT_MAX_HEALTH] ) {
			if (((!isRallyRace() && !BG_GametypeIsLastStanding( g_gametype.integer ))
				|| level.startRaceTime) && ent->health > client->ps.stats[STAT_MAX_HEALTH]){
// END
				ent->health--;
			}
		}

		// count down armor when over max
// STONELANCE
//		if ( client->ps.stats[STAT_ARMOR] > client->ps.stats[STAT_MAX_HEALTH] ) {
		if (((!isRallyRace() && !BG_GametypeIsLastStanding( g_gametype.integer )) || level.startRaceTime)
			&& client->ps.stats[STAT_ARMOR] > client->ps.stats[STAT_MAX_HEALTH]){
// END
			client->ps.stats[STAT_ARMOR]--;
		}
	}
#ifdef MISSIONPACK
	if( bg_itemlist[client->ps.stats[STAT_PERSISTANT_POWERUP]].giTag == PW_AMMOREGEN ) {
		int w, max, inc, t, i;
    int weapList[]={WP_MACHINEGUN,WP_SHOTGUN,WP_GRENADE_LAUNCHER,WP_ROCKET_LAUNCHER,WP_LIGHTNING,WP_RAILGUN,WP_PLASMAGUN,WP_BFG,WP_NAILGUN,WP_PROX_LAUNCHER,WP_CHAINGUN,WP_FLAME_THROWER};
    int weapCount = ARRAY_LEN( weapList );
		//
    for (i = 0; i < weapCount; i++) {
		  w = weapList[i];

		  switch(w) {
			  case WP_MACHINEGUN: max = 50; inc = 4; t = 1000; break;
			  case WP_SHOTGUN: max = 10; inc = 1; t = 1500; break;
			  case WP_GRENADE_LAUNCHER: max = 10; inc = 1; t = 2000; break;
			  case WP_ROCKET_LAUNCHER: max = 10; inc = 1; t = 1750; break;
			  case WP_LIGHTNING: max = 50; inc = 5; t = 1500; break;
			  case WP_RAILGUN: max = 10; inc = 1; t = 1750; break;
			  case WP_PLASMAGUN: max = 50; inc = 5; t = 1500; break;
			  case WP_BFG: max = 10; inc = 1; t = 4000; break;
			  case WP_NAILGUN: max = 10; inc = 1; t = 1250; break;
			  case WP_PROX_LAUNCHER: max = 5; inc = 1; t = 2000; break;
			  case WP_CHAINGUN: max = 100; inc = 5; t = 1000; break;
			  case WP_FLAME_THROWER: max = 100; inc = 5; t = 1000; break;
			  default: max = 0; inc = 0; t = 1000; break;
		  }
		  client->ammoTimes[w] += msec;
		  if ( client->ps.ammo[w] >= max ) {
			  client->ammoTimes[w] = 0;
		  }
		  if ( client->ammoTimes[w] >= t ) {
			  while ( client->ammoTimes[w] >= t )
				  client->ammoTimes[w] -= t;
			  client->ps.ammo[w] += inc;
			  if ( client->ps.ammo[w] > max ) {
				  client->ps.ammo[w] = max;
			  }
		  }
    }
	}
#endif
}

/*
====================
ClientIntermissionThink
====================
*/
void ClientIntermissionThink( gclient_t *client ) {
	client->ps.eFlags &= ~EF_TALK;
	client->ps.eFlags &= ~EF_FIRING;

	// the level will exit when everyone wants to or after timeouts

	// swap and latch button actions
	client->oldbuttons = client->buttons;
	client->buttons = client->pers.cmd.buttons;
	if ( client->buttons & ( BUTTON_ATTACK | BUTTON_USE_HOLDABLE ) & ( client->oldbuttons ^ client->buttons ) ) {
		// this used to be an ^1 but once a player says ready, it should stick
		client->readyToExit = 1;
	}
}


/*
================
ClientEvents

Events will be passed on to the clients for presentation,
but any server game effects are handled here
================
*/
void ClientEvents( gentity_t *ent, int oldEventSequence );

void G_UseTrunkItem( gentity_t *ent, holdable_t tag ) {
	gclient_t *client = ent->client;
	int mask = BG_TrunkMask( client->ps.stats[STAT_HOLDABLE_ITEM] );
	int bit = BG_TrunkBit( tag );
	int oldEventSequence;

	if ( !( mask & bit ) || ent->health <= 0 || client->ps.pm_type != PM_NORMAL ||
	     client->sess.sessionTeam == TEAM_SPECTATOR || client->finishRaceTime || level.intermissiontime ) {
		return;
	}
	if ( ( isRallyRace() || BG_GametypeIsLastStanding( g_gametype.integer ) ) &&
	     ( !level.startRaceTime || level.startRaceTime > level.time ) ) {
		return;
	}
	if ( G_Autoball_CarsFrozen( level.time ) ||
	     ( tag == HI_MEDKIT && ent->health >= client->ps.stats[STAT_MAX_HEALTH] + 25 ) ) {
		return;
	}
	mask &= ~bit;
	client->ps.stats[STAT_HOLDABLE_ITEM] = mask ? TRUNK_FLAG | mask : 0;
	oldEventSequence = client->ps.eventSequence;
	BG_AddPredictableEventToPlayerstate( EV_USE_ITEM0 + tag, 0, &client->ps );
	ent->eventTime = level.time;
	ClientEvents( ent, oldEventSequence );
}

void ClientEvents( gentity_t *ent, int oldEventSequence ) {
	int		i, j;
	int		event;
	gclient_t *client;
	int		damage;
	vec3_t	origin, angles;
//	qboolean	fired;
	gitem_t *item;
	gentity_t *drop;

	client = ent->client;

	if ( oldEventSequence < client->ps.eventSequence - MAX_PS_EVENTS ) {
		oldEventSequence = client->ps.eventSequence - MAX_PS_EVENTS;
	}
	for ( i = oldEventSequence ; i < client->ps.eventSequence ; i++ ) {
		event = client->ps.events[ i & (MAX_PS_EVENTS-1) ];

		switch ( event ) {
		case EV_FALL_MEDIUM:
		case EV_FALL_FAR:
			if ( ent->s.eType != ET_PLAYER ) {
				break;		// not in the player model
			}
			if ( g_dmflags.integer & DF_NO_FALLING ) {
				break;
			}
			if ( event == EV_FALL_FAR ) {
				damage = 10;
			} else {
				damage = 5;
			}
			ent->pain_debounce_time = level.time + 200;	// no normal pain sound
			G_Damage (ent, NULL, NULL, NULL, NULL, damage, 0, MOD_FALLING);
			break;

		case EV_FIRE_WEAPON:
			FireWeapon( ent );
			break;
		case EV_ALTFIRE_WEAPON:
			FireAltWeapon( ent );
			break;
// STONELANCE
		case EV_FIRE_REARWEAPON:
			FireRearWeapon( ent );
			G_Tutorial_RearFire( ent );
			break;
// END

		case EV_USE_ITEM1:		// teleporter
			// drop flags in CTF
			item = NULL;
			j = 0;

			if ( ent->client->ps.powerups[ PW_REDFLAG ] ) {
				item = BG_FindItemForPowerup( PW_REDFLAG );
				j = PW_REDFLAG;
			} else if ( ent->client->ps.powerups[ PW_BLUEFLAG ] ) {
				item = BG_FindItemForPowerup( PW_BLUEFLAG );
				j = PW_BLUEFLAG;
			} else if ( ent->client->ps.powerups[ PW_NEUTRALFLAG ] ) {
				item = BG_FindItemForPowerup( PW_NEUTRALFLAG );
				j = PW_NEUTRALFLAG;
			// Q3Rally Code Start - CTF4: also drop green/yellow flags on teleport
			} else if ( ent->client->ps.powerups[ PW_GREENFLAG ] ) {
				item = BG_FindItemForPowerup( PW_GREENFLAG );
				j = PW_GREENFLAG;
			} else if ( ent->client->ps.powerups[ PW_YELLOWFLAG ] ) {
				item = BG_FindItemForPowerup( PW_YELLOWFLAG );
				j = PW_YELLOWFLAG;
			// Q3Rally Code END - CTF4
			}

			if ( item ) {
				drop = Drop_Item( ent, item, 0 );
				// decide how many seconds it has left
				drop->count = ( ent->client->ps.powerups[ j ] - level.time ) / 1000;
				if ( drop->count < 1 ) {
					drop->count = 1;
				}

				ent->client->ps.powerups[ j ] = 0;
			}

#ifdef MISSIONPACK
			if ( g_gametype.integer == GT_HARVESTER ) {
				if ( ent->client->ps.generic1 > 0 ) {
					if ( ent->client->sess.sessionTeam == TEAM_RED ) {
						item = BG_FindItem( "Blue Cube" );
					} else {
						item = BG_FindItem( "Red Cube" );
					}
					if ( item ) {
						for ( j = 0; j < ent->client->ps.generic1; j++ ) {
							drop = Drop_Item( ent, item, 0 );
							if ( ent->client->sess.sessionTeam == TEAM_RED ) {
								drop->spawnflags = TEAM_BLUE;
							} else {
								drop->spawnflags = TEAM_RED;
							}
						}
					}
					ent->client->ps.generic1 = 0;
				}
			}
#endif
			SelectSpawnPoint( ent->client->ps.origin, origin, angles, qfalse );
			TeleportPlayer( ent, origin, angles );
			break;

		case EV_USE_ITEM2:		// medkit
			ent->health = ent->client->ps.stats[STAT_MAX_HEALTH] + 25;

			break;

#ifdef MISSIONPACK
		case EV_USE_ITEM3:		// kamikaze
			// make sure the invulnerability is off
			ent->client->invulnerabilityTime = 0;
			// start the kamikze
			G_StartKamikaze( ent );
			break;

		case EV_USE_ITEM4:		// portal
			if( ent->client->portalID ) {
				DropPortalSource( ent );
			}
			else {
				DropPortalDestination( ent );
			}
			break;
		case EV_USE_ITEM5:		// invulnerability
			ent->client->invulnerabilityTime = level.time + 10000;
			break;
#endif

		case EV_USE_ITEM7:		      // fuel can
			ent->client->car.fuel = ent->client->car.maxFuel;
			ent->client->ps.stats[STAT_FUEL] = (int)ent->client->car.fuel;
			break;

		default:
			break;
		}
	}

}

#ifdef MISSIONPACK
/*
==============
StuckInOtherClient
==============
*/
static int StuckInOtherClient(gentity_t *ent) {
	int i;
	gentity_t	*ent2;

	ent2 = &g_entities[0];
	for ( i = 0; i < MAX_CLIENTS; i++, ent2++ ) {
		if ( ent2 == ent ) {
			continue;
		}
		if ( !ent2->inuse ) {
			continue;
		}
		if ( !ent2->client ) {
			continue;
		}
		if ( ent2->health <= 0 ) {
			continue;
		}
		//
		if (ent2->r.absmin[0] > ent->r.absmax[0])
			continue;
		if (ent2->r.absmin[1] > ent->r.absmax[1])
			continue;
		if (ent2->r.absmin[2] > ent->r.absmax[2])
			continue;
		if (ent2->r.absmax[0] < ent->r.absmin[0])
			continue;
		if (ent2->r.absmax[1] < ent->r.absmin[1])
			continue;
		if (ent2->r.absmax[2] < ent->r.absmin[2])
			continue;
		return qtrue;
	}
	return qfalse;
}
#endif

void BotTestSolid(vec3_t origin);

/*
==============
SendPendingPredictableEvents
==============
*/
void SendPendingPredictableEvents( playerState_t *ps ) {
	gentity_t *t;
	int event, seq;
	int extEvent, number;

	// if there are still events pending
	if ( ps->entityEventSequence < ps->eventSequence ) {
		// create a temporary entity for this event which is sent to everyone
		// except the client who generated the event
		seq = ps->entityEventSequence & (MAX_PS_EVENTS-1);
		event = ps->events[ seq ] | ( ( ps->entityEventSequence & 3 ) << 8 );
		// set external event to zero before calling BG_PlayerStateToEntityState
		extEvent = ps->externalEvent;
		ps->externalEvent = 0;
		// create temporary entity for event
		t = G_TempEntity( ps->origin, event );
		number = t->s.number;
		BG_PlayerStateToEntityState( ps, &t->s, qtrue );
		t->s.number = number;
		t->s.eType = ET_EVENTS + event;
		t->s.eFlags |= EF_PLAYER_EVENT;
		t->s.otherEntityNum = ps->clientNum;
		// send to everyone except the client who generated the event
		t->r.svFlags |= SVF_NOTSINGLECLIENT;
		t->r.singleClient = ps->clientNum;
		// set back external event
		ps->externalEvent = extEvent;
	}
}

/*
==============
ClientThink

This will be called once for each client frame, which will
usually be a couple times for each server frame on fast clients.

If "g_synchronousClients 1" is set, this will be called exactly
once for each server frame, which makes for smooth demo recording.
==============
*/
static const char *G_DerbyCollisionZoneName( carHitZone_t zone ) {
	switch ( zone ) {
	case CAR_HIT_ZONE_FRONT: return "front";
	case CAR_HIT_ZONE_REAR: return "rear";
	case CAR_HIT_ZONE_LEFT: return "left";
	case CAR_HIT_ZONE_RIGHT: return "right";
	case CAR_HIT_ZONE_ROOF: return "roof";
	case CAR_HIT_ZONE_UNDERBODY: return "underbody";
	default: return "unknown";
	}
}

static float G_DerbyCollisionZoneWeight( carHitZone_t zone ) {
	switch ( zone ) {
	case CAR_HIT_ZONE_FRONT:
		/* Front structures absorb a head-on hit better than the side panels. */
		return 0.65f * g_derbyCollisionFrontWeight.value;
	case CAR_HIT_ZONE_REAR:
		return 0.50f * ( g_derbyCollisionRearWeight.value / 0.35f );
	case CAR_HIT_ZONE_LEFT:
	case CAR_HIT_ZONE_RIGHT:
		/* Normalize legacy archived defaults (0.65) to the new side-hit baseline. */
		return g_derbyCollisionSideWeight.value / 0.65f;
	case CAR_HIT_ZONE_ROOF:
	case CAR_HIT_ZONE_UNDERBODY:
		return 0.75f * ( g_derbyCollisionSideWeight.value / 0.65f );
	default:
		return 1.0f;
	}
}

#define DERBY_COLLISION_DAMAGE_THRESHOLD 115.0f
#define DERBY_COLLISION_DAMAGE_DIVISOR 250.0f
#define DERBY_MAX_COLLISION_DAMAGE 15.0f

static qboolean G_DerbyRegisterImpactEvent( int client1, int client2 ) {
	int lastImpactFrame;
	qboolean isNewImpact;

	lastImpactFrame = level.vehicleCollisionImpactFrame[client1][client2];
	isNewImpact = lastImpactFrame < level.framenum - 1;
	level.vehicleCollisionImpactFrame[client1][client2] = level.framenum;
	level.vehicleCollisionImpactFrame[client2][client1] = level.framenum;
	return isNewImpact;
}

#define DERBY_HIT_SEND_MS	300

/* send the hits pending for this driver: victim, the zone of the victim's car
 * that was hit (carHitZone_t), the damage, whether a ram bonus came with it */
static void G_DerbyFlushHit( gentity_t *ent ) {
	gclient_t *cl = ent->client;
	char *cmd;
	if ( !cl || cl->derbyHitDamage <= 0 || cl->derbyHitVictim < 0 ) {
		return;
	}
	cmd = va( "derbyHit %i %i %i %i", cl->derbyHitVictim, cl->derbyHitZone, cl->derbyHitDamage, cl->derbyHitBonus );
	if ( !( ent->r.svFlags & SVF_BOT ) )
		trap_SendServerCommand( ent - g_entities, cmd );
	G_SendToFollowers( ent - g_entities, cmd );	/* who watches this driver sees his hits too */
	cl->derbyHitVictim = -1;
	cl->derbyHitDamage = 0;
	cl->derbyHitBonus = 0;
	cl->derbyHitSentTime = level.time;
}

/* a hit dealt by a ramming driver: sent now, or added to the pending one */
static void G_DerbyNoteHit( gentity_t *attacker, gentity_t *victim, int zone, int damage, qboolean bonus ) {
	gclient_t *cl = attacker->client;
	if ( !cl || damage <= 0 ) {
		return;
	}
	/* a bot's hits only for those who watch it */
	if ( ( attacker->r.svFlags & SVF_BOT ) && !G_HasFollowers( attacker->s.number ) ) {
		return;
	}
	if ( cl->derbyHitDamage > 0 && cl->derbyHitVictim != victim->s.number ) {
		G_DerbyFlushHit( attacker );
	}
	cl->derbyHitVictim = victim->s.number;
	cl->derbyHitZone = zone;
	cl->derbyHitDamage += damage;
	if ( bonus ) {
		cl->derbyHitBonus = 1;
	}
	if ( level.time - cl->derbyHitSentTime >= DERBY_HIT_SEND_MS ) {
		G_DerbyFlushHit( attacker );
	}
}

/* every frame: what waited for the interval goes out */
static void G_DerbyHitFrame( gentity_t *ent ) {
	if ( ent->client && ent->client->derbyHitDamage > 0 &&
		level.time - ent->client->derbyHitSentTime >= DERBY_HIT_SEND_MS ) {
		G_DerbyFlushHit( ent );
	}
}

/* qtrue: something was given (fuel or NOS) */
static qboolean G_DerbyAwardRamBonus( gentity_t *rammer ) {
	int turboValue, turboRemaining, turboBonus;
	float fuelBonus;
	qboolean given = qfalse;

	if ( !rammer || !rammer->client )
		return qfalse;

	fuelBonus = rammer->client->car.maxFuel *
		g_derbyHitFuelReward.value / 100.0f;
	if ( fuelBonus > 0.0f && rammer->client->car.maxFuel > 0.0f ) {
		rammer->client->car.fuel += fuelBonus;
		if ( rammer->client->car.fuel > rammer->client->car.maxFuel )
			rammer->client->car.fuel = rammer->client->car.maxFuel;
		rammer->client->ps.stats[STAT_FUEL] =
			(int)rammer->client->car.fuel;
		given = qtrue;
	}

	turboBonus = g_derbyHitNosReward.integer;
	if ( turboBonus <= 0 )
		return given;
	turboValue = rammer->client->ps.powerups[PW_TURBO];
	if ( turboValue > level.time )
		turboRemaining = turboValue - level.time;
	else if ( turboValue < 0 )
		turboRemaining = -turboValue;
	else
		turboRemaining = 0;
	turboRemaining += turboBonus;
	if ( turboRemaining > RALLY_TURBO_MAX_MSEC )
		turboRemaining = RALLY_TURBO_MAX_MSEC;
	if ( turboValue > level.time )
		rammer->client->ps.powerups[PW_TURBO] = level.time + turboRemaining;
	else
		rammer->client->ps.powerups[PW_TURBO] = -turboRemaining;
	return qtrue;
}

/* Derby damage follows the solver's actual normal impulse. Physics already
 * changed both cars' velocities, so damage must not add another knockback. */
static void G_ApplyDerbyVehicleCollisionDamage( gentity_t *self,
												 const vehicleCollisionContact_t *contact ) {
	gentity_t *other;
	float selfImpactSpeed, otherImpactSpeed;
	float selfDamage, otherDamage, damageScale;
	float selfZoneWeight, otherZoneWeight;
	int selfDamageInt, otherDamageInt;
	int selfAppliedDamage, otherAppliedDamage;
	qboolean selfBonus = qfalse, otherBonus = qfalse;
	vec3_t selfNormal, otherNormal, collisionPoint;

	if ( g_gametype.integer != GT_DERBY || !level.startRaceTime ||
		level.finishRaceTime || !self || !self->client || !contact ||
		!contact->valid || contact->otherEnt < 0 ||
		contact->otherEnt >= MAX_CLIENTS || contact->otherEnt == self->s.number ||
		contact->normalImpulse <= 0.0f || contact->normalImpulse >= 1.0e9f )
		return;

	other = &g_entities[contact->otherEnt];
	if ( !other->inuse || !other->client || !other->takedamage ||
		other->client->ps.pm_type == PM_DEAD || other->health <= 0 ||
		other->client->sess.sessionTeam == TEAM_SPECTATOR ||
		self->client->ps.pm_type == PM_DEAD || self->health <= 0 )
		return;

	/* A car can hit several opponents in one frame, so remember each pair
	 * independently rather than keeping only the most recent partner. */
	if ( level.vehicleCollisionDamageFrame[self->s.number][other->s.number] ==
		level.framenum )
		return;

	if ( self->client->car.sBody.mass <= 0.0f ||
		other->client->car.sBody.mass <= 0.0f )
		return;

	/* One event spans continuous contact. Reward only after a new impact edge,
	 * even when both drivers' Pmoves report the same pair in this frame. */
	if ( G_DerbyRegisterImpactEvent( self->s.number, other->s.number ) ) {
		if ( contact->selfWasRamming ) {
			self->client->derbyLastRamTime = level.time;
			self->client->derbyNoRamWarningSecond = -1;
			self->client->ps.stats[STAT_DERBY_NORAM] =
				g_derbyNoRamTime.integer;
			selfBonus = G_DerbyAwardRamBonus( self );
		}
		if ( contact->otherWasRamming ) {
			other->client->derbyLastRamTime = level.time;
			other->client->derbyNoRamWarningSecond = -1;
			other->client->ps.stats[STAT_DERBY_NORAM] =
				g_derbyNoRamTime.integer;
			otherBonus = G_DerbyAwardRamBonus( other );
		}
	}

	if ( g_derbyCollisionLog.integer ) {
		carBody_t *selfBody, *otherBody;

		selfBody = &self->client->car.sBody;
		otherBody = &other->client->car.sBody;
		G_Printf( "Derby collision state: %d r=(%.1f %.1f %.1f) v=(%.1f %.1f %.1f) w=(%.3f %.3f %.3f), "
			"%d r=(%.1f %.1f %.1f) v=(%.1f %.1f %.1f) w=(%.3f %.3f %.3f), "
			"impulse=%.1f point=(%.1f %.1f %.1f) normal=(%.3f %.3f %.3f)\n",
			self->s.number, selfBody->r[0], selfBody->r[1], selfBody->r[2],
			selfBody->v[0], selfBody->v[1], selfBody->v[2],
			selfBody->w[0], selfBody->w[1], selfBody->w[2],
			other->s.number, otherBody->r[0], otherBody->r[1], otherBody->r[2],
			otherBody->v[0], otherBody->v[1], otherBody->v[2],
			otherBody->w[0], otherBody->w[1], otherBody->w[2],
			contact->normalImpulse, contact->point[0], contact->point[1],
			contact->point[2], contact->normal[0], contact->normal[1],
			contact->normal[2] );
	}

	/* The per-car velocity change is impulse / mass. Only the part above the
	 * threshold causes damage. The divisor controls the damage rate, while the
	 * 15-point per-contact cap prevents an extreme solver impulse from wrecking
	 * a healthy car in one hit. */
	selfImpactSpeed = contact->normalImpulse / self->client->car.sBody.mass;
	otherImpactSpeed = contact->normalImpulse / other->client->car.sBody.mass;
	damageScale = g_derbyDamageFactor.value;
	if ( !g_derbyIgnoreDamageScale.integer )
		damageScale *= g_damageScale.value;
	if ( selfImpactSpeed <= DERBY_COLLISION_DAMAGE_THRESHOLD &&
		otherImpactSpeed <= DERBY_COLLISION_DAMAGE_THRESHOLD ) {
		if ( g_derbyCollisionLog.integer ) {
			G_Printf( "Derby collision below threshold: %d <-> %d, impulse %.1f, "
				"mass %.1f/%.1f, dV %.1f/%.1f, transfer %.2f, elasticity %.2f, "
				"threshold %.1f, factor %.2f, globalScale %.2f, ignoreGlobal %d\n",
				self->s.number, other->s.number, contact->normalImpulse,
				self->client->car.sBody.mass, other->client->car.sBody.mass,
				selfImpactSpeed, otherImpactSpeed,
				g_carImpactTransfer.value, g_carImpactElasticity.value,
				DERBY_COLLISION_DAMAGE_THRESHOLD, g_derbyDamageFactor.value,
				g_damageScale.value, g_derbyIgnoreDamageScale.integer );
		}
		return;
	}

	level.vehicleCollisionDamageFrame[self->s.number][other->s.number] =
		level.framenum;
	level.vehicleCollisionDamageFrame[other->s.number][self->s.number] =
		level.framenum;

	selfZoneWeight = G_DerbyCollisionZoneWeight( contact->selfZone );
	otherZoneWeight = G_DerbyCollisionZoneWeight( contact->otherZone );
	selfDamage = selfImpactSpeed > DERBY_COLLISION_DAMAGE_THRESHOLD
		? ( ( selfImpactSpeed - DERBY_COLLISION_DAMAGE_THRESHOLD ) /
			DERBY_COLLISION_DAMAGE_DIVISOR ) * selfZoneWeight * damageScale
		: 0.0f;
	otherDamage = otherImpactSpeed > DERBY_COLLISION_DAMAGE_THRESHOLD
		? ( ( otherImpactSpeed - DERBY_COLLISION_DAMAGE_THRESHOLD ) /
			DERBY_COLLISION_DAMAGE_DIVISOR ) * otherZoneWeight * damageScale
		: 0.0f;
	if ( selfDamage > DERBY_MAX_COLLISION_DAMAGE )
		selfDamage = DERBY_MAX_COLLISION_DAMAGE;
	if ( otherDamage > DERBY_MAX_COLLISION_DAMAGE )
		otherDamage = DERBY_MAX_COLLISION_DAMAGE;
	selfDamageInt = selfDamage >= 0.0f ? (int)( selfDamage + 0.5f ) : 0;
	otherDamageInt = otherDamage >= 0.0f ? (int)( otherDamage + 0.5f ) : 0;
	if ( selfDamageInt > 9999 ) selfDamageInt = 9999;
	if ( otherDamageInt > 9999 ) otherDamageInt = 9999;
	selfAppliedDamage = 0;
	otherAppliedDamage = 0;

	VectorCopy( contact->normal, selfNormal );
	VectorScale( selfNormal, -1.0f, otherNormal );
	VectorCopy( contact->point, collisionPoint );
	if ( selfDamageInt > 0 ) {
		int previousDamage;
		int appliedDamage;

		previousDamage = self->client->damage_blood + self->client->damage_armor;
		G_Damage( self, other, other, selfNormal, collisionPoint,
			selfDamageInt, DAMAGE_NO_KNOCKBACK, MOD_VEHICLE_COLLISION );
		appliedDamage = self->client->damage_blood + self->client->damage_armor -
			previousDamage;
		selfAppliedDamage = appliedDamage;
		if ( appliedDamage > self->client->derbyDamageZoneDamage ) {
			self->client->derbyDamageZone = contact->selfZone;
			self->client->derbyDamageZoneDamage = appliedDamage;
		}
	}
	if ( otherDamageInt > 0 ) {
		int previousDamage;
		int appliedDamage;

		previousDamage = other->client->damage_blood + other->client->damage_armor;
		G_Damage( other, self, self, otherNormal, collisionPoint,
			otherDamageInt, DAMAGE_NO_KNOCKBACK, MOD_VEHICLE_COLLISION );
		appliedDamage = other->client->damage_blood + other->client->damage_armor -
			previousDamage;
		otherAppliedDamage = appliedDamage;
		if ( appliedDamage > other->client->derbyDamageZoneDamage ) {
			other->client->derbyDamageZone = contact->otherZone;
			other->client->derbyDamageZoneDamage = appliedDamage;
		}
	}

	/* the HUD's "Rear hit on Josh": for the one who rammed */
	if ( contact->selfWasRamming ) {
		G_DerbyNoteHit( self, other, contact->otherZone, otherAppliedDamage, selfBonus );
	}
	if ( contact->otherWasRamming ) {
		G_DerbyNoteHit( other, self, contact->selfZone, selfAppliedDamage, otherBonus );
	}

	if ( g_derbyCollisionLog.integer ) {
		G_Printf( "Derby collision: %d(%s) <-> %d(%s), impulse %.1f, "
			"mass %.1f/%.1f, dV %.1f/%.1f, transfer %.2f, elasticity %.2f, "
			"weights %.2f/%.2f, threshold %.1f, factor %.2f, globalScale %.2f, "
			"ignoreGlobal %d, damage %.2f/%.2f -> %d/%d, applied %d/%d\n",
			self->s.number, G_DerbyCollisionZoneName( contact->selfZone ),
			other->s.number, G_DerbyCollisionZoneName( contact->otherZone ),
			contact->normalImpulse, self->client->car.sBody.mass,
			other->client->car.sBody.mass, selfImpactSpeed, otherImpactSpeed,
			g_carImpactTransfer.value, g_carImpactElasticity.value,
			selfZoneWeight, otherZoneWeight, DERBY_COLLISION_DAMAGE_THRESHOLD,
			g_derbyDamageFactor.value,
			g_damageScale.value, g_derbyIgnoreDamageScale.integer,
			selfDamage, otherDamage, selfDamageInt, otherDamageInt,
			selfAppliedDamage, otherAppliedDamage );
	}
}

/*
==============
Ghost Race: no collisions between drivers

In GT_GHOST every driver races the clock and a ghost, so the cars pass
through each other. Around the server Pmove of one driver the other cars
(and their front/rear bounding entities) are made non-solid; the trace code
reads r.contents at trace time, so no relink is needed. Client prediction
already ignores other cars.
==============
*/
static int      s_ghostRaceSavedContents[MAX_CLIENTS][3];
static qboolean s_ghostRaceCarsHidden;

static void G_GhostRace_HideOtherCars( gentity_t *self ) {
	int i;

	s_ghostRaceCarsHidden = qfalse;
	if ( g_gametype.integer != GT_GHOST ) {
		return;
	}
	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t *other = &g_entities[i];

		s_ghostRaceSavedContents[i][0] = -1;
		if ( other == self || !other->inuse || !other->client ) {
			continue;
		}
		s_ghostRaceSavedContents[i][0] = other->r.contents;
		s_ghostRaceSavedContents[i][1] = other->frontBounds ? other->frontBounds->r.contents : 0;
		s_ghostRaceSavedContents[i][2] = other->rearBounds ? other->rearBounds->r.contents : 0;
		other->r.contents = 0;
		if ( other->frontBounds ) {
			other->frontBounds->r.contents = 0;
		}
		if ( other->rearBounds ) {
			other->rearBounds->r.contents = 0;
		}
	}
	s_ghostRaceCarsHidden = qtrue;
}

static void G_GhostRace_RestoreOtherCars( void ) {
	int i;

	if ( !s_ghostRaceCarsHidden ) {
		return;
	}
	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t *other = &g_entities[i];

		if ( s_ghostRaceSavedContents[i][0] < 0 ) {
			continue;
		}
		other->r.contents = s_ghostRaceSavedContents[i][0];
		if ( other->frontBounds ) {
			other->frontBounds->r.contents = s_ghostRaceSavedContents[i][1];
		}
		if ( other->rearBounds ) {
			other->rearBounds->r.contents = s_ghostRaceSavedContents[i][2];
		}
	}
	s_ghostRaceCarsHidden = qfalse;
}

/*
==============
G_UpdateSlipstream

Slipstream (drafting): measure how deep this car sits in the wake of the
cars ahead and hand the result to pmove as the slipstream target. Pmove
ramps the effective value and lowers the air drag with it (bg_misc.c,
bg_wheel_forces.c). Client prediction does not know the other cars, so the
detection has to run here.

A car counts as "ahead" when it is
  - between one car length and g_slipstreamDistance in front, measured
    along our direction of travel,
  - inside a wake that widens with the distance,
  - moving in roughly the same direction and not much slower,
  - not hidden behind world geometry (no drafting through walls or across
    a hairpin).
The deepest wake wins; several cars ahead do not stack.
==============
*/
#define SLIPSTREAM_MIN_SPEED        ( 15.0f * CP_M_2_QU )   // ~54 km/h
#define SLIPSTREAM_MIN_ALIGN        0.9f                    // ~25 degrees
#define SLIPSTREAM_MIN_SPEED_RATIO  0.6f
#define SLIPSTREAM_BASE_WIDTH       ( CAR_WIDTH * 0.75f )
#define SLIPSTREAM_WIDTH_GROWTH     0.08f

static float G_SlipstreamDepth( gentity_t *ent ) {
	gclient_t	*client = ent->client;
	car_t		*self = &client->car;
	vec3_t		dir, otherDir, delta, lateral, start, end;
	float		speed, otherSpeed, along, side, width, depth, best;
	float		maxDistance;
	trace_t		tr;
	int			i;

	if ( !g_slipstream.integer || g_slipstreamStrength.value <= 0.0f ) {
		return 0.0f;
	}
	if ( !BG_GametypeIsRace( g_gametype.integer ) || g_gametype.integer == GT_GHOST ||
		g_gametype.integer == GT_DRAG ) {
		return 0.0f;
	}
	if ( client->sess.sessionTeam == TEAM_SPECTATOR || client->ps.pm_type != PM_NORMAL ||
		client->ps.stats[STAT_HEALTH] <= 0 ) {
		return 0.0f;
	}

	maxDistance = g_slipstreamDistance.value;
	if ( maxDistance <= CAR_LENGTH ) {
		return 0.0f;
	}

	speed = VectorNormalize2( self->sBody.v, dir );
	if ( speed < SLIPSTREAM_MIN_SPEED ) {
		return 0.0f;
	}

	best = 0.0f;
	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t	*other = &g_entities[i];
		car_t		*otherCar = level.cars[i];

		if ( other == ent || !other->inuse || !other->client || !otherCar || otherCar == self ) {
			continue;
		}
		if ( other->client->pers.connected != CON_CONNECTED ||
			other->client->sess.sessionTeam == TEAM_SPECTATOR ||
			other->client->ps.pm_type != PM_NORMAL ||
			other->client->ps.stats[STAT_HEALTH] <= 0 ||
			otherCar->sBody.mass <= 0.0f ) {
			continue;
		}

		otherSpeed = VectorNormalize2( otherCar->sBody.v, otherDir );
		if ( otherSpeed < SLIPSTREAM_MIN_SPEED_RATIO * speed ) {
			continue;
		}
		if ( DotProduct( dir, otherDir ) < SLIPSTREAM_MIN_ALIGN ) {
			continue;
		}

		VectorSubtract( otherCar->sBody.r, self->sBody.r, delta );
		along = DotProduct( delta, dir );
		if ( along < CAR_LENGTH || along > maxDistance ) {
			continue;
		}

		VectorMA( delta, -along, dir, lateral );
		side = VectorLength( lateral );
		width = SLIPSTREAM_BASE_WIDTH + along * SLIPSTREAM_WIDTH_GROWTH;
		if ( side >= width ) {
			continue;
		}

		depth = ( 1.0f - along / maxDistance ) * ( 1.0f - side / width );
		if ( depth <= best ) {
			continue;
		}

		// only trace for a candidate that would improve the result
		VectorCopy( self->sBody.r, start );
		VectorCopy( otherCar->sBody.r, end );
		start[2] += CAR_HEIGHT * 0.5f;
		end[2] += CAR_HEIGHT * 0.5f;
		trap_Trace( &tr, start, NULL, NULL, end, ent->s.number, MASK_SOLID );
		if ( tr.fraction < 1.0f ) {
			continue;
		}

		best = depth;
	}

	return best * g_slipstreamStrength.value;
}

void ClientThink_real( gentity_t *ent ) {
	gclient_t	*client;
	pmove_t		pm;
	int			oldEventSequence;
	int			msec;
	usercmd_t	*ucmd;
// STONELANCE
	int			i;
	int			start;
	vec3_t		oldAngles;
	int			oldTime;
// END

	client = ent->client;

	// don't think if the client is not yet connected (and thus not yet spawned in)
	if (client->pers.connected != CON_CONNECTED) {
		return;
	}
	// mark the time, so the connection sprite can be removed
	ucmd = &ent->client->pers.cmd;

	// sanity check the command time to prevent speedup cheating
	if ( ucmd->serverTime > level.time + 200 ) {
		ucmd->serverTime = level.time + 200;
//		G_Printf("serverTime <<<<<\n" );
	}
	if ( ucmd->serverTime < level.time - 1000 ) {
		ucmd->serverTime = level.time - 1000;
//		G_Printf("serverTime >>>>>\n" );
	} 

	msec = ucmd->serverTime - client->ps.commandTime;
	// following others may result in bad times, but we still want
	// to check for follow toggles
	if ( msec < 1 && client->sess.spectatorState != SPECTATOR_FOLLOW ) {
		return;
	}
	if ( msec > 200 ) {
		msec = 200;
	}

	if ( pmove_msec.integer < 8 ) {
		trap_Cvar_Set("pmove_msec", "8");
		trap_Cvar_Update(&pmove_msec);
	}
	else if (pmove_msec.integer > 33) {
		trap_Cvar_Set("pmove_msec", "33");
		trap_Cvar_Update(&pmove_msec);
	}

	if ( pmove_fixed.integer || client->pers.pmoveFixed ) {
		ucmd->serverTime = ((ucmd->serverTime + pmove_msec.integer-1) / pmove_msec.integer) * pmove_msec.integer;
		//if (ucmd->serverTime - client->ps.commandTime <= 0)
		//	return;
	}

	//
	// check for exiting intermission
	//
	if ( level.intermissiontime ) {
		ClientIntermissionThink( client );
		return;
	}

	if ( G_ClientShouldUseIntroCam( ent ) ) {
		G_ApplyIntroInputLock( ent, ucmd );
		if ( client->sess.sessionTeam != TEAM_SPECTATOR && !isRaceObserver( ent->s.number ) ) {
			client->oldbuttons = client->buttons;
			client->buttons = ucmd->buttons;
			return;
		}
	}

	// spectators don't do much
	if ( client->sess.sessionTeam == TEAM_SPECTATOR ) {
		if ( client->sess.spectatorState == SPECTATOR_SCOREBOARD ) {
			return;
		}
		SpectatorThink( ent, ucmd );
		return;
	}
// STONELANCE
	else if ( isRaceObserver( ent->s.number ) ){
		if ( client->sess.spectatorState == SPECTATOR_NOT ) {
			client->sess.spectatorState = SPECTATOR_OBSERVE;
			if ( !G_ClientShouldUseIntroCam( ent ) ) {
				UpdateObserverSpot( ent, qtrue );
			} else {
				G_DebugIntroCamGuard( ent, "ClientThink_real skip UpdateObserverSpot(qtrue)" );
			}
		}

		SpectatorThink( ent, ucmd );
		return;
	}
// END

	// check for inactivity timer, but never drop the local client of a non-dedicated server
	if ( !ClientInactivityTimer( client ) ) {
		return;
	}

	// clear the rewards if time
	if ( level.time > client->rewardTime ) {
		client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP );
	}

	if ( client->noclip ) {
		client->ps.pm_type = PM_NOCLIP;
	} else if ( client->ps.stats[STAT_HEALTH] <= 0 ) {
		client->ps.pm_type = PM_DEAD;
	} else {
		client->ps.pm_type = PM_NORMAL;
	}
	/* the tutorial: the car stands still while a station's card is up */
	if ( level.tutorial && client->pers.tutorialPauseStart ) {
		client->ps.pm_type = PM_FREEZE;
		VectorClear( client->ps.velocity );
		/* no input reaches the car; burning nitro is kept for later */
		ucmd->buttons = 0;
		ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
		if ( client->ps.powerups[PW_TURBO] > level.time )
			client->ps.powerups[PW_TURBO] = -( client->ps.powerups[PW_TURBO] - level.time );
	}

	client->ps.gravity = g_gravity.value;

	// set speed
	client->ps.speed = g_speed.value;

#ifdef MISSIONPACK
	if( bg_itemlist[client->ps.stats[STAT_PERSISTANT_POWERUP]].giTag == PW_SCOUT ) {
		client->ps.speed *= 1.5;
	}
	else
#endif
// STONELANCE - haste changes fire rate now
/*
	if ( client->ps.powerups[PW_HASTE] ) {
		client->ps.speed *= 1.3;
	}
*/
// END

	// Let go of the hook if we aren't firing
// STONELANCE - no more hook
/*
	if ( client->ps.weapon == WP_GRAPPLING_HOOK &&
		client->hook && !( ucmd->buttons & BUTTON_ATTACK ) ) {
		Weapon_HookFree(client->hook);
	}
*/

// STONELANCE
	// check for car reset
	if ( g_gametype.integer != GT_DRAG ) {
		G_ResetCar( ent );
	}

	// Autoball kick-off: hold every car on its spot until the countdown ends
	if ( g_gametype.integer == GT_AUTOBALL && G_Autoball_CarsFrozen( ucmd->serverTime ) ) {
		ucmd->buttons = BUTTON_HANDBRAKE;
		ucmd->forwardmove = 0;
		ucmd->upmove = 0;
	}

	G_DragFilterCommand( ent, ucmd );

	if (g_gametype.integer != GT_DRAG && !level.startRaceTime &&	(isRallyRace() || BG_GametypeIsLastStanding( g_gametype.integer ))){
		/* the tutorial: alone, ready at once */
		if ( level.tutorial && !ent->ready && !( ent->r.svFlags & SVF_BOT ) ) ent->ready = qtrue;
		if ( ucmd->buttons & ( BUTTON_ATTACK | BUTTON_USE_HOLDABLE ) && !ent->ready ) {
			trap_SendServerCommand( ent->s.clientNum, "cp \"Waiting for other players...\n\"");
			ent->ready = qtrue;
		}
		else if (!ent->ready && level.time < level.startTime + (g_forceEngineStart.integer * 1000) - 10000){
			if (ent->updateTime < level.time){
				trap_SendServerCommand( ent->s.clientNum, "cp \"Press FIRE or USE when ready to race.\n\"");
				ent->updateTime = level.time + 2000;
			}
		}

		ucmd->buttons = BUTTON_HANDBRAKE;
		ucmd->forwardmove = 0;
//		ucmd->rightmove = 0;
		ucmd->upmove = 0;
	}

	if ( ent->client->finishRaceTime &&	ent->client->finishRaceTime + 500 < level.time
		&& !level.intermissiontime ){

		ent->s.weapon = WP_NONE;
		ent->s.powerups = 0;
		if ( g_gametype.integer == GT_ELIMINATION &&
		     ( client->ps.eFlags & EF_NODRAW ) ) {
			ent->r.contents = 0;
		} else {
			ent->r.contents = CONTENTS_CORPSE;
		}

		ucmd->weapon = ent->s.weapon;
		ucmd->buttons = BUTTON_HANDBRAKE;
		ucmd->forwardmove = 0;
//		ucmd->rightmove = 0;
		ucmd->upmove = 0;
	}

	if ( ent->client->finishRaceTime && ent->client->finishRaceTime + RACE_OBSERVER_DELAY < level.time ){
		gentity_t	*tent;
		tent = G_TempEntity( ent->client->ps.origin, EV_PLAYER_TELEPORT_OUT );
		tent->s.clientNum = ent->s.clientNum;

		SelectSpectatorSpawnPoint ( ent->client->ps.origin, ent->client->ps.viewangles );

		VectorCopy( ent->client->ps.origin, ent->r.currentOrigin );
		VectorCopy( ent->client->ps.origin, ent->s.pos.trBase );

		VectorCopy( ent->client->ps.viewangles, ent->r.currentAngles );
		VectorCopy( ent->client->ps.viewangles, ent->s.apos.trBase );

        SetClientViewAngle(ent, ent->client->ps.viewangles);
        VectorClear(client->ps.velocity);
        VectorClear(client->ps.angularMomentum);
        client->ps.pm_type = PM_SPECTATOR;
        client->ps.pm_flags &= ~PMF_FOLLOW;
        client->ps.pm_flags |= PMF_OBSERVE;
        client->ps.eFlags ^= EF_TELEPORT_BIT;
        ent->s.eType = ET_INVISIBLE;
        ent->r.contents = 0;
        trap_UnlinkEntity(ent);
		ent->raceObserver = qtrue;

		/* out: follow someone straight away instead of looking at the own
		 * wreck (G_SpectatorAutoTarget: the car that did it, the bomb, the
		 * leader) */
		{
			int target = G_SpectatorAutoTarget( ent, client->lasthurt_client );
			if ( target >= 0 ) {
				client->sess.spectatorState = SPECTATOR_FOLLOW;
				client->ps.pm_flags &= ~PMF_OBSERVE;
				G_SpectatorWatch( ent, target );
				client->director = qtrue;	/* and the director takes over from there */
				client->directorSwitch = level.time;
				client->directorCheck = level.time + DIRECTOR_HOLD;
			}
		}

		if( ent->frontBounds )
      trap_UnlinkEntity( ent->frontBounds );
    if( ent->rearBounds )
      trap_UnlinkEntity( ent->rearBounds ); 

		if (client->carPoints[0]) trap_UnlinkEntity( client->carPoints[0] );
		if (client->carPoints[1]) trap_UnlinkEntity( client->carPoints[1] );
		if (client->carPoints[2]) trap_UnlinkEntity( client->carPoints[2] );
		if (client->carPoints[3]) trap_UnlinkEntity( client->carPoints[3] );

// STONELANCE - NULL out carPoints after unlinking so the SPECTATOR_FOLLOW
// observer copy loop in ClientEndFrame cannot memcpy into a freed/NULL entity.
// Without this, the memcpy destination is NULL causing a crash.
		client->carPoints[0] = NULL;
		client->carPoints[1] = NULL;
		client->carPoints[2] = NULL;
		client->carPoints[3] = NULL;
// END

		return;
	}
/*
	if( client->sess.sessionTeam != TEAM_SPECTATOR && ent->finishRaceTime &&
		ent->finishRaceTime + 10000 < level.time ){
		SetTeam( ent, "racerSpectator" );
	}
*/

       if (isRallyNonDMRace() || g_gametype.integer == GT_DERBY){
               ent->s.weapon = WP_NONE;
               ucmd->weapon = ent->s.weapon;
       }

// UPDATE - enable this
	// sound horn
	if ( client->sess.sessionTeam != TEAM_SPECTATOR && !level.intermissiontime &&
		ucmd->buttons & BUTTON_HORN && client->horn_sound_time < level.time){


		G_Sound(ent, CHAN_AUTO, G_SoundIndex("*horn.wav"));
		client->horn_sound_time = level.time + 100;
	}

	// use turbo
	if ((ucmd->buttons & BUTTON_TURBO) && !(client->oldbuttons & BUTTON_TURBO)
		&& client->ps.powerups[ PW_TURBO ] < 0){

		client->ps.powerups[ PW_TURBO ] = level.time + (-client->ps.powerups[ PW_TURBO ]);
	}
	else if (!(ucmd->buttons & BUTTON_TURBO) && (client->oldbuttons & BUTTON_TURBO)
		&& ent->client->ps.powerups[ PW_TURBO ] > level.time){

		client->ps.powerups[ PW_TURBO ] = -(client->ps.powerups[ PW_TURBO ] - level.time);
	}
// END

	// set up for pmove
	oldEventSequence = client->ps.eventSequence;

	memset (&pm, 0, sizeof(pm));

	// check for the hit-scan gauntlet, don't let the action
	// go through as an attack unless it actually hits something
	if ( client->ps.weapon == WP_GAUNTLET && !( ucmd->buttons & BUTTON_TALK ) &&
// STONELANCE
//		( ucmd->buttons & BUTTON_ATTACK ) && client->ps.weaponTime <= 0 ) {
		( ucmd->buttons & BUTTON_ATTACK ) && (client->ps.weaponTime & NORMAL_WEAPON_TIME_MASK) <= 0 ) {
// END
		pm.gauntletHit = CheckGauntletAttack( ent );
	}

// STONELANCE
/*
	if ( ent->flags & FL_FORCE_GESTURE ) {
		ent->flags &= ~FL_FORCE_GESTURE;
		ent->client->pers.cmd.buttons |= BUTTON_GESTURE;
	}
*/
// END

#ifdef MISSIONPACK
	// check for invulnerability expansion before doing the Pmove
	if (client->ps.powerups[PW_INVULNERABILITY] ) {
		if ( !(client->ps.pm_flags & PMF_INVULEXPAND) ) {
			vec3_t mins = { -42, -42, -42 };
			vec3_t maxs = { 42, 42, 42 };
			vec3_t oldmins, oldmaxs;

			VectorCopy (ent->r.mins, oldmins);
			VectorCopy (ent->r.maxs, oldmaxs);
			// expand
			VectorCopy (mins, ent->r.mins);
			VectorCopy (maxs, ent->r.maxs);
			trap_LinkEntity(ent);
			// check if this would get anyone stuck in this player
			if ( !StuckInOtherClient(ent) ) {
				// set flag so the expanded size will be set in PM_CheckDuck
				client->ps.pm_flags |= PMF_INVULEXPAND;
			}
			// set back
			VectorCopy (oldmins, ent->r.mins);
			VectorCopy (oldmaxs, ent->r.maxs);
			trap_LinkEntity(ent);
		}
	}
#endif

	pm.ps = &client->ps;
	pm.cmd = *ucmd;
// STONELANCE - dead cars can still hit things
/*
	if ( pm.ps->pm_type == PM_DEAD ) {
		pm.tracemask = MASK_PLAYERSOLID & ~CONTENTS_BODY;
	}
	else
*/
// END
	if ( ent->r.svFlags & SVF_BOT ) {
		pm.tracemask = MASK_PLAYERSOLID | CONTENTS_BOTCLIP;
	}
	else {
		pm.tracemask = MASK_PLAYERSOLID;
	}

	pm.trace = trap_Trace;
	pm.traceWheel = trap_TraceCapsule;
	pm.pointcontents = trap_PointContents;
	pm.frictionFunc = G_FrictionCalc;
	pm.weatherWetFunc = G_WeatherPointWet;
	pm.weatherSnowFunc = G_WeatherPointSnow;
	pm.debugLevel = g_debugMove.integer;
	pm.noFootsteps = ( g_dmflags.integer & DF_NO_FOOTSTEPS ) > 0;

	pm.pmove_fixed = pmove_fixed.integer | client->pers.pmoveFixed;
	pm.pmove_msec = pmove_msec.integer;

// STONELANCE
	// TEMP used to move car around
/*
	client->car.sBody.r[2] += 3.0f * (pm.cmd.upmove * msec / 1000.0f);
	client->car.sBody.CoM[2] += 3.0f * (pm.cmd.upmove * msec / 1000.0f);
	for (i = 0; i < 8; i++){
		client->car.sPoints[i].r[2] += 3.0f * (pm.cmd.upmove * msec / 1000.0f);
	}
*/
	// END TEMP

	// load car position etc into pmove
	level.cars[ent->s.clientNum] = &client->car;

	pm.car = &client->car;
	pm.cars = level.cars;
	pm.pDebug = ent->pDebug;
	pm.vehicleCollisionLog = g_derbyCollisionLog.integer &&
		g_gametype.integer == GT_DERBY;

	pm.controlMode = client->pers.controlMode;
	pm.manualShift = client->pers.manualShift;
	pm.transmissionMode = client->pers.transmissionMode;
	pm.dragRace = g_gametype.integer == GT_DRAG;
	pm.client = qfalse;

	if (ent->pDebug > 0){
		Com_LogPrintf("Server Time: %i\n", pm.cmd.serverTime);
		Com_LogPrintf("Source: Debug %d\n", ent->pDebug);
		G_DebugForces(&pm.car->sBody, pm.car->sPoints, ent->pDebug-1);
		G_DebugDynamics(&pm.car->sBody, pm.car->sPoints, ent->pDebug-1);
	}

	start = trap_Milliseconds();

	oldTime = client->ps.commandTime;
	VectorCopy( client->ps.viewangles, oldAngles );

	pm.car_spring = car_spring.value;
	pm.car_shock_up = car_shock_up.value;
	pm.car_shock_down = car_shock_down.value;
	pm.car_swaybar = car_swaybar.value;
	pm.car_wheel = car_wheel.value;
	pm.car_wheel_damp = car_wheel_damp.value;

	pm.car_frontweight_dist = car_frontweight_dist.value;
	pm.car_IT_xScale = car_IT_xScale.value;
	pm.car_IT_yScale = car_IT_yScale.value;
	pm.car_IT_zScale = car_IT_zScale.value;
	pm.car_body_elasticity = car_body_elasticity.value;

        pm.car_air_cof = car_air_cof.value;
        pm.car_air_frac_to_df = car_air_frac_to_df.value;
        pm.car_friction_scale = car_friction_scale.value;
        pm.car_impact_transfer = g_carImpactTransfer.value;
        pm.car_impact_elasticity = g_carImpactElasticity.value;
        pm.useFuel = ( g_useFuel.integer && BG_GametypeUsesFuel( g_gametype.integer ) ) ? qtrue : qfalse;
// END

        VectorCopy( client->ps.origin, client->oldOrigin );

	/* Unlink our own front/rear sub-hitboxes before running pmove. They
	 * are separate entities (FL_EXTRA_BBOX) sitting at our LAST frame's
	 * origin, and pmove's pass-entity filter (pm->ps->clientNum) only
	 * skips the main player entity, not its sub-bounds. Without this
	 * unlink the car would trace into its own front/rear bound from the
	 * previous frame and get clipped as if it were a wall — particularly
	 * noticeable when accelerating from standstill. They will be re-linked
	 * at the new origin a few lines below this Pmove call. */
	if ( ent->frontBounds )
		trap_UnlinkEntity( ent->frontBounds );
	if ( ent->rearBounds )
		trap_UnlinkEntity( ent->rearBounds );

	BG_SlipstreamSetTarget( &client->ps, G_SlipstreamDepth( ent ) );

	G_GhostRace_HideOtherCars( ent );

	/* snapshot fuel before Pmove for bot refund */
	{
		float fuelBeforePmove = ( g_useFuel.integer && ( ent->r.svFlags & SVF_BOT ) )
			? client->car.fuel : -1.0f;

#ifdef MISSIONPACK
		if (level.intermissionQueued != 0 && g_singlePlayer.integer) {
			if ( level.time - level.intermissionQueued >= 1000  ) {
				pm.cmd.buttons = 0;
				pm.cmd.forwardmove = 0;
				pm.cmd.rightmove = 0;
				pm.cmd.upmove = 0;
				if ( level.time - level.intermissionQueued >= 2000 && level.time - level.intermissionQueued <= 2500 ) {
					trap_SendConsoleCommand( EXEC_APPEND, "centerview\n");
				}
				ent->client->ps.pm_type = PM_SPINTERMISSION;
			}
		}
		Pmove (&pm);
#else
		Pmove (&pm);
#endif
		G_DragPostMove( ent, client->oldOrigin, oldTime );
		G_GhostRace_RestoreOtherCars();

		/* refund 90% of fuel consumed - bots pay only 10% */
		if ( fuelBeforePmove >= 0.0f ) {
			float consumed = fuelBeforePmove - client->car.fuel;
			if ( consumed > 0.0f ) {
				client->car.fuel += consumed * 0.9f;
				if ( client->car.fuel > client->car.maxFuel )
					client->car.fuel = client->car.maxFuel;
				client->ps.stats[STAT_FUEL] = (int)client->car.fuel;
			}
		}
	} /* end fuel snapshot block */

	if ( pm.collisionDetected ) {
		client->cleanCheckpointSegment = qfalse;
	}

// STONELANCE
	AnglesSubtract( client->ps.viewangles, oldAngles, ent->s.apos.trDelta );
	if ( client->ps.commandTime > oldTime ) {
		VectorScale( ent->s.apos.trDelta, 1000.0f / ( client->ps.commandTime - oldTime ), ent->s.apos.trDelta );
	} else {
		VectorClear( ent->s.apos.trDelta );
	}

	if (level.time > 2000){
		client->frameNum++;
		client->pmoveTime = ((client->frameNum - 1) / (float)client->frameNum) * client->pmoveTime + (trap_Milliseconds() - start) / (float)client->frameNum;
	}

//	Com_Printf("Average pmoveTime %f, Instantanious pmoveTime %d, n=%d\n", client->pmoveTime, (trap_Milliseconds() - start), client->frameNum);

	if (ent->pDebug > 0){
		Com_LogPrintf("Target\n");
		G_DebugDynamics(&pm.car->tBody, pm.car->tPoints, ent->pDebug-1);
	}

	for (i = 0; i < FIRST_FRAME_POINT; i++){
		if ( client->carPoints[i] ){
//			client->carPoints[i]->s.modelindex = G_ModelIndex( "models/test/sphere01.md3" );

//			G_SetOrigin(client->carPoints[i], client->car.sPoints[i].r);
			ent->s.pos.trType = TR_LINEAR;
			ent->s.pos.trTime = level.time;
			client->carPoints[i]->s.otherEntityNum = ent->s.clientNum;
			client->carPoints[i]->s.otherEntityNum2 = i;
			client->carPoints[i]->s.apos.trDelta[0] = client->car.sPoints[i].w;
			client->carPoints[i]->s.apos.trDelta[1] = client->car.wheelAngle;
			client->carPoints[i]->s.frame = client->car.sPoints[i].slipping;
			client->carPoints[i]->s.generic1 = client->car.sPoints[i].skidding ?
				WHEEL_SKID_ACTIVE : WHEEL_SKID_INACTIVE;
			VectorCopy(client->car.sPoints[i].r, client->carPoints[i]->s.pos.trBase);
			VectorCopy(client->car.sPoints[i].r, ent->r.currentOrigin);
			VectorCopy(client->car.sPoints[i].v, client->carPoints[i]->s.pos.trDelta);
			VectorCopy(client->car.sPoints[i].normals[0], client->carPoints[i]->s.origin2);
			client->carPoints[i]->s.groundEntityNum = client->car.sPoints[i].onGround;

			// FIXME: remove this for bandwidth
//			client->carPoints[i]->r.svFlags |= SVF_BROADCAST;

			// send to owner only and ignore PVS ( SVF_BROADCAST )
			client->carPoints[i]->r.svFlags |= SVF_SINGLECLIENT | SVF_BROADCAST;
			client->carPoints[i]->r.singleClient = ent->s.number;

			trap_LinkEntity(client->carPoints[i]);
		}
		else
			Com_Printf("Warning: no carpoint entities\n");
	}
/*
	if (ent->pDebug == -1){
		Com_LogPrintf("server time %d\n", pm.ps->commandTime);

		Com_LogPrintf("wheelAngle %f\n", client->car.wheelAngle);
		Com_LogPrintf("throttle %f\n", client->car.throttle);
		Com_LogPrintf("gear %d\n", client->car.gear);
		Com_LogPrintf("rpm %f\n", client->car.rpm);
		
		// Body
		Com_LogPrintf("r %f, %f, %f\n", client->car.sBody.r[0], client->car.sBody.r[1], client->car.sBody.r[2]);
		Com_LogPrintf("v %f, %f, %f\n", client->car.sBody.v[0], client->car.sBody.v[1], client->car.sBody.v[2]);
		Com_LogPrintf("L %f, %f, %f\n", client->car.sBody.L[0], client->car.sBody.L[1], client->car.sBody.L[2]);
		Com_LogPrintf("viewangles: %f, %f, %f\n", pm.ps->viewangles[0], pm.ps->viewangles[1], pm.ps->viewangles[2]);

		// Point
		for (i = 0; i < 4; i++){
			Com_LogPrintf("wheel %d\n", i);
			Com_LogPrintf("r %f, %f, %f\n", client->car.sPoints[i].r[0], client->car.sPoints[i].r[1], client->car.sPoints[i].r[2]);
			Com_LogPrintf("v %f, %f, %f\n", client->car.sPoints[i].v[0], client->car.sPoints[i].v[1], client->car.sPoints[i].v[2]);
			Com_LogPrintf("w %f\n", client->car.sPoints[i].w);
			Com_LogPrintf("normals %f, %f, %f\n", client->car.sPoints[i].normals[0][0], client->car.sPoints[i].normals[0][1], client->car.sPoints[i].normals[0][2]);
			Com_LogPrintf("fluidDensity %f\n", client->car.sPoints[i].fluidDensity);
			Com_LogPrintf("onGround %d\n", client->car.sPoints[i].onGround);
			Com_LogPrintf("slipping %d\n", client->car.sPoints[i].slipping);
		}
		ent->pDebug = 0;
	}
*/

	/* Car
	Com_Printf("springStrength %f\n", client->car.springStrength);
	Com_Printf("springMaxLength %f\n", client->car.springMaxLength);
	Com_Printf("springMinLength %f\n", client->car.springMinLength);
	Com_Printf("shockStrength %f\n", client->car.shockStrength);
	Com_Printf("wheelAngle %f\n", client->car.wheelAngle);
	Com_Printf("throttle %f\n", client->car.throttle);
	Com_Printf("gear %d\n", client->car.gear);
	Com_Printf("rpm %f\n", client->car.rpm);
	Com_Printf("aCOF %f\n", client->car.aCOF);
	Com_Printf("sCOF %f\n", client->car.sCOF);
	Com_Printf("kCOF %f\n", client->car.kCOF);
	Com_Printf("dfCOF %f\n", client->car.dfCOF);
	Com_Printf("ewCOF %f\n", client->car.ewCOF);
	Com_Printf("inverseBodyInertiaTensor:\n");
	Com_Printf("%f, %f, %f\n", client->car.inverseBodyInertiaTensor[0][0], client->car.inverseBodyInertiaTensor[0][1], client->car.inverseBodyInertiaTensor[0][2]);
	Com_Printf("%f, %f, %f\n", client->car.inverseBodyInertiaTensor[1][0], client->car.inverseBodyInertiaTensor[1][1], client->car.inverseBodyInertiaTensor[1][2]);
	Com_Printf("%f, %f, %f\n", client->car.inverseBodyInertiaTensor[2][0], client->car.inverseBodyInertiaTensor[2][1], client->car.inverseBodyInertiaTensor[2][2]);
	*/
	
	/* Body
	Com_Printf("r %f, %f, %f\n", client->car.sBody.r[0], client->car.sBody.r[1], client->car.sBody.r[2]);
	Com_Printf("v %f, %f, %f\n", client->car.sBody.v[0], client->car.sBody.v[1], client->car.sBody.v[2]);
	Com_Printf("w %f, %f, %f\n", client->car.sBody.w[0], client->car.sBody.w[1], client->car.sBody.w[2]);
	Com_Printf("L %f, %f, %f\n", client->car.sBody.L[0], client->car.sBody.L[1], client->car.sBody.L[2]);
	Com_Printf("CoM %f, %f, %f\n", client->car.sBody.CoM[0], client->car.sBody.CoM[1], client->car.sBody.CoM[2]);
	Com_Printf("t:\n");
	Com_Printf("%f, %f, %f\n", client->car.sBody.t[0][0], client->car.sBody.t[0][1], client->car.sBody.t[0][2]);
	Com_Printf("%f, %f, %f\n", client->car.sBody.t[1][0], client->car.sBody.t[1][1], client->car.sBody.t[1][2]);
	Com_Printf("%f, %f, %f\n", client->car.sBody.t[2][0], client->car.sBody.t[2][1], client->car.sBody.t[2][2]);
	*/

	/* Point
	i = 4;
	Com_Printf("r %f, %f, %f\n", client->car.sPoints[i].r[0], client->car.sPoints[i].r[1], client->car.sPoints[i].r[2]);
	Com_Printf("v %f, %f, %f\n", client->car.sPoints[i].v[0], client->car.sPoints[i].v[1], client->car.sPoints[i].v[2]);
	Com_Printf("w %f\n", client->car.sPoints[i].w);
	Com_Printf("netForce %f, %f, %f\n", client->car.sPoints[i].netForce[0], client->car.sPoints[i].netForce[1], client->car.sPoints[i].netForce[2]);
	Com_Printf("netMoment %f\n", client->car.sPoints[i].netMoment);
	Com_Printf("normals %f, %f, %f\n", client->car.sPoints[i].normals[0][0], client->car.sPoints[i].normals[0][1], client->car.sPoints[i].normals[0][2]);
	Com_Printf("mass %f\n", client->car.sPoints[i].mass);
	Com_Printf("elasticity %f\n", client->car.sPoints[i].elasticity);
	Com_Printf("kcof %f\n", client->car.sPoints[i].kcof);
	Com_Printf("scof %f\n", client->car.sPoints[i].scof);
	Com_Printf("fluidDensity %f\n", client->car.sPoints[i].fluidDensity);
	Com_Printf("onGround %d\n", client->car.sPoints[i].onGround);
	Com_Printf("slipping %d\n", client->car.sPoints[i].slipping);
	*/
// END

	// save results of pmove
	if ( ent->client->ps.eventSequence != oldEventSequence ) {
		ent->eventTime = level.time;
	}
	if (g_smoothClients.integer) {
// STONELANCE
//		BG_PlayerStateToEntityStateExtraPolate( &ent->client->ps, &ent->s, ent->client->ps.commandTime, qtrue );
		BG_PlayerStateToEntityStateExtraPolate( &ent->client->ps, &ent->s, ent->client->ps.commandTime, trap_Cvar_VariableIntegerValue("sv_fps"), qtrue );
//		BG_PlayerStateToEntityStateExtraPolate( &ent->client->ps, &ent->s, ent->client->ps.commandTime, 2000, qtrue );
// END
	}
	else {
		BG_PlayerStateToEntityState( &ent->client->ps, &ent->s, qtrue );
	}
// Q3Rally Code Start
	// engine sound state for remote clients
	ent->s.time2 = BG_PackEngineState( client->car.rpm,
		client->ps.stats[STAT_HEALTH] > 0 ? client->car.throttle : 0.0f, client->car.gear )
		| BG_PackCarHealth( client->ps.stats[STAT_HEALTH] );
// END
        SendPendingPredictableEvents( &ent->client->ps );

        G_Profile_UpdateClientFrame( ent );

	if ( !( ent->client->ps.eFlags & EF_FIRING ) ) {
		client->fireHeld = qfalse;		// for grapple
	}

	// use the snapped origin for linking so it matches client predicted versions
	VectorCopy( ent->s.pos.trBase, ent->r.currentOrigin );

	VectorCopy (pm.mins, ent->r.mins);
	VectorCopy (pm.maxs, ent->r.maxs);
	G_UpdateCarCollisionBounds( ent );

	ent->waterlevel = pm.waterlevel;
	ent->watertype = pm.watertype;

	// execute client events
	ClientEvents( ent, oldEventSequence );

	/* Convert this Pmove's strongest rigid-body contact into a single Derby
	 * damage event, weighted by the struck zone on each vehicle. */
	G_ApplyDerbyVehicleCollisionDamage( ent, &pm.vehicleCollision );
	G_DerbyHitFrame( ent );
	G_Autoball_VehicleContact( ent, &pm.vehicleCollision );
	G_HotPotato_VehicleContact( ent, &pm.vehicleCollision );
	if ( g_derbyCollisionLog.integer && g_gametype.integer == GT_DERBY &&
		pm.collisionDetected && !pm.vehicleCollision.valid ) {
		G_Printf( "Derby collision detected for %d but no body-body impulse was recorded\n",
			ent->s.number );
	}

// STONELANCE - do damage from pmove

        if (pm.damage.damage)

	{
		if( !(pm.damage.dflags & DAMAGE_NO_PROTECTION) ) {
			/* Derby can opt out from the global damage scale to keep its
			 * collision tuning independent from race/DM presets. */
			if ( !( g_gametype.integer == GT_DERBY && g_derbyIgnoreDamageScale.integer ) ) {
				pm.damage.damage *= g_damageScale.value;
			}
		}

		/* Derby vehicle contacts are already handled from the solver's contact
		 * impulse above. Keep incidental Pmove collision damage bounded too;
		 * MOD_HIGH_FORCES uses DAMAGE_NO_PROTECTION and remains an intentional
		 * fatal recovery path for invalid rigid-body state. */
		if ( g_gametype.integer == GT_DERBY &&
			!( pm.damage.dflags & DAMAGE_NO_PROTECTION ) &&
			pm.damage.damage > DERBY_MAX_COLLISION_DAMAGE ) {
			pm.damage.damage = DERBY_MAX_COLLISION_DAMAGE;
		}

		if( pm.damage.damage > 0 )
		{
			if (pm.damage.otherEnt >= 0){
				G_Damage(ent, NULL, &g_entities[pm.damage.otherEnt], pm.damage.dir, pm.damage.origin, pm.damage.damage, pm.damage.dflags, pm.damage.mod);
				VectorInverse(pm.damage.dir);
				G_Damage(&g_entities[pm.damage.otherEnt], NULL, ent, pm.damage.dir, pm.damage.origin, pm.damage.damage, pm.damage.dflags, pm.damage.mod);
			}
			else
				G_Damage(ent, NULL, NULL, pm.damage.dir, pm.damage.origin, pm.damage.damage, pm.damage.dflags, pm.damage.mod);
		}
	}
// END

	if ( pm.breakableDamage.damage && pm.breakableDamage.otherEnt >= 0 &&
		pm.breakableDamage.otherEnt < MAX_GENTITIES ) {
		gentity_t	*hit;
		float		damage;

		hit = &g_entities[pm.breakableDamage.otherEnt];
		damage = pm.breakableDamage.damage;

		if( !(pm.breakableDamage.dflags & DAMAGE_NO_PROTECTION) ) {
			if ( !( g_gametype.integer == GT_DERBY && g_derbyIgnoreDamageScale.integer ) ) {
				damage *= g_damageScale.value;
			}
		}

		if( damage > 0 && hit->inuse && hit->takedamage ) {
			G_Damage( hit, ent, ent, pm.breakableDamage.dir, pm.breakableDamage.origin,
				damage, pm.breakableDamage.dflags, pm.breakableDamage.mod );
		}
	}

	// link entity now, after any personal teleporters have been used
	trap_LinkEntity (ent);
	if ( g_gametype.integer == GT_DOMINATION ) {
		client->ps.stats[STAT_DOM_CAPTURE] = 0;	/* Sigil_Touch sets it while capturing */
	}
	if ( !ent->client->noclip ) {
		G_TouchTriggers( ent );
	}

	// NOTE: now copy the exact origin over otherwise clients can be snapped into solid
	VectorCopy( ent->client->ps.origin, ent->r.currentOrigin );

	//test for solid areas in the AAS file
	BotTestAAS(ent->r.currentOrigin);

	// touch other objects
	ClientImpacts( ent, &pm );

        if ( client->finishRaceTime ) {
                client->ps.stats[STAT_DISTANCE_REMAIN] = 0;
        } else if ( level.trackLength > 0.0f && level.numCheckpoints > 0 ) {
                int next = client->ps.stats[STAT_NEXT_CHECKPOINT];
                if ( next > 0 && next <= level.numCheckpoints ) {
                        gentity_t *cp = level.checkpoints[next-1];
                        if ( cp ) {
                                vec3_t v, cpCenter;
                                float dist, segs;
                                // Use brush bounds center: s.origin is (0,0,0) for brush
                                // entities without an explicit "origin" key in the map.
                                cpCenter[0] = ( cp->r.absmin[0] + cp->r.absmax[0] ) * 0.5f;
                                cpCenter[1] = ( cp->r.absmin[1] + cp->r.absmax[1] ) * 0.5f;
                                cpCenter[2] = ( cp->r.absmin[2] + cp->r.absmax[2] ) * 0.5f;
                                VectorSubtract( cpCenter, client->ps.origin, v );
                                dist = VectorLength( v );
                                segs = level.cpDist[level.numCheckpoints-1] - level.cpDist[next-1];
                                dist += segs;
                                if ( G_IsSprintTrack() ) {
                                        dist += level.sprintFinishDistance;
                                } else if ( level.numberOfLaps && ent->currentLap < level.numberOfLaps ) {
                                        int lapsRemaining = level.numberOfLaps - ent->currentLap;
                                        dist += lapsRemaining * level.trackLength;
                                }
                                client->ps.stats[STAT_DISTANCE_REMAIN] = (int)( dist / CP_M_2_QU );
                        }
                } else if ( next > level.numCheckpoints && level.finishEnt ) {
                        // Past the last checkpoint, heading to the finish line.
                        vec3_t sfCenter, v;
                        sfCenter[0] = ( level.finishEnt->r.absmin[0] + level.finishEnt->r.absmax[0] ) * 0.5f;
                        sfCenter[1] = ( level.finishEnt->r.absmin[1] + level.finishEnt->r.absmax[1] ) * 0.5f;
                        sfCenter[2] = ( level.finishEnt->r.absmin[2] + level.finishEnt->r.absmax[2] ) * 0.5f;
                        VectorSubtract( sfCenter, client->ps.origin, v );
                        client->ps.stats[STAT_DISTANCE_REMAIN] = (int)( VectorLength( v ) / CP_M_2_QU );
                } else {
                        client->ps.stats[STAT_DISTANCE_REMAIN] = 0;
                }
        } else {
                client->ps.stats[STAT_DISTANCE_REMAIN] = 0;
        }

	// save results of triggers and client events
	if (ent->client->ps.eventSequence != oldEventSequence) {
		ent->eventTime = level.time;
	}

	// swap and latch button actions
	client->oldbuttons = client->buttons;
	client->buttons = ucmd->buttons;
	client->latched_buttons |= client->buttons & ~client->oldbuttons;

	// check for respawning
	if ( client->ps.stats[STAT_HEALTH] <= 0 ) {
		int canRespawn = qtrue;
		qboolean kothWaveRespawn = qfalse;

		if ( g_gametype.integer == GT_KOTH && g_kothRespawnWave.integer > 0 ) {
			int waveMs = g_kothRespawnWave.integer;
			int nextWave;

			// Accept accidental "seconds" input values (e.g. 5) as 5000ms.
			if ( waveMs > 0 && waveMs < 1000 ) {
				waveMs *= 1000;
			}

			nextWave = ( ( client->respawnTime + waveMs - 1 ) / waveMs ) * waveMs;
			canRespawn = ( level.time >= nextWave );
			kothWaveRespawn = qtrue;
		}

		// Autoball: demolished cars come back by themselves after 3 seconds
		if ( G_Autoball_ForceRespawn( ent ) ) {
			ClientRespawn( ent );
			return;
		}

		// wait for the attack button to be pressed
		if ( level.time > client->respawnTime && canRespawn ) {
			if ( kothWaveRespawn ) {
// STONELANCE
				if ((!BG_GametypeIsLastStanding( g_gametype.integer ) && g_gametype.integer != GT_ELIMINATION) || !ent->client->finishRaceTime)
// END
				ClientRespawn( ent );
				return;
			}

			// forcerespawn is to prevent users from waiting out powerups
			if ( g_forcerespawn.integer > 0 && 
				( level.time - client->respawnTime ) > g_forcerespawn.integer * 1000 ) {
// STONELANCE
                                if ((!BG_GametypeIsLastStanding( g_gametype.integer ) && g_gametype.integer != GT_ELIMINATION) || !ent->client->finishRaceTime)
// END
				ClientRespawn( ent );
				return;
			}
		
			// pressing attack or use is the normal respawn method
			if ( ucmd->buttons & ( BUTTON_ATTACK | BUTTON_USE_HOLDABLE ) ) {
// STONELANCE
                                if ((!BG_GametypeIsLastStanding( g_gametype.integer ) && g_gametype.integer != GT_ELIMINATION) || !ent->client->finishRaceTime)
// END
				ClientRespawn( ent );
			}
		}
		return;
	}

        // perform once-a-second actions
        ClientTimerActions( ent, msec );

// STONELANCE - UPDATE: enable this (use flags instead?)
/*
	if ((client->ps.stats[STAT_HEALTH] < 25 && ent->prevHealth >= 25) ||
		(client->ps.stats[STAT_HEALTH] < 50 && ent->prevHealth >= 50) ||
		(client->ps.stats[STAT_HEALTH] >= 50 && ent->prevHealth < 50)){
		BG_AddPredictableEventToPlayerstate( EV_ENGINE_SMOKE, client->ps.stats[STAT_HEALTH], &ent->client->ps );
	}
	ent->prevHealth = client->ps.stats[STAT_HEALTH];
*/
// END
}

/*
==================
ClientThink

A new command has arrived from the client
==================
*/
void ClientThink( int clientNum ) {
	gentity_t *ent;

	ent = g_entities + clientNum;
	trap_GetUsercmd( clientNum, &ent->client->pers.cmd );

	// mark the time we got info, so we can display the
	// phone jack if they don't get any for a while
	ent->client->lastCmdTime = level.time;

	if ( !(ent->r.svFlags & SVF_BOT) && !g_synchronousClients.integer ) {
		ClientThink_real( ent );
	}
}


void G_RunClient( gentity_t *ent ) {
	if ( !(ent->r.svFlags & SVF_BOT) && !g_synchronousClients.integer ) {
		return;
	}
	ent->client->pers.cmd.serverTime = level.time;
	ClientThink_real( ent );
}


static qboolean G_HoldIntroCamView( gentity_t *ent ) {
	int oldRaceState;

	if ( !ent || !ent->client || level.raceState != RACE_STATE_INTRO_CAM || !level.raceIntroHasRoute ) {
		return qfalse;
	}

	if ( level.raceIntroEndTime > 0 && level.time < level.raceIntroEndTime ) {
		return qtrue;
	}

	oldRaceState = level.raceState;
	level.raceState = RACE_STATE_COUNTDOWN;
	level.raceIntroEndTime = 0;
	G_RallyIntroCountdownHandover();
	ent->updateTime = 0;
	G_DebugRaceStateTransition( ent, "G_HoldIntroCamView timeout", oldRaceState, level.raceState );
	return qfalse;
}

/*
==================
SpectatorClientEndFrame

==================
*/
/*
==================
G_FollowRestoreOwn

A follower's playerState carries the followed car's score, kills and place
for the snapshot. Put his own back before anything reads or changes them:
at the start of each frame, when he stops following and when he spawns.
==================
*/
void G_FollowRestoreOwn( gclient_t *client ) {
	if ( !client || !client->followOwnSaved )
		return;
	memcpy( client->ps.persistant, client->followOwnPersistant, sizeof( client->ps.persistant ) );
	client->ps.stats[STAT_POSITION] = client->followOwnPosition;
	client->followOwnSaved = qfalse;
}

/*
==================
G_FollowShowFollowed

Last thing in a frame: the followed car's score, kills and place into each
follower's playerState, for his HUD. The follower's own are kept.
==================
*/
void G_FollowShowFollowed( void ) {
	gclient_t *client, *cl;
	int i;

	for ( i = 0; i < level.maxclients; i++ ) {
		client = &level.clients[i];
		if ( !client->followShow )
			continue;
		client->followShow = qfalse;
		if ( client->pers.connected != CON_CONNECTED ||
			client->followShowClient < 0 || client->followShowClient >= level.maxclients )
			continue;
		cl = &level.clients[client->followShowClient];
		G_FollowRestoreOwn( client );
		memcpy( client->followOwnPersistant, client->ps.persistant, sizeof( client->followOwnPersistant ) );
		client->followOwnPosition = client->ps.stats[STAT_POSITION];
		client->followOwnSaved = qtrue;
		memcpy( client->ps.persistant, cl->ps.persistant, sizeof( client->ps.persistant ) );
		client->ps.stats[STAT_POSITION] = cl->ps.stats[STAT_POSITION];
	}
}

/*
==================
G_SendToFollowers

A server command meant for a driver, also for the humans who watch him
(the Derby hit toast, the NO RAM warning). A follower carries the followed
car's playerState, its clientNum included.
==================
*/
static qboolean G_Follows( const gclient_t *f, int clientNum ) {
	if ( f->pers.connected != CON_CONNECTED )
		return qfalse;
	if ( f->sess.spectatorState == SPECTATOR_FOLLOW && f->sess.spectatorClient == clientNum )
		return qtrue;
	return ( f->ps.pm_flags & PMF_FOLLOW ) && f->ps.clientNum == clientNum ? qtrue : qfalse;
}

qboolean G_HasFollowers( int clientNum ) {
	int i;

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( i != clientNum && !( g_entities[i].r.svFlags & SVF_BOT ) && G_Follows( &level.clients[i], clientNum ) )
			return qtrue;
	}
	return qfalse;
}

int G_SendToFollowers( int clientNum, const char *cmd ) {
	int i, sent = 0;

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( i == clientNum || ( g_entities[i].r.svFlags & SVF_BOT ) || !G_Follows( &level.clients[i], clientNum ) )
			continue;
		trap_SendServerCommand( i, cmd );
		sent++;
	}
	return sent;
}

/* a client's own score fields, also between frames (the score command) */
const int *G_ClientOwnPersistant( const gclient_t *client ) {
	return client->followOwnSaved ? client->followOwnPersistant : client->ps.persistant;
}

int G_ClientOwnPosition( const gclient_t *client ) {
	return client->followOwnSaved ? client->followOwnPosition : client->ps.stats[STAT_POSITION];
}

void SpectatorClientEndFrame( gentity_t *ent ) {
	gclient_t	*cl;
// STONELANCE
	int			i;
	int			savedDmgDealt;
	int			savedDmgTaken;
	int			ownPersistant[MAX_PERSISTANT];
	int			ownPosition;

//	Com_Printf( "Spectator Mode: %i\n", ent->client->sess.spectatorState );
// END

	/*
	 * Camera path selection order (race/spectator clients):
	 * 1) BPD route intro (G_HoldIntroCamView): active only while
	 *    level.raceState == RACE_STATE_INTRO_CAM and raceIntroEndTime > now.
	 *    While active, the server preserves the view handover and returns early;
	 *    cgame supplies the camera transform from the map's BPD route.
	 * 2) Normal spectator paths:
	 *    - SPECTATOR_FOLLOW: chase target player state.
	 *    - SPECTATOR_OBSERVE: observer spot + optional tracking/zoom.
	 *    - SPECTATOR_FREE: free-fly movement (handled in SpectatorThink).
	 * After intro finishes (or is disabled), execution falls through to the
	 * existing follow/observe/free logic unchanged.
	 */
	if ( G_HoldIntroCamView( ent ) ) {
		return;
	}
	G_DebugClientRaceSnapshot( ent, "After G_HoldIntroCamView (fallthrough)" );

	// if we are doing a chase cam or a remote view, grab the latest info
	if ( ent->client->sess.spectatorState == SPECTATOR_FOLLOW ) {
		int		clientNum, flags;

		if ( ent->client->director )
			G_SpectatorDirector( ent );

		clientNum = ent->client->sess.spectatorClient;

		// team follow1 and team follow2 go to whatever clients are playing
		if ( clientNum == -1 ) {
			clientNum = level.follow1;
		} else if ( clientNum == -2 ) {
			clientNum = level.follow2;
		}
		if ( clientNum >= 0 ) {
			cl = &level.clients[ clientNum ];
// STONELANCE
//			if ( cl->pers.connected == CON_CONNECTED && cl->sess.sessionTeam != TEAM_SPECTATOR ) {
			if ( cl->pers.connected == CON_CONNECTED && cl->sess.sessionTeam != TEAM_SPECTATOR
				&& !isRaceObserver( clientNum )) {
// END
				flags = (cl->ps.eFlags & ~(EF_VOTED | EF_TEAMVOTED)) | (ent->client->ps.eFlags & (EF_VOTED | EF_TEAMVOTED));
// STONELANCE - FIXME: dont overwrite stats if the player was in the race or derby
//				ent->client->ps = cl->ps;

				savedDmgDealt = ent->client->ps.stats[STAT_DAMAGE_DEALT];
				savedDmgTaken = ent->client->ps.stats[STAT_DAMAGE_TAKEN];
				/* his score, kills and place stay ours for the rest of the
				 * frame (exit rules, Ladder); G_FollowShowFollowed puts the
				 * followed car's in for the snapshot */
				G_FollowRestoreOwn( ent->client );
				memcpy( ownPersistant, ent->client->ps.persistant, sizeof( ownPersistant ) );
				ownPosition = ent->client->ps.stats[STAT_POSITION];
				memcpy( &ent->client->ps, &cl->ps, sizeof(playerState_t) );
				memcpy( ent->client->ps.persistant, ownPersistant, sizeof( ownPersistant ) );
				ent->client->ps.stats[STAT_POSITION] = ownPosition;
				ent->client->followShow = qtrue;
				ent->client->followShowClient = clientNum;
				ent->client->ps.stats[STAT_DAMAGE_DEALT] = savedDmgDealt;
				ent->client->ps.stats[STAT_DAMAGE_TAKEN] = savedDmgTaken;
/*
				VectorCopy( cl->ps.origin, ent->client->ps.origin );
				VectorCopy( cl->ps.velocity, ent->client->ps.velocity );
				VectorCopy( cl->ps.angularMomentum, ent->client->ps.angularMomentum );
				VectorCopy( cl->ps.viewangles, ent->client->ps.viewangles );
				
				ent->client->ps.commandTime = cl->ps.commandTime;
				ent->client->ps.clientNum = cl->ps.clientNum;
				ent->client->ps.pm_flags = cl->ps.pm_flags;
				ent->client->ps.pm_type = cl->ps.pm_type;
				ent->client->ps.damagePitch = cl->ps.damagePitch;
				ent->client->ps.damageYaw = cl->ps.damageYaw;
				ent->client->ps.delta_angles[0] = cl->ps.delta_angles[0];
				ent->client->ps.delta_angles[1] = cl->ps.delta_angles[1];
				ent->client->ps.delta_angles[2] = cl->ps.delta_angles[2];

				ent->client->ps.legsAnim = cl->ps.legsAnim;
				ent->client->ps.legsTimer = cl->ps.legsTimer;
				ent->client->ps.torsoAnim = cl->ps.torsoAnim;
				ent->client->ps.torsoTimer = cl->ps.torsoTimer;
*/
// END
				ent->client->ps.pm_flags |= PMF_FOLLOW;
				ent->client->ps.pm_flags &= ~( PMF_TVCAM | PMF_DIRECTOR );
				if ( ent->client->tvCam ) ent->client->ps.pm_flags |= PMF_TVCAM;
				if ( ent->client->director ) ent->client->ps.pm_flags |= PMF_DIRECTOR;
				ent->client->ps.eFlags = flags;

// STONELANCE
				// FIXME: could this fuck some shit up with entity numbers or anything like that?
				// TODO: optimize this so it only copies the fields that change and not everything
				// Guard: raceObservers have NULLed carPoints. Skip memcpy if either ptr
				// is NULL or outside the valid g_entities range.
				for( i = 0; i < 4; i++ )
				{
					if ( cl->carPoints[i] == NULL ) continue;
					if ( cl->carPoints[i] < g_entities ||
					     cl->carPoints[i] >= g_entities + MAX_GENTITIES ) continue;
					if ( ent->client->carPoints[i] == NULL ) continue;
					if ( ent->client->carPoints[i] < g_entities ||
					     ent->client->carPoints[i] >= g_entities + MAX_GENTITIES ) continue;
					memcpy( ent->client->carPoints[i], cl->carPoints[i], sizeof(gentity_t) );
					ent->client->carPoints[i]->r.singleClient = ent->s.number;
				}
// END

				return;
			}
		}

		/* the one followed is out or gone: over to the next one worth
		 * watching, rather than the free camera or a frozen view */
		if ( ent->client->sess.spectatorClient >= 0 ) {
			int next = G_SpectatorAutoTarget( ent, -1 );
			if ( next >= 0 ) {
				G_SpectatorWatch( ent, next );
				return;
			}
		}

		if ( ent->client->ps.pm_flags & PMF_FOLLOW ) {
			// drop them to free spectators unless they are dedicated camera followers
			if ( ent->client->sess.spectatorClient >= 0 ) {
				ent->client->sess.spectatorState = SPECTATOR_FREE;
			}

// STONELANCE - raceObservers cannot safely respawn via ClientBegin due to
// detached vehicle sub-entity pointers. Keep them in follow mode instead.
			if ( isRaceObserver( ent->s.number ) ) {
				ent->client->ps.pm_flags &= ~PMF_FOLLOW;
				ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
			} else {
				ClientBegin( ent->client - level.clients );
			}

		}
	}
// STONELANCE
	else if ( ent->client->sess.spectatorState == SPECTATOR_OBSERVE )
	{
		int		clientNum;
		vec3_t	angles, delta;
		float	dist;

		clientNum = ent->client->sess.spectatorClient;
		if ( clientNum == -1 ) {
			clientNum = level.follow1;
		} else if ( clientNum == -2 ) {
			clientNum = level.follow2;
		}

		ent->client->ps.persistant[PERS_ATTACKER] = -1;

		if ( clientNum >= 0 ) {
//			ent->client->ps.clientNum = clientNum;
			cl = &level.clients[ clientNum ];

			if ( cl->pers.connected == CON_CONNECTED && cl->sess.sessionTeam != TEAM_SPECTATOR
				&& !isRaceObserver( clientNum ) ) {
				VectorClear(delta);

				if ( !(ent->spotflags & OBSERVERCAM_FIXED) ){
					VectorSubtract(cl->ps.origin, ent->client->ps.origin, delta);
					vectoangles(delta, angles);
					VectorCopy(angles, ent->client->ps.viewangles);

					ent->client->ps.persistant[PERS_ATTACKER] = clientNum;
				}

				VectorClear(ent->client->ps.velocity);

				if ( ent->spotflags & OBSERVERCAM_ZOOM ){
					dist = VectorLength(delta);

					// zoom in closer to target if too far away
					if (dist > 300)
					{
						dist -= 300;
						VectorSet(ent->client->ps.velocity, dist, 0, 0);
					}
				}

				VectorCopy( ent->client->ps.viewangles, ent->client->ps.damageAngles );
				ent->client->ps.damagePitch = ANGLE2BYTE(ent->client->ps.damageAngles[PITCH]);
				ent->client->ps.damageYaw = ANGLE2BYTE(ent->client->ps.damageAngles[YAW]);

				ent->client->ps.pm_flags |= PMF_OBSERVE;
				return;
			}
		}
//		else
//			G_DebugLogPrintf( "Observer Cam: Target client %i\n", clientNum );

		if ( ent->client->ps.pm_flags & PMF_OBSERVE ) {
			// drop them to free spectators unless they are dedicated camera followers
			if ( ent->client->sess.spectatorClient >= 0 ) {
// STONELANCE
				// try cycling to a new client
				clientNum = ent->client->sess.spectatorClient;
				if ( !G_IsIntroCamActive() ) {
					Cmd_FollowCycle_f( ent, 1 );
				}
				if ( clientNum != ent->client->sess.spectatorClient ) {
//					Com_Printf( "Observer Cam: cycle to next player\n" );
//					G_DebugLogPrintf( "Observer Cam: cycle to next player\n" );
					return;
				}
//				Com_Printf( "Observer Cam: drop back to free\n" );
//				G_DebugLogPrintf( "Observer Cam: drop back to free\n" );
// END

				ent->client->sess.spectatorState = SPECTATOR_FREE;
			}

// STONELANCE - raceObservers must never call ClientBegin: their vehicle
// sub-entities (frontBounds, rearBounds, carPoints) are unlinked but their
// pointers still exist. ClientBegin->ClientSpawn->trap_LinkEntity with stale
// sub-entity pointers causes SV_SvEntityForGentity: bad gEnt.
// Fall back to SPECTATOR_FOLLOW instead, which is safe.
			if ( isRaceObserver( ent->s.number ) ) {
				ent->client->ps.pm_flags &= ~PMF_OBSERVE;
				ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
			} else {
				ClientBegin( ent->client - level.clients );
			}
// END
		}
	}
// END

	if ( ent->client->sess.spectatorState == SPECTATOR_SCOREBOARD ) {
		ent->client->ps.pm_flags |= PMF_SCOREBOARD;
	} else {
		ent->client->ps.pm_flags &= ~PMF_SCOREBOARD;
	}
}

/*
==============
ClientEndFrame

Called at the end of each server frame for each connected client
A fast client will have multiple ClientThink for each ClientEdFrame,
while a slow client may have multiple ClientEndFrame between ClientThink.
==============
*/
void ClientEndFrame( gentity_t *ent ) {
	int			i;

    /* Observer follow/spot updates must not overwrite the results camera. */
    if (level.intermissiontime) return;

	if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR || isRaceObserver( ent->s.number ) ||
		G_ClientShouldUseIntroCam( ent ) ) {
		SpectatorClientEndFrame( ent );
		return;
	}

	// turn off any expired powerups
	for ( i = 0 ; i < MAX_POWERUPS ; i++ ) {
// STONELANCE
		if ( i == PW_TURBO && ent->client->ps.powerups[ i ] < level.time && 
			ent->client->ps.powerups[ i ] > 0) {

			ent->client->ps.powerups[ i ] = 0;
		}
		else if ( i != PW_TURBO && ent->client->ps.powerups[ i ] < level.time ) {
//		if ( ent->client->ps.powerups[ i ] < level.time ) {
// END
			ent->client->ps.powerups[ i ] = 0;
		}
	}

#ifdef MISSIONPACK
	// set powerup for player animation
	if( bg_itemlist[ent->client->ps.stats[STAT_PERSISTANT_POWERUP]].giTag == PW_GUARD ) {
		ent->client->ps.powerups[PW_GUARD] = level.time;
	}
	if( bg_itemlist[ent->client->ps.stats[STAT_PERSISTANT_POWERUP]].giTag == PW_SCOUT ) {
		ent->client->ps.powerups[PW_SCOUT] = level.time;
	}
	if( bg_itemlist[ent->client->ps.stats[STAT_PERSISTANT_POWERUP]].giTag == PW_DOUBLER ) {
		ent->client->ps.powerups[PW_DOUBLER] = level.time;
	}
	if( bg_itemlist[ent->client->ps.stats[STAT_PERSISTANT_POWERUP]].giTag == PW_AMMOREGEN ) {
		ent->client->ps.powerups[PW_AMMOREGEN] = level.time;
	}
	if ( ent->client->invulnerabilityTime > level.time ) {
		ent->client->ps.powerups[PW_INVULNERABILITY] = level.time;
	}
#endif

	// save network bandwidth
#if 0
	if ( !g_synchronousClients->integer && ent->client->ps.pm_type == PM_NORMAL ) {
		// FIXME: this must change eventually for non-sync demo recording
		VectorClear( ent->client->ps.viewangles );
	}
#endif

	//
	// If the end of unit layout is displayed, don't give
	// the player any normal movement attributes
	//
	if ( level.intermissiontime ) {
		return;
	}

	// burn from lava, etc
	P_WorldEffects (ent);

	// apply all the damage taken this frame
	P_DamageFeedback (ent);

	// add the EF_CONNECTION flag if we haven't gotten commands recently
	if ( level.time - ent->client->lastCmdTime > 1000 ) {
		ent->client->ps.eFlags |= EF_CONNECTION;
	} else {
		ent->client->ps.eFlags &= ~EF_CONNECTION;
	}

	ent->client->ps.stats[STAT_HEALTH] = ent->health;	// FIXME: get rid of ent->health...

	G_SetClientSound (ent);

	// set the latest infor
	if (g_smoothClients.integer) {
// STONELANCE
//		BG_PlayerStateToEntityStateExtraPolate( &ent->client->ps, &ent->s, ent->client->ps.commandTime, qtrue );
		BG_PlayerStateToEntityStateExtraPolate( &ent->client->ps, &ent->s, ent->client->ps.commandTime, trap_Cvar_VariableIntegerValue("sv_fps"), qtrue );
//		BG_PlayerStateToEntityStateExtraPolate( &ent->client->ps, &ent->s, ent->client->ps.commandTime, 2000, qtrue );

//		Com_Printf( "Extrapolating playerstate, trType %i\n", ent->s.pos.trType );
// END
	}
	else {
		BG_PlayerStateToEntityState( &ent->client->ps, &ent->s, qtrue );
	}
	SendPendingPredictableEvents( &ent->client->ps );

	// Q3Rally: sample the driver's line for the ladder lap ghost
	G_GhostRecord_ClientFrame( ent );

/*
	if( g_entities[0].client )
	{
		int		rearTime;

		g_entities[0].client->ps.weaponTime |= 0x7fff;

		rearTime = ( g_entities[0].client->ps.weaponTime & REAR_WEAPON_TIME_MASK ) >> 16;
		Com_Printf( "g forward: cur weapon time %i\n", g_entities[0].client->ps.weaponTime & NORMAL_WEAPON_TIME_MASK );
		Com_Printf( "g rear: cur weapon time %i\n", rearTime );
		Com_Printf( "g: cur weapon time %i\n", g_entities[0].client->ps.weaponTime );
	}
*/

	// set the bit for the reachability area the client is currently in
//	i = trap_AAS_PointReachabilityAreaIndex( ent->client->ps.origin );
//	ent->client->areabits[i >> 3] |= 1 << (i & 7);
}
