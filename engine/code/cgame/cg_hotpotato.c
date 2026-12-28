/*
===========================================================================
Hot Potato (GT_HOTPOTATO), the client side: g_hotpotato.c sends
CS_HOTPOTATO "carrier fuseEnd round fuseLength shieldOut" and four "client
shieldEnd" pairs of the bomb shield.

- a toast for every new bomb and every pass;
- the fuse at the top of the screen, big and red for the carrier;
- brackets round the carrier for the others, a bomb with a burning fuse and
  a red pulse over its car for everyone;
- a tick each second, faster in the last five; an alarm when you get it;
- the bomb shield: a toast when one appears and when someone takes it, a
  cyan shell round a shielded car (blinking in its last three seconds), a
  glow on the pickup, a shield row in the fuse panel.
===========================================================================
*/

#include "cg_local.h"

#define POTATO_TICK_FAST	5000	/* the last seconds tick twice as often */
#define POTATO_SCALE		1.4f	/* the model is 18 units across */
#define POTATO_HEIGHT		46.0f	/* over the car's origin: clear of roofs and spoilers */
#define POTATO_SET4( v, a, b, c, d )	( (v)[0] = (a), (v)[1] = (b), (v)[2] = (c), (v)[3] = (d) )
#define POTATO_SHIELDS		4		/* the pairs in CS_HOTPOTATO */

static struct {
	int		carrier;		/* -1: no bomb out */
	int		fuseEnd;		/* server time it goes off */
	int		round;
	int		length;			/* msec the bomb had when handed out */
	int		gotTime;		/* cg.time the carrier changed, for the flash */
	int		nextTick;		/* cg.time of the next tick */
	int		shieldOut;		/* a shield pickup waits on the map */
	int		shieldClient[POTATO_SHIELDS], shieldEnd[POTATO_SHIELDS], shieldLength[POTATO_SHIELDS];
} potato = { -1, 0, 0, 0, 0, 0, 0, { -1, -1, -1, -1 } };

int CG_HotPotato_Carrier( void ) {
	return cgs.gametype == GT_HOTPOTATO ? potato.carrier : -1;
}

/* seconds left on the fuse, 0 with no bomb out */
int CG_HotPotato_FuseMsec( void ) {
	if ( cgs.gametype != GT_HOTPOTATO || potato.carrier < 0 )
		return 0;
	return potato.fuseEnd > cg.time ? potato.fuseEnd - cg.time : 0;
}

static const char *CG_HotPotato_Name( int client ) {
	static char name[2][40];
	static int which;

	which ^= 1;
	if ( client < 0 || client >= MAX_CLIENTS || !cgs.clientinfo[client].infoValid )
		Q_strncpyz( name[which], "Someone", sizeof( name[0] ) );
	else
		Q_strncpyz( name[which], cgs.clientinfo[client].name, sizeof( name[0] ) );
	Q_CleanStr( name[which] );
	return name[which];
}

/* the shield's time left for a client, 0 none */
int CG_HotPotato_ShieldMsec( int clientNum ) {
	int i;

	if ( cgs.gametype != GT_HOTPOTATO || clientNum < 0 )
		return 0;
	for ( i = 0; i < POTATO_SHIELDS; i++ )
		if ( potato.shieldClient[i] == clientNum && potato.shieldEnd[i] > cg.time )
			return potato.shieldEnd[i] - cg.time;
	return 0;
}

static int CG_HotPotato_ShieldLength( int clientNum ) {
	int i;

	for ( i = 0; i < POTATO_SHIELDS; i++ )
		if ( potato.shieldClient[i] == clientNum )
			return potato.shieldLength[i];
	return 0;
}

/* the shields of the new status against the old: toasts for the new ones */
static void CG_HotPotato_ParseShields( int shieldOut, const int *client, const int *end ) {
	int i, j, me = cg.snap && !( cg.snap->ps.pm_flags & PMF_FOLLOW ) ? cg.snap->ps.clientNum : -1, length[POTATO_SHIELDS];
	qboolean known;

	for ( i = 0; i < POTATO_SHIELDS; i++ ) {
		length[i] = 0;
		if ( client[i] < 0 || client[i] >= MAX_CLIENTS )
			continue;
		known = qfalse;
		for ( j = 0; j < POTATO_SHIELDS; j++ )
			if ( potato.shieldClient[j] == client[i] && potato.shieldEnd[j] == end[i] ) {
				known = qtrue;
				length[i] = potato.shieldLength[j];
			}
		if ( known )
			continue;
		length[i] = end[i] - cg.time;
		if ( client[i] == me )
			CG_QueueMessageToast( va( "Bomb shield!\nThe bomb can't reach you \xb7 %d s", ( end[i] - cg.time + 500 ) / 1000 ) );
		else
			CG_QueueMessageToast( va( "%s took the shield\nSafe from the bomb \xb7 %d s", CG_HotPotato_Name( client[i] ),
				( end[i] - cg.time + 500 ) / 1000 ) );
	}
	if ( shieldOut && !potato.shieldOut )
		CG_QueueMessageToast( "Bomb shield on the map\nGrab it before the others" );
	potato.shieldOut = shieldOut;
	for ( i = 0; i < POTATO_SHIELDS; i++ ) {
		potato.shieldClient[i] = client[i];
		potato.shieldEnd[i] = end[i];
		potato.shieldLength[i] = length[i];
	}
}

void CG_ParseHotPotatoStatus( void ) {
	int carrier = -1, fuseEnd = 0, round = 0, length = 0, me, old, shieldOut = 0, i;
	int client[POTATO_SHIELDS] = { -1, -1, -1, -1 }, end[POTATO_SHIELDS] = { 0, 0, 0, 0 };
	const char *status = CG_ConfigString( CS_HOTPOTATO );

	/* the QVM's sscanf (bg_lib.c) does not count its fields: test the
	 * string, not the result */
	if ( status && status[0] )
		sscanf( status, "%i %i %i %i %i %i %i %i %i %i %i %i %i", &carrier, &fuseEnd, &round, &length, &shieldOut,
			&client[0], &end[0], &client[1], &end[1], &client[2], &end[2], &client[3], &end[3] );
	if ( carrier < -1 || carrier >= MAX_CLIENTS )
		carrier = -1;
	for ( i = 0; i < POTATO_SHIELDS; i++ )
		if ( client[i] < 0 || client[i] >= MAX_CLIENTS || end[i] <= 0 )
			client[i] = -1;
	CG_HotPotato_ParseShields( shieldOut, client, end );
	old = potato.carrier;
	potato.fuseEnd = fuseEnd;
	potato.round = round;
	potato.length = length;
	if ( carrier == old )
		return;
	potato.carrier = carrier;
	potato.gotTime = cg.time;
	potato.nextTick = cg.time + 1000;
	if ( carrier < 0 || !cg.snap )
		return;

	/* following someone: his snapshot, not ours, so no "you" */
	me = ( cg.snap->ps.pm_flags & PMF_FOLLOW ) ? -1 : cg.snap->ps.clientNum;
	if ( carrier == me ) {
		CG_QueueMessageToast( old >= 0 ? va( "You have the bomb!\nFrom %s \xb7 ram someone", CG_HotPotato_Name( old ) ) :
			va( "You have the bomb!\nBomb %d \xb7 ram someone", round ) );
		trap_S_StartLocalSound( cgs.media.potatoAlarmSound, CHAN_ANNOUNCER );
	} else if ( old == me ) {
		CG_QueueMessageToast( va( "Bomb passed\nTo %s", CG_HotPotato_Name( carrier ) ) );
	} else if ( old >= 0 ) {
		CG_QueueMessageToast( va( "%s has the bomb\nFrom %s", CG_HotPotato_Name( carrier ), CG_HotPotato_Name( old ) ) );
	} else {
		CG_QueueMessageToast( va( "%s has the bomb\nBomb %d \xb7 %d seconds", CG_HotPotato_Name( carrier ), round,
			( fuseEnd - cg.time + 500 ) / 1000 ) );
	}
}

/* the ticking: once a second, twice in the last five */
void CG_HotPotato_Frame( void ) {
	int left = CG_HotPotato_FuseMsec();

	if ( !left || !cg.snap || cg.snap->ps.pm_type == PM_INTERMISSION )
		return;
	if ( cg.time < potato.nextTick )
		return;
	potato.nextTick = cg.time + ( left <= POTATO_TICK_FAST ? 500 : 1000 );
	/* the carrier hears every tick; the others only the last seconds */
	if ( potato.carrier == cg.snap->ps.clientNum || left <= POTATO_TICK_FAST )
		trap_S_StartLocalSound( cgs.media.potatoTickSound, CHAN_LOCAL_SOUND );
}

static void CG_HotPotato_ShieldPickupGlow( void );

/* the bomb over a car: black, with a burning fuse, and a red glow that
 * pulses faster as the fuse (left, ms) runs down */
static void CG_HotPotato_DrawBomb( const vec3_t car, int left ) {
	refEntity_t bomb, glow;
	vec3_t angles, top;
	float pulse, rate;

	VectorCopy( car, top );
	top[2] += POTATO_HEIGHT;
	rate = left <= POTATO_TICK_FAST ? 4.0f : left <= 10000 ? 2.0f : 1.0f;
	pulse = 0.5f + 0.5f * sin( cg.time * 0.001f * rate * 2.0f * M_PI );

	memset( &bomb, 0, sizeof( bomb ) );
	bomb.hModel = cgs.media.potatoBombModel;
	VectorCopy( top, bomb.origin );
	VectorSet( angles, 0.0f, AngleMod( cg.time * 0.09f ), 0.0f );
	AnglesToAxis( angles, bomb.axis );
	VectorScale( bomb.axis[0], POTATO_SCALE, bomb.axis[0] );
	VectorScale( bomb.axis[1], POTATO_SCALE, bomb.axis[1] );
	VectorScale( bomb.axis[2], POTATO_SCALE, bomb.axis[2] );
	bomb.nonNormalizedAxes = qtrue;
	VectorCopy( bomb.origin, bomb.lightingOrigin );
	bomb.renderfx = RF_MINLIGHT;	/* the chase camera shows it on your own car too */
	trap_R_AddRefEntityToScene( &bomb );

	/* the spark on the end of the fuse (the model's tip: up and to +x) */
	memset( &glow, 0, sizeof( glow ) );
	glow.reType = RT_SPRITE;
	glow.customShader = cgs.media.potatoGlowShader;
	VectorMA( bomb.origin, 13.6f, bomb.axis[2], glow.origin );	/* the axes carry the scale */
	VectorMA( glow.origin, 5.0f, bomb.axis[0], glow.origin );
	glow.radius = ( 4.0f + 2.0f * ( ( cg.time / 50 ) & 1 ) ) * POTATO_SCALE;
	glow.shaderRGBA[0] = 255;
	glow.shaderRGBA[1] = 190;
	glow.shaderRGBA[2] = 80;
	glow.shaderRGBA[3] = 255;
	trap_R_AddRefEntityToScene( &glow );

	/* the warning glow round it */
	glow.radius = ( 18.0f + 12.0f * pulse ) * POTATO_SCALE;
	VectorCopy( bomb.origin, glow.origin );
	glow.shaderRGBA[0] = 255;
	glow.shaderRGBA[1] = (byte)( 40 * pulse );
	glow.shaderRGBA[2] = 20;
	trap_R_AddRefEntityToScene( &glow );
	trap_R_AddLightToScene( bomb.origin, 120.0f + 100.0f * pulse, 1.0f, 0.15f, 0.05f );
}

/* the end-screen replay: the bomb over the copy that carries it (its fuse
 * in otherEntityNum2, 1/10 s plus one; g_replay.c) */
static void CG_HotPotato_ReplayBombs( void ) {
	int i;

	for ( i = 0; i < cg.snap->numEntities; i++ ) {
		centity_t *cent = &cg_entities[cg.snap->entities[i].number];
		const entityState_t *es = &cent->currentState;

		if ( es->eType != ET_PLAYER || !( es->eFlags & EF_REPLAY ) || es->otherEntityNum2 <= 0 ||
		     ( es->eFlags & EF_DEAD ) )
			continue;
		CG_HotPotato_DrawBomb( cent->lerpOrigin, ( es->otherEntityNum2 - 1 ) * 100 );
	}
}

/* the bomb over the carrier's car */
void CG_HotPotato_AddSceneEffects( void ) {
	centity_t *cent;
	int left = CG_HotPotato_FuseMsec();

	if ( cgs.gametype != GT_HOTPOTATO || !cg.snap )
		return;
	if ( CG_Replay_Active() ) {
		CG_HotPotato_ReplayBombs();
		return;
	}
	CG_HotPotato_ShieldPickupGlow();
	if ( !left || potato.carrier < 0 )
		return;
	/* the car you drive or follow is not in the snapshot's entities */
	cent = potato.carrier == cg.snap->ps.clientNum ? &cg.predictedPlayerEntity : &cg_entities[potato.carrier];
	if ( cent != &cg.predictedPlayerEntity && !cent->currentValid )
		return;
	if ( cent->currentState.eFlags & EF_DEAD )
		return;
	CG_HotPotato_DrawBomb( cent->lerpOrigin, left );
}

/* the bomb shield's shell round a car (CG_AddRefEntityWithPowerups), blinking
 * in its last three seconds */
void CG_HotPotato_ShieldShell( refEntity_t *ent, const entityState_t *state ) {
	int left;

	if ( cgs.gametype != GT_HOTPOTATO || !state || state->eType != ET_PLAYER )
		return;
	left = CG_HotPotato_ShieldMsec( state->number );
	if ( !left || ( left < 3000 && ( ( cg.time / 150 ) & 1 ) ) )
		return;
	ent->customShader = cgs.media.potatoShieldShell;
	trap_R_AddRefEntityToScene( ent );
}

/* a glow and light on the shield pickup (it draws itself: an ET_GENERAL with
 * its model, turned and bobbed by the server's trajectories) */
static void CG_HotPotato_ShieldPickupGlow( void ) {
	refEntity_t glow;
	centity_t *cent;
	float pulse;
	int i;

	if ( !potato.shieldOut || !cg.snap )
		return;
	for ( i = 0; i < cg.snap->numEntities; i++ ) {
		cent = &cg_entities[cg.snap->entities[i].number];
		if ( cent->currentState.eType != ET_GENERAL || !cent->currentState.modelindex ||
			cgs.gameModels[cent->currentState.modelindex] != cgs.media.potatoShieldModel )
			continue;
		pulse = 0.5f + 0.5f * sin( cg.time * 0.004f );
		memset( &glow, 0, sizeof( glow ) );
		glow.reType = RT_SPRITE;
		glow.customShader = cgs.media.potatoGlowShader;
		VectorCopy( cent->lerpOrigin, glow.origin );
		glow.radius = 26.0f + 8.0f * pulse;
		glow.shaderRGBA[0] = 40;
		glow.shaderRGBA[1] = 200;
		glow.shaderRGBA[2] = 190;
		glow.shaderRGBA[3] = 255;
		trap_R_AddRefEntityToScene( &glow );
		trap_R_AddLightToScene( cent->lerpOrigin, 140.0f + 60.0f * pulse, 0.15f, 0.9f, 0.8f );
	}
}

/* corner brackets round the carrier's car, with its distance */
static void CG_HotPotato_DrawBrackets( const vec4_t color ) {
	centity_t *cent = &cg_entities[potato.carrier];
	vec3_t delta;
	float forward, left, up, focalX, focalY, sx, sy, r, len, dist;

	if ( !cent->currentValid )
		return;
	VectorSubtract( cent->lerpOrigin, cg.refdef.vieworg, delta );
	forward = DotProduct( delta, cg.refdef.viewaxis[0] );
	if ( forward < 1.0f )
		return;
	left = DotProduct( delta, cg.refdef.viewaxis[1] );
	up = DotProduct( delta, cg.refdef.viewaxis[2] );
	focalX = 320.0f / tan( cg.refdef.fov_x * M_PI / 360.0f );
	focalY = 240.0f / tan( cg.refdef.fov_y * M_PI / 360.0f );
	sx = 320.0f - left / forward * focalX;
	sy = 240.0f - up / forward * focalY;
	if ( sx < 24.0f || sx > 616.0f || sy < 24.0f || sy > 456.0f )
		return;
	r = 70.0f / forward * focalX;
	if ( r < 10.0f ) r = 10.0f;
	if ( r > 110.0f ) r = 110.0f;
	len = r * 0.35f;
	CG_FillRect( sx - r, sy - r, len, 2, color );
	CG_FillRect( sx - r, sy - r, 2, len, color );
	CG_FillRect( sx + r - len, sy - r, len, 2, color );
	CG_FillRect( sx + r - 2, sy - r, 2, len, color );
	CG_FillRect( sx - r, sy + r - 2, len, 2, color );
	CG_FillRect( sx - r, sy + r - len, 2, len, color );
	CG_FillRect( sx + r - len, sy + r - 2, len, 2, color );
	CG_FillRect( sx + r - 2, sy + r - len, 2, len, color );
	dist = VectorLength( delta ) / CP_M_2_QU;
	if ( dist > 15.0f )
		CG_DrawIngameString( (int)sx, (int)( sy + r + 4 ), va( "BOMB %im", (int)dist ),
			UI_CENTER | UI_SMALLFONT | UI_DROPSHADOW, 0.7f, color );
}

/* the fuse: a panel of the modern HUD under the mirror (CG_ModernHUD_DrawFuse),
 * the brackets round the carrier for the others */
void CG_HotPotato_Draw2D( void ) {
	vec4_t color;
	int left = CG_HotPotato_FuseMsec(), shield, shieldLength;
	qboolean mine;
	float share, shieldShare;

	if ( !cg.snap || cg.showScores || cg.snap->ps.pm_type == PM_INTERMISSION || CG_IntroCam_IsActive() )
		return;
	shield = CG_HotPotato_ShieldMsec( cg.snap->ps.clientNum );
	shieldLength = CG_HotPotato_ShieldLength( cg.snap->ps.clientNum );
	shieldShare = shieldLength > 0 ? (float)shield / (float)shieldLength : 1.0f;
	if ( shieldShare > 1.0f ) shieldShare = 1.0f;
	if ( !left ) {
		/* between bombs a shield still counts down */
		if ( shield )
			CG_ModernHUD_DrawFuse( "BOMB SHIELD", "Safe from the bomb", shield, shieldShare, qfalse, -1, 0.0f );
		return;
	}
	/* following the carrier: "Jim has it", in red, not "YOU HAVE THE BOMB" */
	mine = potato.carrier == cg.snap->ps.clientNum && !( cg.snap->ps.pm_flags & PMF_FOLLOW );
	share = potato.length > 0 ? (float)left / (float)potato.length : 1.0f;
	if ( share > 1.0f ) share = 1.0f;

	if ( potato.carrier != cg.snap->ps.clientNum ) {	/* not round the car we drive or follow */
		CG_SetScreenPlacement( PLACE_CENTER, PLACE_TOP );
		POTATO_SET4( color, 1.0f, 0.25f, 0.15f, 1.0f );
		CG_HotPotato_DrawBrackets( color );
		CG_PopScreenPlacement();
	}
	CG_ModernHUD_DrawFuse( mine ? "HOT POTATO" : "BOMB",
		mine ? "YOU HAVE THE BOMB" : va( "%s has it", CG_HotPotato_Name( potato.carrier ) ), left, share, mine,
		shield, shieldShare );
}
