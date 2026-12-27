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

/* Race intro camera generated from the active map's BPD spline. */

#include "cg_local.h"
#include "../game/bg_bpd_path.h"

/* ------------------------------------------------------------------ */
/* Constants                                                           */
/* ------------------------------------------------------------------ */

#define CG_MAX_INTRO_BPD_ROUTE_FRAMES 4096
#define CG_MAX_INTRO_BPD_POINTS 128
#define CG_MAX_INTRO_BPD_FILE_SIZE ( 64 * 1024 )

/* ------------------------------------------------------------------ */
/* Local types                                                         */
/* ------------------------------------------------------------------ */

typedef struct {
	int		timeMs;
	float		distance;
	vec3_t	origin;
	vec3_t	angles;
} cgIntroBpdFrame_t;

typedef struct {
	int		id;
	int		order;
	int		entityNum;
	vec3_t	origin;
	vec3_t	handle;
} cgIntroBpdPoint_t;

/* ------------------------------------------------------------------ */
/* Module state                                                        */
/* ------------------------------------------------------------------ */

static int					s_previewDurationMs = 0;
static int					s_startTime       = 0;
static qboolean				s_hasRoute          = qfalse;
static qboolean				s_waitingForStart    = qfalse;
static qboolean				s_skipped         = qfalse;
static qboolean				s_routeBuildPending = qfalse;
static qboolean				s_effectiveReversed = qfalse;
static qboolean				s_bpdLoaded = qfalse;
static cgIntroBpdFrame_t s_routeFrames[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
static int					s_routeFrameCount = 0;
static int					s_routeDurationMs = 0;
static cgIntroBpdPoint_t s_bpdPoints[CG_MAX_INTRO_BPD_POINTS];
/* camera path worked out once per route (CG_IntroCam_PlanCamera) */
static vec3_t				s_camOrigin[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
static vec3_t				s_camLook[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
static vec3_t				s_camEye[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
/* the planned path resampled at even steps in time, for the spline */
static vec3_t				s_gridOrigin[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
static vec3_t				s_gridLook[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
static vec3_t				s_gridEye[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
static int					s_gridCount = 0;
static float				s_gridStepMs = 0.0f;
static float				s_camWork[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
static float				s_camWork2[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
static int					s_bpdPointCount = 0;
static int					s_routeBuildAttemptTime = -1000;

/* ------------------------------------------------------------------ */
/* Internal helpers                                                    */
/* ------------------------------------------------------------------ */

/* Read one whitespace-delimited token from *p, advance *p. */
static qboolean CG_IntroCam_NextToken( const char **p, char *buf, int bufSize ) {
	const char *s = *p;
	int i = 0;

	while ( *s == ' ' || *s == '\t' || *s == '\r' || *s == '\n' ) s++;
	if ( !*s ) return qfalse;

	while ( *s && *s != ' ' && *s != '\t' && *s != '\r' && *s != '\n' ) {
		if ( i < bufSize - 1 ) buf[i++] = *s;
		s++;
	}
	buf[i] = '\0';
	*p = s;
	return ( i > 0 );
}

/*
The file for saveBPoints: the BPD the server loaded for this track (announced
in CS_INTRO_ROUTE), otherwise the file for the active track length, which the
server prefers over the generic maps/<map>.bpd.
*/
qboolean CG_IntroCam_BezierPointsPath( const char *mapName, char *out, int size ) {
	char routeConfig[MAX_STRING_CHARS];
	char *p, *token;
	int trackLength;

	Q_strncpyz( routeConfig, CG_ConfigString( CS_INTRO_ROUTE ), sizeof( routeConfig ) );
	p = routeConfig;
	token = COM_Parse( &p );
	if ( !Q_stricmp( token, "bpd" ) ) {
		token = COM_Parse( &p );
		if ( BG_BpdPathMatchesMap( token, mapName ) ) {
			Q_strncpyz( out, token, size );
			return qtrue;
		}
	}

	trackLength = atoi( Info_ValueForKey( CG_ConfigString( CS_SERVERINFO ), "g_trackLength" ) );
	if ( BG_BpdLengthPath( out, size, mapName, trackLength ) ) {
		return qtrue;
	}
	return BG_BpdGenericPath( out, size, mapName );
}

static qboolean CG_IntroCam_ReadBpd( const char *path ) {
	fileHandle_t file;
	int fileLength, pointCount = 0;
	static char buffer[CG_MAX_INTRO_BPD_FILE_SIZE + 1];
	const char *cursor;
	char token[64];
	char mapName[MAX_QPATH];

	s_routeFrameCount = 0;
	s_routeDurationMs = 0;
	s_bpdPointCount = 0;
	s_bpdLoaded = qfalse;
	if ( !path || Q_stricmpn( path, "maps/", 5 ) ) return qfalse;
	COM_StripExtension( COM_SkipPath( cgs.mapname ), mapName, sizeof( mapName ) );
	/* Only this map's generic or per-length BPD (bg_bpd_path.h). */
	if ( !BG_BpdPathMatchesMap( path, mapName ) ) return qfalse;

	fileLength = trap_FS_FOpenFile( path, &file, FS_READ );
	if ( fileLength <= 0 ) {
		if ( fileLength == 0 ) trap_FS_FCloseFile( file );
		CG_Printf( "^3CG_IntroCam: could not read BPD %s\n", path );
		return qfalse;
	}
	if ( fileLength > CG_MAX_INTRO_BPD_FILE_SIZE ) {
		trap_FS_FCloseFile( file );
		CG_Printf( "^3CG_IntroCam: BPD %s exceeds the %d byte limit\n", path, CG_MAX_INTRO_BPD_FILE_SIZE );
		return qfalse;
	}
	trap_FS_Read( buffer, fileLength, file );
	buffer[fileLength] = '\0';
	trap_FS_FCloseFile( file );
	cursor = buffer;
	while ( CG_IntroCam_NextToken( &cursor, token, sizeof( token ) ) ) {
		cgIntroBpdPoint_t *point;
		int axis;
		if ( pointCount >= CG_MAX_INTRO_BPD_POINTS ) return qfalse;
		point = &s_bpdPoints[pointCount];
		point->id = atoi( token );
		if ( point->id != pointCount + 1
			|| !CG_IntroCam_NextToken( &cursor, token, sizeof( token ) ) || Q_stricmp( token, ":" ) ) return qfalse;
		for ( axis = 0; axis < 3; axis++ ) {
			if ( !CG_IntroCam_NextToken( &cursor, token, sizeof( token ) ) ) return qfalse;
			point->origin[axis] = (float)atof( token );
			if ( IS_NAN( point->origin[axis] ) || point->origin[axis] < -131072.0f || point->origin[axis] > 131072.0f ) return qfalse;
		}
		if ( !CG_IntroCam_NextToken( &cursor, token, sizeof( token ) ) || Q_stricmp( token, ":" ) ) return qfalse;
		for ( axis = 0; axis < 3; axis++ ) {
			if ( !CG_IntroCam_NextToken( &cursor, token, sizeof( token ) ) ) return qfalse;
			point->handle[axis] = (float)atof( token );
			if ( IS_NAN( point->handle[axis] ) || point->handle[axis] < -16384.0f || point->handle[axis] > 16384.0f ) return qfalse;
		}
		pointCount++;
	}
	if ( pointCount < ( cgs.sprintTrack ? 1 : 2 ) ) return qfalse;
	s_bpdPointCount = pointCount;
	s_bpdLoaded = qtrue;
	return qtrue;
}

static void CG_IntroCam_EvaluateBezier( const vec3_t p0, const vec3_t h0,
	const vec3_t p3, const vec3_t h3, qboolean reversed, float t,
	vec3_t point, vec3_t derivative ) {
	vec3_t c1, c2;
	float u = 1.0f - t;
	if ( reversed ) {
		VectorMA( p0, -1.0f, h0, c1 );
		VectorAdd( p3, h3, c2 );
	} else {
		VectorAdd( p0, h0, c1 );
		VectorMA( p3, -1.0f, h3, c2 );
	}
	VectorScale( p0, u * u * u, point );
	VectorMA( point, 3.0f * t * u * u, c1, point );
	VectorMA( point, 3.0f * t * t * u, c2, point );
	VectorMA( point, t * t * t, p3, point );
	VectorScale( p0, -3.0f * u * u, derivative );
	VectorMA( derivative, 3.0f * u * u - 6.0f * t * u, c1, derivative );
	VectorMA( derivative, 6.0f * t * u - 3.0f * t * t, c2, derivative );
	VectorMA( derivative, 3.0f * t * t, p3, derivative );
}

static qboolean CG_IntroCam_AppendRoutePoint( const vec3_t point, const vec3_t tangent ) {
	cgIntroBpdFrame_t *frame;
	vec3_t direction;
	if ( s_routeFrameCount >= CG_MAX_INTRO_BPD_ROUTE_FRAMES ) return qfalse;
	frame = &s_routeFrames[s_routeFrameCount];
	VectorCopy( point, frame->origin );
	if ( s_routeFrameCount > 0 ) {
		vec3_t delta;
		VectorSubtract( point, s_routeFrames[s_routeFrameCount - 1].origin, delta );
		frame->distance = s_routeFrames[s_routeFrameCount - 1].distance + VectorLength( delta );
	} else {
		frame->distance = 0.0f;
	}
	VectorCopy( tangent, direction );
	if ( VectorNormalize( direction ) < 0.001f && s_routeFrameCount > 0 ) {
		VectorSubtract( point, s_routeFrames[s_routeFrameCount - 1].origin, direction );
	}
	vectoangles( direction, frame->angles );
	frame->angles[ROLL] = 0.0f;
	s_routeFrameCount++;
	return qtrue;
}

static qboolean CG_IntroCam_AppendBezierSegment( const vec3_t p0, const vec3_t h0,
	const vec3_t p3, const vec3_t h3, qboolean reversed ) {
	vec3_t previous, point, tangent, delta;
	float length = 0.0f;
	int i, steps;
	CG_IntroCam_EvaluateBezier( p0, h0, p3, h3, reversed, 0.0f, previous, tangent );
	for ( i = 1; i <= 16; i++ ) {
		CG_IntroCam_EvaluateBezier( p0, h0, p3, h3, reversed, i / 16.0f, point, tangent );
		VectorSubtract( point, previous, delta );
		length += VectorLength( delta );
		VectorCopy( point, previous );
	}
	steps = (int)( length / 72.0f ) + 1;
	if ( steps < 8 ) steps = 8;
	if ( steps > 128 ) steps = 128;
	for ( i = 0; i < steps; i++ ) {
		CG_IntroCam_EvaluateBezier( p0, h0, p3, h3, reversed, (float)i / steps, point, tangent );
		if ( !CG_IntroCam_AppendRoutePoint( point, tangent ) ) return qfalse;
	}
	return qtrue;
}


/* ------------------------------------------------------------------ */
/* Camera planning                                                     */
/* ------------------------------------------------------------------ */

/*
The intro camera chases a point on the route: it looks at the route 220
units ahead and sits on the route 340 back, 45 to the right and 165 up
(both measured along the route, so it follows bends). Narrow canyons,
tunnels and walls get in the way of that, and a route that dips into the
ground puts the camera inside rock. Pulling the camera in frame by frame
(the old way) made it jump at every tunnel mouth and press against walls.
So the whole path is planned once, when the route is built, and every
planned value is continuous along the route, so the camera moves smoothly:

  - the route point is lifted as far as the ground needs (the camera box
    must fit there), and an eye point above it stays under any roof; both
    only change at a limited rate and are blurred;
  - the camera is placed from that eye point: the highest and farthest
    back of a few spots on the route behind that the eye can see (lower
    under roofs, closer round hairpins); height, distance behind and the
    free distance only change at a limited rate, worked out forwards and
    backwards over the whole path, and are blurred, so the camera comes
    down or in just early enough instead of jumping;
  - the camera looks at the route 220 ahead (also round corners);
  - map collision only, not the cars on the grid; a box of 10 units keeps
    the camera clear of walls (the near plane is at 4).

At run time the planned positions are interpolated with a Catmull-Rom
spline; one last trace keeps the camera out of solid.
*/

#define INTRO_CAM_BACK			340.0f
#define INTRO_CAM_RIGHT			45.0f
#define INTRO_CAM_UP			165.0f
#define INTRO_CAM_LOOK_AHEAD	220.0f
#define INTRO_CAM_EYE_UP		55.0f
#define INTRO_CAM_BOX			10.0f
#define INTRO_CAM_LIFT_PROBE	128.0f	/* how far up a free spot is searched */
#define INTRO_CAM_LIFT_RATE		300.0f	/* units per second the lift may change */
#define INTRO_CAM_EYE_RATE		200.0f
#define INTRO_CAM_HEIGHT_RATE	220.0f
#define INTRO_CAM_BEHIND_RATE	400.0f
#define INTRO_CAM_DIST_RATE		900.0f
#define INTRO_CAM_BLUR_MS		200		/* half window of the blur */
#define INTRO_CAM_SWING_BLUR_MS	150		/* half window for the camera position */

static const float s_camHeights[] = { INTRO_CAM_UP, 120.0f, 80.0f, 50.0f, 25.0f };
static const float s_camBehind[] = { INTRO_CAM_BACK, 280.0f, 220.0f, 160.0f };

static void CG_IntroCam_Basis( int i, vec3_t forward, vec3_t right ) {
	float yaw = DEG2RAD( s_routeFrames[i].angles[YAW] );
	VectorSet( forward, cos( yaw ), sin( yaw ), 0.0f );
	VectorSet( right, forward[1], -forward[0], 0.0f );
}

/* the route point at a distance along the route (beyond its ends: straight on) */
static void CG_IntroCam_AtDistance( float distance, vec3_t out, int *frameOut ) {
	int lo = 0, hi = s_routeFrameCount - 1;
	vec3_t forward, right;
	if ( distance <= 0.0f ) {
		CG_IntroCam_Basis( 0, forward, right );
		VectorMA( s_routeFrames[0].origin, distance, forward, out );
		*frameOut = 0;
		return;
	}
	if ( distance >= s_routeFrames[hi].distance ) {
		CG_IntroCam_Basis( hi, forward, right );
		VectorMA( s_routeFrames[hi].origin, distance - s_routeFrames[hi].distance, forward, out );
		*frameOut = hi;
		return;
	}
	while ( hi - lo > 1 ) {
		int mid = ( lo + hi ) / 2;
		if ( s_routeFrames[mid].distance <= distance ) lo = mid; else hi = mid;
	}
	{
		float span = s_routeFrames[hi].distance - s_routeFrames[lo].distance;
		float f = span > 0.001f ? ( distance - s_routeFrames[lo].distance ) / span : 0.0f;
		int axis;
		for ( axis = 0; axis < 3; axis++ ) {
			out[axis] = s_routeFrames[lo].origin[axis] + ( s_routeFrames[hi].origin[axis] - s_routeFrames[lo].origin[axis] ) * f;
		}
	}
	*frameOut = lo;
}

/* where the camera wants to be: behind on the route, a little to the right, up */
static void CG_IntroCam_Desired( int i, const vec3_t base, float height, float behind, vec3_t out ) {
	vec3_t forward, right, back;
	int frame;
	CG_IntroCam_AtDistance( s_routeFrames[i].distance - behind, back, &frame );
	CG_IntroCam_Basis( frame, forward, right );
	VectorMA( back, INTRO_CAM_RIGHT, right, out );
	out[2] = ( back[2] > base[2] ? back[2] : base[2] ) + height;
}

/* free share of the way from -> to for the camera box (0 when from is in solid) */
static float CG_IntroCam_Clear( const vec3_t from, const vec3_t to, vec3_t endpos ) {
	vec3_t mins = { -INTRO_CAM_BOX, -INTRO_CAM_BOX, -INTRO_CAM_BOX };
	vec3_t maxs = { INTRO_CAM_BOX, INTRO_CAM_BOX, INTRO_CAM_BOX };
	trace_t trace;
	/* the map only: the cars on the grid must not shape the path */
	trap_CM_BoxTrace( &trace, from, to, mins, maxs, 0, MASK_SOLID );
	if ( trace.startsolid ) {
		if ( endpos ) VectorCopy( from, endpos );
		return 0.0f;
	}
	if ( endpos ) VectorCopy( trace.endpos, endpos );
	return trace.fraction;
}

/* mean of in[] over +-halfMs around each frame; the frames are evenly
   spaced (CG_IntroCam_ResampleRoute) and the window is symmetric in frames,
   so a value that changes steadily is not shifted */
static void CG_IntroCam_Blur( const float *in, float *out, int halfMs ) {
	float frameMs = (float)s_routeDurationMs / ( s_routeFrameCount > 1 ? s_routeFrameCount - 1 : 1 );
	int half = (int)( halfMs / frameMs + 0.5f ), i, j;
	for ( i = 0; i < s_routeFrameCount; i++ ) {
		int h = half;
		float acc = 0.0f;
		if ( h > i ) h = i;
		if ( h > s_routeFrameCount - 1 - i ) h = s_routeFrameCount - 1 - i;
		for ( j = i - h; j <= i + h; j++ ) acc += in[j];
		out[i] = acc / ( 2 * h + 1 );
	}
}

/* envelope: no value moves away from its neighbour faster than rate (per
   second); lower = values only pulled down (a limit that must not be
   exceeded), otherwise only pushed up (a need that must be met) */
static void CG_IntroCam_RateLimit( float *v, float rate, qboolean lower ) {
	int i;
	for ( i = 1; i < s_routeFrameCount; i++ ) {
		float step = rate * 0.001f * ( s_routeFrames[i].timeMs - s_routeFrames[i - 1].timeMs );
		if ( lower ? v[i] > v[i - 1] + step : v[i] < v[i - 1] - step ) v[i] = lower ? v[i - 1] + step : v[i - 1] - step;
	}
	for ( i = s_routeFrameCount - 2; i >= 0; i-- ) {
		float step = rate * 0.001f * ( s_routeFrames[i + 1].timeMs - s_routeFrames[i].timeMs );
		if ( lower ? v[i] > v[i + 1] + step : v[i] < v[i + 1] - step ) v[i] = lower ? v[i + 1] + step : v[i + 1] - step;
	}
}

/* rate limit, then blur; the margin keeps the blurred curve on the safe side */
static void CG_IntroCam_Smooth( float *v, float rate, qboolean lower, float margin ) {
	int i;
	for ( i = 0; i < s_routeFrameCount; i++ ) v[i] += lower ? -margin : margin;
	CG_IntroCam_RateLimit( v, rate, lower );
	CG_IntroCam_Blur( v, s_camWork2, INTRO_CAM_BLUR_MS );
	for ( i = 0; i < s_routeFrameCount; i++ ) v[i] = s_camWork2[i];
}

static void CG_IntroCam_PlanCamera( void ) {
	static float lift[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
	static float eyeUp[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
	static float height[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
	static float behind[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
	static float dist[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
	vec3_t base, top;
	int i, axis, k, b;

	/* lift: how far the route point must go up until the camera box fits
	   (the nearest free spot above it; never through a roof) */
	for ( i = 0; i < s_routeFrameCount; i++ ) {
		lift[i] = 0.0f;
		VectorCopy( s_routeFrames[i].origin, base );
		for ( k = 0; k <= (int)( INTRO_CAM_LIFT_PROBE / 4.0f ); k++ ) {
			if ( CG_IntroCam_Clear( base, base, NULL ) >= 1.0f ) {
				lift[i] = k * 4.0f;
				break;
			}
			base[2] += 4.0f;
		}
	}
	CG_IntroCam_Smooth( lift, INTRO_CAM_LIFT_RATE, qfalse, 4.0f );

	/* eye: up to 55 above, but under a roof */
	for ( i = 0; i < s_routeFrameCount; i++ ) {
		vec3_t end;
		VectorCopy( s_routeFrames[i].origin, base );
		base[2] += lift[i] > 0.0f ? lift[i] : 0.0f;
		VectorCopy( base, top );
		top[2] += INTRO_CAM_EYE_UP;
		CG_IntroCam_Clear( base, top, end );
		eyeUp[i] = end[2] - base[2];
	}
	CG_IntroCam_Smooth( eyeUp, INTRO_CAM_EYE_RATE, qtrue, 4.0f );

	for ( i = 0; i < s_routeFrameCount; i++ ) {
		float best = -1.0f;
		VectorCopy( s_routeFrames[i].origin, base );
		base[2] += lift[i] > 0.0f ? lift[i] : 0.0f;
		VectorCopy( base, s_camEye[i] );
		s_camEye[i][2] += eyeUp[i] > 0.0f ? eyeUp[i] : 0.0f;
		/* a smoothed eye may touch a roof or the ground: settle it */
		for ( k = 0; k < 8 && CG_IntroCam_Clear( s_camEye[i], s_camEye[i], NULL ) < 1.0f; k++ ) {
			s_camEye[i][2] += ( k & 1 ) ? -( k + 1 ) * 4.0f : ( k + 1 ) * 4.0f;
		}

		/* look at the route ahead, at eye height */
		{
			int frame;
			CG_IntroCam_AtDistance( s_routeFrames[i].distance + INTRO_CAM_LOOK_AHEAD, s_camLook[i], &frame );
			s_camLook[i][2] += s_camEye[i][2] - s_routeFrames[i].origin[2];
		}

		/* camera: the highest and farthest back spot the eye can see;
		   otherwise the one that keeps the most distance */
		height[i] = s_camHeights[ARRAY_LEN( s_camHeights ) - 1];
		behind[i] = s_camBehind[ARRAY_LEN( s_camBehind ) - 1];
		for ( k = 0; k < (int)ARRAY_LEN( s_camHeights ) && best < 0.0f; k++ ) {
			for ( b = 0; b < (int)ARRAY_LEN( s_camBehind ); b++ ) {
				vec3_t desired;
				CG_IntroCam_Desired( i, base, s_camHeights[k], s_camBehind[b], desired );
				if ( CG_IntroCam_Clear( s_camEye[i], desired, NULL ) >= 1.0f ) {
					height[i] = s_camHeights[k];
					behind[i] = s_camBehind[b];
					best = 1.0f;
					break;
				}
			}
		}
		if ( best < 0.0f ) {
			for ( k = 0; k < (int)ARRAY_LEN( s_camHeights ); k++ ) {
				for ( b = 0; b < (int)ARRAY_LEN( s_camBehind ); b++ ) {
					vec3_t desired;
					float d;
					CG_IntroCam_Desired( i, base, s_camHeights[k], s_camBehind[b], desired );
					d = CG_IntroCam_Clear( s_camEye[i], desired, NULL ) * Distance( s_camEye[i], desired );
					if ( d > best + 1.0f ) {
						best = d;
						height[i] = s_camHeights[k];
						behind[i] = s_camBehind[b];
					}
				}
			}
		}
	}
	CG_IntroCam_Smooth( height, INTRO_CAM_HEIGHT_RATE, qtrue, 10.0f );
	CG_IntroCam_Smooth( behind, INTRO_CAM_BEHIND_RATE, qtrue, 15.0f );

	/* the wanted spot, smoothed so it does not swing round hairpins */
	for ( i = 0; i < s_routeFrameCount; i++ ) {
		VectorCopy( s_routeFrames[i].origin, base );
		base[2] += lift[i] > 0.0f ? lift[i] : 0.0f;
		CG_IntroCam_Desired( i, base, height[i], behind[i], s_camOrigin[i] );
	}
	for ( axis = 0; axis < 3; axis++ ) {
		for ( i = 0; i < s_routeFrameCount; i++ ) s_camWork[i] = s_camOrigin[i][axis];
		CG_IntroCam_Blur( s_camWork, s_camWork2, INTRO_CAM_SWING_BLUR_MS );
		for ( i = 0; i < s_routeFrameCount; i++ ) s_camOrigin[i][axis] = s_camWork2[i];
	}

	/* free distance from the eye towards it, rate limited and blurred with
	   a margin, so the camera stays clear without being pushed around */
	for ( i = 0; i < s_routeFrameCount; i++ ) {
		dist[i] = CG_IntroCam_Clear( s_camEye[i], s_camOrigin[i], NULL ) * Distance( s_camEye[i], s_camOrigin[i] );
	}
	CG_IntroCam_Smooth( dist, INTRO_CAM_DIST_RATE, qtrue, 70.0f );
	for ( i = 0; i < s_routeFrameCount; i++ ) {
		vec3_t delta;
		float length, d = dist[i] > 0.0f ? dist[i] : 0.0f;
		VectorSubtract( s_camOrigin[i], s_camEye[i], delta );
		length = VectorNormalize( delta );
		if ( d > length ) d = length;
		VectorMA( s_camEye[i], d, delta, s_camOrigin[i] );
	}

	/* the route frames are not evenly spaced (each Bezier segment has its
	   own step), and a spline through uneven points changes speed at every
	   segment; so resample at even steps in time */
	s_gridCount = s_routeDurationMs / 16 + 2;
	if ( s_gridCount > CG_MAX_INTRO_BPD_ROUTE_FRAMES ) s_gridCount = CG_MAX_INTRO_BPD_ROUTE_FRAMES;
	s_gridStepMs = (float)s_routeDurationMs / ( s_gridCount - 1 );
	for ( k = 0, i = 0; k < s_gridCount; k++ ) {
		float t = k * s_gridStepMs, f;
		while ( i < s_routeFrameCount - 2 && s_routeFrames[i + 1].timeMs < t ) i++;
		f = ( t - s_routeFrames[i].timeMs ) / (float)( s_routeFrames[i + 1].timeMs - s_routeFrames[i].timeMs );
		if ( f < 0.0f ) f = 0.0f;
		if ( f > 1.0f ) f = 1.0f;
		for ( axis = 0; axis < 3; axis++ ) {
			s_gridOrigin[k][axis] = s_camOrigin[i][axis] + ( s_camOrigin[i + 1][axis] - s_camOrigin[i][axis] ) * f;
			s_gridLook[k][axis] = s_camLook[i][axis] + ( s_camLook[i + 1][axis] - s_camLook[i][axis] ) * f;
			s_gridEye[k][axis] = s_camEye[i][axis] + ( s_camEye[i + 1][axis] - s_camEye[i][axis] ) * f;
		}
	}
}

/* Even spacing: every planning step averages over neighbouring frames, and
   with uneven spacing those averages shift whenever a frame enters or
   leaves the window, which the camera shows as a jolt. */
static void CG_IntroCam_ResampleRoute( void ) {
	static cgIntroBpdFrame_t source[CG_MAX_INTRO_BPD_ROUTE_FRAMES];
	int count = s_routeFrameCount, n, k, i = 0;
	float total = s_routeFrames[count - 1].distance, step;
	Com_Memcpy( source, s_routeFrames, sizeof( source[0] ) * count );
	n = (int)( total / 48.0f ) + 2;
	if ( n > CG_MAX_INTRO_BPD_ROUTE_FRAMES ) n = CG_MAX_INTRO_BPD_ROUTE_FRAMES;
	if ( n < 2 ) return;
	step = total / ( n - 1 );
	for ( k = 0; k < n; k++ ) {
		float d = k * step, f, span;
		cgIntroBpdFrame_t *out = &s_routeFrames[k];
		while ( i < count - 2 && source[i + 1].distance < d ) i++;
		span = source[i + 1].distance - source[i].distance;
		f = span > 0.001f ? ( d - source[i].distance ) / span : 0.0f;
		if ( f < 0.0f ) f = 0.0f;
		if ( f > 1.0f ) f = 1.0f;
		out->origin[0] = source[i].origin[0] + ( source[i + 1].origin[0] - source[i].origin[0] ) * f;
		out->origin[1] = source[i].origin[1] + ( source[i + 1].origin[1] - source[i].origin[1] ) * f;
		out->origin[2] = source[i].origin[2] + ( source[i + 1].origin[2] - source[i].origin[2] ) * f;
		out->angles[PITCH] = LerpAngle( source[i].angles[PITCH], source[i + 1].angles[PITCH], f );
		out->angles[YAW] = LerpAngle( source[i].angles[YAW], source[i + 1].angles[YAW], f );
		out->angles[ROLL] = 0.0f;
		out->distance = d;
		out->timeMs = (int)( d / total * s_previewDurationMs );
	}
	s_routeFrames[n - 1].timeMs = s_previewDurationMs;
	s_routeFrameCount = n;
}

static qboolean CG_IntroCam_BuildRoute( void ) {
	cgIntroBpdPoint_t ordered[CG_MAX_INTRO_BPD_POINTS];
	qboolean matched[MAX_GENTITIES];
	vec3_t startPoint, finishPoint, lastPoint, tangent;
	int i, j, count = s_bpdPointCount;
	int startEntity = -1, finishEntity = -1;
	float totalLength;
	if ( !s_bpdLoaded || count < ( cgs.sprintTrack ? 1 : 2 ) ) return qfalse;
	Com_Memset( matched, 0, sizeof( matched ) );
	for ( i = 0; i < count; i++ ) {
		int bestEntity = -1;
		float bestDistance = 16.0f;
		for ( j = 0; j < MAX_GENTITIES; j++ ) {
			centity_t *cent = &cg_entities[j];
			vec3_t delta;
			float distance;
			if ( matched[j] || cent->currentState.eType != ET_CHECKPOINT ) continue;
			VectorSubtract( cent->currentState.origin2, s_bpdPoints[i].origin, delta );
			distance = VectorLengthSquared( delta );
			if ( distance < bestDistance ) {
				bestDistance = distance;
				bestEntity = j;
			}
		}
		if ( bestEntity < 0 ) return qfalse;
		matched[bestEntity] = qtrue;
		ordered[i] = s_bpdPoints[i];
		ordered[i].order = cg_entities[bestEntity].currentState.weapon;
		ordered[i].entityNum = bestEntity;
	}
	for ( i = 0; i < count - 1; i++ ) {
		for ( j = i + 1; j < count; j++ ) {
			if ( ordered[j].order < ordered[i].order ) {
				cgIntroBpdPoint_t swap = ordered[i];
				ordered[i] = ordered[j];
				ordered[j] = swap;
			}
		}
	}
	if ( cgs.sprintTrack ) {
		for ( j = 0; j < MAX_GENTITIES; j++ ) {
			centity_t *cent = &cg_entities[j];
			if ( matched[j] || cent->currentState.eType != ET_CHECKPOINT ) continue;
			if ( cent->currentState.weapon == count ) startEntity = j;
			if ( cent->currentState.weapon == count + 1 ) finishEntity = j;
		}
		if ( startEntity < 0 || finishEntity < 0 ) return qfalse;
		if ( s_effectiveReversed ) {
			VectorCopy( cg_entities[finishEntity].currentState.origin2, startPoint );
			VectorCopy( cg_entities[startEntity].currentState.origin2, finishPoint );
		} else {
			VectorCopy( cg_entities[startEntity].currentState.origin2, startPoint );
			VectorCopy( cg_entities[finishEntity].currentState.origin2, finishPoint );
		}
	}

	s_routeFrameCount = 0;
	if ( cgs.sprintTrack ) {
		vec3_t startHandle;
		VectorSubtract( ordered[0].origin, startPoint, startHandle );
		VectorScale( startHandle, ( s_effectiveReversed ? -1.0f : 1.0f ) / 3.0f, startHandle );
		if ( !CG_IntroCam_AppendBezierSegment( startPoint, startHandle,
			ordered[0].origin, ordered[0].handle, s_effectiveReversed ) ) return qfalse;
	}
	for ( i = 0; i < count - ( cgs.sprintTrack ? 1 : 0 ); i++ ) {
		int next = ( i + 1 ) % count;
		if ( !CG_IntroCam_AppendBezierSegment( ordered[i].origin, ordered[i].handle,
			ordered[next].origin, ordered[next].handle, s_effectiveReversed ) ) return qfalse;
	}
	if ( cgs.sprintTrack ) {
		vec3_t finishHandle;
		VectorSubtract( finishPoint, ordered[count - 1].origin, finishHandle );
		VectorScale( finishHandle, ( s_effectiveReversed ? -1.0f : 1.0f ) / 3.0f, finishHandle );
		if ( !CG_IntroCam_AppendBezierSegment( ordered[count - 1].origin,
			ordered[count - 1].handle, finishPoint, finishHandle, s_effectiveReversed ) ) return qfalse;
		CG_IntroCam_EvaluateBezier( ordered[count - 1].origin, ordered[count - 1].handle,
			finishPoint, finishHandle, s_effectiveReversed, 1.0f, lastPoint, tangent );
	} else {
		CG_IntroCam_EvaluateBezier( ordered[count - 1].origin, ordered[count - 1].handle,
			ordered[0].origin, ordered[0].handle, s_effectiveReversed, 1.0f, lastPoint, tangent );
	}
	if ( !CG_IntroCam_AppendRoutePoint( lastPoint, tangent ) || s_routeFrameCount < 2 ) return qfalse;
	totalLength = s_routeFrames[s_routeFrameCount - 1].distance;
	if ( totalLength < 1.0f ) return qfalse;
	for ( i = 0; i < s_routeFrameCount; i++ ) {
		s_routeFrames[i].timeMs = (int)( s_routeFrames[i].distance / totalLength * s_previewDurationMs );
		if ( i > 0 && s_routeFrames[i].timeMs <= s_routeFrames[i - 1].timeMs ) {
			s_routeFrames[i].timeMs = s_routeFrames[i - 1].timeMs + 1;
		}
	}
	s_routeFrames[s_routeFrameCount - 1].timeMs = s_previewDurationMs;
	s_routeDurationMs = s_previewDurationMs;
	CG_IntroCam_ResampleRoute();
	CG_IntroCam_PlanCamera();
	s_routeBuildPending = qfalse;
	s_hasRoute = qtrue;
	if ( cg_developer.integer ) {
		CG_Printf( "CG_IntroCam: built %d intro samples from %d BPD points\n", s_routeFrameCount, count );
	}
	return qtrue;
}

static void CG_IntroCam_EnsureRoute( void ) {
	if ( !s_hasRoute && s_routeBuildPending && s_bpdLoaded
		&& cg.time >= s_routeBuildAttemptTime + 100 ) {
		s_routeBuildAttemptTime = cg.time;
		CG_IntroCam_BuildRoute();
	}
}

/* ------------------------------------------------------------------ */
/* Parse configstring                                                  */
/* ------------------------------------------------------------------ */

void CG_IntroCam_ParseConfigstring( void ) {
	const char *p;
	const char *cs;
	char token[64];
	char routePath[MAX_QPATH];
	int previewDurationMs;
	int expectedTrackReversed;
	qboolean waitingForStart;

	s_previewDurationMs = 0;
	s_hasRoute = qfalse;
	s_waitingForStart = qfalse;
	s_routeFrameCount = 0;
	s_routeDurationMs = 0;
	s_routeBuildPending = qfalse;
	s_routeBuildAttemptTime = -1000;
	s_bpdLoaded = qfalse;
	s_bpdPointCount = 0;
	/* A late-joining client may receive the route config after the start command. */

	cs = CG_ConfigString( CS_INTRO_ROUTE );
	if ( !cs || !cs[0] ) {
		return;
	}

	p = cs;
	if ( !CG_IntroCam_NextToken( &p, token, sizeof( token ) ) || Q_stricmp( token, "bpd" )
		|| !CG_IntroCam_NextToken( &p, routePath, sizeof( routePath ) )
		|| !CG_IntroCam_NextToken( &p, token, sizeof( token ) ) ) {
		CG_Printf( "^3CG_IntroCam: malformed BPD configstring\n" );
		return;
	}
	previewDurationMs = atoi( token );
	if ( !CG_IntroCam_NextToken( &p, token, sizeof( token ) ) ) {
		CG_Printf( "^3CG_IntroCam: missing BPD route direction\n" );
		return;
	}
	expectedTrackReversed = atoi( token ) ? 1 : 0;
	waitingForStart = qfalse;
	if ( CG_IntroCam_NextToken( &p, token, sizeof( token ) ) ) {
		waitingForStart = atoi( token ) ? qtrue : qfalse;
	}
	if ( previewDurationMs < 1000 || previewDurationMs > 60000 ) return;
	s_previewDurationMs = previewDurationMs;
	s_effectiveReversed = expectedTrackReversed ? qtrue : qfalse;
	if ( !CG_IntroCam_ReadBpd( routePath ) ) {
		CG_Printf( "^3CG_IntroCam: no usable BPD route in %s\n", routePath );
		return;
	}
	s_routeBuildPending = qtrue;
	CG_IntroCam_EnsureRoute();
	s_waitingForStart = waitingForStart;
}
/* ------------------------------------------------------------------ */
/* Start time                                                          */
/* ------------------------------------------------------------------ */

/*
Called when the server sends "introCamStart <serverTime>".
serverTime == level.time at the moment RACE_STATE_INTRO_CAM was entered.
cg.time and level.time share the same epoch (ms since level start),
so serverTime is used directly as the elapsed-time base.
*/
void CG_IntroCam_SetStartTime( int serverTime ) {
	s_startTime = serverTime;
	s_waitingForStart = qfalse;
	s_skipped = qfalse;
	if (cg_developer.integer) CG_Printf( "CG_IntroCam: startTime=%d cg.time=%d\n", s_startTime, cg.time );
}

void CG_IntroCam_Skip( void ) {
	if ( s_startTime > 0 ) {
		s_skipped = qtrue;
		if ( cg_developer.integer ) {
			CG_Printf( "CG_IntroCam: skipped at cg.time=%d\n", cg.time );
		}
	}
}

/* ------------------------------------------------------------------ */
/* Active query                                                        */
/* ------------------------------------------------------------------ */

qboolean CG_IntroCam_IsRaceIntroPending( void ) {
	int elapsed;
	CG_IntroCam_EnsureRoute();
	if ( !s_hasRoute || ( s_routeFrameCount < 2 ) || s_startTime <= 0 ) return qfalse;
	elapsed = cg.time - s_startTime;
	return ( elapsed >= 0 && elapsed < s_previewDurationMs ) ? qtrue : qfalse;
}

qboolean CG_IntroCam_IsActive( void ) {
	return ( !s_skipped && CG_IntroCam_IsRaceIntroPending() ) ? qtrue : qfalse;
}

int CG_IntroCam_RemainingSeconds( void ) {
	int remainingMs;

	if ( !CG_IntroCam_IsActive() ) {
		return 0;
	}

	remainingMs = s_previewDurationMs - ( cg.time - s_startTime );
	return ( remainingMs + 999 ) / 1000;
}

/* Catmull-Rom through p[i-1..i+2] at f in [0,1] */
static void CG_IntroCam_Spline( vec3_t *p, int i, float f, vec3_t out ) {
	int i0 = i > 0 ? i - 1 : 0;
	int i2 = i + 1 < s_gridCount ? i + 1 : s_gridCount - 1;
	int i3 = i + 2 < s_gridCount ? i + 2 : s_gridCount - 1;
	float f2 = f * f, f3 = f2 * f;
	int axis;
	for ( axis = 0; axis < 3; axis++ ) {
		out[axis] = 0.5f * ( 2.0f * p[i][axis]
			+ ( -p[i0][axis] + p[i2][axis] ) * f
			+ ( 2.0f * p[i0][axis] - 5.0f * p[i][axis] + 4.0f * p[i2][axis] - p[i3][axis] ) * f2
			+ ( -p[i0][axis] + 3.0f * p[i][axis] - 3.0f * p[i2][axis] + p[i3][axis] ) * f3 );
	}
}

static qboolean CG_IntroCam_CalcBpdRouteView( int elapsed, vec3_t originOut, vec3_t anglesOut, float *fovOut ) {
	vec3_t lookAt, camera, eye, direction;
	vec3_t traceMins = { -4.0f, -4.0f, -4.0f };
	vec3_t traceMaxs = {  4.0f,  4.0f,  4.0f };
	trace_t trace;
	int i;
	float fraction;

	if ( s_routeFrameCount < 2 || s_routeDurationMs <= 0 || s_previewDurationMs <= 0 ) {
		return qfalse;
	}

	/* the planned camera path (CG_IntroCam_PlanCamera), on a smooth spline */
	if ( s_gridCount < 2 || s_gridStepMs <= 0.0f ) {
		return qfalse;
	}
	{
		float position = ( (float)elapsed / (float)s_previewDurationMs ) * (float)s_routeDurationMs / s_gridStepMs;
		if ( position < 0.0f ) position = 0.0f;
		i = (int)position;
		if ( i > s_gridCount - 2 ) i = s_gridCount - 2;
		fraction = position - i;
		if ( fraction > 1.0f ) fraction = 1.0f;
	}
	CG_IntroCam_Spline( s_gridLook, i, fraction, lookAt );
	CG_IntroCam_Spline( s_gridOrigin, i, fraction, camera );
	CG_IntroCam_Spline( s_gridEye, i, fraction, eye );

	/* keep it out of solid (and out of the cars) */
	CG_Trace( &trace, eye, traceMins, traceMaxs, camera,
		cg.predictedPlayerState.clientNum, MASK_SOLID );
	if ( trace.startsolid ) {
		VectorCopy( camera, originOut );
	} else {
		VectorCopy( trace.endpos, originOut );
	}
	VectorSubtract( lookAt, originOut, direction );
	if ( VectorLengthSquared( direction ) < 1.0f ) {
		VectorSubtract( lookAt, camera, direction );
	}
	vectoangles( direction, anglesOut );
	anglesOut[ROLL] = 0.0f;

	if ( fovOut ) {
		*fovOut = 82.0f;
	}
	return qtrue;
}

/* ------------------------------------------------------------------ */
/* Main evaluator                                                      */
/* ------------------------------------------------------------------ */

qboolean CG_IntroCam_CalcView( vec3_t originOut, vec3_t anglesOut, float *fovOut ) {
	int elapsed;

	CG_IntroCam_EnsureRoute();
	if ( s_skipped || !s_hasRoute || s_startTime <= 0 ) {
		return qfalse;
	}

	elapsed = cg.time - s_startTime;
	if ( elapsed < 0 ) {
		elapsed = 0;
	}
	if ( elapsed >= s_previewDurationMs ) {
		return qfalse;
	}

	return CG_IntroCam_CalcBpdRouteView( elapsed, originOut, anglesOut, fovOut );
}

float CG_IntroCam_FadeAlpha( void ) {
	const int fadeDurationMs = 2500;
	const int revealDurationMs = 2500;
	int elapsed;
	float fadeIn, fadeOut, alpha, transition;

	CG_IntroCam_EnsureRoute();
	if ( !s_hasRoute || s_skipped ) {
		return 0.0f;
	}
	if ( s_waitingForStart ) {
		if ( cg.snap && cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR ) {
			return 0.0f;
		}
		return 1.0f;
	}
	if ( s_startTime <= 0 ) {
		return 0.0f;
	}

	elapsed = cg.time - s_startTime;
	if ( elapsed < 0 ) {
		return 1.0f;
	}
	if ( elapsed >= s_previewDurationMs ) {
		transition = (float)( elapsed - s_previewDurationMs ) / (float)revealDurationMs;
		if ( transition > 1.0f ) transition = 1.0f;
		return 1.0f - transition * transition * ( 3.0f - 2.0f * transition );
	}

	fadeIn = (float)elapsed / (float)fadeDurationMs;
	if ( fadeIn < 0.0f ) fadeIn = 0.0f;
	if ( fadeIn > 1.0f ) fadeIn = 1.0f;
	fadeIn = 1.0f - fadeIn * fadeIn * ( 3.0f - 2.0f * fadeIn );

	fadeOut = (float)( elapsed - ( s_previewDurationMs - fadeDurationMs ) ) / (float)fadeDurationMs;
	if ( fadeOut < 0.0f ) fadeOut = 0.0f;
	if ( fadeOut > 1.0f ) fadeOut = 1.0f;
	fadeOut = fadeOut * fadeOut * ( 3.0f - 2.0f * fadeOut );

	alpha = ( fadeIn > fadeOut ) ? fadeIn : fadeOut;
	return alpha;
}
