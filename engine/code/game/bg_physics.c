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

#include "../qcommon/q_shared.h"
#ifdef QAGAME
#include "g_local.h"
#else
#include "bg_public.h"
//#include "../cgame/cg_local.h"
#endif
#include "bg_local.h"

float CP_CURRENT_GRAVITY;

// not actually used now, use cvars instead
float CP_SPRING_STRENGTH = 110 * (CP_FRAME_MASS / 350.0f) * CP_GRAVITY; // 110
float CP_SHOCK_STRENGTH = 13 * CP_GRAVITY; // 12
float CP_SWAYBAR_STRENGTH = 21 * CP_GRAVITY; // 20 * grav

float CP_M_2_QU = CP_FT_2_QU / CP_FT_2_M; // 35.66
float CP_WR_STRENGTH = 2400.0f * CP_WHEEL_MASS;
float CP_WR_DAMP_STRENGTH = 140.0f * CP_WHEEL_MASS;


static int	numTraces;

#define PM_CLEAN_WALL_IMPACT_THRESHOLD 180.0f
#define PM_CLEAN_WALL_NORMAL_Z_MAX    0.5f
#define PM_MIN_WHEEL_SUPPORT_Z        0.3f
#define PM_WHEEL_CONTACT_SLOP         0.3125f
#define PM_SUSPENSION_STOP_SLOP       0.03125f

#ifdef QAGAME
#define PM_BREAKABLE_IMPACT_THRESHOLD 400.0f
// Q3Rally: a breakable the car drives or lands on is a floor (ramps, bridge
// decks); only hits against its sides count as crashes. A plane whose normal
// points at least this much up (flatter than about 45 degrees) is a floor.
#define PM_BREAKABLE_FLOOR_NORMAL_Z 0.7f

static void PM_RecordBreakableImpact( const trace_t *trace, const vec3_t velocity ) {
	gentity_t	*hit;
	float		impactSpeed;
	float		damage;

	if ( !trace || trace->entityNum < 0 || trace->entityNum >= MAX_GENTITIES ) {
		return;
	}

	hit = &g_entities[trace->entityNum];
	if ( !hit->inuse || !hit->takedamage || !hit->classname ||
		Q_stricmp( hit->classname, "func_breakable" ) ) {
		return;
	}

	// driving up a breakable ramp or landing on a breakable deck is not a
	// crash: before, every hard wheel contact took health away, and a ramp
	// broke after a few frames whatever its health was
	if ( trace->plane.normal[2] >= PM_BREAKABLE_FLOOR_NORMAL_Z ) {
		return;
	}

	impactSpeed = -DotProduct( velocity, trace->plane.normal );
	if ( impactSpeed <= PM_BREAKABLE_IMPACT_THRESHOLD ) {
		return;
	}
	damage = impactSpeed / 25.0f;
	if ( damage <= pm->breakableDamage.damage ) {
		return;
	}

	pm->breakableDamage.damage = damage;
	pm->breakableDamage.mod = MOD_VEHICLE_COLLISION;
	pm->breakableDamage.dflags = DAMAGE_NO_KNOCKBACK;
	pm->breakableDamage.otherEnt = trace->entityNum;
	VectorCopy( trace->endpos, pm->breakableDamage.origin );
	VectorCopy( trace->plane.normal, pm->breakableDamage.dir );
}
#endif

/*
================================================================================
PM_DebugDynamics
================================================================================
*/
void PM_DebugDynamics( carBody_t *body, carPoint_t *points ){
	Com_Printf("\n");
	Com_Printf("PM_DebugDynamics: point ORIGIN - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].r[0], points[pm->pDebug-1].r[1], points[pm->pDebug-1].r[2]);
	Com_Printf("PM_DebugDynamics: point VELOCITY - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].v[0], points[pm->pDebug-1].v[1], points[pm->pDebug-1].v[2]);

	Com_Printf("PM_DebugDynamics: point ONGROUND - %i\n", points[pm->pDebug-1].onGround);
	Com_Printf("PM_DebugDynamics: point NORMAL 1- %.3f, %.3f, %.3f\n", points[pm->pDebug-1].normals[0][0], points[pm->pDebug-1].normals[0][1], points[pm->pDebug-1].normals[0][2]);
	Com_Printf("PM_DebugDynamics: point NORMAL 2- %.3f, %.3f, %.3f\n", points[pm->pDebug-1].normals[1][0], points[pm->pDebug-1].normals[1][1], points[pm->pDebug-1].normals[1][2]);
	Com_Printf("PM_DebugDynamics: point NORMAL 3- %.3f, %.3f, %.3f\n", points[pm->pDebug-1].normals[2][0], points[pm->pDebug-1].normals[2][1], points[pm->pDebug-1].normals[2][2]);
//	Com_Printf("PM_DebugDynamics: point MASS - %.3f\n", points[pm->pDebug-1].mass);

	Com_Printf("PM_DebugDynamics: body ORIGIN - %.3f, %.3f, %.3f\n", body->r[0], body->r[1], body->r[2]);
	Com_Printf("PM_DebugDynamics: body VELOCITY - %.3f, %.3f, %.3f\n", body->v[0], body->v[1], body->v[2]);
	Com_Printf("PM_DebugDynamics: body ANG VELOCITY - %.3f, %.3f, %.3f\n", body->w[0], body->w[1], body->w[2]);

//	Com_Printf("PM_DebugDynamics: body COM - %.3f, %.3f, %.3f\n", body->CoM[0], body->CoM[1], body->CoM[2]);
//	Com_Printf("PM_DebugDynamics: body MASS - %.3f\n", body->mass);

	Com_Printf("Direction vectors ----------------------------------------\n");

	Com_Printf("PM_DebugDynamics: body FORWARD - %.3f, %.3f, %.3f\n", body->forward[0], body->forward[1], body->forward[2]);
	Com_Printf("PM_DebugDynamics: body RIGHT - %.3f, %.3f, %.3f\n", body->right[0], body->right[1], body->right[2]);
	Com_Printf("PM_DebugDynamics: body UP - %.3f, %.3f, %.3f\n", body->up[0], body->up[1], body->up[2]);
	Com_Printf("\n");
}


/*
================================================================================
PM_DebugForces
================================================================================
*/
void PM_DebugForces( carBody_t *body, carPoint_t *points ){
	Com_Printf("\n");
	Com_Printf("PM_DebugForces: point GRAVITY - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].forces[GRAVITY][0], points[pm->pDebug-1].forces[GRAVITY][1], points[pm->pDebug-1].forces[GRAVITY][2]);
	Com_Printf("PM_DebugForces: point NORMAL - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].forces[NORMAL][0], points[pm->pDebug-1].forces[NORMAL][1], points[pm->pDebug-1].forces[NORMAL][2]);
	Com_Printf("PM_DebugForces: point SHOCK - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].forces[SHOCK][0], points[pm->pDebug-1].forces[SHOCK][1], points[pm->pDebug-1].forces[SHOCK][2]);
	Com_Printf("PM_DebugForces: point SPRING - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].forces[SPRING][0], points[pm->pDebug-1].forces[SPRING][1], points[pm->pDebug-1].forces[SPRING][2]);
	Com_Printf("PM_DebugForces: point ROAD - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].forces[ROAD][0], points[pm->pDebug-1].forces[ROAD][1], points[pm->pDebug-1].forces[ROAD][2]);
	Com_Printf("PM_DebugForces: point INTERNAL - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].forces[INTERNAL][0], points[pm->pDebug-1].forces[INTERNAL][1], points[pm->pDebug-1].forces[INTERNAL][2]);
	Com_Printf("PM_DebugForces: point AIR_FRICTION - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].forces[AIR_FRICTION][0], points[pm->pDebug-1].forces[AIR_FRICTION][1], points[pm->pDebug-1].forces[AIR_FRICTION][2]);

	Com_Printf("PM_DebugForces: point NETFORCE - %.3f, %.3f, %.3f\n", points[pm->pDebug-1].netForce[0], points[pm->pDebug-1].netForce[1], points[pm->pDebug-1].netForce[2]);

	Com_Printf("PM_DebugForces: body netForce - %.3f, %.3f, %.3f\n", body->netForce[0], body->netForce[1], body->netForce[2]);
	Com_Printf("PM_DebugForces: body netMoment - %.3f, %.3f, %.3f\n", body->netMoment[0], body->netMoment[1], body->netMoment[2]);
	Com_Printf("\n");
}


/*
================================================================================
PM_CopyTargetToSource
================================================================================
*/
static void PM_CopyTargetToSource( carBody_t *tBody, carBody_t *sBody, carPoint_t *tPoints, carPoint_t *sPoints){
	memcpy(sBody, tBody, sizeof(carBody_t));
	memcpy(sPoints, tPoints, NUM_CAR_POINTS * sizeof(carPoint_t));
}


/*
===================
PM_SetCoM
===================
*/
void PM_SetCoM( carBody_t *body, carPoint_t *points ){
	vec3_t	temp, origin;
	//vec3_t delta;
	float	totalMass, length;
	int		i;

	VectorClear(temp);

        totalMass = CP_CAR_MASS;


	for (i = FIRST_FRAME_POINT; i < LAST_FRAME_POINT; i++){
		VectorMA(temp, points[i].mass, points[i].r, temp);
//		totalMass += points[i].mass;
	}

	for (i = 0; i < FIRST_FRAME_POINT; i++){
//		VectorSubtract( points[i+4].r, points[i].r, delta );
//		length = DotProduct( body->up, delta );
		length = body->curSpringLengths[i];

		if ( length < CP_SPRING_MINLEN )
		{
			length = CP_SPRING_MINLEN;
			VectorMA( points[i+4].r, length, body->up, origin );
			VectorMA( temp, points[i].mass, origin, temp );
		}
		else if ( length > CP_SPRING_MAXLEN )
		{
			length = CP_SPRING_MAXLEN;
			VectorMA( points[i+4].r, length, body->up, origin );
			VectorMA( temp, points[i].mass, origin, temp );
		}
		else
			VectorMA( temp, points[i].mass, points[i].r, temp );

//		totalMass += points[i].mass;
	}

	VectorScale( temp, 1.0f / totalMass, body->CoM );
}


/*
===========================================================================================
										POINT FUNCTIONS
===========================================================================================
*/


/*
================================================================================
PM_ClearCarForces
================================================================================
*/
static void PM_ClearCarForces( carBody_t *body, carPoint_t *points){
	int		i, j;

	VectorClear( body->netForce );
	VectorClear( body->netMoment);

	for ( i = 0; i < NUM_CAR_POINTS; i++ ){
		VectorClear( points[i].netForce );
		points[i].netMoment = 0;
		for ( j = 0; j < NUM_CAR_FORCES; j++ ){
			VectorClear( points[i].forces[j] );
		}
	}
}


/*
===================
PM_CalculateNetForce
===================
*/
void PM_CalculateNetForce( carPoint_t *point, int pointIndex ){
	int		i;
	float	dot;
//	vec3_t	vecForce, dV;

	VectorClear( point->netForce );

	for (i = 0; i < NUM_CAR_FORCES; i++){
		if (i == NORMAL) continue;
/*
		if (VectorLength(point->forces[i]) >= 1<<23){
			Com_Printf("PM_CalculateNetForce: Car point force %d is greater than %d\n", i, 1<<23);
			Com_Printf("PM_CalculateNetForce: Car point force is %f\n", VectorLength(point->forces[i]));

			VectorNormalize(point->forces[i]);
			VectorScale(point->forces[i], 1<<23, point->forces[i]);
		}
*/
		if ( VectorNAN( point->forces[i] ) )
		{
			Com_Printf( "Force %i on point %i was NAN\n", i, pointIndex );
			continue;
		}

		VectorAdd( point->netForce, point->forces[i], point->netForce );
	}

	VectorClear( point->forces[NORMAL] );
//	VectorClear( vecForce );

	// calculate normal force
	/* A wheel can hit a wall without gaining support for tyre forces. */
	if ( point->onGround || pointIndex < FIRST_FRAME_POINT )
	{
		for ( i = 0; i < 3; i++ )
		{
			if ( VectorLengthSquared( point->normals[i] ) < 10e-2 ) continue;

			// calculate new velocity of wheel after collision
			dot = DotProduct( point->normals[i], point->v );
			if ( dot < -10.0f )
			{
//				VectorScale(point->normals[i], -(1 + point->elasticity) * dot, dV);
//				VectorAdd(point->v, dV, point->v);
				VectorMA( point->v, -(1.0f + point->elasticity) * dot, point->normals[i], point->v );
			}
			else if ( dot < 1.0f )
			{
				// going slow enough so just stop it so it doesnt vibrate
//				VectorScale(point->normals[i], -dot, dV);
//				VectorAdd(point->v, dV, point->v);
				VectorMA( point->v, -dot, point->normals[i], point->v );
			}

			// add normal force to balance the other forces
			dot = OVERCLIP * DotProduct( point->normals[i], point->netForce );
			if (dot < 0)
			{
//				VectorScale(point->normals[i], -dot, vecForce);
//				VectorAdd(point->forces[NORMAL], vecForce, point->forces[NORMAL]);
				VectorMA( point->forces[NORMAL], -dot, point->normals[i], point->forces[NORMAL] );
			}
		}
	}

/*
	if (VectorLength(point->forces[NORMAL]) >= 1<<23) {
		Com_Printf("PM_CalculateNetForce: Car point normal force is greater than %d\n", 1<<23);

		VectorNormalize(point->forces[NORMAL]);
		VectorScale(point->forces[NORMAL], 1<<23, point->forces[NORMAL]);
	}
*/
	VectorAdd( point->netForce, point->forces[NORMAL], point->netForce );
}


/*
===================
PM_AccelerateAndMove
===================
*/
static void PM_AccelerateAndMove( car_t *car, carPoint_t *source, carPoint_t *target, float time )
{
	float	alpha, creep;
	vec3_t	vec, avgAccel;
//	vec3_t	avgVel;

	// kill car if forces too high
	if ( VectorNAN( source->netForce ) )
	{
		Com_Printf( "Blowing up car because of car point force\n" );
		pm->damage.damage = 32000;
		pm->damage.dflags = DAMAGE_NO_PROTECTION;
		pm->damage.otherEnt = -1;
		pm->damage.mod = MOD_HIGH_FORCES;
		return;
	}

	// using const acceleration

	// NOTE: this method is really not right but it works so oh well.

	// target has last netForce still in it
	VectorScale( source->netForce, 0.4f / source->mass, avgAccel );
	VectorMA( source->v, time, avgAccel, target->v );

	VectorAdd( source->v, target->v, vec );
	VectorMA( source->r, time / 2, vec, target->r );

	// UPDATE: use a moment of inertia different than .5*mr^2?
	alpha = (source->netMoment + target->netMoment) / (0.75f * source->mass * WHEEL_RADIUS * WHEEL_RADIUS);
	target->w = source->w + (time / 6.0f) * alpha;

	if (source->w < 0 && target->w > 0)
	{
		target->w = 0;
		target->netMoment = 0;
	}
	if (source->w > 0 && target->w < 0)
	{
		target->w = 0;
		target->netMoment = 0;
	}
	
	// wheels are trying to turn in the wrong direction..
	// FIXME: use force in opposite diretion instead of just
	// stopping the wheels from turning.
	// Play transmission grinding sound if the force is too big

	// PHYSICS TEMP
	/* The fixed 1.5 rad/s dead zone has to be crossed within one step, which
	 * depends on the step length: with short steps (pmove_fixed off at high
	 * frame rates, or a small pmove_msec) a weakly driven wheel never gets out
	 * of it. Drag launches from low revs rely on that, so Drag only stops
	 * wheels that turn the wrong way. */
	creep = ( pm && pm->dragRace ) ? 0.0f : 1.5f;
	if ( car->gear > 0 && target->w > -creep )
	{
//		Com_Printf("You're screwing up your transmission %f\n", target->w);
		target->w = 0;
	}
	else if ( car->gear < 0 && target->w < creep )
	{
//		Com_Printf("You're screwing up your transmission %f\n", target->w);
		target->w = 0;
	}

	target->slipping = source->slipping;
	target->skidding = source->skidding;
	target->skidStartTime = source->skidStartTime;

	// copy netForce and netMoment to target so we can use it during the AccelerateandMove next frame
	VectorCopy( source->netForce, target->netForce );
	target->netMoment = source->netMoment;
}


/*
===========================================================================================
									INITIALIZATION FUNCTIONS
===========================================================================================
*/


/*
===================
PM_UpdateFrameVelocities
===================
*/
static void PM_UpdateFrameVelocities( carBody_t *body, carPoint_t *points )
{
	vec3_t	arm;
	vec3_t	cross;
	int		i;

	for ( i = FIRST_FRAME_POINT; i < NUM_CAR_POINTS; i++ )
	{
		VectorSubtract( points[i].r, body->CoM, arm );
		CrossProduct( body->w, arm, cross );
		VectorAdd( body->v, cross, points[i].v );
	}
}

static void PM_ClearPointContact( carPoint_t *point ) {
	point->onGround = qfalse;
	point->surfaceFlags = 0;
	memset( point->normals, 0, sizeof( point->normals ) );
	VectorClear( point->roadContact );
}


/*
===================
PM_InitializeFrame
===================
*/
static void PM_InitializeFrame( carBody_t *body, carPoint_t *point, float f, float r, float u )
{
	vec3_t	arm;
	vec3_t	cross;

	VectorScale( body->forward, f * WHEEL_FORWARD, arm );
	VectorMA( arm, r * WHEEL_RIGHT, body->right, arm );
	VectorMA( arm, -u * WHEEL_UP, body->up, arm );
	VectorAdd( body->r, arm, point->r );

	CrossProduct( body->w, arm, cross );
	VectorAdd( body->v, cross, point->v );

	PM_ClearPointContact( point );
}


/*
===================
PM_InitializeWheel
===================
*/
static void PM_InitializeWheel( carBody_t *body, carPoint_t *points, int i, int f, int r )
{
	vec3_t	arm;
	vec3_t	cross;

	VectorScale( body->forward, f * WHEEL_FORWARD, arm );
	VectorMA( arm, r * WHEEL_RIGHT, body->right, arm );
	VectorMA( arm, WHEEL_UP, body->up, arm );
	VectorAdd( body->r, arm, points[i].r );

	CrossProduct( body->w, arm, cross );
	VectorAdd( body->v, cross, points[i].v );

	PM_ClearPointContact( &points[i] );
	points[i].skidding = qfalse;
	points[i].skidStartTime = 0;

	// recalculate spring length
	VectorSubtract( points[i+4].r, points[i].r, arm );
	body->curSpringLengths[i] = DotProduct( arm, body->up );
}


/*
===================
PM_InitializeVehicle
===================
*/
void PM_InitializeVehicle( car_t *car, vec3_t origin, vec3_t angles, vec3_t velocity ){
	float	m[3][3];
	int		i;
	float	halfWidth, halfLength, halfHeight;
	float	forwardScale, rightScale, upScale;

	qboolean keep = car->preserveFuel;
	float fuel = car->fuel;
	qboolean leak = car->fuelLeak;

	// UPDATE: use memset?

	VectorCopy(origin, car->sBody.r);
	AnglesToOrientation(angles, car->sBody.t);
//	AnglesToQuaternion(angles, car->sBody.q);
	OrientationToVectors(car->sBody.t, car->sBody.forward, car->sBody.right, car->sBody.up);
	VectorSet( car->sBody.collisionHalfExtents,
		CAR_LENGTH * 0.5f, CAR_WIDTH * 0.5f, CAR_HEIGHT * 0.5f );
	VectorClear( car->sBody.collisionCenterOffset );
	VectorCopy( car->sBody.collisionHalfExtents,
		car->tBody.collisionHalfExtents );
	VectorClear( car->tBody.collisionCenterOffset );
	VectorCopy(velocity, car->sBody.v);
	VectorClear(car->sBody.w);
	VectorClear(car->sBody.L);

	// set locations and velocities of frame points
	PM_InitializeFrame(&car->sBody, &car->sPoints[FL_FRAME],  1.0f, -1.0f, 0.0f);
	PM_InitializeFrame(&car->sBody, &car->sPoints[FR_FRAME],  1.0f,  1.0f, 0.0f);
	PM_InitializeFrame(&car->sBody, &car->sPoints[RL_FRAME], -1.0f, -1.0f, 0.0f);
	PM_InitializeFrame(&car->sBody, &car->sPoints[RR_FRAME], -1.0f,  1.0f, 0.0f);

	// body collision points
	forwardScale = ((CAR_LENGTH/2.0f) - BODY_RADIUS) / WHEEL_FORWARD;
	rightScale = ((CAR_WIDTH/2.0f) - BODY_RADIUS) / WHEEL_RIGHT;
	upScale = (3.0f) / -WHEEL_UP;
	PM_InitializeFrame(&car->sBody, &car->sPoints[FL_BODY],  forwardScale, -rightScale, upScale);
	PM_InitializeFrame(&car->sBody, &car->sPoints[FR_BODY],  forwardScale,  rightScale, upScale);
	PM_InitializeFrame(&car->sBody, &car->sPoints[ML_BODY],  0.0f, -rightScale, upScale);
	PM_InitializeFrame(&car->sBody, &car->sPoints[MR_BODY],  0.0f,  rightScale, upScale);
	PM_InitializeFrame(&car->sBody, &car->sPoints[RL_BODY], -forwardScale, -rightScale, upScale);
	PM_InitializeFrame(&car->sBody, &car->sPoints[RR_BODY], -forwardScale,  rightScale, upScale);

	PM_InitializeFrame(&car->sBody, &car->sPoints[ML_ROOF],  0.0f, -rightScale, 0.6f);
	PM_InitializeFrame(&car->sBody, &car->sPoints[MR_ROOF],  0.0f,  rightScale, 0.6f);

	// set locations and velocities of wheel points
	PM_InitializeWheel(&car->sBody, car->sPoints, FL_WHEEL,  1.0f, -1.0f);
	PM_InitializeWheel(&car->sBody, car->sPoints, FR_WHEEL,  1.0f,  1.0f);
	PM_InitializeWheel(&car->sBody, car->sPoints, RL_WHEEL, -1.0f, -1.0f);
	PM_InitializeWheel(&car->sBody, car->sPoints, RR_WHEEL, -1.0f,  1.0f);

	car->sBody.mass = 4 * CP_FRAME_MASS;
	car->tBody.mass = 4 * CP_FRAME_MASS;

	for (i = 0; i < FIRST_FRAME_POINT; i++){
		car->sPoints[i].mass = CP_WHEEL_MASS;
		car->sPoints[i].elasticity = CP_WHEEL_ELASTICITY;
		car->sPoints[i].scof = CP_SCOF;
		car->sPoints[i].kcof = CP_KCOF;
		car->sPoints[i].slipping = qfalse;
		car->sPoints[i].onGroundTime = 0;
		car->sPoints[i].radius = WHEEL_RADIUS;
		car->tPoints[i].mass = CP_WHEEL_MASS;
		car->tPoints[i].elasticity = CP_WHEEL_ELASTICITY;
		car->tPoints[i].scof = CP_SCOF;
		car->tPoints[i].kcof = CP_KCOF;
		car->tPoints[i].slipping = qfalse;
		PM_ClearPointContact( &car->tPoints[i] );
		car->tPoints[i].onGroundTime = 0;
		car->tPoints[i].radius = WHEEL_RADIUS;
	}

	for (; i < NUM_CAR_POINTS; i++){
		if (i < LAST_FRAME_POINT){
			if( i < 6 )
			{
				car->sPoints[i].mass = 0.5f * car->sBody.mass * pm->car_frontweight_dist;
				car->tPoints[i].mass = 0.5f * car->sBody.mass * pm->car_frontweight_dist;
			}
			else
			{
				car->sPoints[i].mass = 0.5f * car->sBody.mass * (1.0f - pm->car_frontweight_dist);
				car->tPoints[i].mass = 0.5f * car->sBody.mass * (1.0f - pm->car_frontweight_dist);
			}
		}
		else {
			car->sPoints[i].mass = 0.0f;
			car->tPoints[i].mass = 0.0f;
		}
		car->sPoints[i].scof = CP_SCOF;
		car->sPoints[i].kcof = CP_KCOF;
		car->sPoints[i].elasticity = pm->car_body_elasticity;
		car->sPoints[i].slipping = qfalse;
		car->sPoints[i].onGroundTime = 0;
		car->sPoints[i].radius = BODY_RADIUS;
		car->tPoints[i].scof = CP_SCOF;
		car->tPoints[i].kcof = CP_KCOF;
		car->tPoints[i].elasticity = pm->car_body_elasticity;
		car->tPoints[i].slipping = qfalse;
		PM_ClearPointContact( &car->tPoints[i] );
		car->tPoints[i].onGroundTime = 0;
		car->tPoints[i].radius = BODY_RADIUS;
	}

	car->sBody.elasticity = car->sPoints[4].elasticity;
	car->tBody.elasticity = car->sPoints[4].elasticity;

	PM_SetCoM(&car->sBody, car->sPoints);

	halfWidth = CAR_WIDTH / 2.0f;
	halfLength = CAR_LENGTH / 2.0f;
	halfHeight = CAR_HEIGHT / 2.0f;

	car->inverseBodyInertiaTensor[0][0] = pm->car_IT_xScale * 3.0f / (car->sBody.mass * (halfLength * halfLength + halfHeight * halfHeight));
	car->inverseBodyInertiaTensor[1][1] = pm->car_IT_yScale * 3.0f / (car->sBody.mass * (halfWidth * halfWidth + halfHeight * halfHeight));
	car->inverseBodyInertiaTensor[2][2] = pm->car_IT_zScale * 3.0f / (car->sBody.mass * (halfWidth * halfWidth + halfLength * halfLength));

	car->springStrength = CP_SPRING_STRENGTH;
	car->springMaxLength = CP_SPRING_MAXLEN;
	car->springMinLength = CP_SPRING_MINLEN;
//	car->shockStrength = CP_SHOCK_STRENGTH;

	car->gear = pm->dragRace ? 0 : 1;
	car->rpm = CP_RPM_MIN;
	car->fuel = keep ? fuel : CP_MAX_FUEL;
	car->fuelLeak = keep ? leak : qfalse;
	if ( pm->ps ) pm->ps->stats[STAT_FUEL] = (int)car->fuel;
	car->preserveFuel = qfalse;

//	car->aCOF = CP_AIR_COF;
//	car->dfCOF = CP_FRAC_TO_DF;
//	car->ewCOF = CP_ENGINE_TIRE_COF;

	MatrixMultiply(car->sBody.t, car->inverseBodyInertiaTensor, car->sBody.inverseWorldInertiaTensor);
	MatrixTranspose(car->sBody.t, m);
	MatrixMultiply(car->sBody.inverseWorldInertiaTensor, m, car->sBody.inverseWorldInertiaTensor);

	PM_ClearCarForces(&car->sBody, car->sPoints);
	PM_ClearCarForces(&car->tBody, car->tPoints);

	PM_CopyTargetToSource(&car->sBody, &car->tBody, car->sPoints, car->tPoints);
}


/*
===================
PM_SetFluidDensity
===================
*/
static void PM_SetFluidDensity(carPoint_t *points, int i){
	vec3_t	dest;
	int		cont, level, type;

	// check waterlevel
	level = 0;
	type = 0;

	VectorCopy( points[i].r, dest );
	dest[2] = points[i].r[2] - (points[i].radius - 0.5f);
	cont = pm->pointcontents( dest, pm->ps->clientNum );
	if ( cont & MASK_WATER ){ // bottom of point is in the water
		level++;
		type = cont;
	}

	dest[2] = points[i].r[2];
	cont = pm->pointcontents (dest, pm->ps->clientNum );
	if ( cont & MASK_WATER ){ // middle of point is in the water
		level++;
		type = cont;
	}

	dest[2] = points[i].r[2] + (points[i].radius - 0.5f);
	cont = pm->pointcontents (dest, pm->ps->clientNum );
	if ( cont & MASK_WATER ) { // top of point is in the water
		level++;
		type = cont;
	}

	if ( level )
	{
		if (type & CONTENTS_WATER){
			points[i].fluidDensity = (level * CP_WATER_DENSITY + (3.0f - level) * CP_AIR_DENSITY) / 3.0f;
		}
		else if (type & CONTENTS_LAVA){
			points[i].fluidDensity = (level * CP_LAVA_DENSITY + (3.0f - level) * CP_AIR_DENSITY) / 3.0f;
		}
		else if (type & CONTENTS_SLIME){
			points[i].fluidDensity = (level * CP_SLIME_DENSITY + (3.0f - level) * CP_AIR_DENSITY) / 3.0f;
		}
		else{
			points[i].fluidDensity = CP_AIR_DENSITY;
		}

//		Com_Printf("PM_SetFluidDensity: level %i, density %.3f\n", level, points[i].fluidDensity);
	}
	else
	{
		points[i].fluidDensity = CP_AIR_DENSITY;
	}
}


/*
===================
PM_CheckSurfaceFlags
===================
*/
/*
===================
BG_SurfaceGrip

Q3Rally: the friction of a surface (its flags) in the weather: how wet (0
to 1) and how snowed in it is. The physics (PM_CheckSurfaceFlags) and the
HUD's weather panel (how much grip the weather takes) both use it.
===================
*/
void BG_SurfaceGrip( int surfaceFlags, float wet, float snow, float *scof, float *kcof ){
	float f;

	if (surfaceFlags & SURF_SLICK){
		*kcof = CP_ICE_KCOF;
		*scof = CP_ICE_SCOF;
	}
	else if (surfaceFlags & SURF_ICE){
		*kcof = CP_ICE_KCOF;
		*scof = CP_ICE_SCOF;
	}
	else if (surfaceFlags & SURF_SNOW){
		*kcof = CP_SNOW_KCOF;
		*scof = CP_SNOW_SCOF;
	}
	else if (surfaceFlags & SURF_SAND){
		*kcof = CP_SAND_KCOF;
		*scof = CP_SAND_SCOF;
	}
	else if (surfaceFlags & SURF_GRASS){
		*kcof = CP_GRASS_KCOF;
		*scof = CP_GRASS_SCOF;
	}
	else if (surfaceFlags & SURF_GRAVEL){
		*kcof = CP_GRAVEL_KCOF;
		*scof = CP_GRAVEL_SCOF;
	}
	else if (surfaceFlags & SURF_DIRT){
		*kcof = CP_DIRT_KCOF;
		*scof = CP_DIRT_SCOF;
	}
	else if (surfaceFlags & SURF_DUST){
		*kcof = CP_DIRT_KCOF;
		*scof = CP_DIRT_SCOF;
	}
	else if (surfaceFlags & SURF_METAL){
		*kcof = CP_METAL_KCOF;
		*scof = CP_METAL_SCOF;
	}
	else {
		// default: dry asphalt (also covers SURF_ASPHALT)
		*kcof = CP_KCOF;
		*scof = CP_SCOF;
	}

	// fresh snow on the ground: from a dusting to packed snow
	if ( snow > 0.05f && !( surfaceFlags & ( SURF_SNOW | SURF_ICE | SURF_SLICK ) ) ) {
		f = ( snow - 0.05f ) / 0.55f;
		if ( f > 1.0f ) {
			f = 1.0f;
		}
		f = f * f * ( 3.0f - 2.0f * f );
		*kcof += ( CP_SNOW_KCOF - *kcof ) * f;
		*scof += ( CP_SNOW_SCOF - *scof ) * f;
	}

	// a wet surface loses grip in proportion to how wet it is
	if ( wet > 0.0f ) {
		if ( wet > 1.0f ) {
			wet = 1.0f;
		}
		f = 1.0f - ( 1.0f - CP_WET_SCALE ) * wet;
		*kcof *= f;
		*scof *= f;
	}
}

static void PM_CheckSurfaceFlags( const trace_t *trace, carPoint_t *point ){
	float wet, snow;

	// TODO: include rolling friction... harder to roll tires in sand or mud
	point->surfaceFlags = trace->surfaceFlags;

	// Q3Rally weather: how wet and snowed in the ground is here (0 to 1)
	wet = pm->weatherWetFunc ? pm->weatherWetFunc( point->r ) : 0.0f;
	snow = pm->weatherSnowFunc ? pm->weatherSnowFunc( point->r ) : 0.0f;
	if ( trace->surfaceFlags & SURF_WET ) {
		wet = 1.0f;
	}

	if( pm->frictionFunc( point, &point->scof, &point->kcof ) )
	{
		point->kcof *= pm->car_friction_scale;
		point->scof *= pm->car_friction_scale;

		return;
	}

	BG_SurfaceGrip( trace->surfaceFlags, wet, snow, &point->scof, &point->kcof );

	    point->kcof *= pm->car_friction_scale;
	    point->scof *= pm->car_friction_scale;
}


/*
================================================================================
PM_ApplyForce

  This function is largely based on the physics articles and 
  source from Chris Hecker: http://www.d6.com/users/checker/dynamics.htm
================================================================================
*/
void PM_ApplyForce( carBody_t *body, vec3_t force, vec3_t at ){
	vec3_t	arm, moment;

	VectorSubtract( at, body->CoM, arm );

	VectorAdd( body->netForce, force, body->netForce );

	CrossProduct( arm, force, moment);
	VectorAdd( body->netMoment, moment, body->netMoment );
}


/*
================================================================================
PM_ApplyCollision

  Rigid body <-> world collision function.

  
  This function is largely based on the physics articles and 
  source from Chris Hecker: http://www.d6.com/users/checker/dynamics.htm

Given: rigid body, impact origin, impact normal, and elasticity
Find:  the new linear and angular velocities as a result of the impact.
================================================================================
*/
static float PM_ApplyCollision( carBody_t *body, carPoint_t *points, const vec3_t at, const vec3_t normal, float elasticity ){
	vec3_t	arm;
	vec3_t	vP1;
	vec3_t	impulse, impulseMoment;
	vec3_t	delta, cross, cross2;
	float	impulseNum, oppositeImpulseNum, impulseDen, dot;
	int		i;

	VectorSubtract(at, body->CoM, arm);
//	VectorSubtract(at, body->r, arm);

	if (pm->pDebug){
		Com_Printf("PM_ApplyCollision: arm %0.3f, %0.3f, %0.3f\n", arm[0], arm[1], arm[2]);
		Com_Printf("PM_ApplyCollision: normal %0.3f, %0.3f, %0.3f\n", normal[0], normal[1], normal[2]);
	}

	CrossProduct(body->w, arm, cross);
	VectorAdd(body->v, cross, vP1);

	// added from collision
	VectorClear(impulse);
	dot = DotProduct(normal, vP1);
	if ( dot < 0 ){
		impulseNum = -(1.0f + elasticity) * dot;
		oppositeImpulseNum = -(1.0f - elasticity) * dot;

		CrossProduct(arm, normal, cross);
		VectorRotate(cross, body->inverseWorldInertiaTensor, cross2);
		CrossProduct(cross2, arm, cross);
//		Com_Printf( "oneOverMass %f, cross.normal %f\n", 1.0f / body->mass, DotProduct(cross, normal) );
		impulseDen = 1.0f / body->mass + DotProduct(cross, normal);
		/* Guard: if the inertia tensor projection exactly cancels 1/mass the
		   denominator is 0 (or very near 0), which would produce an infinite
		   impulse.  Skip the collision response in that degenerate case. */
		if ( fabs( impulseDen ) < 1e-6f ) {
			return 0.0f;
		}

		VectorScale(normal, impulseNum / impulseDen, impulse);
	}
	else {
		// not hitting surface
//		Com_Printf( "PM_ApplyCollision: not hitting surface, %f\n", dot );
		return 0.0f;
	}

	// apply impulse to primary quantities
	CrossProduct(arm, impulse, impulseMoment);
	VectorScale( impulse, 1.0 / body->mass, impulse );
	VectorAdd(body->v, impulse, body->v);
	VectorAdd(body->L, impulseMoment, body->L);
    
    // compute affected auxiliary quantities
	VectorRotate(body->L, body->inverseWorldInertiaTensor, body->w);

	if ( points ) {
		// temp to help wheel movement when hitting walls
		VectorMA(impulse, -DotProduct(impulse, body->up), body->up, delta);
		for (i = 0; i < FIRST_FRAME_POINT; i++){
			VectorAdd(points[i].v, delta, points[i].v);
		}
		PM_UpdateFrameVelocities(body, points);
	}

	if ( fabs(oppositeImpulseNum / impulseDen) > 5000.0f )
		return fabs(oppositeImpulseNum / impulseDen);
	else
		return 0;
}


#ifdef QAGAME
static void PM_GetCarBoxHalfExtents( const carBody_t *body,
									 vec3_t halfExtents ) {
	int i;
	const float fallback[3] = {
		CAR_LENGTH * 0.5f, CAR_WIDTH * 0.5f, CAR_HEIGHT * 0.5f
	};

	for ( i = 0; i < 3; i++ ) {
		halfExtents[i] = body->collisionHalfExtents[i];
		if ( halfExtents[i] <= 0.0f )
			halfExtents[i] = fallback[i];
	}
}

/* MD3 local +Y points left while the physics basis stores right. */
static void PM_GetCarBoxCenter( const carBody_t *body, vec3_t center ) {
	VectorCopy( body->r, center );
	VectorMA( center, body->collisionCenterOffset[0], body->forward, center );
	VectorMA( center, -body->collisionCenterOffset[1], body->right, center );
	VectorMA( center, body->collisionCenterOffset[2], body->up, center );
}

/* Classify the contacted face in this vehicle's local frame. At rounded
 * corners, use the contact point's normalized local position to break a
 * near-equal normal projection, so opposite cars can resolve different zones
 * from the same world-space contact. */
static carHitZone_t PM_ClassifyCarHitZone( const carBody_t *body,
										 const vec3_t contactPoint,
										 const vec3_t outwardNormal ) {
	vec3_t	contactOffset;
	vec3_t	center, halfExtents;
	float	forwardDot, rightDot, upDot;
	float	forwardPosition, rightPosition;

	if ( !body || VectorLengthSquared( outwardNormal ) < 1e-6f )
		return CAR_HIT_ZONE_NONE;

	forwardDot = DotProduct( outwardNormal, body->forward );
	rightDot = DotProduct( outwardNormal, body->right );
	upDot = DotProduct( outwardNormal, body->up );

	if ( fabs( upDot ) >= fabs( forwardDot ) &&
		 fabs( upDot ) >= fabs( rightDot ) ) {
		return upDot >= 0.0f ? CAR_HIT_ZONE_ROOF : CAR_HIT_ZONE_UNDERBODY;
	}

	if ( fabs( forwardDot ) > fabs( rightDot ) + 0.15f )
		return forwardDot >= 0.0f ? CAR_HIT_ZONE_FRONT : CAR_HIT_ZONE_REAR;
	if ( fabs( rightDot ) > fabs( forwardDot ) + 0.15f )
		return rightDot >= 0.0f ? CAR_HIT_ZONE_RIGHT : CAR_HIT_ZONE_LEFT;

	/* A diagonal corner normal is ambiguous. Resolve it using the contact's
	 * position relative to the model-fitted proxy. */
	PM_GetCarBoxCenter( body, center );
	PM_GetCarBoxHalfExtents( body, halfExtents );
	VectorSubtract( contactPoint, center, contactOffset );
	forwardPosition = fabs( DotProduct( contactOffset, body->forward ) ) /
		halfExtents[0];
	rightPosition = fabs( DotProduct( contactOffset, body->right ) ) /
		halfExtents[1];
	if ( forwardPosition >= rightPosition )
		return forwardDot >= 0.0f ? CAR_HIT_ZONE_FRONT : CAR_HIT_ZONE_REAR;
	return rightDot >= 0.0f ? CAR_HIT_ZONE_RIGHT : CAR_HIT_ZONE_LEFT;
}

#define PM_CAR_CONTACT_SLOP                 0.5f
#define PM_CAR_MAX_POSITION_CORRECTION      12.0f
#define PM_CAR_POSITION_CORRECTION_ITERATIONS 8
#define PM_CAR_CONTACT_TIME_SLOP            0.02f
#define PM_CAR_CONTACT_RESOLVE_PASSES       4

/* Test one separating axis for two oriented boxes. The small negative
 * tolerance keeps contacts stable around floating-point touching. */
static qboolean PM_TestCarBoxAxis( const carBody_t *body1,
								  const carBody_t *body2,
								  const vec3_t testAxis,
								  float *minimumPenetration,
								  vec3_t contactNormal ) {
	vec3_t	axis, center1, center2, centerDelta;
	vec3_t	halfExtents1, halfExtents2;
	float	radius1, radius2, distance, penetration;

	VectorCopy( testAxis, axis );
	if ( VectorNormalize( axis ) < 1e-4f )
		return qtrue;

	PM_GetCarBoxHalfExtents( body1, halfExtents1 );
	PM_GetCarBoxHalfExtents( body2, halfExtents2 );
	radius1 = halfExtents1[0] * fabs( DotProduct( axis, body1->forward ) ) +
		halfExtents1[1] * fabs( DotProduct( axis, body1->right ) ) +
		halfExtents1[2] * fabs( DotProduct( axis, body1->up ) );
	radius2 = halfExtents2[0] * fabs( DotProduct( axis, body2->forward ) ) +
		halfExtents2[1] * fabs( DotProduct( axis, body2->right ) ) +
		halfExtents2[2] * fabs( DotProduct( axis, body2->up ) );

	PM_GetCarBoxCenter( body1, center1 );
	PM_GetCarBoxCenter( body2, center2 );
	VectorSubtract( center1, center2, centerDelta );
	distance = DotProduct( centerDelta, axis );
	penetration = radius1 + radius2 - fabs( distance );
	if ( penetration < -PM_CAR_CONTACT_SLOP )
		return qfalse;

	if ( penetration < *minimumPenetration ) {
		*minimumPenetration = penetration;
		if ( distance < 0.0f )
			VectorScale( axis, -1.0f, contactNormal );
		else
			VectorCopy( axis, contactNormal );
	}

	return qtrue;
}

/* Oriented-box narrow phase using all 15 SAT axes. The returned normal points
 * from body2 toward body1, matching the vehicle impulse convention. */
static qboolean PM_GetCarBoxContact( const carBody_t *body1,
									const carBody_t *body2,
									vec3_t normal, vec3_t contactPoint,
									float *penetration ) {
	vec3_t	axes[15], cross, support1, support2, center1, center2;
	vec3_t	body1Axes[3], body2Axes[3];
	vec3_t	halfExtents1, halfExtents2;
	float	minimumPenetration;
	int		i, j;

	VectorCopy( body1->forward, body1Axes[0] );
	VectorCopy( body1->right, body1Axes[1] );
	VectorCopy( body1->up, body1Axes[2] );
	VectorCopy( body2->forward, body2Axes[0] );
	VectorCopy( body2->right, body2Axes[1] );
	VectorCopy( body2->up, body2Axes[2] );
	for ( i = 0; i < 3; i++ ) {
		VectorCopy( body1Axes[i], axes[i] );
		VectorCopy( body2Axes[i], axes[i + 3] );
	}
	for ( i = 0; i < 3; i++ ) {
		for ( j = 0; j < 3; j++ ) {
			CrossProduct( body1Axes[i], body2Axes[j], cross );
			VectorCopy( cross, axes[6 + i * 3 + j] );
		}
	}

	minimumPenetration = 1e30f;
	for ( i = 0; i < 15; i++ ) {
		if ( !PM_TestCarBoxAxis( body1, body2, axes[i],
				&minimumPenetration, normal ) )
			return qfalse;
	}

	if ( penetration )
		*penetration = minimumPenetration;

	/* Average the two support points along the minimum-penetration axis. */
	PM_GetCarBoxHalfExtents( body1, halfExtents1 );
	PM_GetCarBoxHalfExtents( body2, halfExtents2 );
	PM_GetCarBoxCenter( body1, center1 );
	PM_GetCarBoxCenter( body2, center2 );
	VectorCopy( center1, support1 );
	VectorCopy( center2, support2 );
	{
		vec3_t direction;

		VectorScale( normal, -1.0f, direction );
		for ( i = 0; i < 3; i++ )
			VectorMA( support1, DotProduct( direction, body1Axes[i] ) >= 0.0f ?
				halfExtents1[i] : -halfExtents1[i], body1Axes[i], support1 );

		VectorScale( normal, 1.0f, direction );
		for ( i = 0; i < 3; i++ )
			VectorMA( support2, DotProduct( direction, body2Axes[i] ) >= 0.0f ?
				halfExtents2[i] : -halfExtents2[i], body2Axes[i], support2 );
	}
	VectorAdd( support1, support2, contactPoint );
	VectorScale( contactPoint, 0.5f, contactPoint );
	return qtrue;
}

static void PM_TranslateCarState( car_t *car, const vec3_t offset ) {
	int i;

	VectorAdd( car->sBody.r, offset, car->sBody.r );
	VectorAdd( car->sBody.CoM, offset, car->sBody.CoM );
	VectorAdd( car->tBody.r, offset, car->tBody.r );
	VectorAdd( car->tBody.CoM, offset, car->tBody.CoM );
	for ( i = 0; i < NUM_CAR_POINTS; i++ ) {
		VectorAdd( car->sPoints[i].r, offset, car->sPoints[i].r );
		VectorAdd( car->tPoints[i].r, offset, car->tPoints[i].r );
	}
}

static float PM_ClipCarPositionCorrection( const carBody_t *body,
										 const vec3_t offset,
										 int passEntityNum ) {
	trace_t trace;
	vec3_t mins, maxs, end, center, halfExtents;
	float worldExtent;
	int axis;

	PM_GetCarBoxHalfExtents( body, halfExtents );
	PM_GetCarBoxCenter( body, center );
	for ( axis = 0; axis < 3; axis++ ) {
		worldExtent = halfExtents[0] * fabs( body->forward[axis] ) +
			halfExtents[1] * fabs( body->right[axis] ) +
			halfExtents[2] * fabs( body->up[axis] );
		mins[axis] = -worldExtent;
		maxs[axis] = worldExtent;
	}
	VectorAdd( center, offset, end );
	pm->trace( &trace, center, mins, maxs, end, passEntityNum,
		pm->tracemask & ~CONTENTS_BODY );
	if ( trace.startsolid || trace.allsolid )
		return 0.0f;
	return trace.fraction;
}

static void PM_RecordVehicleCollision( int otherEnt, float normalImpulse,
										 const vec3_t point,
										 const vec3_t normal,
										 qboolean selfWasRamming,
										 qboolean otherWasRamming,
										 const carBody_t *selfBody,
										 const carBody_t *otherBody ) {
	vec3_t selfNormal;

	if ( normalImpulse <= 0.0f ||
		( pm->vehicleCollision.valid && normalImpulse <=
		  pm->vehicleCollision.normalImpulse ) )
		return;

	VectorScale( normal, -1.0f, selfNormal );
	pm->vehicleCollision.valid = qtrue;
	pm->vehicleCollision.otherEnt = otherEnt;
	pm->vehicleCollision.normalImpulse = normalImpulse;
	VectorCopy( point, pm->vehicleCollision.point );
	VectorCopy( normal, pm->vehicleCollision.normal );
	pm->vehicleCollision.selfZone = PM_ClassifyCarHitZone(
		selfBody, point, selfNormal );
	pm->vehicleCollision.otherZone = PM_ClassifyCarHitZone(
		otherBody, point, normal );
	pm->vehicleCollision.selfWasRamming = selfWasRamming;
	pm->vehicleCollision.otherWasRamming = otherWasRamming;
}

static void PM_LinkCorrectedCar( int clientNum, car_t *car ) {
	gentity_t *ent;
	vec3_t origin, halfExtents, center;
	float frontOffset, halfWidth;
	int i;

	if ( clientNum < 0 || clientNum >= MAX_CLIENTS )
		return;
	ent = &g_entities[clientNum];
	if ( !ent->inuse || !ent->client )
		return;

	VectorCopy( car->sBody.r, ent->client->ps.origin );
	VectorCopy( car->sBody.v, ent->client->ps.velocity );
	VectorCopy( car->sBody.L, ent->client->ps.angularMomentum );
	OrientationToAngles( car->sBody.t, ent->client->ps.viewangles );
	PM_GetCarBoxHalfExtents( &car->sBody, halfExtents );
	PM_GetCarBoxCenter( &car->sBody, center );
	frontOffset = halfExtents[0] - halfExtents[1];
	halfWidth = halfExtents[1];
	for ( i = 0; i < 3; i++ ) {
		float worldExtent;

		worldExtent = halfExtents[0] * fabs( car->sBody.forward[i] ) +
			halfExtents[1] * fabs( car->sBody.right[i] ) +
			halfExtents[2] * fabs( car->sBody.up[i] );
		ent->r.mins[i] = center[i] - car->sBody.r[i] - worldExtent;
		ent->r.maxs[i] = center[i] - car->sBody.r[i] + worldExtent;
	}
	G_SetOrigin( ent, car->sBody.r );
	trap_LinkEntity( ent );

	if ( ent->frontBounds && ent->frontBounds->inuse ) {
		VectorSet( ent->frontBounds->r.mins,
			-halfWidth, -halfWidth, -halfExtents[2] );
		VectorSet( ent->frontBounds->r.maxs,
			halfWidth, halfWidth, halfExtents[2] );
		VectorMA( center, frontOffset, car->sBody.forward, origin );
		G_SetOrigin( ent->frontBounds, origin );
		trap_LinkEntity( ent->frontBounds );
	}
	if ( ent->rearBounds && ent->rearBounds->inuse ) {
		VectorSet( ent->rearBounds->r.mins,
			-halfWidth, -halfWidth, -halfExtents[2] );
		VectorSet( ent->rearBounds->r.maxs,
			halfWidth, halfWidth, halfExtents[2] );
		VectorMA( center, -frontOffset, car->sBody.forward, origin );
		G_SetOrigin( ent->rearBounds, origin );
		trap_LinkEntity( ent->rearBounds );
	}
}

static void PM_ApplyModelCollisionBounds( car_t *car, int clientNum ) {
	gclient_t *client;
	vec3_t halfExtents, centerOffset;
	int axis;

	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ||
		!g_entities[clientNum].client )
		return;
	client = g_entities[clientNum].client;

	for ( axis = 0; axis < 3; axis++ ) {
		halfExtents[axis] = ( client->pers.vehicleCollisionMaxs[axis] -
			client->pers.vehicleCollisionMins[axis] ) * 0.5f;
		centerOffset[axis] = ( client->pers.vehicleCollisionMaxs[axis] +
			client->pers.vehicleCollisionMins[axis] ) * 0.5f;
		if ( halfExtents[axis] < 4.0f || halfExtents[axis] > 256.0f ) {
			VectorSet( halfExtents, CAR_LENGTH * 0.5f,
				CAR_WIDTH * 0.5f, CAR_HEIGHT * 0.5f );
			VectorClear( centerOffset );
			break;
		}
	}

	VectorCopy( halfExtents, car->sBody.collisionHalfExtents );
	VectorCopy( centerOffset, car->sBody.collisionCenterOffset );
	VectorCopy( halfExtents, car->tBody.collisionHalfExtents );
	VectorCopy( centerOffset, car->tBody.collisionCenterOffset );
}

/* Resolve overlap after the remaining substep has run. Positional correction
 * is split by inverse mass, clipped against world geometry, and does not add
 * artificial velocity. */
static void PM_ResolveCarBoxPenetration( car_t *car1, car_t *car2,
										 int client1, int client2 ) {
	int			iteration;
	vec3_t		normal, contactPoint, offset1, offset2;
	float		penetration, inverseMass1, inverseMass2, inverseMassSum;
	float		correction, move1, move2, fraction1, fraction2;

	if ( !car1 || !car2 || car1->tBody.mass <= 0.0f ||
		car2->sBody.mass <= 0.0f )
		return;

	for ( iteration = 0; iteration < PM_CAR_POSITION_CORRECTION_ITERATIONS;
		iteration++ ) {
		if ( !PM_GetCarBoxContact( &car1->tBody, &car2->sBody,
				normal, contactPoint, &penetration ) ||
			penetration <= PM_CAR_CONTACT_SLOP )
			break;

		correction = penetration - PM_CAR_CONTACT_SLOP;
		if ( correction > PM_CAR_MAX_POSITION_CORRECTION )
			correction = PM_CAR_MAX_POSITION_CORRECTION;
		inverseMass1 = 1.0f / car1->tBody.mass;
		inverseMass2 = 1.0f / car2->sBody.mass;
		inverseMassSum = inverseMass1 + inverseMass2;
		if ( inverseMassSum <= 1e-6f )
			break;

		move1 = correction * inverseMass1 / inverseMassSum;
		move2 = correction * inverseMass2 / inverseMassSum;
		VectorScale( normal, move1, offset1 );
		VectorScale( normal, -move2, offset2 );
		fraction1 = PM_ClipCarPositionCorrection( &car1->tBody,
			offset1, client1 );
		fraction2 = PM_ClipCarPositionCorrection( &car2->sBody,
			offset2, client2 );
		VectorScale( offset1, fraction1, offset1 );
		VectorScale( offset2, fraction2, offset2 );
		if ( VectorLengthSquared( offset1 ) < 1e-6f &&
			VectorLengthSquared( offset2 ) < 1e-6f )
			break;

		PM_TranslateCarState( car1, offset1 );
		PM_TranslateCarState( car2, offset2 );
		PM_LinkCorrectedCar( client2, car2 );
	}
}

/*
================================================================================
PM_ApplyBodyBodyCollision

  Resolves a normal impulse between two moving car bodies.

Given: 2 rigid bodies, impact origin, impact normal, and elasticity
Find:  the new linear and angular velocities of the two objects as a result of the impact.

  Server-only: cgame side does its own client-prediction without applying
  body-body impulses (the authoritative answer comes from the server). Wrapped
  in QAGAME so cgame builds don't emit -Wunused-function for this static.
================================================================================
*/
static void PM_ApplyBodyBodyCollision( carBody_t *body1, carPoint_t *points1, carBody_t *body2, carPoint_t *points2, vec3_t at, vec3_t normal, float elasticity, float *normalImpulse, qboolean *body1WasRamming, qboolean *body2WasRamming ){
	vec3_t	arm1, arm2, pointVelocity1, pointVelocity2;
	vec3_t	relativeVelocity, impulse, cross, cross2, angularResponse;
	vec3_t	impulseMoment, deltaVelocity, oldAngularVelocity, deltaAngularVelocity;
	float	closingSpeed, impulseDenominator, impulseMagnitude, responseScale;
	float	body1ApproachSpeed, body2ApproachSpeed;
	int		i;

	if ( normalImpulse )
		*normalImpulse = 0.0f;
	if ( body1WasRamming )
		*body1WasRamming = qfalse;
	if ( body2WasRamming )
		*body2WasRamming = qfalse;

	/* The contact normal points from body2 toward body1. Resolve only closing
	 * velocity along this normal, using both contact-point velocities. */
	if ( !body1 || !body2 || body1->mass <= 0.0f || body2->mass <= 0.0f )
		return;
	if ( VectorNormalize( normal ) == 0.0f )
		return;

	VectorSubtract( at, body1->CoM, arm1 );
	VectorSubtract( at, body2->CoM, arm2 );
	CrossProduct( body1->w, arm1, cross );
	VectorAdd( body1->v, cross, pointVelocity1 );
	CrossProduct( body2->w, arm2, cross );
	VectorAdd( body2->v, cross, pointVelocity2 );
	body1ApproachSpeed = -DotProduct( pointVelocity1, normal );
	body2ApproachSpeed = DotProduct( pointVelocity2, normal );
	if ( body1WasRamming && body1ApproachSpeed > 0.0f )
		*body1WasRamming = qtrue;
	if ( body2WasRamming && body2ApproachSpeed > 0.0f )
		*body2WasRamming = qtrue;
	VectorSubtract( pointVelocity1, pointVelocity2, relativeVelocity );
	closingSpeed = -DotProduct( relativeVelocity, normal );
	if ( closingSpeed <= 0.01f )
		return;

	/* Effective inverse mass along the normal, including both angular
	 * responses about the contact point. */
	impulseDenominator = 1.0f / body1->mass + 1.0f / body2->mass;
	CrossProduct( arm1, normal, cross );
	VectorRotate( cross, body1->inverseWorldInertiaTensor, cross2 );
	CrossProduct( cross2, arm1, angularResponse );
	impulseDenominator += DotProduct( angularResponse, normal );
	CrossProduct( arm2, normal, cross );
	VectorRotate( cross, body2->inverseWorldInertiaTensor, cross2 );
	CrossProduct( cross2, arm2, angularResponse );
	impulseDenominator += DotProduct( angularResponse, normal );
	if ( impulseDenominator <= 1e-6f )
		return;

	/* Keep the legacy tuning control as a pair-wide response scale. Applying
	 * it to both sides preserves equal-and-opposite momentum. */
	responseScale = pm->car_impact_transfer;
	if ( responseScale <= 0.0f )
		responseScale = 1.0f;
	if ( responseScale > 1.0f )
		responseScale = 1.0f;
	impulseMagnitude = ( 1.0f + elasticity ) * closingSpeed /
		impulseDenominator * responseScale;
	VectorScale( normal, impulseMagnitude, impulse );
	if ( normalImpulse )
		*normalImpulse = impulseMagnitude;

	/* Apply opposite impulses at the shared contact point. Angular momentum is
	 * generated from each body's actual lever arm, so corner contacts can rotate
	 * both cars according to their inertia. */
	VectorCopy( body1->w, oldAngularVelocity );
	VectorScale( impulse, 1.0f / body1->mass, deltaVelocity );
	VectorAdd( body1->v, deltaVelocity, body1->v );
	CrossProduct( arm1, impulse, impulseMoment );
	VectorAdd( body1->L, impulseMoment, body1->L );
	VectorRotate( body1->L, body1->inverseWorldInertiaTensor, body1->w );
	VectorSubtract( body1->w, oldAngularVelocity, deltaAngularVelocity );
	for ( i = 0; i < FIRST_FRAME_POINT; i++ ) {
		VectorSubtract( points1[i].r, body1->CoM, cross );
		CrossProduct( deltaAngularVelocity, cross, cross2 );
		VectorAdd( points1[i].v, deltaVelocity, points1[i].v );
		VectorAdd( points1[i].v, cross2, points1[i].v );
	}
	PM_UpdateFrameVelocities( body1, points1 );

	VectorInverse( impulse );
	VectorCopy( body2->w, oldAngularVelocity );
	VectorScale( impulse, 1.0f / body2->mass, deltaVelocity );
	VectorAdd( body2->v, deltaVelocity, body2->v );
	CrossProduct( arm2, impulse, impulseMoment );
	VectorAdd( body2->L, impulseMoment, body2->L );
	VectorRotate( body2->L, body2->inverseWorldInertiaTensor, body2->w );
	VectorSubtract( body2->w, oldAngularVelocity, deltaAngularVelocity );
	for ( i = 0; i < FIRST_FRAME_POINT; i++ ) {
		VectorSubtract( points2[i].r, body2->CoM, cross );
		CrossProduct( deltaAngularVelocity, cross, cross2 );
		VectorAdd( points2[i].v, deltaVelocity, points2[i].v );
		VectorAdd( points2[i].v, cross2, points2[i].v );
	}
	PM_UpdateFrameVelocities( body2, points2 );
}
#endif /* QAGAME */



#if 0
/*
================================================================================
PM_ApplyPointBodyCollision

  This function is a hacked up version of PM_ApplyCollision to try to simulate
  the collision between a tire and the body of a car (like when the suspension bottoms out).

Given: rigid body, impact origin, impact normal, and elasticity
Find:  the new linear and angular velocities as a result of the impact.
================================================================================
*/
static void PM_ApplyPointBodyCollision( carBody_t *body, carPoint_t *points, carPoint_t *pt, vec3_t at, vec3_t normal, float elasticity ){
	vec3_t	arm;
	vec3_t	vP1;
	vec3_t	impulse, impulseMoment;
	vec3_t	cross, cross2;
	float	impulseNum, impulseDen;
	float	massFraction;

	VectorSubtract(at, body->CoM, arm);
//	VectorSubtract(at, body->r, arm);

	if (pm->pDebug){
		Com_Printf("PM_ApplyPointBodyCollision: arm %0.3f, %0.3f, %0.3f\n", arm[0], arm[1], arm[2]);
		Com_Printf("PM_ApplyPointBodyCollision: normal %0.3f, %0.3f, %0.3f\n", normal[0], normal[1], normal[2]);
	}

	CrossProduct(body->w, arm, cross);
	VectorAdd(body->v, cross, vP1);

	// added from collision
	VectorClear(impulse);
//	if (DotProduct(normal, vP1) < 0){
		massFraction = (2.0f * pt->mass) / (pt->mass + body->mass);
		impulseNum = massFraction * (DotProduct(normal, pt->v) - DotProduct(normal, vP1));

		CrossProduct(arm, normal, cross);
		VectorRotate(cross, body->inverseWorldInertiaTensor, cross2);
		CrossProduct(cross2, arm, cross);
		impulseDen = 1.0 / body->mass + DotProduct(cross, normal);

		VectorScale(normal, impulseNum / impulseDen, impulse);
//	}

	// apply impulse to primary quantities of rigid body
	VectorMA(body->v, 1.0 / body->mass, impulse, body->v);
	CrossProduct(arm, impulse, impulseMoment);
	VectorAdd(body->L, impulseMoment, body->L);

    // compute affected auxiliary quantities
	VectorRotate(body->L, body->inverseWorldInertiaTensor, body->w);

	VectorMA(pt->v, -1.0 / pt->mass, impulse, pt->v);
/*
	// temp to help wheel movement when hitting walls
	VectorMA(impulse, -DotProduct(impulse, body->up), body->up, delta);
	for (i = 0; i < FIRST_FRAME_POINT; i++){
		VectorMA(points[i].v, 1.0 / body->mass, delta, points[i].v);
	}
*/
	PM_UpdateFrameVelocities(body, points);
}
#endif

#ifdef CGAME
void CG_Sparks( const vec3_t origin, const vec3_t normal, const vec3_t direction, const float speed );
#endif

/*
================================================================================
PM_CarBodyFrictionForces

  Friction forces between the car body and the world

================================================================================
*/
static void PM_CarBodyFrictionForces( car_t *car, carBody_t *body, carPoint_t *points, int i ){
	vec3_t		vel, force;
	float		normalForce;
	float		speed;

	normalForce = DotProduct( body->netForce, points[i].normals[0] );

	if ( normalForce >= 0.0f ) return;

	VectorMA( body->netForce, -normalForce, points[i].normals[0], force );
	VectorMA( points[i].v, -DotProduct( points[i].v, points[i].normals[0] ), points[i].normals[0], vel );
	speed = VectorNormalize( vel );

	if ( VectorLength(force) > fabs( 0.7f * normalForce ) || speed > 2.0f ){
//		VectorNormalize(vel);
		VectorScale( vel, 0.4f * normalForce, force );
	}
	else {
		VectorInverse( force );
	}

	PM_ApplyForce( body, force, points[i].r );

#ifdef CGAME
	if( speed > 20.0f )
	{
		vec3_t	origin;
		float	r;

		r = random() * 5000 / speed;
		if( r < 80 )
		{
			VectorMA( points[i].r, -BODY_RADIUS / 1.5f, points[i].normals[0], origin );
//			VectorInverse( vel );
			VectorMA( vel, 0.1f, points[i].normals[0], vel );
			VectorNormalize( vel );
			CG_Sparks( origin, points[i].normals[0], vel, speed * 0.5f );
		}
	}
#endif
}


/*
================================================================================
PM_Generate_SwayBar_Forces

  Simulates ARBs in the car

================================================================================
*/
static void PM_Generate_SwayBar_Forces(car_t *car, carBody_t *body, carPoint_t *points, int leftWheel, int rightWheel ){
//	vec3_t		lSpring, rSpring;
//	vec3_t		lengthDiff;
	float		dot, force;
//	carPoint_t	*lWheel;
//	carPoint_t	*rWheel;

//	lWheel = &points[leftWheel];
//	rWheel = &points[rightWheel];

	if ( fabs( DotProduct( body->v, body->forward ) ) < 50.0f)
		return;

//	VectorSubtract(points[leftWheel+4].v, lWheel->v, lSpring);
//	VectorSubtract(points[rightWheel+4].v, rWheel->v, rSpring);

//	VectorSubtract(lSpring, rSpring, lengthDiff);

	dot = body->curSpringLengths[leftWheel] - body->curSpringLengths[rightWheel];

	// if dotproduct(lengthDiff, up) < 0, rSpring > lSpring
	// else rSpring < lSpring
//	dot = DotProduct(body->up, lengthDiff);
	force = dot * pm->car_swaybar * CP_GRAVITY;

	if (force < 0 && !points[leftWheel].onGround)
		return;
	else if (force > 0 && !points[rightWheel].onGround)
		return;

	if (force < 0 && pm->ps->viewangles[ROLL] > 0){
//		Com_Printf("Sway bars shouldnt be forcing\n");
		return;
	}
	else if (force > 0 && pm->ps->viewangles[ROLL] < 0){
//		Com_Printf("Sway bars shouldnt be forcing\n");
		return;
	}

//	Com_Printf("PM_Generate_SwayBar_Forces: force %f, roll %f\n", force, pm->ps->viewangles[ROLL]);

//	VectorScale(body->up, force, lWheel->forces[SWAY_BAR]);
	VectorScale(body->up, -force, points[leftWheel+4].forces[SWAY_BAR]);

//	VectorScale(body->up, -force, rWheel->forces[SWAY_BAR]);
	VectorScale(body->up, force, points[rightWheel+4].forces[SWAY_BAR]);
}


/*
================================================================================
PM_Generate_FrameWheel_Forces

  Handles spring and damper physics for the suspension

================================================================================
*/
static int PM_Generate_FrameWheel_Forces(car_t *car, carPoint_t *points, int frameIndex, int wheelIndex ){
	vec3_t		delta, diff;
	float		compression, springVel, length;
	int			hitType;
	carPoint_t	*frame, *wheel;

	hitType = HTYPE_NO_HIT;

	frame = &points[frameIndex];
	wheel = &points[wheelIndex];

	//
	// Calculate forces on the frame
	//

	// spring force based on length of spring (origin difference of the two points)
	length = car->sBody.curSpringLengths[wheelIndex];

	// shock force based on velocity difference of the two points
	VectorSubtract(frame->v, wheel->v, delta);
	springVel = DotProduct(car->sBody.up, delta);

	if (springVel > 0){
		VectorScale(car->sBody.up, -pm->car_shock_up * CP_GRAVITY * springVel, frame->forces[SHOCK]);
	}
	else {
		VectorScale(car->sBody.up, -pm->car_shock_down * CP_GRAVITY * springVel, frame->forces[SHOCK]);
	}

//	compression = springVel > 0 ? 0 : springVel;
//	VectorScale(car->sBody.up, -car->shockStrength * compression, frame->forces[SHOCK]);

	if (length < car->springMinLength){
		if (springVel < 0){
			VectorScale(car->sBody.up, -springVel, diff);
			VectorSubtract(wheel->v, diff, wheel->v);

			if (wheel->onGround){
				// suspension bottomed out and tires are on the ground so we have
				// to treat this as a collision of the frame with the ground

				hitType = HTYPE_BOTTOMED_OUT;
			}
		}
//		length = car->springMinLength;
	}
	else if (length > car->springMaxLength){
		if (springVel > 0){
//			PM_ApplyPointBodyCollision(&car->sBody, &car->sPoints, car->sBody.up, 1.0);
/*
			VectorScale(car->sBody.up, DotProduct(car->sBody.up, wheelVelocity), diff);
			VectorSubtract(wheelVelocity, diff, delta);

			VectorScale(car->sBody.up, DotProduct(car->sBody.up, frameVelocity), diff);
			VectorAdd(delta, diff, wheel->v);
*/
			// move wheel so its not too far out
			VectorMA( wheel->r, length - car->springMaxLength, car->sBody.up, wheel->r );
			car->sBody.curSpringLengths[wheelIndex] = car->springMaxLength;
			
		}
		hitType = HTYPE_MAXED_OUT;
//		length = car->springMaxLength;
	}

	// linear
//	compression = car->springMaxLength - length;

/*
	if (length > car->springMaxLength)
		compression = car->springMaxLength - length;
	else
		compression = (car->springMaxLength*2.0f - length) / 5.0f;
*/

//	x^2
//	compression = car->springMaxLength - length;
//	compression *= compression;

//	exp(x/max dist)

	/* The stop handles impacts beyond the available travel. Do not store
	 * additional spring energy in the penetration between two steps. */
	compression = car->springMaxLength - MAX( length, car->springMinLength );

	if( compression > 0 )
		compression = (car->springMaxLength - car->springMinLength) * (exp( compression / (car->springMaxLength - car->springMinLength)) - 1 ) / 1.718281828f;

	if (compression < 0)
		VectorScale(car->sBody.up, 3.0f * CP_SPRING_STRENGTH * compression, frame->forces[SPRING]);
	else
		VectorScale(car->sBody.up, car->springStrength * compression, frame->forces[SPRING]);

/*
	{
		float	shock = VectorLength( frame->forces[SHOCK] );
		if( shock > CP_MAX_SHOCK_FORCE )
		{
#ifdef GAME
			Com_Printf( "%i Shock Force: %f\n", (wheel - &car->sPoints[0]), shock );
#endif
			VectorScale( frame->forces[SHOCK], CP_MAX_SHOCK_FORCE / shock, frame->forces[SHOCK] );
		}
	}
*/

	//
	// Calculate forces on the tire
	//
	VectorScale(frame->forces[SPRING], -1, wheel->forces[SPRING]);
	VectorScale(frame->forces[SHOCK], -1, wheel->forces[SHOCK]);

	return hitType;
}


/*
================================================================================
PM_CalculateForces

  Main force calculating function for the entire car and the wheels

================================================================================
*/
static void PM_CalculateForces( car_t *car, carBody_t *body, carPoint_t *points, float sec ){
	vec3_t	delta, diff;
	//vec3_t	arm;
	vec3_t	force, hitOrigin, normal;
	float	length, k, b, springVel, dot;
	int		count, numBottomed;
	int		i, hitType, n, pass;
	int		bottomed[FIRST_FRAME_POINT];
	//float	impulseDamage;

	VectorClear(force);

	// add gravity forces
	for (i = 0; i < NUM_CAR_POINTS; i++){
		VectorSet(points[i].forces[GRAVITY], 0, 0, -CP_CURRENT_GRAVITY * points[i].mass);
	}

	numBottomed = 0;

	PM_Generate_SwayBar_Forces(car, body, points, 0, 1);
	PM_Generate_SwayBar_Forces(car, body, points, 2, 3);

	// add spring forces
	for (i = 0; i < FIRST_FRAME_POINT; i++)
	{
//		VectorSubtract(points[i+4].r, points[i].r, delta);
		if ( body->curSpringLengths[i] > 20 )
		{
//			Com_Printf("Initialize wheel %i, frame %f,%f,%f, wheel %f,%f,%f\n", i, points[i+4].r[0], points[i+4].r[1], points[i+4].r[2], points[i].r[0], points[i].r[1], points[i].r[2]);
			if (i == 0)
				PM_InitializeWheel(body, points, i, 1.0f, -1.0f);
			else if (i == 1)
				PM_InitializeWheel(body, points, i, 1.0f, 1.0f);
			else if (i == 2)
				PM_InitializeWheel(body, points, i, -1.0f, -1.0f);
			else if (i == 3)
				PM_InitializeWheel(body, points, i, -1.0f, 1.0f);
		}

		hitType = PM_Generate_FrameWheel_Forces(car, points, i+4, i);

		if ( VectorNAN( points[i].netForce ) )
			Com_Printf("Blowing up car because of car point force on wheel %d\n", i );

		if (hitType == HTYPE_BOTTOMED_OUT)
		{
			bottomed[numBottomed++] = i;
		}
		else if (hitType == HTYPE_MAXED_OUT)
		{
			// add a normal to the frame point
			for ( n = 0; n < 3; n++ )
			{
				if ( VectorLength( points[i+4].normals[n] ) ) continue;
				VectorScale( body->up, -1.0f, points[i+4].normals[n] );
				break;
			}

			VectorAdd( points[i].forces[SPRING], points[i].forces[SHOCK], force );

			dot = DotProduct( force, body->up );
			if ( dot < 0.0f )
				VectorMA( points[i].forces[SPRING], -dot, body->up, points[i].forces[SPRING] );
		}
	}

	if ( numBottomed ) {
		/* Resolve each stop at its tyre patch. A later impulse can push a
		 * preceding contact back into the road, so revisit simultaneous stops. */
		for ( pass = 0; pass < ( numBottomed > 1 ? 4 : 1 ); pass++ ) {
			for ( n = 0; n < numBottomed; n++ ) {
				carPoint_t *wheel = &points[bottomed[n]];
				PM_ApplyCollision( body, NULL, wheel->roadContact, wheel->normals[0], 0.0f );
			}
		}
		PM_UpdateFrameVelocities( body, points );
		VectorCopy( points[bottomed[0]].roadContact, pm->damage.origin );
		VectorCopy( points[bottomed[0]].normals[0], pm->damage.dir );
		pm->damage.dflags = DAMAGE_NO_KNOCKBACK;
		pm->damage.mod = MOD_BO_SHOCKS;
		if ( pm->pDebug > 0 && pm->pDebug <= FIRST_FRAME_POINT ) {
			for ( n = 0; n < numBottomed; n++ ) {
				if ( bottomed[n] == pm->pDebug - 1 )
					Com_Printf( "wheel %d time %d suspension stop\n", pm->pDebug, pm->cmd.serverTime );
			}
		}
	}

	// UPDATE - moved lower down
//	PM_Generate_SwayBar_Forces(body, points, 0, 1);
//	PM_Generate_SwayBar_Forces(body, points, 2, 3);
	
	// calculate frame hits
	VectorClear(hitOrigin);
	VectorClear(normal);
	count = 0;

	for (i = FIRST_FRAME_POINT; i < NUM_CAR_POINTS; i++){
		if ( !points[i].onGround ) continue;
		if ( DotProduct(points[i].v, points[i].normals[0] ) > 0.0f) continue;

		VectorAdd( normal, points[i].normals[0], normal );
		VectorAdd( hitOrigin, points[i].r, hitOrigin );
		count++;
	}

	if ( count != 0 )
	{
		VectorScale(hitOrigin, 1.0 / (float)count, hitOrigin);
		VectorNormalize(normal);

		if (pm->pDebug)
			Com_Printf("PM_CalculateForces: Frame hit a surface at %i spots\n", count);

		/*impulseDamage = */PM_ApplyCollision( body, points, hitOrigin, normal, 0.0f );

		// add normal force
		// FIXME - change this so i can do it only once right before acceleration
		// FIXME: replace with proper normal.netForce
/*
		VectorSet(delta, 0, 0, -CP_CURRENT_GRAVITY * CP_CAR_MASS);
		if (DotProduct(normal, delta) < 0.0f){
			VectorScale(body->up, -OVERCLIP * DotProduct(body->up, delta), body->normalForce);
			PM_ApplyForce(body, body->normalForce, hitOrigin);
		}
*/

		// damage stuff - FIXME: dont take damage for sitting up against walls
		// divide by number of spots hit maybe?
/*
		impulseDamage /= (50000.0f / sec) / count;
		if (impulseDamage > 0.00001f){
			VectorCopy(hitOrigin, pm->damage.origin);
			VectorCopy(normal, pm->damage.dir);
			pm->damage.damage += impulseDamage;
			pm->damage.mod = MOD_WORLD_COLLISION;
		}
*/
		VectorCopy(hitOrigin, pm->damage.origin);
		VectorCopy(normal, pm->damage.dir);
		pm->damage.dflags = DAMAGE_NO_KNOCKBACK;
		pm->damage.mod = MOD_WORLD_COLLISION;
	}

	// steering, acceleration, braking, etc
	PM_AddRoadForces(car, body, points, sec);

	for (i = 0; i < FIRST_FRAME_POINT; i++)
	{
		if ( points[i].onGround ) {
			/* The current suspension passes steady tyre loads to the chassis
			 * at the hub. The full ground-level lever makes the existing
			 * rolling tyre forces overturn the body during steering changes. */
			VectorCopy( points[i].forces[ROAD], force );
			VectorMA( force, -DotProduct( force, body->up ), body->up, force );
			PM_ApplyForce( body, force, points[i].r );
		}
		VectorScale(points[i].forces[ROAD], points[i].mass / points[i+4].mass, points[i].forces[ROAD]);
//	}

	// internal forces to return the wheel to perpendicular
//	for (i = 0; i < FIRST_FRAME_POINT; i++)
//	{
		VectorSubtract( points[i+4].r, points[i].r, delta );
		VectorMA( delta, -DotProduct(delta, car->sBody.up), car->sBody.up, diff );
		length = VectorNormalize(diff);

		if ( length > 2.0f ){
			// k = 10000; // good at 90fps
			k = pm->car_wheel * CP_WHEEL_MASS;

//			b = 2 * sqrt(k * points[i].mass);
			b = pm->car_wheel_damp * CP_WHEEL_MASS;

			VectorScale(diff, -k * length, force);

			VectorSubtract(points[i+4].v, points[i].v, delta);
			VectorMA(delta, -DotProduct(delta, car->sBody.up), car->sBody.up, diff);
			springVel = VectorNormalize(diff);
			VectorMA(force, -b * springVel, diff, force);

//			VectorCopy(force, points[i+4].forces[INTERNAL]);
			VectorScale(force, -1, points[i].forces[INTERNAL]);
		}
	}

	// calculate net forces
	for (i = 0; i < NUM_CAR_POINTS; i++){
		PM_CalculateNetForce(&points[i], i);
	}

	if ( pm->pDebug > 0 && pm->pDebug <= FIRST_FRAME_POINT ) {
		const carPoint_t *wheel = &points[pm->pDebug - 1];
		Com_Printf( "wheel %d time %d support %d normal %.3f %.3f %.3f surface 0x%x load_N %.1f patch %.3f %.3f %.3f\n",
			pm->pDebug, pm->cmd.serverTime, wheel->onGround, wheel->normals[0][0],
			wheel->normals[0][1], wheel->normals[0][2], (unsigned int)wheel->surfaceFlags,
			wheel->onGround ? DotProduct( wheel->forces[NORMAL], wheel->normals[0] ) / CP_M_2_QU : 0.0f,
			wheel->roadContact[0], wheel->roadContact[1], wheel->roadContact[2] );
	}
}


/*
 * The rolling tyre model needs lateral motion before it creates side force.
 * At parking speeds, use the remaining grip to balance the downhill force
 * and bring the lateral velocity to rest. Leave the rolling axis free.
 */
static void PM_ApplyStaticTireFriction( const car_t *car, const carBody_t *body,
		carBody_t *target, float time ) {
	vec3_t normal, right, armSum, arm, impulse, moment;
	float load, grip, rollingForce, reserve, maxForce, maxDeltaV, deltaV;
	float stopSpeed = 0.35f * CP_M_2_QU;
	int i;

	if ( VectorLengthSquared( body->v ) > stopSpeed * stopSpeed ||
		car->throttle > 0.01f )
		return;

	VectorClear( normal );
	VectorClear( armSum );
	maxForce = 0.0f;
	for ( i = 0; i < FIRST_FRAME_POINT; i++ ) {
		const carPoint_t *wheel = &car->sPoints[i];
		if ( !wheel->onGround )
			continue;
		load = DotProduct( wheel->forces[NORMAL], wheel->normals[0] );
		if ( load <= 0.0f )
			continue;
		VectorMA( normal, load, wheel->normals[0], normal );
		grip = load * wheel->scof;
		/* Undo the wheel-to-frame mass scaling of ROAD below the axle. */
		rollingForce = VectorLength( wheel->forces[ROAD] ) *
			car->sPoints[i + FIRST_FRAME_POINT].mass / wheel->mass;
		reserve = grip - rollingForce;
		if ( reserve > 0.0f ) {
			maxForce += reserve;
			VectorSubtract( wheel->roadContact, body->CoM, arm );
			VectorMA( armSum, reserve, arm, armSum );
		}
	}
	if ( maxForce <= 0.0f )
		return;

	VectorNormalize( normal );
	CrossProduct( body->forward, normal, right );
	if ( VectorNormalize( right ) < 0.01f )
		return;
	/* Limit the impulse that cancels the predicted lateral motion by the
	 * grip of this step's contacts. */
	maxDeltaV = maxForce * time / body->mass;
	deltaV = Com_Clamp( -maxDeltaV, maxDeltaV, -DotProduct( target->v, right ) );
	VectorMA( target->v, deltaV, right, target->v );
	/* The resultant of the grip-weighted impulses acts at the weighted patch. */
	VectorScale( armSum, 1.0f / maxForce, arm );
	VectorScale( right, deltaV * body->mass, impulse );
	CrossProduct( arm, impulse, moment );
	VectorAdd( target->L, moment, target->L );
}

/*
================================================================================
PM_AccelerateAndMoveBody

  This function is largely based on the physics articles and 
  source from Chris Hecker: http://www.d6.com/users/checker/dynamics.htm

================================================================================
*/
static void PM_AccelerateAndMoveBody( car_t *car, carBody_t *sBody, carBody_t *tBody, float time ){
	float		m[3][3];
	float		m2[3][3];
	vec3_t		vec;

	vec3_t		force;
	int			i, n;
	float		dot, impulseDamage;
	float		time_2 = time / 2.0f;

	// FIXME: handle collisions here as well?
	// FIXME: just have one normal force for the entire body instead of for each point?
	for (i = FIRST_FRAME_POINT; i < NUM_CAR_POINTS; i++){
		if (!car->sPoints[i].onGround) continue;
		for (n = 0; n < 3; n++){
			if (!VectorLength(car->sPoints[i].normals[n])) continue;
			dot = DotProduct(car->sPoints[i].normals[n], sBody->netForce);
			if (dot >= 0.0f) continue;

			VectorScale(car->sPoints[i].normals[n], -OVERCLIP * dot, force);
			PM_ApplyForce(sBody, force, car->sPoints[i].r);
		}
	}

	// damage stuff
	VectorSubtract(tBody->v, sBody->v, vec);
	impulseDamage = VectorLength(vec);
	if (impulseDamage > 400.0f){
//		Com_Printf("impulseDamage %f\n", impulseDamage);
		pm->damage.damage += impulseDamage / 25.0f;
	}


	// linear
	// NOTE: this method is really not right but it works so oh well.
	// tBody contains netForce from last frame
	VectorAdd(sBody->netForce, tBody->netForce, vec);
	VectorMA(sBody->v, time_2 / sBody->mass, vec, tBody->v);
	VectorAdd(sBody->netMoment, tBody->netMoment, vec);
	VectorMA(sBody->L, time_2, vec, tBody->L);

	PM_ApplyStaticTireFriction( car, sBody, tBody, time );
	VectorAdd(sBody->v, tBody->v, vec);
	VectorMA(sBody->r, time_2, vec, tBody->r);

	VectorRotate(tBody->L, sBody->inverseWorldInertiaTensor, tBody->w);

	VectorAdd(sBody->w, tBody->w, vec);

	m[0][0] = 0;				m[0][1] = time_2 * -vec[2];	m[0][2] = time_2 * vec[1];
	m[1][0] = time_2 * vec[2];	m[1][1] = 0;				m[1][2] = time_2 * -vec[0];
	m[2][0] = time_2 * -vec[1];	m[2][1] = time_2 * vec[0];	m[2][2] = 0;

	MatrixMultiply(m, sBody->t, m2);
	MatrixAdd(sBody->t, m2, tBody->t);
	OrthonormalizeOrientation(tBody->t);

	// Optimization note: check if inverseWorldInertiaTensor is only really
	//    needed for collisions.  If it is then might be best just to calculate
	//    it there since collisions dont usually happen every frame.
	// Note: only used in collisions and converting L to w.  If I can get w
	//    some other way then I can move it.

//	MatrixMultiply(tBody->t, car->inverseBodyInertiaTensor, m);
	// This should be the same as MatrixMultiply(tBody->t, car->inverseBodyInertiaTensor, m);
	// without so many multiplies and adds.
	m[0][0] = car->inverseBodyInertiaTensor[0][0] * tBody->t[0][0];
	m[1][0] = car->inverseBodyInertiaTensor[0][0] * tBody->t[1][0];
	m[2][0] = car->inverseBodyInertiaTensor[0][0] * tBody->t[2][0];

	m[0][1] = car->inverseBodyInertiaTensor[1][1] * tBody->t[0][1];
	m[1][1] = car->inverseBodyInertiaTensor[1][1] * tBody->t[1][1];
	m[2][1] = car->inverseBodyInertiaTensor[1][1] * tBody->t[2][1];

	m[0][2] = car->inverseBodyInertiaTensor[2][2] * tBody->t[0][2];
	m[1][2] = car->inverseBodyInertiaTensor[2][2] * tBody->t[1][2];
	m[2][2] = car->inverseBodyInertiaTensor[2][2] * tBody->t[2][2];

	MatrixTranspose(tBody->t, m2);
	MatrixMultiply(m, m2, tBody->inverseWorldInertiaTensor);

	// generate direction vectors
	OrientationToVectors(tBody->t, tBody->forward, tBody->right, tBody->up);

	// copy netForce and netMoment to target so we can use it next frame
	VectorCopy(sBody->netForce, tBody->netForce);
	VectorCopy(sBody->netMoment, tBody->netMoment);
}


/*
================================================================================
PM_CalculateSecondaryQuantities

  Used in cgame to calculate w and forward, right, up from the new known
  primary values from the server

================================================================================
*/
void PM_CalculateSecondaryQuantities( car_t *car, carBody_t *body, carPoint_t *points ){
	float		m[3][3];
	float		m2[3][3];
	float		forwardScale, rightScale, upScale;
	vec3_t		diff;
	int			i;

//	MatrixMultiply(body->t, car->inverseBodyInertiaTensor, m);
	m[0][0] = car->inverseBodyInertiaTensor[0][0] * body->t[0][0];
	m[1][0] = car->inverseBodyInertiaTensor[0][0] * body->t[1][0];
	m[2][0] = car->inverseBodyInertiaTensor[0][0] * body->t[2][0];

	m[0][1] = car->inverseBodyInertiaTensor[1][1] * body->t[0][1];
	m[1][1] = car->inverseBodyInertiaTensor[1][1] * body->t[1][1];
	m[2][1] = car->inverseBodyInertiaTensor[1][1] * body->t[2][1];

	m[0][2] = car->inverseBodyInertiaTensor[2][2] * body->t[0][2];
	m[1][2] = car->inverseBodyInertiaTensor[2][2] * body->t[1][2];
	m[2][2] = car->inverseBodyInertiaTensor[2][2] * body->t[2][2];

	/* Copy body->t into a local [3][3] buffer before passing to the math
	 * helpers. gcc's -Wstringop-overflow heuristic in -O2 can lose the
	 * array bounds when chasing through `body->t` (a multi-dimensional
	 * array reached via struct pointer) and emits false-positive
	 * "accessing 36 bytes in a region of size 12" warnings. A local
	 * `float[3][3]` makes the size unambiguous and silences the warning
	 * without any runtime cost (the memcpy is 36 bytes / one SIMD op). */
	{
		float bodyT[3][3];

		Com_Memcpy( bodyT, body->t, sizeof(bodyT) );

		MatrixTranspose(bodyT, m2);
		MatrixMultiply(m, m2, body->inverseWorldInertiaTensor);

		VectorRotate(body->L, body->inverseWorldInertiaTensor, body->w);

		OrientationToVectors(bodyT, body->forward, body->right, body->up);
	}

	// set locations and velocities of frame points
	PM_InitializeFrame(body, &points[FL_FRAME],  1.0f, -1.0f, 0.0f);
	PM_InitializeFrame(body, &points[FR_FRAME],  1.0f,  1.0f, 0.0f);
	PM_InitializeFrame(body, &points[RL_FRAME], -1.0f, -1.0f, 0.0f);
	PM_InitializeFrame(body, &points[RR_FRAME], -1.0f,  1.0f, 0.0f);

	// body collision points
	forwardScale = ((CAR_LENGTH/2.0f) - BODY_RADIUS) / WHEEL_FORWARD;
	rightScale = ((CAR_WIDTH/2.0f) - BODY_RADIUS) / WHEEL_RIGHT;
	upScale = (0) / -WHEEL_UP;
	PM_InitializeFrame(body, &points[FL_BODY],  forwardScale, -rightScale, upScale);
	PM_InitializeFrame(body, &points[FR_BODY],  forwardScale,  rightScale, upScale);
	PM_InitializeFrame(body, &points[ML_BODY],  0.0f, -rightScale, upScale);
	PM_InitializeFrame(body, &points[MR_BODY],  0.0f,  rightScale, upScale);
	PM_InitializeFrame(body, &points[RL_BODY], -forwardScale, -rightScale, upScale);
	PM_InitializeFrame(body, &points[RR_BODY], -forwardScale,  rightScale, upScale);

	PM_InitializeFrame(body, &points[ML_ROOF],  0.0f, -rightScale, 0.6f);
	PM_InitializeFrame(body, &points[MR_ROOF],  0.0f,  rightScale, 0.6f);

	// calculate spring lengths
	for( i = 0; i < FIRST_FRAME_POINT; i++ )
	{
		VectorSubtract( points[i+4].r, points[i].r, diff );
		body->curSpringLengths[i] = DotProduct( diff, body->up );
	}

	PM_SetCoM(body, points);

	PM_ClearCarForces(body, points);
	PM_CopyTargetToSource(&car->sBody, &car->tBody, car->sPoints, car->tPoints);
/*
	VectorCopy( car->sBody.v, car->oldBodies[2].v );
	VectorCopy( car->sBody.w, car->oldBodies[2].w );
	VectorCopy( car->sBody.netForce, car->oldBodies[2].netForce );
	VectorCopy( car->sBody.netMoment, car->oldBodies[2].netMoment );

	VectorCopy( car->sBody.v, car->oldBodies[1].v );
	VectorCopy( car->sBody.w, car->oldBodies[1].w );
	VectorCopy( car->sBody.netForce, car->oldBodies[1].netForce );
	VectorCopy( car->sBody.netMoment, car->oldBodies[1].netMoment );

	VectorCopy( car->sBody.v, car->oldBodies[0].v );
	VectorCopy( car->sBody.w, car->oldBodies[0].w );
	VectorCopy( car->sBody.netForce, car->oldBodies[0].netForce );
	VectorCopy( car->sBody.netMoment, car->oldBodies[0].netMoment );

	for( i = 0; i < LAST_RW_POINT; i++ )
	{
		VectorCopy( car->sPoints[i].netForce, car->oldPoints[2][i].netForce );
		VectorCopy( car->sPoints[i].v, car->oldPoints[2][i].v );
		car->oldPoints[2][i].netMoment = car->sPoints[i].netMoment;

		VectorCopy( car->sPoints[i].netForce, car->oldPoints[1][i].netForce );
		VectorCopy( car->sPoints[i].v, car->oldPoints[1][i].v );
		car->oldPoints[1][i].netMoment = car->sPoints[i].netMoment;

		VectorCopy( car->sPoints[i].netForce, car->oldPoints[0][i].netForce );
		VectorCopy( car->sPoints[i].v, car->oldPoints[0][i].v );
		car->oldPoints[0][i].netMoment = car->sPoints[i].netMoment;
	}
*/
}


/*
================================================================================
PM_CalculateTargetBody

  Integrates the current state to find the next state.

================================================================================
*/
static void PM_CalculateTargetBody(car_t *car, carBody_t *sBody, carBody_t *tBody, carPoint_t *sPoints, carPoint_t *tPoints, float time){
	int		i;
	float	forwardScale, rightScale, upScale;
	vec3_t	diff;

	// move body
	PM_AccelerateAndMoveBody( car, sBody, tBody, time );

	// move wheels
	for (i = 0; i < FIRST_FRAME_POINT; i++){
		PM_AccelerateAndMove( car, &sPoints[i], &tPoints[i], time );
	}

	// set locations and velocities of frame points
	PM_InitializeFrame(tBody, &tPoints[FL_FRAME],  1.0f, -1.0f, 0.0f);
	PM_InitializeFrame(tBody, &tPoints[FR_FRAME],  1.0f,  1.0f, 0.0f);
	PM_InitializeFrame(tBody, &tPoints[RL_FRAME], -1.0f, -1.0f, 0.0f);
	PM_InitializeFrame(tBody, &tPoints[RR_FRAME], -1.0f,  1.0f, 0.0f);

	// body collision points
	forwardScale = ((CAR_LENGTH/2.0f) - BODY_RADIUS) / WHEEL_FORWARD;
	rightScale = ((CAR_WIDTH/2.0f) - BODY_RADIUS) / WHEEL_RIGHT;
	upScale = (0) / -WHEEL_UP;
	PM_InitializeFrame(tBody, &tPoints[FL_BODY],  forwardScale, -rightScale, upScale);
	PM_InitializeFrame(tBody, &tPoints[FR_BODY],  forwardScale,  rightScale, upScale);
	PM_InitializeFrame(tBody, &tPoints[ML_BODY],  0.0f, -rightScale, upScale);
	PM_InitializeFrame(tBody, &tPoints[MR_BODY],  0.0f,  rightScale, upScale);
	PM_InitializeFrame(tBody, &tPoints[RL_BODY], -forwardScale, -rightScale, upScale);
	PM_InitializeFrame(tBody, &tPoints[RR_BODY], -forwardScale,  rightScale, upScale);

	PM_InitializeFrame(tBody, &tPoints[ML_ROOF],  0.0f, -rightScale, 0.6f);
	PM_InitializeFrame(tBody, &tPoints[MR_ROOF],  0.0f,  rightScale, 0.6f);

	// calculate spring lengths
	for( i = 0; i < FIRST_FRAME_POINT; i++ )
	{
		VectorSubtract( tPoints[i+4].r, tPoints[i].r, diff );
		tBody->curSpringLengths[i] = DotProduct( diff, tBody->up );
	}

	// set the center of mass
	PM_SetCoM(tBody, tPoints);
}


/*
qboolean PM_Hit_Car( trace_t trace ){
	// hit another car
	vec3_t	f, r, u, delta;
	float	dotF, dotR, dotU;
	qboolean lengthHitOK, widthHitOK, heightHitOK;

	lengthHitOK = qfalse;
	widthHitOK = qfalse;
	heightHitOK = qfalse;

	VectorSubtract(trace.endpos, pm->cars[trace.entityNum]->sBody.r, delta);
	OrientationToVectors(pm->cars[trace.entityNum]->sBody.t, f, r, u);

	// need to add radius of trace box to this check?
	dotF = DotProduct(delta, f);
	dotR = DotProduct(delta, r);
	dotU = DotProduct(delta, u);

	if (dotU < CAR_HEIGHT/2 + WHEEL_RADIUS && dotU > -CAR_HEIGHT/2 - WHEEL_RADIUS){
		heightHitOK = qtrue;
	}
	if (dotF < CAR_LENGTH/2 + WHEEL_RADIUS && dotF > -CAR_LENGTH/2 - WHEEL_RADIUS){
		lengthHitOK = qtrue;
	}
	if (dotR < CAR_WIDTH/2 + WHEEL_RADIUS && dotR > -CAR_WIDTH/2 - WHEEL_RADIUS){
		widthHitOK = qtrue;
	}

//	if (heightHitOK){
#ifdef GAME
//		G_LogPrintf( "%d hit %d\n", pm->ps->clientNum, trace.entityNum);
//		G_LogPrintf( "trace.endpos : %f, %f, %f\n", trace.endpos[0], trace.endpos[1], trace.endpos[2]);
//		G_LogPrintf( "pm->cars[trace.entityNum]->sBody.r : %f, %f, %f\n", pm->cars[trace.entityNum]->sBody.r[0], pm->cars[trace.entityNum]->sBody.r[1], pm->cars[trace.entityNum]->sBody.r[2]);
//		G_LogPrintf( "delta : %f, %f, %f\n", delta[0], delta[1], delta[2]);

//		G_LogPrintf( "height dist: %f, max %f\n", dotU, CAR_HEIGHT/2 + WHEEL_RADIUS);
//		G_LogPrintf( "length dist: %f, max %f\n", dotF, CAR_LENGTH/2 + WHEEL_RADIUS);
//		G_LogPrintf( "width dist: %f, max %f\n", dotR, CAR_WIDTH/2 + WHEEL_RADIUS);
//		G_LogPrintf( "f     : %f, %f, %f\n", f[0], f[1], f[2]);
//		G_LogPrintf( "r     : %f, %f, %f\n", r[0], r[1], r[2]);
//		G_LogPrintf( "u     : %f, %f, %f\n", u[0], u[1], u[2]);
#endif
//	}

	if (widthHitOK){
#ifdef GAME
		G_LogPrintf("width is ok\n");
#endif
		return qtrue;
	}

	if (lengthHitOK && heightHitOK && widthHitOK){
#ifdef GAME
		G_LogPrintf("all dimensions are ok\n");
#endif
		return qtrue;
	}

	return qfalse;
}
*/


/*
===================
PM_Trace_Points

  Traces out the points from current state to next state to check for collisions.
  Partially based on the PM_SlideMove function.

===================
*/
#define	MAX_CLIP_PLANES	3
/* Q3's lcc does not accept the pointer-to-const-array conversion here. */
static void PM_ClipCarPointVelocity( vec3_t vel, vec3_t *clipPlanes, int numplanes ) {
	vec3_t clipVelocity, crease;
	float into;
	int first, second, third;

	for ( first = 0; first < numplanes; first++ ) {
		into = DotProduct( vel, clipPlanes[first] );
		if ( into > 0.01f ) continue;
		VectorMA( vel, -into * OVERCLIP, clipPlanes[first], clipVelocity );
		for ( second = 0; second < numplanes; second++ ) {
			if ( second == first ) continue;
			into = DotProduct( clipVelocity, clipPlanes[second] );
			if ( into > 0.01f ) continue;
			/* Clip against the second plane itself. Reusing the first normal
			 * leaves downward velocity at wall/floor contacts and can carry a
			 * wheel or chassis point through a thin floor. */
			VectorMA( clipVelocity, -into * OVERCLIP, clipPlanes[second], clipVelocity );
			if ( DotProduct( clipVelocity, clipPlanes[first] ) >= 0 ) continue;
			CrossProduct( clipPlanes[first], clipPlanes[second], crease );
			VectorNormalize( crease );
			VectorScale( crease, DotProduct( crease, vel ), clipVelocity );
		}
		/* A crease into a third plane has no remaining sliding direction. */
		for ( third = 0; third < numplanes; third++ ) {
			if ( DotProduct( clipVelocity, clipPlanes[third] ) < -0.01f ) {
				VectorClear( clipVelocity );
				break;
			}
		}
		VectorCopy( clipVelocity, vel );
		return;
	}
}

/* Point contacts can start inside a thin brush after a hard impact. Keep a
 * small inner chassis volume on the valid side of swept world contacts too.
 * This constrains proposed movement, without moving an already invalid car
 * to another position or treating other vehicles as static world geometry. */
static void PM_ConstrainCarBodyToWorld( car_t *car ) {
	const vec3_t mins = {-4, -4, -4}, maxs = {4, 4, 4};
	trace_t trace;
	vec3_t delta, offset;
	float depth, into;
	int iteration, point;

	for ( iteration = 0; iteration < 3; iteration++ ) {
		if ( DistanceSquared( car->sBody.r, car->tBody.r ) < 0.0001f ) break;
		pm->trace( &trace, car->sBody.r, mins, maxs, car->tBody.r,
			pm->ps->clientNum, pm->tracemask & ~CONTENTS_BODY );
		if ( trace.fraction >= 1 || trace.startsolid || trace.allsolid ||
			VectorLengthSquared( trace.plane.normal ) < 0.5f ) break;
		VectorSubtract( car->tBody.r, trace.endpos, delta );
		depth = -DotProduct( delta, trace.plane.normal );
		if ( depth <= 0.001f ) break;
		VectorScale( trace.plane.normal, depth, offset );
		VectorAdd( car->tBody.r, offset, car->tBody.r );
		VectorAdd( car->tBody.CoM, offset, car->tBody.CoM );
		into = DotProduct( car->tBody.v, trace.plane.normal );
		if ( into < 0 ) VectorMA( car->tBody.v, -into, trace.plane.normal, car->tBody.v );
		for ( point = 0; point < NUM_CAR_POINTS; point++ ) {
			VectorAdd( car->tPoints[point].r, offset, car->tPoints[point].r );
			if ( into < 0 ) VectorMA( car->tPoints[point].v, -into,
				trace.plane.normal, car->tPoints[point].v );
		}
	}
}

static void PM_CarPointTraceBounds( const carPoint_t *point, int index, vec3_t mins, vec3_t maxs ) {
	VectorSet( mins, -point->radius, -point->radius, -point->radius );
	VectorSet( maxs,  point->radius,  point->radius,  point->radius );
	if ( index >= LAST_FRAME_POINT ) {
		/* Flatten chassis traces near the top and bottom edges. */
		mins[2] /= 1.5f;
		maxs[2] /= 1.5f;
	}
}

static void PM_ConstrainSuspensionToRoad( car_t *car ) {
	carBody_t *body = &car->tBody;
	carPoint_t *points = car->tPoints;
	vec3_t delta, mins, maxs, end;
	float depth, into, lift = 0.0f;
	qboolean movedWheel = qfalse;
	int i;

	for ( i = 0; i < FIRST_FRAME_POINT; i++ ) {
		carPoint_t *wheel = &points[i];
		if ( !wheel->onGround )
			continue;

		/* The sweep's patch includes the trace margin. Leave a small contact
		 * tolerance so a wheel at rest can find the road on the next sweep. */
		VectorSubtract( wheel->r, wheel->roadContact, delta );
		depth = wheel->radius - DotProduct( delta, wheel->normals[0] ) - PM_WHEEL_CONTACT_SLOP;
		if ( depth > 0.0f ) {
			VectorMA( wheel->r, depth, wheel->normals[0], wheel->r );
			into = DotProduct( wheel->v, wheel->normals[0] );
			if ( into < 0.0f )
				VectorMA( wheel->v, -into, wheel->normals[0], wheel->v );
			VectorSubtract( points[i + FIRST_FRAME_POINT].r, wheel->r, delta );
			body->curSpringLengths[i] = DotProduct( delta, body->up );
			movedWheel = qtrue;
		}

		/* Lift only an upright chassis. Leave a small compression so the
		 * stop can still resolve the impact velocity on the next step. */
		if ( DotProduct( body->up, wheel->normals[0] ) > 0.5f ) {
			lift = MAX( lift, car->springMinLength - PM_SUSPENSION_STOP_SLOP -
				body->curSpringLengths[i] );
		}
	}

	/* Limit any upward chassis correction by the existing chassis hulls.
	 * Keep the supported wheel centres fixed while moving the frame. */
	for ( i = LAST_FRAME_POINT; i < NUM_CAR_POINTS && lift > 0.0f; i++ ) {
		trace_t trace;
		PM_CarPointTraceBounds( &points[i], i, mins, maxs );
		VectorMA( points[i].r, lift, body->up, end );
		pm->trace( &trace, points[i].r, mins, maxs, end, pm->ps->clientNum,
			pm->tracemask & ~CONTENTS_BODY );
		lift *= trace.allsolid ? 0.0f : trace.fraction;
	}
	if ( lift > 0.0f ) {
		VectorMA( body->r, lift, body->up, body->r );
		for ( i = FIRST_FRAME_POINT; i < NUM_CAR_POINTS; i++ )
			VectorMA( points[i].r, lift, body->up, points[i].r );
		for ( i = 0; i < FIRST_FRAME_POINT; i++ )
			body->curSpringLengths[i] += lift;
	}

	if ( movedWheel || lift > 0.0f )
		PM_SetCoM( body, points );
}

static void PM_Trace_Points( car_t *car, carPoint_t *sPoints, carPoint_t *tPoints, float time ){
	vec3_t	maxs, mins;
	vec3_t	start, dest, dir;
	vec3_t	worldDelta, worldOffset;
	float	worldPenetration, worldCorrectionDepth;
#ifdef QAGAME
	qboolean	scriptedObjectPlane;
	qboolean	hitScriptedObject;
	vec3_t	pointCorrection;
	vec3_t	touchVel;
#endif
	trace_t	trace;
	int		i, j;
#ifdef QAGAME
	float	minTrace = 1.0f;
	int		hitFirst = -1;
	int		carHitEntities[MAX_CLIENTS];
	float	carHitFractions[MAX_CLIENTS];
	int		numCarHits = 0;
#endif
	carPoint_t	*sPoint, *tPoint;

#ifdef QAGAME
	int		savedTracemask;
#endif
// new stuff
	int			bumpcount, numbumps;
	int			numplanes;
	vec3_t		vel;
	//int			l;
	float		time_left;
	vec3_t		clipPlanes[MAX_CLIP_PLANES];
	int			contactPlaneCount;
#ifdef QAGAME
#endif
	
	numbumps = 4;
// end

#ifdef QAGAME
	// snapshot tracemask so the in-frame "skip cars after first contact"
	// optimisation cannot leak past this function and silently disable
	// CONTENTS_BODY for the rest of the pmove.
	savedTracemask = pm->tracemask;
#endif

	// should actually do all points
	for( i = 0 ; i < NUM_CAR_POINTS ; i++ ) {
		// skip collision detection of suspension points
		if( i >= FIRST_FRAME_POINT && i < LAST_FRAME_POINT ) continue;

		sPoint = &sPoints[i];
		tPoint = &tPoints[i];
		PM_ClearPointContact( tPoint );
		worldCorrectionDepth = 0.0f;
		VectorClear( worldOffset );

		/* Equal extents turn the wheel capsule into a sphere without changing
		 * the radius measured vertically on a flat road. */
		PM_CarPointTraceBounds( sPoint, i, mins, maxs );

/*
		VectorSubtract( car->sBody.r, sPoints[i].r, dir);
		if (VectorLength(dir))
			VectorScale(dir, 20.0f / VectorLength(dir), dir);

		VectorCopy( sPoints[i].r, start );
		VectorAdd( start, dir, start );

		VectorCopy( tPoints[i].r, dest );

		// trace the frame to target position
		pm->trace( &trace, start, mins, maxs, dest, pm->ps->clientNum, pm->tracemask );

#ifdef GAME
		if (trace.contents & CONTENTS_BODY){
//			G_LogPrintf("car was hit\n");
			if (trace.startsolid)
				Com_Printf("start solid and hit CONTENTS_BODY\n");
			if (trace.allsolid)
				Com_Printf("all solid and hit CONTENTS_BODY\n");

			// need to make it at least a tiny ways
			if (trace.fraction != 0.0f){
				if (trace.fraction < minTrace){
					minTrace = trace.fraction;
					VectorClear(hitOrigin);
					count = 0;
				}
				if (trace.fraction == minTrace){
					VectorAdd(hitOrigin, trace.endpos, hitOrigin);
					count++;
					if (g_entities[trace.entityNum].flags & FL_EXTRA_BBOX)
						hitEnt = g_entities[trace.entityNum].r.ownerNum;
					else
						hitEnt = trace.entityNum;

//					PM_CheckSurfaceFlags( &trace, &tPoints[i] );
				}

//				PM_SetFluidDensity(tPoints, i);
//				continue;
			}

			if (trace.fraction == 0)
				Com_Printf("fraction == 0 and hit CONTENTS_BODY\n");

			// trace the frame to target position but skip other cars
			pm->trace( &trace, start, mins, maxs, dest, pm->ps->clientNum, pm->tracemask & ~CONTENTS_BODY );
		}

		VectorClear(tPoints[i].normals[1]);
#endif

		if (trace.contents & CONTENTS_BODY){
			Com_Printf("hit body again?\n");
		}

		// if the frame is flush on the ground
		if( trace.fraction == 0.0F ) {
			tPoints[i].onGround = qtrue;
			if( VectorLength(trace.plane.normal) > 0.0F ) {
				VectorCopy( trace.plane.normal, tPoints[i].normals[0] );
			}

			PM_CheckSurfaceFlags( &trace, &tPoints[i] );
		} else if (trace.fraction < 1.0F){
			tPoints[i].onGround = qtrue;
			VectorCopy( trace.plane.normal, tPoints[i].normals[0] );

			PM_CheckSurfaceFlags( &trace, &tPoints[i] );
		} else {
			tPoints[i].onGround = qfalse;
			continue;
		}
*/

		// move the point in towards the center of the car
		// this is to try to stop the wheel bboxes from sitting directly on the surface
		// and then not getting a valid trace because it is startsoild

		VectorSubtract( car->sBody.r, sPoint->r, dir);
		if ( VectorLengthSquared(dir) )
			VectorScale( dir, 20.0f / VectorLength(dir), dir );

		VectorAdd( sPoint->r, dir, start );
		VectorCopy( tPoint->r, dest );

/*
		numTraces++;
		pm->trace( &trace, sPoints[i].r, mins, maxs, sPoints[i].r, pm->ps->clientNum, pm->tracemask );

		if( trace.startsolid )
		{
			// if we are starting solid then  offset the starting point otherwise
			// we dont need to.

			Com_Printf( "the start is solid!\n" );

			// try adding on a non zero velocity and the previous normal vector
//			if( VectorLengthSquared( sPoints[i].v ) == 0.0f )
//				VectorMA( sPoints[i].lastNonZeroVelocity, -1.0f, sPoints[i].normals[0], dir );
//			else
				VectorMA( sPoints[i].v, -20.0f, sPoints[i].normals[0], dir );
			VectorNormalize( dir );
			VectorSubtract( sPoints[i].r, dir, start );
		}
		else
			VectorCopy( sPoints[i].r, start );
		VectorCopy( tPoints[i].r, dest );
*/

		// OPTIMIZE: just use sPoints[i].v if not startsolid?
//		VectorSubtract( dest, start, vel );
		VectorSubtract( tPoint->r, start, vel );
		VectorScale( vel, 1 / time, vel );
#ifdef QAGAME
		/* Contact velocity for touched props. 'vel' is the sweep velocity and
		 * includes the 20-unit inward start offset divided by the step time,
		 * which inflated prop hits 2-3x and made them frame-rate dependent.
		 * Props get the point's real movement over this step instead. */
		VectorSubtract( tPoint->r, sPoint->r, touchVel );
		VectorScale( touchVel, 1 / time, touchVel );
#endif

		numplanes = 0;
		contactPlaneCount = 0;
		time_left = time;
#ifdef QAGAME
		hitScriptedObject = qfalse;
#endif

		for ( bumpcount=0 ; bumpcount < numbumps ; bumpcount++ ) {
#ifdef QAGAME
			scriptedObjectPlane = qfalse;
#endif
			VectorMA( start, time_left, vel, dest );

			// see if we can make it there
			numTraces++;
			if ( i < FIRST_FRAME_POINT && pm->traceWheel ) {
				pm->traceWheel( &trace, start, mins, maxs, dest, pm->ps->clientNum, pm->tracemask );
			} else {
				pm->trace( &trace, start, mins, maxs, dest, pm->ps->clientNum, pm->tracemask );
			}
			if ( trace.fraction < 1.0f &&
				!( trace.contents & CONTENTS_BODY ) &&
				VectorLengthSquared( trace.plane.normal ) > 0.0f &&
				fabs( trace.plane.normal[2] ) < PM_CLEAN_WALL_NORMAL_Z_MAX &&
				-DotProduct( vel, trace.plane.normal ) > PM_CLEAN_WALL_IMPACT_THRESHOLD ) {
				pm->collisionDetected = qtrue;
			}

			/* The old point traces clipped only their temporary velocity; the
			 * rigid target could still cross the brush and start the next frame
			 * inside solid. A trace can report startsolid and still provide a
			 * usable exit/contact plane, so only allsolid or a missing plane makes
			 * positional projection impossible here. Leave wheel contacts to the
			 * suspension solver. */
			if ( i >= LAST_FRAME_POINT && trace.fraction < 1.0f &&
				!trace.allsolid &&
				!( trace.contents & CONTENTS_BODY ) &&
				VectorLengthSquared( trace.plane.normal ) > 0.0f ) {
				VectorSubtract( tPoint->r, trace.endpos, worldDelta );
				worldPenetration = -DotProduct( worldDelta,
					trace.plane.normal );
				if ( worldPenetration > worldCorrectionDepth + 0.01f ) {
					worldCorrectionDepth = worldPenetration;
					VectorScale( trace.plane.normal, worldPenetration,
						worldOffset );
				}
			}

#ifdef QAGAME
			/* Keep one useful chassis/world trace after a car impact. The matching
			 * impact state is logged after Pmove; this line gives the trace plane,
			 * contact point, correction, and car state at the first world hit. */
			if ( pm->vehicleCollisionLog && pm->vehicleCollision.valid &&
				!pm->vehicleWorldContactLogged &&
				i >= LAST_FRAME_POINT &&
				!( trace.contents & CONTENTS_BODY ) &&
				( ( trace.fraction < 1.0f && !trace.allsolid &&
					VectorLengthSquared( trace.plane.normal ) > 0.0f ) ||
				  ( trace.allsolid && i >= LAST_FRAME_POINT &&
					trace.entityNum != ENTITYNUM_NONE ) ) ) {
				Com_Printf( "Derby post-impact world trace: time=%d self=%d other=%d "
					"impulse=%.1f pointIndex=%d fraction=%.3f startsolid=%d allsolid=%d "
					"entity=%d contents=0x%x traceEnd=(%.1f %.1f %.1f) "
					"normal=(%.3f %.3f %.3f) correction=(%.1f %.1f %.1f) "
					"car=(%.1f %.1f %.1f) "
					"velocity=(%.1f %.1f %.1f)\n",
					pm->cmd.serverTime, pm->ps->clientNum,
					pm->vehicleCollision.otherEnt,
					pm->vehicleCollision.normalImpulse, i, trace.fraction,
					trace.startsolid, trace.allsolid, trace.entityNum,
					trace.contents, trace.endpos[0], trace.endpos[1],
					trace.endpos[2], trace.plane.normal[0],
					trace.plane.normal[1], trace.plane.normal[2],
					worldOffset[0], worldOffset[1], worldOffset[2],
					car->sBody.r[0], car->sBody.r[1], car->sBody.r[2],
					car->sBody.v[0], car->sBody.v[1], car->sBody.v[2] );
				pm->vehicleWorldContactLogged = qtrue;
			}
#endif

			if ( trace.startsolid && !bumpcount ) {
				VectorCopy( sPoint->r, start );
				VectorSubtract( dest, start, vel );
				VectorScale( vel, 1 / time, vel );

//				Com_Printf("Start point %d is in a solid\n", i);
				continue;
			}

			if (trace.allsolid) {
				// entity is completely trapped in another solid
//				Com_Printf("trace %d is all solid\n", i);
				break;
			}

#ifdef QAGAME
			/* Identify movable scripted props before advancing the traced point;
			 * the response below needs the exact contact position. */
			if ( trace.fraction < 1.0f && ( trace.contents & CONTENTS_BODY ) &&
				trace.entityNum >= 0 && trace.entityNum < ENTITYNUM_MAX_NORMAL ) {
				hitFirst = trace.entityNum;
				if ( g_entities[hitFirst].flags & FL_EXTRA_BBOX )
					hitFirst = g_entities[hitFirst].r.ownerNum;
				if ( hitFirst >= 0 && hitFirst < level.num_entities &&
					hitFirst != pm->ps->clientNum &&
					g_entities[hitFirst].s.eType == ET_SCRIPTED &&
					g_entities[hitFirst].moveable ) {
					scriptedObjectPlane = qtrue;
					hitScriptedObject = qtrue;
				}
			}
#endif

			if (trace.fraction > 0) {
				// actually covered some distance
				VectorCopy( trace.endpos, start );
			}

			if ( trace.fraction == 1 ) {
				break;		// moved the entire distance
			}

			time_left -= time_left * trace.fraction;

			if ( numplanes >= MAX_CLIP_PLANES ) {
				// this shouldn't really happen
//				Com_Printf("numplanes >= MAX_CLIP_PLANES\n");
				break;
			}

			//
			// if this is the same plane we hit before, nudge velocity
			// out along it, which fixes some epsilon issues with
			// non-axial planes
			//

			for ( j = 0 ; j < numplanes; j++ ) {
				if ( DotProduct( trace.plane.normal, clipPlanes[j] ) > 0.99 ) {
					VectorAdd( trace.plane.normal, vel, vel );
					break;
				}
			}

			if ( j < numplanes ) {
				continue;
			}

#ifdef QAGAME
			if (trace.contents & CONTENTS_BODY){
				if (g_entities[trace.entityNum].flags & FL_EXTRA_BBOX){
					hitFirst = g_entities[trace.entityNum].r.ownerNum;
//					Com_Printf("Hit extra bbox\n");
				}
				else
					hitFirst = trace.entityNum;

				/* Defensive self-skip: g_active.c already unlinks our own
				 * front/rear sub-bounds before Pmove, but if anything is ever
				 * mis-ordered (e.g. a future code path runs Pmove without that
				 * unlink) we must not treat a hit on our OWN body or sub-bound
				 * as a vehicle-vs-vehicle collision — it would feed self-self
				 * into PM_ApplyBodyBodyCollision and corrupt our own velocity. */
				if (hitFirst == pm->ps->clientNum) {
					/* skip cars from now on this trace iteration only */
					pm->tracemask &= ~CONTENTS_BODY;
					continue;
				}

				if (g_entities[hitFirst].client){

//					G_LogPrintf("car was hit\n");
//					if (trace.startsolid)
//						Com_Printf("start solid and hit CONTENTS_BODY\n");
//					if (trace.allsolid)
//						Com_Printf("all solid and hit CONTENTS_BODY\n");

					/* Keep every car touched by the broad phase. A single closest
					 * entity loses simultaneous contacts in a tight pack; the SAT
					 * check below filters these candidates by their actual hulls. */
					if ( trace.fraction < minTrace )
						minTrace = trace.fraction;
					for ( j = 0; j < numCarHits; j++ ) {
						if ( carHitEntities[j] == hitFirst )
							break;
					}
					if ( j == numCarHits && numCarHits < MAX_CLIENTS ) {
						carHitEntities[numCarHits] = hitFirst;
						carHitFractions[numCarHits] = trace.fraction;
						numCarHits++;
					} else if ( j < numCarHits && trace.fraction <
						carHitFractions[j] ) {
						carHitFractions[j] = trace.fraction;
					}
					if ( i >= FIRST_FRAME_POINT )
						tPoint->onGround = qtrue;

					/* Keep tracing the other points with CONTENTS_BODY enabled
					 * so one crowded contact cannot hide a second opponent. */
					continue;
				}
				else {
//					Com_Printf( "hit non player CONTENTS_BODY\n" );
					PM_AddTouchEnt( trace.entityNum, trace.endpos, trace.plane.normal, touchVel );
					/* A dynamic scripted prop still blocks this swept point, but its
					 * plane must not become a persistent car support/contact force.
					 * Otherwise the car resolves a movable barrel as a static wall and
					 * can accumulate lethal chassis stress before ClientImpacts applies
					 * the paired object impulse. */
					if ( g_entities[hitFirst].s.eType == ET_SCRIPTED &&
						g_entities[hitFirst].moveable ) {
						scriptedObjectPlane = qtrue;
						hitScriptedObject = qtrue;
					}
					if ( g_entities[hitFirst].s.eType != ET_SCRIPTED ) {
						pm->tracemask &= ~CONTENTS_BODY;
						continue;
					}
				}
			}
#endif

#ifdef QAGAME
			PM_RecordBreakableImpact( &trace, vel );
#endif
			VectorCopy( trace.plane.normal, clipPlanes[numplanes] );
#ifdef QAGAME
			if ( !scriptedObjectPlane )
#endif
			{
				if ( i >= FIRST_FRAME_POINT ) {
					VectorCopy( trace.plane.normal, tPoint->normals[contactPlaneCount] );
					tPoint->onGround = qtrue;
					PM_CheckSurfaceFlags( &trace, tPoint );
				} else if ( !tPoint->onGround && trace.plane.normal[2] > PM_MIN_WHEEL_SUPPORT_Z ) {
					/* Keep the first supporting plane and its material together. */
					VectorCopy( tPoint->normals[0], tPoint->normals[contactPlaneCount] );
					VectorCopy( trace.plane.normal, tPoint->normals[0] );
					VectorMA( trace.endpos, -sPoint->radius, trace.plane.normal, tPoint->roadContact );
					tPoint->onGround = qtrue;
					PM_CheckSurfaceFlags( &trace, tPoint );
				} else {
					/* Wall hits still supply a wheel collision normal. */
					VectorCopy( trace.plane.normal, tPoint->normals[contactPlaneCount] );
				}
				contactPlaneCount++;
			}
			numplanes++;

			//
			// modify velocity so it parallels all of the clip planes
			//

			PM_ClipCarPointVelocity( vel, clipPlanes, numplanes );
		}

		// NEW- copy final position to the point
//		VectorCopy( start, tPoints[i].r );

#ifdef QAGAME
		/* Keep the scripted prop out of the vehicle's predicted rigid-body
		 * volume without treating it as static road/support force. Swept-point
		 * velocity clipping alone is local to this trace, so at high speed the
		 * chassis otherwise advances through the prop before ClientImpacts runs. */
		if ( hitScriptedObject ) {
			VectorSubtract( start, tPoint->r, pointCorrection );
			if ( VectorLengthSquared( pointCorrection ) > 0.0001f ) {
				VectorAdd( car->tBody.r, pointCorrection, car->tBody.r );
				VectorAdd( car->tBody.CoM, pointCorrection, car->tBody.CoM );
				for ( j = 0; j < NUM_CAR_POINTS; j++ )
					VectorAdd( tPoints[j].r, pointCorrection, tPoints[j].r );
			}
		}
#endif

		if ( worldCorrectionDepth > 0.01f ) {
			VectorAdd( car->tBody.r, worldOffset, car->tBody.r );
			VectorAdd( car->tBody.CoM, worldOffset, car->tBody.CoM );
			for ( j = 0; j < NUM_CAR_POINTS; j++ )
				VectorAdd( tPoints[j].r, worldOffset, tPoints[j].r );
		}

		if ( i < FIRST_FRAME_POINT && !tPoint->onGround ) {
			tPoint->skidding = qfalse;
			tPoint->skidStartTime = 0;
		}
		PM_SetFluidDensity( tPoints, i );
	}


#ifdef QAGAME
	if ( numCarHits > 0 && pm->cars ) {
		int		candidate, otherCandidate, carIndex, resolvePass, sortEntity;
		float	sortFraction, impactStrength, carCarElasticity, penetration;
		float	selfRadius, otherRadius, selfTravel, otherTravel, broadphaseRange;
		vec3_t	contactNormal, contactPoint, centerDelta, travelDelta;
		vec3_t	selfHalfExtents, otherHalfExtents;
		qboolean selfWasRamming, otherWasRamming;
		qboolean impactApplied[MAX_CLIENTS];
		car_t	*otherCar;

		/* The engine trace returns only one entity when several broad-phase
		 * boxes overlap the same point. Once a car contact is found, add every
		 * nearby car as a candidate; SAT below rejects loose AABB overlaps. */
		PM_GetCarBoxHalfExtents( &car->sBody, selfHalfExtents );
		selfRadius = VectorLength( selfHalfExtents );
		VectorSubtract( car->tBody.r, car->sBody.r, travelDelta );
		selfTravel = VectorLength( travelDelta ) + selfRadius *
			VectorLength( car->tBody.w ) * time;
		for ( carIndex = 0; carIndex < MAX_CLIENTS; carIndex++ ) {
			if ( carIndex == pm->ps->clientNum || !pm->cars[carIndex] ||
				pm->cars[carIndex] == car ||
				!g_entities[carIndex].inuse || !g_entities[carIndex].client ||
				!( g_entities[carIndex].r.contents & CONTENTS_BODY ) ||
				pm->cars[carIndex]->sBody.mass <= 0.0f )
				continue;
			PM_GetCarBoxHalfExtents( &pm->cars[carIndex]->sBody,
				otherHalfExtents );
			otherRadius = VectorLength( otherHalfExtents );
			VectorSubtract( pm->cars[carIndex]->sBody.r, car->sBody.r,
				centerDelta );
			otherTravel = ( VectorLength( pm->cars[carIndex]->sBody.v ) +
				otherRadius * VectorLength( pm->cars[carIndex]->sBody.w ) ) * time;
			broadphaseRange = selfRadius + otherRadius + selfTravel +
				otherTravel + PM_CAR_CONTACT_SLOP;
			if ( VectorLengthSquared( centerDelta ) >
				broadphaseRange * broadphaseRange )
				continue;

			for ( candidate = 0; candidate < numCarHits; candidate++ ) {
				if ( carHitEntities[candidate] == carIndex )
					break;
			}
			if ( candidate == numCarHits && numCarHits < MAX_CLIENTS ) {
				carHitEntities[numCarHits] = carIndex;
				carHitFractions[numCarHits] = minTrace;
				numCarHits++;
			}
		}

		/* Stable entity order makes a crowded multi-car solve repeatable. */
		for ( candidate = 0; candidate < numCarHits; candidate++ )
			impactApplied[candidate] = qfalse;
		for ( candidate = 0; candidate < numCarHits; candidate++ ) {
			for ( otherCandidate = candidate + 1;
				otherCandidate < numCarHits; otherCandidate++ ) {
				if ( carHitEntities[otherCandidate] < carHitEntities[candidate] ) {
					sortEntity = carHitEntities[candidate];
					carHitEntities[candidate] = carHitEntities[otherCandidate];
					carHitEntities[otherCandidate] = sortEntity;
					sortFraction = carHitFractions[candidate];
					carHitFractions[candidate] = carHitFractions[otherCandidate];
					carHitFractions[otherCandidate] = sortFraction;
				}
			}
		}

		/* Stop at the earliest broad-phase candidate. The actual impulse uses
		 * the OBB contacts; retain all candidates for the end-of-step manifold. */
		PM_CalculateTargetBody(car, &car->sBody, &car->tBody,
			car->sPoints, car->tPoints, time * minTrace);
		PM_ConstrainCarBodyToWorld( car );
		for ( candidate = 0; candidate < numCarHits; candidate++ ) {
			if ( carHitFractions[candidate] >
				minTrace + PM_CAR_CONTACT_TIME_SLOP )
				continue;
			if ( carHitEntities[candidate] < 0 ||
				carHitEntities[candidate] >= MAX_CLIENTS )
				continue;
			otherCar = pm->cars[carHitEntities[candidate]];
			if ( !otherCar || otherCar == car ||
				!PM_GetCarBoxContact( &car->tBody, &otherCar->sBody,
					contactNormal, contactPoint, &penetration ) )
				continue;

			pm->collisionDetected = qtrue;
			carCarElasticity = pm->car_impact_elasticity;
			if ( carCarElasticity < 0.0f || carCarElasticity > 1.0f )
				carCarElasticity = 0.25f;
			selfWasRamming = qfalse;
			otherWasRamming = qfalse;
			PM_ApplyBodyBodyCollision( &car->tBody, car->tPoints,
				&otherCar->sBody, otherCar->sPoints, contactPoint,
				contactNormal, carCarElasticity, &impactStrength,
				&selfWasRamming, &otherWasRamming );
			if ( impactStrength > 0.0f ) {
				impactApplied[candidate] = qtrue;
				PM_RecordVehicleCollision( carHitEntities[candidate],
					impactStrength, contactPoint, contactNormal,
					selfWasRamming, otherWasRamming,
					&car->tBody, &otherCar->sBody );
				PM_LinkCorrectedCar( carHitEntities[candidate], otherCar );
			}
		}

		PM_CopyTargetToSource(&car->tBody, &car->sBody, tPoints, sPoints);

		/* Run the remaining substep without the coarse boxes. Each collected
		 * OBB candidate is checked afterward, including later contacts that were
		 * hidden by the first engine trace hit. */
		pml.physicsSplit++;
		pm->tracemask &= ~CONTENTS_BODY;
		PM_DriveMove(car, time * (1.0f - minTrace), qfalse);

		for ( candidate = 0; candidate < numCarHits; candidate++ ) {
			if ( carHitEntities[candidate] < 0 ||
				carHitEntities[candidate] >= MAX_CLIENTS )
				continue;
			otherCar = pm->cars[carHitEntities[candidate]];
			if ( !otherCar || otherCar == car ||
				!PM_GetCarBoxContact( &car->tBody, &otherCar->sBody,
					contactNormal, contactPoint, &penetration ) )
				continue;

			pm->collisionDetected = qtrue;
			if ( !impactApplied[candidate] ) {
				carCarElasticity = pm->car_impact_elasticity;
				if ( carCarElasticity < 0.0f || carCarElasticity > 1.0f )
					carCarElasticity = 0.25f;
				selfWasRamming = qfalse;
				otherWasRamming = qfalse;
				PM_ApplyBodyBodyCollision( &car->tBody, car->tPoints,
					&otherCar->sBody, otherCar->sPoints, contactPoint,
					contactNormal, carCarElasticity, &impactStrength,
					&selfWasRamming, &otherWasRamming );
				if ( impactStrength > 0.0f ) {
					impactApplied[candidate] = qtrue;
					PM_RecordVehicleCollision( carHitEntities[candidate],
						impactStrength, contactPoint, contactNormal,
						selfWasRamming, otherWasRamming,
						&car->tBody, &otherCar->sBody );
					PM_LinkCorrectedCar( carHitEntities[candidate], otherCar );
				}
			}
		}

		/* Resolve a small contact manifold in stable order. Repeating the sweep
		 * lets separating one pair settle a third car without restoring overlap
		 * with the pair handled immediately before it. */
		for ( resolvePass = 0; resolvePass < PM_CAR_CONTACT_RESOLVE_PASSES;
			resolvePass++ ) {
			qboolean correctedAny;

			correctedAny = qfalse;
			for ( candidate = 0; candidate < numCarHits; candidate++ ) {
				if ( carHitEntities[candidate] < 0 ||
					carHitEntities[candidate] >= MAX_CLIENTS )
					continue;
				otherCar = pm->cars[carHitEntities[candidate]];
				if ( !otherCar || otherCar == car ||
					!PM_GetCarBoxContact( &car->tBody, &otherCar->sBody,
						contactNormal, contactPoint, &penetration ) ||
					penetration <= PM_CAR_CONTACT_SLOP )
					continue;

				PM_ResolveCarBoxPenetration( car, otherCar,
					pm->ps->clientNum, carHitEntities[candidate] );
				correctedAny = qtrue;
			}
			if ( !correctedAny )
				break;
		}
	}

	// Restore tracemask so we never silently disable car-vs-car collision
	// for subsequent pmove operations after this function returns.
	pm->tracemask = savedTracemask;
#endif

	// break the frame up into parts
	// fix this so it doesnt cause infinite loops
/*
	if (minTrace < 1.0f){
		// Check for touching multiple surfaces with different normals
		// (wheel on ground and against wall)

		VectorCopy( sPoints[hitFirst].r, start );
		VectorCopy( tPoints[hitFirst].r, dest );
		VectorSubtract(dest, start, dir);
		length = VectorNormalize(dir);
		VectorMA(start, (length * minTrace) - 0.05f, dir, start);

		VectorClear(normal);

		for (i = 0; i < 3; i++){
			VectorCopy(start, dest);
			dest[i] += dir[i] > 0.0f ? 0.10f : -0.10f;

			pm->trace( &trace, start, mins, maxs, dest, pm->ps->clientNum, pm->tracemask );
			if (trace.fraction < 1.0F){
				uniqueNormal = qtrue;

				for(j = 0; j < 3; j++){
					if (i == j) continue;
					if(VectorCompare(trace.plane.normal, tPoints[hitFirst].normals[j])){
						uniqueNormal = qfalse;
						break;
					}
				}
				if (uniqueNormal && VectorLength(trace.plane.normal)){
					VectorCopy(trace.plane.normal, tPoints[hitFirst].normals[i]);
				}
			}
		}

		if (pml.physicsSplit > 5){
//			Com_Printf("Breaking out of physics loop\n");
		}
		else {
			pml.physicsSplit++;

			PM_CalculateTargetBody(car, &car->sBody, &car->tBody, car->sPoints, car->tPoints, time * minTrace);
			PM_CopyTargetToSource(&car->tBody, &car->sBody, car->tPoints, car->sPoints);
			PM_DriveMove(car, time * (1.0f - minTrace));
		}
//		}
	}
*/
}


//int trap_Milliseconds( void );

/*
================================================================================
PM_DriveMove

  The mother functioner of Q3Rally car movement.  Calculates the forces and torques
  on the car, integrates to get the next state and traces to handle collisions with
  the world and other objects.

================================================================================
*/
void PM_DriveMove( car_t *car, float time, qboolean includeBodies )
{
	int		i;
	//int		t, t1, t2, t3, t4, t5;

	if( car->initializeOnNextMove )
	{
		PM_InitializeVehicle( car, pm->ps->origin, pm->ps->viewangles, pm->ps->velocity );
		car->initializeOnNextMove = qfalse;
	}

#ifdef QAGAME
	PM_ApplyModelCollisionBounds( car, pm->ps->clientNum );
#endif

	//t = trap_Milliseconds();

	numTraces = 0;

	if (pml.physicsSplit > 2){
		Com_Printf("forcing end of frame\n");
		return;
	}

	if (time == 0)
		return;

//	if ( VectorNAN(car->sBody.r) || VectorNAN(car->sBody.v) || VectorNAN(car->sBody.L) )
	if ( VectorNAN(car->sBody.r) || VectorNAN(car->sBody.v) ||
		car->sBody.L[0] > 1<<25 ||
		car->sBody.L[1] > 1<<25 ||
		car->sBody.L[2] > 1<<25 )
	{
//		Com_Printf( "Blowing up car because of car body\n" );
		pm->damage.damage = 32000;
		pm->damage.dflags = DAMAGE_NO_PROTECTION;
		pm->damage.otherEnt = -1;
		pm->damage.mod = MOD_HIGH_FORCES;
		return;
	}

	CP_CURRENT_GRAVITY = (pm->ps->gravity / 800.0f) * CP_GRAVITY;

	// set spring strengths for "jump" and "crouch"
// FIXME: change this so it works in cgame and game
#if GAME

        car->springStrength = pm->car_spring * (CP_FRAME_MASS / 350.0f) * CP_GRAVITY;
#else
        car->springStrength = CP_SPRING_STRENGTH;

#endif
//	car->shockStrength = CP_SHOCK_STRENGTH;

	if (pm->cmd.upmove > 0 && pm->transmissionMode != TR_MANUAL_CLUTCH){
		car->springStrength *= 5.0f;
	}
	else if (pm->cmd.upmove < 0 && pm->transmissionMode != TR_MANUAL_CLUTCH){
		car->springStrength /= 5.0f;
	}

	pm->damage.damage = 0;
	pm->damage.otherEnt = -1;

	//t1 = trap_Milliseconds();

	// calculate target positions etc
	// -------------------------------------------------------------------------

	// calculate forces
	PM_CalculateForces(car, &car->sBody, car->sPoints, time);
    
        if ( pm->useFuel && car->fuel > 0.0f ) {
                float fuelUse;
                fuelUse = fabs(car->throttle) * (fabs(car->rpm) / CP_RPM_MAX) * CP_FUEL_CONSUMPTION * time;
                car->fuel -= fuelUse;
                if ( car->fuelLeak ) {
                        car->fuel -= CP_FUEL_LEAK_RATE * time;
		}
		if (car->fuel < 0.0f) {
			car->fuel = 0.0f;
		}
	}
	pm->ps->stats[STAT_FUEL] = (int)car->fuel;

	//t2 = trap_Milliseconds();

	// apply frame forces to the body
//	for (i = FIRST_FRAME_POINT; i < LAST_FRAME_POINT; i++){
	for (i = FIRST_FRAME_POINT; i < NUM_CAR_POINTS; i++){
		PM_ApplyForce(&car->sBody, car->sPoints[i].netForce, car->sPoints[i].r);
//	}

//	for (i = FIRST_FRAME_POINT; i < NUM_CAR_POINTS; i++){
		if (!car->sPoints[i].onGround) continue;

		PM_CarBodyFrictionForces( car, &car->sBody, car->sPoints, i );

		if (VectorNAN(car->sPoints[i].netForce))
			Com_Printf("Blowing up car because of car point force on frame\n");
	}

	//t3 = trap_Milliseconds();

	// print out the forces
	/*
	if (pm->pDebug > 0 && pm->pDebug <= 8){
		if (pm->client)
			Com_Printf("client sBody -----------------------------------------\n");
		else 
			Com_Printf("server sBody -----------------------------------------\n");
		PM_DebugForces(&car->sBody, car->sPoints);
		PM_DebugDynamics(&car->sBody, car->sPoints);
	}
	*/

	PM_CalculateTargetBody(car, &car->sBody, &car->tBody, car->sPoints, car->tPoints, time);
	PM_ConstrainCarBodyToWorld( car );

	//t4 = trap_Milliseconds();

	PM_Trace_Points(car, car->sPoints, car->tPoints, time);
	PM_ConstrainCarBodyToWorld( car );
	PM_ConstrainSuspensionToRoad( car );

	//t5 = trap_Milliseconds();

	// print out the forces
/*
	if (pm->pDebug > 0 && pm->pDebug <= 8){
		if (pm->client)
			Com_Printf("client tBody -----------------------------------------\n");
		else 
			Com_Printf("server tBody -----------------------------------------\n");
//		PM_DebugForces(&car->tBody, car->tPoints);
		PM_DebugDynamics(&car->tBody, car->tPoints);
	}
*/

	PM_CopyTargetToSource(&car->tBody, &car->sBody, car->tPoints, car->sPoints);

	// clear forces at the end of the frame instead of at the beginning so we
	// can apply forces from nearby explosions between frames
 	PM_ClearCarForces(&car->sBody, car->sPoints);

// #ifdef CGAME
// 	Com_Printf( "numTraces %i\n", numTraces );
// #endif
//	Com_Printf( "t1 %d, t2 %d, t3 %d, t4 %d, t5 %d\n", t1 - t, t2 - t, t3 - t, t4 - t, t5 - t );
}
