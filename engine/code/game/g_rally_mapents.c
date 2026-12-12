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

#include "g_local.h"
#include "g_profile.h"

/* Report a later gate without advancing race progress. Previous gates can be
   touched while manoeuvring and are not evidence of a missed checkpoint. */
static void G_RallyWarnMissedCheckpoint( gentity_t *gate, gentity_t *car ) {
	gclient_t *client = car->client;
	if ( !client || !level.startRaceTime || level.time < level.startRaceTime ||
		client->finishRaceTime || client->ps.pm_type != PM_NORMAL ||
		client->sess.sessionTeam == TEAM_SPECTATOR ||
		( car->r.svFlags & SVF_BOT ) || car->number < 1 ||
		gate->number <= car->number ||
		( client->checkpointWarningTime && level.time < client->checkpointWarningTime ) ) {
		return;
	}
	/* A shared start/finish is numbered as the last gate, but is also crossed
	   when starting a lap. With no checkpoint cleared since the lap began,
	   this contact alone is not evidence of a skipped gate (including lingering
	   contacts after a valid lap finish). Sprint finish gates are unambiguous. */
	if ( gate == level.finishEnt && !level.sprintTrack && car->number == 1 &&
		client->lastCheckpointTime == client->lapStartTime ) {
		return;
	}
	client->checkpointWarningTime = level.time + 4000;
	trap_SendServerCommand( car->s.number, va(
		"cp \"CHECKPOINT MISSED\nReturn to checkpoint %i\"", car->number ) );
}

static void G_RallyRecordSplitTime( gentity_t *ent, int timestamp ) {
	gclient_t *client;
	int splitDuration;
	int i;

	if ( !ent ) {
		return;
	}

	client = ent->client;
	if ( !client ) {
		return;
	}

	if ( client->lastCheckpointTime <= 0 || timestamp <= client->lastCheckpointTime ) {
		return;
	}

	/* Keep a short shared split history on clients for leaderboard time gaps. */
	if ( isRallyRace() && ent->currentLap > 0 && ent->number > 0 ) {
		trap_SendServerCommand( -1, va( "raceSplit %i %i %i %i",
			ent->s.clientNum, ent->currentLap, ent->number, timestamp ) );
	}

	splitDuration = timestamp - client->lastCheckpointTime;
	if ( splitDuration < 0 ) {
		splitDuration = 0;
	}

	if ( client->lapTimeCount >= LADDER_MAX_LAP_TIMES ) {
		for ( i = 1; i < LADDER_MAX_LAP_TIMES; ++i ) {
			client->lapTimes[i - 1] = client->lapTimes[i];
		}
		client->lapTimeCount = LADDER_MAX_LAP_TIMES - 1;
	}

	client->lapTimes[ client->lapTimeCount ] = splitDuration;
	client->lapTimeCount++;
}

static void G_RallyCompleteCleanSegment( gentity_t *ent ) {
	gclient_t *client;
	int turboValue;
	int turboRemaining;
	qboolean awardedNos;

	if ( g_gametype.integer == GT_DRAG ) {
		return;
	}

	if ( !ent || !ent->client ) {
		return;
	}

	client = ent->client;
	if ( client->lastCheckpointTime > 0 && client->cleanCheckpointSegment ) {
		turboValue = client->ps.powerups[PW_TURBO];
		if ( turboValue > level.time ) {
			turboRemaining = turboValue - level.time;
		} else if ( turboValue < 0 ) {
			turboRemaining = -turboValue;
		} else {
			turboRemaining = 0;
		}

		awardedNos = turboRemaining < RALLY_TURBO_MAX_MSEC;
		turboRemaining += RALLY_TURBO_CLEAN_SPLIT_MSEC;
		if ( turboRemaining > RALLY_TURBO_MAX_MSEC ) {
			turboRemaining = RALLY_TURBO_MAX_MSEC;
		}
		if ( turboValue > level.time ) {
			client->ps.powerups[PW_TURBO] = level.time + turboRemaining;
		} else {
			client->ps.powerups[PW_TURBO] = -turboRemaining;
		}
		if ( awardedNos ) {
			trap_SendServerCommand( ent->s.number, "cleanSector" );
		}
	}

	client->cleanCheckpointSegment = qtrue;
}

static void G_RallyCompleteLap( gentity_t *ent, int timestamp, qboolean allowRankProgress ) {
        gclient_t *client;
        int lapDuration;
        int i;

	if ( !ent ) {
		return;
	}

	client = ent->client;
	if ( !client ) {
		return;
	}

	if ( client->lapStartTime > 0 && timestamp > client->lapStartTime ) {
		lapDuration = timestamp - client->lapStartTime;
		if ( lapDuration < 0 ) {
			lapDuration = 0;
		}

                if ( client->recordedLapCount >= LADDER_MAX_LAP_TIMES ) {
                        for ( i = 1; i < LADDER_MAX_LAP_TIMES; ++i ) {
                                client->recordedLaps[i - 1] = client->recordedLaps[i];
                        }
                        client->recordedLapCount = LADDER_MAX_LAP_TIMES - 1;
                }

                client->recordedLaps[ client->recordedLapCount ] = lapDuration;
                client->recordedLapCount++;

                G_Profile_RecordLapComplete( client, client->ps.stats[STAT_POSITION] == 1, allowRankProgress );

                if ( client->bestLapMs == 0 || lapDuration < client->bestLapMs ) {
                        client->bestLapMs = lapDuration;
                        G_Profile_RecordBestLap( client, lapDuration );
                }

                // Q3Rally: upload the lap ghost if it is a new session best
                G_GhostRecord_LapComplete( ent, client->lapStartTime, timestamp );
        }

	client->lapStartTime = timestamp;
}

static void G_TriggerEliminationExplosion( gentity_t *ent ) {
        gentity_t       *tent;

        if ( !ent ) {
                return;
        }

        tent = G_TempEntity( ent->r.currentOrigin, EV_EXPLOSION );
        if ( tent ) {
                tent->r.svFlags |= SVF_BROADCAST;
        }

#ifdef MISSIONPACK
        tent = G_TempEntity( ent->r.currentOrigin, EV_OBELISKEXPLODE );
        if ( tent ) {
                tent->s.eventParm = ent->s.number;
                tent->r.svFlags |= SVF_BROADCAST;
        }
#endif

        tent = G_TempEntity( ent->r.currentOrigin, EV_GENERAL_SOUND );
        if ( tent ) {
                tent->s.eventParm = G_SoundIndex( "sound/world/explode1.wav" );
                tent->r.svFlags |= SVF_BROADCAST;
        }
}

static void G_HideEliminatedVehicle( gentity_t *ent ) {
        if ( !ent || !ent->client ) {
                return;
        }

        ent->client->ps.eFlags |= EF_NODRAW;
        ent->s.eFlags |= EF_NODRAW;
        ent->r.contents = 0;
        trap_LinkEntity( ent );

        if ( ent->frontBounds ) {
                ent->frontBounds->r.contents = 0;
                trap_UnlinkEntity( ent->frontBounds );
        }
        if ( ent->rearBounds ) {
                ent->rearBounds->r.contents = 0;
                trap_UnlinkEntity( ent->rearBounds );
        }
}

static void G_CompleteElimination( gentity_t *ent ) {
        if ( !ent || !ent->client || !ent->inuse ) {
                return;
        }

        ent->think = NULL;
        ent->nextthink = 0;

        if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
                return;
        }

        SetTeam( ent, "racerSpectator" );
	G_HideEliminatedVehicle( ent );
}

static void G_SendEliminationTimelineEvent( int clientNum, int round, int remaining ) {
        if ( clientNum < 0 || clientNum >= level.maxclients ) {
                return;
        }

        if ( round < 0 ) {
                round = 0;
        }

        if ( remaining < 0 ) {
                remaining = 0;
        }

        trap_SendServerCommand( -1, va( "elim_event %i %i %i %i", clientNum, round, remaining, level.time ) );
}

// *********************** Race Entities ************************
// *********************** Race Entities ************************
// *********************** Race Entities ************************
// *********************** Race Entities ************************
// *********************** Race Entities ************************

#define CHECKPOINT_SOUNDS		1
#define CHECKPOINT_MESSAGES		2
#define CHECKPOINT_SILENT		4

static const char *G_RallyPlaceString( int position ) {
	switch ( position ) {
	case 1:
		return "first";
	case 2:
		return "second";
	case 3:
		return "third";
	case 4:
		return "fourth";
	case 5:
		return "fifth";
	case 6:
		return "sixth";
	case 7:
		return "seventh";
	case 8:
		return "eighth";
	default:
		return NULL;
	}
}


static void G_EliminationProcessLap( gentity_t *finisher, int completedLap ) {
        gentity_t       *ent;
        gentity_t       *last;
        gentity_t       *winner;
        int                     activeCount;
        int                     unfinishedCount;
        int                     i;

        if ( g_gametype.integer != GT_ELIMINATION ) {
                return;
        }

        if ( !level.startRaceTime || level.finishRaceTime ) {
                return;
        }

        if ( completedLap <= 0 || completedLap < level.eliminationRound ) {
                return;
        }

        if ( !level.eliminationSetupComplete ) {
                level.eliminationPlayersRemaining = 0;
                for ( i = 0; i < level.maxclients; ++i ) {
                        ent = &g_entities[i];
                        if ( !ent->inuse || !ent->client ) {
                                continue;
                        }
                        if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
                                continue;
                        }
                        if ( isRaceObserver( i ) ) {
                                continue;
                        }
                        if ( ent->client->finishRaceTime ) {
                                continue;
                        }
                        level.eliminationPlayersRemaining++;
                }
                level.eliminationInitialPlayers = level.eliminationPlayersRemaining;
                level.eliminationRound = 0;
                level.eliminationSetupComplete = qtrue;
        }

        CalculatePlayerPositions();

        last = NULL;
        activeCount = 0;
        unfinishedCount = 0;
        for ( i = 0; i < level.maxclients; ++i ) {
                ent = &g_entities[i];
                if ( !ent->inuse || !ent->client ) {
                        continue;
                }
                if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
                        continue;
                }
                if ( isRaceObserver( i ) ) {
                        continue;
                }
                if ( ent->client->finishRaceTime ) {
                        continue;
                }

                activeCount++;

                if ( ent->currentLap <= completedLap ) {
                        unfinishedCount++;

                        if ( !last ) {
                                last = ent;
                                continue;
                        }

                        if ( ent->client->ps.stats[STAT_POSITION] > last->client->ps.stats[STAT_POSITION] ) {
                                last = ent;
                                continue;
                        }

                        if ( ent->client->ps.stats[STAT_POSITION] == last->client->ps.stats[STAT_POSITION]
                                && ent->s.clientNum > last->s.clientNum ) {
                                last = ent;
                        }
                }
        }

        level.eliminationPlayersRemaining = activeCount;

        if ( activeCount <= 1 || !last ) {
                return;
        }

        if ( unfinishedCount != 1 ) {
                return;
        }

        level.eliminationRound = completedLap;

        last->client->eliminationRound = level.eliminationRound;
        last->client->eliminationPlayersRemaining = activeCount;
        last->client->eliminationMetric = ( level.startRaceTime > 0 ) ?
                (float)( level.time - level.startRaceTime ) : 0.0f;
        last->client->finishRaceTime = level.time;
        trap_SendServerCommand( -1, va( "raceFinishTime %i %i", last->s.clientNum, last->client->finishRaceTime ) );
        last->client->ps.stats[STAT_POSITION] = activeCount;
        trap_SendServerCommand( -1, va( "print \"%s was eliminated (%i drivers left)\n\"",
                last->client->pers.netname, activeCount - 1 ) );
        trap_SendServerCommand( last->s.clientNum, "cp \"You were eliminated\n\"" );
        trap_SendServerCommand( -1, va( "elim_status %i %i %i", last->s.clientNum, activeCount - 1, 1 ) );
        G_SendEliminationTimelineEvent( last->s.clientNum, level.eliminationRound, activeCount - 1 );

        // Trigger a big explosion before moving the player to the scoreboard.
        G_TriggerEliminationExplosion( last );
	G_HideEliminatedVehicle( last );

        // Keep the player frozen until they are moved to the scoreboard.
        VectorClear( last->client->ps.velocity );
        last->client->ps.pm_type = PM_FREEZE;
        last->think = G_CompleteElimination;
        last->nextthink = level.time + 5000;

        level.eliminationPlayersRemaining = activeCount - 1;
        if ( level.eliminationPlayersRemaining < 0 ) {
                level.eliminationPlayersRemaining = 0;
        }

        CalculatePlayerPositions();

        if ( level.eliminationPlayersRemaining <= 1 ) {
                winner = NULL;
                for ( i = 0; i < level.maxclients; ++i ) {
                        ent = &g_entities[i];
                        if ( !ent->inuse || !ent->client ) {
                                continue;
                        }
                        if ( ent->client->sess.sessionTeam == TEAM_SPECTATOR ) {
                                continue;
                        }
                        if ( isRaceObserver( i ) ) {
                                continue;
                        }
                        if ( ent->client->finishRaceTime && ent != finisher ) {
                                continue;
                        }

                        winner = ent;
                        break;
                }

                if ( winner ) {
                        if ( !winner->client->finishRaceTime ) {
                                winner->client->finishRaceTime = level.time;
                                trap_SendServerCommand( -1, va( "raceFinishTime %i %i",
                                        winner->s.clientNum, winner->client->finishRaceTime ) );
                        }

                        winner->client->eliminationRound = level.eliminationRound + 1;
                        winner->client->eliminationPlayersRemaining = 1;
                        winner->client->eliminationMetric = ( level.startRaceTime > 0 ) ?
                                (float)( level.time - level.startRaceTime ) : 0.0f;
                        winner->client->ps.stats[STAT_POSITION] = 1;

                        level.eliminationPlayersRemaining = 1;
                        level.winnerNumber = winner->s.clientNum;

                        if ( !level.finishRaceTime ) {
                                level.finishRaceTime = level.time;
                                trap_SendServerCommand( -1, va( "print \"%s won the elimination!\n\"",
                                        winner->client->pers.netname ) );
                                trap_SendServerCommand( winner->s.clientNum, "cp \"You won the elimination!\n\"" );
                                trap_SendServerCommand( -1, va( "elim_status %i %i %i", winner->s.clientNum, 1, 2 ) );
                                G_SendEliminationTimelineEvent( winner->s.clientNum, level.eliminationRound + 1, 1 );
                        }
                }
        }
}

void Touch_Start (gentity_t *self, gentity_t *other, trace_t *trace ){
        if ( !other->client ) {
                return;
        }

        /* Drag's clock starts at green; crossing the Sprint start must not
         * replace that timestamp or turn into a new attempt. */
        if ( g_gametype.integer == GT_DRAG ) {
                return;
        }

        if ( other->client->lastCheckpointTime + 300 > level.time ) {
                return;
        }

        if ( g_developer.integer )
                G_Printf( "Client %i touched the start line.\n", other->s.clientNum );

        G_RallyRecordSplitTime( other, level.time );
        other->client->lapStartTime = G_Tutorial_StartLine( other );
        other->client->lastCheckpointTime = level.time;
        other->client->cleanCheckpointSegment = qtrue;
        other->number = 1;
        other->client->ps.stats[STAT_NEXT_CHECKPOINT] = other->number;
        other->client->ps.stats[STAT_FRAC_TO_NEXT_CHECKPOINT] = FLOAT2SHORT(0.1f);

        /* A sprint start begins the timed lap; it is not a completed lap. */
        trap_SendServerCommand( -1, va("raceLapStart %i %i", other->s.clientNum, other->client->lapStartTime) );

        Rally_PlayerAnnouncerSound( self, other, G_SoundIndex("sound/rally/race/checkpoint.ogg") );
}

/*
================================================================================
G_RallyUpdateTeamTime

Average the race durations of the connected team members. Use elapsed race
time for drivers who have yet to finish, including DNFs at the race cutoff.

For GT_TEAM_RACING_DM each frag subtracts TIME_BONUS_PER_FRAG ms, mirroring
the individual finish-time logic in IsCarAhead().

================================================================================
*/
static void G_RallyUpdateTeamTime( team_t team ) {
	int		i;
	int		memberCount;
	int		totalTime;
	gclient_t	*cl;

	memberCount = 0;
	totalTime   = 0;

	for ( i = 0; i < level.maxclients; i++ ) {
		cl = &level.clients[i];
		if ( cl->pers.connected != CON_CONNECTED ) continue;
		if ( cl->sess.sessionTeam != team ) continue;

		memberCount++;

		if ( cl->finishRaceTime ) {
			totalTime += cl->finishRaceTime - level.startRaceTime;
		} else {
			totalTime += level.time - level.startRaceTime;
		}
	}

	if ( memberCount == 0 ) {
		level.teamTimes[team] = 0;
		return;
	}

	level.teamTimes[team] = totalTime / memberCount;

	// Apply frag time bonus for combat variant (lower = better, so subtract)
	if ( g_gametype.integer == GT_TEAM_RACING_DM ) {
		int bonus = level.teamScores[team] * TIME_BONUS_PER_FRAG;
		level.teamTimes[team] -= bonus;
		if ( level.teamTimes[team] < 1 ) {
			level.teamTimes[team] = 1;
		}
	}
}

/*
================================================================================
G_RallyUpdateAllTeamTimes

Publishes live team standings during the race and the final standings at exit.
================================================================================
*/
void G_RallyUpdateAllTeamTimes( void ) {
	team_t team;

	if ( !level.startRaceTime || level.intermissionQueued || level.intermissiontime ) {
		return;
	}
	if ( g_gametype.integer != GT_TEAM_RACING && g_gametype.integer != GT_TEAM_RACING_DM ) {
		return;
	}

	for ( team = TEAM_RED; team <= TEAM_YELLOW; team++ ) {
		G_RallyUpdateTeamTime( team );
	}

	trap_SendServerCommand( -1, va( "times %i %i %i %i",
		level.teamTimes[TEAM_RED],
		level.teamTimes[TEAM_BLUE],
		level.teamTimes[TEAM_GREEN],
		level.teamTimes[TEAM_YELLOW] ) );
}

static void G_RallyReportFinish( gentity_t *finisher ) {
	gclient_t *client = finisher->client;
	qboolean firstFinisher = !level.finishRaceTime;
	qboolean ghostRace = g_gametype.integer == GT_GHOST;
	int clientNum = finisher->s.clientNum;
	const char *place;

	if ( firstFinisher ) {
		client->ps.stats[STAT_POSITION] = 1;
		level.winnerNumber = clientNum;
		level.finishRaceTime = client->finishRaceTime;
	}

	/* In combat and team races, later finishers can still change the result. */
	if ( isRallyDMRace() || g_gametype.integer == GT_TEAM_RACING || ghostRace ) {
		trap_SendServerCommand( -1, va( "print \"%s finished the race!\n\"", client->pers.netname ) );
		/* The client shows the result against the ghost. */
		if ( !ghostRace ) {
			trap_SendServerCommand( clientNum, "cp \"Race finished!\n\"" );
		}
		return;
	}

	if ( firstFinisher ) {
		if ( g_gametype.integer == GT_ELIMINATION ) {
			trap_SendServerCommand( -1, va( "print \"%s won the elimination!\n\"", client->pers.netname ) );
			trap_SendServerCommand( clientNum, "cp \"You won the elimination!\n\"" );
		} else {
			trap_SendServerCommand( -1, va( "print \"%s won the race!\n\"", client->pers.netname ) );
			/* a lesson: the medal card says it */
			if ( !level.lesson ) {
				trap_SendServerCommand( clientNum, "cp \"You won the race!\n\"" );
			}
		}
		return;
	}

	place = G_RallyPlaceString( client->ps.stats[STAT_POSITION] );
	if ( place ) {
		trap_SendServerCommand( -1, va( "print \"%s finished the race in %s place!\n\"", client->pers.netname, place ) );
	} else {
		trap_SendServerCommand( -1, va( "print \"%s finished the race!\n\"", client->pers.netname ) );
	}
}

void Touch_Finish (gentity_t *self, gentity_t *other, trace_t *trace ){
        /* Drag uses a common origin-crossing plane, independent of brush contact. */
        if ( g_gametype.integer == GT_DRAG ) {
                return;
        }

        if ( !other->client || other->client->finishRaceTime ||
             level.intermissionQueued || level.intermissiontime ) {
                return;
        }

        if ( other->client->lastCheckpointTime + 300 > level.time ) {
                return;
        }

        if ( g_developer.integer )
                G_Printf( "Client %i touched the finish line.\n", other->s.clientNum );

        if ( self->number != other->number ) {
                G_RallyWarnMissedCheckpoint( self, other );
                return;
        }

        /* the tutorial: the end card, the match goes on */
        if ( G_Tutorial_Finish( self, other ) ) {
                other->client->lastCheckpointTime = level.time;
                return;
        }

        G_RallyCompleteCleanSegment( other );
        G_RallyRecordSplitTime( other, level.time );
        G_RallyCompleteLap( other, level.time, qtrue );
        other->client->lastCheckpointTime = level.time;
        other->client->finishRaceTime = level.time;
        other->s.weapon = WP_NONE;
        other->takedamage = qfalse;
        CalculatePlayerPositions();

        trap_SendServerCommand( -1, va("raceFinishTime %i %i", other->s.clientNum, other->client->finishRaceTime) );
        if ( !level.lesson ) G_GhostLadder_ClientFinished( other );

        G_RallyReportFinish( other );

        if ( level.lesson ) {
                /* a driving school race: no ladder, no profile; the medal card */
                G_Lesson_RaceFinish( self, other );
                return;
        }
        G_Profile_RecordRacePlacement( other->client, other->client->ps.stats[STAT_POSITION] );
}

void Touch_StartFinish (gentity_t *self, gentity_t *other, trace_t *trace ){
	if ( !other->client || level.intermissionQueued || level.intermissiontime ) {
		return;
	}

	// Debounce: prevent triggering too quickly
	if ( other->client->lastCheckpointTime + 300 > level.time ) {
		return;
	}

	if (g_developer.integer)
		G_Printf( "Client %i touched the startfinish line.  Checkpoint number %i\n", other->s.clientNum, self->number );

	if ( other->currentLap > level.numberOfLaps && level.numberOfLaps ){
		return;
	}
	G_RallyWarnMissedCheckpoint( self, other );

        if (self->number == other->number){
                G_RallyCompleteCleanSegment( other );
                G_RallyRecordSplitTime( other, level.time );
                {
                        qboolean allowRankProgress = ( level.numberOfLaps > 0 && other->currentLap >= level.numberOfLaps );
                        G_RallyCompleteLap( other, level.time, allowRankProgress );
                }
                other->client->lastCheckpointTime = level.time;
                other->currentLap++;
                if ( g_gametype.integer == GT_ELIMINATION ) {
                        G_EliminationProcessLap( other, other->currentLap - 1 );
                }
                // increment lap
		if ( other->currentLap > level.numberOfLaps && level.numberOfLaps ){
			other->client->finishRaceTime = level.time;
			other->s.weapon = WP_NONE;
			other->takedamage = qfalse;
			CalculatePlayerPositions();

			trap_SendServerCommand( -1, va("raceFinishTime %i %i", other->s.clientNum, other->client->finishRaceTime) );
			G_GhostLadder_ClientFinished( other );

			G_RallyReportFinish( other );
		}
		else {
			other->number = 1;
			other->client->ps.stats[STAT_NEXT_CHECKPOINT] = other->number;
			other->client->ps.stats[STAT_FRAC_TO_NEXT_CHECKPOINT] = FLOAT2SHORT(0.1f);
//			Com_Printf( "resetting frac, sf\n" );
                       trap_SendServerCommand( -1, va("newLapTime %i %i %i", other->s.clientNum, other->currentLap, level.time) );
		}

		
		if (other->currentLap == level.numberOfLaps ){
			trap_SendServerCommand( other->s.number, "cp \"Final lap\n\"");
			Rally_PlayerAnnouncerSound( self, other, G_SoundIndex("sound/rally/race/finallap.ogg") );
		}
		else {
			Rally_PlayerAnnouncerSound( self, other, G_SoundIndex("sound/rally/race/checkpoint.ogg") );
		}
	}
}

void Think_StartFinish( gentity_t *self ){
	gentity_t		*ent;
	int		checkpoints;

	// FIXME: only do this a couple times after a client joins
	// send checkpoint to clients
/*
	if ((level.time / 2000) % 2)
		self->r.svFlags |= SVF_BROADCAST;
	else
		self->r.svFlags |= SVF_NOCLIENT;

	self->nextthink = level.time + 2000;
*/
	// if there is a target use its origin and angles instead
	if ( self->target ){
		ent = G_PickTarget( self->target );
		if (ent){
			VectorCopy(ent->s.origin, self->s.origin);
			VectorCopy(ent->s.angles, self->s.angles);
			self->s.frame = 1;

			G_FreeEntity( ent );
		}
		self->target = 0;
	}

	// Cache the route endpoints before publishing its distance. For Sprint,
	// the two separate entities define the open start-to-finish route.
	if ( self->touch == Touch_Start ) {
		level.startEnt = self;
	} else {
		level.finishEnt = self;
	}

	if( self->s.origin2[0] == 0.0f &&
		self->s.origin2[1] == 0.0f &&
		self->s.origin2[2] == 0.0f && 
		( self->s.origin[0] != 0.0f || 
		self->s.origin[1] != 0.0f || 
		self->s.origin[2] != 0.0f ) )
		VectorCopy( self->s.origin, self->s.origin2 );

	checkpoints = 0;

        ent = NULL;
        while ((ent = G_Find (ent, FOFS(classname), "rally_checkpoint")) != NULL) checkpoints++;
        level.numCheckpoints = checkpoints;
        if (g_trackReversed.integer && level.trackIsReversable){
                ent = NULL;
                while ((ent = G_Find (ent, FOFS(classname), "rally_checkpoint")) != NULL) {
                        ent->number = level.numCheckpoints - ent->number;
                }
        }

        // Assign self its number now so the array fill below can place it correctly.
        // self is the start/finish entity; it was spawned with number=0 because the map
        // has no "number" key for it, but it is counted by G_Find above and belongs at
        // slot [numCheckpoints-1].  Setting it here also fixes Think_Finish (A2B maps)
        // which calls this function before doing its own self->number++ for the finish entity.
        self->number = level.numCheckpoints;

        memset( level.checkpoints, 0, sizeof( level.checkpoints ) );
        memset( level.cpDist, 0, sizeof( level.cpDist ) );
        ent = NULL;
        while ( ( ent = G_Find( ent, FOFS(classname), "rally_checkpoint" ) ) != NULL ) {
                if ( ent->number > 0 && ent->number <= level.numCheckpoints ) {
                        level.checkpoints[ ent->number - 1 ] = ent;
                }
        }

        level.trackLength = 0.0f;
        level.sprintFinishDistance = 0.0f;
        if ( level.numCheckpoints > 0 ) {
                vec3_t last, first, delta, center;
                int i;

// Brush entities without an explicit "origin" key have s.origin == (0,0,0).
// Use the center of r.absmin/r.absmax instead, which trap_LinkEntity always sets correctly.
#define CP_BOUNDS_CENTER(e, out) \
        do { \
                (out)[0] = ( (e)->r.absmin[0] + (e)->r.absmax[0] ) * 0.5f; \
                (out)[1] = ( (e)->r.absmin[1] + (e)->r.absmax[1] ) * 0.5f; \
                (out)[2] = ( (e)->r.absmin[2] + (e)->r.absmax[2] ) * 0.5f; \
        } while(0)

                CP_BOUNDS_CENTER( level.checkpoints[0], first );
                VectorCopy( first, last );
                level.cpDist[0] = 0.0f;
                for ( i = 1; i < level.numCheckpoints; i++ ) {
                        CP_BOUNDS_CENTER( level.checkpoints[i], center );
                        VectorSubtract( last, center, delta );
                        level.cpDist[i] = level.cpDist[i-1] + VectorLength( delta );
                        VectorCopy( center, last );
                }

                if ( G_IsSprintTrack() && level.startEnt && level.finishEnt ) {
                        vec3_t startCenter, finishCenter;

                        CP_BOUNDS_CENTER( level.finishEnt, finishCenter );
                        VectorSubtract( finishCenter, last, delta );
                        level.sprintFinishDistance = VectorLength( delta );

                        CP_BOUNDS_CENTER( level.startEnt, startCenter );
                        VectorSubtract( first, startCenter, delta );
                        level.trackLength = VectorLength( delta ) +
                                            level.cpDist[level.numCheckpoints-1] +
                                            level.sprintFinishDistance;
                } else {
                        CP_BOUNDS_CENTER( level.checkpoints[0], center );
                        VectorSubtract( last, center, delta );
                        level.trackLength = level.cpDist[level.numCheckpoints-1] + VectorLength( delta );
                }

#undef CP_BOUNDS_CENTER
        }

        // "<length in metres> <sprint track 0|1>"; older cgames read only the length
        trap_SetConfigstring( CS_TRACKLENGTH, va( "%i %i", (int)( level.trackLength / CP_M_2_QU ),
                G_IsSprintTrack() ? 1 : 0 ) );

        self->s.weapon = self->number;
	G_Ghost_BuildBotRoutes();
}

void Think_Finish( gentity_t *self ){
	// Think_StartFinish counts rally_checkpoints and sets self->number = numCheckpoints.
	// For A2B Sprint maps the finish entity (rally_finish) is NOT a rally_checkpoint,
	// so the player's other->number reaches numCheckpoints+1 after clearing all CPs.
	// We need self->number to match that value so Touch_Finish's equality check passes.
	Think_StartFinish( self );
	self->number = level.numCheckpoints + 1;
	self->s.weapon = self->number;
}


void SP_rally_startfinish( gentity_t *ent ) {
	ent->classname = "rally_checkpoint";

	trap_SetBrushModel( ent, ent->model );

	if (!g_laplimit.integer){
		level.numberOfLaps = ent->laps;
		trap_Cvar_Set( "laplimit", va("%d", level.numberOfLaps) );
	}
	else
		level.numberOfLaps = g_laplimit.integer;

// STONELANCE - April 23, 2002 temp for testing bezier curve stuff
	ent->r.svFlags |= SVF_BROADCAST;
//
	ent->s.eType = ET_CHECKPOINT;

	ent->touch = Touch_StartFinish;
	ent->think = Think_StartFinish;
	ent->nextthink = level.time + 100;
	ent->s.frame = 0;

	trap_LinkEntity (ent);
}

void SP_rally_start( gentity_t *ent ) {
trap_SetBrushModel( ent, ent->model );

level.startEnt = ent;
level.sprintTrack = qtrue;

level.numberOfLaps = 1;
// Q3Rally: Ghost Race rotations mix lap and A2B tracks. Keep the archived
// laplimit there so the next lap track does not inherit "1"; the A2B course
// itself always runs one lap via level.numberOfLaps.
if ( g_gametype.integer != GT_GHOST ) {
	trap_Cvar_Set( "laplimit", "1" );
}

ent->r.svFlags |= SVF_BROADCAST;
ent->s.eType = ET_CHECKPOINT;

ent->touch = Touch_Start;
ent->think = Think_StartFinish;
ent->nextthink = level.time + 100;
ent->s.frame = 0;

trap_LinkEntity (ent);
}

void SP_rally_finish( gentity_t *ent ) {
trap_SetBrushModel( ent, ent->model );

ent->r.svFlags |= SVF_BROADCAST;
ent->s.eType = ET_CHECKPOINT;

ent->touch = Touch_Finish;
ent->think = Think_Finish;
ent->nextthink = level.time + 100;
ent->s.frame = 0;

trap_LinkEntity (ent);
}

//
// rally_checkpoint
//

void Touch_Checkpoint (gentity_t *self, gentity_t *other, trace_t *trace ){
	if ( !other->client ) {
		return;
	}

	// Debounce: prevent triggering too quickly
	if ( other->client->lastCheckpointTime + 300 > level.time ) {
		return;
	}

	if (g_developer.integer)
		G_Printf( "Client %i touched checkpoint number %i\n", other->s.clientNum, self->number );
	G_RallyWarnMissedCheckpoint( self, other );

	if (self->number == other->number){
		G_RallyCompleteCleanSegment( other );
		G_RallyRecordSplitTime( other, level.time );
		other->client->lastCheckpointTime = level.time;
		other->number++;	// FIXME: get rid of number? use s.weapon instead?
		other->client->ps.stats[STAT_NEXT_CHECKPOINT] = other->number;
		other->client->ps.stats[STAT_FRAC_TO_NEXT_CHECKPOINT] = FLOAT2SHORT(0.1f);
//		Com_Printf( "resetting frac, cp\n" );

		// Existing maps leave spawnflags unset; keep their checkpoints audible by default.
		if ( !( self->spawnflags & CHECKPOINT_SILENT ) &&
			( ( self->spawnflags & CHECKPOINT_SOUNDS ) ||
			!( self->spawnflags & CHECKPOINT_MESSAGES ) ) )
			Rally_PlayerAnnouncerSound( self, other, G_SoundIndex("sound/rally/race/checkpoint.ogg") );

		if ( self->spawnflags & CHECKPOINT_MESSAGES && self->s.otherEntityNum != -1 &&
			self->s.otherEntityNum != other->s.number )
		{
			if ( g_entities[self->s.otherEntityNum].client->ps.stats[STAT_POSITION] < other->client->ps.stats[STAT_POSITION] )
			{
				trap_SendServerCommand( other->s.number,
					va("print \"%s is ahead by %i seconds\n\"",
					g_entities[self->s.otherEntityNum].client->pers.netname,
					(level.time - self->updateTime) / 1000) );
			}
		}

		self->s.otherEntityNum = other->s.number;
		self->updateTime = level.time;
		if ( level.tutorial ) G_UseTargets2( self, other );
	}
}


void Think_Checkpoint( gentity_t *self ){
	gentity_t		*ent;

/*
	// FIXME: only do this a couple times after a client joins
	// send checkpoint to clients
	if ((level.time / 2000) % 2){
		Com_Printf("Broadcast %d\n", self->s.number);
		self->r.svFlags |= SVF_BROADCAST;
		trap_LinkEntity (ent);
	}
	else{
		Com_Printf("Noclient\n");
		self->r.svFlags |= SVF_NOCLIENT;
		trap_LinkEntity (ent);
	}

	self->nextthink = level.time + 2000;
*/
	// if there is a target use its origin and angles instead
	if ( self->target ){
		ent = G_PickTarget( self->target );
		if (ent){
			VectorCopy(ent->s.origin, self->s.origin);
			VectorCopy(ent->s.angles, self->s.angles);
			self->s.frame = 1;

			G_FreeEntity( ent );
		}
		self->target = 0;
	}

	if( self->s.origin2[0] == 0.0f &&
		self->s.origin2[1] == 0.0f &&
		self->s.origin2[2] == 0.0f && 
		( self->s.origin[0] != 0.0f || 
		self->s.origin[1] != 0.0f || 
		self->s.origin[2] != 0.0f ) )
		VectorCopy( self->s.origin, self->s.origin2 );

	self->s.weapon = self->number;
}

//	spawnflag 1 enables sound, 2 enables messages, 3 enables both; no flags defaults to sound, 4 is silent
void SP_rally_checkpoint( gentity_t *ent ) {
	trap_SetBrushModel( ent, ent->model );
	ent->bpdIndex = ent->number;

// STONELANCE - April 23, 2002 temp for testing bezier curve stuff
	ent->r.svFlags |= SVF_BROADCAST;
//
	ent->s.eType = ET_CHECKPOINT;

	ent->think = Think_Checkpoint;
	ent->nextthink = level.time + 200;

	ent->touch = Touch_Checkpoint;
	ent->s.frame = 0;

	trap_LinkEntity (ent);
}

void SP_rally_sun( gentity_t *ent ){
//	ent->s.eType = ET_LIGHT;

	G_SetOrigin(ent, ent->s.origin);

	trap_LinkEntity (ent);
}


// Q3Rally weather: rally_weather_rain and rally_weather_snow are obsolete.
// Weather now falls wherever the sky is above (g_weather.c); a map that
// still has these brushes and no worldspawn "weather" key gets that kind
// of weather. The brushes themselves are not needed any more.
void SP_rally_weather_rain( gentity_t *ent ){
	G_WeatherLegacyZone( WEATHER_RAIN );
	G_FreeEntity( ent );
}

void SP_rally_weather_snow( gentity_t *ent ){
	G_WeatherLegacyZone( WEATHER_SNOW );
	G_FreeEntity( ent );
}
