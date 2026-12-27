/*
===========================================================================
Hot Potato (GT_HOTPOTATO)

One car carries a bomb. It gets rid of it only by ramming another car; the
fuse goes on burning across a pass. When it runs out the carrier blows up and
is out, the others score a point, and after a short pause the next bomb goes
to a random survivor. The last car left wins.

The fuse of a bomb: g_hotPotatoFusePerCar seconds for every car alive when it
is handed out, but never less than g_hotPotatoMinFuse (5 s and 20 s: eight
cars give 40 s, four and fewer 20 s, so the last duels stay fair).

Mutator g_hotPotatoRandomFuse: every bomb gets a random fuse instead, from
g_hotPotatoRandomFuseMin to g_hotPotatoRandomFuseMax seconds (15 to 25).

The bomb shield: up to g_hotPotatoShields times a match (2; 0 turns it off,
at most 4) a pickup appears at a random time on one of the map's deathmatch
spawn points, away from the cars, so no map needs a new entity. The car that
takes it can't get the bomb for g_hotPotatoShieldTime seconds (20): no pass
reaches it and no new bomb goes to it. The carrier can't take it. Which bombs
bring one is drawn at the start among those that leave three or more cars, so
the last duel never gets one; one left on the map goes when two cars are left.

Everything around the bomb is shared with Derby and Last Car Standing
(BG_GametypeIsLastStanding): the race start, the survival ranking, the cars
that are out spectate. Cars take no damage but from the bomb and the map, and
without g_hotPotatoWeapons only turbo pickups stay on the map.

The state goes to the clients in CS_HOTPOTATO: "carrier fuseEnd round
fuseLength shieldOut" and four "client shieldEnd" pairs, the carrier -1 while
no bomb is out, shieldOut 1 while a pickup waits, a client -1 for an unused
pair (cg_hotpotato.c draws it).
===========================================================================
*/

#include "g_local.h"

#define HOTPOTATO_FIRST_BOMB		3000	/* after the start */
#define HOTPOTATO_ROUND_PAUSE		4000	/* after a blast */
#define HOTPOTATO_PASS_SPEED		25.0f	/* velocity change of a ram that passes the bomb (a touch: under 10) */
#define HOTPOTATO_PASS_BACK			2000	/* the new carrier can't hand it straight back */
#define HOTPOTATO_MAX_SHIELDS		4
#define HOTPOTATO_SHIELD_MODEL		"models/hotpotato/shield.md3"
#define HOTPOTATO_SHIELD_HOVER		36.0f	/* over the floor */
#define HOTPOTATO_SHIELD_CLEAR		500.0f	/* a spot this far from every car is preferred */

static qboolean G_HotPotato_Alive( int clientNum ) {
	gentity_t *ent;
	gclient_t *cl;

	if ( clientNum < 0 || clientNum >= level.maxclients )
		return qfalse;
	ent = &g_entities[clientNum];
	cl = &level.clients[clientNum];
	/* a car that is out and follows another carries that car's health and
	 * pm_type: ask by slot whether it follows (as CheckExitRules does) */
	return ( ent->inuse && cl->pers.connected == CON_CONNECTED &&
		cl->sess.sessionTeam != TEAM_SPECTATOR && !isRaceObserver( clientNum ) &&
		cl->sess.spectatorState != SPECTATOR_FOLLOW && !( cl->ps.pm_flags & PMF_FOLLOW ) &&
		cl->ps.stats[STAT_HEALTH] > 0 && cl->ps.pm_type != PM_DEAD ) ? qtrue : qfalse;
}

static int G_HotPotato_AliveList( int *list ) {
	int i, count = 0;

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( G_HotPotato_Alive( i ) ) {
			if ( list ) list[count] = i;
			count++;
		}
	}
	return count;
}

/* seconds of fuse for a bomb handed out with this many cars alive; with
 * g_hotPotatoRandomFuse a random length instead */
int G_HotPotato_FuseSeconds( int alive ) {
	int perCar = g_hotPotatoFusePerCar.integer > 0 ? g_hotPotatoFusePerCar.integer : 5;
	int minimum = g_hotPotatoMinFuse.integer > 0 ? g_hotPotatoMinFuse.integer : 20;
	int fuse = perCar * alive;
	int lo, hi;

	if ( g_hotPotatoRandomFuse.integer ) {
		lo = g_hotPotatoRandomFuseMin.integer < 5 ? 5 : g_hotPotatoRandomFuseMin.integer;
		hi = g_hotPotatoRandomFuseMax.integer < lo ? lo : g_hotPotatoRandomFuseMax.integer;
		return lo + rand() % ( hi - lo + 1 );
	}
	return fuse < minimum ? minimum : fuse;
}

qboolean G_HotPotato_Shielded( int clientNum ) {
	return ( g_gametype.integer == GT_HOTPOTATO && clientNum >= 0 && clientNum < MAX_CLIENTS &&
		level.potatoShieldEnd[clientNum] > level.time ) ? qtrue : qfalse;
}

static void G_HotPotato_SendState( void ) {
	char shields[96];
	int i, n = 0;

	shields[0] = '\0';
	for ( i = 0; i < level.maxclients && n < HOTPOTATO_MAX_SHIELDS; i++ ) {
		if ( G_HotPotato_Shielded( i ) ) {
			Q_strcat( shields, sizeof( shields ), va( " %i %i", i, level.potatoShieldEnd[i] ) );
			n++;
		}
	}
	for ( ; n < HOTPOTATO_MAX_SHIELDS; n++ )
		Q_strcat( shields, sizeof( shields ), " -1 0" );
	trap_SetConfigstring( CS_HOTPOTATO, va( "%i %i %i %i %i%s", level.potatoCarrier,
		level.potatoCarrier >= 0 ? level.potatoFuseEnd : 0, level.potatoRound, level.potatoFuseLength,
		level.potatoShieldItem ? 1 : 0, shields ) );
}

static void G_HotPotato_RemoveShieldItem( void ) {
	if ( level.potatoShieldItem ) {
		G_FreeEntity( level.potatoShieldItem );
		level.potatoShieldItem = NULL;
	}
}

/* at the start: which bombs bring a shield pickup. Only bombs handed out to
 * three or more cars, so the last duel never gets one. */
static void G_HotPotato_PlanShields( int alive ) {
	int want = g_hotPotatoShields.integer, slots = alive - 2, i, j, pick, taken;

	level.potatoShieldsPlanned = level.potatoShieldsSpawned = 0;
	level.potatoShieldSpawnTime = 0;
	if ( want > HOTPOTATO_MAX_SHIELDS ) want = HOTPOTATO_MAX_SHIELDS;
	if ( want > slots ) want = slots;
	for ( i = 0; i < want; i++ ) {
		/* a bomb from 1 .. slots not drawn yet */
		do {
			pick = 1 + rand() % slots;
			for ( taken = 0, j = 0; j < i; j++ )
				if ( level.potatoShieldBombs[j] == pick ) taken = 1;
		} while ( taken );
		level.potatoShieldBombs[i] = pick;
	}
	level.potatoShieldsPlanned = want;
}

static void G_HotPotato_ShieldTouch( gentity_t *self, gentity_t *other, trace_t *trace ) {
	int n, msec;

	if ( !other || !other->client || self != level.potatoShieldItem || level.finishRaceTime )
		return;
	n = other->s.number;
	if ( n == level.potatoCarrier || !G_HotPotato_Alive( n ) || G_HotPotato_Shielded( n ) )
		return;
	msec = ( g_hotPotatoShieldTime.integer > 0 ? g_hotPotatoShieldTime.integer : 20 ) * 1000;
	level.potatoShieldEnd[n] = level.time + msec;
	G_AddEvent( other, EV_GENERAL_SOUND, G_SoundIndex( "sound/items/protect.ogg" ) );
	G_HotPotato_RemoveShieldItem();
	G_HotPotato_SendState();
	trap_SendServerCommand( -1, va( "print \"%s took the bomb shield: safe for %i seconds.\n\"",
		other->client->pers.netname, msec / 1000 ) );
}

/* the pickup on a deathmatch spawn point well away from the cars */
static void G_HotPotato_SpawnShield( void ) {
	gentity_t *spot = NULL, *best = NULL, *ent, *te;
	gentity_t *good[64];
	int list[MAX_CLIENTS], count, i, nGood = 0;
	float d, nearest, bestNearest = -1.0f;
	vec3_t start, end, origin;
	trace_t tr;

	count = G_HotPotato_AliveList( list );
	while ( ( spot = G_Find( spot, FOFS( classname ), "info_player_deathmatch" ) ) != NULL ) {
		nearest = 1.0e9f;
		for ( i = 0; i < count; i++ ) {
			d = Distance( spot->s.origin, g_entities[list[i]].r.currentOrigin );
			if ( d < nearest ) nearest = d;
		}
		if ( nearest >= HOTPOTATO_SHIELD_CLEAR && nGood < 64 )
			good[nGood++] = spot;
		if ( nearest > bestNearest ) {
			bestNearest = nearest;
			best = spot;
		}
	}
	if ( nGood )
		best = good[rand() % nGood];
	if ( !best )
		return;

	/* stand it on the floor under the spot */
	VectorCopy( best->s.origin, start );
	start[2] += 16.0f;
	VectorCopy( start, end );
	end[2] -= 512.0f;
	trap_Trace( &tr, start, NULL, NULL, end, ENTITYNUM_NONE, MASK_PLAYERSOLID & ~CONTENTS_BODY );
	if ( tr.fraction < 1.0f )
		VectorCopy( tr.endpos, origin );
	else
		VectorCopy( best->s.origin, origin );
	origin[2] += HOTPOTATO_SHIELD_HOVER;

	ent = G_Spawn();
	ent->classname = "hotpotato_shield";
	ent->s.eType = ET_GENERAL;
	ent->s.modelindex = G_ModelIndex( HOTPOTATO_SHIELD_MODEL );
	VectorSet( ent->r.mins, -28.0f, -28.0f, -36.0f );
	VectorSet( ent->r.maxs, 28.0f, 28.0f, 28.0f );
	ent->r.contents = CONTENTS_TRIGGER;
	ent->touch = G_HotPotato_ShieldTouch;
	G_SetOrigin( ent, origin );
	/* it bobs and turns on the clients */
	ent->s.pos.trType = TR_SINE;
	ent->s.pos.trTime = level.time;
	ent->s.pos.trDuration = 2000;
	VectorSet( ent->s.pos.trDelta, 0.0f, 0.0f, 4.0f );
	ent->s.apos.trType = TR_LINEAR;
	ent->s.apos.trTime = level.time;
	VectorSet( ent->s.apos.trDelta, 0.0f, 90.0f, 0.0f );
	trap_LinkEntity( ent );
	level.potatoShieldItem = ent;
	level.potatoShieldsSpawned++;

	te = G_TempEntity( origin, EV_GLOBAL_SOUND );
	te->s.eventParm = G_SoundIndex( "sound/items/poweruprespawn.ogg" );
	te->r.svFlags |= SVF_BROADCAST;
	G_HotPotato_SendState();
	trap_SendServerCommand( -1, "print \"A bomb shield has appeared.\n\"" );
}

/* every frame of the match: the pickup appears when due, goes with the last
 * duel, and shields wear off */
static void G_HotPotato_ShieldFrame( int alive ) {
	int i;
	qboolean changed = qfalse;

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( level.potatoShieldEnd[i] && level.time >= level.potatoShieldEnd[i] ) {
			level.potatoShieldEnd[i] = 0;
			if ( G_HotPotato_Alive( i ) )
				G_AddEvent( &g_entities[i], EV_GENERAL_SOUND, G_SoundIndex( "sound/items/wearoff.ogg" ) );
			changed = qtrue;
		} else if ( level.potatoShieldEnd[i] && !G_HotPotato_Alive( i ) ) {
			level.potatoShieldEnd[i] = 0;
			changed = qtrue;
		}
	}
	if ( alive <= 2 ) {
		level.potatoShieldSpawnTime = 0;
		if ( level.potatoShieldItem ) {
			G_HotPotato_RemoveShieldItem();
			changed = qtrue;
		}
	} else if ( level.potatoShieldSpawnTime && level.time >= level.potatoShieldSpawnTime ) {
		level.potatoShieldSpawnTime = 0;
		G_HotPotato_RemoveShieldItem();
		G_HotPotato_SpawnShield();
		changed = qfalse;	/* sent */
	}
	if ( changed )
		G_HotPotato_SendState();
}

/* a new bomb is out: is it one that brings a shield? It appears a random
 * while into the bomb, but at least six seconds before it goes off. */
static void G_HotPotato_ShieldBomb( void ) {
	int i, spread;

	for ( i = 0; i < level.potatoShieldsPlanned; i++ ) {
		if ( level.potatoShieldBombs[i] != level.potatoRound )
			continue;
		spread = level.potatoFuseLength - 8000;
		level.potatoShieldSpawnTime = level.time + 2000 + ( spread > 0 ? rand() % spread : 0 );
	}
}

static void G_HotPotato_Give( int clientNum, int from ) {
	level.potatoCarrier = clientNum;
	level.potatoLastGiver = from;
	level.potatoPassTime = level.time;
	G_HotPotato_SendState();
	G_Spectator_BombPassed( from, clientNum );	/* the bomb cam goes along */
}

/* G_InitGame, and whenever a match starts again */
void G_HotPotato_Init( void ) {
	level.potatoCarrier = -1;
	level.potatoLastGiver = -1;
	level.potatoFuseEnd = 0;
	level.potatoNextBomb = 0;
	level.potatoRound = 0;
	level.potatoStarted = qfalse;
	memset( level.potatoShieldEnd, 0, sizeof( level.potatoShieldEnd ) );
	level.potatoShieldsPlanned = level.potatoShieldsSpawned = 0;
	level.potatoShieldSpawnTime = 0;
	G_HotPotato_RemoveShieldItem();
	if ( g_gametype.integer == GT_HOTPOTATO )
		G_HotPotato_SendState();
}

static void G_HotPotato_Explode( void ) {
	gentity_t *carrier = &g_entities[level.potatoCarrier];
	int list[MAX_CLIENTS], count, i;

	/* the bomb is gone before anything else happens: AddScore and G_Damage
	 * run CheckExitRules, which comes back here */
	level.potatoCarrier = -1;
	level.potatoNextBomb = level.time + HOTPOTATO_ROUND_PAUSE;
	G_HotPotato_SendState();

	/* the others survived this bomb */
	count = G_HotPotato_AliveList( list );
	for ( i = 0; i < count; i++ ) {
		if ( list[i] != carrier->s.number )
			AddScore( &g_entities[list[i]], g_entities[list[i]].r.currentOrigin, 1 );
	}

	G_TempEntity( carrier->client->ps.origin, EV_EXPLOSION );
	G_Damage( carrier, carrier, carrier, NULL, carrier->client->ps.origin, 100000,
		DAMAGE_NO_PROTECTION, MOD_HOTPOTATO );
}

/* CheckExitRules while the match runs: hands out bombs and blows them up */
void G_HotPotato_Frame( void ) {
	int list[MAX_CLIENTS], count, i, n;

	if ( g_gametype.integer != GT_HOTPOTATO || !level.startRaceTime || level.finishRaceTime )
		return;
	if ( !level.potatoStarted ) {
		level.potatoStarted = qtrue;
		level.potatoCarrier = -1;
		level.potatoRound = 0;
		level.potatoNextBomb = level.startRaceTime + HOTPOTATO_FIRST_BOMB;
		G_HotPotato_PlanShields( G_HotPotato_AliveList( NULL ) );
		G_HotPotato_SendState();
	}
	G_HotPotato_ShieldFrame( G_HotPotato_AliveList( NULL ) );

	/* the carrier left, fell off the map or was put to spectate */
	if ( level.potatoCarrier >= 0 && !G_HotPotato_Alive( level.potatoCarrier ) ) {
		level.potatoCarrier = -1;
		level.potatoNextBomb = level.time + HOTPOTATO_ROUND_PAUSE;
		G_HotPotato_SendState();
	}

	if ( level.potatoCarrier >= 0 ) {
		if ( level.time >= level.potatoFuseEnd )
			G_HotPotato_Explode();
		return;
	}

	count = G_HotPotato_AliveList( list );
	if ( count < 2 || !level.potatoNextBomb || level.time < level.potatoNextBomb )
		return;

	level.potatoRound++;
	level.potatoNextBomb = 0;
	level.potatoFuseLength = G_HotPotato_FuseSeconds( count ) * 1000;
	level.potatoFuseEnd = level.time + level.potatoFuseLength;
	/* not to a shielded car, unless every car is */
	for ( i = 0, n = 0; i < count; i++ )
		if ( !G_HotPotato_Shielded( list[i] ) )
			list[n++] = list[i];
	if ( !n )
		n = G_HotPotato_AliveList( list );
	G_HotPotato_Give( list[rand() % n], -1 );
	G_HotPotato_ShieldBomb();
	trap_SendServerCommand( -1, va( "print \"Bomb %i: %s has it, %i seconds.\n\"", level.potatoRound,
		level.clients[level.potatoCarrier].pers.netname, level.potatoFuseLength / 1000 ) );
}

/* ClientThink, after Pmove: a hard enough hit between the carrier and another
 * car hands the bomb on, whoever rammed whom */
void G_HotPotato_VehicleContact( gentity_t *self, const vehicleCollisionContact_t *contact ) {
	gentity_t *other;
	int carrier, taker;
	float mass;

	if ( g_gametype.integer != GT_HOTPOTATO || level.potatoCarrier < 0 || level.finishRaceTime ||
		!self || !self->client || !contact || !contact->valid ||
		contact->otherEnt < 0 || contact->otherEnt >= MAX_CLIENTS ||
		contact->normalImpulse <= 0.0f || contact->normalImpulse >= 1.0e9f )
		return;
	other = &g_entities[contact->otherEnt];
	carrier = level.potatoCarrier;
	if ( self->s.number == carrier )
		taker = other->s.number;
	else if ( other->s.number == carrier )
		taker = self->s.number;
	else
		return;
	if ( !G_HotPotato_Alive( carrier ) || !G_HotPotato_Alive( taker ) )
		return;
	if ( taker == level.potatoLastGiver && level.time - level.potatoPassTime < HOTPOTATO_PASS_BACK )
		return;
	if ( G_HotPotato_Shielded( taker ) )
		return;		/* the shield: the bomb stays where it is */

	/* the lighter car's change of speed: a touch is no ram */
	mass = self->client->car.sBody.mass;
	if ( other->client && other->client->car.sBody.mass > 0.0f &&
		( mass <= 0.0f || other->client->car.sBody.mass < mass ) )
		mass = other->client->car.sBody.mass;
	if ( mass <= 0.0f || contact->normalImpulse / mass < HOTPOTATO_PASS_SPEED )
		return;

	level.clients[carrier].potatoPasses++;
	G_Profile_RecordHotPotatoPass( &level.clients[carrier] );
	G_HotPotato_Give( taker, carrier );
}

/* cars take damage only from the bomb and the map */
qboolean G_HotPotato_BlockDamage( gentity_t *targ, int mod ) {
	if ( g_gametype.integer != GT_HOTPOTATO || !targ || !targ->client )
		return qfalse;
	switch ( mod ) {
	case MOD_HOTPOTATO:
	case MOD_TRIGGER_HURT:
	case MOD_LAVA:
	case MOD_SLIME:
	case MOD_WATER:
	case MOD_CRUSH:
	case MOD_SUICIDE:
	case MOD_TELEFRAG:
	case MOD_HIGH_FORCES:	/* the physics' way out of an impossible state */
	case MOD_UPSIDEDOWN:	/* a car on its roof is out, as in the other modes */
		return qfalse;
	default:
		return g_hotPotatoWeapons.integer ? ( mod == MOD_VEHICLE_COLLISION || mod == MOD_WORLD_COLLISION ||
			mod == MOD_FALLING ) : qtrue;
	}
}

/* without g_hotPotatoWeapons only turbo pickups stay on the map */
qboolean G_HotPotato_ItemDisabled( gitem_t *item ) {
	if ( g_gametype.integer != GT_HOTPOTATO || g_hotPotatoWeapons.integer || !item )
		return qfalse;
	if ( item->giType == IT_POWERUP && item->giTag == PW_TURBO )
		return qfalse;
	if ( item->giType == IT_HOLDABLE && item->giTag == HI_TURBO )
		return qfalse;
	return qtrue;
}

void G_HotPotato_ClientSpawn( gentity_t *ent ) {
	if ( g_gametype.integer != GT_HOTPOTATO || !ent || !ent->client || g_hotPotatoWeapons.integer )
		return;
	ent->client->ps.stats[STAT_WEAPONS] = 0;
	ent->client->ps.weapon = WP_NONE;
}
