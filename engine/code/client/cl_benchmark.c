/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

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
/*
The benchmark: "benchmark [demo ...]" plays recorded races (cl_benchmarkDemo,
by default demos/benchmark, Riviera Run in rain, and demos/benchmark_sun,
Country in sunshine) one after the other as timedemos, as fast as the
machine renders them, and measures every frame in microseconds. Unlike a
plain timedemo it steps the demo at 60 Hz (cgame interpolates between the
20 Hz snapshots, like in a race), leaves out the first second of each
recording (textures and shaders still loading) and reports, over all the
frames, the average, the 1% low and the 0.1% low (the frame rate over the
slowest 1% and 0.1% of the frames), plus the GPU time per part of the frame
where the renderer can measure it (re.GpuTimers, averaged over the
recordings by their frames).

Each frame is marked when a new snapshot came in during it (one in three
at 60 Hz): the report compares those frames with the others, and
benchmark_frames.csv in the home folder has every frame (recording, frame,
microseconds, snapshot) of the last run, for the pattern behind the lows.

Results: printed, appended to benchmark.log in the home folder (the whole
run and each recording), and set in cl_benchmarkResult ("avg low1 low01
frames vsync", or "aborted"/"missing") and cl_benchmarkGpu for the settings
page; cl_benchmarkRuns counts finished runs, so the page notices a new
result. cl_benchmarkLabel (the preset, set by the page) goes into the log.
*/

#include "client.h"

#define BENCH_MAX_FRAMES	65536
#define BENCH_MAX_SCENES	4
#define BENCH_MAX_GPU		16
#define BENCH_WARMUP_FRAMES	60		// one second of demo time
#define BENCH_STEP_NUM		50		// 50/3 ms per frame: 60 Hz of demo time
#define BENCH_STEP_DEN		3

static struct {
	qboolean	running;		// a run, possibly between two recordings
	qboolean	active;			// a recording is playing
	int			scene;			// the recording playing
	int			scenes;
	char		names[BENCH_MAX_SCENES][MAX_QPATH];
	int			start[BENCH_MAX_SCENES + 1];	// first measured frame of each recording
	int			frames;			// frames of this recording, warm-up included
	int			measured;		// durations stored (all recordings)
	long long	last;
	int			lastMessage;
	int			durations[BENCH_MAX_FRAMES];	// microseconds
	byte		snapshot[BENCH_MAX_FRAMES];		// a new snapshot came in during the frame
	// GPU times, summed over the recordings weighted by their frames
	char		gpuNames[BENCH_MAX_GPU][32];
	double		gpuSum[BENCH_MAX_GPU];
	int			gpuCount;
	int			gpuFrames;
} bench;

static cvar_t *cl_benchmarkDemo;
static cvar_t *cl_benchmarkLabel;

typedef struct {
	int		frames;
	double	seconds;
	double	average;		// frames per second
	double	low1;			// fps over the slowest 1% of the frames
	double	low01;			// fps over the slowest 0.1%
	double	worstMsec;
} benchStats_t;

static int Bench_CompareDescending( const void *a, const void *b ) {
	int x = *(const int *)a, y = *(const int *)b;

	return x < y ? 1 : x > y ? -1 : 0;
}

/*
==================
CL_BenchmarkStats

Statistics over frame durations in microseconds; sorts usec (slowest
first). The lows average the slowest frames (at least one) rather than
taking a single percentile, so one hitch counts but does not decide alone.
==================
*/
void CL_BenchmarkStats( int *usec, int count, benchStats_t *out ) {
	double total = 0.0, slow;
	int i, n;

	memset( out, 0, sizeof( *out ) );
	if ( count <= 0 ) {
		return;
	}
	for ( i = 0; i < count; i++ ) {
		total += usec[i];
	}
	qsort( usec, count, sizeof( usec[0] ), Bench_CompareDescending );

	out->frames = count;
	out->seconds = total / 1000000.0;
	out->average = total > 0 ? count * 1000000.0 / total : 0.0;
	out->worstMsec = usec[0] / 1000.0;

	n = ( count + 99 ) / 100;
	for ( slow = 0.0, i = 0; i < n; i++ ) {
		slow += usec[i];
	}
	out->low1 = slow > 0 ? n * 1000000.0 / slow : 0.0;

	n = ( count + 999 ) / 1000;
	for ( slow = 0.0, i = 0; i < n; i++ ) {
		slow += usec[i];
	}
	out->low01 = slow > 0 ? n * 1000000.0 / slow : 0.0;
}

qboolean CL_BenchmarkActive( void ) {
	return bench.active;
}

/*
==================
CL_BenchmarkDemoTime

Demo time of a timedemo frame: 50 ms per frame for a plain timedemo (one
snapshot each), 60 Hz for the benchmark.
==================
*/
int CL_BenchmarkDemoTime( int frames ) {
	if ( bench.active ) {
		return (int)( (long long)frames * BENCH_STEP_NUM / BENCH_STEP_DEN );
	}
	return frames * 50;
}

/*
==================
CL_BenchmarkFrame

Called once per rendered timedemo frame, before it is drawn.
==================
*/
void CL_BenchmarkFrame( void ) {
	long long now;
	int message;

	if ( !bench.active ) {
		return;
	}
	now = Sys_Microseconds();
	message = cl.snap.messageNum;
	if ( bench.frames == BENCH_WARMUP_FRAMES ) {
		re.GpuTimers( qtrue, NULL, 0 );
		bench.start[bench.scene] = bench.measured;
	} else if ( bench.frames > BENCH_WARMUP_FRAMES && bench.measured < BENCH_MAX_FRAMES ) {
		long long duration = now - bench.last;

		bench.snapshot[bench.measured] = message != bench.lastMessage;
		bench.durations[bench.measured++] = duration > 0x7fffffff ? 0x7fffffff : (int)duration;
	}
	bench.last = now;
	bench.lastMessage = message;
	bench.frames++;
}

/* adds one recording's GPU report ("name ms;name ms;...") with its frames */
static void Bench_AddGpu( const char *report, int frames ) {
	char copy[MAX_CVAR_VALUE_STRING], *part, *next, *space;
	int i;

	if ( !report[0] || frames <= 0 ) {
		return;
	}
	Q_strncpyz( copy, report, sizeof( copy ) );
	for ( part = copy; part && *part; part = next ) {
		next = strchr( part, ';' );
		if ( next ) {
			*next++ = '\0';
		}
		space = strrchr( part, ' ' );
		if ( !space ) {
			continue;
		}
		*space = '\0';
		for ( i = 0; i < bench.gpuCount && Q_stricmp( bench.gpuNames[i], part ); i++ ) ;
		if ( i == bench.gpuCount ) {
			if ( i == BENCH_MAX_GPU ) {
				continue;
			}
			Q_strncpyz( bench.gpuNames[i], part, sizeof( bench.gpuNames[i] ) );
			bench.gpuSum[i] = 0.0;
			bench.gpuCount++;
		}
		bench.gpuSum[i] += atof( space + 1 ) * frames;
	}
	bench.gpuFrames += frames;
}

static void Bench_GpuReport( char *out, int size ) {
	int i;

	out[0] = '\0';
	if ( !bench.gpuFrames ) {
		return;
	}
	for ( i = 0; i < bench.gpuCount; i++ ) {
		Q_strcat( out, size, va( "%s%s %.2f", i ? ";" : "", bench.gpuNames[i], bench.gpuSum[i] / bench.gpuFrames ) );
	}
}

static void Bench_Finish( const char *result ) {
	bench.active = qfalse;
	bench.running = qfalse;
	Cvar_Set( "timedemo", "0" );
	Cvar_Set( "cl_benchmarkPending", "" );
	Cvar_Set( "cl_benchmarkResult", result );
	Cvar_SetValue( "cl_benchmarkRuns", Cvar_VariableIntegerValue( "cl_benchmarkRuns" ) + 1 );
}

/*
==================
CL_BenchmarkAbort

The run ended before the recordings did (disconnect, error, a new map).
==================
*/
void CL_BenchmarkAbort( void ) {
	char gpu[2];

	if ( !bench.active ) {
		return;
	}
	re.GpuTimers( qfalse, gpu, sizeof( gpu ) );
	Cvar_Set( "cl_benchmarkGpu", "" );
	Bench_Finish( "aborted" );
	Com_Printf( "Benchmark aborted.\n" );
}

/* the average frame time in ms of the frames with (with = 1) or without a new snapshot */
static double Bench_SnapshotMsec( int first, int last, int with ) {
	double total = 0.0;
	int i, n = 0;

	for ( i = first; i < last; i++ ) {
		if ( bench.snapshot[i] == with ) {
			total += bench.durations[i];
			n++;
		}
	}
	return n ? total / n / 1000.0 : 0.0;
}

/* every frame of the run, for the pattern behind the lows */
static void Bench_WriteFrames( void ) {
	fileHandle_t f = FS_FOpenFileWrite( "benchmark_frames.csv" );
	int scene, i;

	if ( !f ) {
		return;
	}
	FS_Printf( f, "recording,frame,usec,snapshot\n" );
	for ( scene = 0; scene < bench.scenes; scene++ ) {
		for ( i = bench.start[scene]; i < bench.start[scene + 1]; i++ ) {
			FS_Printf( f, "%s,%i,%i,%i\n", bench.names[scene], i - bench.start[scene], bench.durations[i], bench.snapshot[i] );
		}
	}
	FS_FCloseFile( f );
}

static void Bench_Log( const char *label, const benchStats_t *stats, const char *gpu, int vsync, const char *scenes ) {
	char line[MAX_STRING_CHARS * 2];
	qtime_t now;
	fileHandle_t f;

	Com_RealTime( &now );
	Com_sprintf( line, sizeof( line ),
		"%04i-%02i-%02i %02i:%02i\t%s\t%s\t%s\t%ix%i\t%s\tvsync %i\tavg %.1f\t1%% low %.1f\t0.1%% low %.1f\tframes %i\tgpu %s%s%s\n",
		1900 + now.tm_year, 1 + now.tm_mon, now.tm_mday, now.tm_hour, now.tm_min,
		Cvar_VariableString( "version" ), label, Cvar_VariableString( "cl_renderer" ),
		cls.glconfig.vidWidth, cls.glconfig.vidHeight, cls.glconfig.renderer_string, vsync,
		stats->average, stats->low1, stats->low01, stats->frames, gpu[0] ? gpu : "-",
		scenes[0] ? "\t" : "", scenes );
	f = FS_FOpenFileAppend( "benchmark.log" );
	if ( f ) {
		FS_Write( line, strlen( line ), f );
		FS_FCloseFile( f );
	}
}

/*
==================
CL_BenchmarkCompleted

A recording ran through: the next one, or the report.
==================
*/
void CL_BenchmarkCompleted( void ) {
	static int sorted[BENCH_MAX_FRAMES];
	benchStats_t stats, sceneStats;
	char gpu[MAX_CVAR_VALUE_STRING], scenes[MAX_STRING_CHARS], list[MAX_CVAR_VALUE_STRING], *s;
	const char *label;
	int vsync, scene, n;

	if ( !bench.active ) {
		return;
	}
	re.GpuTimers( qfalse, gpu, sizeof( gpu ) );
	if ( bench.frames <= BENCH_WARMUP_FRAMES ) {
		bench.start[bench.scene] = bench.measured;	// too short to measure anything
	}
	bench.start[bench.scene + 1] = bench.measured;
	Bench_AddGpu( gpu, bench.measured - bench.start[bench.scene] );
	bench.active = qfalse;
	Cvar_Set( "timedemo", "0" );

	if ( bench.scene + 1 < bench.scenes ) {
		// the next recording; "demo" disconnects first, so it starts as
		// a pending run (CL_BenchmarkStart)
		bench.scene++;
		Cvar_Set( "cl_benchmarkPending", bench.names[bench.scene] );
		Cbuf_AddText( va( "demo %s\n", bench.names[bench.scene] ) );
		return;
	}

	Bench_GpuReport( gpu, sizeof( gpu ) );
	Cvar_Set( "cl_benchmarkGpu", gpu );
	if ( bench.measured < 10 ) {
		Bench_Finish( "aborted" );
		Com_Printf( "Benchmark: the recordings are too short.\n" );
		return;
	}
	vsync = Cvar_VariableIntegerValue( "r_swapInterval" ) ? 1 : 0;
	label = cl_benchmarkLabel->string[0] ? cl_benchmarkLabel->string : "current";

	Com_Printf( "^3Benchmark^7 (%i recordings, %i frames):\n", bench.scenes, bench.measured );
	scenes[0] = '\0';
	for ( scene = 0; scene < bench.scenes; scene++ ) {
		n = bench.start[scene + 1] - bench.start[scene];
		Com_Memcpy( sorted, bench.durations + bench.start[scene], n * sizeof( int ) );
		CL_BenchmarkStats( sorted, n, &sceneStats );
		Com_Printf( "  %s: average %.1f fps, 1%% low %.1f, 0.1%% low %.1f; frames with a new snapshot %.2f ms, without %.2f ms\n",
			bench.names[scene], sceneStats.average, sceneStats.low1, sceneStats.low01,
			Bench_SnapshotMsec( bench.start[scene], bench.start[scene + 1], 1 ),
			Bench_SnapshotMsec( bench.start[scene], bench.start[scene + 1], 0 ) );
		Q_strcat( scenes, sizeof( scenes ), va( "%s%s avg %.1f 1%% low %.1f 0.1%% low %.1f snap %.2f/%.2f ms",
			scene ? "\t" : "", bench.names[scene], sceneStats.average, sceneStats.low1, sceneStats.low01,
			Bench_SnapshotMsec( bench.start[scene], bench.start[scene + 1], 1 ),
			Bench_SnapshotMsec( bench.start[scene], bench.start[scene + 1], 0 ) ) );
	}
	Bench_WriteFrames();

	Com_Memcpy( sorted, bench.durations, bench.measured * sizeof( int ) );
	CL_BenchmarkStats( sorted, bench.measured, &stats );
	Com_Printf( "  all: average %.1f fps, 1%% low %.1f fps, 0.1%% low %.1f fps, slowest frame %.1f ms\n",
		stats.average, stats.low1, stats.low01, stats.worstMsec );
	if ( gpu[0] ) {
		Q_strncpyz( list, gpu, sizeof( list ) );
		for ( s = list; *s; s++ ) {
			if ( *s == ';' ) *s = ',';
		}
		Com_Printf( "  GPU ms per frame: %s\n", list );
	}
	if ( vsync ) {
		Com_Printf( "  VSync is on: the frame rate cannot rise above the display's refresh rate.\n" );
	}
	Com_Printf( "  Every frame: benchmark_frames.csv\n" );

	Bench_Log( label, &stats, gpu, vsync, scenes );
	Bench_Finish( va( "%.1f %.1f %.1f %i %i", stats.average, stats.low1, stats.low01, stats.frames, vsync ) );
}

/*
==================
CL_Benchmark_f

benchmark [demo ...]
==================
*/
static void CL_Benchmark_f( void ) {
	char list[MAX_CVAR_VALUE_STRING], path[MAX_QPATH], *token;
	const char *p;
	int i;

	if ( Cmd_Argc() > 1 ) {
		Q_strncpyz( list, Cmd_ArgsFrom( 1 ), sizeof( list ) );
	} else {
		Q_strncpyz( list, cl_benchmarkDemo->string, sizeof( list ) );
	}

	CL_BenchmarkAbort();
	Com_Memset( &bench, 0, sizeof( bench ) );
	for ( p = list; bench.scenes < BENCH_MAX_SCENES; ) {
		token = COM_Parse( (char **)&p );
		if ( !token[0] ) {
			break;
		}
		Com_sprintf( path, sizeof( path ), "demos/%s.%s%d", token, DEMOEXT, com_protocol->integer );
		if ( FS_ReadFile( path, NULL ) <= 0 ) {
			Com_Printf( "Benchmark: %s not found.\n", path );
			continue;
		}
		Q_strncpyz( bench.names[bench.scenes++], token, sizeof( bench.names[0] ) );
	}
	if ( !bench.scenes ) {
		Cvar_Set( "cl_benchmarkGpu", "" );
		Bench_Finish( "missing" );
		return;
	}
	for ( i = 0; i <= BENCH_MAX_SCENES; i++ ) {
		bench.start[i] = 0;
	}
	bench.running = qtrue;
	Cvar_Set( "cl_benchmarkPending", bench.names[0] );
	Cbuf_ExecuteText( EXEC_APPEND, va( "demo %s\n", bench.names[0] ) );
}

/*
==================
CL_BenchmarkStart

From CL_PlayDemo_f once the demo file is open: the pending recording begins.
==================
*/
void CL_BenchmarkStart( const char *name ) {
	char pending[MAX_QPATH];

	Cvar_VariableStringBuffer( "cl_benchmarkPending", pending, sizeof( pending ) );
	if ( !pending[0] ) {
		return;
	}
	Cvar_Set( "cl_benchmarkPending", "" );
	if ( !bench.running || Q_stricmpn( name, pending, strlen( pending ) ) ) {
		bench.running = qfalse;		// a different demo was started meanwhile
		return;
	}
	bench.active = qtrue;
	bench.frames = 0;
	bench.lastMessage = 0;
	bench.start[bench.scene] = bench.measured;
	Cvar_Set( "timedemo", "1" );
}

void CL_BenchmarkInit( void ) {
	cl_benchmarkDemo = Cvar_Get( "cl_benchmarkDemo", "benchmark benchmark_sun", 0 );
	Cvar_SetDescription( cl_benchmarkDemo, "Q3Rally: the recordings the benchmark plays, one after the other (demos/<name>)" );
	cl_benchmarkLabel = Cvar_Get( "cl_benchmarkLabel", "", CVAR_TEMP );
	Cvar_Get( "cl_benchmarkPending", "", CVAR_TEMP | CVAR_ROM );
	Cvar_Get( "cl_benchmarkResult", "", CVAR_TEMP | CVAR_ROM );
	Cvar_Get( "cl_benchmarkGpu", "", CVAR_TEMP | CVAR_ROM );
	Cvar_Get( "cl_benchmarkRuns", "0", CVAR_TEMP | CVAR_ROM );
	Cmd_AddCommand( "benchmark", CL_Benchmark_f );
}
