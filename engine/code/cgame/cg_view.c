/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2002-2009 Q3Rally Team (Per Thormann - perle@q3rally.com)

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
// cg_view.c -- setup all the parameters (position, angle, etc)
// for a 3D rendering
#include "cg_local.h"
#include "../qcommon/demo_layout.h"


/*
=============================================================================

  MODEL TESTING

The viewthing and gun positioning tools from Q2 have been integrated and
enhanced into a single model testing facility.

Model viewing can begin with either "testmodel <modelname>" or "testgun <modelname>".

The names must be the full pathname after the basedir, like 
"models/weapons/v_launch/tris.md3" or "players/male/tris.md3"

Testmodel will create a fake entity 100 units in front of the current view
position, directly facing the viewer.  It will remain immobile, so you can
move around it to view it from different angles.

Testgun will cause the model to follow the player around and suppress the real
view weapon model.  The default frame 0 of most guns is completely off screen,
so you will probably have to cycle a couple frames to see it.

"nextframe", "prevframe", "nextskin", and "prevskin" commands will change the
frame or skin of the testmodel.  These are bound to F5, F6, F7, and F8 in
q3default.cfg.

If a gun is being tested, the "gun_x", "gun_y", and "gun_z" variables will let
you adjust the positioning.

Note that none of the model testing features update while the game is paused, so
it may be convenient to test with deathmatch set to 1 so that bringing down the
console doesn't pause the game.

=============================================================================
*/

/*
=================
CG_TestModel_f

Creates an entity in front of the current position, which
can then be moved around
=================
*/
void CG_TestModel_f (void) {
	vec3_t		angles;

	cg.testGun = qfalse;
	memset( &cg.testModelEntity, 0, sizeof(cg.testModelEntity) );
	if ( trap_Argc() < 2 ) {
		return;
	}

	Q_strncpyz (cg.testModelName, CG_Argv( 1 ), MAX_QPATH );
	cg.testModelEntity.hModel = trap_R_RegisterModel( cg.testModelName );

	if ( trap_Argc() == 3 ) {
		cg.testModelEntity.backlerp = atof( CG_Argv( 2 ) );
		cg.testModelEntity.frame = 1;
		cg.testModelEntity.oldframe = 0;
	}
	if (! cg.testModelEntity.hModel ) {
		CG_Printf( "Can't register model\n" );
		return;
	}

	VectorMA( cg.refdef.vieworg, 100, cg.refdef.viewaxis[0], cg.testModelEntity.origin );

	angles[PITCH] = 0;
	angles[YAW] = 180 + cg.refdefViewAngles[1];
	angles[ROLL] = 0;

	AnglesToAxis( angles, cg.testModelEntity.axis );
}

/*
=================
CG_TestGun_f

Replaces the current view weapon with the given model
=================
*/
void CG_TestGun_f (void) {
	CG_TestModel_f();

	if ( !cg.testModelEntity.hModel ) {
		return;
	}

	cg.testGun = qtrue;
	cg.testModelEntity.renderfx = RF_MINLIGHT | RF_DEPTHHACK | RF_FIRST_PERSON;
}


void CG_TestModelNextFrame_f (void) {
	cg.testModelEntity.frame++;
	CG_Printf( "frame %i\n", cg.testModelEntity.frame );
}

void CG_TestModelPrevFrame_f (void) {
	cg.testModelEntity.frame--;
	if ( cg.testModelEntity.frame < 0 ) {
		cg.testModelEntity.frame = 0;
	}
	CG_Printf( "frame %i\n", cg.testModelEntity.frame );
}

void CG_TestModelNextSkin_f (void) {
	cg.testModelEntity.skinNum++;
	CG_Printf( "skin %i\n", cg.testModelEntity.skinNum );
}

void CG_TestModelPrevSkin_f (void) {
	cg.testModelEntity.skinNum--;
	if ( cg.testModelEntity.skinNum < 0 ) {
		cg.testModelEntity.skinNum = 0;
	}
	CG_Printf( "skin %i\n", cg.testModelEntity.skinNum );
}

static void CG_AddTestModel (void) {
	int		i;

	// re-register the model, because the level may have changed
	cg.testModelEntity.hModel = trap_R_RegisterModel( cg.testModelName );
	if (! cg.testModelEntity.hModel ) {
		CG_Printf ("Can't register model\n");
		return;
	}

	// if testing a gun, set the origin relative to the view origin
	if ( cg.testGun ) {
		VectorCopy( cg.refdef.vieworg, cg.testModelEntity.origin );
		VectorCopy( cg.refdef.viewaxis[0], cg.testModelEntity.axis[0] );
		VectorCopy( cg.refdef.viewaxis[1], cg.testModelEntity.axis[1] );
		VectorCopy( cg.refdef.viewaxis[2], cg.testModelEntity.axis[2] );

		// allow the position to be adjusted
		for (i=0 ; i<3 ; i++) {
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[0][i] * cg_gun_x.value;
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[1][i] * cg_gun_y.value;
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[2][i] * cg_gun_z.value;
		}
	}

	trap_R_AddRefEntityToScene( &cg.testModelEntity );
}



//============================================================================


/*
=================
CG_CalcVrect

Sets the coordinates of the rendered window
=================
*/
static void CG_CalcVrect (void) {
	int		size;

    if ( cg.demoPlayback && CG_DemoPlayerActive() ) {
        float scale = cgs.glconfig.vidHeight / 480.0f;
        float xscale = cgs.glconfig.vidWidth / 640.0f;
        float bias = 0;
        if ( xscale > scale ) {
            xscale = scale;
            bias = (cgs.glconfig.vidWidth - 640 * scale) / 2;
        }
        cg.refdef.x = (int)(DEMO_PREVIEW_X * xscale + bias);
        cg.refdef.y = (int)(DEMO_PREVIEW_Y * scale);
        cg.refdef.width = (int)(DEMO_PREVIEW_WIDTH * xscale);
        cg.refdef.height = (int)(DEMO_PREVIEW_HEIGHT * scale);
        {
            char rect[96], *cursor;
            int x, y, width, height;
            /* the native demo archive (q3_ui/ui_demo2.c) names its viewport */
            trap_Cvar_VariableStringBuffer( "ui_demoRect", rect, sizeof( rect ) );
            cursor = rect;
            x = atoi( COM_Parse( &cursor ) );
            y = atoi( COM_Parse( &cursor ) );
            width = atoi( COM_Parse( &cursor ) );
            height = atoi( COM_Parse( &cursor ) );
            if ( x >= 0 && y >= 0 && width > 0 && height > 0 &&
                 x <= cgs.glconfig.vidWidth && width <= cgs.glconfig.vidWidth - x &&
                 y <= cgs.glconfig.vidHeight && height <= cgs.glconfig.vidHeight - y ) {
                cg.refdef.x = x;
                cg.refdef.y = y;
                cg.refdef.width = width;
                cg.refdef.height = height;
            }
        }
        return;
    }
	// the intermission should allways be full screen
	if ( cg.snap->ps.pm_type == PM_INTERMISSION ) {
		size = 100;
	} else {
		// bound normal viewsize
		if (cg_viewsize.integer < 30) {
			trap_Cvar_Set ("cg_viewsize","30");
			size = 30;
		} else if (cg_viewsize.integer > 100) {
			trap_Cvar_Set ("cg_viewsize","100");
			size = 100;
		} else {
			size = cg_viewsize.integer;
		}

	}
	cg.refdef.width = cgs.glconfig.vidWidth*size/100;
	cg.refdef.width &= ~1;

	cg.refdef.height = cgs.glconfig.vidHeight*size/100;
	cg.refdef.height &= ~1;

	cg.refdef.x = (cgs.glconfig.vidWidth - cg.refdef.width)/2;
	cg.refdef.y = (cgs.glconfig.vidHeight - cg.refdef.height)/2;
}

//==============================================================================


/*
===============
CG_OffsetThirdPersonView

===============
*/
#define	FOCUS_DISTANCE	512
static void CG_OffsetThirdPersonView( void ) {
	vec3_t		forward, right, up;
	vec3_t		view;
	vec3_t		focusAngles;
	trace_t		trace;
	static vec3_t	mins = { -4, -4, -4 };
	static vec3_t	maxs = { 4, 4, 4 };
	vec3_t		focusPoint;
	float		focusDist;
	float		forwardScale, sideScale;

// STONELANCE dont need this
//	cg.refdef.vieworg[2] += cg.predictedPlayerState.viewheight;
// END

	VectorCopy( cg.refdefViewAngles, focusAngles );

	// if dead, look at killer
// STONELANCE - free look after dead, remove stat_dead_yaw or use it for observer cam?
/*
	if ( cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 ) {
		focusAngles[YAW] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
		cg.refdefViewAngles[YAW] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
	}
*/
// END

	if ( focusAngles[PITCH] > 45 ) {
		focusAngles[PITCH] = 45;		// don't go too far overhead
	}
	AngleVectors( focusAngles, forward, NULL, NULL );

	VectorMA( cg.refdef.vieworg, FOCUS_DISTANCE, forward, focusPoint );

	VectorCopy( cg.refdef.vieworg, view );

// Q3Rally Code Start
//	view[2] += 8;
// END

	cg.refdefViewAngles[PITCH] *= 0.5;

	AngleVectors( cg.refdefViewAngles, forward, right, up );

// Q3Rally Code Start
//	forwardScale = cos( cg_thirdPersonAngle.value / 180 * M_PI );
//	sideScale = sin( cg_thirdPersonAngle.value / 180 * M_PI );
	forwardScale = cos( cg_thirdPersonAngle.value * M_PI_180 );
	sideScale = sin( cg_thirdPersonAngle.value * M_PI_180 );
// END
	VectorMA( view, -cg_thirdPersonRange.value * forwardScale, forward, view );
	VectorMA( view, -cg_thirdPersonRange.value * sideScale, right, view );
// Q3Rally Code Start
	VectorMA( view, cg_thirdPersonHeight.value, up, view );
// END

	// trace a ray from the origin to the viewpoint to make sure the view isn't
	// in a solid block.  Use an 8 by 8 block to prevent the view from near clipping anything

	if (!cg_cameraMode.integer) {
		CG_Trace( &trace, cg.refdef.vieworg, mins, maxs, view, cg.predictedPlayerState.clientNum, MASK_SOLID );

		if ( trace.fraction != 1.0 ) {
			VectorCopy( trace.endpos, view );
			view[2] += (1.0 - trace.fraction) * 32;
			// try another trace to this position, because a tunnel may have the ceiling
			// close enough that this is poking out

			CG_Trace( &trace, cg.refdef.vieworg, mins, maxs, view, cg.predictedPlayerState.clientNum, MASK_SOLID );
			VectorCopy( trace.endpos, view );
		}
	}


	VectorCopy( view, cg.refdef.vieworg );

	// select pitch to look at focus point from vieword
	VectorSubtract( focusPoint, cg.refdef.vieworg, focusPoint );
	focusDist = sqrt( focusPoint[0] * focusPoint[0] + focusPoint[1] * focusPoint[1] );
	if ( focusDist < 1 ) {
		focusDist = 1;	// should never happen
	}
// Q3Rally Code Start
//	cg.refdefViewAngles[PITCH] = -180 / M_PI * atan2( focusPoint[2], focusDist );
	cg.refdefViewAngles[PITCH] = -M_180_PI * atan2( focusPoint[2], focusDist );
// END
	cg.refdefViewAngles[YAW] -= cg_thirdPersonAngle.value;
}


// this causes a compiler bug on mac MrC compiler
static void CG_StepOffset( void ) {
	int		timeDelta;
	
	// smooth out stair climbing
	timeDelta = cg.time - cg.stepTime;
	if ( timeDelta < STEP_TIME ) {
		cg.refdef.vieworg[2] -= cg.stepChange 
			* (STEP_TIME - timeDelta) / STEP_TIME;
	}
}

/*
===============
CG_OffsetFirstPersonView

===============
*/
static void CG_OffsetFirstPersonView( void ) {
	float			*origin;
	float			*angles;
	float			bob;
	float			ratio;
	float			delta;
	float			speed;
	float			f;
	vec3_t			predictedVelocity;
	int				timeDelta;
	
	if ( cg.snap->ps.pm_type == PM_INTERMISSION ) {
		return;
	}

	origin = cg.refdef.vieworg;
	angles = cg.refdefViewAngles;

	// if dead, fix the angle and don't add any kick
	if ( cg.snap->ps.stats[STAT_HEALTH] <= 0 ) {
		angles[ROLL] = 40;
		angles[PITCH] = -15;
		angles[YAW] = cg.snap->ps.stats[STAT_DEAD_YAW];
		origin[2] += cg.predictedPlayerState.viewheight;
		return;
	}

	// add angles based on damage kick
	if ( cg.damageTime ) {
		ratio = cg.time - cg.damageTime;
		if ( ratio < DAMAGE_DEFLECT_TIME ) {
			ratio /= DAMAGE_DEFLECT_TIME;
			angles[PITCH] += ratio * cg.v_dmg_pitch;
			angles[ROLL] += ratio * cg.v_dmg_roll;
		} else {
			ratio = 1.0 - ( ratio - DAMAGE_DEFLECT_TIME ) / DAMAGE_RETURN_TIME;
			if ( ratio > 0 ) {
				angles[PITCH] += ratio * cg.v_dmg_pitch;
				angles[ROLL] += ratio * cg.v_dmg_roll;
			}
		}
	}

	// add pitch based on fall kick
#if 0
	ratio = ( cg.time - cg.landTime) / FALL_TIME;
	if (ratio < 0)
		ratio = 0;
	angles[PITCH] += ratio * cg.fall_value;
#endif

	// add angles based on velocity
	VectorCopy( cg.predictedPlayerState.velocity, predictedVelocity );

	delta = DotProduct ( predictedVelocity, cg.refdef.viewaxis[0]);
	angles[PITCH] += delta * cg_runpitch.value;
	
	delta = DotProduct ( predictedVelocity, cg.refdef.viewaxis[1]);
	angles[ROLL] -= delta * cg_runroll.value;

	// add angles based on bob

	// make sure the bob is visible even at low speeds
	speed = cg.xyspeed > 200 ? cg.xyspeed : 200;

	delta = cg.bobfracsin * cg_bobpitch.value * speed;
	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED)
		delta *= 3;		// crouching
	angles[PITCH] += delta;
	delta = cg.bobfracsin * cg_bobroll.value * speed;
	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED)
		delta *= 3;		// crouching accentuates roll
// Q3Rally Code Start
//	if (cg.bobcycle & 1)
//		delta = -delta;
// END
	angles[ROLL] += delta;

//===================================

	// add view height
	origin[2] += cg.predictedPlayerState.viewheight;

	// smooth out duck height changes
	timeDelta = cg.time - cg.duckTime;
	if ( timeDelta < DUCK_TIME) {
		cg.refdef.vieworg[2] -= cg.duckChange 
			* (DUCK_TIME - timeDelta) / DUCK_TIME;
	}

	// add bob height
	bob = cg.bobfracsin * cg.xyspeed * cg_bobup.value;
	if (bob > 6) {
		bob = 6;
	}

	origin[2] += bob;


	// add fall height
	delta = cg.time - cg.landTime;
	if ( delta < LAND_DEFLECT_TIME ) {
		f = delta / LAND_DEFLECT_TIME;
		cg.refdef.vieworg[2] += cg.landChange * f;
	} else if ( delta < LAND_DEFLECT_TIME + LAND_RETURN_TIME ) {
		delta -= LAND_DEFLECT_TIME;
		f = 1.0 - ( delta / LAND_RETURN_TIME );
		cg.refdef.vieworg[2] += cg.landChange * f;
	}

	// add step offset
	CG_StepOffset();

	// pivot the eye based on a neck length
#if 0
	{
#define	NECK_LENGTH		8
	vec3_t			forward, up;
 
	cg.refdef.vieworg[2] -= NECK_LENGTH;
	AngleVectors( cg.refdefViewAngles, forward, NULL, up );
	VectorMA( cg.refdef.vieworg, 3, forward, cg.refdef.vieworg );
	VectorMA( cg.refdef.vieworg, NECK_LENGTH, up, cg.refdef.vieworg );
	}
#endif
}

//======================================================================

void CG_ZoomDown_f( void ) { 
	if ( cg.zoomed ) {
		return;
	}
	cg.zoomed = qtrue;
	cg.zoomTime = cg.time;
}

void CG_ZoomUp_f( void ) { 
	if ( !cg.zoomed ) {
		return;
	}
	cg.zoomed = qfalse;
	cg.zoomTime = cg.time;
}


/*
====================
CG_CalcFov

Fixed fov at intermissions, otherwise account for fov variable and zooms.
====================
*/
#define	WAVE_AMPLITUDE	1
#define	WAVE_FREQUENCY	0.4

/*
===============================================================================

TV CAMERAS

Following a driver with the view set to the TV cameras (PMF_TVCAM, the
server's view key): instead of the chase camera, a camera stands beside the
road ahead of the car, a little above it, turns to follow it and zooms in
as it gets far. When the car has gone past it, is too far off or out of
sight, the next camera goes up further ahead, on the other side of the road
if it can. Worked out here from traces, so every map has them; when no spot
sees the car, the chase camera fills in.

===============================================================================
*/
#define TVCAM_HEIGHT		110.0f		/* above the car's path */
#define TVCAM_SIDE			260.0f		/* off the car's path */
#define TVCAM_MAX_DIST		1400.0f		/* farther: the next camera */
#define TVCAM_LOST_SIGHT	400			/* ms out of sight: the next camera */

static struct {
	int			client;			/* the car the camera stands for, -1 none */
	qboolean	valid;
	vec3_t		origin, angles;
	float		fov;
	int			placed, lostSight;	/* cg.time */
	int			side;			/* the side of the road the last one went up on */
} tvCam = { -1, qfalse, { 0, 0, 0 }, { 0, 0, 0 }, 0.0f, 0, 0, 1 };

static qboolean CG_TVCam_Sees( const vec3_t from, const vec3_t to ) {
	trace_t tr;

	CG_Trace( &tr, from, NULL, NULL, to, cg.predictedPlayerState.clientNum, MASK_SOLID );
	return tr.fraction >= 0.99f ? qtrue : qfalse;
}

/* a spot ahead of the car, beside its path and above it, that sees it and
 * has ground under it */
static qboolean CG_TVCam_Place( const vec3_t car, const vec3_t vel, const vec3_t yawAngles, vec3_t out ) {
	static const float leads[3] = { 1.0f, 0.65f, 0.35f };
	static const float sides[2] = { 1.0f, 0.55f };
	static const vec3_t mins = { -8, -8, -8 }, maxs = { 8, 8, 8 };
	vec3_t fwd, right, up = { 0, 0, 1 }, flat, spot, down;
	float speed, lead;
	trace_t tr;
	int i, j, k, side;

	VectorSet( flat, vel[0], vel[1], 0.0f );
	speed = VectorNormalize2( flat, fwd );
	if ( speed < 80.0f ) {
		vec3_t a;
		VectorSet( a, 0.0f, yawAngles[YAW], 0.0f );
		AngleVectors( a, fwd, NULL, NULL );
	}
	CrossProduct( fwd, up, right );
	lead = speed * 1.8f;
	if ( lead < 350.0f ) lead = 350.0f;
	if ( lead > 1100.0f ) lead = 1100.0f;

	for ( i = 0; i < 3; i++ ) {
		for ( j = 0; j < 2; j++ ) {
			for ( k = 0; k < 2; k++ ) {
				side = k ? tvCam.side : -tvCam.side;	/* the other side first */
				VectorMA( car, lead * leads[i], fwd, spot );
				VectorMA( spot, side * TVCAM_SIDE * sides[j], right, spot );
				spot[2] += TVCAM_HEIGHT;
				CG_Trace( &tr, car, mins, maxs, spot, cg.predictedPlayerState.clientNum, MASK_SOLID );
				if ( tr.fraction < 0.98f || tr.startsolid )
					continue;
				VectorCopy( spot, down );
				down[2] -= 420.0f;
				CG_Trace( &tr, spot, NULL, NULL, down, cg.predictedPlayerState.clientNum, MASK_SOLID );
				if ( tr.fraction >= 1.0f )
					continue;		/* over a drop: no camera stand */
				VectorCopy( spot, out );
				tvCam.side = side;
				return qtrue;
			}
		}
	}
	return qfalse;
}

/* the TV cameras on a car (id: a new one, a new camera): the view and
 * cg.tvCamFov; qfalse: no spot sees it. cut: a new camera now. */
qboolean CG_TVCam_Track( int id, const vec3_t origin, const vec3_t velocity, const vec3_t angles, qboolean cut ) {
	vec3_t car, delta, want, fwd;
	float dist, f, wantFov;
	int i;
	qboolean moved = qfalse;

	VectorCopy( origin, car );
	car[2] += 20.0f;
	if ( tvCam.valid && tvCam.client == id && !cut ) {
		VectorSubtract( tvCam.origin, car, delta );
		dist = VectorLength( delta );
		VectorSet( fwd, velocity[0], velocity[1], 0.0f );
		VectorNormalize( fwd );
		if ( !CG_TVCam_Sees( tvCam.origin, car ) ) {
			if ( !tvCam.lostSight ) tvCam.lostSight = cg.time;
		} else {
			tvCam.lostSight = 0;
		}
		/* gone past it, about to run it over, too far, or out of sight a
		 * while: the next one */
		if ( dist > TVCAM_MAX_DIST || dist < 130.0f || ( DotProduct( delta, fwd ) < -300.0f && dist > 500.0f ) ||
		     ( tvCam.lostSight && cg.time - tvCam.lostSight > TVCAM_LOST_SIGHT ) )
			tvCam.valid = qfalse;
	} else {
		tvCam.valid = qfalse;
	}
	if ( !tvCam.valid ) {
		if ( !CG_TVCam_Place( car, velocity, angles, tvCam.origin ) )
			return qfalse;
		tvCam.valid = qtrue;
		tvCam.client = id;
		tvCam.placed = cg.time;
		tvCam.lostSight = 0;
		moved = qtrue;
	}

	VectorSubtract( car, tvCam.origin, delta );
	dist = VectorLength( delta );
	vectoangles( delta, want );
	/* the zoom: the car about a sixth of the screen wide */
	wantFov = 2.0f * atan2( 230.0f, dist ) * 180.0f / M_PI;
	if ( wantFov < 18.0f ) wantFov = 18.0f;
	if ( wantFov > cg.fov ) wantFov = cg.fov;
	if ( moved ) {
		VectorCopy( want, tvCam.angles );
		tvCam.fov = wantFov;
	} else {
		/* a cameraman's lag */
		f = cg.frametime * 0.008f;
		if ( f > 1.0f ) f = 1.0f;
		for ( i = 0; i < 3; i++ )
			tvCam.angles[i] += AngleSubtract( want[i], tvCam.angles[i] ) * f;
		tvCam.fov += ( wantFov - tvCam.fov ) * f * 0.5f;
	}
	VectorCopy( tvCam.origin, cg.refdef.vieworg );
	VectorCopy( tvCam.angles, cg.refdefViewAngles );
	cg.refdefViewAngles[ROLL] = 0.0f;
	cg.tvCamFov = tvCam.fov;
	return qtrue;
}

/* the TV camera's view of the car followed; qfalse: none, chase camera */
static qboolean CG_TVCamView( void ) {
	playerState_t *ps = &cg.predictedPlayerState;

	if ( !( cg.snap->ps.pm_flags & PMF_FOLLOW ) || !( cg.snap->ps.pm_flags & PMF_TVCAM ) ) {
		tvCam.valid = qfalse;
		return qfalse;
	}
	return CG_TVCam_Track( ps->clientNum, ps->origin, ps->velocity, ps->viewangles, qfalse );
}

static int CG_CalcFov( void ) {
	float	x;
	float	phase;
	float	v;
	int		contents;
	float	fov_x, fov_y;
	float	zoomFov;
	float	f;
	int		inwater;

	if ( cg.predictedPlayerState.pm_type == PM_INTERMISSION ) {
		// if in intermission, use a fixed value
		fov_x = 90;
        cg.fov = fov_x = 90;
		if ( cg.tvCamFov > 0.0f )
			fov_x = cg.tvCamFov;	/* the end-screen replay's TV camera */
	} else {
		// user selectable
		if ( cgs.dmflags & DF_FIXED_FOV ) {
			// dmflag to prevent wide fov for all clients
			fov_x = 90;
		} else {
			fov_x = cg_fov.value;
			if ( fov_x < 1 ) {
				fov_x = 1;
			} else if ( fov_x > 160 ) {
				fov_x = 160;
			}
		}

        cg.fov = fov_x;
		if ( cg.tvCamFov > 0.0f )
			fov_x = cg.tvCamFov;	/* the TV camera's zoom */

		// account for zooms
		zoomFov = cg_zoomFov.value;
		if ( zoomFov < 1 ) {
			zoomFov = 1;
		} else if ( zoomFov > 160 ) {
			zoomFov = 160;
		}

		if ( cg.zoomed ) {
			f = ( cg.time - cg.zoomTime ) / (float)ZOOM_TIME;
			if ( f > 1.0 ) {
				fov_x = zoomFov;
			} else {
				fov_x = fov_x + f * ( zoomFov - fov_x );
			}
		} else {
			f = ( cg.time - cg.zoomTime ) / (float)ZOOM_TIME;
			if ( f <= 1.0 ) {
				fov_x = zoomFov + f * ( fov_x - zoomFov );
			}
		}
	}

    	if ( cg_fovAspectAdjust.integer ) {
		// Based on LordHavoc's code for Darkplaces
		// http://www.quakeworld.nu/forum/topic/53/what-does-your-qw-look-like/page/30
		const float baseAspect = 0.75f; // 3/4
		const float aspect = (float)cg.refdef.width/(float)cg.refdef.height;
		const float desiredFov = fov_x;

		fov_x = atan2( tan( desiredFov*M_PI / 360.0f ) * baseAspect*aspect, 1 )*360.0f / M_PI;
	}

	x = cg.refdef.width / tan( fov_x / 360 * M_PI );
	fov_y = atan2( cg.refdef.height, x );
	fov_y = fov_y * 360 / M_PI;

	// warp if underwater
	contents = CG_PointContents( cg.refdef.vieworg, -1 );
	if ( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ){
		phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		v = WAVE_AMPLITUDE * sin( phase );
		fov_x += v;
		fov_y -= v;
		inwater = qtrue;
	}
	else {
		inwater = qfalse;
	}


	// set it
	cg.refdef.fov_x = fov_x;
	cg.refdef.fov_y = fov_y;

	if ( !cg.zoomed ) {
		cg.zoomSensitivity = 1;
	} else {
		cg.zoomSensitivity = cg.refdef.fov_y / 75.0;
	}

	return inwater;
}



/*
===============
CG_DamageBlendBlob

===============
*/
static void CG_DamageBlendBlob( void ) {
	int			t;
	int			maxTime;
	refEntity_t		ent;

	if (!cg_blood.integer) {
		return;
	}

	if ( !cg.damageValue ) {
		return;
	}

	//if (cg.cameraMode) {
	//	return;
	//}

	// ragePro systems can't fade blends, so don't obscure the screen
	if ( cgs.glconfig.hardwareType == GLHW_RAGEPRO ) {
		return;
	}

	maxTime = DAMAGE_TIME;
	t = cg.time - cg.damageTime;
	if ( t <= 0 || t >= maxTime ) {
		return;
	}


	memset( &ent, 0, sizeof( ent ) );
	ent.reType = RT_SPRITE;
	ent.renderfx = RF_FIRST_PERSON;

	VectorMA( cg.refdef.vieworg, 8, cg.refdef.viewaxis[0], ent.origin );
	VectorMA( ent.origin, cg.damageX * -8, cg.refdef.viewaxis[1], ent.origin );
	VectorMA( ent.origin, cg.damageY * 8, cg.refdef.viewaxis[2], ent.origin );

	ent.radius = cg.damageValue * 3;
	ent.customShader = cgs.media.viewBloodShader;
	ent.shaderRGBA[0] = 255;
	ent.shaderRGBA[1] = 255;
	ent.shaderRGBA[2] = 255;
	ent.shaderRGBA[3] = 200 * ( 1.0 - ((float)t / maxTime) );
	trap_R_AddRefEntityToScene( &ent );
}


/*
===============
CG_CalcViewValues

Sets cg.refdef view values
===============
*/
// Q3Rally Code Start
static vec3_t oldAngles; // used for joystick and keyboard control modes
// END
static int CG_CalcViewValues( void ) {
	playerState_t	*ps;

	cg.tvCamFov = 0.0f;	/* set again by the TV camera if it is on */
	memset( &cg.refdef, 0, sizeof( cg.refdef ) );

	// strings for in game rendering
	// Q_strncpyz( cg.refdef.text[0], "Park Ranger", sizeof(cg.refdef.text[0]) );
	// Q_strncpyz( cg.refdef.text[1], "19", sizeof(cg.refdef.text[1]) );

	// calculate size of 3D view
	CG_CalcVrect();

	ps = &cg.predictedPlayerState;
/*
	if (cg.cameraMode) {
		vec3_t origin, angles;
		if (trap_getCameraInfo(cg.time, &origin, &angles)) {
			VectorCopy(origin, cg.refdef.vieworg);
			angles[ROLL] = 0;
			VectorCopy(angles, cg.refdefViewAngles);
			AnglesToAxis( cg.refdefViewAngles, cg.refdef.viewaxis );
			return CG_CalcFov();
		} else {
			cg.cameraMode = qfalse;
		}
	}
*/

// Q3Rally Code Start
	{
		usercmd_t	latestCmd;
		int			current = trap_GetCurrentCmdNumber();

		trap_GetUserCmd( current, &latestCmd );
		PM_UpdateViewAngles( ps, &latestCmd, cg_controlMode.integer );
	}
// END

// Q3Rally Code Start - Intro Camera: client-side evaluation at full framerate
	{
		vec3_t	introCamOrigin;
		vec3_t	introCamAngles;
		float	introCamFov;

		if ( CG_IntroCam_CalcView( introCamOrigin, introCamAngles, &introCamFov ) ) {
			VectorCopy( introCamOrigin, cg.refdef.vieworg );
			VectorCopy( introCamAngles, cg.refdefViewAngles );
			AnglesToAxis( cg.refdefViewAngles, cg.refdef.viewaxis );
			cg.fov = introCamFov;
			return CG_CalcFov();
		}
	}
// Q3Rally Code END - Intro Camera

	// intermission view
	if ( ps->pm_type == PM_INTERMISSION ) {
		/* the end-screen replay: the TV cameras on it */
		if ( CG_Replay_CalcView() ) {
			AnglesToAxis( cg.refdefViewAngles, cg.refdef.viewaxis );
			return CG_CalcFov();
		}
		VectorCopy( ps->origin, cg.refdef.vieworg );
// STONELANCE (uses new way of sending view angles)
//		VectorCopy( ps->viewangles, cg.refdefViewAngles );
		VectorCopy( ps->damageAngles, cg.refdefViewAngles );
// END
		AnglesToAxis( cg.refdefViewAngles, cg.refdef.viewaxis );
		return CG_CalcFov();
	}

// Q3Rally Code Start
/*
	cg.bobcycle = cg.bobfracsin = cg.xyspeed = 0;
	cg.bobcycle = ( ps->bobCycle & 128 ) >> 7;
	cg.bobfracsin = fabs( sin( ( ps->bobCycle & 127 ) / 127.0 * M_PI ) );
	cg.xyspeed = sqrt( ps->velocity[0] * ps->velocity[0] +
		ps->velocity[1] * ps->velocity[1] );
*/

	VectorCopy( ps->origin, cg.refdef.vieworg );
//	VectorCopy( ps->viewangles, cg.refdefViewAngles );

	if ( ps->pm_flags & PMF_OBSERVE )
	{
		vec3_t	forward, right, up;

/*
		if (!cg_paused.integer){
			Com_Printf("pitch: angles2 %f, damage %f, viewangle %f\n", cg.predictedPlayerEntity.currentState.angles2[PITCH], BYTE2ANGLE(ps->damagePitch), ps->viewangles[PITCH]);
			Com_Printf("yaw: angles2 %f, damage %f, viewangle %f\n", cg.predictedPlayerEntity.currentState.angles2[YAW], BYTE2ANGLE(ps->damageYaw), ps->viewangles[YAW]);
			Com_Printf( "origin: %f %f %f, vel %f %f %f\n", cg.refdef.vieworg[0], cg.refdef.vieworg[1], cg.refdef.vieworg[2], ps->velocity[0], ps->velocity[1], ps->velocity[2] );
		}
*/

		if ( ps->persistant[PERS_ATTACKER] >= 0 && ps->persistant[PERS_ATTACKER] < MAX_CLIENTS
			&& cg_entities[ps->persistant[PERS_ATTACKER]].currentValid ) {
			centity_t *cent;
			vec3_t delta, angles;

			cent = &cg_entities[ps->persistant[PERS_ATTACKER]];

			VectorSubtract(cent->lerpOrigin, ps->origin, delta);
			vectoangles(delta, angles);
			VectorCopy(angles, cg.refdefViewAngles);
		} else {
			VectorCopy( ps->viewangles, cg.refdefViewAngles );
		}

		AngleVectors(cg.refdefViewAngles, forward, right, up);
		VectorMA(cg.refdef.vieworg, ps->velocity[0], forward, cg.refdef.vieworg);
		VectorMA(cg.refdef.vieworg, ps->velocity[1], right, cg.refdef.vieworg);
		VectorMA(cg.refdef.vieworg, ps->velocity[2], up, cg.refdef.vieworg);
	}
	else if (cgs.clientinfo[cg.snap->ps.clientNum].controlMode == CT_JOYSTICK || ( ps->pm_flags & PMF_FOLLOW ) ){
		float angle, f, scale;

		VectorCopy( ps->viewangles, cg.refdefViewAngles );
		cg.refdefViewAngles[YAW] = AngleNormalize360(cg.refdefViewAngles[YAW]);
//		cg.refdefViewAngles[PITCH] = AngleNormalize180(cg.refdefViewAngles[PITCH]);
		cg.refdefViewAngles[PITCH] = 0;
		cg.refdefViewAngles[ROLL] = 0;

		angle = fabs(AngleDifference(cg.refdefViewAngles[YAW], oldAngles[YAW])); // same scale steps as the former int abs()
		scale = floor(angle / 10 + 1); //changed back to 10 from 5

		scale *= (1 + cg_tightCamTracking.value); // changed from 1 to 2

		f = scale * cg.frametime / 1000.0F;
		if (f > 1)
			f = 1;
		if (f < 0)
			f = 0;

		cg.refdefViewAngles[YAW] = LerpAngle(oldAngles[YAW], cg.refdefViewAngles[YAW], f);
//		cg.refdefViewAngles[PITCH] = LerpAngle(oldAngles[PITCH], cg.refdefViewAngles[PITCH], f);

		cg.refdefViewAngles[YAW] = AngleNormalize360(cg.refdefViewAngles[YAW]);
//		cg.refdefViewAngles[PITCH] = AngleNormalize180(cg.refdefViewAngles[PITCH]);

		VectorCopy(cg.refdefViewAngles, oldAngles);
	}
	else {
//		if( !cg_paused.integer )
//			Com_Printf( "5 predictedPlayerState damageYaw %d\n", ps->damageYaw );

		VectorCopy( ps->damageAngles, cg.refdefViewAngles );
	}

	// rear view mirror setup
	if( cg_drawRearView.integer )
	{
		AnglesToAxis( ps->viewangles, cg.mirrorRefdef.viewaxis );
		VectorInverse( cg.mirrorRefdef.viewaxis[0] );
		VectorInverse( cg.mirrorRefdef.viewaxis[1] );

		VectorCopy( ps->origin, cg.mirrorRefdef.vieworg );
		VectorMA( cg.mirrorRefdef.vieworg, 16, cg.mirrorRefdef.viewaxis[2], cg.mirrorRefdef.vieworg );
	}
	
	/* the minimap's camera: above the car, under a roof (cg_hud_modern.c) */
	if ( cg_drawMMap.integer ) {
		CG_Minimap_SetupView( ps );
	}

// END

	if (cg_cameraOrbit.integer) {
		if (cg.time > cg.nextOrbitTime) {
			cg.nextOrbitTime = cg.time + cg_cameraOrbitDelay.integer;
			cg_thirdPersonAngle.value += cg_cameraOrbit.value;
		}
	}

	// add error decay
// Q3Rally Code Start
	if ( cg_errorDecay.value > 0 ) {
		int		t;
		float	f;

		t = cg.time - cg.predictedErrorTime;
		f = ( cg_errorDecay.value - t ) / cg_errorDecay.value;
		if ( f > 0 && f < 1 ) {
			VectorMA( cg.refdef.vieworg, f, cg.predictedError, cg.refdef.vieworg );
// Q3Rally Code Start
			VectorMA( cg.mirrorRefdef.vieworg, f, cg.predictedError, cg.mirrorRefdef.vieworg );
// END
		} else {
			cg.predictedErrorTime = 0;
		}
	}

// Q3Rally Code Start
	if ((!isRaceObserver( ps->clientNum )
		&& ps->persistant[PERS_TEAM] != TEAM_SPECTATOR) || ps->pm_flags & PMF_FOLLOW)
	{
// END
		if ( CG_TVCamView() ) {
			// the TV cameras (following, view key): no chase camera
		} else if ( cg.renderingThirdPerson ) {
			// Autoball: turn the chase camera towards the ball
			CG_Autoball_ApplyBallCam();
			// back away from character
			CG_OffsetThirdPersonView();
		} else {
			// offset for local bobbing and kicks
			CG_OffsetFirstPersonView();
		}
// Q3Rally Code Start
	}
// END

	// Autoball kick-off flight / TV camera, then the goal blast camera shake
	CG_Autoball_OverrideView();
	CG_Autoball_ApplyShake();

	// position eye relative to origin
	AnglesToAxis( cg.refdefViewAngles, cg.refdef.viewaxis );

	if ( cg.hyperspace ) {
		cg.refdef.rdflags |= RDF_NOWORLDMODEL | RDF_HYPERSPACE;
	}

	// field of view
	return CG_CalcFov();
}


/*
=====================
CG_PowerupTimerSounds
=====================
*/
static void CG_PowerupTimerSounds( void ) {
	int		i;
	int		t;

	// powerup timers going away
	for ( i = 0 ; i < MAX_POWERUPS ; i++ ) {
		t = cg.snap->ps.powerups[i];
		if ( t <= cg.time ) {
			continue;
		}

// Q3Rally Code Start
		if( i == PW_TURBO && ( t - cg.time ) / POWERUP_BLINK_TIME != ( t - cg.oldTime ) / POWERUP_BLINK_TIME )
			trap_S_StartSound(  cg.snap->ps.origin, cg.snap->ps.clientNum, CHAN_ITEM, cgs.media.turboSound );
// END

		if ( t - cg.time >= POWERUP_BLINKS * POWERUP_BLINK_TIME ) {
			continue;
		}

// Q3Rally Code Start
//		if ( ( t - cg.time ) / POWERUP_BLINK_TIME != ( t - cg.oldTime ) / POWERUP_BLINK_TIME ) {
		if ( i != PW_TURBO && ( t - cg.time ) / POWERUP_BLINK_TIME != ( t - cg.oldTime ) / POWERUP_BLINK_TIME ) {
// END
			trap_S_StartSound( NULL, cg.snap->ps.clientNum, CHAN_ITEM, cgs.media.wearOffSound );
		}
	}
}

/*
=====================
CG_AddBufferedSound
=====================
*/
void CG_AddBufferedSound( sfxHandle_t sfx ) {
	if ( !sfx )
		return;
	cg.soundBuffer[cg.soundBufferIn] = sfx;
	cg.soundBufferIn = (cg.soundBufferIn + 1) % MAX_SOUNDBUFFER;
	if (cg.soundBufferIn == cg.soundBufferOut) {
		cg.soundBufferOut++;
	}
}

/*
=====================
CG_PlayBufferedSounds
=====================
*/
static void CG_PlayBufferedSounds( void ) {
	if ( cg.soundTime < cg.time ) {
		if (cg.soundBufferOut != cg.soundBufferIn && cg.soundBuffer[cg.soundBufferOut]) {
			trap_S_StartLocalSound(cg.soundBuffer[cg.soundBufferOut], CHAN_ANNOUNCER);
			cg.soundBuffer[cg.soundBufferOut] = 0;
			cg.soundBufferOut = (cg.soundBufferOut + 1) % MAX_SOUNDBUFFER;
			cg.soundTime = cg.time + 750;
		}
	}
}

//=========================================================================

/*
=================
CG_UpdateWetness

Q3Rally: how wet the ground is, for the OpenGL2 renderer: the whole map has
its own wetness (worldspawn "wetness"), and the weather wets or snows in
the ground where the sky is above (CG_WeatherRefdef).
=================
*/
void CG_UpdateWetness( void ) {
	cg.refdef.wetness = Com_Clamp( 0.0f, 1.0f, cgs.mapWetness );
	CG_WeatherRefdef( &cg.refdef );
}

/*
=================
CG_DrawActiveFrame

Generates and draws a game scene and status information at the given time.
=================
*/

// Q3Rally Code Start
//static int	soundTime = 0;
// END

void CG_DrawActiveFrame( int serverTime, stereoFrame_t stereoView, qboolean demoPlayback ) {
	int		inwater;
// Q3Rally Code Start
	//int		index;
// END

	cg.time = serverTime;
	cg.demoPlayback = demoPlayback;

	// update cvars
	CG_UpdateCvars();

	// if we are only updating the screen as a loading
	// pacifier, don't even try to read snapshots
	if ( cg.infoScreenText[0] != 0 ) {
		CG_DrawInformation();
		return;
	}

	// any looped sounds will be respecified as entities
	// are added to the render list
	trap_S_ClearLoopingSounds(qfalse);

	// clear all the render lists
	trap_R_ClearScene();

	// set up cg.snap and possibly cg.nextSnap
	CG_ProcessSnapshots();

	// if we haven't received any snapshots yet, all
	// we can draw is the information screen
	if ( !cg.snap || ( cg.snap->snapFlags & SNAPFLAG_NOT_ACTIVE ) ) {
		CG_DrawInformation();
		return;
	}

	// let the client system know what our weapon and zoom settings are
	trap_SetUserCmdValue( cg.weaponSelect, cg.zoomSensitivity );
	CG_UpdateDragStartSounds();

	// (re)send ghost commands the server has not answered yet
	CG_LadderGhost_NetFrame();

	// the objective modes' end screen: who held the hill or the zones
	CG_ModernHUD_ObjectiveFrame();
	CG_ModernHUD_ChatInputFrame();
	CG_ModernHUD_TutorialFrame();

	// this counter will be bumped for every valid scene we generate
	cg.clientFrame++;

        // update cg.predictedPlayerState
        CG_WeatherUpdate();		// Q3Rally: the ground for the prediction
        CG_PredictPlayerState();

        CG_RecordGhostFrame();

// Q3Rally Code Start - FIXME: remove for incar views
        if( !cg_thirdPerson.integer )
		trap_Cvar_Set( "cg_thirdPerson", "1" );
// END

	// decide on third person view
	cg.renderingThirdPerson = cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR
							&& (cg_thirdPerson.integer || (cg.snap->ps.stats[STAT_HEALTH] <= 0));

	// build cg.refdef
	inwater = CG_CalcViewValues();

	// first person blend blobs, done after AnglesToAxis
	if ( !cg.renderingThirdPerson ) {
		CG_DamageBlendBlob();
	}

	// build the render lists
	if ( !cg.hyperspace ) {
		CG_AddGhostEntity();
		CG_AddRacingLine();
		CG_AddPacketEntities();			// adter calcViewValues, so predicted player state is correct
		CG_EngineSoundFrame();			// Q3Rally: engine sounds of all audible cars
		// Q3Rally: the particles first, so the many skid mark polys can never
		// use up the renderer's poly budget before them
		CG_AddRallyFX();				// Q3Rally: rally_fx_spray, tyre smoke, spray
		CG_AddMarks();
		CG_AddParticles ();
		CG_AddLocalEntities();
		CG_Autoball_AddSceneEffects();	// Autoball goal lights
		CG_HotPotato_AddSceneEffects();	// Hot Potato: the bomb over its carrier
		CG_HotPotato_Frame();			// and its ticking
// Q3Rally Code Start
		// used for q3f atmospheric effects
		CG_AddAtmosphericEffects();
		CG_AtmosphericAddLoopingSounds();
// END
	}
	CG_AddViewWeapon( &cg.predictedPlayerState );

	// add buffered sounds
	CG_LeadCalls();
	CG_PlayBufferedSounds();

#ifdef MISSIONPACK
	// play buffered voice chats
	CG_PlayBufferedVoiceChats();
#endif

	// finish up the rest of the refdef
	if ( cg.testModelEntity.hModel ) {
		CG_AddTestModel();
	}
	cg.refdef.time = cg.time;
	// Q3Rally: the viewed car burns NOS (stronger motion blur in OpenGL2)
	if ( cg.snap->ps.powerups[PW_TURBO] > cg.snap->serverTime ) {
		cg.refdef.rdflags |= RDF_NOS;
	}
	CG_UpdateWetness();
	memcpy( cg.refdef.areamask, cg.snap->areamask, sizeof( cg.refdef.areamask ) );

	// warning sounds when powerup is wearing off
	CG_PowerupTimerSounds();

	// update audio positions
	trap_S_Respatialize( cg.snap->ps.clientNum, cg.refdef.vieworg, cg.refdef.viewaxis, inwater );

	// make sure the lagometerSample and frame timing isn't done twice when in stereo
	if ( stereoView != STEREO_RIGHT ) {
		cg.frametime = cg.time - cg.oldTime;
		if ( cg.frametime < 0 ) {
			cg.frametime = 0;
		}
		cg.oldTime = cg.time;
		CG_AddLagometerFrameInfo();
	}
	if (cg_timescale.value != cg_timescaleFadeEnd.value) {
		if (cg_timescale.value < cg_timescaleFadeEnd.value) {
			cg_timescale.value += cg_timescaleFadeSpeed.value * ((float)cg.frametime) / 1000;
			if (cg_timescale.value > cg_timescaleFadeEnd.value)
				cg_timescale.value = cg_timescaleFadeEnd.value;
		}
		else {
			cg_timescale.value -= cg_timescaleFadeSpeed.value * ((float)cg.frametime) / 1000;
			if (cg_timescale.value < cg_timescaleFadeEnd.value)
				cg_timescale.value = cg_timescaleFadeEnd.value;
		}
		if (cg_timescaleFadeSpeed.value) {
			trap_Cvar_Set("timescale", va("%f", cg_timescale.value));
		}
	}

	// actually issue the rendering calls
	CG_DrawActive( stereoView );

	if ( cg_stats.integer ) {
		if (cg_developer.integer) CG_Printf( "cg.clientFrame:%i\n", cg.clientFrame );
	}

// Q3Rally Code Start
	// play local rally sounds

	// play engine sounds
/*
	if( cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR )
	{
		index = (int) (10.0f * (cg.predictedPlayerState.stats[STAT_RPM] - CP_RPM_MIN) / (CP_RPM_MAX - CP_RPM_MIN));

		trap_S_AddRealLoopingSound( cg.predictedPlayerState.clientNum,
									cg.predictedPlayerState.origin,
									cg.predictedPlayerState.velocity,
									cgs.clientinfo[cg.predictedPlayerState.clientNum].sounds[index] );
	}
*/
/*
	if ( soundTime + 200 < cg.time ) {
		soundTime = cg.time;
		trap_S_StartSound( cg.predictedPlayerState.origin,
						cg.predictedPlayerState.clientNum,
						CHAN_AUTO,
						cgs.clientinfo[cg.predictedPlayerState.clientNum].sounds[index] );
	}
*/
// END
}
