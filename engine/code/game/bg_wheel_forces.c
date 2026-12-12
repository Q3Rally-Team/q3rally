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
//#include "../cgame/cg_local.h"
#endif
#include "bg_public.h"
#include "bg_local.h"

static float CP_TORQUE_SLOPE = (float)(CP_RPM_HP_PEAK * M_PI * CP_TORQUE_PEAK - 16500 * CP_HP_PEAK) / (float)(CP_RPM_HP_PEAK * M_PI * (CP_RPM_HP_PEAK*CP_RPM_HP_PEAK - 2 * CP_RPM_HP_PEAK * CP_RPM_TORQUE_PEAK + CP_RPM_TORQUE_PEAK*CP_RPM_TORQUE_PEAK));
static float CP_GEAR_RATIOS[] = {CP_GEAR1, CP_GEAR2, CP_GEAR3, CP_GEAR4, CP_GEAR5, CP_GEAR6};

#define CP_RPM_LIMITER_CUT		CP_RPM_MAX
#define CP_RPM_LIMITER_RESUME	( CP_RPM_MAX - 320.0f )

/* Characteristic slips at peak grip. The reference speeds keep the
 * low-speed force gradients within the limits of the wheel integrator. */
#define TIRE_PEAK_LONG_SLIP     0.22f
#define TIRE_PEAK_SIDE_ANGLE    DEG2RAD( 14.0f )
#define TIRE_MIN_LONG_SPEED     24.0f  /* m/s */
#define TIRE_MIN_SIDE_SPEED     24.0f  /* m/s */
#define TIRE_SLIDING_FALLOFF    0.25f
#define TIRE_RALLY_GRIP_SCALE   0.95f
#define TIRE_SKID_START_SLIP    2.0f
#define TIRE_SKID_STOP_SLIP     1.5f
#define TIRE_SKID_START_MSEC    60

/* Drag Race launch. The launch RPM decides how cleanly the car gets away:
 * too low and the loaded engine bogs and climbs out of the cellar slowly; too
 * high and the clutch dump spins the rear tyres past their grip. Calibrated
 * with tools/drag/launch_sweep.py; only active with pm->dragRace. */
#ifndef DRAG_BOG_RPM
#define DRAG_BOG_RPM			3600.0f	/* below this the loaded engine bogs */
#endif
#ifndef DRAG_BOG_MIN_TORQUE
#define DRAG_BOG_MIN_TORQUE		0.30f	/* share of torque left at idle */
#endif
#ifndef DRAG_FLYWHEEL_INERTIA
#define DRAG_FLYWHEEL_INERTIA	0.80f	/* kg m^2, engine/flywheel assembly */
#endif
#ifndef DRAG_SPIN_GRIP_START
#define DRAG_SPIN_GRIP_START	245.0f	/* rear slip speed (qu/s) where drive starts to go up in smoke */
#endif
#ifndef DRAG_SPIN_GRIP_FULL
#define DRAG_SPIN_GRIP_FULL		380.0f	/* slip speed with the full grip loss */
#endif
#ifndef DRAG_SPIN_GRIP_LOSS
#define DRAG_SPIN_GRIP_LOSS		1.00f	/* share of the drive lost at full burnout */
#endif


#if 0
/*
===================
PM_RPMtoWheelSpeed
===================
*/
static float PM_RPMtoWheelSpeed( car_t *car ){
	float	ratio;

	if (car->gear < 0)
		ratio = CP_GEARR;
	else if (car->gear == 0)
		ratio = CP_GEARN;
	else
		ratio = CP_GEAR_RATIOS[car->gear-1];

//	return (-(car->rpm-CP_RPM_MIN) * M_PI / 30) / (ratio * CP_AXLEGEAR);
	return (-(car->rpm) * M_PI / 30) / (ratio * CP_AXLEGEAR);
}
#endif


/*
===================
PM_WheelSpeedtoRPM
===================
*/
static float PM_WheelSpeedtoRPM( car_t *car, carPoint_t *points ){
	float	ratio, w;
	int		i;

	if (car->gear < 0)
		ratio = CP_GEARR;
	else if (car->gear == 0)
		ratio = CP_GEARN;
	else
		ratio = CP_GEAR_RATIOS[car->gear-1];

	w = 0;
	if (car->gear >= 0){
		for (i = 0; i < FIRST_FRAME_POINT; i++){
			w = min(w, points[i].w);
		}
	}
	else {
		for (i = 0; i < FIRST_FRAME_POINT; i++){
			w = max(w, points[i].w);
		}
	}

//	return (-w / M_PI * 30) * (ratio * CP_AXLEGEAR) + CP_RPM_MIN;
	return (-w / M_PI * 30) * (ratio * CP_AXLEGEAR);
}


/*
================================================================================
PM_UpdateRPM
================================================================================
*/
static float PM_ClampRPM( float rpm )
{
	if ( rpm < CP_RPM_MIN ) {
		return CP_RPM_MIN;
	}
	if ( rpm > CP_RPM_MAX ) {
		return CP_RPM_MAX;
	}
	return rpm;
}

static float PM_ApplyRevLimiter( car_t *car, float requestedRpm, float sec )
{
	float rpm;

	if ( car->throttle <= 0.01f || car->fuel <= 0.0f || requestedRpm < CP_RPM_LIMITER_CUT ) {
		return PM_ClampRPM( requestedRpm );
	}

	rpm = car->rpm;
	if ( rpm >= CP_RPM_LIMITER_CUT ) {
		rpm -= 6200.0f * sec;
		if ( rpm < CP_RPM_LIMITER_RESUME ) {
			rpm = CP_RPM_LIMITER_RESUME;
		}
	}
	else {
		rpm += 4300.0f * sec;
		if ( rpm > CP_RPM_LIMITER_CUT ) {
			rpm = CP_RPM_LIMITER_CUT;
		}
	}

	return PM_ClampRPM( rpm );
}

static qboolean PM_ClutchOpen( car_t *car )
{
	if ( car->gear == 0 ) {
		return qtrue;
	}

	if ( pm->transmissionMode == TR_MANUAL_CLUTCH && pm->cmd.upmove > 0 ) {
		return qtrue;
	}

	return qfalse;
}

static void PM_UpdateFreeEngineRPM( car_t *car, float sec )
{
	float throttle;
	float targetRpm;
	float rpmRate;

	throttle = car->throttle;
	if ( throttle < 0.0f || car->fuel <= 0.0f ) {
		throttle = 0.0f;
	}

	targetRpm = CP_RPM_MIN + throttle * ( CP_RPM_MAX - CP_RPM_MIN );
	rpmRate = throttle > 0.01f ? 5200.0f + 2200.0f * throttle : 2600.0f;

	if ( car->rpm < targetRpm ) {
		car->rpm += rpmRate * sec;
		if ( car->rpm > targetRpm ) {
			car->rpm = targetRpm;
		}
	}
	else if ( car->rpm > targetRpm ) {
		car->rpm -= rpmRate * sec;
		if ( car->rpm < targetRpm ) {
			car->rpm = targetRpm;
		}
	}

	car->rpm = PM_ApplyRevLimiter( car, car->rpm, sec );
}

/* A small automatic clutch engagement for Drag's neutral-to-first launch.
 * RPM is already replicated/predicted: no unsynchronised launch timer is
 * needed. Approximate exponential matching keeps RPM decay consistent across
 * physics steps. The extra shaft torque comes from the
 * flywheel's lost angular momentum, rather than a launch-window bonus.
 * Excess wheel RPM still drives the normal limiter and tyre-slip model. */
static float PM_DragCoupleLaunchRPM( car_t *car, float wheelRpm, float sec ) {
	const float flywheelInertia = DRAG_FLYWHEEL_INERTIA;
	const float couplingSeconds = 0.22f;
	float previousRpm, targetRpm, torqueNm, x, decay;

	previousRpm = PM_ClampRPM( car->rpm );
	targetRpm = PM_ClampRPM( wheelRpm );
	if ( sec <= 0.0f ) {
		return 0.0f;
	}
	if ( previousRpm <= targetRpm ) {
		car->rpm = targetRpm;
		return 0.0f;
	}
	/* bg_lib's QVM exp() clamps negative inputs to zero. Use the same bounded
	 * fourth-order reciprocal polynomial in both native and QVM physics. */
	x = sec / couplingSeconds;
	decay = 1.0f / ( 1.0f + x * ( 1.0f + x * ( 0.5f + x * ( 1.0f / 6.0f + x / 24.0f ) ) ) );
	car->rpm = targetRpm + ( previousRpm - targetRpm ) * decay;
	torqueNm = flywheelInertia * ( previousRpm - car->rpm ) * ( M_PI / 30.0f ) / sec;
	return torqueNm / 1.355818f; /* existing engine curve uses ft.lb */
}

static float PM_UpdateRPM(car_t *car, carPoint_t *points, float sec){
	float	rpmTemp;
	float	shiftDownRPM, shiftUpRPM;

	if ( PM_ClutchOpen( car ) ) {
		PM_UpdateFreeEngineRPM( car, sec );
		return 0.0f;
	}

	shiftDownRPM = CP_RPM_MIN + (CP_RPM_MAX - CP_RPM_MIN) * (0.4f + 0.2f * car->throttle);
	shiftUpRPM = CP_RPM_MIN + (CP_RPM_MAX - CP_RPM_MIN) * (0.8f + 0.2f * car->throttle);

//  Com_Printf("shiftDownRPM: %f shiftUpRPM: %f\n", shiftDownRPM, shiftUpRPM);

	if ( shiftUpRPM > CP_RPM_MAX )
		shiftUpRPM = CP_RPM_MAX;

	if (car->gear > 0){
		rpmTemp = PM_WheelSpeedtoRPM(car, points);

//	Com_Printf("1 Gear: %i RPM temp: %f\n", car->gear, rpmTemp);

		if (pm->transmissionMode == TR_AUTO) {
			while ( rpmTemp < shiftDownRPM ){
				if (car->gear > 1)
					car->gear--;
				else if ( rpmTemp < CP_RPM_MIN ){
					rpmTemp = CP_RPM_MIN;
					break;
				}
				else
					break;

				rpmTemp = PM_WheelSpeedtoRPM(car, points);
				if (rpmTemp > CP_RPM_MAX)
					rpmTemp = CP_RPM_MAX;
			}
		}

//		Com_Printf("2 Gear: %i RPM temp: %f\n", car->gear, rpmTemp);

		if (pm->transmissionMode == TR_AUTO) {
			while ( rpmTemp > shiftUpRPM ){
				if ( !points[2].onGround || !points[3].onGround || points[2].slipping || points[3].slipping ){
					if ( rpmTemp > CP_RPM_MAX ){
						rpmTemp = CP_RPM_MAX;
						break;
					}
					else if ( rpmTemp > shiftUpRPM )
						break;
				}

				if (car->gear < 6){
					if ( points[2].onGround && points[3].onGround && !points[2].slipping && !points[3].slipping )
						car->gear++;
				}
				else if ( rpmTemp > CP_RPM_MAX ){
					rpmTemp = CP_RPM_MAX;
					break;
				}
				else {
					// No higher gear is available; keep the current RPM for the limiter.
					break;
				}

				rpmTemp = PM_WheelSpeedtoRPM(car, points);
				if (rpmTemp < CP_RPM_MIN)
					rpmTemp = CP_RPM_MIN;
			}
		}

		if ( pm->dragRace && car->gear == 1 && car->rpm > PM_ClampRPM( rpmTemp ) ) {
			return PM_DragCoupleLaunchRPM( car, rpmTemp, sec );
		}
		car->rpm = PM_ApplyRevLimiter( car, rpmTemp, sec );
	}
	else {
		rpmTemp = PM_WheelSpeedtoRPM(car, points);
		car->rpm = PM_ApplyRevLimiter( car, rpmTemp, sec );
	}
	return 0.0f;
}

/*
================================================================================
PM_DragEngineUpdate

Drag only, once per move with its whole msec so that prediction and server
step through the same integers. Time in the red zone builds stress and time
below it removes half as much; the engine blows at the limit. A gear in which
the road speed would spin the engine past DRAG_ENGINE_OVERREV_RPM blows it at
once: the rev limiter cannot protect an engine driven by the wheels.
================================================================================
*/
void PM_DragEngineUpdate( car_t *car, int msec ) {
	int state, stress;
	float wheelRpm;

	if ( !pm->dragRace || msec <= 0 ) {
		return;
	}
	state = pm->ps->stats[STAT_DRAG_ENGINE];
	if ( !( state & DRAG_ENGINE_ARMED ) || ( state & DRAG_ENGINE_BLOWN ) ) {
		return;
	}
	stress = state & DRAG_ENGINE_STRESS_MASK;
	if ( car->gear > 0 ) {
		/* Road speed, not the fastest wheel: spinning tyres on the limiter
		 * are not a wrong gear. */
		wheelRpm = DotProduct( car->sBody.v, car->sBody.forward ) / WHEEL_RADIUS
			* ( 30.0f / M_PI ) * CP_GEAR_RATIOS[car->gear - 1] * CP_AXLEGEAR;
		if ( wheelRpm > DRAG_ENGINE_OVERREV_RPM ) {
			pm->ps->stats[STAT_DRAG_ENGINE] = state | DRAG_ENGINE_BLOWN | DRAG_ENGINE_OVERREV;
			return;
		}
	}
	if ( car->rpm >= DRAG_ENGINE_REDLINE_RPM ) {
		stress += msec;
	} else {
		stress -= msec / 2;
	}
	if ( stress < 0 ) {
		stress = 0;
	}
	if ( stress >= DRAG_ENGINE_STRESS_LIMIT_MS ) {
		stress = DRAG_ENGINE_STRESS_LIMIT_MS;
		state |= DRAG_ENGINE_BLOWN;
	}
	pm->ps->stats[STAT_DRAG_ENGINE] = ( state & ~DRAG_ENGINE_STRESS_MASK ) | stress;
}

/*
================================================================================
PM_AirFrictionForces
================================================================================
*/
static void PM_AirFrictionForces( car_t *car, carBody_t *body, carPoint_t *points, float sec ){
	vec3_t		dir, force;
	float		v, friction, area, drag;
	int			i;

	area = fabs((float)(CAR_HEIGHT * CAR_WIDTH) / (float)(CP_M_2_QU*CP_M_2_QU));

	// slipstream: a car in another car's wake meets less air. Down force is
	// derived from the drag below, so drafting also costs grip ("dirty air").
	drag = pm->car_air_cof * ( 1.0f - BG_SlipstreamFactor( pm->ps ) );

	// dont do air friction on tires
	for (i = FIRST_FRAME_POINT; i < NUM_CAR_POINTS; i++){
		v = VectorNormalize2(points[i].v, dir);

		if (fabs(v) < 0.01f) continue;

		v /= CP_M_2_QU; // m / s

		friction = -0.5 * drag * area * points[i].fluidDensity * v * v / (float)(NUM_CAR_POINTS);

		friction *= CP_M_2_QU; // to qforce
//		friction = 0;

//		Com_Printf("air friction: %0.3f\n", friction);

		// FIXME: fix it so that it doesnt apply too much force and send the car into space
		// try this
		/*
		if (fabs(friction * NUM_CAR_POINTS / body->mass * sec) > VectorLength(points[i].v)){
			Com_Printf("PM_AirFrictionForces: too much force\n");
			friction = -VectorLength(points[i].v) / sec * body->mass / (float)NUM_CAR_POINTS;
		}
		*/

		VectorScale(dir, friction, force);

		// add down force
		VectorMA(force, -fabs(pm->car_air_frac_to_df * DotProduct(force, body->forward)), body->up, force);
//		Com_Printf("down force: %0.3f\n", -fabs(CP_FRAC_TO_DF * DotProduct(force, body->forward)) / 4.0f);

		VectorAdd(points[i].forces[AIR_FRICTION], force, points[i].forces[AIR_FRICTION]);
	}
}


/*
================================================================================
Ground contact forces and effects
================================================================================
*/
static void PM_UpdateTireSkid( carPoint_t *wheel, float load, float demandSquared ) {
	float threshold = wheel->skidding ? TIRE_SKID_STOP_SLIP : TIRE_SKID_START_SLIP;

	/* Skid effects need sustained sliding on a loaded tyre. The clock
	 * counts distinct movement times even when a collision splits a step. */
	if ( load < wheel->mass * CP_CURRENT_GRAVITY ||
		demandSquared < threshold * threshold ) {
		wheel->skidStartTime = 0;
		wheel->skidding = qfalse;
	} else if ( !wheel->skidStartTime ) {
		wheel->skidStartTime = pm->cmd.serverTime;
	} else if ( pm->cmd.serverTime - wheel->skidStartTime >= TIRE_SKID_START_MSEC ) {
		wheel->skidding = qtrue;
	}
}

static void PM_GroundFrictionForces( const car_t *car, carPoint_t *points, int i, vec3_t forward,
		vec3_t right, vec3_t up ) {
	carPoint_t *wheel = &points[i];
	const vec_t *velocity = points[i + FIRST_FRAME_POINT].v;
	vec3_t force;
	float load, forwardSpeed, rollingSpeed, speedRef, slipSpeed;
	float longitudinal, lateral, demandSquared, demand, gain, excess, forwardForce;

	wheel->slipping = qfalse;
	load = DotProduct( wheel->forces[NORMAL], up );
	if ( load < 0.01f || wheel->scof <= 0.0f ) {
		PM_UpdateTireSkid( wheel, 0.0f, 0.0f );
		return;
	}

	forwardSpeed = DotProduct( velocity, forward );
	rollingSpeed = -wheel->w * WHEEL_RADIUS;
	slipSpeed = rollingSpeed - forwardSpeed;
	speedRef = MAX( fabs( rollingSpeed ), fabs( forwardSpeed ) );
	speedRef = MAX( speedRef, TIRE_MIN_LONG_SPEED * CP_M_2_QU );
	longitudinal = slipSpeed / ( speedRef * TIRE_PEAK_LONG_SLIP );
	lateral = -atan2( DotProduct( velocity, right ),
		MAX( fabs( forwardSpeed ), TIRE_MIN_SIDE_SPEED * CP_M_2_QU ) ) /
		TIRE_PEAK_SIDE_ANGLE;

	/* Combined demand uses one grip budget. The force peaks with zero
	 * slope, then eases down to sliding friction. The gain decreases as
	 * either slip increases, so braking always consumes side grip. */
	demandSquared = longitudinal * longitudinal + lateral * lateral;
	if ( demandSquared <= 1.0f ) {
		gain = wheel->scof * ( 1.0f + 0.25f * ( 1.0f - demandSquared * demandSquared ) );
	} else {
		demand = sqrt( demandSquared );
		excess = demand - 1.0f;
		gain = ( wheel->kcof + ( wheel->scof - wheel->kcof ) /
			( 1.0f + TIRE_SLIDING_FALLOFF * excess * excess ) ) / demand;
		wheel->slipping = qtrue;
	}
	PM_UpdateTireSkid( wheel, load, demandSquared );

	if ( !pm->dragRace )
		gain *= TIRE_RALLY_GRIP_SCALE;

	forwardForce = load * gain * longitudinal;
	wheel->netMoment += forwardForce * WHEEL_RADIUS;

	/* In Drag, rear wheelspin beyond the launch window reduces useful
	 * drive. Keep the road reaction on the wheel through the burnout. */
	if ( pm->dragRace && i >= FIRST_RW_POINT && car->throttle > 0.0f &&
		slipSpeed > DRAG_SPIN_GRIP_START ) {
		excess = ( slipSpeed - DRAG_SPIN_GRIP_START ) /
			( DRAG_SPIN_GRIP_FULL - DRAG_SPIN_GRIP_START );
		forwardForce *= 1.0f - DRAG_SPIN_GRIP_LOSS * MIN( excess, 1.0f );
	}

	VectorScale( forward, forwardForce, force );
	VectorMA( force, load * gain * lateral, right, force );
	VectorAdd( wheel->forces[ROAD], force, wheel->forces[ROAD] );
}


/*
================================================================================
PM_TireFrictionForces
================================================================================
*/
static void PM_TireFrictionForces( car_t *car, carPoint_t *points, int i, vec3_t forward, float sec ){
	float	torque;

	if (fabs(points[i].w) <= 0.001f)
		return;

	torque = -points[i].w * CP_ENGINE_TIRE_COF;
	points[i].netMoment += torque;
/*
	Com_Printf("PM_TireFrictionForces: torque1 %.3f\n", torque);

	torque = 0;
	if (car->throttle < 0.01f)
		torque = (car->rpm - 1000) * 5;
	if (points[i].w > 0.0f)
		torque *= -1.0f;

	Com_Printf("PM_TireFrictionForces: torque2 %.3f\n", torque);

	points[i].netMoment += torque;
*/
}


/*
	FPtoT = 1.355; // Foot-Pounds to Newton*Meter
	// 1 Hp = 0.74667 kW
	// Horsepower = torque * revs/minute * minute/60 s * 2*pi * 1/550
	// Horsepower = torque * revs/minute * 1/5252

	// Tout = Tin * Rout / Rin
	// RPMout = RPMin * Cin / Cout = RPMin * Rin / Rout
	// Rout/Rin = gear ratio

	// MPH = Engine RPM / Ratio * Diameter * pi * 5 / 5280
	// Engine RPM = MPH * Ratio / Diameter / pi / 5 * 5280
	// where Ratio is the gear reduction, Diameter is the tire diameter in inches. 

	// power needed to overcome resistances in (kW)
	// pN = v^3 * Cd * A / 76716 + roll resistance
*/

/*
================================================================================
PM_TireEngineForces
================================================================================
*/
/* Drag only: a loaded engine below DRAG_BOG_RPM bogs. Its torque falls off
 * towards idle, so a launch from too low revs climbs out slowly. */
static float PM_DragBogFactor( const car_t *car ) {
	float x;
	if ( !pm->dragRace || car->gear <= 0 || car->rpm >= DRAG_BOG_RPM ) {
		return 1.0f;
	}
	x = ( car->rpm - CP_RPM_MIN ) / ( DRAG_BOG_RPM - CP_RPM_MIN );
	if ( x < 0.0f ) x = 0.0f;
	return DRAG_BOG_MIN_TORQUE + ( 1.0f - DRAG_BOG_MIN_TORQUE ) * x * x;
}

static void PM_TireEngineForces( car_t *car, carPoint_t *points, int i, vec3_t forward, float couplingTorque ){
	float	torque, ratio, relrpm, friction;
//	float	power;
//	float	normalForce;

	if (car->throttle < 0.00f)
                return;
	if (car->fuel <= 0.0f)
	return;
	if (pm->transmissionMode == TR_MANUAL_CLUTCH && pm->cmd.upmove > 0)
		return;

	if (VectorLength(forward) == 0.0f){
		if (pm->pDebug)
			Com_Printf("PM_TireEngineForces: invalid forward vector\n");
		return;
	}

	if (car->rpm >= CP_RPM_MAX){
		// just add enough torque to stay at constant speed
		return;
//		points[i].w = PM_RPMtoWheelSpeed(car);
//		points[i].netMoment += torque;
	}


	relrpm = (car->rpm - CP_RPM_TORQUE_PEAK);
	torque = car->throttle * ((-1.0f * CP_TORQUE_SLOPE * relrpm * relrpm) + CP_TORQUE_PEAK); // ft.lb
	torque *= PM_DragBogFactor( car );
	torque += couplingTorque;
//	power = torque * car->rpm / (30 * 550 / M_PI); // hp

	if (car->gear < 0)
		ratio = CP_GEARR;
	else if (car->gear == 0)
		ratio = CP_GEARN;
	else
		ratio = CP_GEAR_RATIOS[car->gear-1];

	friction = 0;
	/* Engine braking whenever the throttle is (nearly) released, including
	 * while braking (negative throttle). This is the long-standing behaviour
	 * of the former "fabs(car->throttle < 0.01f)" expression; kept on purpose
	 * because changing it alters the driving physics (and ghost buckets). */
	if (car->throttle < 0.01f && car->gear)
		friction = (CP_M_2_QU * CP_M_2_QU * (car->rpm - CP_RPM_MIN) / 10.0f / ratio);// frictional torque

	ratio *= CP_AXLEGEAR;

	torque *= 1.355818f; // Nm = kg*m^2/s^2
	torque *= -ratio;
	if (i < 2)
		torque *= CP_M_2_QU * CP_M_2_QU / 6.0f; // qu
	else
		torque *= CP_M_2_QU * CP_M_2_QU / 3.0f; // qu

	torque += friction;

	if (pm->ps->powerups[PW_TURBO] > 0){
		torque *= 4.5f;
//		car->sPoints[0].scof *= 2.0f; // need to be able to set this back to normal
//		car->sPoints[0].kcof *= 2.0f;
	}

	points[i].netMoment += torque;
}


/*
================================================================================
PM_TireBrakingForces
================================================================================
*/
static void PM_TireBrakingForces( car_t *car, carPoint_t *points, int i, vec3_t forward, float throttle ){
	float	torque;
	float	normalForce;

	if (throttle >= -0.01f)
		return;

	if (VectorLength(forward) == 0.0f){
		if (pm->pDebug)
			Com_Printf("PM_TireBrakingForces: invalid forward vector\n");
		return;
	}

	normalForce = points[i].onGround ?
		DotProduct( points[i].forces[NORMAL], points[i].normals[0] ) : 0.0f;

	if (normalForce < 0.01f) {
		normalForce = CP_CURRENT_GRAVITY * CP_WHEEL_MASS * 0.1f;
	}
	torque = throttle * normalForce * CP_SCOF * 0.6f * WHEEL_RADIUS;

	if (points[i].w < 0.0f)
		torque *= -1;

	if (fabs(points[i].w) < 6.0f)
		torque *= fabs(points[i].w) / 6.0f;

	points[i].netMoment += torque;
}


/*
================================================================================
PM_AddRoadForces
================================================================================
*/
void PM_AddRoadForces(car_t *car, carBody_t *body, carPoint_t *points, float sec){
	vec3_t		temp;
	vec3_t		forward, right, up;
	float		v, targetAngle, couplingTorque;
	int			i;

	v = DotProduct(body->v, body->forward);

	if (pm->ps->stats[STAT_HEALTH] > 0){
		car->throttle = pm->cmd.forwardmove / 127.0F;

		if (pm->transmissionMode == TR_AUTO && !pm->manualShift){
			if (car->gear < 0)
				car->throttle *= -1.0f;

			if (car->throttle < 0){
				if (car->gear > 0 && v < 40.0f){
					car->gear = -1;
					car->throttle *= -1.0f;
				}
				else if (car->gear < 0 && v > -40.0f){
					car->gear = 1;
					car->throttle *= -1.0f;
				}
			}
		}

		if (pm->controlMode == CT_MOUSE){
			car->wheelAngle = WheelAngle(pm->ps->viewangles[YAW], pm->ps->damageAngles[YAW]);

			if (v < 0.5f && v > -0.5f)
				car->wheelAngle = 0.0;
			else if ( car->gear < 0 )
				car->wheelAngle *= -1.0;
/*
			if (v < 0.5f && v > -0.5f)
				car->wheelAngle = 0.0;
			else if (v < -0.5f)
				car->wheelAngle *= -1.0;
*/
		}
		else {
			targetAngle = pm->cmd.rightmove / 127.0F * 30.0f;

			if( car->wheelAngle > 0 && targetAngle < car->wheelAngle )
			{
				if ( fabs(car->wheelAngle - targetAngle) < fabs(90.0f * sec) )
					car->wheelAngle = targetAngle;
				else
					car->wheelAngle -= 90.0f * sec;
			}
			else if ( car->wheelAngle < 0 && targetAngle > car->wheelAngle )
			{
				if ( fabs(car->wheelAngle - targetAngle) < fabs(90.0f * sec) )
					car->wheelAngle = targetAngle;
				else
					car->wheelAngle += 90.0f * sec;
			}
			else if (car->wheelAngle != targetAngle){
				if (fabs(car->wheelAngle - targetAngle) < fabs(75.0f * sec / (1 + fabs(v) / 800.0f)))
					car->wheelAngle = targetAngle;
				else if (car->wheelAngle > targetAngle)
					car->wheelAngle -= 75.0f * sec / (1 + fabs(v) / 800.0f);
				else if (car->wheelAngle < targetAngle)
					car->wheelAngle += 75.0f * sec / (1 + fabs(v) / 800.0f);
			}

			if (car->wheelAngle > 20.0f)
				car->wheelAngle = 20.0f;
			if (car->wheelAngle < -20.0f)
				car->wheelAngle = -20.0f;

			pm->ps->damageAngles[PITCH] = 0.0f;
			pm->ps->damageAngles[YAW] = car->wheelAngle;

			pm->ps->damagePitch = ANGLE2BYTE(pm->ps->damageAngles[PITCH]);
			pm->ps->damageYaw = ANGLE2BYTE(pm->ps->damageAngles[YAW]);
		}
	}
	else {
		car->throttle = 0.0f;
	}

	// used for drawing car clientside
	if (car->gear < 0)
		pm->ps->extra_eFlags |= CF_REVERSE;
	else
		pm->ps->extra_eFlags &= ~CF_REVERSE;

	if (car->throttle < 0)
		pm->ps->extra_eFlags |= CF_BRAKE;
	else
		pm->ps->extra_eFlags &= ~CF_BRAKE;

	/* A blown Drag engine makes no power; the brakes still work. */
	if ( pm->dragRace && DRAG_EngineBlown( pm->ps ) && car->throttle > 0.0f ) {
		car->throttle = 0.0f;
	}

	couplingTorque = PM_UpdateRPM(car, points, sec);

	PM_AirFrictionForces(car, body, points, sec);

	// front tires
	for (i = FIRST_FW_POINT; i < LAST_FW_POINT; i++)
	{
		// calculate net forces
		PM_CalculateNetForce(&points[i], i);

		if ( points[i].onGround )
		{
			VectorCopy(points[i].normals[0], up);
			// sometimes up is a zero vector when it shouldnt be so just
			// assume its not supposed to be
			if( up[0] == 0.0f && up[1] == 0.0f && up[2] == 0.0f )
				up[2] = 1.0f;
			CrossProduct(body->forward, up, temp);
		}
		else {
			VectorCopy(body->up, up);
			VectorCopy(body->right, temp);
		}

		RotatePointAroundVector(right, up, temp, -car->wheelAngle);
		VectorNormalize(right);
		CrossProduct(up, right, forward);

		PM_TireEngineForces(car, points, i, forward, couplingTorque);

		PM_TireBrakingForces(car, points, i, forward, car->throttle);

		PM_TireFrictionForces(car, points, i, forward, sec);

		if (!points[i].onGround) continue;

		PM_GroundFrictionForces( car, points, i, forward, right, up );
	}

	for (i = FIRST_RW_POINT; i < LAST_RW_POINT; i++)
	{
		// calculate net forces
		PM_CalculateNetForce(&points[i], i);

		if (points[i].onGround){
			VectorCopy(points[i].normals[0], up);
			CrossProduct(body->forward, up, right);
			VectorNormalize(right);
			CrossProduct(up, right, forward);
		}
		else {
			VectorCopy(body->forward, forward);
			VectorCopy(body->right, right);
			VectorCopy(body->up, up);
		}

		PM_TireEngineForces(car, points, i, forward, couplingTorque);

		PM_TireBrakingForces(car, points, i, forward, car->throttle);

		PM_TireFrictionForces(car, points, i, forward, sec);

		if (!points[i].onGround) continue;

		if (pm->cmd.buttons & BUTTON_HANDBRAKE){
			points[i].w = 0;
			points[i].netMoment = 0;
		}

		PM_GroundFrictionForces( car, points, i, forward, right, up );
	}

	/* Keep the rear axle's slip indicator for automatic shifting. The
	 * independently evaluated skid effects stay with the sliding wheel. */
	if (points[RL_WHEEL].slipping || points[RR_WHEEL].slipping) {
		points[RL_WHEEL].slipping = qtrue;
		points[RR_WHEEL].slipping = qtrue;
	}

	// calculate net forces
	for (i = 0; i < FIRST_FRAME_POINT; i++){
		PM_CalculateNetForce(&points[i], i);
	}
}
