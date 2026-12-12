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
Settings > Graphics > Benchmark: runs the client's "benchmark" command
(cl_benchmark.c) with the current settings, or once per quality preset.

A run ends in the main menu (the demo disconnects), and every preset needs a
renderer restart, which reloads this module; so the sequence lives in cvars:
ui_benchmarkStep (0 idle, 1 one run with the current settings, 10 + n the
all-presets run at preset n) and ui_benchmarkSeen (the cl_benchmarkRuns
already handled). UI_Benchmark_Resume, called when the main menu comes up,
takes the next step. Before the presets the settings are saved with
writeconfig and loaded again at the end, VSync is off meanwhile.

Results per label (ui_benchCurrent, ui_benchLow ... ui_benchUltra):
"<cl_benchmarkResult>|<cl_benchmarkGpu>", for this session; benchmark.log
keeps them all.
*/

#include "ui_local.h"
#include "ui_rally_frontend.h"

#define ID_BENCH_RUN		10
#define ID_BENCH_ALL		11
#define ID_BENCH_BACK		12

#define BENCH_STEP_SINGLE	1
#define BENCH_STEP_PRESETS	10
#define BENCH_RESTORE_CFG	"q3r_benchmark_restore.cfg"

static const char *benchLabels[GFX_NUM_PRESETS + 1] = { "Low", "Medium", "High", "Ultra", "Current" };
#define BENCH_CURRENT		GFX_NUM_PRESETS

typedef struct {
	menuframework_s	menu;
	menutext_s		run;
	menutext_s		all;
	menutext_s		back;
	char			text[2048];
} benchmarkMenu_t;

static benchmarkMenu_t s_bench;

static int Bench_Step( void ) {
	return (int)trap_Cvar_VariableValue( "ui_benchmarkStep" );
}

static void Bench_SetLabel( int index ) {
	trap_Cvar_Set( "cl_benchmarkLabel", benchLabels[index] );
}

static void Bench_StartRun( const char *commands ) {
	trap_Cvar_Set( "ui_benchmarkSeen", va( "%i", (int)trap_Cvar_VariableValue( "cl_benchmarkRuns" ) ) );
	trap_Cmd_ExecuteText( EXEC_APPEND, commands );
}

/* the commands for one preset of the all-presets run */
static void Bench_StartPreset( int level ) {
	UI_GfxPreset_Apply( level );
	trap_Cvar_Set( "r_swapInterval", "0" );
	Bench_SetLabel( level );
	trap_Cvar_Set( "ui_benchmarkStep", va( "%i", BENCH_STEP_PRESETS + level ) );
	Bench_StartRun( "vid_restart\nbenchmark\n" );
}

/*
==================
Bench_Format

One result: "Label: 143.2 fps average, 1% low 98.1, 0.1% low 75.0" and the
GPU line.
==================
*/
static void Bench_Format( int index, char *out, int size ) {
	char stored[MAX_CVAR_VALUE_STRING], gpu[MAX_CVAR_VALUE_STRING], line[512], *bar, *s;
	float average, low1, low01;
	int frames, vsync;

	out[0] = '\0';
	trap_Cvar_VariableStringBuffer( va( "ui_bench%s", benchLabels[index] ), stored, sizeof( stored ) );
	if ( !stored[0] ) {
		return;
	}
	bar = strchr( stored, '|' );
	gpu[0] = '\0';
	if ( bar ) {
		*bar = '\0';
		Q_strncpyz( gpu, bar + 1, sizeof( gpu ) );
	}
	if ( !Q_stricmp( stored, "aborted" ) ) {
		Com_sprintf( out, size, "%s: stopped before the end\n", benchLabels[index] );
		return;
	}
	if ( !Q_stricmp( stored, "missing" ) ) {
		Com_sprintf( out, size, "%s: the benchmark recording (demos/benchmark) is missing\n", benchLabels[index] );
		return;
	}
	// "avg low1 low01 frames vsync" (the QVM's sscanf does not count its fields)
	{
		float values[5];
		const char *p = stored;
		int count;

		for ( count = 0; count < 5 && *p; count++ ) {
			while ( *p == ' ' ) p++;
			if ( !*p ) break;
			values[count] = atof( p );
			while ( *p && *p != ' ' ) p++;
		}
		if ( count < 5 ) {
			return;
		}
		average = values[0];
		low1 = values[1];
		low01 = values[2];
		frames = (int)values[3];
		vsync = (int)values[4];
		(void)frames;
	}
	Com_sprintf( line, sizeof( line ), "%s: %.1f fps average, 1%% low %.1f, 0.1%% low %.1f%s\n",
		benchLabels[index], average, low1, low01, vsync ? " (VSync on)" : "" );
	Q_strcat( out, size, line );
	if ( gpu[0] ) {
		// "shadows 1.20;...;total 6.90" -> "GPU 6.9 ms per frame: shadows 1.20, ..."
		char *total = strstr( gpu, ";total " );

		if ( total ) {
			*total = '\0';
			Com_sprintf( line, sizeof( line ), "    GPU %.1f ms per frame: ", atof( total + 7 ) );
		} else {
			Q_strncpyz( line, "    GPU ms per frame: ", sizeof( line ) );
		}
		// each "name ms" with one decimal, joined by ", "
		for ( s = gpu; s && *s; ) {
			char part[64], *end = strchr( s, ';' ), *space;

			Q_strncpyz( part, s, end && end - s + 1 < (int)sizeof( part ) ? end - s + 1 : sizeof( part ) );
			space = strrchr( part, ' ' );
			if ( space ) {
				*space = '\0';
				Q_strcat( line, sizeof( line ), va( "%s%s %.1f", s == gpu ? "" : ", ", part, atof( space + 1 ) ) );
			}
			s = end ? end + 1 : NULL;
		}
		Q_strcat( line, sizeof( line ), "\n" );
		Q_strcat( out, size, line );
	}
}

/*
==================
UI_WebBenchmarkDescription

The page text for the settings screen.
==================
*/
const char *UI_WebBenchmarkDescription( void ) {
	char line[1024];
	int step, i;
	qboolean any = qfalse;

	// a run that ended without leaving this page (the recording is missing)
	if ( Bench_Step() && (int)trap_Cvar_VariableValue( "cl_benchmarkRuns" ) != (int)trap_Cvar_VariableValue( "ui_benchmarkSeen" ) ) {
		UI_Benchmark_Resume( qfalse );
		s_bench.run.generic.flags &= ~QMF_GRAYED;
		s_bench.all.generic.flags &= ~QMF_GRAYED;
	}
	step = Bench_Step();

	Q_strncpyz( s_bench.text,
		"Plays two recorded races (Riviera Run in the rain, Country in sunshine) as fast as your PC "
		"renders them and measures every frame; a key press stops it. All presets runs Low, Medium, High "
		"and Ultra one after the other with VSync off and puts your settings back afterwards.\n\n", sizeof( s_bench.text ) );

	if ( step == BENCH_STEP_SINGLE ) {
		Q_strcat( s_bench.text, sizeof( s_bench.text ), "Running with the current settings...\n\n" );
	} else if ( step >= BENCH_STEP_PRESETS && step < BENCH_STEP_PRESETS + GFX_NUM_PRESETS ) {
		Com_sprintf( line, sizeof( line ), "Running %s (%i of %i)...\n\n", benchLabels[step - BENCH_STEP_PRESETS],
			step - BENCH_STEP_PRESETS + 1, GFX_NUM_PRESETS );
		Q_strcat( s_bench.text, sizeof( s_bench.text ), line );
	}

	for ( i = BENCH_CURRENT; i >= 0; i-- ) {
		int index = i == BENCH_CURRENT ? BENCH_CURRENT : GFX_NUM_PRESETS - 1 - i;	// Current, then Low ... Ultra

		Bench_Format( index, line, sizeof( line ) );
		if ( line[0] ) {
			Q_strcat( s_bench.text, sizeof( s_bench.text ), line );
			any = qtrue;
		}
	}
	if ( !any ) {
		Q_strcat( s_bench.text, sizeof( s_bench.text ), "No result yet.\n" );
	}
	Q_strcat( s_bench.text, sizeof( s_bench.text ),
		"\nEvery run is also written to benchmark.log in your Q3Rally folder." );
	return s_bench.text;
}

static void Bench_Event( void *ptr, int event ) {
	if ( event != QM_ACTIVATED ) {
		return;
	}
	switch ( ( (menucommon_s *)ptr )->id ) {
	case ID_BENCH_RUN:
		Bench_SetLabel( BENCH_CURRENT );
		trap_Cvar_Set( "ui_benchmarkStep", va( "%i", BENCH_STEP_SINGLE ) );
		Bench_StartRun( "benchmark\n" );
		break;
	case ID_BENCH_ALL:
		trap_Cmd_ExecuteText( EXEC_NOW, "writeconfig " BENCH_RESTORE_CFG "\n" );
		Bench_StartPreset( 0 );
		break;
	case ID_BENCH_BACK:
		UI_PopMenu();
		break;
	}
}

static void Bench_Draw( void ) {
	static vec4_t scrim = UI_FRONTEND_COLOR_SCRIM;

	Frontend_DrawBackground( scrim );
	Menu_Draw( &s_bench.menu );
}

static void Bench_AddButton( menutext_s *item, int id, const char *label, int y ) {
	item->generic.type = MTYPE_PTEXT;
	item->generic.flags = QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	item->generic.callback = Bench_Event;
	item->generic.id = id;
	item->generic.x = 40;
	item->generic.y = y;
	item->string = (char *)label;
	item->color = text_color_normal;
	item->style = UI_LEFT | UI_SMALLFONT;
	Menu_AddItem( &s_bench.menu, item );
}

/*
==================
UI_BenchmarkMenu
==================
*/
void UI_BenchmarkMenu( void ) {
	int step = Bench_Step();

	memset( &s_bench.menu, 0, sizeof( s_bench.menu ) );
	s_bench.menu.fullscreen = qtrue;
	s_bench.menu.wrapAround = qtrue;
	s_bench.menu.draw = Bench_Draw;

	Bench_AddButton( &s_bench.run, ID_BENCH_RUN, "Run benchmark", 380 );
	Bench_AddButton( &s_bench.all, ID_BENCH_ALL, "All presets", 404 );
	Bench_AddButton( &s_bench.back, ID_BENCH_BACK, "Back", 428 );
	if ( step ) {
		// a run is under way (between two presets): nothing to start
		s_bench.run.generic.flags |= QMF_GRAYED;
		s_bench.all.generic.flags |= QMF_GRAYED;
	}
	Frontend_SetBackButton( &s_bench.back.generic );
	UI_PushMenu( &s_bench.menu );
}

menuframework_s *UI_WebBenchmarkMenu( void ) {
	return uis.activemenu == &s_bench.menu ? &s_bench.menu : NULL;
}

/* back to Settings > Graphics > Benchmark */
static void Bench_ShowPage( void ) {
	UI_SetupMenu();
	UI_GraphicsOptionsMenu();
	UI_BenchmarkMenu();
}

/*
==================
UI_Benchmark_Resume

The main menu is up: after a run, after a renderer restart between two
presets, or after the settings came back. Takes the next step; shows the
page when showPage. qtrue when the benchmark took over (the page is up, or
the settings are on their way back).
==================
*/
qboolean UI_Benchmark_Resume( qboolean showPage ) {
	char result[MAX_CVAR_VALUE_STRING], gpu[MAX_CVAR_VALUE_STRING];
	int step = Bench_Step(), runs, level;

	if ( !step ) {
		if ( trap_Cvar_VariableValue( "ui_benchmarkShow" ) ) {
			trap_Cvar_Set( "ui_benchmarkShow", "0" );
			if ( showPage ) {
				Bench_ShowPage();
			}
			return qtrue;
		}
		return qfalse;
	}

	runs = (int)trap_Cvar_VariableValue( "cl_benchmarkRuns" );
	if ( runs == (int)trap_Cvar_VariableValue( "ui_benchmarkSeen" ) ) {
		// the renderer restart before a preset's run: the run comes next
		if ( showPage ) {
			Bench_ShowPage();
		}
		return qtrue;
	}
	trap_Cvar_Set( "ui_benchmarkSeen", va( "%i", runs ) );

	trap_Cvar_VariableStringBuffer( "cl_benchmarkResult", result, sizeof( result ) );
	trap_Cvar_VariableStringBuffer( "cl_benchmarkGpu", gpu, sizeof( gpu ) );
	level = step >= BENCH_STEP_PRESETS ? step - BENCH_STEP_PRESETS : BENCH_CURRENT;
	if ( level < 0 || level > BENCH_CURRENT ) {
		level = BENCH_CURRENT;
	}
	trap_Cvar_Set( va( "ui_bench%s", benchLabels[level] ), va( "%s|%s", result, gpu ) );

	if ( step == BENCH_STEP_SINGLE ) {
		trap_Cvar_Set( "ui_benchmarkStep", "0" );
		if ( showPage ) {
			Bench_ShowPage();
		}
		return qtrue;
	}

	// all presets: the next one, or the player's settings back
	if ( level + 1 < GFX_NUM_PRESETS && strchr( result, '.' ) ) {
		Bench_StartPreset( level + 1 );
		if ( showPage ) {
			Bench_ShowPage();
		}
		return qtrue;
	}
	trap_Cvar_Set( "ui_benchmarkStep", "0" );
	trap_Cvar_Set( "ui_benchmarkShow", "1" );
	trap_Cmd_ExecuteText( EXEC_APPEND, "exec " BENCH_RESTORE_CFG "\nvid_restart\n" );
	return qtrue;
}

void UI_Benchmark_Register( void ) {
	int i;

	trap_Cvar_Register( NULL, "ui_benchmarkStep", "0", CVAR_TEMP );
	trap_Cvar_Register( NULL, "ui_benchmarkSeen", "0", CVAR_TEMP );
	trap_Cvar_Register( NULL, "ui_benchmarkShow", "0", CVAR_TEMP );
	for ( i = 0; i <= BENCH_CURRENT; i++ ) {
		trap_Cvar_Register( NULL, va( "ui_bench%s", benchLabels[i] ), "", CVAR_TEMP );
	}
}
