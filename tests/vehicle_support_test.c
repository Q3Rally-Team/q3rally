#include <assert.h>

/* Use the same movement setup and clock as the existing flat-road fixture. */
#define main DragSweepMain
#include "../tools/drag/launch_sweep.c"
#undef main
#include "game/bg_local.h"

static vec3_t roadNormal;
static float roadEnd;
static qboolean curbEnabled;
static int roadSurface;

static int RoadContents( const vec3_t point, int pass ) {
	return point[0] <= roadEnd && DotProduct( roadNormal, point ) < 0 ?
		CONTENTS_SOLID : 0;
}

static void SetContact( trace_t *trace, const vec3_t start, const vec3_t end,
		const vec3_t normal, float fraction, int material ) {
	vec3_t travel;
	VectorSubtract( end, start, travel );
	VectorMA( start, fraction, travel, trace->endpos );
	VectorCopy( normal, trace->plane.normal );
	trace->plane.type = PlaneTypeForNormal( normal );
	SetPlaneSignbits( &trace->plane );
	trace->fraction = fraction;
	trace->surfaceFlags = material;
	trace->contents = CONTENTS_SOLID;
	trace->entityNum = ENTITYNUM_WORLD;
}

static void RoadTraceShape( trace_t *trace, const vec3_t start, const vec3_t mins,
		const vec3_t maxs, const vec3_t end, qboolean sphere ) {
	const vec3_t curbNormal = { -0.7071068f, 0, 0.7071068f };
	float offset, a, b, fraction;
	int i;

	memset( trace, 0, sizeof( *trace ) );
	trace->fraction = 1;
	trace->entityNum = ENTITYNUM_NONE;
	VectorCopy( end, trace->endpos );
	if ( start[0] > roadEnd && end[0] > roadEnd )
		return;

	/* Expand the plane by the swept box, as for a BSP brush plane. */
	if ( sphere ) {
		assert( maxs[0] == WHEEL_RADIUS && maxs[1] == WHEEL_RADIUS && maxs[2] == WHEEL_RADIUS );
		offset = -WHEEL_RADIUS;
	} else {
		offset = 0;
		for ( i = 0; i < 3; i++ )
			offset += roadNormal[i] * ( roadNormal[i] >= 0 ? mins[i] : maxs[i] );
	}
	a = DotProduct( roadNormal, start ) + offset;
	b = DotProduct( roadNormal, end ) + offset;
	if ( a < -0.001f ) {
		trace->startsolid = qtrue;
		trace->allsolid = b < 0;
	} else if ( b < 0 ) {
		fraction = fmaxf( 0, ( a - 0.125f ) / ( a - b ) );
		if ( start[0] + fraction * ( end[0] - start[0] ) <= roadEnd )
			SetContact( trace, start, end, roadNormal, fraction, roadSurface );
	}

	/* A single bevelled curb face on the left side of the road. */
	if ( curbEnabled && maxs[0] == WHEEL_RADIUS && end[1] > WHEEL_RADIUS ) {
		offset = sphere ? -WHEEL_RADIUS : curbNormal[0] * maxs[0] + curbNormal[2] * mins[2];
		a = DotProduct( curbNormal, start ) + offset;
		b = DotProduct( curbNormal, end ) + offset;
		if ( a >= 0 && b < 0 ) {
			fraction = fmaxf( 0, ( a - 0.125f ) / ( a - b ) );
			if ( fraction < trace->fraction )
				SetContact( trace, start, end, curbNormal, fraction, SURF_METAL );
		}
	}
}

static void RoadTrace( trace_t *trace, const vec3_t start, const vec3_t mins,
		const vec3_t maxs, const vec3_t end, int pass, int mask ) {
	RoadTraceShape( trace, start, mins, maxs, end, qfalse );
}

static void RoadWheelTrace( trace_t *trace, const vec3_t start, const vec3_t mins,
		const vec3_t maxs, const vec3_t end, int pass, int mask ) {
	RoadTraceShape( trace, start, mins, maxs, end, qtrue );
}

static qboolean MapFriction( const carPoint_t *point, float *scof, float *kcof ) {
	return qfalse;
}

static void RoadSetup( pmove_t *movement, playerState_t *state, car_t *car ) {
	setup( movement, state, car );
	movement->dragRace = qfalse;
	movement->trace = RoadTrace;
	movement->traceWheel = RoadWheelTrace;
	movement->pointcontents = RoadContents;
	movement->frictionFunc = MapFriction;
	VectorSet( roadNormal, 0, 0, 1 );
	roadEnd = 1e6f;
	curbEnabled = qfalse;
	roadSurface = SURF_ASPHALT;
	state->origin[2] = 24;
}

static float SlopeTravel( float slope, int axis, qboolean brake, float frictionScale ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	float start = 0, travel;
	int t;

	RoadSetup( &movement, &state, &car );
	roadNormal[axis] = sinf( DEG2RAD( slope ) );
	roadNormal[2] = cosf( DEG2RAD( slope ) );
	state.viewangles[axis == 0 ? PITCH : ROLL] = axis == 0 ? slope : -slope;
	movement.car_friction_scale = frictionScale;
	movement.cmd.buttons = brake ? BUTTON_HANDBRAKE : 0;
	move( &movement, 18 );
	car.gear = 0;
	for ( t = 36; t <= 7200; t += 18 ) {
		move( &movement, t );
		if ( t == 1800 )
			start = state.origin[axis];
	}
	travel = ( state.origin[axis] - start ) / QU_PER_M;
	printf( "slope %.0f axis %d brake %d friction scale %.2f travel %.4f m\n",
		slope, axis, brake, frictionScale, travel );
	return travel;
}

enum { STARTSOLID_MISS, WALL_ONLY, WALL_THEN_ROAD, ROAD_ONLY };
static int contactCase, wheelQueries;

static void ScriptedTrace( trace_t *trace, const vec3_t start, const vec3_t mins,
		const vec3_t maxs, const vec3_t end, int pass, int mask ) {
	const vec3_t wall = { 0, 1, 0 };
	const vec3_t ground = { 0, 0, 1 };
	int query;

	memset( trace, 0, sizeof( *trace ) );
	trace->fraction = 1;
	trace->entityNum = ENTITYNUM_NONE;
	VectorCopy( end, trace->endpos );
	if ( maxs[0] != WHEEL_RADIUS )
		return;
	query = wheelQueries++;
	if ( query == 0 ) {
		if ( contactCase == STARTSOLID_MISS )
			trace->startsolid = qtrue;
		else if ( contactCase == ROAD_ONLY )
			SetContact( trace, start, end, ground, 0.25f, SURF_ASPHALT );
		else
			SetContact( trace, start, end, wall, 0.25f, SURF_ICE );
	} else if ( query == 1 && contactCase == WALL_THEN_ROAD ) {
		SetContact( trace, start, end, ground, 0.25f, SURF_ASPHALT );
	}
}

static void CheckContactTransitions( void ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	const carPoint_t *wheel = &car.sPoints[FL_WHEEL];

	RoadSetup( &movement, &state, &car );
	movement.traceWheel = ScriptedTrace;
	contactCase = WALL_THEN_ROAD;
	wheelQueries = 0;
	move( &movement, 18 );
	assert( wheel->onGround && wheel->normals[0][2] == 1 && wheel->normals[1][1] == 1 );
	assert( wheel->surfaceFlags == SURF_ASPHALT );

	contactCase = ROAD_ONLY;
	wheelQueries = 0;
	move( &movement, 36 );
	assert( wheel->onGround && wheel->normals[0][2] == 1 );
	assert( VectorLengthSquared( wheel->normals[1] ) == 0 );

	contactCase = STARTSOLID_MISS;
	wheelQueries = 0;
	move( &movement, 54 );
	assert( !wheel->onGround && wheel->surfaceFlags == 0 );
	assert( VectorLengthSquared( wheel->normals[0] ) == 0 );
	assert( VectorLengthSquared( wheel->roadContact ) == 0 );

	contactCase = WALL_ONLY;
	wheelQueries = 0;
	move( &movement, 72 );
	assert( !wheel->onGround && wheel->surfaceFlags == 0 );
	assert( wheel->normals[0][1] == 1 );
}

static int SupportedWheels( const car_t *car ) {
	int i, count = 0;
	for ( i = 0; i < FIRST_FRAME_POINT; i++ )
		count += car->sPoints[i].onGround;
	return count;
}

static float FlatRideHeight( qboolean sphere ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	int t;

	RoadSetup( &movement, &state, &car );
	if ( !sphere )
		movement.traceWheel = RoadTrace;
	for ( t = 18; t <= 1800; t += 18 )
		move( &movement, t );
	assert( SupportedWheels( &car ) == 4 );
	return state.origin[2];
}

static float CurbContactPosition( qboolean sphere ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	const carPoint_t *wheel = &car.sPoints[FL_WHEEL];
	int t;

	RoadSetup( &movement, &state, &car );
	if ( !sphere )
		movement.traceWheel = RoadTrace;
	curbEnabled = qtrue;
	state.origin[0] = -110;
	state.velocity[0] = 260;
	for ( t = 18; t <= 540; t += 18 ) {
		move( &movement, t );
		if ( wheel->onGround && wheel->surfaceFlags == SURF_METAL ) {
			assert( car.sPoints[FR_WHEEL].surfaceFlags != SURF_METAL );
			if ( sphere )
				assert( fabsf( wheel->roadContact[0] - wheel->roadContact[2] ) < 0.25f );
			printf( "curb sphere %d at x %.2f qu, patch %.2f %.2f %.2f\n", sphere,
				state.origin[0], wheel->roadContact[0], wheel->roadContact[1], wheel->roadContact[2] );
			return state.origin[0];
		}
	}
	assert( 0 );
	return 0;
}

static void CheckCrest( void ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	int t, lastSupport = 0, peakSupport = 0;

	RoadSetup( &movement, &state, &car );
	roadEnd = 0;
	VectorSet( roadNormal, -0.0871557f, 0, 0.9961947f );
	state.viewangles[PITCH] = -5;
	state.origin[0] = -150;
	state.origin[2] = roadNormal[0] * 150 / roadNormal[2] + 24;
	VectorSet( state.velocity, 540, 0, 47.24f );
	for ( t = 18; t <= 540; t += 18 ) {
		move( &movement, t );
		peakSupport = MAX( peakSupport, SupportedWheels( &car ) );
		if ( SupportedWheels( &car ) )
			lastSupport = t;
	}
	printf( "crest last support %d ms, final height %.3f m\n", lastSupport, state.origin[2] / QU_PER_M );
	assert( peakSupport == 4 && lastSupport > 0 && lastSupport < 540 );
	assert( SupportedWheels( &car ) == 0 );
}

static void CheckBankedLanding( void ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	int t, firstSupport = 0, firstSupportCount = 0, firstStop = 0;

	RoadSetup( &movement, &state, &car );
	state.origin[2] = 65;
	state.viewangles[ROLL] = 10;
	VectorSet( state.velocity, 500, 0, -100 );
	for ( t = 18; t <= 1800; t += 18 ) {
		movement.damage.mod = MOD_UNKNOWN;
		move( &movement, t );
		if ( !firstSupport && SupportedWheels( &car ) ) {
			firstSupport = t;
			firstSupportCount = SupportedWheels( &car );
		}
		if ( !firstStop && movement.damage.mod == MOD_BO_SHOCKS ) {
			firstStop = t;
			assert( fabsf( movement.damage.origin[2] ) < 0.25f );
			assert( movement.damage.origin[1] < -WHEEL_RADIUS );
		}
	}
	printf( "banked landing first support %d ms on %d wheels, first stop %d ms\n",
		firstSupport, firstSupportCount, firstStop );
	assert( firstSupport > 18 && firstSupportCount > 0 && firstSupportCount < 4 );
	assert( firstStop > firstSupport );
	assert( SupportedWheels( &car ) == 4 );
}

static float WetTrack( const vec3_t point ) {
	return 1.0f;
}

static void CheckBrakingInTurn( int surface, qboolean wet ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	int t;
	float entrySpeed;

	RoadSetup( &movement, &state, &car );
	roadSurface = surface;
	if ( wet )
		movement.weatherWetFunc = WetTrack;
	state.velocity[0] = 540;
	for ( t = 18; t <= 360; t += 18 )
		move( &movement, t );
	entrySpeed = VectorLength( state.velocity );
	movement.cmd.forwardmove = -127;
	movement.cmd.rightmove = 60;
	for ( ; t <= 900; t += 18 )
		move( &movement, t );
	printf( "turn braking surface 0x%x wet %d, %.2f -> %.2f m/s, yaw %.1f deg\n",
		(unsigned int)surface, wet, entrySpeed / QU_PER_M,
		VectorLength( state.velocity ) / QU_PER_M, state.viewangles[YAW] );
	assert( VectorLength( state.velocity ) < entrySpeed );
	assert( fabsf( AngleSubtract( state.viewangles[YAW], 0 ) ) > 1 );
}

static const float tireTestLoad = CP_GRAVITY * CP_CAR_MASS * 0.25f;

static void SetLoadedTire( carPoint_t *wheel, float rollingSpeed, float peakGrip, float slidingGrip ) {
	wheel->onGround = qtrue;
	wheel->mass = CP_WHEEL_MASS;
	wheel->scof = peakGrip;
	wheel->kcof = slidingGrip;
	wheel->normals[0][2] = 1.0f;
	wheel->forces[GRAVITY][2] = -tireTestLoad;
	wheel->w = -rollingSpeed / WHEEL_RADIUS;
}

static void SampleTireForce( float step, float forwardSpeed, float sideSpeed,
		float rollingSpeed, float peakGrip, float slidingGrip, vec3_t force ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	carPoint_t *wheel = &car.sPoints[FL_WHEEL];

	RoadSetup( &movement, &state, &car );
	pm = &movement;
	VectorSet( car.sBody.forward, 1, 0, 0 );
	VectorSet( car.sBody.right, 0, -1, 0 );
	VectorSet( car.sBody.up, 0, 0, 1 );
	SetLoadedTire( wheel, rollingSpeed, peakGrip, slidingGrip );
	VectorSet( car.sPoints[FL_FRAME].v, forwardSpeed, sideSpeed, 0 );
	PM_AddRoadForces( &car, &car.sBody, car.sPoints, step );
	VectorCopy( wheel->forces[ROAD], force );
	pm = NULL;
}

static void CheckCombinedTireGrip( void ) {
	vec3_t cornering, braking, sample, previous;
	float ceiling = CP_SCOF * tireTestLoad * OVERCLIP;
	float dry, wet, gravel;
	int speed;

	SampleTireForce( 0.018f, 1600, 250, 1600, CP_SCOF, CP_KCOF, cornering );
	SampleTireForce( 0.018f, 1600, 250, 1000, CP_SCOF, CP_KCOF, braking );
	assert( cornering[1] < braking[1] && braking[1] < 0 && braking[0] < 0 );
	assert( VectorLength( braking ) <= ceiling + 1.0f );
	SampleTireForce( 0.008f, 1600, 250, 1000, CP_SCOF, CP_KCOF, sample );
	assert( VectorCompare( braking, sample ) );
	SampleTireForce( 0.033f, 1600, 250, 1000, CP_SCOF, CP_KCOF, sample );
	assert( VectorCompare( braking, sample ) );

	/* Sweep from free rolling through peak grip to a locked wheel. */
	VectorCopy( cornering, previous );
	for ( speed = 1592; speed >= 0; speed -= 8 ) {
		SampleTireForce( 0.018f, 1600, 250, (float)speed, CP_SCOF, CP_KCOF, sample );
		assert( VectorLength( sample ) <= ceiling + 1.0f );
		assert( Distance( sample, previous ) < 0.04f * ceiling );
		assert( fabsf( sample[1] ) <= fabsf( previous[1] ) + 0.1f );
		VectorCopy( sample, previous );
	}

	dry = VectorLength( braking );
	SampleTireForce( 0.018f, 1600, 250, 1000, CP_SCOF * CP_WET_SCALE,
		CP_KCOF * CP_WET_SCALE, sample );
	wet = VectorLength( sample );
	SampleTireForce( 0.018f, 1600, 250, 1000, CP_GRAVEL_SCOF, CP_GRAVEL_KCOF, sample );
	gravel = VectorLength( sample );
	assert( dry > gravel && gravel > wet );
	printf( "combined grip dry/wet/gravel %.3f/%.3f/%.3f times wheel load\n",
		dry / tireTestLoad, wet / tireTestLoad, gravel / tireTestLoad );
}

static void CheckSkidEffectThreshold( void ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	carPoint_t *left = &car.sPoints[RL_WHEEL];
	carPoint_t *right = &car.sPoints[RR_WHEEL];
	int t;

	RoadSetup( &movement, &state, &car );
	pm = &movement;
	VectorSet( car.sBody.forward, 1, 0, 0 );
	VectorSet( car.sBody.right, 0, -1, 0 );
	VectorSet( car.sBody.up, 0, 0, 1 );
	VectorSet( car.sPoints[RL_FRAME].v, 1600, 710, 0 );
	VectorSet( car.sPoints[RR_FRAME].v, 1600, 0, 0 );
	SetLoadedTire( left, 1600, CP_SCOF, CP_KCOF );
	SetLoadedTire( right, 1600, CP_SCOF, CP_KCOF );

	/* Beyond peak grip, but below the threshold for audible or visible skids. */
	for ( t = 100; t <= 280; t += 18 ) {
		movement.cmd.serverTime = t;
		PM_AddRoadForces( &car, &car.sBody, car.sPoints, 0.018f );
		assert( left->slipping && !left->skidding && !right->skidding );
	}

	car.sPoints[RL_FRAME].v[1] = 0;
	left->w = -800.0f / WHEEL_RADIUS;
	for ( t = 300; t <= 372; t += 18 ) {
		movement.cmd.serverTime = t;
		PM_AddRoadForces( &car, &car.sBody, car.sPoints, 0.018f );
		assert( left->skidding == ( t == 372 ) && !right->skidding );
	}

	left->w = -1020.0f / WHEEL_RADIUS;
	movement.cmd.serverTime = 390;
	PM_AddRoadForces( &car, &car.sBody, car.sPoints, 0.018f );
	assert( left->skidding ); /* Hold through a small decrease in slip. */
	left->forces[GRAVITY][2] = -1000;
	movement.cmd.serverTime = 408;
	PM_AddRoadForces( &car, &car.sBody, car.sPoints, 0.018f );
	assert( !left->skidding ); /* An unloaded tyre leaves no marks. */
	pm = NULL;
}

static void CheckQuietCornering( qboolean wet ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	int t, wheel;

	RoadSetup( &movement, &state, &car );
	if ( wet )
		movement.weatherWetFunc = WetTrack;
	state.velocity[0] = 850;
	move( &movement, 18 );
	car.gear = 3;
	state.stats[STAT_GEAR] = car.gear;
	/* Start with the tyres already rolling at road speed. Injecting only
	 * chassis velocity at spawn would simulate four locked wheels. */
	for ( wheel = 0; wheel < FIRST_FRAME_POINT; wheel++ ) {
		car.sPoints[wheel].w = -state.velocity[0] / WHEEL_RADIUS;
		car.tPoints[wheel].w = car.sPoints[wheel].w;
	}
	movement.cmd.forwardmove = 36;
	for ( t = 36; t <= 540; t += 18 )
		move( &movement, t );

	movement.cmd.rightmove = 26;
	for ( ; t <= 1800; t += 18 ) {
		move( &movement, t );
		for ( wheel = 0; wheel < FIRST_FRAME_POINT; wheel++ )
			assert( !car.sPoints[wheel].skidding );
	}
	assert( fabsf( AngleSubtract( state.viewangles[YAW], 0 ) ) > 5.0f );
}

static void CheckWheelClearanceWhileDriving( int step ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	vec3_t drawnCenter;
	float springLength, minClearance = 0, minDrawnClearance = 0;
	int t, wheel;

	RoadSetup( &movement, &state, &car );
	VectorSet( roadNormal, 0, sinf( DEG2RAD( 3 ) ), cosf( DEG2RAD( 3 ) ) );
	movement.pmove_msec = step;
	movement.weatherWetFunc = WetTrack;
	state.origin[2] = 24;
	state.viewangles[ROLL] = -3;
	state.velocity[0] = 800;
	movement.cmd.forwardmove = 80;

	for ( t = step; t <= 3000; t += step ) {
		movement.cmd.serverTime = t;
		movement.cmd.rightmove = ( t / 500 % 2 ) ? 35 : -35;
		Pmove( &movement );
		for ( wheel = 0; wheel < FIRST_FRAME_POINT; wheel++ ) {
			minClearance = fminf( minClearance,
				DotProduct( roadNormal, car.sPoints[wheel].r ) - WHEEL_RADIUS );
			springLength = Com_Clamp( CP_SPRING_MINLEN, CP_SPRING_MAXLEN,
				car.sBody.curSpringLengths[wheel] );
			VectorMA( car.sPoints[wheel + FIRST_FRAME_POINT].r, -springLength,
				car.sBody.up, drawnCenter );
			minDrawnClearance = fminf( minDrawnClearance,
				DotProduct( roadNormal, drawnCenter ) - WHEEL_RADIUS );
		}
	}

	printf( "driving wheel clearance at %d ms, physical %.3f qu, display %.3f qu\n",
		step, minClearance, minDrawnClearance );
	assert( minClearance > -0.2f );
	assert( minDrawnClearance > -0.75f );
}

static void CheckSteeringStability( int step, int steering, qboolean wet ) {
	pmove_t movement;
	playerState_t state;
	car_t car;
	float maxRoll = 0, maxHeadingError = 0;
	int t, phase;

	RoadSetup( &movement, &state, &car );
	movement.pmove_msec = step;
	if ( wet )
		movement.weatherWetFunc = WetTrack;
	state.velocity[0] = 1100;

	/* Alternate acceleration, braking and coasting through repeated
	 * steering reversals. Use real physics steps instead of move()'s 18 ms. */
	for ( t = step; t <= 5000; t += step ) {
		phase = t / 500 % 3;
		movement.cmd.forwardmove = phase == 0 ? 127 : phase == 1 ? -127 : 0;
		movement.cmd.rightmove = phase == 0 ? steering : phase == 1 ? -steering : 0;
		movement.cmd.serverTime = t;
		Pmove( &movement );

		maxRoll = fmaxf( maxRoll, fabsf( AngleSubtract( state.viewangles[ROLL], 0 ) ) );
		if ( VectorLengthSquared( state.velocity ) > 100.0f * 100.0f ) {
			float travelYaw = RAD2DEG( atan2f( state.velocity[1], state.velocity[0] ) );
			maxHeadingError = fmaxf( maxHeadingError,
				fabsf( AngleSubtract( state.viewangles[YAW], travelYaw ) ) );
		}
	}

	printf( "steering reversals step %d wet %d, peak roll %.1f deg, heading deviation %.1f deg\n",
		step, wet, maxRoll, maxHeadingError );
	assert( maxRoll < 30.0f );
	assert( maxHeadingError < 60.0f );
}

int main( void ) {
	float boxHit, sphereHit;
	setvbuf( stdout, NULL, _IONBF, 0 );
	assert( fabsf( FlatRideHeight( qtrue ) - FlatRideHeight( qfalse ) ) < 0.01f );
	assert( fabsf( SlopeTravel( 0, 1, qtrue, 1.1f ) ) < 0.01f );
	assert( fabsf( SlopeTravel( 3, 1, qfalse, 1.1f ) ) < 0.01f );
	assert( fabsf( SlopeTravel( 3, 1, qtrue, 1.1f ) ) < 0.01f );
	assert( fabsf( SlopeTravel( 5, 1, qtrue, 1.1f ) ) < 0.01f );
	assert( SlopeTravel( 3, 0, qfalse, 1.1f ) > 0.1f );
	assert( SlopeTravel( 3, 1, qtrue, 0.01f ) > 0.1f );
	CheckContactTransitions();
	boxHit = CurbContactPosition( qfalse );
	sphereHit = CurbContactPosition( qtrue );
	assert( sphereHit > boxHit );
	CheckCrest();
	CheckBankedLanding();
	CheckCombinedTireGrip();
	CheckSkidEffectThreshold();
	CheckQuietCornering( qfalse );
	CheckQuietCornering( qtrue );
	CheckBrakingInTurn( SURF_ASPHALT, qfalse );
	CheckBrakingInTurn( SURF_ASPHALT, qtrue );
	CheckBrakingInTurn( SURF_GRAVEL, qfalse );
	CheckWheelClearanceWhileDriving( 8 );
	CheckWheelClearanceWhileDriving( 18 );
	CheckWheelClearanceWhileDriving( 33 );
	CheckSteeringStability( 8, 40, qfalse );
	CheckSteeringStability( 8, 40, qtrue );
	CheckSteeringStability( 18, 100, qfalse );
	CheckSteeringStability( 18, 100, qtrue );
	CheckSteeringStability( 33, 40, qfalse );
	CheckSteeringStability( 33, 40, qtrue );
	return 0;
}
