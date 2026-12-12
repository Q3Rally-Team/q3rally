/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2002-2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code..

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

#include "cg_local.h"

// Q3Rally Code Start
#define MAX_ATMOSPHERIC_PARTICLES		5000  	// maximum # of particles
#define MAX_ATMOSPHERIC_DISTANCE		30000  	// maximum distance from refdef origin that particles are visible
#define MAX_ATMOSPHERIC_ZONES			64
#define ATMOSPHERIC_SCENE_POLY_BUDGET	1800
#define ATMOSPHERIC_RAIN_SOUND_ENTITY	(ENTITYNUM_WORLD - 12)
#define ATMOSPHERIC_SNOW_SOUND_ENTITY	(ENTITYNUM_WORLD - 11)
#define ATMOSPHERIC_WIND_SOUND_ENTITY	(ENTITYNUM_WORLD - 13)

#define MAX_ATMOSPHERIC_HEIGHT			65536  	// maximum world height (FIXME: since 1.27 this should be 65536)
#define MIN_ATMOSPHERIC_HEIGHT			-65536  	// minimum world height (FIXME: since 1.27 this should be -65536)

#define START_RAIN_HEIGHT				4096
#define START_SNOW_HEIGHT				256
// END

#define MAX_ATMOSPHERIC_EFFECTSHADERS	6  	  	// maximum different effectshaders for an atmospheric effect


#define ATMOSPHERIC_DROPDELAY			1000
#define ATMOSPHERIC_CUTHEIGHT			800


#define ATMOSPHERIC_RAIN_SPEED			1.1f * DEFAULT_GRAVITY
#define ATMOSPHERIC_RAIN_HEIGHT			150

#define ATMOSPHERIC_SNOW_SPEED			0.1f * DEFAULT_GRAVITY
#define ATMOSPHERIC_SNOW_HEIGHT			10

#define NUM_ATMOSPHERIC_TYPES			2

typedef struct cg_atmosphericParticle_s {
	vec3_t pos, delta, deltaNormalized, colour, surfacenormal;
	float height, minz, weight;
	float phase, tumbleSpeed, lateralAmplitude;
	qboolean active, impacted;
	int id;
	int zoneId;
	int contents, surface, nextDropTime;
	qhandle_t *effectshader;
} cg_atmosphericParticle_t;

typedef struct cg_atmosphericProfile_s {
	float budgetScale;
	float maxDistance;
	float conePadding;
	float minFps;
	float optimalFps;
	float fovBaseline;
	qboolean splash;
} cg_atmosphericProfile_t;

typedef struct cg_atmosphericEffect_s {
	cg_atmosphericParticle_t particles[MAX_ATMOSPHERIC_PARTICLES];
	qhandle_t effectshaders[MAX_ATMOSPHERIC_EFFECTSHADERS];
	qhandle_t effectwatershader, effectlandshader;
	int lastRainTime, numDrops;
	int gustStartTime, gustEndTime;
	int baseStartTime, baseEndTime;
	int gustMinTime, gustMaxTime;
	int changeMinTime, changeMaxTime;
	int baseMinTime, baseMaxTime;
	float baseWeight, gustWeight;
	int baseDrops, gustDrops;
	int numEffectShaders;
	qboolean waterSplash, landSplash;
	vec3_t baseVec, gustVec;
	qboolean initialized;
	float smoothedBudgetScale;

	qboolean (*ParticleCheckVisible)( int type, cg_atmosphericParticle_t *particle );
	qboolean (*ParticleGenerate)( int type, cg_atmosphericParticle_t *particle, vec3_t currvec, float currweight );
	void (*ParticleRender)( int type, cg_atmosphericParticle_t *particle );
} cg_atmosphericEffect_t;

// Q3Rally weather: one particle set per kind of weather, as many particles
// as the intensity asks for; they fall where the sky is (the weather grid)
typedef struct cg_atmosphericZone_s {
	int type;
	int numParticles;
	qboolean active;
} cg_atmosphericZone_t;

static cg_atmosphericEffect_t cg_atmFxList[NUM_ATMOSPHERIC_TYPES];

// Q3Rally: the view the particles are drawn for. The main view makes and
// moves them; the rear view draws the same drops and flakes again, turned
// half round about its camera (atmFlip), where the weather reaches
static const refdef_t	*atmView = &cg.refdef;
static qboolean			atmFlip;
static int				atmLastMax[NUM_ATMOSPHERIC_TYPES];	// drawn by the main view this frame

#define ATMOSPHERIC_VIEW_DISTANCE		1500.0f		// the rear view: further is below a pixel
#define ATMOSPHERIC_VIEW_POLY_BUDGET	500

// turned half round about the view, around the vertical
static void CG_AtmosphericFlip( vec3_t point )
{
	if ( atmFlip ) {
		point[0] = 2.0f * atmView->vieworg[0] - point[0];
		point[1] = 2.0f * atmView->vieworg[1] - point[1];
	}
}
static cg_atmosphericZone_t cg_atmZones[NUM_ATMOSPHERIC_TYPES];

#define WEATHER_RAIN_PARTICLES	1000
#define WEATHER_SNOW_PARTICLES	800

#define WIND_SOUND_MIN			50.0f	// no wind sound below (units per second)
#define WIND_SOUND_FULL			300.0f	// loudest from here on

static weatherGrid_t	cg_weatherGrid;
static weatherState_t	cg_weatherState;
static int				cg_thunderChecked;		// level time the thunder has been played up to

static void CG_Atmospheric_SetParticles( int type, int numParticles, qboolean disableSplashes );
static int CG_AtmosphericResolveZone( int type, const vec3_t point );

static const cg_atmosphericProfile_t cg_atmProfiles[] = {
	{ 0.45f, 1400.0f, 3.0f, 35.0f, 90.0f, 90.0f, qfalse },
	{ 0.75f, 2200.0f, 5.0f, 28.0f, 90.0f, 90.0f, qtrue },
	{ 1.00f, 3000.0f, 8.0f, 20.0f, 120.0f, 90.0f, qtrue }
};

static const cg_atmosphericProfile_t *CG_AtmosphericProfile( void )
{
	int profile = cg_atmosphericLevel.integer - 1;

	if ( profile < 0 ) {
		profile = 0;
	} else if ( profile >= ARRAY_LEN( cg_atmProfiles ) ) {
		profile = ARRAY_LEN( cg_atmProfiles ) - 1;
	}

	return &cg_atmProfiles[profile];
}

void CG_Atmospheric_Init( void )
{
	memset( cg_atmFxList, 0, sizeof( cg_atmFxList ) );
	memset( cg_atmZones, 0, sizeof( cg_atmZones ) );
	memset( &cg_weatherState, 0, sizeof( cg_weatherState ) );
	cg_weatherGrid.valid = qfalse;
}

void CG_Atmospheric_Shutdown( void )
{
	CG_Atmospheric_Init();
}

/*
=================
CG_WeatherTrace

The grid must see only the world, like the server's when it builds it.
=================
*/
static void CG_WeatherTrace( trace_t *result, const vec3_t start, const vec3_t mins, const vec3_t maxs,
	const vec3_t end, int skipNumber, int mask )
{
	(void)skipNumber;
	trap_CM_BoxTrace( result, start, end, mins, maxs, 0, mask );
}

void CG_WeatherConfigStringModified( void )
{
	weatherAnchor_t a;

	BG_WeatherParseAnchor( CG_ConfigString( CS_WEATHER ), &a );
	BG_WeatherSetAnchor( &cg_weatherState, &a );
	BG_WeatherAdvance( &cg_weatherState, cg.time );
}

/*
=================
CG_WeatherInit

After the map is loaded: the sky grid (the same as the server's), the
weather as it is now and the particles for the kinds the map can have.
=================
*/
void CG_WeatherInit( void )
{
	int start;
	float params[4];

	if ( BG_WeatherGridParse( CG_ConfigString( CS_WEATHERGRID ), &cg_weatherGrid ) ) {
		start = trap_Milliseconds();
		BG_WeatherGridBuild( &cg_weatherGrid, CG_WeatherTrace );
		CG_Printf( "weather grid %i x %i, cell %i, %i ms\n", cg_weatherGrid.width, cg_weatherGrid.height,
			(int)cg_weatherGrid.cell, trap_Milliseconds() - start );

		params[0] = cg_weatherGrid.origin[0];
		params[1] = cg_weatherGrid.origin[1];
		params[2] = cg_weatherGrid.cell;
		params[3] = 0.0f;
		trap_R_SetWeatherGrid( cg_weatherGrid.heights, cg_weatherGrid.width, cg_weatherGrid.height, params );
	}

	CG_WeatherConfigStringModified();
	CG_WeatherNextModified();
	cg_thunderChecked = 0;

	cg_atmZones[0].type = 0;
	cg_atmZones[1].type = 1;
	CG_Atmospheric_SetParticles( 0, WEATHER_RAIN_PARTICLES, qfalse );
	CG_Atmospheric_SetParticles( 1, WEATHER_SNOW_PARTICLES, qtrue );
}

/*
=================
CG_WeatherUpdate

Every frame, before the prediction: the ground and the particle counts.
=================
*/
static void CG_LightningThunder( void );

void CG_WeatherUpdate( void )
{
	int i, type;

	BG_WeatherAdvance( &cg_weatherState, cg.time );
	CG_LightningThunder();

	for ( i = 0; i < NUM_ATMOSPHERIC_TYPES; i++ ) {
		type = ( i == 0 ) ? WEATHER_RAIN : WEATHER_SNOW;
		if ( cg_weatherState.anchor.type == type && cg_weatherState.intensity > 0.01f ) {
			cg_atmZones[i].active = qtrue;
			cg_atmZones[i].numParticles = (int)( cg_atmFxList[i].numDrops * cg_weatherState.intensity );
		} else {
			cg_atmZones[i].active = qfalse;
			cg_atmZones[i].numParticles = 0;
		}
	}
}

/*
=================
CG_WeatherRefdef

For the renderer: how wet and snowed in the ground out in the weather is
and how hard it rains and snows (refdef.weather).
=================
*/
void CG_WeatherRefdef( refdef_t *refdef )
{
	float in = cg_weatherState.intensity;

	refdef->weather[0] = cg_weatherState.wetness;
	refdef->weather[1] = cg_weatherState.snow;
	refdef->weather[2] = cg_weatherState.anchor.type == WEATHER_RAIN ? in : 0.0f;
	refdef->weather[3] = cg_weatherState.anchor.type == WEATHER_SNOW ? in : 0.0f;

	// cg_weatherPreview "wet snow" (cheat): how the ground looks, for
	// mappers and tests; the driving does not change
	if ( cg_weatherPreview.string[0] ) {
		float wet = -1.0f, snow = -1.0f;

		sscanf( cg_weatherPreview.string, "%f %f", &wet, &snow );
		if ( wet >= 0.0f ) {
			refdef->weather[0] = Com_Clamp( 0.0f, 1.0f, wet );
		}
		if ( snow >= 0.0f ) {
			refdef->weather[1] = Com_Clamp( 0.0f, 1.0f, snow );
		}
	}
}

// weatherinfo: the weather now and whether it reaches the camera and the car
void CG_WeatherInfo_f( void )
{
	static const char *names[] = { "none", "rain", "snow" };
	const weatherAnchor_t *a = &cg_weatherState.anchor;

	CG_Printf( "weather: %s, intensity %.2f (%.2f -> %.2f in %i s), ground wet %.2f, snow %.2f\n",
		names[a->type], cg_weatherState.intensity, a->intensity0, a->intensity1,
		( a->endTime - a->startTime ) / 1000, cg_weatherState.wetness, cg_weatherState.snow );
	CG_Printf( "wind %i u/s (%i with gusts) towards %i deg (%i -> %i u/s, %i -> %i deg)\n",
		(int)cg_weatherState.windSpeed, (int)VectorLength( cg_weatherState.wind ), (int)cg_weatherState.windYaw,
		(int)a->windSpeed0, (int)a->windSpeed1, (int)a->windYaw0, (int)a->windYaw1 );
	CG_Printf( "grid %i x %i cell %i (%s), camera %s, car %s\n", cg_weatherGrid.width, cg_weatherGrid.height,
		(int)cg_weatherGrid.cell, cg_weatherGrid.valid ? "ok" : "none",
		BG_WeatherExposed( &cg_weatherGrid, cg.refdef.vieworg ) ? "outside" : "covered",
		BG_WeatherExposed( &cg_weatherGrid, cg.predictedPlayerState.origin ) ? "outside" : "covered" );
}

/*
=================
CG_WeatherWindAt

The wind at a point, units per second: all of it out in the open, a
little under a roof or a bridge, none on a map without sky.
=================
*/
void CG_WeatherWindAt( const vec3_t point, vec3_t out )
{
	if ( !cg_weatherGrid.valid ) {
		VectorClear( out );
		return;
	}
	VectorScale( cg_weatherState.wind, BG_WeatherExposed( &cg_weatherGrid, point ) ? 1.0f : 0.25f, out );
}

/*
=================
CG_WeatherFallAt

How hard it rains and snows on a point, 0 when a roof or a bridge is
above it or the map has no sky grid.
=================
*/
void CG_WeatherFallAt( const vec3_t point, float *rain, float *snowfall )
{
	*rain = *snowfall = 0.0f;
	if ( cg_weatherState.intensity <= 0.01f || !BG_WeatherExposed( &cg_weatherGrid, point ) ) {
		return;
	}
	if ( cg_weatherState.anchor.type == WEATHER_RAIN ) {
		*rain = cg_weatherState.intensity;
	} else if ( cg_weatherState.anchor.type == WEATHER_SNOW ) {
		*snowfall = cg_weatherState.intensity;
	}
}

float CG_AtmosphericPointWet( const vec3_t point )
{
	return BG_WeatherWetness( &cg_weatherState, &cg_weatherGrid, point );
}

float CG_AtmosphericPointSnow( const vec3_t point )
{
	return BG_WeatherSnow( &cg_weatherState, &cg_weatherGrid, point );
}

qboolean CG_AtmosphericPointInWeather( const vec3_t point, int type )
{
	if ( type < 0 || type >= NUM_ATMOSPHERIC_TYPES ) {
		return qfalse;
	}

	return CG_AtmosphericResolveZone( type, point ) >= 0;
}

void CG_AtmosphericAddLoopingSounds( void )
{
	qboolean inRain;
	qboolean inSnow;

	if ( !cg_weatherAudio.integer || cg_atmosphericLevel.integer <= 0 || !cg.snap ) {
		return;
	}

	inRain = CG_AtmosphericPointInWeather( cg.refdef.vieworg, 0 ) || CG_AtmosphericPointInWeather( cg.predictedPlayerState.origin, 0 );
	inSnow = CG_AtmosphericPointInWeather( cg.refdef.vieworg, 1 ) || CG_AtmosphericPointInWeather( cg.predictedPlayerState.origin, 1 );

	if ( inRain && cg_weatherState.intensity > 0.1f && cgs.media.weatherRainLoopSound ) {
		trap_S_AddRealLoopingSound( ATMOSPHERIC_RAIN_SOUND_ENTITY, cg.refdef.vieworg, vec3_origin, cgs.media.weatherRainLoopSound );
	}

	if ( inSnow && cg_weatherState.intensity > 0.1f && cgs.media.weatherSnowLoopSound ) {
		trap_S_AddRealLoopingSound( ATMOSPHERIC_SNOW_SOUND_ENTITY, cg.refdef.vieworg, vec3_origin, cgs.media.weatherSnowLoopSound );
	}

	// the wind, from the side it comes from; the sound engine has no volume
	// for a looping sound, so a weaker wind is put further away (full
	// volume up to 80 units, silent at about 1330)
	if ( cgs.media.weatherWindLoopSound && cg_weatherGrid.valid
		&& ( BG_WeatherExposed( &cg_weatherGrid, cg.refdef.vieworg )
		|| BG_WeatherExposed( &cg_weatherGrid, cg.predictedPlayerState.origin ) ) ) {
		float speed = VectorLength( cg_weatherState.wind );
		float volume = Com_Clamp( 0.0f, 1.0f, ( speed - WIND_SOUND_MIN ) / ( WIND_SOUND_FULL - WIND_SOUND_MIN ) );
		vec3_t from, origin;

		if ( volume > 0.02f ) {
			VectorNormalize2( cg_weatherState.wind, from );
			VectorMA( cg.refdef.vieworg, -( 80.0f + 1250.0f * ( 1.0f - 0.85f * volume ) ), from, origin );
			trap_S_AddRealLoopingSound( ATMOSPHERIC_WIND_SOUND_ENTITY, origin, vec3_origin, cgs.media.weatherWindLoopSound );
		}
	}
}

static qboolean CG_AtmosphericInViewCone( const vec3_t point, float conePadding )
{
	vec3_t distance;
	float yaw, halfFov;

	VectorSubtract( point, cg.refdef.vieworg, distance );
	yaw = vectoyaw( distance );
	halfFov = (cg.refdef.fov_x * 0.5f) + conePadding;

	return fabs( AngleDifference( cg.refdefViewAngles[YAW], yaw ) ) <= halfFov;
}

// the zone of a point is the kind of weather, if it falls there now
static int CG_AtmosphericResolveZone( int type, const vec3_t point )
{
	if ( type < 0 || type >= NUM_ATMOSPHERIC_TYPES || !cg_atmZones[type].active ) {
		return -1;
	}
	if ( !BG_WeatherExposed( &cg_weatherGrid, point ) ) {
		return -1;
	}

	return type;
}

static qboolean CG_AtmosphericZoneSplashesEnabled( int zoneId )
{
	return zoneId == 0;		// rain
}

static float CG_AtmosphericDeterministic01( int zoneId, int particleId, int salt )
{
	unsigned int seed;

	seed = (unsigned int)( zoneId + 1 ) * 73856093u;
	seed ^= (unsigned int)( particleId + 1 ) * 19349663u;
	seed ^= (unsigned int)( cg.time / 100 ) * 83492791u;
	seed ^= (unsigned int)salt * 2654435761u;

	return (float)( seed & 0x00ffffff ) / (float)0x01000000;
}

static float CG_AtmosphericDeterministicCRandom( int zoneId, int particleId, int salt )
{
	return (2.0f * CG_AtmosphericDeterministic01( zoneId, particleId, salt )) - 1.0f;
}

static int CG_AtmosphericBudget( cg_atmosphericEffect_t *cg_atmFx )
{
	const cg_atmosphericProfile_t *profile;
	float fps, fpsScale, fovScale, targetScale;
	float budget;

	profile = CG_AtmosphericProfile();
	fps = ( cg.frametime > 0 ) ? ( 1000.0f / cg.frametime ) : profile->optimalFps;
	fpsScale = fps / profile->optimalFps;
	if ( fpsScale < ( profile->minFps / profile->optimalFps ) ) {
		fpsScale = profile->minFps / profile->optimalFps;
	} else if ( fpsScale > 1.15f ) {
		fpsScale = 1.15f;
	}

	fovScale = profile->fovBaseline / cg.refdef.fov_x;
	if ( fovScale < 0.7f ) {
		fovScale = 0.7f;
	} else if ( fovScale > 1.2f ) {
		fovScale = 1.2f;
	}

	targetScale = profile->budgetScale * fpsScale * fovScale;
	if ( cg_atmFx->smoothedBudgetScale <= 0.0f ) {
		cg_atmFx->smoothedBudgetScale = targetScale;
	} else {
		cg_atmFx->smoothedBudgetScale += ( targetScale - cg_atmFx->smoothedBudgetScale ) * 0.08f;
	}

	budget = cg_atmFx->numDrops * cg_atmFx->smoothedBudgetScale;
	if ( budget < 8 ) {
		budget = 8;
	}
	if ( budget > cg_atmFx->numDrops ) {
		budget = cg_atmFx->numDrops;
	}

	return (int)budget;
}

/*
**  Render utility functions
*/

void CG_EffectMark(  	qhandle_t markShader, const vec3_t origin, const vec3_t dir, float alpha, float radius ) {
	// 'quick' version of the CG_ImpactMark function

	vec3_t			axis[3];
	float			texCoordScale;
	vec3_t			originalPoints[4];
	byte			colors[4];
	int				i;
	polyVert_t		*v;
	polyVert_t		verts[4];

	if ( !cg_addMarks.integer ) {
		return;
	}

	if ( radius <= 0 ) {
		CG_Error( "CG_EffectMark called with <= 0 radius" );
	}

	// create the texture axis
	VectorNormalize2( dir, axis[0] );
	PerpendicularVector( axis[1], axis[0] );
	VectorSet( axis[2], 1, 0, 0 );  	  	  	// This is _wrong_, but the function is for water anyway (i.e. usually flat)
	CrossProduct( axis[0], axis[2], axis[1] );

	texCoordScale = 0.5 * 1.0 / radius;

	// create the full polygon
	for ( i = 0 ; i < 3 ; i++ ) {
		originalPoints[0][i] = origin[i] - radius * axis[1][i] - radius * axis[2][i];
		originalPoints[1][i] = origin[i] + radius * axis[1][i] - radius * axis[2][i];
		originalPoints[2][i] = origin[i] + radius * axis[1][i] + radius * axis[2][i];
		originalPoints[3][i] = origin[i] - radius * axis[1][i] + radius * axis[2][i];
	}

	colors[0] = 127;
	colors[1] = 127;
	colors[2] = 127;
	colors[3] = alpha * 255;

	for ( i = 0, v = verts ; i < 4 ; i++, v++ ) {
		vec3_t  	  	delta;

		VectorCopy( originalPoints[i], v->xyz );

		VectorSubtract( v->xyz, origin, delta );
		v->st[0] = 0.5 + DotProduct( delta, axis[1] ) * texCoordScale;
		v->st[1] = 0.5 + DotProduct( delta, axis[2] ) * texCoordScale;
		*(int *)v->modulate = *(int *)colors;
	}

	trap_R_AddPolyToScene( markShader, 4, verts );
}

/*
**  	Raindrop management functions
*/

static qboolean CG_RainParticleCheckVisible( int type, cg_atmosphericParticle_t *particle )
{
	// Check the raindrop is visible and still going, wrapping if necessary.

	float		moved;
	vec3_t		distance;
// Q3Rally Code Start
	float			angle, dist;
	float			maxDistance;
	const cg_atmosphericProfile_t	*profile;
	cg_atmosphericEffect_t	*cg_atmFx;

	cg_atmFx = &cg_atmFxList[type];
	profile = CG_AtmosphericProfile();
	maxDistance = profile->maxDistance;
// END

	if( !particle || !particle->active )
		return( qfalse );
	if ( particle->impacted ) {
		particle->active = qfalse;
		return qfalse;
	}

	moved = (cg.time - cg_atmFx->lastRainTime) * 0.001;  	// Units moved since last frame
	VectorMA( particle->pos, moved, particle->delta, particle->pos );
	if( particle->pos[2] + ATMOSPHERIC_CUTHEIGHT < particle->minz )
		return( particle->active = qfalse );

// Q3Rally Code Start - if the particle has left our view then move it back into our view
//	VectorSubtract( cg.refdef.vieworg, particle->pos, distance );
//	if( sqrt( distance[0] * distance[0] + distance[1] * distance[1] ) > MAX_ATMOSPHERIC_DISTANCE )
//		return( particle->active = qfalse );
	VectorSubtract( particle->pos, cg.refdef.vieworg, distance );

	if( sqrt( distance[0] * distance[0] + distance[1] * distance[1] ) > maxDistance
		|| !CG_AtmosphericInViewCone( particle->pos, profile->conePadding )
	){
		angle = (cg.refdefViewAngles[YAW] + CG_AtmosphericDeterministicCRandom( particle->zoneId, particle->id, 17 ) * cg.refdef.fov_x * 0.5f) * M_PI / 180.0f;
		dist = 20 + (maxDistance - 20) * (CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 31 ) * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 37 ));

//		Com_Printf("viewyaw %f, old yaw %f, diff %f, new yaw %f\n", viewyaw, yaw, AngleDifference(viewyaw, yaw), angle / M_PI * 180.0f);

		particle->pos[0] = cg.refdef.vieworg[0] + cos(angle) * dist;
		particle->pos[1] = cg.refdef.vieworg[1] + sin(angle) * dist;
		particle->zoneId = CG_AtmosphericResolveZone( type, particle->pos );
	}

	if ( CG_PointContents( particle->pos, ENTITYNUM_NONE ) == CONTENTS_SOLID ){
		particle->active = qfalse;
		return( qfalse );
	}

	if ( particle->zoneId < 0 ) {
		particle->zoneId = CG_AtmosphericResolveZone( type, particle->pos );
	}

	if ( particle->zoneId >= 0 ) {
		return qtrue;
	}

//	return( qtrue );
	particle->active = qfalse;
	return( qfalse );
// END
}

static qboolean CG_RainParticleGenerate( int type, cg_atmosphericParticle_t *particle, vec3_t currvec, float currweight )
{
  	// Attempt to 'spot' a raindrop somewhere below a sky texture.

	float		angle, distance, origz;
	vec3_t		testpoint, testend;
	trace_t		tr;

// Q3Rally Code Start
	int				zoneId;
	const cg_atmosphericProfile_t	*profile;
	cg_atmosphericEffect_t	*cg_atmFx;

	cg_atmFx = &cg_atmFxList[type];

//	angle = random() * 2*M_PI;
//	distance = 20 + MAX_ATMOSPHERIC_DISTANCE * random();

	profile = CG_AtmosphericProfile();
	angle = (cg.refdefViewAngles[YAW] + CG_AtmosphericDeterministicCRandom( particle->zoneId, particle->id, 1 ) * cg.refdef.fov_x * 0.5f) * M_PI / 180.0f;
	distance = 20 + profile->maxDistance * (CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 2 ) * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 3 ));
// END

// Q3Rally Code Start
//	testpoint[0] = testend[0] = cg.refdef.vieworg[0] + sin(angle) * distance;
//	testpoint[1] = testend[1] = cg.refdef.vieworg[1] + cos(angle) * distance;
	testpoint[0] = testend[0] = cg.refdef.vieworg[0] + cos(angle) * distance;
	testpoint[1] = testend[1] = cg.refdef.vieworg[1] + sin(angle) * distance;
// END
  	testpoint[2] = origz = cg.refdef.vieworg[2];
	testend[2] = testpoint[2] + MAX_ATMOSPHERIC_HEIGHT;

// Q3Rally Code Start
	zoneId = CG_AtmosphericResolveZone( type, testpoint );
	if ( zoneId < 0 )
		return qfalse;
	if ( particle->id >= cg_atmZones[zoneId].numParticles )
		return qfalse;
	particle->zoneId = zoneId;
// END

	while( 1 )
	{
		if( testpoint[2] >= MAX_ATMOSPHERIC_HEIGHT )
			return( qfalse );
		if( testend[2] >= MAX_ATMOSPHERIC_HEIGHT )
			testend[2] = MAX_ATMOSPHERIC_HEIGHT - 1;
		CG_Trace( &tr, testpoint, NULL, NULL, testend, ENTITYNUM_NONE, MASK_SOLID|MASK_WATER );
		if( tr.startsolid )  	  	  	// Stuck in something, skip over it.
		{
			testpoint[2] += 64;
			testend[2] = testpoint[2] + MAX_ATMOSPHERIC_HEIGHT;
		}
		else if( tr.fraction == 1 )  	  	// Didn't hit anything, we're (probably) outside the world
			return( qfalse );
		else if( BG_WeatherIsSky( &cg_weatherGrid, &tr ) )  	// Hit sky, this is where we start.
			break;
		else return( qfalse );
	}

// Q3Rally Code Start
//	if drawing snow start drawing it a little lower because it falls too slowly
	VectorCopy(tr.endpos, testpoint);
	testpoint[2] -= 10;
	testend[2] = origz + (tr.fraction * MAX_ATMOSPHERIC_HEIGHT * (CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 4 ) * 0.8f + 0.2f)) - 10;

	CG_Trace( &tr, testpoint, NULL, NULL, testend, ENTITYNUM_NONE, MASK_SOLID|MASK_WATER );
	if ( tr.fraction != 1 ){
		return qfalse;
	}
// END

	particle->active = qtrue;
	particle->impacted = qfalse;
	particle->colour[0] = 0.6f + 0.2f * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 5 );
	particle->colour[1] = 0.6f + 0.2f * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 6 );
  	particle->colour[2] = 0.6f + 0.2f * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 7 );
	VectorCopy( tr.endpos, particle->pos );
	VectorCopy( currvec, particle->delta );
	particle->delta[2] += CG_AtmosphericDeterministicCRandom( particle->zoneId, particle->id, 8 ) * 100;
	VectorNormalize2( particle->delta, particle->deltaNormalized );
	particle->height = ATMOSPHERIC_RAIN_HEIGHT + CG_AtmosphericDeterministicCRandom( particle->zoneId, particle->id, 9 ) * 100;
	particle->weight = currweight;
	particle->effectshader = &cg_atmFx->effectshaders[0];

	distance =  	((float)(tr.endpos[2] - MIN_ATMOSPHERIC_HEIGHT)) / -particle->delta[2];
	VectorMA( tr.endpos, distance, particle->delta, testend );

	CG_Trace( &tr, particle->pos, NULL, NULL, testend, ENTITYNUM_NONE, MASK_SOLID|MASK_WATER );
	particle->minz = tr.endpos[2];
	tr.endpos[2]--;
	VectorCopy( tr.plane.normal, particle->surfacenormal );
	particle->surface = tr.surfaceFlags;
	particle->contents = CG_PointContents( tr.endpos, ENTITYNUM_NONE );

	return( qtrue );
}

static void CG_RainParticleRender( int type, cg_atmosphericParticle_t *particle )
{
	// Draw a raindrop

	vec3_t			forward, right;
	polyVert_t		verts[4];
	vec2_t			line;
	float			len, frac;
	float			dist, distanceFade;
	byte			colour;
	vec3_t			start, finish;
	cg_atmosphericEffect_t	*cg_atmFx;
	const cg_atmosphericProfile_t	*profile;

	cg_atmFx = &cg_atmFxList[type];
	profile = CG_AtmosphericProfile();

	if( !particle->active )
		return;

	VectorCopy( particle->pos, start );
	len = particle->height;
	if( start[2] <= particle->minz )
	{
		// Stop rain going through surfaces.
		len = particle->height - particle->minz + start[2];
		VectorMA( start, len - particle->height, particle->deltaNormalized, start );

// Q3Rally Code Start - replaced with a single cvar
//		if( !cg_lowEffects.integer )
		if( !atmFlip && profile->splash && !particle->impacted && CG_AtmosphericZoneSplashesEnabled( particle->zoneId ) )
// END
		{
			frac = 0.65f + 0.35f * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 41 );
			// Splash effects on different surfaces
			if( particle->contents & (CONTENTS_WATER|CONTENTS_SLIME) )
			{
				// Water splash
				if( cg_atmFx->effectwatershader )
					CG_EffectMark( cg_atmFx->effectwatershader, start, particle->surfacenormal, 0.28f * frac, 3.0f + 3.0f * frac );
			}
			else if( !(particle->contents & CONTENTS_LAVA) && !(particle->surface & (SURF_NODAMAGE|SURF_NOIMPACT|SURF_NOMARKS|SURF_SKY)) )
			{
				// Solid splash
				if( cg_atmFx->effectlandshader )
					CG_ImpactMark( cg_atmFx->effectlandshader, start, particle->surfacenormal,
						CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 43 ) * 360.0f,
						1, 1, 1, 0.32f * frac, qfalse, 1.5f + frac, qtrue );
			}
		}
		if ( !atmFlip ) {
			particle->impacted = qtrue;
		}
	}
	if( len <= 0 )
		return;

	VectorCopy( particle->deltaNormalized, forward );
	if ( atmFlip ) {
		forward[0] = -forward[0];
		forward[1] = -forward[1];
		CG_AtmosphericFlip( start );
	}
	VectorMA( start, -len, forward, finish );

	line[0] = DotProduct( forward, atmView->viewaxis[1] );
	line[1] = DotProduct( forward, atmView->viewaxis[2] );

	VectorScale( atmView->viewaxis[1], line[1], right );
	VectorMA( right, -line[0], atmView->viewaxis[2], right );
	VectorNormalize( right );

	VectorSubtract( start, atmView->vieworg, forward );
	dist = VectorLength( forward );
	distanceFade = 1.0f - ( dist / profile->maxDistance );
	if ( distanceFade < 0.15f ) {
		distanceFade = 0.15f;
	} else if ( distanceFade > 1.0f ) {
		distanceFade = 1.0f;
	}
	colour = (byte)( 255.0f * particle->colour[0] );

	VectorMA( finish, particle->weight, right, verts[0].xyz );
	verts[0].st[0] = 1;
	verts[0].st[1] = 0;
	verts[0].modulate[0] = colour;
	verts[0].modulate[1] = colour;
	verts[0].modulate[2] = colour;
	verts[0].modulate[3] = 0;

	VectorMA( finish, -particle->weight, right, verts[1].xyz );
	verts[1].st[0] = 0;
	verts[1].st[1] = 0;
	verts[1].modulate[0] = colour;
	verts[1].modulate[1] = colour;
	verts[1].modulate[2] = colour;
	verts[1].modulate[3] = 0;

	VectorMA( start, -particle->weight, right, verts[2].xyz );
	verts[2].st[0] = 0;
	verts[2].st[1] = 1;
	verts[2].modulate[0] = colour;
	verts[2].modulate[1] = colour;
	verts[2].modulate[2] = colour;
	verts[2].modulate[3] = (byte)( 190.0f * distanceFade );

	VectorMA( start, particle->weight, right, verts[3].xyz );
	verts[3].st[0] = 1;
	verts[3].st[1] = 1;
	verts[3].modulate[0] = colour;
	verts[3].modulate[1] = colour;
	verts[3].modulate[2] = colour;
	verts[3].modulate[3] = (byte)( 190.0f * distanceFade );

	trap_R_AddPolyToScene( *particle->effectshader, 4, verts );
}

/*
**  	Snow management functions
*/

static qboolean CG_SnowParticleGenerate( int type, cg_atmosphericParticle_t *particle, vec3_t currvec, float currweight )
{
	// Attempt to 'spot' a raindrop somewhere below a sky texture.

	float		angle, distance, origz;
	vec3_t		testpoint, testend;
	trace_t		tr;

// Q3Rally Code Start
	int				zoneId;
	const cg_atmosphericProfile_t	*profile;
	cg_atmosphericEffect_t	*cg_atmFx;

	cg_atmFx = &cg_atmFxList[type];

//	angle = random() * 2*M_PI;
//	distance = 20 + MAX_ATMOSPHERIC_DISTANCE * random();

	profile = CG_AtmosphericProfile();
	angle = (cg.refdefViewAngles[YAW] + CG_AtmosphericDeterministicCRandom( particle->zoneId, particle->id, 11 ) * cg.refdef.fov_x * 0.5f) * M_PI / 180.0f;
	distance = 20 + profile->maxDistance * (CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 12 ) * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 13 ));
// END
	

// Q3Rally Code Start - cos is x, not y
//	testpoint[0] = testend[0] = cg.refdef.vieworg[0] + sin(angle) * distance;
//	testpoint[1] = testend[1] = cg.refdef.vieworg[1] + cos(angle) * distance;
	testpoint[0] = testend[0] = cg.refdef.vieworg[0] + cos(angle) * distance;
	testpoint[1] = testend[1] = cg.refdef.vieworg[1] + sin(angle) * distance;
// END
	testpoint[2] = origz = cg.refdef.vieworg[2];
	testend[2] = testpoint[2] + MAX_ATMOSPHERIC_HEIGHT;

// Q3Rally Code Start
	zoneId = CG_AtmosphericResolveZone( type, testpoint );
	if ( zoneId < 0 )
		return qfalse;
	if ( particle->id >= cg_atmZones[zoneId].numParticles )
		return qfalse;
	particle->zoneId = zoneId;
// END

	while( 1 )
	{
		if( testpoint[2] >= MAX_ATMOSPHERIC_HEIGHT )
			return( qfalse );
		if( testend[2] >= MAX_ATMOSPHERIC_HEIGHT )
			testend[2] = MAX_ATMOSPHERIC_HEIGHT - 1;

		CG_Trace( &tr, testpoint, NULL, NULL, testend, ENTITYNUM_NONE, MASK_SOLID|MASK_WATER );
		if( tr.startsolid )  	  	  	// Stuck in something, skip over it.
		{
			testpoint[2] += 64;
			testend[2] = testpoint[2] + MAX_ATMOSPHERIC_HEIGHT;
		}
		else if( tr.fraction == 1 )  	  	// Didn't hit anything, we're (probably) outside the world
			return( qfalse );
		else if( BG_WeatherIsSky( &cg_weatherGrid, &tr ) )  	// Hit sky, this is where we start.
			break;
		else return( qfalse );
	}

// Q3Rally Code Start
//	if drawing snow start drawing it a little lower because it falls too slowly
	VectorCopy(tr.endpos, testpoint);
	testpoint[2] -= 10;
	testend[2] = origz + (tr.fraction * MAX_ATMOSPHERIC_HEIGHT * (CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 14 ) * 0.8f + 0.2f)) - 10;

	CG_Trace( &tr, testpoint, NULL, NULL, testend, ENTITYNUM_NONE, MASK_SOLID|MASK_WATER );
	if ( tr.fraction != 1 ){
		return qfalse;
	}
// END

	particle->active = qtrue;
	particle->impacted = qfalse;
	particle->colour[0] = 0.6f + 0.2f * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 15 );
	particle->colour[1] = 0.6f + 0.2f * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 16 );
	particle->colour[2] = 0.6f + 0.2f * CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 17 );
	VectorCopy( tr.endpos, particle->pos );
	VectorCopy( currvec, particle->delta );
	particle->delta[2] += CG_AtmosphericDeterministicCRandom( particle->zoneId, particle->id, 18 ) * 25;
	VectorNormalize2( particle->delta, particle->deltaNormalized );
	particle->height = ATMOSPHERIC_SNOW_HEIGHT + CG_AtmosphericDeterministicCRandom( particle->zoneId, particle->id, 19 ) * 8;
	particle->weight = particle->height * 0.5f;
	particle->phase = CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 21 ) * 2.0f * M_PI;
	particle->tumbleSpeed = 0.7f + CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 22 ) * 1.8f;
	particle->lateralAmplitude = 6.0f + CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 23 ) * 20.0f;
	particle->effectshader = &cg_atmFx->effectshaders[ (int)(CG_AtmosphericDeterministic01( particle->zoneId, particle->id, 20 ) * cg_atmFx->numEffectShaders) % cg_atmFx->numEffectShaders ];

	distance =  	((float)(tr.endpos[2] - MIN_ATMOSPHERIC_HEIGHT)) / -particle->delta[2];
	VectorMA( tr.endpos, distance, particle->delta, testend );
	CG_Trace( &tr, particle->pos, NULL, NULL, testend, ENTITYNUM_NONE, MASK_SOLID|MASK_WATER );
	particle->minz = tr.endpos[2];
	tr.endpos[2]--;
	VectorCopy( tr.plane.normal, particle->surfacenormal );
	particle->surface = tr.surfaceFlags;
	particle->contents = CG_PointContents( tr.endpos, ENTITYNUM_NONE );

	return( qtrue );
}

static void CG_SnowParticleRender( int type, cg_atmosphericParticle_t *particle )
{
	// Draw a snowflake

	vec3_t			right, up;
	polyVert_t		verts[4];
	float			tumble, sinTumbling, cosTumbling, particleSize;
	float			dist, distanceFade;
	vec3_t			start, toViewer;
	byte			red, green, blue, alpha;
	const cg_atmosphericProfile_t	*profile;

	(void)type;

	if( !particle->active )
		return;

	profile = CG_AtmosphericProfile();
	VectorCopy( particle->pos, start );

	tumble = particle->phase + cg.time * 0.001f * particle->tumbleSpeed;
	sinTumbling = sin( tumble );
	cosTumbling = cos( tumble );

	start[0] += particle->lateralAmplitude * sinTumbling;
	start[1] += particle->lateralAmplitude * cos( tumble * 0.73f + particle->phase );

	if( start[2] <= particle->minz )
	{
		if ( !atmFlip ) {
			particle->impacted = qtrue;
		}
		return;
	}
	CG_AtmosphericFlip( start );

	VectorSubtract( start, atmView->vieworg, toViewer );
	dist = VectorLength( toViewer );
	distanceFade = 1.0f - ( dist / profile->maxDistance );
	if ( distanceFade < 0.2f ) {
		distanceFade = 0.2f;
	} else if ( distanceFade > 1.0f ) {
		distanceFade = 1.0f;
	}
	red = (byte)( 255.0f * particle->colour[0] );
	green = (byte)( 255.0f * particle->colour[1] );
	blue = (byte)( 255.0f * particle->colour[2] );
	alpha = (byte)( 230.0f * distanceFade );
	particleSize = particle->weight * ( 0.72f + 0.28f * fabs( cosTumbling ) );

	VectorScale( atmView->viewaxis[1], cosTumbling * particleSize, right );
	VectorMA( right, sinTumbling * particleSize, atmView->viewaxis[2], right );
	VectorScale( atmView->viewaxis[2], cosTumbling * particleSize, up );
	VectorMA( up, -sinTumbling * particleSize, atmView->viewaxis[1], up );

	VectorAdd( start, right, verts[0].xyz );
	VectorAdd( verts[0].xyz, up, verts[0].xyz );
	verts[0].st[0] = 1;
	verts[0].st[1] = 0;
	verts[0].modulate[0] = red;
	verts[0].modulate[1] = green;
	verts[0].modulate[2] = blue;
	verts[0].modulate[3] = alpha;

	VectorSubtract( start, right, verts[1].xyz );
	VectorAdd( verts[1].xyz, up, verts[1].xyz );
	verts[1].st[0] = 0;
	verts[1].st[1] = 0;
	verts[1].modulate[0] = red;
	verts[1].modulate[1] = green;
	verts[1].modulate[2] = blue;
	verts[1].modulate[3] = alpha;

	VectorSubtract( start, right, verts[2].xyz );
	VectorSubtract( verts[2].xyz, up, verts[2].xyz );
	verts[2].st[0] = 0;
	verts[2].st[1] = 1;
	verts[2].modulate[0] = red;
	verts[2].modulate[1] = green;
	verts[2].modulate[2] = blue;
	verts[2].modulate[3] = alpha;

	VectorAdd( start, right, verts[3].xyz );
	VectorSubtract( verts[3].xyz, up, verts[3].xyz );
	verts[3].st[0] = 1;
	verts[3].st[1] = 1;
	verts[3].modulate[0] = red;
	verts[3].modulate[1] = green;
	verts[3].modulate[2] = blue;
	verts[3].modulate[3] = alpha;

	trap_R_AddPolyToScene( *particle->effectshader, 4, verts );
}

// Q3Rally Code Start
/*
static void CG_EP_ParseFloats( char *floatstr, float *f1, float *f2 )
{
	// Parse the float or floats

	char	*middleptr;
	char	buff[64];

	Q_strncpyz( buff, floatstr, sizeof(buff) );
	for( middleptr = buff; *middleptr && *middleptr != ' '; middleptr++ );
	if( *middleptr )
	{
		*middleptr++ = 0;
		*f1 = atof( floatstr );
		*f2 = atof( middleptr );
	}
	else {
		*f1 = *f2 = atof( floatstr );
	}
}
void CG_EffectParse( const char *effectstr )
{
	// Split the string into it's component parts.

	float	bmin, bmax, cmin, cmax, gmin, gmax, bdrop, gdrop, wsplash, lsplash;
	int		count;
	char	*startptr, *eqptr, *endptr, *type;
	char	workbuff[128];

// Q3Rally Code Start
//	if( CG_AtmosphericKludge() )
//		return;
// END

	// Set up some default values
	cg_atmFx->baseVec[0] = cg_atmFx->baseVec[1] = 0;
	cg_atmFx->gustVec[0] = cg_atmFx->gustVec[1] = 100;
	bmin = 5;
	bmax = 10;
	cmin = 1;
	cmax = 1;
	gmin = 0;
	gmax = 2;
	bdrop = gdrop = 300;
	cg_atmFx->baseWeight = 0.7f;
	cg_atmFx->gustWeight = 1.5f;
	wsplash = 1;
	lsplash = 1;
	type = NULL;

	// Parse the parameter string
	Q_strncpyz( workbuff, effectstr, sizeof(workbuff) );
	for( startptr = workbuff; *startptr; )
	{
		for( eqptr = startptr; *eqptr && *eqptr != '=' && *eqptr != ','; eqptr++ );
		if( !*eqptr )
			break;  	  	  	// No more string
		if( *eqptr == ',' )
		{
			startptr = eqptr + 1;  	// Bad argument, continue
			continue;
		}
		*eqptr++ = 0;
		for( endptr = eqptr; *endptr && *endptr != ','; endptr++ );
		if( *endptr )
			*endptr++ = 0;

		if( !type )
		{
			if( Q_stricmp( startptr, "T" ) ) {
				cg_atmFx->numDrops = 0;
				CG_Printf( "Atmospheric effect must start with a type.\n" );
				return;
			}
			if( !Q_stricmp( eqptr, "RAIN" ) ) {
				type = "rain";
				cg_atmFx->ParticleCheckVisible = &CG_RainParticleCheckVisible;
				cg_atmFx->ParticleGenerate = &CG_RainParticleGenerate;
				cg_atmFx->ParticleRender = &CG_RainParticleRender;

				cg_atmFx->baseVec[2] = cg_atmFx->gustVec[2] = - ATMOSPHERIC_RAIN_SPEED;
			} else if( !Q_stricmp( eqptr, "SNOW" ) ) {
				type = "snow";
				cg_atmFx->ParticleCheckVisible = &CG_RainParticleCheckVisible;
				cg_atmFx->ParticleGenerate = &CG_SnowParticleGenerate;
				cg_atmFx->ParticleRender = &CG_SnowParticleRender;

				cg_atmFx->baseVec[2] = cg_atmFx->gustVec[2] = - ATMOSPHERIC_SNOW_SPEED;
			} else {
				cg_atmFx->numDrops = 0;
				CG_Printf( "Only effect type 'rain' and 'snow' are supported.\n" );
				return;
			}
		}
		else {
			if( !Q_stricmp( startptr, "B" ) )
				CG_EP_ParseFloats( eqptr, &bmin, &bmax );
			else if( !Q_stricmp( startptr, "C" ) )
				CG_EP_ParseFloats( eqptr, &cmin, &cmax );
			else if( !Q_stricmp( startptr, "G" ) )
				CG_EP_ParseFloats( eqptr, &gmin, &gmax );
			else if( !Q_stricmp( startptr, "BV" ) )
				CG_EP_ParseFloats( eqptr, &cg_atmFx->baseVec[0], &cg_atmFx->baseVec[1] );
			else if( !Q_stricmp( startptr, "GV" ) )
				CG_EP_ParseFloats( eqptr, &cg_atmFx->gustVec[0], &cg_atmFx->gustVec[1] );
			else if( !Q_stricmp( startptr, "W" ) )
				CG_EP_ParseFloats( eqptr, &cg_atmFx->baseWeight, &cg_atmFx->gustWeight );
			else if( !Q_stricmp( startptr, "S" ) )
				CG_EP_ParseFloats( eqptr, &wsplash, &lsplash );
			else if( !Q_stricmp( startptr, "D" ) )
				CG_EP_ParseFloats( eqptr, &bdrop, &gdrop );
			else CG_Printf( "Unknown effect key '%s'.\n", startptr );
		}
		startptr = endptr;
	}

	if( !type )
	{
		// No effects

		cg_atmFx->numDrops = -1;
		return;
	}
  		
	cg_atmFx->baseMinTime = 1000 * bmin;
	cg_atmFx->baseMaxTime = 1000 * bmax;
	cg_atmFx->changeMinTime = 1000 * cmin;
	cg_atmFx->changeMaxTime = 1000 * cmax;
	cg_atmFx->gustMinTime = 1000 * gmin;
	cg_atmFx->gustMaxTime = 1000 * gmax;
	cg_atmFx->baseDrops = bdrop;
	cg_atmFx->gustDrops = gdrop;
	cg_atmFx->waterSplash = wsplash;
	cg_atmFx->landSplash = lsplash;

	cg_atmFx->numDrops = (cg_atmFx->baseDrops > cg_atmFx->gustDrops) ? cg_atmFx->baseDrops : cg_atmFx->gustDrops;
	if( cg_atmFx->numDrops > MAX_ATMOSPHERIC_PARTICLES )
		cg_atmFx->numDrops = MAX_ATMOSPHERIC_PARTICLES;

	// Load graphics

	// Rain
	if( type == "rain" ) {
		cg_atmFx->numEffectShaders = 1;
		if( !(cg_atmFx->effectshaders[0] = trap_R_RegisterShader( "gfx/atmosphere/raindrop" )) )
			cg_atmFx->effectshaders[0] = -1;
		if( cg_atmFx->waterSplash )
			cg_atmFx->effectwatershader = trap_R_RegisterShader( "gfx/atmosphere/raindropwater" );
		if( cg_atmFx->landSplash )
			cg_atmFx->effectlandshader = trap_R_RegisterShader( "gfx/atmosphere/raindropsolid" );

	// Snow
	} else if( type == "snow" ) {
		for( cg_atmFx->numEffectShaders = 0; cg_atmFx->numEffectShaders < 6; cg_atmFx->numEffectShaders++ ) {
			if( !( cg_atmFx->effectshaders[cg_atmFx->numEffectShaders] = trap_R_RegisterShader( va("gfx/atmosphere/snowflake0%i", cg_atmFx->numEffectShaders ) ) ) )
				cg_atmFx->effectshaders[cg_atmFx->numEffectShaders] = -1;  	// we had some kind of a problem
		}
		cg_atmFx->waterSplash = 0;
		cg_atmFx->landSplash = 0;

	// This really should never happen
	} else
		cg_atmFx->numEffectShaders = 0;

	// Initialise atmospheric effect to prevent all particles falling at the start
	for( count = 0; count < cg_atmFx->numDrops; count++ )
		cg_atmFx->particles[count].nextDropTime = ATMOSPHERIC_DROPDELAY + (rand() % ATMOSPHERIC_DROPDELAY);

	CG_EffectGust();
}
*/
// END

// Q3Rally Code Start
static void CG_Atmospheric_SetParticles( int type, int numParticles, qboolean disableSplashes ){
	int		count, oldNumDrops;
	qboolean firstInitialization;
	cg_atmosphericEffect_t	*cg_atmFx;

	if ( type < 0 || type >= NUM_ATMOSPHERIC_TYPES || numParticles <= 0 ) {
		return;
	}

	cg_atmFx = &cg_atmFxList[type];
	firstInitialization = !cg_atmFx->initialized;
	oldNumDrops = cg_atmFx->numDrops;

	if ( firstInitialization ) {
		// Set up some default values
		cg_atmFx->baseVec[0] = cg_atmFx->baseVec[1] = 0;
		cg_atmFx->gustVec[0] = 0;
		cg_atmFx->gustVec[1] = 100;
		cg_atmFx->baseMinTime = 5000;
		cg_atmFx->baseMaxTime = 10000;
		cg_atmFx->changeMinTime = 500;
		cg_atmFx->changeMaxTime = 500;
		cg_atmFx->gustMinTime = 500;
		cg_atmFx->gustMaxTime = 2000;
		cg_atmFx->baseWeight = 1.0f;
		cg_atmFx->gustWeight = 2.0f;
		cg_atmFx->smoothedBudgetScale = 0.0f;
		cg_atmFx->initialized = qtrue;
	}

	if ( numParticles > MAX_ATMOSPHERIC_PARTICLES ) {
		numParticles = MAX_ATMOSPHERIC_PARTICLES;
	}
	if ( numParticles > cg_atmFx->numDrops ) {
		cg_atmFx->numDrops = numParticles;
	}
	cg_atmFx->baseDrops = cg_atmFx->numDrops;
	cg_atmFx->gustDrops = cg_atmFx->numDrops;

	// Rain
	if( type == 0 ) {
		cg_atmFx->ParticleCheckVisible = &CG_RainParticleCheckVisible;
		cg_atmFx->ParticleGenerate = &CG_RainParticleGenerate;
		cg_atmFx->ParticleRender = &CG_RainParticleRender;
		cg_atmFx->baseVec[2] = cg_atmFx->gustVec[2] = - ATMOSPHERIC_RAIN_SPEED;

		if ( firstInitialization ) {
			cg_atmFx->numEffectShaders = 1;
			if( !(cg_atmFx->effectshaders[0] = trap_R_RegisterShader( "gfx/atmosphere/raindrop" )) )
				cg_atmFx->effectshaders[0] = -1;
		}
		if ( !disableSplashes ) {
			cg_atmFx->waterSplash = qtrue;
			cg_atmFx->landSplash = qtrue;
		}
		if( cg_atmFx->waterSplash && !cg_atmFx->effectwatershader )
			cg_atmFx->effectwatershader = trap_R_RegisterShader( "gfx/atmosphere/raindropwater" );
		if( cg_atmFx->landSplash && !cg_atmFx->effectlandshader )
			cg_atmFx->effectlandshader = trap_R_RegisterShader( "gfx/atmosphere/raindropsolid" );
	}
	// Snow
	else {
		cg_atmFx->ParticleCheckVisible = &CG_RainParticleCheckVisible;
		cg_atmFx->ParticleGenerate = &CG_SnowParticleGenerate;
		cg_atmFx->ParticleRender = &CG_SnowParticleRender;
		cg_atmFx->baseVec[2] = cg_atmFx->gustVec[2] = - ATMOSPHERIC_SNOW_SPEED;

		if ( firstInitialization ) {
			for( cg_atmFx->numEffectShaders = 0; cg_atmFx->numEffectShaders < 6; cg_atmFx->numEffectShaders++ ) {
				if( !( cg_atmFx->effectshaders[cg_atmFx->numEffectShaders] = trap_R_RegisterShader( va("gfx/atmosphere/snowflake0%i", cg_atmFx->numEffectShaders ) ) ) )
					cg_atmFx->effectshaders[cg_atmFx->numEffectShaders] = -1;  	// we had some kind of a problem
			}
		}
		cg_atmFx->waterSplash = 0;
		cg_atmFx->landSplash = 0;
	}

	for( count = oldNumDrops; count < cg_atmFx->numDrops; count++ ){
		cg_atmFx->particles[count].id = count;
		cg_atmFx->particles[count].zoneId = -1;
		cg_atmFx->particles[count].active = qfalse;
		cg_atmFx->particles[count].impacted = qfalse;
		cg_atmFx->particles[count].nextDropTime = ATMOSPHERIC_DROPDELAY + (rand() % ATMOSPHERIC_DROPDELAY);
	}

}
// END

/*
** Main render loop
*/

void CG_AddAtmosphericEffects()
{
	// Add atmospheric effects (e.g. rain, snow etc.) to view

	int curr, max, currnum;
	cg_atmosphericParticle_t *particle;
	vec3_t currvec;
	float currweight;
	cg_atmosphericEffect_t	*cg_atmFx;
	int		i, remainingPolys;
	const cg_atmosphericProfile_t	*profile;

// Q3Rally Code Start
	atmView = &cg.refdef;
	atmFlip = qfalse;
	memset( atmLastMax, 0, sizeof( atmLastMax ) );

	if ( !cg_atmosphericLevel.integer ) {
		for ( i = 0; i < NUM_ATMOSPHERIC_TYPES; i++ ) {
			cg_atmFxList[i].lastRainTime = cg.time;
		}
		return;
	}

	profile = CG_AtmosphericProfile();
	remainingPolys = ATMOSPHERIC_SCENE_POLY_BUDGET;
// END

	for (i = 0; i < NUM_ATMOSPHERIC_TYPES; i++){
		cg_atmFx = &cg_atmFxList[i];
		if( cg_atmFx->numDrops <= 0 || cg_atmFx->numEffectShaders == 0 ) continue;

// Q3Rally Code Start - adaptive budget
		max = CG_AtmosphericBudget( cg_atmFx );
		if ( max > remainingPolys ) {
			max = remainingPolys;
		}
		if ( max <= 0 ) {
			cg_atmFx->lastRainTime = cg.time;
			continue;
		}
		remainingPolys -= max;
		atmLastMax[i] = max;
// END
		// Q3Rally: the drops and flakes start with the wind of the weather
		// (the same for everybody); snow a little less (it would fly sideways)
		currvec[0] = cg_weatherState.wind[0] * ( i == 0 ? 1.0f : 0.6f );
		currvec[1] = cg_weatherState.wind[1] * ( i == 0 ? 1.0f : 0.6f );
		currvec[2] = cg_atmFx->baseVec[2];
		currweight = cg_atmFx->baseWeight;
		currnum = cg_atmFx->numDrops;
		if ( currnum > max ) {
			currnum = max;
		}
		for( curr = 0; curr < max; curr++ )
		{
			vec3_t toParticle;
			float distXY;

			particle = &cg_atmFx->particles[curr];
			if ( particle->active ) {
				VectorSubtract( particle->pos, cg.refdef.vieworg, toParticle );
				distXY = sqrt( toParticle[0] * toParticle[0] + toParticle[1] * toParticle[1] );
				if ( distXY > profile->maxDistance || !CG_AtmosphericInViewCone( particle->pos, profile->conePadding ) ) {
					particle->active = qfalse;
				}
			}
			if( !cg_atmFx->ParticleCheckVisible( i, particle ) )
			{
				// Effect has terminated / fallen from screen view

				if( !particle->nextDropTime )
				{
					// Stop rain being synchronized 
					particle->nextDropTime = rand() % ATMOSPHERIC_DROPDELAY;
				}
				else if( curr >= currnum || particle->nextDropTime > cg.time )
					continue;
				if( !cg_atmFx->ParticleGenerate( i, particle, currvec, currweight ) )
				{
					// Ensure it doesn't attempt to generate every frame, to prevent
					// 'clumping' when there's only a small sky area available.
					particle->nextDropTime = cg.time + ATMOSPHERIC_DROPDELAY;
					continue;
				}
			}

			cg_atmFx->ParticleRender( i, particle );
		}

		cg_atmFx->lastRainTime = cg.time;
	}
}

/*
=================
CG_AddAtmosphericEffectsToView

Q3Rally: the rain and snow of this frame again, for another view (the rear
view): the drops and flakes the main view has, turned half round about the
view's camera, the near ones only, and only where the weather reaches (not
into the tunnel the car has just left). Call after CG_AddAtmosphericEffects,
before rendering that view.
=================
*/
void CG_AddAtmosphericEffectsToView( const refdef_t *view )
{
	int i, curr, polys;
	cg_atmosphericEffect_t *cg_atmFx;
	cg_atmosphericParticle_t *particle;
	vec3_t point;

	if ( !cg_atmosphericLevel.integer ) {
		return;
	}

	atmView = view;
	atmFlip = qtrue;
	polys = 0;
	for ( i = 0; i < NUM_ATMOSPHERIC_TYPES && polys < ATMOSPHERIC_VIEW_POLY_BUDGET; i++ ) {
		cg_atmFx = &cg_atmFxList[i];
		if ( cg_atmFx->numEffectShaders == 0 ) {
			continue;
		}
		for ( curr = 0; curr < atmLastMax[i] && polys < ATMOSPHERIC_VIEW_POLY_BUDGET; curr++ ) {
			particle = &cg_atmFx->particles[curr];
			if ( !particle->active || particle->impacted ) {
				continue;
			}
			VectorCopy( particle->pos, point );
			CG_AtmosphericFlip( point );
			if ( Distance( point, view->vieworg ) > ATMOSPHERIC_VIEW_DISTANCE
				|| !BG_WeatherExposed( &cg_weatherGrid, point ) ) {
				continue;
			}
			cg_atmFx->ParticleRender( i, particle );
			polys++;
		}
	}
	atmView = &cg.refdef;
	atmFlip = qfalse;
}

/*
===============================================================================

Q3Rally: THE WEATHER FOR THE HUD, THE NEXT SHOWER, THUNDERSTORMS

===============================================================================
*/

static int		cg_weatherNextType;		// the next shower (CS_WEATHERNEXT), WEATHER_NONE: none
static int		cg_weatherNextTime;		// level time it starts to build up

void CG_WeatherNextModified( void )
{
	char buf[64], *p;

	Q_strncpyz( buf, CG_ConfigString( CS_WEATHERNEXT ), sizeof( buf ) );
	p = buf;
	cg_weatherNextType = atoi( COM_Parse( &p ) );
	cg_weatherNextTime = atoi( COM_Parse( &p ) );
	if ( cg_weatherNextType != WEATHER_RAIN && cg_weatherNextType != WEATHER_SNOW ) {
		cg_weatherNextType = WEATHER_NONE;
	}
}

#define WEATHER_HUD_LOSS		0.03f		// grip the weather takes before the panel shows
#define WEATHER_HUD_FORECAST	60000		// a shower is announced this long before

/*
=================
CG_WeatherHud

What the HUD's weather panel shows: rain or snow falling on the car, or the
ground still wet or snowed in, with the grip the weather takes from the
surface under the car (BG_SurfaceGrip, as the physics has it); else the
next shower when it is a minute or less away. qfalse: nothing to show.
=================
*/
qboolean CG_WeatherHud( cgWeatherHud_t *h )
{
	const playerState_t *ps = &cg.predictedPlayerState;
	trace_t tr;
	vec3_t end;
	float wet, snow, dry, now, k;
	int flags;

	memset( h, 0, sizeof( *h ) );
	if ( !cg_weatherGrid.valid ) {
		return qfalse;
	}

	VectorCopy( ps->origin, end );
	end[2] -= 128.0f;
	CG_Trace( &tr, ps->origin, NULL, NULL, end, ps->clientNum, MASK_SOLID );
	flags = tr.fraction < 1.0f ? tr.surfaceFlags : 0;
	wet = CG_AtmosphericPointWet( tr.endpos );
	snow = CG_AtmosphericPointSnow( tr.endpos );
	if ( flags & SURF_WET ) {
		wet = 1.0f;		// always wet: not the weather
	}
	BG_SurfaceGrip( flags, ( flags & SURF_WET ) ? 1.0f : 0.0f, 0.0f, &dry, &k );
	BG_SurfaceGrip( flags, wet, snow, &now, &k );
	h->loss = dry > 0.0f ? Com_Clamp( 0.0f, 1.0f, 1.0f - now / dry ) : 0.0f;

	if ( cg_weatherState.intensity > 0.1f && BG_WeatherExposed( &cg_weatherGrid, ps->origin ) ) {
		h->kind = cg_weatherState.anchor.type == WEATHER_SNOW ? WEATHERHUD_SNOW : WEATHERHUD_RAIN;
	} else if ( h->loss >= WEATHER_HUD_LOSS ) {
		h->kind = snow > 0.05f ? WEATHERHUD_SNOW_COVER : WEATHERHUD_WET;
	} else if ( cg_weatherNextType != WEATHER_NONE && cg_weatherNextTime > cg.time
		&& cg_weatherNextTime - cg.time <= WEATHER_HUD_FORECAST ) {
		h->kind = WEATHERHUD_FORECAST;
		h->nextType = cg_weatherNextType;
		h->nextMs = cg_weatherNextTime - cg.time;
	}
	return h->kind != WEATHERHUD_NONE;
}

/*
-----------------------------------------------------------------------------
Thunderstorms: in heavy rain, lightning now and then, with thunder after it,
later the further away it struck. The strikes follow from the weather
anchor and the time (the same for everybody, also in demos): per second
of level time a strike with a chance growing with the rain, at a moment
and a distance of its own. cg_lightning 0 leaves the flashes out (the
thunder stays).
-----------------------------------------------------------------------------
*/
#define LIGHTNING_RAIN		0.6f	// rain at least this hard
#define LIGHTNING_RATE		0.07f	// strikes per second in the heaviest rain
#define LIGHTNING_NEAR		800.0f	// metres: closer, the loud crack
#define LIGHTNING_MID		2000.0f	// closer, a rumble a mile off; further, far away
#define LIGHTNING_FAR		3500.0f
#define LIGHTNING_SOUND		343.0f	// metres per second
#define LIGHTNING_FLASH_MS	900

static float CG_LightningHash( int bucket, int salt )
{
	unsigned int seed;

	seed = (unsigned int)bucket * 2654435761u;
	seed ^= (unsigned int)cg_weatherState.anchor.startTime * 40503u;
	seed ^= (unsigned int)( salt + 1 ) * 83492791u;
	seed ^= seed >> 15;
	seed *= 2246822519u;
	seed ^= seed >> 13;
	return (float)( seed & 0x00ffffff ) / (float)0x01000000;
}

// the strike of a second of level time, if there is one: when, how far (metres)
static qboolean CG_LightningStrike( int bucket, int *flashTime, float *metres )
{
	float rain, chance;

	if ( cg_weatherState.anchor.type != WEATHER_RAIN || !cg_weatherGrid.valid || bucket < 0 ) {
		return qfalse;
	}
	rain = BG_WeatherIntensity( &cg_weatherState.anchor, bucket * 1000 );
	if ( rain < LIGHTNING_RAIN ) {
		return qfalse;
	}
	chance = LIGHTNING_RATE * ( rain - LIGHTNING_RAIN ) / ( 1.0f - LIGHTNING_RAIN );
	if ( CG_LightningHash( bucket, 0 ) >= chance ) {
		return qfalse;
	}
	*flashTime = bucket * 1000 + (int)( 1000.0f * CG_LightningHash( bucket, 1 ) );
	rain = CG_LightningHash( bucket, 2 );		/* more far ones than near ones */
	*metres = 150.0f + ( LIGHTNING_FAR - 150.0f ) * rain * sqrt( rain );
	return qtrue;
}

/*
=================
CG_LightningFlash

How bright the lightning lights the picture now, 0 to 1: a bright flash and
a flicker after it, fainter the further away, and under a roof only what
comes in.
=================
*/
float CG_LightningFlash( void )
{
	int bucket, flashTime, dt;
	float metres, strength, e, best = 0.0f;

	if ( !cg_lightning.integer || !cg_atmosphericLevel.integer ) {
		return 0.0f;
	}
	for ( bucket = ( cg.time - LIGHTNING_FLASH_MS ) / 1000; bucket <= cg.time / 1000; bucket++ ) {
		if ( !CG_LightningStrike( bucket, &flashTime, &metres ) ) {
			continue;
		}
		dt = cg.time - flashTime;
		if ( dt < 0 || dt > LIGHTNING_FLASH_MS ) {
			continue;
		}
		strength = 1.0f - 0.7f * metres / LIGHTNING_FAR;
		e = exp( -dt / 60.0f );												// the strike
		e += 0.7f * exp( -( ( dt - 190.0f ) * ( dt - 190.0f ) ) / 2500.0f );	// it flickers
		e += 0.35f * exp( -( ( dt - 420.0f ) * ( dt - 420.0f ) ) / 4000.0f );
		if ( e * strength > best ) {
			best = e * strength;
		}
	}
	if ( best > 0.0f && !BG_WeatherExposed( &cg_weatherGrid, cg.refdef.vieworg ) ) {
		best *= 0.3f;
	}
	return Com_Clamp( 0.0f, 1.0f, best );
}

// every frame: the thunder of the strikes whose sound arrives now
static void CG_LightningThunder( void )
{
	int bucket, flashTime, arrives;
	float metres;

	if ( !cg_thunderChecked || cg.time < cg_thunderChecked || cg.time - cg_thunderChecked > 2000 ) {
		cg_thunderChecked = cg.time;	// a new level, a jump in a demo: from now on
		return;
	}
	for ( bucket = ( cg_thunderChecked - 12000 ) / 1000; bucket <= cg.time / 1000; bucket++ ) {
		if ( !CG_LightningStrike( bucket, &flashTime, &metres ) ) {
			continue;
		}
		arrives = flashTime + (int)( 1000.0f * metres / LIGHTNING_SOUND );
		if ( arrives > cg_thunderChecked && arrives <= cg.time ) {
			trap_S_StartLocalSound( metres < LIGHTNING_NEAR ? cgs.media.thunderNearSound
				: metres < LIGHTNING_MID ? cgs.media.thunderMidSound : cgs.media.thunderFarSound, CHAN_LOCAL_SOUND );
		}
	}
	cg_thunderChecked = cg.time;
}
