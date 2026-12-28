/*
===========================================================================
Copyright (C) 2026 Q3Rally Team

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
/*
===========================================================================
End-screen replay

The moment that decided the match plays again behind the end screen.

While the match runs, every REPLAY_STEP ms the server keeps what it sends
of the cars, missiles, the events worth seeing (BG_ReplayEvent) and the
moving map objects: their entityState_t, in a ring of REPLAY_RING_MS. The
moment marks the window, REPLAY_PRE before it and REPLAY_POST after:

- a race: the winner over the line (the first one only);
- elsewhere: a team scoring (CTF, Autoball) before a car blowing up or a
  frag, the last one of each; nothing at all: the last seconds.

At the intermission copies of those entities (replayCopy, EF_REPLAY) act
the window out again in a loop, REPLAY_GAP of nothing between two runs.
The real ones are hidden meanwhile. Each player event of a copy gets its
own sequence bits, so events fire once a run and none from before the
window. CS_REPLAY tells cgame "loopStart length moment focus kind": the
level time the run starts, its length and the moment in it (ms), the copy
to keep the camera on (-1 none) and REPLAY_KIND_*. A car copy carrying
the Hot Potato bomb has the fuse left in otherEntityNum2 (1/10 s, +1).
===========================================================================
*/

#include "g_local.h"

#define REPLAY_STEP			50			/* ms between two kept frames */
#define REPLAY_RING_MS		30000
#define REPLAY_FRAMES		( REPLAY_RING_MS / REPLAY_STEP + 8 )
#define REPLAY_POOL			24576		/* kept entity states, all frames */
#define REPLAY_FRAME_MAX	192			/* entities in one frame */
#define REPLAY_PRE			14000		/* before the moment */
#define REPLAY_POST			4000		/* after it (a finished car goes after RACE_OBSERVER_DELAY) */
#define REPLAY_MIN			4000		/* shorter: no replay */
#define REPLAY_GAP			1000		/* between two runs */
#define REPLAY_MAX_COPIES	160
#define REPLAY_SPARE_ENTS	64			/* entity slots left for the game */

typedef struct {
	int		time;
	int		first;			/* in the pool, counted on */
	int		count;
	int		potatoCarrier;	/* -1 none */
	int		potatoLeft;		/* ms of fuse */
} replayFrame_t;

typedef struct {
	gentity_t	*ent;
	int			source;			/* the entity it copies */
	int			lastEvent;		/* the source's last event value */
	int			event;			/* the copy's */
	int			sequence;
	qboolean	skip;			/* an event entity already there at the start of a run */
} replayCopy_t;

static struct {
	replayFrame_t	frames[REPLAY_FRAMES];
	int				frameHead;		/* the next frame to write */
	int				frameCount;
	entityState_t	pool[REPLAY_POOL];
	int				poolHead;		/* the next state to write, counted on */
	int				nextRecord;
	qboolean		frozen;			/* no more recording */

	/* the moment */
	int				momentTime;
	int				momentEnt;
	int				momentKind;
	int				momentRank;		/* a later moment of a lower rank does not replace it */
	int				freezeAt;		/* a race: keep recording until then */
	qboolean		alive[MAX_CLIENTS];
	int				captures[MAX_CLIENTS];
	int				teamScores[TEAM_NUM_TEAMS];
	qboolean		scanned;

	/* playing */
	qboolean		playing;
	int				firstFrame, lastFrame;	/* in the ring, from the oldest */
	int				startTime, endTime;		/* recorded level times */
	int				loopStart;
	int				copyOf[MAX_GENTITIES];	/* the copy of a source, -1 none */
	replayCopy_t	copies[REPLAY_MAX_COPIES];
	int				copyCount;
	int				focusSource;
	char			info[MAX_STRING_CHARS];
} replay;

static replayFrame_t *G_Replay_Frame_At( int index ) {
	int oldest = ( replay.frameHead - replay.frameCount + REPLAY_FRAMES ) % REPLAY_FRAMES;
	return &replay.frames[( oldest + index ) % REPLAY_FRAMES];
}

static entityState_t *G_Replay_State( const replayFrame_t *f, int i ) {
	return &replay.pool[( f->first + i ) % REPLAY_POOL];
}

void G_Replay_Init( void ) {
	memset( &replay, 0, sizeof( replay ) );
	replay.momentTime = 0;
	replay.momentEnt = -1;
	replay.focusSource = -1;
	trap_SetConfigstring( CS_REPLAY, "" );
}

qboolean G_Replay_Playing( void ) {
	return replay.playing;
}

/* what goes in the recording */
static qboolean G_Replay_Wanted( const gentity_t *ent ) {
	int type = ent->s.eType;

	if ( !ent->inuse || !ent->r.linked || ent->replayCopy || ( ent->r.svFlags & SVF_NOCLIENT ) )
		return qfalse;
	if ( ent->r.svFlags & SVF_SINGLECLIENT )
		return qfalse;				/* the wheel entities and the like: for their owner only */
	if ( type >= ET_EVENTS )
		return BG_ReplayEvent( type - ET_EVENTS );
	switch ( type ) {
	case ET_PLAYER:
	case ET_MISSILE:
		return qtrue;
	case ET_INVISIBLE:				/* a car blown up: its event, then nothing */
		return ent->client && ent->s.event && BG_ReplayEvent( ent->s.event & ~EV_EVENT_BITS );
	case ET_GENERAL:				/* a missile that went off */
		return ent->freeAfterEvent && ent->s.event && BG_ReplayEvent( ent->s.event & ~EV_EVENT_BITS );
	case ET_SCRIPTED:				/* the props that move, the Autoball ball */
		return ent->moveable;
	default:
		return qfalse;
	}
}

/* the moment worth seeing; a lower rank never replaces a higher one still
 * in the ring */
static void G_Replay_Moment( int entityNum, int kind, int rank ) {
	if ( replay.freezeAt )
		return;						/* the race winner: that's it */
	if ( replay.momentTime && rank < replay.momentRank &&
	     level.time - replay.momentTime < REPLAY_RING_MS - REPLAY_PRE )
		return;
	replay.momentTime = level.time;
	replay.momentEnt = entityNum;
	replay.momentKind = kind;
	replay.momentRank = rank;
	if ( kind == REPLAY_KIND_FINISH )
		replay.freezeAt = level.time + REPLAY_POST;
	if ( g_developer.integer )
		G_Printf( "Replay moment: entity %i, kind %i\n", entityNum, kind );
}

/* the moments, from what changed since the last frame */
static void G_Replay_Scan( void ) {
	int i, team;
	gclient_t *cl;
	qboolean race = BG_GametypeIsRace( g_gametype.integer );

	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t *ent = &g_entities[i];
		qboolean alive, own;

		cl = &level.clients[i];
		if ( cl->pers.connected != CON_CONNECTED ) {
			replay.alive[i] = qfalse;
			continue;
		}
		/* a follower's playerState is the car it follows (ClientEndFrame) */
		own = cl->sess.sessionTeam != TEAM_SPECTATOR && cl->sess.spectatorState != SPECTATOR_FOLLOW &&
		      !( cl->ps.pm_flags & PMF_FOLLOW ) ? qtrue : qfalse;
		/* a race: the winner crossing the line */
		if ( race && own && cl->finishRaceTime && !replay.freezeAt && ent->health > 0 &&
		     cl->ps.stats[STAT_POSITION] == 1 && level.time - cl->finishRaceTime < 1000 ) {
			G_Replay_Moment( i, REPLAY_KIND_FINISH, 3 );
		}
		alive = own && ent->health > 0 && ent->s.eType == ET_PLAYER;
		if ( replay.scanned && replay.alive[i] && ent->health <= 0 )
			G_Replay_Moment( i, REPLAY_KIND_CRASH, 1 );
		replay.alive[i] = alive;
		if ( replay.scanned && own && cl->ps.persistant[PERS_CAPTURES] > replay.captures[i] )
			G_Replay_Moment( i, REPLAY_KIND_SCORE, 2 );
		if ( own )
			replay.captures[i] = cl->ps.persistant[PERS_CAPTURES];
	}
	/* a goal: the ball */
	for ( team = TEAM_RED; team <= TEAM_BLUE; team++ ) {
		if ( replay.scanned && level.teamScores[team] > replay.teamScores[team] &&
		     g_gametype.integer == GT_AUTOBALL ) {
			gentity_t *ball = G_Find( NULL, FOFS( classname ), "autoball_ball" );
			G_Replay_Moment( ball ? ball->s.number : -1, REPLAY_KIND_SCORE, 2 );
		}
		replay.teamScores[team] = level.teamScores[team];
	}
	replay.scanned = qtrue;
}

static void G_Replay_Record( void ) {
	replayFrame_t *f;
	int i, count = 0, need = 0;
	gentity_t *ent;

	for ( i = 0, ent = g_entities; i < level.num_entities; i++, ent++ ) {
		if ( G_Replay_Wanted( ent ) )
			need++;
	}
	if ( need > REPLAY_FRAME_MAX )
		need = REPLAY_FRAME_MAX;

	/* make room: the oldest frames go */
	while ( replay.frameCount && ( replay.frameCount >= REPLAY_FRAMES ||
	        replay.poolHead + need - G_Replay_Frame_At( 0 )->first > REPLAY_POOL ) ) {
		replay.frameCount--;
	}

	f = &replay.frames[replay.frameHead];
	f->time = level.time;
	f->first = replay.poolHead;
	for ( i = 0, ent = g_entities; i < level.num_entities && count < need; i++, ent++ ) {
		if ( !G_Replay_Wanted( ent ) )
			continue;
		replay.pool[( f->first + count ) % REPLAY_POOL] = ent->s;
		count++;
	}
	f->count = count;
	f->potatoCarrier = -1;
	f->potatoLeft = 0;
	if ( g_gametype.integer == GT_HOTPOTATO && level.potatoCarrier >= 0 && level.potatoFuseEnd > level.time ) {
		f->potatoCarrier = level.potatoCarrier;
		f->potatoLeft = level.potatoFuseEnd - level.time;
	}
	replay.poolHead += count;
	replay.frameHead = ( replay.frameHead + 1 ) % REPLAY_FRAMES;
	replay.frameCount++;
}

/* the frame shown at a recorded time: the last one not after it */
static int G_Replay_FindFrame( int time ) {
	int lo = replay.firstFrame, hi = replay.lastFrame, mid;

	while ( lo < hi ) {
		mid = ( lo + hi + 1 ) / 2;
		if ( G_Replay_Frame_At( mid )->time <= time )
			lo = mid;
		else
			hi = mid - 1;
	}
	return lo;
}

static void G_Replay_SetInfo( void ) {
	int focus = -1;

	if ( replay.focusSource >= 0 && replay.copyOf[replay.focusSource] >= 0 )
		focus = replay.copies[replay.copyOf[replay.focusSource]].ent->s.number;
	Com_sprintf( replay.info, sizeof( replay.info ), "%i %i %i %i %i", replay.loopStart,
	             replay.endTime - replay.startTime,
	             replay.momentTime ? replay.momentTime - replay.startTime : -1, focus, replay.momentKind );
	trap_SetConfigstring( CS_REPLAY, replay.info );
	if ( g_developer.integer )
		G_Printf( "Replay run at %i: %s\n", level.time, replay.info );
}

static void G_Replay_HideAll( void ) {
	int i;

	for ( i = 0; i < replay.copyCount; i++ ) {
		if ( replay.copies[i].ent->r.linked )
			trap_UnlinkEntity( replay.copies[i].ent );
	}
}

/* the intermission: the copies, from the window round the moment */
void G_Replay_Begin( void ) {
	int i, k, end, start, free, room;
	gentity_t *ent;

	if ( replay.playing || !g_endReplay.integer || !replay.frameCount )
		return;
	replay.frozen = qtrue;

	end = G_Replay_Frame_At( replay.frameCount - 1 )->time;
	if ( replay.momentTime && replay.momentTime >= G_Replay_Frame_At( 0 )->time ) {
		if ( end > replay.momentTime + REPLAY_POST )
			end = replay.momentTime + REPLAY_POST;
		start = replay.momentTime - REPLAY_PRE;
	} else {
		/* nothing to show: the last seconds, the leader in view */
		replay.momentTime = 0;
		replay.momentKind = REPLAY_KIND_LAST;
		replay.momentEnt = level.sortedClients[0];
		start = end - REPLAY_PRE - REPLAY_POST;
	}
	if ( start < G_Replay_Frame_At( 0 )->time )
		start = G_Replay_Frame_At( 0 )->time;
	/* not from before the start: the intro, the grid */
	if ( level.startRaceTime && start < level.startRaceTime && end - level.startRaceTime >= REPLAY_MIN )
		start = level.startRaceTime;
	if ( end - start < REPLAY_MIN )
		return;

	replay.firstFrame = 0;
	replay.lastFrame = replay.frameCount - 1;
	replay.firstFrame = G_Replay_FindFrame( start );
	replay.lastFrame = G_Replay_FindFrame( end );
	replay.startTime = G_Replay_Frame_At( replay.firstFrame )->time;
	replay.endTime = G_Replay_Frame_At( replay.lastFrame )->time;
	if ( replay.endTime - replay.startTime < REPLAY_MIN )
		return;

	/* the entity slots there are to spare */
	free = ENTITYNUM_MAX_NORMAL - level.num_entities;
	for ( i = MAX_CLIENTS, ent = &g_entities[MAX_CLIENTS]; i < level.num_entities; i++, ent++ ) {
		if ( !ent->inuse )
			free++;
	}
	room = free - REPLAY_SPARE_ENTS;
	if ( room > REPLAY_MAX_COPIES )
		room = REPLAY_MAX_COPIES;

	for ( i = 0; i < MAX_GENTITIES; i++ )
		replay.copyOf[i] = -1;
	replay.copyCount = 0;
	for ( k = replay.firstFrame; k <= replay.lastFrame; k++ ) {
		replayFrame_t *f = G_Replay_Frame_At( k );
		for ( i = 0; i < f->count; i++ ) {
			entityState_t *s = G_Replay_State( f, i );
			replayCopy_t *c;

			if ( replay.copyOf[s->number] >= 0 || replay.copyCount >= room )
				continue;
			c = &replay.copies[replay.copyCount];
			memset( c, 0, sizeof( *c ) );
			c->ent = G_Spawn();
			c->ent->classname = "replay_copy";
			c->ent->replayCopy = qtrue;
			c->ent->r.svFlags = SVF_BROADCAST;
			c->ent->r.contents = 0;
			c->source = s->number;
			replay.copyOf[s->number] = replay.copyCount++;
		}
	}
	if ( !replay.copyCount )
		return;

	/* the real ones step aside (the cars already have) */
	for ( i = 0, ent = g_entities; i < level.num_entities; i++, ent++ ) {
		if ( !ent->inuse || ent->replayCopy )
			continue;
		if ( ent->s.eType == ET_MISSILE || ( ent->s.eType == ET_SCRIPTED && ent->moveable ) )
			ent->r.svFlags |= SVF_NOCLIENT;
	}

	replay.focusSource = replay.momentEnt;
	replay.playing = qtrue;
	replay.loopStart = level.time + REPLAY_GAP;
	G_Replay_SetInfo();
	G_Printf( "End replay: %.1f s, %i entities, on %i (kind %i)\n", ( replay.endTime - replay.startTime ) * 0.001f,
	          replay.copyCount, replay.momentEnt, replay.momentKind );
}

/* a copy's player event: once a run, none from before the window */
static int G_Replay_Event( replayCopy_t *c, int event, qboolean first ) {
	if ( first ) {
		c->lastEvent = event;
		c->event = 0;
		return 0;
	}
	if ( event != c->lastEvent ) {
		c->lastEvent = event;
		if ( ( event & ~EV_EVENT_BITS ) && BG_ReplayEvent( event & ~EV_EVENT_BITS ) ) {
			c->sequence++;
			c->event = ( event & ~EV_EVENT_BITS ) | ( ( c->sequence & 3 ) << 8 );
		}
	}
	return c->event;
}

static void G_Replay_Play( void ) {
	int t, now, k, i, n, shift;
	replayFrame_t *a, *b;
	float frac;
	qboolean first, present[REPLAY_MAX_COPIES];

	t = level.time - replay.loopStart;
	if ( t < 0 ) {
		G_Replay_HideAll();
		return;
	}
	now = replay.startTime + t;
	if ( now > replay.endTime ) {
		G_Replay_HideAll();
		replay.loopStart = level.time + REPLAY_GAP;
		G_Replay_SetInfo();
		return;
	}
	first = t < REPLAY_STEP ? qtrue : qfalse;
	k = G_Replay_FindFrame( now );
	a = G_Replay_Frame_At( k );
	b = k < replay.lastFrame ? G_Replay_Frame_At( k + 1 ) : a;
	frac = b->time > a->time ? (float)( now - a->time ) / (float)( b->time - a->time ) : 0.0f;
	shift = level.time - now;

	memset( present, 0, sizeof( present ) );
	for ( i = 0; i < a->count; i++ ) {
		entityState_t *s = G_Replay_State( a, i ), *next = NULL, out;
		replayCopy_t *c;
		gentity_t *ent;
		int ci = replay.copyOf[s->number], j;

		if ( ci < 0 )
			continue;
		c = &replay.copies[ci];
		ent = c->ent;
		present[ci] = qtrue;
		/* an event already going when the run starts: not again */
		if ( first )
			c->skip = s->eType >= ET_EVENTS || ( s->eType == ET_GENERAL && s->event );
		if ( c->skip )
			continue;

		out = *s;
		for ( j = 0; b != a && j < b->count; j++ ) {
			entityState_t *o = G_Replay_State( b, j );
			if ( o->number == s->number && o->eType == s->eType ) {
				next = o;
				break;
			}
		}
		/* between two kept frames */
		if ( next && frac > 0.0f && !( ( s->eFlags ^ next->eFlags ) & EF_TELEPORT_BIT ) ) {
			if ( s->pos.trType == TR_INTERPOLATE || s->pos.trType == TR_LINEAR_STOP ) {
				for ( n = 0; n < 3; n++ ) {
					out.pos.trBase[n] = s->pos.trBase[n] + frac * ( next->pos.trBase[n] - s->pos.trBase[n] );
					out.pos.trDelta[n] = s->pos.trDelta[n] + frac * ( next->pos.trDelta[n] - s->pos.trDelta[n] );
				}
			}
			if ( s->apos.trType == TR_INTERPOLATE || s->apos.trType == TR_LINEAR_STOP ) {
				for ( n = 0; n < 3; n++ )
					out.apos.trBase[n] = LerpAngle( s->apos.trBase[n], next->apos.trBase[n], frac );
			}
		}
		/* its times, to now */
		if ( out.pos.trType != TR_STATIONARY && out.pos.trType != TR_INTERPOLATE )
			out.pos.trTime += shift;
		if ( out.apos.trType != TR_STATIONARY && out.apos.trType != TR_INTERPOLATE )
			out.apos.trTime += shift;

		out.number = ent->s.number;
		out.eFlags |= EF_REPLAY;
		out.solid = 0;			/* nothing for cgame's traces (its camera) */
		if ( out.eType < ET_EVENTS )
			out.event = G_Replay_Event( c, s->event, first );
		if ( ( out.eType >= ET_EVENTS || out.eType == ET_GENERAL ) &&
		     out.otherEntityNum >= 0 && out.otherEntityNum < MAX_GENTITIES && replay.copyOf[out.otherEntityNum] >= 0 )
			out.otherEntityNum = replay.copies[replay.copyOf[out.otherEntityNum]].ent->s.number;
		if ( out.groundEntityNum >= 0 && out.groundEntityNum < ENTITYNUM_MAX_NORMAL &&
		     replay.copyOf[out.groundEntityNum] >= 0 )
			out.groundEntityNum = replay.copies[replay.copyOf[out.groundEntityNum]].ent->s.number;
		if ( out.eType == ET_PLAYER ) {
			out.otherEntityNum2 = 0;
			if ( a->potatoCarrier == s->number && s->number == s->clientNum ) {
				int left = a->potatoLeft - ( now - a->time );
				if ( left > 0 )
					out.otherEntityNum2 = Com_Clamp( 1, ( 1 << GENTITYNUM_BITS ) - 1, left / 100 + 1 );
			}
		}

		ent->s = out;
		VectorCopy( out.pos.trBase, ent->r.currentOrigin );
		if ( out.pos.trType != TR_INTERPOLATE && out.pos.trType != TR_STATIONARY )
			BG_EvaluateTrajectory( &out.pos, level.time, ent->r.currentOrigin );
		VectorCopy( out.apos.trBase, ent->r.currentAngles );
		VectorSet( ent->r.mins, -8, -8, -8 );
		VectorSet( ent->r.maxs, 8, 8, 8 );
		ent->r.contents = 0;
		ent->r.svFlags = SVF_BROADCAST;
		trap_LinkEntity( ent );
	}
	for ( i = 0; i < replay.copyCount; i++ ) {
		if ( !present[i] ) {
			replay.copies[i].skip = qfalse;
			if ( replay.copies[i].ent->r.linked )
				trap_UnlinkEntity( replay.copies[i].ent );
		}
	}
}

/* every server frame, after the cars moved */
void G_Replay_Frame( void ) {
	if ( replay.playing ) {
		G_Replay_Play();
		return;
	}
	if ( replay.frozen || level.intermissiontime || level.restarted )
		return;
	if ( !g_endReplay.integer )
		return;
	if ( level.time < replay.nextRecord )
		return;
	replay.nextRecord = level.time - replay.nextRecord > REPLAY_STEP ? level.time + REPLAY_STEP :
	                    replay.nextRecord + REPLAY_STEP;
	G_Replay_Scan();
	G_Replay_Record();
	if ( replay.freezeAt && level.time >= replay.freezeAt )
		replay.frozen = qtrue;		/* the winner's run is in: keep it */
}
