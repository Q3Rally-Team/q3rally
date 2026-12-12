/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2002-2026 Q3Rally Team (Per Thormann - perle@q3rally.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================
*/

/*
===========================================================================
cg_rally_fx.c  --  client-side map effects placed by mappers

rally_fx_spray
--------------
Spray and mist where a waterfall hits the water (also usable for rapids,
fountains or steam). The entity only lives in the map's entity string:
the server ignores it (g_spawn.c maps it to SP_info_null) and cgame reads
it once at map load with trap_GetEntityToken. All particles are simulated
and drawn locally, so the effect costs no entity slots, no snapshot
bandwidth and works the same in demos.

Keys (all optional except origin):
  origin    impact point, put it on the water surface
  radius    horizontal spread of the spray              (default 64)
  height    how high the mist rises                     (default 160)
  size      size of a mist puff                         (default 96)
  rate      mist puffs per second                       (default 30)
  droplets  droplets per second                         (default 50)
  angle     yaw the spray is thrown towards; -1 = all
            directions                                  (default -1)
  push      speed of the throw in that direction        (default 60)
  _color    tint "r g b" 0..1                           (default .92 .96 1)
  alpha     opacity of the mist                         (default 0.4)
  range     no new particles beyond this view distance  (default 3000)

The tint is multiplied with the light grid at the origin, so the spray is
not glowing white in a dark gorge or at night.

cg_mapEffects scales the density (0 = off, 1 = default, 2 = double).

Tyre smoke and dust
-------------------
CG_FX_TireSmoke puts the smoke of skidding tyres, the dust thrown up on
loose ground and the rear weapon smoke screen into the same particle pool: soft billowing puffs that grow,
turn, slow down (drag), rise or settle, take a part of the car's speed and
are tinted with the light grid where they start (no glowing smoke at
night). With r_softParticles (OpenGL2) they fade out where they cut into
the ground instead of showing a hard edge. cg_tireSmoke scales them
(0 = off, 1 = default, 2 = double). All of them, and the waterfall mist,
drift with the wind of the weather (CG_WeatherWindAt).

rally_startlight
----------------
A start light (red, red, red, green) that follows the race countdown: one
red lamp more at "3", "2" and "1", all reds off and the green one on at
"GO!", dark again a few seconds later. Like rally_fx_spray it only lives in
the entity string (the server maps it to SP_info_null). The housing is an
ordinary map model (models/mapobjects/startlight/startlight.md3); this entity
only draws the light of the lamps, so put both at the same origin and angle.

Keys:
  origin    centre of the lamp row on the lens plane (model origin)
  angle     yaw the lamps face, towards the grid       (default 0)
  count     number of lamps, the last one is green     (default 4)
  spacing   distance between lamp centres              (default 16)
  radius    lens radius                                (default 5.5)
  range     not drawn beyond this view distance        (default 6000)

cg_startLightPreview (cheat) shows 1-3 red lamps or, with 4, the green one.

misc_ferris_wheel
-----------------
A turning ferris wheel whose gondolas hang under their pivots like real
ones (a brush func_rotating can only turn them with the wheel). It only
lives in the entity string (the server maps it to SP_info_null) and is drawn
here every frame from the game time, so every client sees the same angle
and it costs no entity slots or bandwidth. Wheel and gondolas do not
collide: build the frame (legs, axle) with brushes and keep the wheel out
of the cars' reach.

Model conventions: the wheel model turns about its x axis (the axle) with
its middle at the origin; a gondola model hangs from its origin (the pivot)
and points down -z. MD3 vertices only reach +-512 units: build a big wheel
smaller and draw it with modelscale.

Keys:
  origin      middle of the axle
  angle       yaw the axle points along                  (default 0)
  model       wheel model
  model2      gondola model; a '*' is replaced by 1..variants, one
              variant after the other round the wheel
  variants    number of gondola models for '*'            (default 1)
  count       number of gondolas                          (default 16)
  radius      distance axle to gondola pivot (world units) (default 560)
  modelscale  scale of the wheel model                    (default 1)
  speed       degrees per second, negative turns the other way (default 5)
  sway        swing of the gondolas in degrees; wind adds to it (default 2.5)
  range       not drawn beyond this view distance         (default 12000)
===========================================================================
*/

#include "cg_local.h"

#define FX_MAX_EMITTERS         32
#define FX_MAX_PARTICLES        1024
#define FX_MAX_SPAWN_PER_FRAME  24
#define FX_MAX_KEYS             32

typedef enum {
	FXP_MIST,
	FXP_DROPLET,
	FXP_SMOKE			// tyre smoke and dust
} fxParticleType_t;

// tyre smoke and dust, see CG_FX_TireSmoke
typedef struct {
	vec3_t	color;
	float	alpha;
	float	size0, size1;		// start and end radius
	int		life, lifeRand;		// msec
	float	gravity;			// < 0 rises
	float	drag;
	float	spread;				// sideways speed
	float	upSpeed;
	float	carShare;			// share of the car's velocity
} fxSmokeKind_t;

static const fxSmokeKind_t fxSmokeKinds[FX_SMOKE_NUM_KINDS] = {
	// colour                alpha size0 size1 life lifeRand grav  drag spread up  car
	{ { 0.92f, 0.92f, 0.93f }, 0.42f, 12, 78, 2200, 900,  -14, 1.4f, 30,  22, 0.15f },	// FX_SMOKE_TIRE
	{ { 0.66f, 0.55f, 0.40f }, 0.55f, 16, 105, 2600, 1000,  -4, 1.0f, 50,  45, 0.30f },	// FX_SMOKE_DUST
	{ { 0.50f, 0.41f, 0.30f }, 0.45f, 12, 80, 1800, 600,    8, 1.6f, 40,  40, 0.25f },	// FX_SMOKE_DIRT
	{ { 0.60f, 0.57f, 0.52f }, 0.32f, 10, 62, 1400, 500,   10, 1.8f, 35,  30, 0.20f },	// FX_SMOKE_GRAVEL
	{ { 0.80f, 0.70f, 0.50f }, 0.50f, 14, 92, 2000, 800,    4, 1.3f, 45,  40, 0.25f },	// FX_SMOKE_SAND
	{ { 0.40f, 0.38f, 0.24f }, 0.30f, 10, 55, 1200, 400,   12, 2.0f, 35,  30, 0.20f },	// FX_SMOKE_GRASS
	{ { 0.70f, 0.70f, 0.72f }, 0.92f, 40, 230, 7000, 3000,  -5, 1.5f, 90,  30, 0.00f },	// FX_SMOKE_SCREEN
	{ { 0.24f, 0.23f, 0.22f }, 0.85f, 30, 150, 3500, 1500, -45, 1.8f, 220, 170, 0.00f },	// FX_SMOKE_BLAST
	{ { 0.86f, 0.89f, 0.93f }, 0.55f, 10, 66,  950,  350,  35, 2.2f, 30,  18, 0.00f },	// FX_SPRAY_WET
	{ { 0.93f, 0.95f, 0.99f }, 0.62f, 10, 70, 1200,  400,  20, 1.9f, 32,  18, 0.00f }	// FX_SPRAY_SNOW
};

typedef struct {
	vec3_t		origin;
	float		radius;
	float		height;
	float		size;
	float		rate;
	float		droplets;
	float		alpha;
	float		range;
	float		push;
	vec3_t		pushDir;		// zero when the spray goes everywhere
	vec3_t		color;
	vec3_t		litColor;
	qboolean	lit;
	float		mistAccum;
	float		dropAccum;
} fxEmitter_t;

typedef struct {
	qboolean	active;
	int			type;
	vec3_t		org;
	vec3_t		vel;
	float		gravity;
	float		drag;
	int			startTime;
	int			endTime;
	float		size0;
	float		size1;
	float		alpha;
	vec3_t		color;
	float		rotation;
	float		rotSpeed;
	float		floorZ;
	float		windShare;		// how much the wind carries it along (0 to 1)
} fxParticle_t;

static fxEmitter_t	fxEmitters[FX_MAX_EMITTERS];
static int			fxNumEmitters;
static fxParticle_t	fxParticles[FX_MAX_PARTICLES];
static int			fxNextParticle;
static qhandle_t	fxMistShader;
static qhandle_t	fxDropShader;
static qhandle_t	fxSmokeShader;

// kept static, the QVM stack is small
static polyVert_t	fxMistVerts[FX_MAX_PARTICLES * 4];
static polyVert_t	fxDropVerts[FX_MAX_PARTICLES * 4];
static polyVert_t	fxSmokeVerts[FX_MAX_PARTICLES * 4];

#define SL_MAX_LIGHTS		8

typedef struct {
	vec3_t	origin, forward, right;
	int		count;
	float	spacing, radius, range;
} startLight_t;

static startLight_t	slLights[SL_MAX_LIGHTS];
static int			slNumLights;
static qhandle_t	slGlowShader;

#define FW_MAX_WHEELS		4
#define FW_MAX_VARIANTS		8

typedef struct {
	vec3_t		origin;
	float		yaw, radius, scale, speed, sway, range;
	int			count, numGondolas;
	qhandle_t	wheel;
	qhandle_t	gondola[FW_MAX_VARIANTS];
} ferrisWheel_t;

static ferrisWheel_t	fwWheels[FW_MAX_WHEELS];
static int				fwNumWheels;

static char			fxKeys[FX_MAX_KEYS][2][MAX_TOKEN_CHARS];
static int			fxNumKeys;

/*
=================
CG_FX_Value
=================
*/
static const char *CG_FX_Value( const char *key, const char *defaultValue ) {
	int i;

	for ( i = 0; i < fxNumKeys; i++ ) {
		if ( !Q_stricmp( fxKeys[i][0], key ) ) {
			return fxKeys[i][1];
		}
	}
	return defaultValue;
}

static float CG_FX_Float( const char *key, float defaultValue ) {
	const char *v = CG_FX_Value( key, NULL );

	return v ? atof( v ) : defaultValue;
}

static void CG_FX_Vector( const char *key, const char *defaultValue, vec3_t out ) {
	char	buf[MAX_TOKEN_CHARS];
	char	*p;
	int		i;

	Q_strncpyz( buf, CG_FX_Value( key, defaultValue ), sizeof( buf ) );
	p = buf;
	for ( i = 0; i < 3; i++ ) {
		out[i] = atof( COM_Parse( &p ) );
	}
}

/*
=================
CG_FX_AddSpray
=================
*/
static void CG_FX_AddSpray( void ) {
	fxEmitter_t	*e;
	float		yaw;
	int			lift;

	if ( fxNumEmitters >= FX_MAX_EMITTERS ) {
		CG_Printf( S_COLOR_YELLOW "WARNING: more than %i rally_fx_spray entities\n", FX_MAX_EMITTERS );
		return;
	}

	e = &fxEmitters[fxNumEmitters++];
	memset( e, 0, sizeof( *e ) );

	CG_FX_Vector( "origin", "0 0 0", e->origin );
	e->radius   = Com_Clamp( 4.0f, 1024.0f, CG_FX_Float( "radius", 64.0f ) );
	e->height   = Com_Clamp( 0.0f, 1024.0f, CG_FX_Float( "height", 160.0f ) );
	e->size     = Com_Clamp( 4.0f, 512.0f, CG_FX_Float( "size", 96.0f ) );
	e->rate     = Com_Clamp( 0.0f, 200.0f, CG_FX_Float( "rate", 30.0f ) );
	e->droplets = Com_Clamp( 0.0f, 400.0f, CG_FX_Float( "droplets", 50.0f ) );
	e->alpha    = Com_Clamp( 0.0f, 1.0f, CG_FX_Float( "alpha", 0.4f ) );
	e->range    = Com_Clamp( 256.0f, 16384.0f, CG_FX_Float( "range", 3000.0f ) );
	e->push     = CG_FX_Float( "push", 60.0f );

	yaw = CG_FX_Float( "angle", -1.0f );
	if ( yaw >= 0.0f ) {
		e->pushDir[0] = cos( DEG2RAD( yaw ) );
		e->pushDir[1] = sin( DEG2RAD( yaw ) );
	}

	// an origin inside a rock would break the PVS test and hide the spray
	for ( lift = 0; lift < 128 && ( trap_CM_PointContents( e->origin, 0 ) & CONTENTS_SOLID ); lift += 4 ) {
		e->origin[2] += 4.0f;
	}
	if ( lift ) {
		CG_Printf( S_COLOR_YELLOW "WARNING: rally_fx_spray at %s is inside solid, moved up %i units\n",
			CG_FX_Value( "origin", "" ), lift );
	}

	CG_FX_Vector( "_color", CG_FX_Value( "color", "0.92 0.96 1" ), e->color );
	if ( e->color[0] > 1.0f || e->color[1] > 1.0f || e->color[2] > 1.0f ) {
		// 0..255 notation
		VectorScale( e->color, 1.0f / 255.0f, e->color );
	}
}

/*
=================
CG_FX_AddStartLight
=================
*/
static void CG_FX_AddStartLight( void ) {
	startLight_t	*l;
	vec3_t			angles;

	if ( slNumLights >= SL_MAX_LIGHTS ) {
		CG_Printf( S_COLOR_YELLOW "WARNING: more than %i rally_startlight entities\n", SL_MAX_LIGHTS );
		return;
	}
	l = &slLights[slNumLights++];
	CG_FX_Vector( "origin", "0 0 0", l->origin );
	VectorSet( angles, 0.0f, CG_FX_Float( "angle", 0.0f ), 0.0f );
	AngleVectors( angles, l->forward, l->right, NULL );
	l->count   = (int)Com_Clamp( 2.0f, 8.0f, CG_FX_Float( "count", 4.0f ) );
	l->spacing = Com_Clamp( 2.0f, 256.0f, CG_FX_Float( "spacing", 16.0f ) );
	l->radius  = Com_Clamp( 1.0f, 64.0f, CG_FX_Float( "radius", 5.5f ) );
	l->range   = Com_Clamp( 256.0f, 16384.0f, CG_FX_Float( "range", 6000.0f ) );
	if ( !slGlowShader ) {
		slGlowShader = trap_R_RegisterShader( "models/mapobjects/startlight/glow" );
	}
}

/*
=================
CG_FX_AddFerrisWheel
=================
*/
static void CG_FX_AddFerrisWheel( void ) {
	ferrisWheel_t	*w;
	const char		*model2, *star;
	int				i, variants;

	if ( fwNumWheels >= FW_MAX_WHEELS ) {
		CG_Printf( S_COLOR_YELLOW "WARNING: more than %i misc_ferris_wheel entities\n", FW_MAX_WHEELS );
		return;
	}
	w = &fwWheels[fwNumWheels];
	memset( w, 0, sizeof( *w ) );
	CG_FX_Vector( "origin", "0 0 0", w->origin );
	w->yaw    = CG_FX_Float( "angle", 0.0f );
	w->radius = Com_Clamp( 16.0f, 4096.0f, CG_FX_Float( "radius", 560.0f ) );
	w->scale  = Com_Clamp( 0.1f, 16.0f, CG_FX_Float( "modelscale", 1.0f ) );
	w->speed  = Com_Clamp( -90.0f, 90.0f, CG_FX_Float( "speed", 5.0f ) );
	w->sway   = Com_Clamp( 0.0f, 30.0f, CG_FX_Float( "sway", 2.5f ) );
	w->range  = Com_Clamp( 512.0f, 65536.0f, CG_FX_Float( "range", 12000.0f ) );
	w->count  = (int)Com_Clamp( 0.0f, 64.0f, CG_FX_Float( "count", 16.0f ) );
	w->wheel  = trap_R_RegisterModel( CG_FX_Value( "model", "" ) );
	model2 = CG_FX_Value( "model2", "" );
	variants = (int)Com_Clamp( 1.0f, FW_MAX_VARIANTS, CG_FX_Float( "variants", 1.0f ) );
	star = strchr( model2, '*' );
	if ( !model2[0] ) {
		variants = 0;
	} else if ( !star ) {
		variants = 1;
	}
	for ( i = 0; i < variants; i++ ) {
		char name[MAX_QPATH];
		if ( star ) {
			int prefix = star - model2;
			if ( prefix > MAX_QPATH - 8 ) prefix = MAX_QPATH - 8;
			Q_strncpyz( name, model2, prefix + 1 );
			Q_strcat( name, sizeof( name ), va( "%i%s", i + 1, star + 1 ) );
		} else {
			Q_strncpyz( name, model2, sizeof( name ) );
		}
		w->gondola[w->numGondolas++] = trap_R_RegisterModel( name );
	}
	if ( !w->wheel && !w->numGondolas ) {
		CG_Printf( S_COLOR_YELLOW "WARNING: misc_ferris_wheel at %s without models\n", vtos( w->origin ) );
		return;
	}
	fwNumWheels++;
}

/*
=================
CG_FX_DrawFerrisWheels

The wheel turns about its axle; each gondola hangs straight down from its
pivot on the rim and swings a little, more when the weather blows across it.
=================
*/
static void CG_FX_DrawFerrisWheels( void ) {
	int		i, k;
	float	t = cg.time * 0.001f;

	for ( i = 0; i < fwNumWheels; i++ ) {
		ferrisWheel_t	*w = &fwWheels[i];
		refEntity_t		re;
		vec3_t			angles, axis[3], flat[3], wind;
		float			turn, along, across, gust;

		if ( Distance( cg.refdef.vieworg, w->origin ) > w->range ) {
			continue;
		}
		turn = AngleMod( w->speed * t );
		VectorSet( angles, 0.0f, w->yaw, turn );
		AnglesToAxis( angles, axis );
		VectorSet( angles, 0.0f, w->yaw, 0.0f );
		AnglesToAxis( angles, flat );

		if ( w->wheel ) {
			memset( &re, 0, sizeof( re ) );
			re.reType = RT_MODEL;
			re.hModel = w->wheel;
			VectorCopy( w->origin, re.origin );
			VectorCopy( w->origin, re.oldorigin );
			VectorCopy( w->origin, re.lightingOrigin );
			VectorScale( axis[0], w->scale, re.axis[0] );
			VectorScale( axis[1], w->scale, re.axis[1] );
			VectorScale( axis[2], w->scale, re.axis[2] );
			re.nonNormalizedAxes = ( w->scale != 1.0f );
			trap_R_AddRefEntityToScene( &re );
		}
		if ( !w->numGondolas || !w->count ) {
			continue;
		}
		/* wind across the wheel plane rolls the gondolas, wind along the axle pitches them */
		CG_WeatherWindAt( w->origin, wind );
		along = DotProduct( wind, flat[1] );
		across = DotProduct( wind, flat[0] );
		gust = w->sway + VectorLength( wind ) * 0.02f;
		for ( k = 0; k < w->count; k++ ) {
			float	a = 2.0f * M_PI * k / w->count;
			float	phase = t * 1.9f + k * 2.39996f;     /* golden angle: neighbours never swing in step */
			vec3_t	pivot, gangles;

			/* pivot on the rim in the wheel's own (turning) frame */
			VectorMA( w->origin, w->radius * cos( a ), axis[1], pivot );
			VectorMA( pivot, w->radius * sin( a ), axis[2], pivot );
			VectorSet( gangles,
				Com_Clamp( -10.0f, 10.0f, across * 0.04f ) + 0.4f * gust * sin( phase * 0.7f ),
				w->yaw,
				Com_Clamp( -12.0f, 12.0f, -along * 0.05f ) + gust * sin( phase ) );
			memset( &re, 0, sizeof( re ) );
			re.reType = RT_MODEL;
			re.hModel = w->gondola[k % w->numGondolas];
			VectorCopy( pivot, re.origin );
			VectorCopy( pivot, re.oldorigin );
			VectorCopy( pivot, re.lightingOrigin );
			re.lightingOrigin[2] -= 48.0f;
			AnglesToAxis( gangles, re.axis );
			trap_R_AddRefEntityToScene( &re );
		}
	}
}

/*
=================
CG_FX_StartLightState

How many red lamps are lit (0..count-1) and whether the green one is,
from the last race countdown message ("3", "2", "1", "GO!").
=================
*/
static void CG_FX_StartLightState( int count, int *reds, qboolean *green ) {
	const char *p = cg.countDownPrint;
	int n;

	*reds = 0;
	*green = qfalse;
	if ( cg_startLightPreview.integer > 0 ) {		/* for mappers: 1-3 red lamps, 4 green */
		*green = ( cg_startLightPreview.integer >= 4 ) ? qtrue : qfalse;
		*reds = *green ? 0 : cg_startLightPreview.integer * ( count - 1 ) / 3;
		return;
	}
	if ( cgs.gametype == GT_DRAG ) {
		int greenTime;
		CG_DragStartLightState( &n, green, &greenTime );
		if ( n > 0 ) {
			*reds = ( count - 1 ) - ( 3 - n ) * ( count - 1 ) / 3;
		}
		return;
	}
	if ( !p[0] ) {
		return;
	}
	if ( !Q_stricmp( p, "GO!" ) ) {
		*green = ( cg.time < cg.countDownEnd + 4000 ) ? qtrue : qfalse;
		return;
	}
	n = atoi( p );
	if ( n >= 1 && n <= 3 && cg.time < cg.countDownEnd + 1500 ) {
		/* "3" lights the first red lamp, "1" the last; more lamps fill up from the left */
		*reds = ( count - 1 ) - ( n - 1 ) * ( count - 1 ) / 3;
		if ( *reds < 1 ) {
			*reds = 1;
		}
	}
}

/* a glowing quad: facing `normal`, spanned by right/up */
static void CG_FX_GlowQuad( const vec3_t org, const vec3_t right, const vec3_t up, float size, const vec3_t rgb ) {
	polyVert_t	v[4];
	byte		c[4];
	int			k;

	for ( k = 0; k < 3; k++ ) {
		c[k] = (byte)( Com_Clamp( 0.0f, 1.0f, rgb[k] ) * 255.0f );
	}
	c[3] = 255;
	for ( k = 0; k < 4; k++ ) {
		float sx = ( k == 1 || k == 2 ) ? 1.0f : -1.0f;
		float sy = ( k >= 2 ) ? -1.0f : 1.0f;
		VectorMA( org, sx * size, right, v[k].xyz );
		VectorMA( v[k].xyz, sy * size, up, v[k].xyz );
		v[k].st[0] = sx > 0 ? 1.0f : 0.0f;
		v[k].st[1] = sy > 0 ? 0.0f : 1.0f;
		Byte4Copy( c, v[k].modulate );
	}
	trap_R_AddPolyToScene( slGlowShader, 4, v );
}

/*
=================
CG_FX_DrawStartLights
=================
*/
static void CG_FX_DrawStartLights( void ) {
	int i, k, reds;
	qboolean green;
	vec3_t up = { 0.0f, 0.0f, 1.0f };

	if ( !slNumLights || !slGlowShader ) {
		return;
	}
	for ( i = 0; i < slNumLights; i++ ) {
		startLight_t *l = &slLights[i];
		vec3_t toView, camRight, camUp;
		float facing;

		CG_FX_StartLightState( l->count, &reds, &green );
		if ( !reds && !green ) {
			continue;
		}
		VectorSubtract( cg.refdef.vieworg, l->origin, toView );
		if ( VectorLength( toView ) > l->range ) {
			continue;
		}
		VectorNormalize( toView );
		facing = DotProduct( toView, l->forward );
		VectorCopy( cg.refdef.viewaxis[1], camRight );
		VectorCopy( cg.refdef.viewaxis[2], camUp );

		for ( k = 0; k < l->count; k++ ) {
			qboolean isGreen = ( k == l->count - 1 );
			vec3_t pos, rgb, core;
			float off;

			if ( isGreen ? !green : ( k >= reds ) ) {
				continue;
			}
			if ( isGreen ) {
				VectorSet( rgb, 0.25f, 1.0f, 0.35f );
			} else {
				VectorSet( rgb, 1.0f, 0.12f, 0.06f );
			}
			/* lamps from the drivers' left to right; the viewer looks along -forward */
			off = ( k - ( l->count - 1 ) * 0.5f ) * l->spacing;
			VectorMA( l->origin, -off, l->right, pos );
			VectorMA( pos, 0.4f, l->forward, pos );

			/* the lens itself, flat on the front */
			VectorScale( rgb, 1.0f, core );
			CG_FX_GlowQuad( pos, l->right, up, l->radius * 1.3f, core );
			CG_FX_GlowQuad( pos, l->right, up, l->radius * 1.3f, core );		/* twice: a hot core */
			/* the halo, towards the camera, only seen from the front */
			if ( facing > 0.0f ) {
				vec3_t halo, hpos;
				VectorScale( rgb, 0.8f * facing, halo );
				VectorMA( pos, 2.0f, toView, hpos );
				CG_FX_GlowQuad( hpos, camRight, camUp, l->radius * 5.0f, halo );
			}
			{
				vec3_t lp;
				VectorMA( pos, 24.0f, l->forward, lp );
				trap_R_AddLightToScene( lp, 70.0f, rgb[0], rgb[1], rgb[2] );
			}
		}
	}
}

/*
=================
CG_FX_ParseEntities

Walks the map's entity string once. Returns when it is exhausted.
=================
*/
static void CG_FX_ParseEntities( void ) {
	char	token[MAX_TOKEN_CHARS];

	fxNumEmitters = 0;
	CG_Autoball_ClearScoreboards();

	while ( trap_GetEntityToken( token, sizeof( token ) ) ) {
		if ( token[0] != '{' ) {
			continue;
		}

		fxNumKeys = 0;
		while ( 1 ) {
			if ( !trap_GetEntityToken( token, sizeof( token ) ) || token[0] == '}' ) {
				break;
			}
			if ( fxNumKeys < FX_MAX_KEYS ) {
				Q_strncpyz( fxKeys[fxNumKeys][0], token, sizeof( fxKeys[0][0] ) );
			}
			if ( !trap_GetEntityToken( token, sizeof( token ) ) ) {
				break;
			}
			if ( fxNumKeys < FX_MAX_KEYS ) {
				Q_strncpyz( fxKeys[fxNumKeys][1], token, sizeof( fxKeys[0][1] ) );
				fxNumKeys++;
			}
		}

		if ( !Q_stricmp( CG_FX_Value( "classname", "" ), "rally_fx_spray" ) ) {
			CG_FX_AddSpray();
		} else if ( !Q_stricmp( CG_FX_Value( "classname", "" ), "rally_startlight" ) ) {
			CG_FX_AddStartLight();
		} else if ( !Q_stricmp( CG_FX_Value( "classname", "" ), "misc_ferris_wheel" ) ) {
			CG_FX_AddFerrisWheel();
		} else if ( !Q_stricmp( CG_FX_Value( "classname", "" ), "rally_scoreboard" ) ) {
			// Q3Rally: live score on a stadium scoreboard model (cg_autoball.c)
			vec3_t org;
			CG_FX_Vector( "origin", "0 0 0", org );
			CG_Autoball_AddScoreboard( org, CG_FX_Float( "angle", 0.0f ), (int)CG_FX_Float( "sides", 4.0f ),
				CG_FX_Float( "dist", 161.0f ), CG_FX_Float( "width", 272.0f ),
				CG_FX_Float( "height", 105.0f ), CG_FX_Float( "range", 9000.0f ) );
		} else if ( !Q_stricmp( CG_FX_Value( "classname", "" ), "worldspawn" ) ) {
			// Q3Rally: wet ground without rain (0 = dry, 1 = soaked)
			cgs.mapWetness = Com_Clamp( 0.0f, 1.0f, CG_FX_Float( "wetness", 0.0f ) );
		}
	}
}

/*
=================
CG_InitRallyFX

Called once the world map is loaded.
=================
*/
void CG_InitRallyFX( void ) {
	memset( fxParticles, 0, sizeof( fxParticles ) );
	fxNextParticle = 0;
	slNumLights = 0;
	slGlowShader = 0;
	fwNumWheels = 0;

	CG_FX_ParseEntities();

	fxSmokeShader = trap_R_RegisterShader( "gfx/misc/q3r_smoke" );

	if ( fxNumEmitters ) {
		fxMistShader = trap_R_RegisterShader( "gfx/misc/q3r_mist" );
		fxDropShader = trap_R_RegisterShader( "gfx/misc/q3r_droplet" );
		CG_Printf( "%i map effect emitter%s\n", fxNumEmitters, fxNumEmitters == 1 ? "" : "s" );
	}
}

/*
=================
CG_FX_Alloc
=================
*/
static fxParticle_t *CG_FX_Alloc( void ) {
	int i;

	for ( i = 0; i < FX_MAX_PARTICLES; i++ ) {
		fxParticle_t *p = &fxParticles[( fxNextParticle + i ) % FX_MAX_PARTICLES];

		if ( !p->active ) {
			fxNextParticle = ( fxNextParticle + i + 1 ) % FX_MAX_PARTICLES;
			memset( p, 0, sizeof( *p ) );
			p->active = qtrue;
			return p;
		}
	}
	return NULL;
}

/*
=================
CG_FX_Light

Tints the emitter colour with the light grid once.
=================
*/
static void CG_FX_Light( fxEmitter_t *e ) {
	vec3_t	ambient, directed, dir, probe;
	int		i;

	VectorCopy( e->color, e->litColor );
	VectorCopy( e->origin, probe );
	probe[2] += 16.0f;

	if ( trap_R_LightForPoint( probe, ambient, directed, dir ) ) {
		for ( i = 0; i < 3; i++ ) {
			// spray scatters light, keep it a bit brighter than the rock
			float l = ( ambient[i] + directed[i] * 0.6f ) / 160.0f;

			e->litColor[i] = e->color[i] * Com_Clamp( 0.5f, 1.0f, l );
		}
	}
	e->lit = qtrue;
}

/*
=================
CG_FX_SpawnMist
=================
*/
static void CG_FX_SpawnMist( fxEmitter_t *e ) {
	fxParticle_t	*p;
	float			ang, dist, out, life;
	qboolean		low;

	p = CG_FX_Alloc();
	if ( !p ) {
		return;
	}

	ang  = random() * 2.0f * M_PI;
	dist = sqrt( random() ) * e->radius;
	out  = 15.0f + random() * 35.0f;
	low  = random() < 0.35f;	// a part of the mist hugs the water

	p->type      = FXP_MIST;
	p->size0     = e->size * 0.35f;
	p->size1     = e->size * ( low ? 1.3f : 0.9f ) * ( 0.85f + random() * 0.5f );
	p->org[0] = e->origin[0] + cos( ang ) * dist;
	p->org[1] = e->origin[1] + sin( ang ) * dist;
	// start high enough that the grown puff does not cut into the water
	p->org[2] = e->origin[2] + p->size1 * 0.25f + random() * 16.0f;

	// with drag d the puff travels about v0 / d before it stops
	p->drag = 1.2f;
	p->vel[0] = cos( ang ) * out + e->pushDir[0] * e->push * 0.6f;
	p->vel[1] = sin( ang ) * out + e->pushDir[1] * e->push * 0.6f;
	if ( low ) {
		p->vel[2] = ( 0.05f + random() * 0.15f ) * e->height * p->drag;
	} else {
		p->vel[2] = ( 0.35f + random() * 0.65f ) * e->height * p->drag;
	}

	life = low ? 2600.0f + random() * 1800.0f : 1600.0f + random() * 1400.0f;
	p->startTime = cg.time;
	p->endTime   = cg.time + (int)life;
	p->alpha     = e->alpha * ( 0.6f + random() * 0.4f );
	p->rotation  = random() * 360.0f;
	p->rotSpeed  = crandom() * 30.0f;
	p->floorZ    = -1.0e9f;	// mist never hits a floor
	p->windShare = 1.0f;
	VectorCopy( e->litColor, p->color );
}

/*
=================
CG_FX_SpawnDroplet
=================
*/
static void CG_FX_SpawnDroplet( fxEmitter_t *e ) {
	fxParticle_t	*p;
	float			ang, dist, out, up;

	p = CG_FX_Alloc();
	if ( !p ) {
		return;
	}

	ang  = random() * 2.0f * M_PI;
	dist = random() * e->radius * 0.6f;
	out  = 40.0f + random() * 120.0f;
	up   = ( 120.0f + random() * 220.0f ) * ( 0.4f + e->height / 266.0f );

	p->type = FXP_DROPLET;
	p->org[0] = e->origin[0] + cos( ang ) * dist;
	p->org[1] = e->origin[1] + sin( ang ) * dist;
	p->org[2] = e->origin[2] + 4.0f;
	p->vel[0] = cos( ang ) * out + e->pushDir[0] * e->push;
	p->vel[1] = sin( ang ) * out + e->pushDir[1] * e->push;
	p->vel[2] = up;
	p->gravity   = 600.0f;
	p->drag      = 0.3f;
	p->startTime = cg.time;
	p->endTime   = cg.time + 900 + (int)( random() * 600.0f );
	p->size0     = 2.0f + random() * 3.0f;
	p->size1     = p->size0;
	p->alpha     = 0.9f;
	p->floorZ    = e->origin[2] - 4.0f;
	p->windShare = 0.35f;		// heavy, the wind bends their arc a little
	VectorMA( e->litColor, 0.25f, colorWhite, p->color );
}

/*
=================
CG_FX_TireSmoke

One puff of tyre smoke or dust (kind FX_SMOKE_*) at origin, the contact
point of the tyre; up is the ground normal, carVel the car's velocity.
strength scales the size and opacity (1 = normal).
=================
*/
static void CG_FX_SpawnPuff( const vec3_t origin, const vec3_t up, const vec3_t carVel, const vec3_t throwVel, int kind, float strength );

void CG_FX_TireSmoke( const vec3_t origin, const vec3_t up, const vec3_t carVel, int kind, float strength ) {
	CG_FX_SpawnPuff( origin, up, carVel, vec3_origin, kind, strength );
}

/*
=================
CG_FX_Spray

Like CG_FX_TireSmoke, but the puff is thrown with velocity throwVel (tyre
spray, snow dust).
=================
*/
void CG_FX_Spray( const vec3_t origin, const vec3_t up, const vec3_t throwVel, int kind, float strength ) {
	CG_FX_SpawnPuff( origin, up, vec3_origin, throwVel, kind, strength );
}

static void CG_FX_SpawnPuff( const vec3_t origin, const vec3_t up, const vec3_t carVel, const vec3_t throwVel, int kind, float strength ) {
	const fxSmokeKind_t	*k;
	fxParticle_t		*p;
	vec3_t				ambient, directed, dir, probe;
	float				density, scale, ang;
	int					i;

	if ( kind < 0 || kind >= FX_SMOKE_NUM_KINDS || !fxSmokeShader ) {
		return;
	}
	// the smoke screen is a weapon, it must not depend on cg_tireSmoke
	density = ( kind == FX_SMOKE_SCREEN || kind == FX_SMOKE_BLAST ) ? 1.0f : Com_Clamp( 0.0f, 2.0f, cg_tireSmoke.value );
	if ( density <= 0.0f ) {
		return;
	}
	// skip far away puffs
	if ( DistanceSquared( origin, cg.refdef.vieworg ) > ( kind == FX_SMOKE_SCREEN ? 8000.0f * 8000.0f : 4000.0f * 4000.0f ) ) {
		return;
	}
	if ( density < 1.0f && random() > density ) {
		return;
	}

	p = CG_FX_Alloc();
	if ( !p ) {
		return;
	}
	k = &fxSmokeKinds[kind];
	scale = Com_Clamp( 0.3f, 2.0f, strength ) * ( density > 1.0f ? 1.0f + ( density - 1.0f ) * 0.4f : 1.0f );

	p->type = FXP_SMOKE;
	VectorMA( origin, k->size0 * 0.5f + 4.0f, up, p->org );

	ang = random() * 2.0f * M_PI;
	for ( i = 0; i < 3; i++ ) {
		p->vel[i] = carVel[i] * k->carShare + throwVel[i] * ( 0.8f + random() * 0.4f ) + up[i] * k->upSpeed * ( 0.6f + random() * 0.8f );
	}
	p->vel[0] += cos( ang ) * k->spread * random();
	p->vel[1] += sin( ang ) * k->spread * random();

	p->gravity   = k->gravity;
	p->drag      = k->drag;
	p->startTime = cg.time;
	p->endTime   = cg.time + k->life + (int)( random() * k->lifeRand );
	p->size0     = k->size0 * scale;
	p->size1     = k->size1 * scale * ( 0.8f + random() * 0.4f );
	p->alpha     = k->alpha * Com_Clamp( 0.3f, 1.0f, strength ) * ( 0.75f + random() * 0.25f );
	p->rotation  = random() * 360.0f;
	p->rotSpeed  = crandom() * 40.0f;
	p->floorZ    = -1.0e9f;
	/* Keep the rear weapon's cover useful on windy tracks. */
    p->windShare = ( kind == FX_SMOKE_SCREEN ) ? 0.5f : 1.0f;

	// light grid at the start, so the smoke is not glowing in the dark
	VectorCopy( k->color, p->color );
	VectorMA( origin, 24.0f, up, probe );
	if ( trap_R_LightForPoint( probe, ambient, directed, dir ) ) {
		// spray and snow dust scatter the light, they stay brighter
		float minLight = ( kind == FX_SPRAY_WET || kind == FX_SPRAY_SNOW ) ? 0.65f : 0.3f;

		for ( i = 0; i < 3; i++ ) {
			float l = ( ambient[i] + directed[i] * 0.6f ) / 170.0f;

			p->color[i] = k->color[i] * Com_Clamp( minLight, 1.1f, l );
		}
	}
}

/*
=================
CG_FX_Quad
=================
*/
static void CG_FX_Quad( polyVert_t *v, const vec3_t org, float size, float rotation,
						const vec3_t color, float alpha ) {
	vec3_t	right, up;
	float	s, c;
	byte	rgba[4];
	int		i;

	c = cos( DEG2RAD( rotation ) ) * size;
	s = sin( DEG2RAD( rotation ) ) * size;
	for ( i = 0; i < 3; i++ ) {
		right[i] = cg.refdef.viewaxis[1][i] * c + cg.refdef.viewaxis[2][i] * s;
		up[i]    = cg.refdef.viewaxis[2][i] * c - cg.refdef.viewaxis[1][i] * s;
	}

	rgba[0] = (byte)( Com_Clamp( 0.0f, 1.0f, color[0] ) * 255.0f );
	rgba[1] = (byte)( Com_Clamp( 0.0f, 1.0f, color[1] ) * 255.0f );
	rgba[2] = (byte)( Com_Clamp( 0.0f, 1.0f, color[2] ) * 255.0f );
	rgba[3] = (byte)( Com_Clamp( 0.0f, 1.0f, alpha ) * 255.0f );

	for ( i = 0; i < 3; i++ ) {
		v[0].xyz[i] = org[i] + right[i] + up[i];
		v[1].xyz[i] = org[i] - right[i] + up[i];
		v[2].xyz[i] = org[i] - right[i] - up[i];
		v[3].xyz[i] = org[i] + right[i] - up[i];
	}
	v[0].st[0] = 0; v[0].st[1] = 0;
	v[1].st[0] = 1; v[1].st[1] = 0;
	v[2].st[0] = 1; v[2].st[1] = 1;
	v[3].st[0] = 0; v[3].st[1] = 1;
	for ( i = 0; i < 4; i++ ) {
		v[i].modulate[0] = rgba[0];
		v[i].modulate[1] = rgba[1];
		v[i].modulate[2] = rgba[2];
		v[i].modulate[3] = rgba[3];
	}
}

/*
=================
CG_AddRallyFX

Spawns, moves and draws the map effect particles. Called every frame.
=================
*/
void CG_AddRallyFX( void ) {
	float	dt, density;
	int		i, n, numMist, numDrop, numSmoke;

	CG_FX_DrawStartLights();
	CG_FX_DrawFerrisWheels();

	density = Com_Clamp( 0.0f, 2.0f, cg_mapEffects.value );
	dt = Com_Clamp( 0.0f, 0.1f, cg.frametime * 0.001f );

	// spawn
	for ( i = 0; i < fxNumEmitters && density > 0.0f; i++ ) {
		fxEmitter_t	*e = &fxEmitters[i];
		float		dist, lod;

		dist = Distance( cg.refdef.vieworg, e->origin );
		if ( dist > e->range || !trap_R_inPVS( cg.refdef.vieworg, e->origin ) ) {
			e->mistAccum = e->dropAccum = 0.0f;
			continue;
		}
		if ( !e->lit ) {
			CG_FX_Light( e );
		}

		// thinner when far away, nobody sees single droplets at 2000 units
		lod = 1.0f;
		if ( dist > e->range * 0.4f ) {
			lod = 1.0f - 0.7f * ( dist - e->range * 0.4f ) / ( e->range * 0.6f );
		}

		e->mistAccum += e->rate * density * lod * dt;
		e->dropAccum += e->droplets * density * lod * lod * dt;
		for ( n = 0; e->mistAccum >= 1.0f && n < FX_MAX_SPAWN_PER_FRAME; n++ ) {
			CG_FX_SpawnMist( e );
			e->mistAccum -= 1.0f;
		}
		for ( n = 0; e->dropAccum >= 1.0f && n < FX_MAX_SPAWN_PER_FRAME; n++ ) {
			CG_FX_SpawnDroplet( e );
			e->dropAccum -= 1.0f;
		}
		// do not save up particles when the frame budget is exceeded
		if ( e->mistAccum > 1.0f ) e->mistAccum = 1.0f;
		if ( e->dropAccum > 1.0f ) e->dropAccum = 1.0f;
	}

	// move and draw
	numMist = numDrop = numSmoke = 0;
	for ( i = 0; i < FX_MAX_PARTICLES; i++ ) {
		fxParticle_t	*p = &fxParticles[i];
		float			t, a, size, drag;

		if ( !p->active ) {
			continue;
		}
		if ( cg.time >= p->endTime || cg.time < p->startTime ) {
			p->active = qfalse;
			continue;
		}

		drag = 1.0f - p->drag * dt;
		if ( drag < 0.0f ) {
			drag = 0.0f;
		}
		// the drag works against the air, and the air moves with the wind
		// (Q3Rally weather): smoke, dust and mist drift off downwind
		if ( p->windShare > 0.0f ) {
			vec3_t wind;

			CG_WeatherWindAt( p->org, wind );
			p->vel[0] = wind[0] * p->windShare + ( p->vel[0] - wind[0] * p->windShare ) * drag;
			p->vel[1] = wind[1] * p->windShare + ( p->vel[1] - wind[1] * p->windShare ) * drag;
			p->vel[2] *= drag;
		} else {
			VectorScale( p->vel, drag, p->vel );
		}
		p->vel[2] -= p->gravity * dt;
		VectorMA( p->org, dt, p->vel, p->org );

		if ( p->org[2] < p->floorZ && p->vel[2] < 0.0f ) {
			p->active = qfalse;		// droplet fell back into the water
			continue;
		}

		t = (float)( cg.time - p->startTime ) / (float)( p->endTime - p->startTime );
		a = p->alpha * ( 1.0f - t );
		if ( p->type == FXP_SMOKE ) {
			// quick to appear, slow to thin out
			a = p->alpha * ( 1.0f - t ) * ( 1.0f - t );
			if ( t < 0.06f ) {
				a *= t / 0.06f;
			}
		} else if ( t < 0.15f ) {
			a *= t / 0.15f;
		}
		size = p->size0 + ( p->size1 - p->size0 ) * ( 1.0f - ( 1.0f - t ) * ( 1.0f - t ) );
		p->rotation += p->rotSpeed * dt;

		if ( p->type == FXP_SMOKE ) {
			// slows down as it grows
			p->rotSpeed *= 1.0f - 0.5f * dt;
			CG_FX_Quad( &fxSmokeVerts[numSmoke * 4], p->org, size, p->rotation, p->color, a );
			numSmoke++;
		} else if ( p->type == FXP_MIST ) {
			CG_FX_Quad( &fxMistVerts[numMist * 4], p->org, size, p->rotation, p->color, a );
			numMist++;
		} else {
			CG_FX_Quad( &fxDropVerts[numDrop * 4], p->org, size, 0.0f, p->color, a );
			numDrop++;
		}
	}

	if ( numMist ) {
		trap_R_AddPolysToScene( fxMistShader, 4, fxMistVerts, numMist );
	}
	if ( numDrop ) {
		trap_R_AddPolysToScene( fxDropShader, 4, fxDropVerts, numDrop );
	}
	if ( numSmoke ) {
		trap_R_AddPolysToScene( fxSmokeShader, 4, fxSmokeVerts, numSmoke );
	}
}
