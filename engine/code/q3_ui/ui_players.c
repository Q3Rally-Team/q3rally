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
// ui_players.c

#include "ui_local.h"
#define RALLY_WHEELS_IMPLEMENTATION
#include "../qcommon/rally_wheels.h"


#define UI_TIMER_GESTURE		2300
#define UI_TIMER_JUMP			1000
#define UI_TIMER_LAND			130
#define UI_TIMER_WEAPON_SWITCH	300
#define UI_TIMER_ATTACK			500
#define	UI_TIMER_MUZZLE_FLASH	20
#define	UI_TIMER_WEAPON_DELAY	250

#define JUMP_HEIGHT				56

#define SWINGSPEED				0.3f

#define SPIN_SPEED				0.9f
#define COAST_TIME				1000


static int			dp_realtime;
static float		jumpHeight;

// STONELANCE
static float		roll;
static float		yaw;
static float		deltaYaw	= 60;
static float		deltaRoll;

/*
===============
UI_PlayerInfo_SetWeapon
===============
*/
static void UI_PlayerInfo_SetWeapon( playerInfo_t *pi, weapon_t weaponNum ) {
	gitem_t *	item;
	char		path[MAX_QPATH];

	pi->currentWeapon = weaponNum;
tryagain:
	pi->realWeapon = weaponNum;
	pi->weaponModel = 0;
	pi->barrelModel = 0;
	pi->flashModel = 0;

	if ( weaponNum == WP_NONE ) {
		return;
	}

	for ( item = bg_itemlist + 1; item->classname ; item++ ) {
		if ( item->giType != IT_WEAPON ) {
			continue;
		}
		if ( item->giTag == weaponNum ) {
			break;
		}
	}

	if ( item->classname ) {
		pi->weaponModel = trap_R_RegisterModel( item->world_model[0] );
	}

	if( pi->weaponModel == 0 ) {
		if( weaponNum == WP_MACHINEGUN ) {
			weaponNum = WP_NONE;
			goto tryagain;
		}
		weaponNum = WP_MACHINEGUN;
		goto tryagain;
	}

	if ( weaponNum == WP_MACHINEGUN || weaponNum == WP_GAUNTLET || weaponNum == WP_BFG ) {
		strcpy( path, item->world_model[0] );
		COM_StripExtension( path, path, sizeof(path) );
		strcat( path, "_barrel.md3" );
		pi->barrelModel = trap_R_RegisterModel( path );
	}

	strcpy( path, item->world_model[0] );
	COM_StripExtension( path, path, sizeof(path) );
	strcat( path, "_flash.md3" );
	pi->flashModel = trap_R_RegisterModel( path );

	switch( weaponNum ) {
	case WP_GAUNTLET:
		MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
		break;

	case WP_MACHINEGUN:
		MAKERGB( pi->flashDlightColor, 1, 1, 0 );
		break;

	case WP_SHOTGUN:
		MAKERGB( pi->flashDlightColor, 1, 1, 0 );
		break;

	case WP_GRENADE_LAUNCHER:
		MAKERGB( pi->flashDlightColor, 1, 0.7f, 0.5f );
		break;

	case WP_ROCKET_LAUNCHER:
		MAKERGB( pi->flashDlightColor, 1, 0.75f, 0 );
		break;

	case WP_LIGHTNING:
		MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
		break;

	case WP_RAILGUN:
		MAKERGB( pi->flashDlightColor, 1, 0.5f, 0 );
		break;

	case WP_PLASMAGUN:
		MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
		break;

	case WP_BFG:
		MAKERGB( pi->flashDlightColor, 1, 0.7f, 1 );
		break;
	
  case WP_FLAME_THROWER:
	  MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
    break;

// STONELANCE
/*
	case WP_GRAPPLING_HOOK:
		MAKERGB( pi->flashDlightColor, 0.6f, 0.6f, 1 );
		break;
*/
// END

	default:
		MAKERGB( pi->flashDlightColor, 1, 1, 1 );
		break;
	}
}


/*
===============
UI_ForceLegsAnim
===============
*/
// STONELANCE - removed
/*
static void UI_ForceLegsAnim( playerInfo_t *pi, int anim ) {
	pi->legsAnim = ( ( pi->legsAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT ) | anim;

	if ( anim == LEGS_JUMP ) {
		pi->legsAnimationTimer = UI_TIMER_JUMP;
	}
}
*/
// END


/*
===============
UI_SetLegsAnim
===============
*/
// STONELANCE - removed
/*
static void UI_SetLegsAnim( playerInfo_t *pi, int anim ) {
	if ( pi->pendingLegsAnim ) {
		anim = pi->pendingLegsAnim;
		pi->pendingLegsAnim = 0;
	}
	UI_ForceLegsAnim( pi, anim );
}
*/
// END


/*
===============
UI_ForceTorsoAnim
===============
*/
// STONELANCE - removed
/*
static void UI_ForceTorsoAnim( playerInfo_t *pi, int anim ) {
	pi->torsoAnim = ( ( pi->torsoAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT ) | anim;

	if ( anim == TORSO_GESTURE ) {
		pi->torsoAnimationTimer = UI_TIMER_GESTURE;
	}

	if ( anim == TORSO_ATTACK || anim == TORSO_ATTACK2 ) {
		pi->torsoAnimationTimer = UI_TIMER_ATTACK;
	}
}
*/
// END


/*
===============
UI_SetTorsoAnim
===============
*/
// STONELANCE - removed
/*
static void UI_SetTorsoAnim( playerInfo_t *pi, int anim ) {
	if ( pi->pendingTorsoAnim ) {
		anim = pi->pendingTorsoAnim;
		pi->pendingTorsoAnim = 0;
	}

	UI_ForceTorsoAnim( pi, anim );
}
*/
// END


/*
===============
UI_TorsoSequencing
===============
*/
// STONELANCE - removed
/*
static void UI_TorsoSequencing( playerInfo_t *pi ) {
	int		currentAnim;

	currentAnim = pi->torsoAnim & ~ANIM_TOGGLEBIT;

	if ( pi->weapon != pi->currentWeapon ) {
		if ( currentAnim != TORSO_DROP ) {
			pi->torsoAnimationTimer = UI_TIMER_WEAPON_SWITCH;
			UI_ForceTorsoAnim( pi, TORSO_DROP );
		}
	}

	if ( pi->torsoAnimationTimer > 0 ) {
		return;
	}

	if( currentAnim == TORSO_GESTURE ) {
		UI_SetTorsoAnim( pi, TORSO_STAND );
		return;
	}

	if( currentAnim == TORSO_ATTACK || currentAnim == TORSO_ATTACK2 ) {
		UI_SetTorsoAnim( pi, TORSO_STAND );
		return;
	}

	if ( currentAnim == TORSO_DROP ) {
		UI_PlayerInfo_SetWeapon( pi, pi->weapon );
		pi->torsoAnimationTimer = UI_TIMER_WEAPON_SWITCH;
		UI_ForceTorsoAnim( pi, TORSO_RAISE );
		return;
	}

	if ( currentAnim == TORSO_RAISE ) {
		UI_SetTorsoAnim( pi, TORSO_STAND );
		return;
	}
}
*/
// END


/*
===============
UI_LegsSequencing
===============
*/
// STONELANCE - removed
/*
static void UI_LegsSequencing( playerInfo_t *pi ) {
	int		currentAnim;

	currentAnim = pi->legsAnim & ~ANIM_TOGGLEBIT;

	if ( pi->legsAnimationTimer > 0 ) {
		if ( currentAnim == LEGS_JUMP ) {
			jumpHeight = JUMP_HEIGHT * sin( M_PI * ( UI_TIMER_JUMP - pi->legsAnimationTimer ) / UI_TIMER_JUMP );
		}
		return;
	}

	if ( currentAnim == LEGS_JUMP ) {
		UI_ForceLegsAnim( pi, LEGS_LAND );
		pi->legsAnimationTimer = UI_TIMER_LAND;
		jumpHeight = 0;
		return;
	}

	if ( currentAnim == LEGS_LAND ) {
		UI_SetLegsAnim( pi, LEGS_IDLE );
		return;
	}
}
*/
// END


// STONELANCE
/*
======================
UI_TagExists

Returns true if the tag is not in the model.. ie: not at the vec3_origin
======================
*/
/*
qboolean UI_TagExists( const refEntity_t *parent, qhandle_t parentModel, char *tagName ) {
	orientation_t	lerped;
	
	// lerp the tag
	trap_R_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	if (VectorLength(lerped.origin))
		return qtrue;
	else
		return qfalse;
}
*/
// uses frame 0
qboolean UI_TagExists( qhandle_t parentModel, char *tagName ) {
	orientation_t	lerped;
	
	// lerp the tag
	trap_CM_LerpTag( &lerped, parentModel, 0, 0, 1.0f, tagName );

	if( VectorLength( lerped.origin ) == 0.0f &&
		lerped.axis[0][0] == 1.0f &&
		lerped.axis[1][1] == 1.0f &&
		lerped.axis[2][2] == 1.0f )
	{
		return qfalse;
	}
	else
		return qtrue;
}


/*
======================
UI_GetTagPosition

Returns the position of the specified tag
======================
*/
void UI_GetTagPosition( const refEntity_t *parent, qhandle_t parentModel, char *tagName, vec3_t origin ) {
	int				i;
	orientation_t	lerped;
	
	// lerp the tag
	trap_CM_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	// FIXME: allow origin offsets along tag?
	VectorCopy( parent->origin, origin );
	for ( i = 0 ; i < 3 ; i++ ) {
		VectorMA( origin, lerped.origin[i], parent->axis[i], origin );
	}
}
// END


/*
======================
UI_PositionEntityOnTag
======================
*/
static void UI_PositionEntityOnTag( refEntity_t *entity, const refEntity_t *parent, 
							clipHandle_t parentModel, char *tagName ) {
	int				i;
	orientation_t	lerped;
	
	// lerp the tag
	trap_CM_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	// FIXME: allow origin offsets along tag?
	VectorCopy( parent->origin, entity->origin );
	for ( i = 0 ; i < 3 ; i++ ) {
		VectorMA( entity->origin, lerped.origin[i], parent->axis[i], entity->origin );
	}

	// cast away const because of compiler problems
	MatrixMultiply( lerped.axis, ((refEntity_t*)parent)->axis, entity->axis );
	entity->backlerp = parent->backlerp;
}


/*
======================
UI_PositionRotatedEntityOnTag
======================
*/
static void UI_PositionRotatedEntityOnTag( refEntity_t *entity, const refEntity_t *parent, 
							clipHandle_t parentModel, char *tagName ) {
	int				i;
	orientation_t	lerped;
	vec3_t			tempAxis[3];

	// lerp the tag
	trap_CM_LerpTag( &lerped, parentModel, parent->oldframe, parent->frame,
		1.0 - parent->backlerp, tagName );

	// FIXME: allow origin offsets along tag?
	VectorCopy( parent->origin, entity->origin );
	for ( i = 0 ; i < 3 ; i++ ) {
		VectorMA( entity->origin, lerped.origin[i], parent->axis[i], entity->origin );
	}

	// cast away const because of compiler problems
	MatrixMultiply( entity->axis, ((refEntity_t *)parent)->axis, tempAxis );
	MatrixMultiply( lerped.axis, tempAxis, entity->axis );
}


/*
===============
UI_SetLerpFrameAnimation
===============
*/
// STONELANCE - removed
/*
static void UI_SetLerpFrameAnimation( playerInfo_t *ci, lerpFrame_t *lf, int newAnimation ) {
	animation_t	*anim;

	lf->animationNumber = newAnimation;
	newAnimation &= ~ANIM_TOGGLEBIT;

	if ( newAnimation < 0 || newAnimation >= MAX_ANIMATIONS ) {
		trap_Error( va("Bad animation number: %i", newAnimation) );
	}

	anim = &ci->animations[ newAnimation ];

	lf->animation = anim;
	lf->animationTime = lf->frameTime + anim->initialLerp;
}
*/
// END


/*
===============
UI_RunLerpFrame
===============
*/
// STONELANCE - removed
/*
static void UI_RunLerpFrame( playerInfo_t *ci, lerpFrame_t *lf, int newAnimation ) {
	int			f, numFrames;
	animation_t	*anim;

	// see if the animation sequence is switching
	if ( newAnimation != lf->animationNumber || !lf->animation ) {
		UI_SetLerpFrameAnimation( ci, lf, newAnimation );
	}

	// if we have passed the current frame, move it to
	// oldFrame and calculate a new frame
	if ( dp_realtime >= lf->frameTime ) {
		lf->oldFrame = lf->frame;
		lf->oldFrameTime = lf->frameTime;

		// get the next frame based on the animation
		anim = lf->animation;
		if ( !anim->frameLerp ) {
			return;		// shouldn't happen
		}
		if ( dp_realtime < lf->animationTime ) {
			lf->frameTime = lf->animationTime;		// initial lerp
		} else {
			lf->frameTime = lf->oldFrameTime + anim->frameLerp;
		}
		f = ( lf->frameTime - lf->animationTime ) / anim->frameLerp;

		numFrames = anim->numFrames;
		if (anim->flipflop) {
			numFrames *= 2;
		}
		if ( f >= numFrames ) {
			f -= numFrames;
			if ( anim->loopFrames ) {
				f %= anim->loopFrames;
				f += anim->numFrames - anim->loopFrames;
			} else {
				f = numFrames - 1;
				// the animation is stuck at the end, so it
				// can immediately transition to another sequence
				lf->frameTime = dp_realtime;
			}
		}
		if ( anim->reversed ) {
			lf->frame = anim->firstFrame + anim->numFrames - 1 - f;
		}
		else if (anim->flipflop && f>=anim->numFrames) {
			lf->frame = anim->firstFrame + anim->numFrames - 1 - (f%anim->numFrames);
		}
		else {
			lf->frame = anim->firstFrame + f;
		}
		if ( dp_realtime > lf->frameTime ) {
			lf->frameTime = dp_realtime;
		}
	}

	if ( lf->frameTime > dp_realtime + 200 ) {
		lf->frameTime = dp_realtime;
	}

	if ( lf->oldFrameTime > dp_realtime ) {
		lf->oldFrameTime = dp_realtime;
	}
	// calculate current lerp value
	if ( lf->frameTime == lf->oldFrameTime ) {
		lf->backlerp = 0;
	} else {
		lf->backlerp = 1.0 - (float)( dp_realtime - lf->oldFrameTime ) / ( lf->frameTime - lf->oldFrameTime );
	}
}
*/
// END


/*
===============
UI_PlayerAnimation
===============
*/
// STONELANCE - removed
/*
static void UI_PlayerAnimation( playerInfo_t *pi, int *legsOld, int *legs, float *legsBackLerp,
						int *torsoOld, int *torso, float *torsoBackLerp ) {

	// legs animation
	pi->legsAnimationTimer -= uis.frametime;
	if ( pi->legsAnimationTimer < 0 ) {
		pi->legsAnimationTimer = 0;
	}

	UI_LegsSequencing( pi );

	if ( pi->legs.yawing && ( pi->legsAnim & ~ANIM_TOGGLEBIT ) == LEGS_IDLE ) {
		UI_RunLerpFrame( pi, &pi->legs, LEGS_TURN );
	} else {
		UI_RunLerpFrame( pi, &pi->legs, pi->legsAnim );
	}
	*legsOld = pi->legs.oldFrame;
	*legs = pi->legs.frame;
	*legsBackLerp = pi->legs.backlerp;

	// torso animation
	pi->torsoAnimationTimer -= uis.frametime;
	if ( pi->torsoAnimationTimer < 0 ) {
		pi->torsoAnimationTimer = 0;
	}

	UI_TorsoSequencing( pi );

	UI_RunLerpFrame( pi, &pi->torso, pi->torsoAnim );
	*torsoOld = pi->torso.oldFrame;
	*torso = pi->torso.frame;
	*torsoBackLerp = pi->torso.backlerp;
}
*/
// END


/*
==================
UI_SwingAngles
==================
*/
// STONELANCE - removed
/*
static void UI_SwingAngles( float destination, float swingTolerance, float clampTolerance,
					float speed, float *angle, qboolean *swinging ) {
	float	swing;
	float	move;
	float	scale;

	if ( !*swinging ) {
		// see if a swing should be started
		swing = AngleSubtract( *angle, destination );
		if ( swing > swingTolerance || swing < -swingTolerance ) {
			*swinging = qtrue;
		}
	}

	if ( !*swinging ) {
		return;
	}
	
	// modify the speed depending on the delta
	// so it doesn't seem so linear
	swing = AngleSubtract( destination, *angle );
	scale = fabs( swing );
	if ( scale < swingTolerance * 0.5 ) {
		scale = 0.5;
	} else if ( scale < swingTolerance ) {
		scale = 1.0;
	} else {
		scale = 2.0;
	}

	// swing towards the destination angle
	if ( swing >= 0 ) {
		move = uis.frametime * scale * speed;
		if ( move >= swing ) {
			move = swing;
			*swinging = qfalse;
		}
		*angle = AngleMod( *angle + move );
	} else if ( swing < 0 ) {
		move = uis.frametime * scale * -speed;
		if ( move <= swing ) {
			move = swing;
			*swinging = qfalse;
		}
		*angle = AngleMod( *angle + move );
	}

	// clamp to no more than tolerance
	swing = AngleSubtract( destination, *angle );
	if ( swing > clampTolerance ) {
		*angle = AngleMod( destination - (clampTolerance - 1) );
	} else if ( swing < -clampTolerance ) {
		*angle = AngleMod( destination + (clampTolerance - 1) );
	}
}
*/
// END


/*
======================
UI_MovedirAdjustment
======================
*/
// STONELANCE
/*
static float UI_MovedirAdjustment( playerInfo_t *pi ) {
	vec3_t		relativeAngles;
	vec3_t		moveVector;

	VectorSubtract( pi->viewAngles, pi->moveAngles, relativeAngles );
	AngleVectors( relativeAngles, moveVector, NULL, NULL );
	if ( Q_fabs( moveVector[0] ) < 0.01 ) {
		moveVector[0] = 0.0;
	}
	if ( Q_fabs( moveVector[1] ) < 0.01 ) {
		moveVector[1] = 0.0;
	}

	if ( moveVector[1] == 0 && moveVector[0] > 0 ) {
		return 0;
	}
	if ( moveVector[1] < 0 && moveVector[0] > 0 ) {
		return 22;
	}
	if ( moveVector[1] < 0 && moveVector[0] == 0 ) {
		return 45;
	}
	if ( moveVector[1] < 0 && moveVector[0] < 0 ) {
		return -22;
	}
	if ( moveVector[1] == 0 && moveVector[0] < 0 ) {
		return 0;
	}
	if ( moveVector[1] > 0 && moveVector[0] < 0 ) {
		return 22;
	}
	if ( moveVector[1] > 0 && moveVector[0] == 0 ) {
		return  -45;
	}

	return -22;
}
*/
// END


/*
===============
UI_PlayerAngles
===============
*/
// STONELANCE - removed
/*
static void UI_PlayerAngles( playerInfo_t *pi, vec3_t legs[3], vec3_t torso[3], vec3_t head[3] ) {
	vec3_t		legsAngles, torsoAngles, headAngles;
	float		dest;
	float		adjust;

	VectorCopy( pi->viewAngles, headAngles );
	headAngles[YAW] = AngleMod( headAngles[YAW] );
	VectorClear( legsAngles );
	VectorClear( torsoAngles );

	// --------- yaw -------------

	// allow yaw to drift a bit
	if ( ( pi->legsAnim & ~ANIM_TOGGLEBIT ) != LEGS_IDLE 
		|| ( pi->torsoAnim & ~ANIM_TOGGLEBIT ) != TORSO_STAND  ) {
		// if not standing still, always point all in the same direction
		pi->torso.yawing = qtrue;	// always center
		pi->torso.pitching = qtrue;	// always center
		pi->legs.yawing = qtrue;	// always center
	}

	// adjust legs for movement dir
	adjust = UI_MovedirAdjustment( pi );
	legsAngles[YAW] = headAngles[YAW] + adjust;
	torsoAngles[YAW] = headAngles[YAW] + 0.25 * adjust;


	// torso
	UI_SwingAngles( torsoAngles[YAW], 25, 90, SWINGSPEED, &pi->torso.yawAngle, &pi->torso.yawing );
	UI_SwingAngles( legsAngles[YAW], 40, 90, SWINGSPEED, &pi->legs.yawAngle, &pi->legs.yawing );

	torsoAngles[YAW] = pi->torso.yawAngle;
	legsAngles[YAW] = pi->legs.yawAngle;

	// --------- pitch -------------

	// only show a fraction of the pitch angle in the torso
	if ( headAngles[PITCH] > 180 ) {
		dest = (-360 + headAngles[PITCH]) * 0.75;
	} else {
		dest = headAngles[PITCH] * 0.75;
	}
	UI_SwingAngles( dest, 15, 30, 0.1f, &pi->torso.pitchAngle, &pi->torso.pitching );
	torsoAngles[PITCH] = pi->torso.pitchAngle;

	if ( pi->fixedtorso ) {
		torsoAngles[PITCH] = 0.0f;
	}

	if ( pi->fixedlegs ) {
		legsAngles[YAW] = torsoAngles[YAW];
		legsAngles[PITCH] = 0.0f;
		legsAngles[ROLL] = 0.0f;
	}

	// pull the angles back out of the hierarchial chain
	AnglesSubtract( headAngles, torsoAngles, headAngles );
	AnglesSubtract( torsoAngles, legsAngles, torsoAngles );
	AnglesToAxis( legsAngles, legs );
	AnglesToAxis( torsoAngles, torso );
	AnglesToAxis( headAngles, head );
}
*/
// END


/*
===============
UI_PlayerFloatSprite
===============
*/
static void UI_PlayerFloatSprite( playerInfo_t *pi, vec3_t origin, qhandle_t shader ) {
	refEntity_t		ent;

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( origin, ent.origin );
	ent.origin[2] += 48;
	ent.reType = RT_SPRITE;
	ent.customShader = shader;
	ent.radius = 10;
	ent.renderfx = 0;
	trap_R_AddRefEntityToScene( &ent );
}


/*
======================
UI_MachinegunSpinAngle
======================
*/
float	UI_MachinegunSpinAngle( playerInfo_t *pi ) {
	int		delta;
	float	angle;
	float	speed;
	int		torsoAnim;

	delta = dp_realtime - pi->barrelTime;
	if ( pi->barrelSpinning ) {
		angle = pi->barrelAngle + delta * SPIN_SPEED;
	} else {
		if ( delta > COAST_TIME ) {
			delta = COAST_TIME;
		}

		speed = 0.5 * ( SPIN_SPEED + (float)( COAST_TIME - delta ) / COAST_TIME );
		angle = pi->barrelAngle + delta * speed;
	}

	torsoAnim = pi->torsoAnim  & ~ANIM_TOGGLEBIT;
	if( torsoAnim == TORSO_ATTACK2 ) {
		torsoAnim = TORSO_ATTACK;
	}
	if ( pi->barrelSpinning == !(torsoAnim == TORSO_ATTACK) ) {
		pi->barrelTime = dp_realtime;
		pi->barrelAngle = AngleMod( angle );
		pi->barrelSpinning = !!(torsoAnim == TORSO_ATTACK);
	}

	return angle;
}


/*
===============
UI_AddCarWheel

Q3Rally: one positioned wheel; the 3D tyre and rim when they are there
(see CG_AddCarWheel), else the old flat-rim wheel.
===============
*/
static void UI_AddCarWheel( playerInfo_t *pi, refEntity_t *wheel, const vec3_t carForward, int caliper )
{
	refEntity_t parts[RALLY_WHEEL_PARTS];
	int i, n;

	n = Rally_WheelEntities( &pi->wheel3d, wheel, pi->wheelMins, pi->wheelMaxs, 0.0f, 0.0f, carForward, caliper, parts );
	if ( !n ) {
		trap_R_AddRefEntityToScene( wheel );
		return;
	}
	for ( i = 0; i < n; i++ ) {
		trap_R_AddRefEntityToScene( &parts[i] );
	}
}

/*
===============
UI_AddWheels

Adds the wheels to the car body.
===============
*/
// FIXME: could increase the speed by only looking for components that
// need to be drawn one time, when the model is loaded
static void UI_AddWheels( playerInfo_t *pi, refEntity_t *body, float angle )
{
	refEntity_t		wheel_fl, wheel_fr, wheel_rl, wheel_rr;
	refEntity_t		susp_cl, susp_cr;
//	refEntity_t		susp_fl, susp_fr;
	vec3_t			whlAngles;

	memset( &wheel_fl, 0, sizeof(wheel_fl) );
	memset( &wheel_fr, 0, sizeof(wheel_fr) );
	memset( &wheel_rl, 0, sizeof(wheel_rl) );
	memset( &wheel_rr, 0, sizeof(wheel_rr) );

	VectorClear(whlAngles);
	whlAngles[YAW] = angle;

	VectorCopy( body->lightingOrigin, wheel_fl.lightingOrigin );
	VectorCopy( body->lightingOrigin, wheel_fr.lightingOrigin );
	VectorCopy( body->lightingOrigin, wheel_rl.lightingOrigin );
	VectorCopy( body->lightingOrigin, wheel_rr.lightingOrigin );

	// front left wheel
	wheel_fl.hModel      = pi->wheelModel;
	if (UI_TagExists(body->hModel, "tag_wheelfl") && wheel_fl.hModel){
		whlAngles[ROLL] = 0;

		if( UI_TagExists( wheel_fl.hModel, "tag_polygonwheel" ) )
			wheel_fl.customSkin  = 0;
		else
			wheel_fl.customSkin  = pi->wheelSkin;
		wheel_fl.shadowPlane = body->shadowPlane;
		wheel_fl.renderfx    = body->renderfx;

		AnglesToAxis(whlAngles, wheel_fl.axis);
		UI_PositionRotatedEntityOnTag( &wheel_fl, body, body->hModel, "tag_wheelfl" );

		// move for suspension
//		if (cent->currentState.clientNum == cg.snap->ps.clientNum)
//			VectorMA(wheel_fl.origin, 8.2 - cg.snap->ps.legsTimer / 10.0f, body->axis[2], wheel_fl.origin);
		UI_AddCarWheel( pi, &wheel_fl, body->axis[0], RALLY_CALIPER_FRONT );

		// skids
//		if (!(cent->currentState.eFlags & EF_DEAD))
//			UI_SurfaceEffects(cent2, wheel_fl.origin, body->axis[2], 0);
	}

	// front right wheel
	wheel_fr.hModel      = pi->wheelModel;
	if (UI_TagExists(body->hModel, "tag_wheelfr") && wheel_fr.hModel){
		whlAngles[ROLL] = 0;

		if( UI_TagExists( wheel_fr.hModel, "tag_polygonwheel" ) )
			wheel_fr.customSkin  = 0;
		else
			wheel_fr.customSkin  = pi->wheelSkin;
		wheel_fr.shadowPlane = body->shadowPlane;
		wheel_fr.renderfx    = body->renderfx;

		AnglesToAxis(whlAngles, wheel_fr.axis);
		UI_PositionRotatedEntityOnTag( &wheel_fr, body, body->hModel, "tag_wheelfr" );
		
		// move for suspension
//		if (cent->currentState.clientNum == cg.snap->ps.clientNum)
//			VectorMA(wheel_fr.origin, 8.2 - cg.snap->ps.legsAnim / 10.0f, body->axis[2], wheel_fr.origin);
		UI_AddCarWheel( pi, &wheel_fr, body->axis[0], RALLY_CALIPER_FRONT );

		// skids
//		if (!(cent->currentState.eFlags & EF_DEAD))
//			CG_SurfaceEffects(cent2, wheel_fr.origin, body->axis[2], 1);
	}

	whlAngles[YAW] = 0;

	// rear left wheel
	wheel_rl.hModel      = pi->wheelModel;
	if (UI_TagExists(body->hModel, "tag_wheelrl") && wheel_rl.hModel){
		whlAngles[ROLL] = 0;

		if( UI_TagExists( wheel_rl.hModel, "tag_polygonwheel" ) )
			wheel_rl.customSkin  = 0;
		else
			wheel_rl.customSkin  = pi->wheelSkin;
		wheel_rl.shadowPlane = body->shadowPlane;
		wheel_rl.renderfx    = body->renderfx;

		AnglesToAxis(whlAngles, wheel_rl.axis);
		UI_PositionRotatedEntityOnTag( &wheel_rl, body, body->hModel, "tag_wheelrl" );

		// move for suspension
//		if (cent->currentState.clientNum == cg.snap->ps.clientNum)
//			VectorMA(wheel_rl.origin, 8.2 - cg.snap->ps.torsoTimer / 10.0f, body->axis[2], wheel_rl.origin);
		UI_AddCarWheel( pi, &wheel_rl, body->axis[0], RALLY_CALIPER_REAR );

		// skids
//		if (!(cent->currentState.eFlags & EF_DEAD))
//			CG_SurfaceEffects(cent2, wheel_rl.origin, body->axis[2], 2);
	}

	// rear right wheel
	wheel_rr.hModel      = pi->wheelModel;
	if (UI_TagExists(body->hModel, "tag_wheelrr") && wheel_rr.hModel){
		whlAngles[ROLL] = 0;

		if( UI_TagExists( wheel_rr.hModel, "tag_polygonwheel" ) )
			wheel_rr.customSkin  = 0;
		else
			wheel_rr.customSkin  = pi->wheelSkin;
		wheel_rr.shadowPlane = body->shadowPlane;
		wheel_rr.renderfx    = body->renderfx;
		AnglesToAxis(whlAngles, wheel_rr.axis);
		UI_PositionRotatedEntityOnTag( &wheel_rr, body, body->hModel, "tag_wheelrr" );

		// move for suspension
//		if (cent->currentState.clientNum == cg.snap->ps.clientNum)
//			VectorMA(wheel_rr.origin, 8.2 - cg.snap->ps.torsoAnim / 10.0f, body->axis[2], wheel_rr.origin);
		UI_AddCarWheel( pi, &wheel_rr, body->axis[0], RALLY_CALIPER_REAR );

		// skids
//		if (!(cent->currentState.eFlags & EF_DEAD))
//			CG_SurfaceEffects(cent2, wheel_rr.origin, body->axis[2], 3);
	}

	memset( &susp_cl, 0, sizeof(susp_cl) );
	memset( &susp_cr, 0, sizeof(susp_cr) );
//	memset( &susp_fl, 0, sizeof(susp_fl) );
//	memset( &susp_fr, 0, sizeof(susp_fr) );

	susp_cl.hModel      = pi->suspCModel;
	if (UI_TagExists(body->hModel, "tag_suspcl") && susp_cl.hModel){
		susp_cl.shadowPlane = body->shadowPlane;
		susp_cl.renderfx    = body->renderfx;

		VectorClear(whlAngles);
//		whlAngles[PITCH] = -180 / M_PI * atan2((8.2 - cg.snap->ps.legsTimer / 10.0f) - (8.2 - cg.snap->ps.torsoTimer / 10.0f), 2*WHEEL_FORWARD);
		AnglesToAxis(whlAngles, susp_cl.axis);
		UI_PositionRotatedEntityOnTag( &susp_cl, body, body->hModel, "tag_suspcl" );
		
//		if (cent->currentState.clientNum == cg.snap->ps.clientNum)
//			VectorMA(susp_cl.origin, ((8.2 - cg.snap->ps.legsTimer / 10.0f) + (8.2 - cg.snap->ps.torsoTimer / 10.0f))/2, body->axis[2], susp_cl.origin);
		trap_R_AddRefEntityToScene( &susp_cl );
	}

	susp_cr.hModel      = pi->suspCModel;
	if (UI_TagExists(body->hModel, "tag_suspcr") && susp_cr.hModel){
		susp_cr.shadowPlane = body->shadowPlane;
		susp_cr.renderfx    = body->renderfx;

		VectorClear(whlAngles);
//		whlAngles[PITCH] = -180 / M_PI * atan2((8.2 - cg.snap->ps.legsAnim / 10.0f) - (8.2 - cg.snap->ps.torsoAnim / 10.0f), 2*WHEEL_FORWARD);
		AnglesToAxis(whlAngles, susp_cr.axis);
		UI_PositionRotatedEntityOnTag( &susp_cr, body, body->hModel, "tag_suspcr" );
		
//		if (cent->currentState.clientNum == cg.snap->ps.clientNum)
//			VectorMA(susp_cl.origin, ((8.2 - cg.snap->ps.legsAnim / 10.0f) + (8.2 - cg.snap->ps.torsoAnim / 10.0f))/2, body->axis[2], susp_cl.origin);
		trap_R_AddRefEntityToScene( &susp_cr );
	}

/*
	if (CG_TagExists(body->hModel, "tag_suspfr")){
		susp_fr.hModel      = trap_R_RegisterModel("models/players/reaper/suspf.md3");
		susp_fr.customShader = trap_R_RegisterShader("models/players/reaper/parts_blue.tga");
		susp_fr.shadowPlane = body->shadowPlane;
		susp_fr.renderfx    = body->renderfx;

		CG_GetTagPosition(body, body->hModel, "tag_suspfr", susp_fr.origin);
		VectorSubtract(wheel_fr.origin, susp_fr.origin, delta);

		VectorClear(whlAngles);
		whlAngles[PITCH] = -180 / M_PI * atan2(8.2 - cg.snap->ps.legsAnim / 10.0f, -DotProduct(delta, body->axis[1]));
		AnglesToAxis(whlAngles, susp_fr.axis);
		CG_PositionRotatedEntityOnTag( &susp_fr, body, body->hModel, "tag_suspfr" );
		
		trap_R_AddRefEntityToScene( &susp_fr );
	}

	if (UI_TagExists(body->hModel, "tag_suspfl")){
		susp_fl.hModel      = trap_R_RegisterModel("models/players/reaper/suspf.md3");
		susp_fl.customShader = trap_R_RegisterShader("models/players/reaper/parts_blue.tga");
		susp_fl.shadowPlane = body->shadowPlane;
		susp_fl.renderfx    = body->renderfx;

		UI_GetTagPosition(body, body->hModel, "tag_suspfl", susp_fl.origin);
		VectorSubtract(wheel_fl.origin, susp_fl.origin, delta);

		VectorClear(whlAngles);
		whlAngles[PITCH] = 180 / M_PI * atan2(8.2 - cg.snap->ps.legsTimer / 10.0f, DotProduct(delta, body->axis[1]));
		AnglesToAxis(whlAngles, susp_fl.axis);
		UI_PositionRotatedEntityOnTag( &susp_fl, body, body->hModel, "tag_suspfl" );
		
		trap_R_AddRefEntityToScene( &susp_fl );
	}
*/
}
// END

/*
===============
UI_DrawPlayer
===============
*/
static void UI_DrawPlayerPreview( float x, float y, float w, float h, playerInfo_t *pi, int time, qboolean showroom ) {
	qboolean mainMenu = uis.mainMenu && !showroom;
	refdef_t		refdef;
// STONELANCE
	refEntity_t		body;
/*
	refEntity_t		legs;
	refEntity_t		torso;
*/
	refEntity_t		plate;
	refEntity_t		headlight;
	refEntity_t		backlight;
	refEntity_t		brakelight;
	refEntity_t		reverselight;

	char			filename[MAX_QPATH];
	vec3_t			angles;
	int				i;
// END
	refEntity_t		head;
	refEntity_t		gun;
	refEntity_t		barrel;
	refEntity_t		flash;
	vec3_t			origin;
	int				renderfx;
	vec3_t			mins = {-16, -16, -24};
	vec3_t			maxs = {16, 16, 32};
//	float			len;
	float			xx;

// STONELANCE
//	if ( !pi->legsModel || !pi->torsoModel || !pi->headModel || !pi->animations[0].numFrames ) {
//		return;
//	}

	/* The redesigned main menu owns its preview rotation.  Keep the active
	 * vehicle fixed between drags; other model previews retain the legacy
	 * spinView behaviour below. */
	if ( !mainMenu && !showroom ) {
		if (uis.spinView){
			deltaYaw = ((uis.cursorx - uis.cursorpx) / (uis.frametime / 1000.0f)) / 5.0f;
			deltaRoll = ((uis.cursory - uis.cursorpy) / (uis.frametime / 1000.0f)) / 10.0f;
		}

		yaw += deltaYaw * (uis.frametime / 1000.0f);
		roll += deltaRoll * (uis.frametime / 1000.0f);

		yaw = AngleNormalize360(yaw);
		roll = AngleNormalize180(roll);

		if (fabs(deltaYaw) > 60.0f)
			deltaYaw *= 0.99f;

		if (deltaRoll != 0.0f)
			deltaRoll *= 0.98f;

		if (roll != 0.00)
			roll *= 0.95f;

		pi->moveAngles[YAW] = yaw;
		pi->moveAngles[ROLL] = roll;
	}
// END

	dp_realtime = time;

	if ( pi->pendingWeapon != WP_NUM_WEAPONS && dp_realtime > pi->weaponTimer ) {
		pi->weapon = pi->pendingWeapon;
		pi->lastWeapon = pi->pendingWeapon;
		pi->pendingWeapon = WP_NUM_WEAPONS;
		pi->weaponTimer = 0;
		if( pi->currentWeapon != pi->weapon ) {
			trap_S_StartLocalSound( weaponChangeSound, CHAN_LOCAL );
		}

		// Q3 changes weapon model at end of TORSO_DROP animation
		// but Q3Rally doesn't use it so just change weapon now.
		UI_PlayerInfo_SetWeapon( pi, pi->weapon );
	}

	UI_AdjustFrom640( &x, &y, &w, &h );

	y -= jumpHeight;

	memset( &refdef, 0, sizeof( refdef ) );
// STONELANCE
	memset( &body, 0, sizeof(body) );
/*
	memset( &legs, 0, sizeof(legs) );
	memset( &torso, 0, sizeof(torso) );
*/
	memset( &plate, 0, sizeof(plate) );
	memset( &headlight, 0, sizeof(headlight) );
        memset( &backlight, 0, sizeof(backlight) );
	memset( &brakelight, 0, sizeof(brakelight) );
	memset( &reverselight, 0, sizeof(reverselight) );
// END
	memset( &head, 0, sizeof(head) );

	refdef.rdflags = RDF_NOWORLDMODEL;

	AxisClear( refdef.viewaxis );

// STONELANCE
	if (mainMenu){
		VectorClear(angles);
		angles[PITCH] = 20;
		AnglesToAxis(angles, refdef.viewaxis);
		refdef.vieworg[2] += 0;
	}
// END

	refdef.x = x;
	refdef.y = y;
	refdef.width = w;
	refdef.height = h;

// STONELANCE
	refdef.fov_x = 90;
	xx = refdef.width / tan( refdef.fov_x / 360 * M_PI );
//	refdef.fov_x = (int)((float)refdef.width / uis.xscale / 640.0f * 90.0f);
//	xx = refdef.width / uis.xscale / tan( refdef.fov_x / 360 * M_PI );
// END

	refdef.fov_y = atan2( refdef.height, xx );
	refdef.fov_y *= ( 360 / M_PI );

// STONELANCE
/*
	refdef.fov_x = (int)((float)refdef.width / uis.xscale / 640.0f * 90.0f);
	xx = refdef.width / uis.xscale / tan( refdef.fov_x / 360 * M_PI );
	refdef.fov_y = atan2( refdef.height / uis.yscale, xx );
 	refdef.fov_y *= ( 360 / M_PI );

	// calculate distance so the player nearly fills the box
	len = 0.7 * ( maxs[2] - mins[2] );		
	origin[0] = len / tan( DEG2RAD(refdef.fov_x) * 0.5 );
	origin[1] = 0.5 * ( mins[1] + maxs[1] );
	origin[2] = -0.5 * ( mins[2] + maxs[2] );
*/

	origin[0] = 0;
	origin[1] = 0.5 * ( mins[1] + maxs[1] );
	origin[2] = -0.5 * ( mins[2] + maxs[2] );

	if (mainMenu){
		origin[2] = 10;
	}

	{
		/* Keep the whole car inside the preview box at every angle.  The box
		 * can be much wider than tall, and a car pointing at the camera comes
		 * close and grows, so pull the camera back as far as the worst yaw
		 * needs.  Large boxes keep the classic distance of 96. */
		float	dist = 96.0f;

		if ( !mainMenu && pi->bodyModel ) {
			vec3_t	bmins, bmaxs;
			float	tx, ty, a, need;
			int		k, c;

			trap_R_ModelBounds( pi->bodyModel, bmins, bmaxs );
			bmins[1] -= 4.0f; bmaxs[1] += 4.0f;		/* wheels stick out a little */
			tx = tan( DEG2RAD( refdef.fov_x ) * 0.5f );
			ty = tan( DEG2RAD( refdef.fov_y ) * 0.5f );
			for ( k = 0; k < 24; k++ ) {
				a = DEG2RAD( k * 15.0f );
				for ( c = 0; c < 8; c++ ) {
					float cx = ( c & 1 ) ? bmaxs[0] : bmins[0];
					float cy = ( c & 2 ) ? bmaxs[1] : bmins[1];
					float cz = ( c & 4 ) ? bmaxs[2] : bmins[2];
					float px = cx * cos( a ) - cy * sin( a );
					float py = cx * sin( a ) + cy * cos( a );
					float pz = cz + origin[2];

					need = fabs( py ) * 1.05f / tx - px;
					if ( need > dist ) dist = need;
					need = fabs( pz ) * 1.05f / ty - px;
					if ( need > dist ) dist = need;
				}
			}
		}

		VectorMA(origin, dist, refdef.viewaxis[0], origin);
	}
// END

	refdef.time = dp_realtime;

	trap_R_ClearScene();

// STONELANCE
/*
	// get the rotation information
	UI_PlayerAngles( pi, legs.axis, torso.axis, head.axis );
	
	// get the animation state (after rotation, to allow feet shuffle)
	UI_PlayerAnimation( pi, &legs.oldframe, &legs.frame, &legs.backlerp,
		 &torso.oldframe, &torso.frame, &torso.backlerp );
*/
// END

	renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;

// STONELANCE
	body.hModel = pi->bodyModel;
	if( !body.hModel)
		return;
	body.customSkin = pi->bodySkin;

	VectorCopy( origin, body.origin );
	VectorCopy( origin, body.lightingOrigin );
	body.renderfx = renderfx;
	VectorCopy( body.origin, body.oldorigin );

	angles[YAW] = pi->moveAngles[YAW];
	angles[PITCH] = 0;
	angles[ROLL] = pi->moveAngles[ROLL];
	AnglesToAxis( angles, body.axis );

	trap_R_AddRefEntityToScene( &body );

	// add the car wheels
	UI_AddWheels(pi, &body, pi->wheelAngle);

/*
	//
	// add the legs
	//
	legs.hModel = pi->legsModel;
	legs.customSkin = pi->legsSkin;

	VectorCopy( origin, legs.origin );

	VectorCopy( origin, legs.lightingOrigin );
	legs.renderfx = renderfx;
	VectorCopy (legs.origin, legs.oldorigin);

	trap_R_AddRefEntityToScene( &legs );

	if (!legs.hModel) {
		return;
	}

	//
	// add the torso
	//
	torso.hModel = pi->torsoModel;
	if (!torso.hModel) {
		return;
	}

	torso.customSkin = pi->torsoSkin;

	VectorCopy( origin, torso.lightingOrigin );

	UI_PositionRotatedEntityOnTag( &torso, &legs, pi->legsModel, "tag_torso");

	torso.renderfx = renderfx;

	trap_R_AddRefEntityToScene( &torso );

	//
	// add the head
	//
	head.hModel = pi->headModel;
	if (!head.hModel) {
		return;
	}
	head.customSkin = pi->headSkin;

	VectorCopy( origin, head.lightingOrigin );

	UI_PositionRotatedEntityOnTag( &head, &torso, pi->torsoModel, "tag_head");

	head.renderfx = renderfx;

	trap_R_AddRefEntityToScene( &head );
*/

	//
	// add the head
	//

	if ( UI_TagExists(pi->bodyModel, "tag_head") ){
		head.hModel = pi->headModel;
		if (!head.hModel) {
			return;
		}
		head.customSkin = pi->headSkin;

		VectorCopy(pi->viewAngles, angles);
		AnglesToAxis(angles, head.axis);

		VectorCopy( origin, head.lightingOrigin );
		UI_PositionRotatedEntityOnTag( &head, &body, pi->bodyModel, "tag_head");
		head.renderfx = renderfx;

		// check for head tag, if no tag the length of delta should be 0
		trap_R_AddRefEntityToScene( &head );
	}

	//
	// add the license plate
	//
	// NOTE: UI has no in-game invisibility powerup state here; only tag/model availability is checked.
	if (UI_TagExists(pi->bodyModel, "tag_plate")){
		plate.frame = 0;
		plate.hModel = pi->plateModel;
		if (!plate.hModel) {
			return;
		}

		plate.customShader = pi->plateShader;

		VectorCopy( origin, plate.lightingOrigin );
		UI_PositionEntityOnTag( &plate, &body, pi->bodyModel, "tag_plate");
		plate.shadowPlane = body.shadowPlane;
		plate.renderfx = renderfx;

		trap_R_AddRefEntityToScene( &plate );
	}

	//
	// add the headlights
	//
        if (pi->headLights){
                headlight.hModel = uis.headLightGlow;
                if (!headlight.hModel) {
                        return;
                }

		VectorCopy( origin, headlight.lightingOrigin );
		headlight.renderfx = renderfx;

		for (i = 0; i < 4; i++){
			Com_sprintf(filename, sizeof(filename), "tag_hlite%d", i+1);
			if (!UI_TagExists(pi->bodyModel, filename)) continue;

			UI_PositionEntityOnTag( &headlight, &body, pi->bodyModel, filename);
			trap_R_AddRefEntityToScene( &headlight );
                }
        }

        //
        // add the backlights
        //
        if (pi->headLights){
                backlight.hModel = uis.brakeLightGlow;
                if (!backlight.hModel) {
                        return;
                }

                VectorCopy( origin, backlight.lightingOrigin );
                backlight.renderfx = renderfx;

                for (i = 0; i < 3; i++){
                        Com_sprintf(filename, sizeof(filename), "tag_blite%d", i+1);
                        if (!UI_TagExists(pi->bodyModel, filename)) continue;

                        UI_PositionEntityOnTag( &backlight, &body, pi->bodyModel, filename);
                        trap_R_AddRefEntityToScene( &backlight );
                }
        }

	//
	// add the brakelights
	//
	if (pi->brake){
		brakelight.hModel = uis.brakeLightGlow;
		if (!brakelight.hModel) {
			return;
		}

		VectorCopy( origin, brakelight.lightingOrigin );
		brakelight.renderfx = renderfx;

		for (i = 0; i < 3; i++){
			Com_sprintf(filename, sizeof(filename), "tag_blite%d", i+1);
			if (!UI_TagExists(pi->bodyModel, filename)) continue;

			UI_PositionEntityOnTag( &brakelight, &body, pi->bodyModel, filename);
			trap_R_AddRefEntityToScene( &brakelight );
		}
	}

	//
	// add the reverselights
	//
	if (pi->reverse){
		reverselight.hModel = uis.reverseLightGlow;
		if (!reverselight.hModel) {
			return;
		}

		VectorCopy( origin, reverselight.lightingOrigin );
		reverselight.renderfx = renderfx;

		for (i = 0; i < 2; i++){
			Com_sprintf(filename, sizeof(filename), "tag_rlite%d", i+1);
			if (!UI_TagExists(pi->bodyModel, filename)) continue;

			UI_PositionEntityOnTag( &reverselight, &body, pi->bodyModel, filename);
			trap_R_AddRefEntityToScene( &reverselight );
		}
	}

// END


	//
	// add the gun
	//
	if ( pi->currentWeapon != WP_NONE ) {
		memset( &gun, 0, sizeof(gun) );
		gun.hModel = pi->weaponModel;
		if( pi->currentWeapon == WP_RAILGUN ) {
			Byte4Copy( pi->c1RGBA, gun.shaderRGBA );
		}
		else {
			Byte4Copy( colorWhite, gun.shaderRGBA );
		}
		VectorCopy( origin, gun.lightingOrigin );
// STONELANCE
//		UI_PositionEntityOnTag( &gun, &torso, pi->torsoModel, "tag_weapon");
		UI_PositionEntityOnTag( &gun, &body, pi->bodyModel, "tag_weapon");
// END
		gun.renderfx = renderfx;
		trap_R_AddRefEntityToScene( &gun );
	}

	//
	// add the spinning barrel
	//
	/* Some weapons (notably the Chainsaw/Gauntlet) do not have a barrel
	 * submodel. Never submit an empty model handle to the renderer. */
	if ( pi->barrelModel &&
		( pi->realWeapon == WP_MACHINEGUN || pi->realWeapon == WP_GAUNTLET || pi->realWeapon == WP_BFG ) ) {
		vec3_t	angles;

		memset( &barrel, 0, sizeof(barrel) );
		VectorCopy( origin, barrel.lightingOrigin );
		barrel.renderfx = renderfx;

		barrel.hModel = pi->barrelModel;
		angles[YAW] = 0;
		angles[PITCH] = 0;
		angles[ROLL] = UI_MachinegunSpinAngle( pi );
		if( pi->realWeapon == WP_GAUNTLET || pi->realWeapon == WP_BFG ) {
			angles[PITCH] = angles[ROLL];
			angles[ROLL] = 0;
		}
		AnglesToAxis( angles, barrel.axis );

		UI_PositionRotatedEntityOnTag( &barrel, &gun, pi->weaponModel, "tag_barrel");

		trap_R_AddRefEntityToScene( &barrel );
	}

	//
	// add muzzle flash
	//
	if ( dp_realtime <= pi->muzzleFlashTime ) {
		if ( pi->flashModel ) {
			memset( &flash, 0, sizeof(flash) );
			flash.hModel = pi->flashModel;
			if( pi->currentWeapon == WP_RAILGUN ) {
				Byte4Copy( pi->c1RGBA, flash.shaderRGBA );
			}
			else {
				Byte4Copy( colorWhite, flash.shaderRGBA );
			}
			VectorCopy( origin, flash.lightingOrigin );
			UI_PositionEntityOnTag( &flash, &gun, pi->weaponModel, "tag_flash");
			flash.renderfx = renderfx;
			trap_R_AddRefEntityToScene( &flash );
		}

                // make a dlight for the flash
                if ( pi->flashDlightColor[0] || pi->flashDlightColor[1] || pi->flashDlightColor[2] ) {
                        trap_R_AddLightToScene( flash.origin, 200 + UI_RandomInt( 32 ), pi->flashDlightColor[0],
                                pi->flashDlightColor[1], pi->flashDlightColor[2] );
                }
	}

	//
	// add the chat icon
	//
	if ( pi->chat ) {
		UI_PlayerFloatSprite( pi, origin, trap_R_RegisterShaderNoMip( "sprites/balloon3" ) );
	}

	//
	// add an accent light
	//
	origin[0] -= 100;	// + = behind, - = in front
	origin[1] += 100;	// + = left, - = right
	origin[2] += 100;	// + = above, - = below
	trap_R_AddLightToScene( origin, 500, 1.0, 1.0, 1.0 );

	origin[0] -= 100;
	origin[1] -= 100;
	origin[2] -= 100;
	trap_R_AddLightToScene( origin, 500, 1.0, 0.0, 0.0 );

	trap_R_RenderScene( &refdef );
}


/*
==========================
UI_RegisterClientSkin
==========================
*/
// STONELANCE
//static qboolean UI_RegisterClientSkin( playerInfo_t *pi, const char *modelName, const char *skinName ) {
static qboolean	UI_RegisterClientSkin( playerInfo_t *pi, const char *modelName, const char *skinName, const char *rimName, const char *headName, const char *plateName ) {
// END
	char		filename[MAX_QPATH];

// STONELANCE
/*
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/lower_%s.skin", modelName, skinName );
	pi->legsSkin = trap_R_RegisterSkin( filename );

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/upper_%s.skin", modelName, skinName );
	pi->torsoSkin = trap_R_RegisterSkin( filename );

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/head_%s.skin", modelName, skinName );
	pi->headSkin = trap_R_RegisterSkin( filename );

	if ( !pi->legsSkin || !pi->torsoSkin || !pi->headSkin ) {
		return qfalse;
	}
*/

	Com_sprintf( filename, sizeof(filename), "models/players/%s/%s.skin", modelName, skinName );
	pi->bodySkin = trap_R_RegisterSkin( filename );
	if( !pi->bodySkin ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load car skin: %s\n", filename );

		// try loading default skin
		Com_sprintf( filename, sizeof(filename), "models/players/%s/%s.skin", modelName, DEFAULT_SKIN );
		pi->bodySkin = trap_R_RegisterSkin( filename );
		if( !pi->bodySkin ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default car skin: %s\n", filename );
			return qfalse;
		}
	}

	// load players icon
//	Com_sprintf( filename, sizeof(filename), "models/players/%s/icon_%s.tga", modelName, skinName );
//	pi->modelIcon = trap_R_RegisterShader( filename );

	// 3D rim: the rim string (rally_wheels.h); old rim names map to a design
	if ( !Rally_RegisterWheel( rimName, modelName, &pi->wheel3d ) ) {
		memset( &pi->wheel3d, 0, sizeof( pi->wheel3d ) );
	}

	// the flat rim skins (models/players/wheels) are gone since the 3D rims;
	// without a rim model the car's wheel.md3 is drawn with its own textures
	pi->wheelSkin = 0;
	if ( !pi->wheel3d.base ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: no 3D rim for: %s\n", rimName );
	}

	Com_sprintf( filename, sizeof(filename), "models/players/heads/%s.skin", headName );
	pi->headSkin = trap_R_RegisterSkin( filename );
	if( !pi->headSkin ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load head skin: %s\n", filename );

		// try loading default skin
		Com_sprintf( filename, sizeof(filename), "models/players/heads/%s.skin", DEFAULT_HEAD );
		pi->headSkin = trap_R_RegisterSkin( filename );
		if( !pi->headSkin ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default head skin: %s\n", filename );
			return qfalse;
		}
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/plates/%s", plateName );
	pi->plateShader = trap_R_RegisterShader( filename );
	if( !pi->plateShader ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load plate shader: %s\n", filename );
	}
// END

	return qtrue;
}


/*
======================
UI_ParseAnimationFile
======================
*/
#if 0
// STONELANCE
// static qboolean UI_ParseAnimationFile( const char *filename, playerInfo_t *pi ) {
static qboolean UI_ParseAnimationFile( playerInfo_t *pi, const char *filename ) {
// END
	char		*text_p, *prev;
	int			len;
	int			i;
	char		*token;
	float		fps;
	int			skip;
	char		text[20000];
	fileHandle_t	f;
//	animation_t *animations;
// STONELANCE
//	char		texturename[MAX_QPATH];

	// setup default incase this fails for some reason
	Q_strncpyz( pi->plateName, DEFAULT_PLATE, sizeof( pi->plateName ) );

	// FIXME: fix the plate loading
	return qfalse;

//	animations = pi->animations;

//	memset( animations, 0, sizeof( animation_t ) * MAX_ANIMATIONS );

//	pi->fixedlegs = qfalse;
//	pi->fixedtorso = qfalse;
// END

	// load the file
	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( len <= 0 ) {
		return qfalse;
	}
	if ( len >= ( sizeof( text ) - 1 ) ) {
		Com_Printf( "File %s too long\n", filename );
		return qfalse;
	}
	trap_FS_Read( text, len, f );
	text[len] = 0;
	trap_FS_FCloseFile( f );

	// parse the text
	text_p = text;
	skip = 0;	// quite the compiler warning

	// read optional parameters
	while ( 1 ) {
		prev = text_p;	// so we can unget
		token = COM_Parse( &text_p );
		if ( !token ) {
			break;
		}

// STONELANCE
/*
		if ( !Q_stricmp( token, "footsteps" ) ) {
			token = COM_Parse( &text_p );
			if ( !token ) {
				break;
			}
			continue;
		} else if ( !Q_stricmp( token, "headoffset" ) ) {
			for ( i = 0 ; i < 3 ; i++ ) {
				token = COM_Parse( &text_p );
				if ( !token ) {
					break;
				}
			}
			continue;
		} else if ( !Q_stricmp( token, "sex" ) ) {
			token = COM_Parse( &text_p );
			if ( !token ) {
				break;
			}
			continue;
		} else if ( !Q_stricmp( token, "fixedlegs" ) ) {
			pi->fixedlegs = qtrue;
			continue;
		} else if ( !Q_stricmp( token, "fixedtorso" ) ) {
			pi->fixedtorso = qtrue;
			continue;
		}

		// if it is a number, start parsing animations
		if ( token[0] >= '0' && token[0] <= '9' ) {
			text_p = prev;	// unget the token
			break;
		}
*/

/*
		if ( !Q_stricmp( token, "plate" ) ) {
			token = COM_Parse( &text_p );
			if ( !token[0] ) {
				break;
			}

//			Com_sprintf( texturename, sizeof( texturename ), "models/players/plates/player%d.tga", 0 );
			if ( !Q_stricmp( token, "usa" ) ){
				Q_strncpyz( pi->plateName, "plate_usa", sizeof( pi->plateName ) );
//				CreateLicensePlateImage(va("models/players/plates/%s_usa.tga", pi->plateSkinName), texturename, pi->name, 10);
			}
			else{
				Q_strncpyz( pi->plateName, "plate_eu", sizeof( pi->plateName ) );
//				CreateLicensePlateImage(va("models/players/plates/%s_eu.tga", pi->plateSkinName), texturename, pi->name, 20);
			}

			continue;
		}
		else
*/
		if ( !Q_stricmp( token, "oppositeRoll" ) ) {
			continue;
/*
			token = COM_Parse( &text_p );
			if ( !token[0] ) {
				pi->oppositeRoll = qfalse;
				break;
			}
			pi->oppositeRoll = atoi( token );
*/
		}
		else
// END
		Com_Printf( "unknown token '%s' is %s\n", token, filename );
	}

// STONELANCE
/*
	// read information for each frame
	for ( i = 0 ; i < MAX_ANIMATIONS ; i++ ) {

		token = COM_Parse( &text_p );
		if ( !token[0] ) {
			if( i >= TORSO_GETFLAG && i <= TORSO_NEGATIVE ) {
				animations[i].firstFrame = animations[TORSO_GESTURE].firstFrame;
				animations[i].frameLerp = animations[TORSO_GESTURE].frameLerp;
				animations[i].initialLerp = animations[TORSO_GESTURE].initialLerp;
				animations[i].loopFrames = animations[TORSO_GESTURE].loopFrames;
				animations[i].numFrames = animations[TORSO_GESTURE].numFrames;
				animations[i].reversed = qfalse;
				animations[i].flipflop = qfalse;
				continue;
			}
			break;
		}
		animations[i].firstFrame = atoi( token );
		// leg only frames are adjusted to not count the upper body only frames
		if ( i == LEGS_WALKCR ) {
			skip = animations[LEGS_WALKCR].firstFrame - animations[TORSO_GESTURE].firstFrame;
		}
		if ( i >= LEGS_WALKCR && i<TORSO_GETFLAG) {
			animations[i].firstFrame -= skip;
		}

		token = COM_Parse( &text_p );
		if ( !token[0] ) {
			break;
		}
		animations[i].numFrames = atoi( token );

		animations[i].reversed = qfalse;
		animations[i].flipflop = qfalse;
		// if numFrames is negative the animation is reversed
		if (animations[i].numFrames < 0) {
			animations[i].numFrames = -animations[i].numFrames;
			animations[i].reversed = qtrue;
		}

		token = COM_Parse( &text_p );
		if ( !token[0] ) {
			break;
		}
		animations[i].loopFrames = atoi( token );

		token = COM_Parse( &text_p );
		if ( !token[0] ) {
			break;
		}
		fps = atof( token );
		if ( fps == 0 ) {
			fps = 1;
		}
		animations[i].frameLerp = 1000 / fps;
		animations[i].initialLerp = 1000 / fps;
	}

	if ( i != MAX_ANIMATIONS ) {
		Com_Printf( "Error parsing animation file: %s\n", filename );
		return qfalse;
	}
*/
// END

	return qtrue;
}
#endif


/*
==========================
UI_RegisterClientModelname
==========================
*/
// STONELANCE
// qboolean UI_RegisterClientModelname( playerInfo_t *pi, const char *modelSkinName ) {
qboolean UI_RegisterClientModelname( playerInfo_t *pi,  const char *modelSkinName, const char *rimName, const char *headName, const char *plateName ) {
// END
	char		modelName[MAX_QPATH];
	char		skinName[MAX_QPATH];
	char		filename[MAX_QPATH];
	char		*slash;

// STONELANCE
//	pi->torsoModel = 0;
//	pi->headModel = 0;
// END

	if ( !modelSkinName[0] ) {
		return qfalse;
	}
	Q_strncpyz( modelName, modelSkinName, sizeof( modelName ) );

	slash = strchr( modelName, '/' );
	if ( !slash ) {
		// modelName did not include a skin name
// STONELANCE
//		Q_strncpyz( skinName, "default", sizeof( skinName ) );
		Q_strncpyz( skinName, DEFAULT_SKIN, sizeof( skinName ) );
// END
	} else {
		Q_strncpyz( skinName, slash + 1, sizeof( skinName ) );
		// truncate modelName
		*slash = 0;
	}

// STONELANCE
/*7
	// load cmodels before models so filecache works

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/lower.md3", modelName );
	pi->legsModel = trap_R_RegisterModel( filename );
	if ( !pi->legsModel ) {
		Com_Printf( "Failed to load model file %s\n", filename );
		return qfalse;
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/upper.md3", modelName );
	pi->torsoModel = trap_R_RegisterModel( filename );
	if ( !pi->torsoModel ) {
		Com_Printf( "Failed to load model file %s\n", filename );
		return qfalse;
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/head.md3", modelName );
	pi->headModel = trap_R_RegisterModel( filename );
	if ( !pi->headModel ) {
		Com_Printf( "Failed to load model file %s\n", filename );
		return qfalse;
	}

	// if any skins failed to load, fall back to default
	if ( !UI_RegisterClientSkin( pi, modelName, skinName ) ) {
		if ( !UI_RegisterClientSkin( pi, modelName, "default" ) ) {
			Com_Printf( "Failed to load skin file: %s : %s\n", modelName, skinName );
			return qfalse;
		}
	}
// END

	// load the animations
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/animation.cfg", modelName );
// STONELANCE
//	if ( !UI_ParseAnimationFile( filename, pi ) ) {
	if ( !UI_ParseAnimationFile( pi, filename ) ) {
// END
		Com_Printf( "Failed to load animation file %s\n", filename );
// STONELANCE
//		return qfalse;
// END
	}

// STONELANCE
	*/

	// load cmodels before models so filecache works
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/body.md3", modelName );
	pi->bodyModel = trap_R_RegisterModel( filename );
	if ( !pi->bodyModel ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Could not load car body model: %s\n", filename);
		return qfalse;
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/wheel.md3", modelName );
	pi->wheelModel = trap_R_RegisterModel( filename );
	if ( !pi->wheelModel ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Could not load wheel model: %s\n", filename);

		// use default wheel model
		Com_sprintf( filename, sizeof(filename), "models/players/%s/wheel.md3", DEFAULT_MODEL );
		pi->wheelModel = trap_R_RegisterModel( filename );
		if( !pi->wheelModel ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default wheel model: %s\n", filename );
			return qfalse;
		}
	}
	trap_R_ModelBounds( pi->wheelModel, pi->wheelMins, pi->wheelMaxs );

	Com_sprintf( filename, sizeof( filename ), "models/players/heads/%s.md3", headName );
	pi->headModel = trap_R_RegisterModel( filename );
	if ( !pi->headModel ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load head model: %s\n", filename );

		// use default wheel model
		Com_sprintf( filename, sizeof(filename), "models/players/heads/%s.md3", DEFAULT_HEAD );
		pi->headModel = trap_R_RegisterModel( filename );
		if( !pi->headModel ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default head model: %s\n", filename );
			return qfalse;
		}
	}

	// figure out plate model
//	Com_sprintf( filename, sizeof( filename ), "models/players/plates/player%d.tga", ci->clientNum );
	if ( !Q_stricmpn( plateName, "usa_", 4 )
		|| !Q_stricmpn( plateName, "uibot", 5 )
		|| !Q_stricmpn( plateName, "player", 6 ) ){
		Q_strncpyz( pi->plateName, "plate_usa", sizeof( pi->plateName ) );
		if ( !Q_stricmpn( plateName, "uibot", 5 ) ) {
			Com_Printf( "RIVALS: Detected generated bot plate '%s' -> pi->plateName '%s'\n", plateName, pi->plateName );
		}
		if ( !Q_stricmpn( plateName, "player", 6 ) ) {
			Com_Printf( "RIVALS: Detected generated player-style plate '%s' -> pi->plateName '%s'\n", plateName, pi->plateName );
		}
//		CreateLicensePlateImage(va("models/players/plates/%s.tga", ci->plateSkinName), filename, ci->name, 10);
	}
	else{
		Q_strncpyz( pi->plateName, "plate_eu", sizeof( pi->plateName ) );
//		CreateLicensePlateImage(va("models/players/plates/%s.tga", ci->plateSkinName), filename, ci->name, 20);
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/plates/%s.md3", pi->plateName );
	pi->plateModel = trap_R_RegisterModel( filename );
	if ( !pi->plateModel ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load license plate model: %s\n", filename );

		// use plate_eu model
		Com_sprintf( filename, sizeof(filename), "models/players/plates/%s.md3", DEFAULT_PLATE );
		pi->plateModel = trap_R_RegisterModel( filename );
		if( !pi->plateModel ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default license plate model: %s\n", filename );
			return qfalse;
		}
	}

	// load center suspension
	if (pi->bodyModel && (UI_TagExists(pi->bodyModel, "tag_suspcl") || UI_TagExists(pi->bodyModel, "tag_suspcr"))){
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/suspc.md3", modelName );
		pi->suspCModel = trap_R_RegisterModel( filename );
		if ( !pi->suspCModel ) {
			Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load center suspension model: %s\n", filename );
//			return qfalse;
		}
	}

	// if any skins failed to load, return failure
	if ( !UI_RegisterClientSkin( pi, modelName, skinName, rimName, headName, plateName ) ) {
		Com_Printf( S_COLOR_RED "Q3R Error: Failed to load skin files: %s : %s : %s : %s\n", modelName, skinName, rimName, headName );
		return qfalse;
	}
// END

	return qtrue;
}


/*
===============
UI_PlayerInfo_SetModel
===============
*/
// STONELANCE
// void UI_PlayerInfo_SetModel( playerInfo_t *pi, const char *model ) {
void UI_DrawPlayer( float x, float y, float w, float h, playerInfo_t *pi, int time ) {
	UI_DrawPlayerPreview( x, y, w, h, pi, time, qfalse );
}

void UI_DrawShowroomPlayer( float x, float y, float w, float h, playerInfo_t *pi, int time ) {
	UI_DrawPlayerPreview( x, y, w, h, pi, time, qtrue );
}

static void UI_DisplayVehicleBounds( const playerInfo_t *pi, vec3_t mins, vec3_t maxs ) {
	static const char *wheelTags[4] = { "tag_wheelfl", "tag_wheelfr", "tag_wheelrl", "tag_wheelrr" };
	orientation_t tag;
	vec3_t wmins, wmaxs, corner, point;
	int i, c, j;

	/* bounds of what the export holds: the body and the wheels on their tags */
	trap_R_ModelBounds( pi->bodyModel, mins, maxs );
	if ( pi->wheelModel ) {
		trap_R_ModelBounds( pi->wheelModel, wmins, wmaxs );
		for ( i = 0; i < 4; i++ ) {
			if ( !UI_TagExists( pi->bodyModel, (char *)wheelTags[i] ) ) continue;
			trap_CM_LerpTag( &tag, pi->bodyModel, 0, 0, 1.0f, wheelTags[i] );
			for ( c = 0; c < 8; c++ ) {
				corner[0] = ( c & 1 ) ? wmaxs[0] : wmins[0];
				corner[1] = ( c & 2 ) ? wmaxs[1] : wmins[1];
				corner[2] = ( c & 4 ) ? wmaxs[2] : wmins[2];
				VectorCopy( tag.origin, point );
				for ( j = 0; j < 3; j++ ) VectorMA( point, corner[j], tag.axis[j], point );
				AddPointToBounds( point, mins, maxs );
			}
		}
	}
}

static void UI_AddDisplayVehicle( playerInfo_t *pi, const vec3_t origin, const vec3_t angles ) {
	refEntity_t body;

	memset( &body, 0, sizeof( body ) );
	body.hModel = pi->bodyModel;
	body.customSkin = pi->bodySkin;
	body.renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;
	VectorCopy( origin, body.origin );
	VectorCopy( origin, body.lightingOrigin );
	AnglesToAxis( angles, body.axis );
	trap_R_AddRefEntityToScene( &body );
	UI_AddWheels( pi, &body, 0.0f );

	/* the driver's helmet (the garage's Driver choice), seen in open cars */
	if ( pi->headModel && UI_TagExists( pi->bodyModel, "tag_head" ) ) {
		refEntity_t head;

		memset( &head, 0, sizeof( head ) );
		head.hModel = pi->headModel;
		head.customSkin = pi->headSkin;
		head.renderfx = body.renderfx;
		AxisCopy( axisDefault, head.axis );
		VectorCopy( origin, head.lightingOrigin );
		UI_PositionRotatedEntityOnTag( &head, &body, pi->bodyModel, "tag_head" );
		trap_R_AddRefEntityToScene( &head );
	}
}

/*
==========================
UI_DrawVehicleWebView

The active vehicle the way the WebUI's three.js showroom frames it
(engine/webui/vehicleShowroom.ts, opened with yaw 135 and distance 2.6):
the bounding sphere of body and wheels, a 36 degree vertical field of view,
the camera at yaw (135 for the WebUI's opening view), elevationDegrees (18)
and distanceRadii (2.6) around its center. The driver's helmet is drawn (the
garage lets you choose it, and it shows in open cars), no plate. x, y, w, h
are screen pixels.
==========================
*/
static qboolean UI_BuildVehicleView( refdef_t *view, float x, float y, float w, float h,
                                    const playerInfo_t *pi, float yaw, float elevationDegrees,
                                    float distanceRadii, vec3_t center, float *radius ) {
	vec3_t mins, maxs, offset, point;
	float distance, azimuth, elevation;

	if ( !pi->bodyModel || w < 1.0f || h < 1.0f ) {
		return qfalse;
	}

	UI_DisplayVehicleBounds( pi, mins, maxs );
	VectorAdd( mins, maxs, center );
	VectorScale( center, 0.5f, center );
	VectorSubtract( maxs, mins, offset );
	*radius = VectorLength( offset ) * 0.5f;
	if ( *radius < 1.0f ) *radius = 1.0f;
	/* aim a little below the middle: the turntable under the car stays in view */
	center[2] -= 0.12f * *radius;

	/* three.js: azimuth (yaw - 180) in the glTF xz plane, glTF (x, y, z) = Quake (x, z, -y) */
	azimuth = DEG2RAD( yaw - 180.0f );
	elevation = DEG2RAD( elevationDegrees );
	distance = *radius * distanceRadii;
	offset[0] = cos( azimuth ) * cos( elevation ) * distance;
	offset[1] = -sin( azimuth ) * cos( elevation ) * distance;
	offset[2] = sin( elevation ) * distance;

	memset( view, 0, sizeof( *view ) );
	view->rdflags = RDF_NOWORLDMODEL;
	VectorAdd( center, offset, view->vieworg );
	VectorScale( offset, -1.0f, view->viewaxis[0] );
	VectorNormalize( view->viewaxis[0] );
	VectorSet( point, 0, 0, 1 );
	CrossProduct( point, view->viewaxis[0], view->viewaxis[1] );
	VectorNormalize( view->viewaxis[1] );
	CrossProduct( view->viewaxis[0], view->viewaxis[1], view->viewaxis[2] );

	view->x = (int)x;
	view->y = (int)y;
	view->width = (int)( x + w ) - view->x;
	view->height = (int)( y + h ) - view->y;
	view->fov_y = 36.0f;
	view->fov_x = 2.0f * atan2( tan( DEG2RAD( 18.0f ) ) * view->width, view->height ) * ( 180.0f / M_PI );
	return view->width > 0 && view->height > 0;
}

qboolean UI_PickVehicleView( float x, float y, float w, float h, const playerInfo_t *pi,
                             float yaw, float elevation, float distance, float mouseX, float mouseY,
                             paintshopPick_t *pick ) {
	refdef_t view;
	vec3_t center;
	float radius, right, up;

	if ( !UI_BuildVehicleView( &view, x, y, w, h, pi, yaw, elevation, distance, center, &radius ) ) return qfalse;
	right = ( 1.0f - 2.0f * ( mouseX - view.x ) / view.width ) * tan( DEG2RAD( view.fov_x ) * 0.5f );
	up = ( 1.0f - 2.0f * ( mouseY - view.y ) / view.height ) * tan( DEG2RAD( view.fov_y ) * 0.5f );
	VectorCopy( view.vieworg, pick->origin );
	VectorMA( view.viewaxis[0], right, view.viewaxis[1], pick->direction );
	VectorMA( pick->direction, up, view.viewaxis[2], pick->direction );
	return qtrue;
}

/* the other way round: where a point of the car (model space) is on the
 * screen; eye (optional) gets the camera position */
qboolean UI_ProjectVehicleView( float x, float y, float w, float h, const playerInfo_t *pi,
                                float yaw, float elevation, float distance, const float *point,
                                float *screenX, float *screenY, float *eye ) {
	refdef_t view;
	vec3_t center, delta;
	float radius, depth;

	if ( !UI_BuildVehicleView( &view, x, y, w, h, pi, yaw, elevation, distance, center, &radius ) ) return qfalse;
	if ( eye ) VectorCopy( view.vieworg, eye );
	VectorSubtract( point, view.vieworg, delta );
	depth = DotProduct( delta, view.viewaxis[0] );
	if ( depth < 0.1f ) return qfalse;
	*screenX = view.x + view.width * 0.5f * ( 1.0f - DotProduct( delta, view.viewaxis[1] ) / depth / tan( DEG2RAD( view.fov_x ) * 0.5f ) );
	*screenY = view.y + view.height * 0.5f * ( 1.0f - DotProduct( delta, view.viewaxis[2] ) / depth / tan( DEG2RAD( view.fov_y ) * 0.5f ) );
	return qtrue;
}

/* -------------------------------------------------------------------------
   The rooms' floors: quads with the room shaders (scripts/q3r_garage_rooms.shader)
   ------------------------------------------------------------------------- */

/* center +- a +- b, the texture from (s0, t0) at center - a - b to (s1, t1) */
static void UI_RoomQuad( qhandle_t shader, const vec3_t center, const vec3_t a, const vec3_t b,
                        float s0, float t0, float s1, float t1, const byte color[4] ) {
	static const float corner[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
	polyVert_t verts[4];
	int i;

	for ( i = 0; i < 4; i++ ) {
		VectorMA( center, corner[i][0], a, verts[i].xyz );
		VectorMA( verts[i].xyz, corner[i][1], b, verts[i].xyz );
		verts[i].st[0] = corner[i][0] < 0 ? s0 : s1;
		verts[i].st[1] = corner[i][1] < 0 ? t0 : t1;
		memcpy( verts[i].modulate, color, sizeof( verts[i].modulate ) );
	}
	trap_R_AddPolyToScene( shader, 4, verts );
}

/* a flat quad on the floor, half sizes along x and y, turned by yaw degrees */
static void UI_FloorQuad( qhandle_t shader, float x, float y, float z, float halfX, float halfY, float yaw, const byte color[4] ) {
	vec3_t center, a, b;
	float c = cos( DEG2RAD( yaw ) ), s = sin( DEG2RAD( yaw ) );

	VectorSet( center, x, y, z );
	VectorSet( a, c * halfX, s * halfX, 0 );
	VectorSet( b, -s * halfY, c * halfY, 0 );
	UI_RoomQuad( shader, center, a, b, 0, 0, 1, 1, color );
}

/* a quad with a color at each corner */
static void UI_Poly4( qhandle_t shader, const vec3_t p0, const vec3_t p1, const vec3_t p2, const vec3_t p3,
                      const byte *c0, const byte *c1, const byte *c2, const byte *c3 ) {
	const float *p[4];
	const byte *c[4];
	polyVert_t verts[4];
	int i;

	p[0] = p0; p[1] = p1; p[2] = p2; p[3] = p3;
	c[0] = c0; c[1] = c1; c[2] = c2; c[3] = c3;
	for ( i = 0; i < 4; i++ ) {
		VectorCopy( p[i], verts[i].xyz );
		verts[i].st[0] = i == 1 || i == 2;
		verts[i].st[1] = i >= 2;
		memcpy( verts[i].modulate, c[i], 4 );
	}
	trap_R_AddPolyToScene( shader, 4, verts );
}

/* a rectangle on the inside of a booth wall: along the wall from a to b
 * (offsets from its middle), from z0 to z1, d in front of it */
static void UI_WallPanel( qhandle_t shader, const vec3_t middle, const vec3_t along, const vec3_t inward,
                          float a, float b, float z0, float z1, float d, const byte *bottom, const byte *top ) {
	vec3_t p[4];
	VectorMA( middle, a, along, p[0] );
	VectorMA( middle, b, along, p[1] );
	VectorCopy( p[1], p[2] );
	VectorCopy( p[0], p[3] );
	p[0][2] = p[1][2] = z0;
	p[2][2] = p[3][2] = z1;
	VectorMA( p[0], d, inward, p[0] );
	VectorMA( p[1], d, inward, p[1] );
	VectorMA( p[2], d, inward, p[2] );
	VectorMA( p[3], d, inward, p[3] );
	UI_Poly4( shader, p[0], p[1], p[2], p[3], bottom, bottom, top, top );
}

/* the paint booth around the car: grey walls lighter towards the top, tall
 * light panels with their glow, filter grilles at the bottom, a ceiling
 * with light panels; half is the booth's half width, height its height */
static void UI_AddBooth( float cx, float cy, float z, float half, float height ) {
	static const byte wallLow[4] = { 52, 55, 58, 255 }, wallHigh[4] = { 92, 96, 101, 255 };
	static const byte grille[4] = { 30, 31, 33, 255 }, slat[4] = { 60, 63, 66, 255 };
	static const byte panel[4] = { 236, 241, 246, 255 }, frame[4] = { 120, 124, 128, 255 };
	static const byte ceiling[4] = { 44, 46, 49, 255 }, glowColor[4] = { 70, 74, 80, 255 };
	qhandle_t wall = trap_R_RegisterShader( "menu/ui/room_wall" );
	qhandle_t glow = trap_R_RegisterShader( "menu/ui/room_glow" );
	int k, i;

	for ( k = 0; k < 4; k++ ) {
		float angle = k * M_PI * 0.5f;
		vec3_t middle, along, inward, up = { 0, 0, 1 }, spot;
		VectorSet( middle, cx + cos( angle ) * half, cy + sin( angle ) * half, z );
		VectorSet( along, -sin( angle ), cos( angle ), 0 );
		VectorSet( inward, -cos( angle ), -sin( angle ), 0 );
		UI_WallPanel( wall, middle, along, inward, -half, half, z, z + height, 0, wallLow, wallHigh );
		/* the filter grille along the floor */
		UI_WallPanel( wall, middle, along, inward, -half, half, z, z + 0.12f * height, 0.2f, grille, grille );
		for ( i = 1; i < 4; i++ ) {
			float slatZ = z + i * 0.03f * height;
			UI_WallPanel( wall, middle, along, inward, -half, half, slatZ, slatZ + 0.006f * height, 0.3f, slat, slat );
		}
		/* three tall light panels in their frames, and their glow */
		for ( i = -1; i <= 1; i++ ) {
			float at = i * 0.6f * half, w = 0.07f * half;
			UI_WallPanel( wall, middle, along, inward, at - w - 1.0f, at + w + 1.0f, z + 0.2f * height - 1.0f,
			              z + 0.8f * height + 1.0f, 0.4f, frame, frame );
			UI_WallPanel( wall, middle, along, inward, at - w, at + w, z + 0.2f * height, z + 0.8f * height, 0.6f, panel, panel );
			VectorMA( middle, at, along, spot );
			VectorMA( spot, 1.0f, inward, spot );
			spot[2] = z + 0.5f * height;
			{
				vec3_t a, b;
				VectorScale( along, 0.32f * half, a );
				VectorScale( up, 0.5f * height, b );
				UI_RoomQuad( glow, spot, a, b, 0, 0, 1, 1, glowColor );
			}
		}
	}
	{
		/* the ceiling and its four light panels, facing down */
		vec3_t p[4];
		VectorSet( p[0], cx - half, cy - half, z + height );
		VectorSet( p[1], cx - half, cy + half, z + height );
		VectorSet( p[2], cx + half, cy + half, z + height );
		VectorSet( p[3], cx + half, cy - half, z + height );
		UI_Poly4( wall, p[3], p[2], p[1], p[0], ceiling, ceiling, ceiling, ceiling );
		for ( k = 0; k < 4; k++ ) {
			float px = cx + ( k & 1 ? 0.45f : -0.45f ) * half, py = cy + ( k & 2 ? 0.45f : -0.45f ) * half;
			float sx = 0.3f * half, sy = 0.16f * half, pz = z + height - 0.5f;
			VectorSet( p[0], px - sx, py - sy, pz );
			VectorSet( p[1], px - sx, py + sy, pz );
			VectorSet( p[2], px + sx, py + sy, pz );
			VectorSet( p[3], px + sx, py - sy, pz );
			UI_Poly4( wall, p[3], p[2], p[1], p[0], panel, panel, panel, panel );
		}
	}
}

/* the booth's grate: a grid of quads whose outer corners fade out */
static void UI_FloorGrate( float x, float y, float z, float half, float tile, float fade ) {
	enum { CELLS = 6 };
	qhandle_t shader = trap_R_RegisterShader( "menu/ui/room_grate" );
	polyVert_t verts[4];
	int i, j, k;

	for ( i = 0; i < CELLS; i++ ) {
		for ( j = 0; j < CELLS; j++ ) {
			for ( k = 0; k < 4; k++ ) {
				int gi = i + ( k == 1 || k == 2 ), gj = j + ( k >= 2 );
				float u = 2.0f * gi / CELLS - 1.0f, v = 2.0f * gj / CELLS - 1.0f;
				/* a negative fade: the whole floor (the booth's), no fading edge */
				float r = sqrt( u * u + v * v ), alpha = fade < 0.0f ? -fade : Com_Clamp( 0.0f, 1.0f, 1.1f - 1.3f * r ) * fade;
				VectorSet( verts[k].xyz, x + u * half, y + v * half, z );
				verts[k].st[0] = u * half / tile;
				verts[k].st[1] = v * half / tile;
				verts[k].modulate[0] = verts[k].modulate[1] = verts[k].modulate[2] = 255;
				verts[k].modulate[3] = (byte)( 255.0f * alpha );
			}
			trap_R_AddPolyToScene( shader, 4, verts );
		}
	}
}

static byte UI_RoomAlpha( float alpha ) {
	return (byte)( 255.0f * Com_Clamp( 0.0f, 1.0f, alpha ) );
}

typedef struct {
	const char *discShader;
	const char *particleShader;
	int particleCount;
	float fallSpeed;
	float wind;
	float particleSize;
	int particleColor[3];  /* keep the QVM initializer in the 32-bit data segment */
	vec3_t keyLight;
} showroomSeasonArt_t;

static const showroomSeasonArt_t showroomSeasonArt[SHOWROOM_SEASON_COUNT] = {
	{ NULL, NULL, 0, 0, 0, 0, { 255, 255, 255 }, { 1.00f, 0.95f, 0.90f } },
	{ "menu/ui/winter_disc", "menu/ui/winter_flake", 360, 0.19f, 0.22f, 0.80f,
	  { 222, 237, 255 }, { 0.82f, 0.95f, 1.00f } },
	{ "menu/ui/spring_disc", "menu/ui/spring_petal", 196, 0.13f, 0.52f, 1.70f,
	  { 255, 238, 246 }, { 0.89f, 1.00f, 0.86f } },
	{ "menu/ui/summer_disc", "menu/ui/summer_mote", 200, 0.072f, 0.83f, 1.15f,
	  { 255, 222, 139 }, { 1.00f, 0.86f, 0.59f } },
	{ "menu/ui/autumn_disc", "menu/ui/autumn_leaf", 174, 0.17f, 0.78f, 2.45f,
	  { 255, 241, 220 }, { 1.00f, 0.73f, 0.54f } }
};

/* Frames 0 and 1 of the exterior cap describe loose powder and deep snow. */
static void UI_AddSnowCover( qhandle_t model, float snow ) {
	refEntity_t coat;

	if ( !model ) return;
	memset( &coat, 0, sizeof( coat ) );
	coat.hModel = model;
	coat.frame = 1;
	coat.backlerp = 1.0f - snow * snow;
	coat.renderfx = RF_NOSHADOW;
	coat.customShader = trap_R_RegisterShader( "menu/ui/winter_powder" );
	if ( !coat.customShader ) return;
	AxisClear( coat.axis );
	coat.shaderRGBA[0] = coat.shaderRGBA[1] = coat.shaderRGBA[2] = 255;
	coat.shaderRGBA[3] = UI_RoomAlpha( snow );
	trap_R_AddRefEntityToScene( &coat );
}

/* Repeatable trajectories in model space. The car occludes the particles
 * as the camera moves. */
static void UI_AddShowroomParticles( const refdef_t *view, const vec3_t center, float radius,
                                     const vec3_t mins, const vec3_t maxs, showroomSeason_t season ) {
	const showroomSeasonArt_t *art = &showroomSeasonArt[season];
	refEntity_t particle;
	qboolean tumbles = season == SHOWROOM_SPRING || season == SHOWROOM_AUTUMN;
	int i, seed = 193;
	float seconds = view->time * 0.001f;
	float halfHeight = tan( DEG2RAD( view->fov_y ) * 0.5f );
	float halfWidth = halfHeight * view->width / view->height;

	if ( !art->particleShader ) return;
	memset( &particle, 0, sizeof( particle ) );
	particle.reType = RT_SPRITE;
	particle.customShader = trap_R_RegisterShader( art->particleShader );
	if ( !particle.customShader ) return;
	VectorSet( particle.shaderRGBA, art->particleColor[0], art->particleColor[1], art->particleColor[2] );
	for ( i = 0; i < art->particleCount; i++ ) {
		float x = Q_crandom( &seed ) * 1.65f;
		float y = Q_crandom( &seed ) * 1.65f;
		float speed = art->fallSpeed * (0.63f + 0.74f * Q_random( &seed ));
		float h = Q_random( &seed ) + seconds * speed;
		float size = Q_random( &seed );
		float phase = seconds * (1.0f + speed * 4) + i;
		vec3_t delta;
		float depth, fade, sway = tumbles ? 0.14f : 0.05f;
		h -= (int)h;
		particle.origin[0] = center[0] + radius * (x + art->wind * (h - 0.5f) + sway * sin( phase ));
		particle.origin[1] = center[1] + radius * (y + 0.8f * sway * cos( phase ));
		particle.origin[2] = mins[2] + radius * 2.25f * (1 - h);
		if ( season == SHOWROOM_SUMMER ) {
			particle.origin[2] = mins[2] + radius * (0.18f + 1.6f * h + 0.08f * sin( phase ));
		}
		particle.rotation = tumbles ? 75.0f * phase : 0;
		particle.radius = radius * art->particleSize * (0.008f + size * size * 0.017f);
		/* Keep particles out of the cabin, including open cars. */
		if ( particle.origin[2] < maxs[2] + particle.radius &&
		     particle.origin[0] + particle.radius > mins[0] && particle.origin[0] - particle.radius < maxs[0] &&
		     particle.origin[1] + particle.radius > mins[1] && particle.origin[1] - particle.radius < maxs[1] ) continue;
		/* Soften the edges of the embedded view and skip off-screen particles. */
		VectorSubtract( particle.origin, view->vieworg, delta );
		depth = DotProduct( delta, view->viewaxis[0] );
		if ( depth <= radius * 0.4f ) continue;
		fade = Com_Clamp( 0, 1, depth / radius - 0.4f );
		/* flakes right in front of the lens read as dust on it */
		if ( season == SHOWROOM_WINTER ) fade *= Com_Clamp( 0, 1, ( depth / radius - 0.9f ) * 1.2f );
		fade *= Com_Clamp( 0, 1, 7 * (1 - fabs( DotProduct( delta, view->viewaxis[2] ) ) / (depth * halfHeight)) );
		fade *= Com_Clamp( 0, 1, 9 * (1 - fabs( DotProduct( delta, view->viewaxis[1] ) ) / (depth * halfWidth)) );
		if ( fade <= 0 ) continue;
		particle.shaderRGBA[3] = UI_RoomAlpha( fade * (0.45f + size * 0.5f) * Com_Clamp( 0, 1, 15 * h * (1 - h) ) );
		trap_R_AddRefEntityToScene( &particle );
	}
}

/* what the car stands on, under a car at the origin with these bounds */
static void UI_AddVehicleStage( vehicleStage_t stage, const vec3_t mins, const vec3_t maxs, float elevation,
                                showroomSeason_t season, float snow ) {
	const showroomSeasonArt_t *art = &showroomSeasonArt[season];
	float cx = ( mins[0] + maxs[0] ) * 0.5f, cy = ( mins[1] + maxs[1] ) * 0.5f, z = mins[2];
	float lengthX = maxs[0] - mins[0], lengthY = maxs[1] - mins[1];
	float reach = 0.5f * sqrt( lengthX * lengthX + lengthY * lengthY );
	/* from below the floor the floor fades away */
	float fade = Com_Clamp( 0.0f, 1.0f, ( elevation + 1.0f ) / 7.0f );
	byte light[4] = { 70, 64, 58, 255 }, disc[4] = { 255, 255, 255, 255 }, shadow[4] = { 0, 0, 0, 255 };

	if ( stage == VEHICLE_STAGE_NONE ) return;
	/* the booth's walls stay when the camera dips below the floor */
	if ( stage == VEHICLE_STAGE_STUDIO ) UI_AddBooth( cx, cy, z - 0.4f, 3.2f * reach, 1.5f * reach );
	if ( fade <= 0.0f ) return;
	light[3] = UI_RoomAlpha( fade );
	disc[3] = UI_RoomAlpha( fade );
	shadow[3] = UI_RoomAlpha( 0.8f * fade );
	if ( stage == VEHICLE_STAGE_STUDIO ) {
		/* the booth: walls and lights round the car, a grate and a soft
		 * light pool around the turntable */
		UI_FloorGrate( cx, cy, z - 0.3f, 3.2f * reach, 0.16f * reach, -fade );
		UI_FloorQuad( trap_R_RegisterShader( "menu/ui/room_glow" ), cx, cy, z - 0.2f, 1.5f * reach, 1.5f * reach, 0, light );
	}
	UI_FloorQuad( trap_R_RegisterShader( "menu/ui/room_turntable" ), cx, cy, z - 0.1f, 0.95f * reach, 0.95f * reach, 0, disc );
	if ( season == SHOWROOM_WINTER ) {
		disc[3] = UI_RoomAlpha( fade * (0.76f + 0.24f * snow) );
		VectorSet( shadow, 19, 34, 55 );
	}
	if ( art->discShader ) {
		UI_FloorQuad( trap_R_RegisterShader( art->discShader ), cx, cy, z, 0.95f * reach, 0.95f * reach, 0, disc );
	}
	UI_FloorQuad( trap_R_RegisterShader( "menu/ui/room_shadow" ), cx, cy, z + 0.05f, 0.62f * lengthX, 0.72f * lengthY, 0, shadow );
}

typedef struct {
	const char *model;
	float right, back;  /* relative to the opening camera, fixed as the camera orbits */
	float scale, yaw;
	float bob;          /* balloons: float up and down by so many model units */
} showroomProp_t;

static void UI_AddShowroomProps( const showroomProp_t *props, int count,
                                 const vec3_t center, float radius, float floorZ,
                                 int time, showroomHoliday_t holiday ) {
	qhandle_t shade = trap_R_RegisterShader( "menu/ui/room_shadow" );
	qhandle_t glow = trap_R_RegisterShader( "menu/ui/room_glow" );
	byte shadow[4] = { 5, 3, 5, 180 };
	byte pool[4] = { 242, 113, 24, 117 };
	const byte snowDrift[4] = { 141, 161, 181, 178 };
	const byte confettiColor[4] = { 255, 255, 255, 235 };
	byte candle[4] = { 255, 170, 70, 90 };
	int i, axis;

	for ( i = 0; i < count; i++ ) {
		const showroomProp_t *prop = &props[i];
		refEntity_t ent;
		vec3_t angles, light, mins, maxs;
		float scale = prop->scale * radius / 48.0f;
		float right = prop->right * radius * 0.707107f;
		float back = prop->back * radius * 0.707107f;

		memset( &ent, 0, sizeof( ent ) );
		ent.hModel = trap_R_RegisterModel( prop->model );
		if ( !ent.hModel ) continue;
		ent.renderfx = RF_NOSHADOW;
		ent.nonNormalizedAxes = qtrue;
		VectorSet( ent.origin, center[0] - right - back, center[1] + right - back, floorZ );
		if ( prop->bob )
			ent.origin[2] += prop->bob * scale * ( 0.5f + 0.5f * sin( time * 0.0013f + i * 1.9f ) );
		VectorSet( angles, 0, prop->yaw, 0 );
		AnglesToAxis( angles, ent.axis );
		for ( axis = 0; axis < 3; axis++ ) VectorScale( ent.axis[axis], scale, ent.axis[axis] );
		trap_R_AddRefEntityToScene( &ent );
		trap_R_ModelBounds( ent.hModel, mins, maxs );
		/* floating balloons throw no shadow of their own size */
		if ( !prop->bob )
			UI_FloorQuad( shade, ent.origin[0], ent.origin[1], floorZ, ( maxs[0] - mins[0] ) * scale * 0.72f,
			              ( maxs[1] - mins[1] ) * scale * 0.72f, prop->yaw, shadow );

		if ( holiday == SHOWROOM_CHRISTMAS ) {
			qhandle_t drift = trap_R_RegisterShader( "menu/ui/christmas_drift" );
			UI_FloorQuad( drift, ent.origin[0], ent.origin[1], floorZ - 0.04f,
			              radius * 0.48f, radius * 0.58f, prop->yaw, snowDrift );
		}
		if ( holiday == SHOWROOM_ANNIVERSARY ) {
			qhandle_t confetti = trap_R_RegisterShader( "models/showroom/confetti" );
			if ( !prop->bob )
				UI_FloorQuad( confetti, ent.origin[0], ent.origin[1], floorZ + 0.02f,
				              radius * 0.34f, radius * 0.34f, prop->yaw + 23 * i, confettiColor );
			if ( strstr( prop->model, "cake" ) ) {
				float flicker = 0.88f + 0.08f * sin( time * 0.014f ) + 0.04f * sin( time * 0.031f );
				VectorCopy( ent.origin, light );
				light[2] += 26 * scale;
				candle[3] = UI_RoomAlpha( 0.40f * flicker );
				UI_FloorQuad( glow, light[0], light[1], floorZ + 0.05f, radius * 0.34f, radius * 0.30f, 0, candle );
				trap_R_AddLightToScene( light, radius * 0.55f * flicker, 1.0f, 0.62f, 0.25f );
			}
		}
		if ( holiday == SHOWROOM_HALLOWEEN ) {
			float flicker = 0.85f + 0.10f * sin( time * 0.012f + i ) + 0.05f * sin( time * 0.023f - i );
			VectorCopy( ent.origin, light );
			light[2] += 9 * scale;
			pool[3] = UI_RoomAlpha( 0.52f * flicker );
			UI_FloorQuad( glow, light[0], light[1], floorZ + 0.05f, radius * 0.46f, radius * 0.40f, 0, pool );
			trap_R_AddLightToScene( light, radius * 0.78f * flicker, 1.0f, 0.51f, 0.16f );
		}
	}
}

static void UI_AddShowroomHoliday( showroomHoliday_t holiday, const vec3_t center,
                                   float radius, float floorZ, int time ) {
	static const showroomProp_t christmas[] = {
		{ "models/showroom/christmas.md3", 1.22f, 0.74f, 0.61f, 45 }
	};
	static const showroomProp_t halloween[] = {
		{ "models/showroom/pumpkin.md3", -1.12f, -0.20f, 1.00f, 42 },
		{ "models/showroom/pumpkin.md3",  1.21f,  0.11f, 1.12f, 37 },
		{ "models/showroom/pumpkin.md3",  1.51f,  0.06f, 0.67f, 58 },
		{ "models/showroom/candle.md3", -1.43f, -0.17f, 1.15f, 45 },
		{ "models/showroom/candle.md3", -0.89f, -0.52f, 0.90f, 45 },
		{ "models/showroom/candle.md3",  0.99f, -0.17f, 0.94f, 45 },
		{ "models/showroom/candle.md3",  1.44f, -0.23f, 0.74f, 45 }
	};
	static const showroomProp_t easter[] = {
		{ "models/showroom/rabbit_fur.md3",   1.20f,   0.15f, 0.95f,  73 },
		{ "models/showroom/rabbit_ivory.md3", -1.14f,  0.35f, 0.74f,  25 },
		{ "models/showroom/egg_rose.md3",     1.02f,  -0.16f, 0.94f,  35 },
		{ "models/showroom/egg_mint.md3",     1.32f,  -0.04f, 1.13f, 210 },
		{ "models/showroom/egg_blue.md3",     0.60f,   0.52f, 0.91f,  85 },
		{ "models/showroom/egg_gold.md3",     0.07f,   0.77f, 1.23f,  40 },
		{ "models/showroom/egg_rose.md3",    -0.79f,  -0.46f, 1.06f, 120 },
		{ "models/showroom/egg_blue.md3",    -1.27f,   0.09f, 0.97f,  70 },
		{ "models/showroom/egg_gold.md3",    -0.97f,   0.26f, 0.87f, 150 }
	};
	static const showroomProp_t birthday[] = {
		{ "models/showroom/birthday_gifts.md3",     1.22f,  0.74f, 0.62f,  45 },
		{ "models/showroom/birthday_25.md3",        1.22f,  0.74f, 0.74f,  45, 1.6f },
		{ "models/showroom/birthday_cake.md3",      1.24f, -0.12f, 0.86f,  45 },
		{ "models/showroom/birthday_balloons.md3", -1.16f,  0.30f, 0.84f,  60 }
	};
	switch ( holiday ) {
	case SHOWROOM_ANNIVERSARY:
		UI_AddShowroomProps( birthday, ARRAY_LEN( birthday ), center, radius, floorZ, time, holiday );
		break;
	case SHOWROOM_CHRISTMAS:
		UI_AddShowroomProps( christmas, ARRAY_LEN( christmas ), center, radius, floorZ, time, holiday );
		break;
	case SHOWROOM_HALLOWEEN:
		UI_AddShowroomProps( halloween, ARRAY_LEN( halloween ), center, radius, floorZ, time, holiday );
		break;
	case SHOWROOM_EASTER:
		UI_AddShowroomProps( easter, ARRAY_LEN( easter ), center, radius, floorZ, time, holiday );
		break;
	default:
		break;
	}
}

/* -------------------------------------------------------------------------
   Showroom weather. The room has no world: everything is quads and sprites
   in the car's model space (car at the origin, forward +x unless its lamp
   tags say otherwise).
   ------------------------------------------------------------------------- */

typedef struct {
	vec3_t	head[4], tail[4];
	int		numHead, numTail;
	vec3_t	forward;			/* horizontal, unit */
} showroomLamps_t;

static int UI_VehicleTags( qhandle_t model, const char *prefix, vec3_t out[4] ) {
	orientation_t tag;
	int i, n = 0;

	for ( i = 1; i <= 4; i++ ) {
		trap_CM_LerpTag( &tag, model, 0, 0, 1.0f, va( "%s%d", prefix, i ) );
		if ( VectorLength( tag.origin ) == 0.0f && tag.axis[0][0] == 1.0f && tag.axis[2][2] == 1.0f ) continue;
		VectorCopy( tag.origin, out[n] );
		n++;
	}
	return n;
}

static void UI_VehicleLamps( const playerInfo_t *pi, const vec3_t mins, const vec3_t maxs, showroomLamps_t *lamps ) {
	vec3_t head, tail;
	int i;

	memset( lamps, 0, sizeof( *lamps ) );
	lamps->numHead = UI_VehicleTags( pi->bodyModel, "tag_hlite", lamps->head );
	lamps->numTail = UI_VehicleTags( pi->bodyModel, "tag_blite", lamps->tail );
	VectorSet( lamps->forward, 1, 0, 0 );
	if ( lamps->numHead && lamps->numTail ) {
		VectorClear( head );
		VectorClear( tail );
		for ( i = 0; i < lamps->numHead; i++ ) VectorAdd( head, lamps->head[i], head );
		for ( i = 0; i < lamps->numTail; i++ ) VectorAdd( tail, lamps->tail[i], tail );
		VectorScale( head, 1.0f / lamps->numHead, head );
		VectorScale( tail, 1.0f / lamps->numTail, tail );
		VectorSubtract( head, tail, lamps->forward );
		lamps->forward[2] = 0;
		if ( VectorNormalize( lamps->forward ) < 1.0f ) VectorSet( lamps->forward, 1, 0, 0 );
	}
	if ( !lamps->numHead ) {
		/* no tags: two lamps at the front corners */
		float z = mins[2] + 0.38f * ( maxs[2] - mins[2] ), y = 0.33f * ( maxs[1] - mins[1] );
		VectorSet( lamps->head[0], maxs[0], y, z );
		VectorSet( lamps->head[1], maxs[0], -y, z );
		lamps->numHead = 2;
	}
}

/* a sprite facing the camera */
static void UI_RoomSprite( qhandle_t shader, const refdef_t *view, const vec3_t at, float size, const byte color[4] ) {
	vec3_t a, b;
	VectorScale( view->viewaxis[1], size, a );
	VectorScale( view->viewaxis[2], size, b );
	UI_RoomQuad( shader, at, a, b, 0, 0, 1, 1, color );
}

/* a quad from start along dir (length), as wide as width at its middle,
 * turned to face the camera */
static void UI_RoomBeam( qhandle_t shader, const refdef_t *view, const vec3_t start, const vec3_t dir,
                         float length, float width, const byte color[4] ) {
	vec3_t center, a, b, toEye;
	VectorMA( start, 0.5f * length, dir, center );
	VectorScale( dir, 0.5f * length, a );
	VectorSubtract( view->vieworg, center, toEye );
	CrossProduct( dir, toEye, b );
	if ( VectorNormalize( b ) < 0.001f ) return;
	VectorScale( b, 0.5f * width, b );
	UI_RoomQuad( shader, center, a, b, 0, 0, 1, 1, color );
}

/* the whole view multiplied by a color (overcast, rain, night), or a color
 * laid over it; full in the middle and none at the view's edges, so the room
 * around the view (2D, outside the 3D scene) shows no border. edge: the color
 * at the edges (white for a multiply, alpha 0 for the others). */
static void UI_ShadeView( const refdef_t *view, qhandle_t shader, float r, float g, float b, float alpha,
                          qboolean multiply ) {
	static const float stopX[4] = { -1.0f, -0.62f, 0.62f, 1.0f };
	static const float stopY[4] = { -1.0f, -0.55f, 0.45f, 1.0f };   /* bottom to top */
	vec3_t center, p[4][4];
	byte color[4][4][4];
	float d = 6.0f;
	float halfH = tan( DEG2RAD( view->fov_y ) * 0.5f ) * d * 1.02f;
	float halfW = tan( DEG2RAD( view->fov_x ) * 0.5f ) * d * 1.02f;
	int i, j, k;

	VectorMA( view->vieworg, d, view->viewaxis[0], center );
	for ( i = 0; i < 4; i++ ) {
		for ( j = 0; j < 4; j++ ) {
			float w = ( i == 0 || i == 3 || j == 0 || j == 3 ) ? 0.0f : 1.0f;
			float c[4];
			VectorMA( center, -stopX[i] * halfW, view->viewaxis[1], p[i][j] );
			VectorMA( p[i][j], stopY[j] * halfH, view->viewaxis[2], p[i][j] );
			c[0] = multiply ? 1.0f + ( r - 1.0f ) * w : r;
			c[1] = multiply ? 1.0f + ( g - 1.0f ) * w : g;
			c[2] = multiply ? 1.0f + ( b - 1.0f ) * w : b;
			c[3] = multiply ? 1.0f : alpha * w;
			for ( k = 0; k < 4; k++ ) color[i][j][k] = UI_RoomAlpha( c[k] );
		}
	}
	for ( i = 0; i < 3; i++ ) {
		for ( j = 0; j < 3; j++ ) {
			UI_Poly4( shader, p[i][j], p[i + 1][j], p[i + 1][j + 1], p[i][j + 1],
			          color[i][j], color[i + 1][j], color[i + 1][j + 1], color[i][j + 1] );
		}
	}
}

/* head and tail lights on, a pool of light in front of the car; in fog
 * also the beams */
static void UI_AddShowroomCarLights( const refdef_t *view, const showroomLamps_t *lamps, const vec3_t mins,
                                     const vec3_t maxs, float radius, float strength, float beams ) {
	qhandle_t lamp = trap_R_RegisterShader( "menu/ui/showroom_lamp" );
	qhandle_t pool = trap_R_RegisterShader( "menu/ui/showroom_pool" );
	qhandle_t beam = trap_R_RegisterShader( "menu/ui/showroom_beam" );
	byte head[4] = { 255, 241, 214, 0 }, tail[4] = { 255, 40, 28, 0 }, light[4] = { 255, 236, 200, 0 };
	vec3_t front, dir;
	float length = maxs[0] - mins[0], width = maxs[1] - mins[1];
	int i;

	if ( strength <= 0 ) return;
	head[3] = UI_RoomAlpha( 0.95f * strength );
	tail[3] = UI_RoomAlpha( 0.80f * strength );
	for ( i = 0; i < lamps->numHead; i++ ) {
		UI_RoomSprite( lamp, view, lamps->head[i], radius * 0.085f, head );
	}
	for ( i = 0; i < lamps->numTail; i++ ) {
		UI_RoomSprite( lamp, view, lamps->tail[i], radius * 0.055f, tail );
	}
	if ( lamps->numHead ) {
		VectorClear( front );
		for ( i = 0; i < lamps->numHead; i++ ) VectorAdd( front, lamps->head[i], front );
		VectorScale( front, 1.0f / lamps->numHead, front );
		/* the pool: from the bumper forward, on the floor */
		{
			vec3_t at, a, b;
			VectorMA( front, 0.62f * length, lamps->forward, at );
			at[2] = mins[2] + 0.08f;
			VectorScale( lamps->forward, 0.70f * length, a );
			VectorSet( b, -lamps->forward[1], lamps->forward[0], 0 );
			VectorScale( b, 0.55f * width, b );
			light[3] = UI_RoomAlpha( 0.32f * strength );
			UI_RoomQuad( pool, at, a, b, 0, 0, 1, 1, light );
		}
		if ( beams > 0 ) {
			VectorCopy( lamps->forward, dir );
			dir[2] = -0.08f;
			VectorNormalize( dir );
			light[3] = UI_RoomAlpha( beams * strength );
			for ( i = 0; i < lamps->numHead; i++ ) {
				UI_RoomBeam( beam, view, lamps->head[i], dir, radius * 1.2f, radius * 0.38f, light );
			}
		}
	}
}

/* rings where drops hit the floor, and the drop's short splash */
static void UI_AddRainRipples( const refdef_t *view, const vec3_t center, float radius, const vec3_t mins,
                               const vec3_t maxs, int count ) {
	qhandle_t ring = trap_R_RegisterShader( "menu/ui/showroom_ripple" );
	qhandle_t soft = trap_R_RegisterShader( "menu/ui/showroom_weather_mist" );
	byte color[4] = { 214, 230, 246, 0 }, splash[4] = { 205, 222, 240, 0 };
	float seconds = view->time * 0.001f;
	int i, seed = 4711;

	for ( i = 0; i < count; i++ ) {
		float angle = Q_random( &seed ) * 2 * M_PI, dist = sqrt( Q_random( &seed ) ) * 1.3f * radius;
		float rate = 1.1f + Q_random( &seed ) * 0.9f;
		float t = Q_random( &seed ) + seconds * rate;
		int cycle = (int)t;
		float p = t - cycle, x, y, z = mins[2] + 0.07f;
		/* a new spot every cycle */
		angle += cycle * 2.39996f;
		x = center[0] + cos( angle ) * dist;
		y = center[1] + sin( angle ) * dist;
		if ( x > mins[0] && x < maxs[0] && y > mins[1] && y < maxs[1] ) continue;
		color[3] = UI_RoomAlpha( 0.85f * ( 1 - p ) * ( 1 - p ) );
		UI_FloorQuad( ring, x, y, z, radius * ( 0.015f + 0.075f * p ), radius * ( 0.015f + 0.075f * p ), 0, color );
		if ( p < 0.22f ) {
			vec3_t at, a, b;
			VectorSet( at, x, y, z + radius * 0.018f * ( 1 + p * 3 ) );
			VectorScale( view->viewaxis[1], radius * 0.012f, a );
			VectorSet( b, 0, 0, radius * 0.02f );
			splash[3] = UI_RoomAlpha( 0.5f * ( 1 - p / 0.22f ) );
			UI_RoomQuad( soft, at, a, b, 0, 0, 1, 1, splash );
		}
	}
}

/* shafts of sunlight falling past the car from behind */
static void UI_AddSunShafts( const refdef_t *view, const vec3_t center, float radius, float strength ) {
	qhandle_t shaft = trap_R_RegisterShader( "menu/ui/showroom_shaft" );
	byte color[4] = { 255, 214, 150, 0 };
	float seconds = view->time * 0.001f;
	vec3_t dir, at;
	int i;

	if ( strength <= 0 ) return;
	/* from the top right of the view down to the bottom left */
	VectorScale( view->viewaxis[2], -1.0f, dir );
	VectorMA( dir, 0.42f, view->viewaxis[1], dir );
	VectorNormalize( dir );
	for ( i = 0; i < 4; i++ ) {
		float sway = 0.5f + 0.5f * sin( seconds * ( 0.21f + 0.07f * i ) + i * 1.7f );
		VectorMA( center, radius * 1.25f, view->viewaxis[0], at );
		VectorMA( at, radius * ( -0.9f + 0.62f * i + 0.12f * sway ), view->viewaxis[1], at );
		VectorMA( at, -radius * 1.6f, dir, at );
		at[2] += radius * 0.25f;
		color[3] = UI_RoomAlpha( strength * ( 0.07f + 0.08f * sway ) );
		UI_RoomBeam( shaft, view, at, dir, radius * 3.4f, radius * ( 0.22f + 0.1f * ( i & 1 ) ), color );
	}
}

static void UI_AddShowroomWeather( const refdef_t *view, const vec3_t center, float radius,
                                  const vec3_t mins, const vec3_t maxs, float elevation,
                                  showroomWeather_t weather, qboolean night ) {
	vec3_t point, across, streak, delta;
	float seconds = view->time * 0.001f;
	qhandle_t soft;
	int i, seed = 907;

	if ( weather == SHOWROOM_WEATHER_CLEAR && !night ) {
		UI_AddSunShafts( view, center, radius, 1.0f );
		return;
	}

	if ( weather == SHOWROOM_WEATHER_FOG ) {
		byte mist[4] = { 182, 194, 204, 0 };
		soft = trap_R_RegisterShader( "menu/ui/showroom_weather_mist" );
		if ( !soft ) return;
		/* banks drifting through the room, in front of and behind the car */
		for ( i = 0; i < 9; i++ ) {
			float depth = -1.1f + 0.33f * i;
			float drift = sin( seconds * ( 0.09f + 0.013f * i ) + i * 2.1f );
			VectorMA( center, depth * radius, view->viewaxis[0], point );
			VectorMA( point, radius * 0.3f * drift, view->viewaxis[1], point );
			point[2] = mins[2] + radius * ( 0.12f + 0.05f * ( i % 4 ) );
			VectorScale( view->viewaxis[1], radius * ( 0.8f + 0.15f * ( i % 3 ) ), across );
			VectorScale( view->viewaxis[2], radius * ( 0.20f + 0.05f * ( i % 2 ) ), streak );
			mist[3] = UI_RoomAlpha( depth < 0 ? 0.10f : 0.26f );
			UI_RoomQuad( soft, point, across, streak, 0, 0, 1, 1, mist );
		}
		/* ground fog over the turntable */
		mist[3] = UI_RoomAlpha( 0.34f );
		UI_FloorQuad( soft, center[0], center[1], mins[2] + 0.6f, radius * 1.5f, radius * 1.5f, 0, mist );
		return;
	}

	if ( weather == SHOWROOM_WEATHER_RAIN || weather == SHOWROOM_WEATHER_STORM ) {
		qboolean storm = weather == SHOWROOM_WEATHER_STORM;
		byte rain[4] = { 176, 206, 233, 255 };
		const byte wet[4] = { 87, 136, 183, 150 };
		float halfX = maxs[0] - mins[0], halfY = maxs[1] - mins[1];
		float slope = storm ? 0.72f : 0.35f;
		int drops = storm ? 420 : 300;

		soft = trap_R_RegisterShader( "menu/ui/showroom_weather_mist" );
		if ( !soft ) return;
		for ( i = 0; i < drops; i++ ) {
			float x = Q_crandom( &seed ) * 1.8f;
			float y = Q_crandom( &seed ) * 1.8f;
			float phase = Q_random( &seed ) + seconds * ( 0.83f + Q_random( &seed ) * 0.47f );
			float depth, near, far, len;
			phase -= (int)phase;
			VectorSet( point, center[0] + radius * ( x + slope * phase ),
			           center[1] + radius * y, mins[2] + radius * ( 2.45f - 2.45f * phase ) );
			if ( point[2] < maxs[2] + radius * 0.1f && point[0] > mins[0] && point[0] < maxs[0] &&
			     point[1] > mins[1] && point[1] < maxs[1] ) continue;
			VectorSubtract( point, view->vieworg, delta );
			depth = DotProduct( delta, view->viewaxis[0] );
			if ( depth < radius * 0.5f ) continue;
			/* about the same width on screen at any distance; near drops
			 * longer and fainter (motion blur), far ones fainter too */
			near = Com_Clamp( 0, 1, ( radius * 2.0f - depth ) / radius );
			far = Com_Clamp( 0, 1, ( depth - radius * 2.8f ) / ( radius * 1.5f ) );
			VectorScale( view->viewaxis[1], depth * ( storm ? 0.0021f : 0.0017f ), across );
			len = radius * ( storm ? 0.10f : 0.08f ) * ( 1 + 0.9f * near );
			VectorSet( streak, -len * slope * 0.8f, 0, len );
			rain[3] = UI_RoomAlpha( ( storm ? 0.62f : 0.50f ) * ( 1 - 0.55f * near ) * ( 1 - 0.5f * far )
			                        * Com_Clamp( 0, 1, 12 * phase * ( 1 - phase ) ) );
			UI_RoomQuad( soft, point, across, streak, 0, 0, 1, 1, rain );
		}
		UI_AddRainRipples( view, center, radius, mins, maxs, storm ? 46 : 32 );
		/* the wet turntable shines under the lights at any camera height */
		{
			qhandle_t sheen = trap_R_RegisterShader( "menu/ui/showroom_weather_sheen" );
			UI_FloorQuad( sheen, center[0], center[1], mins[2] + 0.02f, 0.55f * halfX, 0.75f * halfY, 24, wet );
			UI_FloorQuad( sheen, center[0] - 0.35f * halfX, center[1] + 0.3f * halfY, mins[2] + 0.03f,
			              0.25f * halfX, 0.12f * halfY, 24, wet );
		}
	}
}

void UI_DrawVehicleWebView( float x, float y, float w, float h, playerInfo_t *pi, int time,
                            float yaw, float elevationDegrees, float distanceRadii ) {
	UI_DrawVehicleStage( x, y, w, h, pi, time, yaw, elevationDegrees, distanceRadii, VEHICLE_STAGE_SHOWROOM );
}

void UI_DrawVehicleStage( float x, float y, float w, float h, playerInfo_t *pi, int time,
                          float yaw, float elevationDegrees, float distanceRadii, vehicleStage_t stage ) {
	refdef_t refdef;
	vec3_t center, light, origin, mins, maxs;
	float radius;
	showroomSeason_t season = stage == VEHICLE_STAGE_SHOWROOM ? pi->showroomSeason : SHOWROOM_CLASSIC;
	showroomHoliday_t holiday = stage == VEHICLE_STAGE_SHOWROOM ? pi->showroomHoliday : SHOWROOM_NO_HOLIDAY;
	showroomWeather_t weather = stage == VEHICLE_STAGE_SHOWROOM ? pi->showroomWeather : SHOWROOM_WEATHER_NONE;
	const float *keyLight = showroomSeasonArt[season].keyLight;
	float roomLight = holiday == SHOWROOM_HALLOWEEN ? 0.38f : 1.0f;

	if ( !UI_BuildVehicleView( &refdef, x, y, w, h, pi, yaw, elevationDegrees, distanceRadii, center, &radius ) ) return;
	refdef.time = time;

	trap_R_ClearScene();

	VectorClear( origin );
	UI_AddDisplayVehicle( pi, origin, origin );
	UI_DisplayVehicleBounds( pi, mins, maxs );
	UI_AddVehicleStage( stage, mins, maxs, elevationDegrees, season, pi->showroomSnow );
	if ( season == SHOWROOM_WINTER && pi->showroomSnow > 0 ) {
		UI_AddSnowCover( pi->showroomSnowModel, pi->showroomSnow );
	}
	/* clear weather: the summer's motes in the sunlight */
	UI_AddShowroomParticles( &refdef, center, radius, mins, maxs,
	                         weather == SHOWROOM_WEATHER_CLEAR && !pi->showroomNight ? SHOWROOM_SUMMER : season );
	UI_AddShowroomHoliday( holiday, center, radius, mins[2] + 0.09f, time );
	UI_AddShowroomWeather( &refdef, center, radius, mins, maxs, elevationDegrees, weather, pi->showroomNight );
	if ( weather == SHOWROOM_WEATHER_NONE && season == SHOWROOM_SUMMER ) {
		UI_AddSunShafts( &refdef, center, radius, 0.7f );
	}

	/* the room's light: the car gets the same as the floor (the renderer
	 * lights models in a scene without a world at a fixed level, so the
	 * view is multiplied after the car), then the car's own lights on top */
	if ( stage == VEHICLE_STAGE_SHOWROOM && weather != SHOWROOM_WEATHER_NONE ) {
		qhandle_t shade = trap_R_RegisterShader( "menu/ui/showroom_shade" );
		showroomLamps_t lamps;
		qboolean lightsOn = pi->showroomNight || weather == SHOWROOM_WEATHER_FOG || weather == SHOWROOM_WEATHER_STORM;

		if ( pi->showroomNight ) UI_ShadeView( &refdef, shade, 0.42f, 0.48f, 0.64f, 1, qtrue );
		else if ( weather == SHOWROOM_WEATHER_STORM ) UI_ShadeView( &refdef, shade, 0.62f, 0.66f, 0.74f, 1, qtrue );
		else if ( weather == SHOWROOM_WEATHER_RAIN ) UI_ShadeView( &refdef, shade, 0.76f, 0.80f, 0.86f, 1, qtrue );
		else if ( weather == SHOWROOM_WEATHER_CLOUD ) UI_ShadeView( &refdef, shade, 0.86f, 0.88f, 0.92f, 1, qtrue );
		else if ( weather == SHOWROOM_WEATHER_FOG ) UI_ShadeView( &refdef, shade, 0.84f, 0.86f, 0.89f, 1, qtrue );
		if ( weather == SHOWROOM_WEATHER_FOG ) {
			/* a veil in front of everything: less contrast */
			UI_ShadeView( &refdef, trap_R_RegisterShader( "menu/ui/showroom_veil" ), 0.70f, 0.74f, 0.78f, 0.20f, qfalse );
		}
		if ( pi->showroomLightning > 0 ) {
			UI_ShadeView( &refdef, trap_R_RegisterShader( "menu/ui/showroom_flash" ), 0.70f, 0.80f, 1.0f,
			              0.40f * pi->showroomLightning, qfalse );
		}
		if ( lightsOn ) {
			UI_VehicleLamps( pi, mins, maxs, &lamps );
			UI_AddShowroomCarLights( &refdef, &lamps, mins, maxs, radius, pi->showroomNight ? 1.0f : 0.7f,
			                         weather == SHOWROOM_WEATHER_FOG ? 0.34f
			                         : pi->showroomNight && weather != SHOWROOM_WEATHER_CLEAR ? 0.15f : 0.0f );
		}
	}

	/* the view is also shaded above: the lights dim only a little */
	if ( weather != SHOWROOM_WEATHER_NONE && pi->showroomNight ) roomLight *= 0.6f;
	else if ( weather == SHOWROOM_WEATHER_CLOUD || weather == SHOWROOM_WEATHER_FOG ) roomLight *= 0.85f;
	else if ( weather == SHOWROOM_WEATHER_RAIN || weather == SHOWROOM_WEATHER_STORM ) roomLight *= 0.75f;
	else if ( weather == SHOWROOM_WEATHER_CLEAR ) keyLight = showroomSeasonArt[SHOWROOM_SUMMER].keyLight;

	/* key and fill like the showroom (three.js units scaled to the car) */
	VectorSet( light, center[0] + radius * 4.0f, center[1] - radius * 3.0f, center[2] + radius * 6.0f );
	trap_R_AddLightToScene( light, roomLight * radius * 12.0f, keyLight[0], keyLight[1], keyLight[2] );
	VectorSet( light, center[0] - radius * 4.0f, center[1] + radius * 5.0f, center[2] + radius * 3.0f );
	trap_R_AddLightToScene( light, roomLight * radius * 9.0f, 0.87f, 0.91f, 1.0f );
	if ( weather == SHOWROOM_WEATHER_STORM && pi->showroomLightning > 0 ) {
		VectorMA( center, radius * 2.4f, refdef.viewaxis[0], light );
		VectorMA( light, (0.5f - pi->showroomLightningPosition) * radius * 3.2f, refdef.viewaxis[1], light );
		light[2] += radius * 2.7f;
		trap_R_AddLightToScene( light, radius * 1.9f * pi->showroomLightning, 0.66f, 0.79f, 1.0f );
	}

	trap_R_RenderScene( &refdef );
}

/* Flat and vertical quads for the garage floor, doors and lane markings. */
static void UI_GarageQuad( qhandle_t shader, float x1, float y1, float z1,
                          float x2, float y2, float z2, const byte color[4] ) {
	polyVert_t verts[4];
	int i;

	VectorSet( verts[0].xyz, x1, y1, z1 );
	VectorSet( verts[1].xyz, x2, y1, z2 );
	VectorSet( verts[2].xyz, x2, y2, z2 );
	VectorSet( verts[3].xyz, x1, y2, z1 );
	for ( i = 0; i < 4; i++ ) {
		verts[i].st[0] = i == 1 || i == 2 ? 3.0f : 0.0f;
		verts[i].st[1] = i >= 2 ? ( y2 - y1 ) / 75.0f : 0.0f;
		memcpy( verts[i].modulate, color, sizeof( verts[i].modulate ) );
	}
	trap_R_AddPolyToScene( shader, 4, verts );
}

static const float garageBaySpacing = 88.0f;

static void UI_GarageView( refdef_t *view, float w, float h, int count, float yaw ) {
	vec3_t look, up;
	float aspect = w / h;
	float horizontal = count * garageBaySpacing * 0.5f + 32.0f;
	float turn = DEG2RAD( Com_Clamp( -GARAGE_BAYS_MAX_YAW, GARAGE_BAYS_MAX_YAW, yaw ) );

	memset( view, 0, sizeof( *view ) );
	view->rdflags = RDF_NOWORLDMODEL;
	/* the camera swings round the middle of the bays */
	VectorSet( view->vieworg, 294 * cos( turn ), 294 * sin( turn ), 130 );
	VectorSet( look, 0, 0, 12 );
	VectorSubtract( look, view->vieworg, view->viewaxis[0] );
	VectorNormalize( view->viewaxis[0] );
	VectorSet( up, 0, 0, 1 );
	CrossProduct( up, view->viewaxis[0], view->viewaxis[1] );
	VectorNormalize( view->viewaxis[1] );
	CrossProduct( view->viewaxis[0], view->viewaxis[1], view->viewaxis[2] );
	if ( horizontal < aspect * 54.0f ) horizontal = aspect * 54.0f;
	view->fov_x = atan2( horizontal, 317.0f ) * ( 360.0f / M_PI );
	view->fov_y = atan2( horizontal / aspect, 317.0f ) * ( 360.0f / M_PI );
}

int UI_GarageBayAt( float x, float y, float w, float h, int count, float yaw ) {
	refdef_t view;
	vec3_t ray;
	float side, up, depth, back;
	int bay;

	UI_GarageView( &view, w, h, count, yaw );
	side = ( 1.0f - 2.0f * x / w ) * tan( DEG2RAD( view.fov_x ) * 0.5f );
	up = ( 1.0f - 2.0f * y / h ) * tan( DEG2RAD( view.fov_y ) * 0.5f );
	VectorMA( view.viewaxis[0], side, view.viewaxis[1], ray );
	VectorMA( ray, up, view.viewaxis[2], ray );
	/* Project onto the parked cars' height, stopping at the back wall. */
	back = ray[0] < -0.001f ? ( -72.0f - view.vieworg[0] ) / ray[0] : 1.0e6f;
	depth = ray[2] < 0.0f ? ( 12.0f - view.vieworg[2] ) / ray[2] : back;
	if ( depth > back ) depth = back;
	bay = (int)floor( count * 0.5f + ( view.vieworg[1] + ray[1] * depth ) / garageBaySpacing );
	if ( bay < 0 ) return 0;
	return bay < count ? bay : count - 1;
}

void UI_DrawGarageBays( float x, float y, float w, float h, float yaw, playerInfo_t *const *cars, int count,
                        int highlighted, int time ) {
	static const byte floorColor[4] = { 132, 124, 112, 255 };
	static const byte wall[4] = { 39, 43, 48, 255 };
	static const byte door[4] = { 52, 58, 65, 255 };
	static const byte slat[4] = { 32, 36, 41, 255 };
	static const byte lamp[4] = { 230, 202, 158, 255 };
	static const byte stripe[4] = { 112, 105, 94, 255 };
	static const byte accent[4] = { 255, 85, 0, 255 };	/* in room_solid: the UI's accent on every display */
	const float edge = count * garageBaySpacing * 0.5f;
	refdef_t refdef;
	qhandle_t solid, flat, floorShader, glow, shade, numbers;
	vec3_t light;
	int i, z;
	int width = (int)( x + w ) - (int)x;
	int height = (int)( y + h ) - (int)y;

	if ( count < 1 || width < 1 || height < 1 ) return;

	UI_GarageView( &refdef, width, height, count, yaw );
	refdef.time = time;
	refdef.x = (int)x;
	refdef.y = (int)y;
	refdef.width = width;
	refdef.height = height;

	solid = trap_R_RegisterShaderNoMip( "menu/garage/bays/solid" );
	floorShader = trap_R_RegisterShader( "menu/garage/bays/floor" );
	flat = trap_R_RegisterShader( "menu/ui/room_solid" );
	glow = trap_R_RegisterShader( "menu/ui/room_glow" );
	shade = trap_R_RegisterShader( "menu/ui/room_shadow" );
	numbers = trap_R_RegisterShader( "menu/ui/room_numbers" );
	trap_R_ClearScene();
	/* floor and wall reach far enough for the swung camera */
	UI_GarageQuad( floorShader, -72, -edge - 260, 0, 330, edge + 260, 0, floorColor );
	UI_GarageQuad( solid, -72, -edge - 260, 0, -72, edge + 260, 85, wall );
	{
		/* an orange band along the wall over the doors, and the dark where
		 * the floor meets the wall (the shadow image from its middle out) */
		vec3_t base, along, out;
		byte dark[4] = { 0, 0, 0, 170 };
		UI_GarageQuad( flat, -71.5f, -edge - 260, 48.6f, -71.5f, edge + 260, 49.8f, accent );
		VectorSet( base, -72 + 9, 0, 0.25f );
		VectorSet( out, 9, 0, 0 );
		VectorSet( along, 0, edge + 260, 0 );
		UI_RoomQuad( shade, base, out, along, 0.5f, 0.5f, 1.0f, 0.5f, dark );
	}
	for ( i = 0; i < count; i++ ) {
		const byte *line = i == highlighted ? accent : stripe;
		qhandle_t lines = i == highlighted ? flat : solid;
		float center = ( i + 0.5f ) * garageBaySpacing - edge;
		float left = center - 39.0f, right = center + 39.0f;
		playerInfo_t *pi = cars[i];

		UI_GarageQuad( solid, -71, left, 1, -71, right, 47, door );
		for ( z = 6; z < 47; z += 6 ) {
			UI_GarageQuad( solid, -70, left, z, -70, right, z + 0.7f, slat );
		}
		UI_GarageQuad( solid, -70, center - 21, 51, -70, center + 21, 53, lamp );
		UI_GarageQuad( lines, -66, left, 0.2f, 60, left + 1.5f, 0.2f, line );
		UI_GarageQuad( lines, -66, right - 1.5f, 0.2f, 60, right, 0.2f, line );
		UI_GarageQuad( lines, 58.5f, left, 0.2f, 60, right, 0.2f, line );
		{
			/* the lamp's light on the wall and on the floor before the door,
			 * warmer and brighter in the bay the mouse is on; the bay's
			 * number painted on the floor at its front */
			qboolean lit = i == highlighted;
			byte wallLight[4] = { 120, 104, 80, 255 }, pool[4] = { 92, 82, 66, 255 }, number[4] = { 255, 255, 255, 70 };
			vec3_t spot, along, upward;
			if ( lit ) {
				wallLight[0] = 200; wallLight[1] = 120; wallLight[2] = 60;
				pool[0] = 150; pool[1] = 88; pool[2] = 40;
				number[1] = 108; number[2] = 40; number[3] = 230;
			}
			VectorSet( spot, -69.5f, center, 52 );
			VectorSet( along, 0, 34, 0 );
			VectorSet( upward, 0, 0, 16 );
			UI_RoomQuad( glow, spot, along, upward, 0, 0, 1, 1, wallLight );
			UI_FloorQuad( glow, -30, center, 0.3f, 52, 34, 0, pool );
			if ( count <= 4 ) {
				VectorSet( spot, 44, center, 0.35f );
				VectorSet( along, 0, 8.0f, 0 );
				VectorSet( upward, 13, 0, 0 );
				UI_RoomQuad( numbers, spot, along, upward, i * 0.25f, 0, ( i + 1 ) * 0.25f, 1, number );
			}
		}
		if ( pi && pi->bodyModel ) {
			vec3_t mins, maxs, origin, angles, axis[3];
			byte dark[4] = { 0, 0, 0, 200 };
			UI_DisplayVehicleBounds( pi, mins, maxs );
			VectorSet( angles, 0, -17, 0 );
			AnglesToAxis( angles, axis );
			VectorSet( origin, -7, center, 0.6f - mins[2] );
			VectorMA( origin, -0.5f * ( mins[0] + maxs[0] ), axis[0], origin );
			VectorMA( origin, -0.5f * ( mins[1] + maxs[1] ), axis[1], origin );
			UI_AddDisplayVehicle( pi, origin, angles );
			/* its contact shadow, turned with it (the car's middle is at -7, center) */
			UI_FloorQuad( shade, -7, center, 0.45f, 0.62f * ( maxs[0] - mins[0] ), 0.75f * ( maxs[1] - mins[1] ), angles[YAW], dark );
		}
	}
	VectorSet( light, 65, -edge * 0.48f, 105 );
	trap_R_AddLightToScene( light, 205, 0.9f, 0.85f, 0.75f );
	VectorSet( light, 41, edge * 0.58f, 100 );
	trap_R_AddLightToScene( light, 190, 0.74f, 0.83f, 1.0f );
	trap_R_RenderScene( &refdef );
}

void UI_PlayerInfo_SetModel( playerInfo_t *pi, const char *model, const char *rim, const char *head, const char *plate ) {
// END
	memset( pi, 0, sizeof(*pi) );
// STONELANCE0
//	UI_RegisterClientModelname( pi, model );
	UI_RegisterClientModelname( pi, model, rim, head, plate );
// END
	pi->weapon = WP_MACHINEGUN;
	pi->currentWeapon = pi->weapon;
	pi->lastWeapon = pi->weapon;
	pi->pendingWeapon = WP_NUM_WEAPONS;
	pi->weaponTimer = 0;
	pi->chat = qfalse;
	pi->newModel = qtrue;
	UI_PlayerInfo_SetWeapon( pi, pi->weapon );
}


/*
===============
UI_PlayerInfo_SetInfo
===============
*/
void UI_PlayerInfo_SetInfo( playerInfo_t *pi, int legsAnim, int torsoAnim, vec3_t viewAngles, vec3_t moveAngles, weapon_t weaponNumber, qboolean chat ) {
// STONELANCE
//	int			currentAnim;
// END
	weapon_t	weaponNum;
	int			c;

	pi->chat = chat;

	c = (int)trap_Cvar_VariableValue( "color1" );
 
	VectorClear( pi->color1 );

	if( c < 1 || c > 7 ) {
		VectorSet( pi->color1, 1, 1, 1 );
	}
	else {
		if( c & 1 ) {
			pi->color1[2] = 1.0f;
		}

		if( c & 2 ) {
			pi->color1[1] = 1.0f;
		}

		if( c & 4 ) {
			pi->color1[0] = 1.0f;
		}
	}

	pi->c1RGBA[0] = 255 * pi->color1[0];
	pi->c1RGBA[1] = 255 * pi->color1[1];
	pi->c1RGBA[2] = 255 * pi->color1[2];
	pi->c1RGBA[3] = 255;

	// view angles
	VectorCopy( viewAngles, pi->viewAngles );

	// move angles
	VectorCopy( moveAngles, pi->moveAngles );

	if ( pi->newModel ) {
		pi->newModel = qfalse;

// STONELANCE
/*
		jumpHeight = 0;
		pi->pendingLegsAnim = 0;
		UI_ForceLegsAnim( pi, legsAnim );
		pi->legs.yawAngle = viewAngles[YAW];
		pi->legs.yawing = qfalse;

		pi->pendingTorsoAnim = 0;
		UI_ForceTorsoAnim( pi, torsoAnim );
		pi->torso.yawAngle = viewAngles[YAW];
		pi->torso.yawing = qfalse;
*/
// END

		if ( weaponNumber != WP_NUM_WEAPONS ) {
			pi->weapon = weaponNumber;
			pi->currentWeapon = weaponNumber;
			pi->lastWeapon = weaponNumber;
			pi->pendingWeapon = WP_NUM_WEAPONS;
			pi->weaponTimer = 0;
			UI_PlayerInfo_SetWeapon( pi, pi->weapon );
		}

		return;
	}

	// weapon
	if ( weaponNumber == WP_NUM_WEAPONS ) {
		pi->pendingWeapon = WP_NUM_WEAPONS;
		pi->weaponTimer = 0;
	}
	else if ( weaponNumber != WP_NONE ) {
		pi->pendingWeapon = weaponNumber;
		pi->weaponTimer = dp_realtime + UI_TIMER_WEAPON_DELAY;
	}
	weaponNum = pi->lastWeapon;
	pi->weapon = weaponNum;

// STONELANCE
/*
	if ( torsoAnim == BOTH_DEATH1 || legsAnim == BOTH_DEATH1 ) {
		torsoAnim = legsAnim = BOTH_DEATH1;
		pi->weapon = pi->currentWeapon = WP_NONE;
		UI_PlayerInfo_SetWeapon( pi, pi->weapon );

		jumpHeight = 0;
		pi->pendingLegsAnim = 0;
		UI_ForceLegsAnim( pi, legsAnim );

		pi->pendingTorsoAnim = 0;
		UI_ForceTorsoAnim( pi, torsoAnim );

		return;
	}

	// leg animation
	currentAnim = pi->legsAnim & ~ANIM_TOGGLEBIT;
	if ( legsAnim != LEGS_JUMP && ( currentAnim == LEGS_JUMP || currentAnim == LEGS_LAND ) ) {
		pi->pendingLegsAnim = legsAnim;
	}
	else if ( legsAnim != currentAnim ) {
		jumpHeight = 0;
		pi->pendingLegsAnim = 0;
		UI_ForceLegsAnim( pi, legsAnim );
	}

	// torso animation
	if ( torsoAnim == TORSO_STAND || torsoAnim == TORSO_STAND2 ) {
		if ( weaponNum == WP_NONE || weaponNum == WP_GAUNTLET ) {
			torsoAnim = TORSO_STAND2;
		}
		else {
			torsoAnim = TORSO_STAND;
		}
	}

	if ( torsoAnim == TORSO_ATTACK || torsoAnim == TORSO_ATTACK2 ) {
		if ( weaponNum == WP_NONE || weaponNum == WP_GAUNTLET ) {
			torsoAnim = TORSO_ATTACK2;
		}
		else {
			torsoAnim = TORSO_ATTACK;
		}
		pi->muzzleFlashTime = dp_realtime + UI_TIMER_MUZZLE_FLASH;
		//FIXME play firing sound here
	}

	currentAnim = pi->torsoAnim & ~ANIM_TOGGLEBIT;

	if ( weaponNum != pi->currentWeapon || currentAnim == TORSO_RAISE || currentAnim == TORSO_DROP ) {
		pi->pendingTorsoAnim = torsoAnim;
	}
	else if ( ( currentAnim == TORSO_GESTURE || currentAnim == TORSO_ATTACK ) && ( torsoAnim != currentAnim ) ) {
		pi->pendingTorsoAnim = torsoAnim;
	}
	else if ( torsoAnim != currentAnim ) {
		pi->pendingTorsoAnim = 0;
		UI_ForceTorsoAnim( pi, torsoAnim );
	}
*/
// END
}
