/*
===========================================================================
Copyright (C) 2026 Q3Rally Team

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
===========================================================================
Video export

"demoexport <file in demos/>" plays the recording full screen at a fixed
frame rate (cl_exportFps) and hands every frame to ffmpeg, which makes an
H.264 MP4 of it in videos/. The frames come from the AVI writer's sink
(cl_avi.c), taken in SCR_DrawScreenField before the progress line is
drawn, so it stays out of the video. The sound goes to a WAV beside it and
is put in at the end (AAC). Any key cancels, as in every demo; a cancelled
export leaves nothing behind. cl_exportHud 0 leaves the HUD out.

ffmpeg: cl_videoEncoder, else the one that comes with the game
(tools/ffmpeg/ in every package, built by tools/ffmpeg/build_ffmpeg.sh), else
the system's (PATH).
"videoencodercheck" puts the one found in cl_videoEncoderFound for the demo
archive, which offers the export only then. cl_exportNotice: the result.
===========================================================================
*/

#include "client.h"

#ifdef _WIN32
#define EXPORT_FFMPEG_EXE	"ffmpeg.exe"
#else
#define EXPORT_FFMPEG_EXE	"ffmpeg"
#endif

#define EXPORT_WAV_HEADER	44

typedef enum {
	EXPORT_IDLE,
	EXPORT_PENDING,		/* the demo is loading */
	EXPORT_RUNNING
} exportState_t;

cvar_t	*cl_videoEncoder;
cvar_t	*cl_exportFps;
cvar_t	*cl_exportHud;

static struct {
	exportState_t	state;
	char			demo[MAX_QPATH];		/* in demos/ */
	char			out[MAX_QPATH];			/* videos/<name>.mp4 */
	char			video[MAX_QPATH];		/* the picture alone, before the sound goes in */
	char			wav[MAX_QPATH];
	char			encoder[MAX_OSPATH];
	qboolean		x264;
	sysProcess_t	*proc;
	fileHandle_t	wavFile;
	int				wavBytes, audioRate;
	byte			*frame;
	int				width, height, fps;
	qboolean		writeFailed, completed;
	int				startTime;				/* cl.snap.serverTime of the first frame */
	int				length;					/* ms, from the recording's label; 0 unknown */
	int				pendingSince;
	qboolean		toArchive;				/* back to the demo archive once disconnected */
	char			savedDraw2D[16];
	int				savedFrameRate;
} ex;

qboolean CL_Export_Running( void ) {
	return ex.state == EXPORT_RUNNING;
}

/* one argument for the command line */
static void CL_Export_Arg( char *line, int size, const char *arg ) {
	char quoted[MAX_OSPATH * 2];
	int i, n = 0;

#ifdef _WIN32
	Com_sprintf( quoted, sizeof( quoted ), "\"%s\"", arg );	/* no " in a Windows path */
	(void)i;
	(void)n;
#else
	quoted[n++] = '\'';
	for ( i = 0; arg[i] && n < (int)sizeof( quoted ) - 6; i++ ) {
		if ( arg[i] == '\'' ) {
			memcpy( quoted + n, "'\\''", 4 );
			n += 4;
		} else {
			quoted[n++] = arg[i];
		}
	}
	quoted[n++] = '\'';
	quoted[n] = 0;
#endif
	if ( line[0] ) Q_strcat( line, size, " " );
	Q_strcat( line, size, quoted );
}

static void CL_Export_Args( char *line, int size, const char *args ) {
	Q_strcat( line, size, " " );
	Q_strcat( line, size, args );
}

/* a file in the game's home folder, for ffmpeg */
static const char *CL_Export_OSPath( const char *qpath ) {
	return FS_BuildOSPath( Cvar_VariableString( "fs_homepath" ), FS_GetCurrentGameDir(), qpath );
}

/* ffmpeg that runs; x264: it has the H.264 encoder */
static qboolean CL_Export_TryEncoder( const char *program, qboolean *x264 ) {
	char line[MAX_OSPATH * 2], output[16384];

	line[0] = 0;
	CL_Export_Arg( line, sizeof( line ), program );
	CL_Export_Args( line, sizeof( line ), "-hide_banner -encoders" );
	if ( Sys_ProcessRun( line, output, sizeof( output ) ) != 0 || !strstr( output, "aac" ) )
		return qfalse;
	*x264 = strstr( output, "libx264" ) ? qtrue : qfalse;
	return qtrue;
}

/* the ffmpeg of the install: tools/ffmpeg/ beside baseq3r (in the app
   bundle on macOS, fs_apppath, when the game was not started by the launcher) */
static qboolean CL_Export_TryBundled( const char *root ) {
	char bundled[MAX_OSPATH];

	if ( !root[0] )
		return qfalse;
	Q_strncpyz( bundled, FS_BuildOSPath( root, "tools", "ffmpeg/" EXPORT_FFMPEG_EXE ), sizeof( bundled ) );
	if ( !CL_Export_TryEncoder( bundled, &ex.x264 ) )
		return qfalse;
	Q_strncpyz( ex.encoder, bundled, sizeof( ex.encoder ) );
	return qtrue;
}

static qboolean CL_Export_FindEncoder( void ) {
	ex.encoder[0] = 0;
	if ( cl_videoEncoder->string[0] && CL_Export_TryEncoder( cl_videoEncoder->string, &ex.x264 ) ) {
		Q_strncpyz( ex.encoder, cl_videoEncoder->string, sizeof( ex.encoder ) );
	} else if ( !CL_Export_TryBundled( Cvar_VariableString( "fs_basepath" ) ) &&
	            !CL_Export_TryBundled( Cvar_VariableString( "fs_apppath" ) ) ) {
		if ( CL_Export_TryEncoder( "ffmpeg", &ex.x264 ) )
			Q_strncpyz( ex.encoder, "ffmpeg", sizeof( ex.encoder ) );
	}
	Cvar_Set( "cl_videoEncoderFound", ex.encoder );
	return ex.encoder[0] ? qtrue : qfalse;
}

static void CL_Export_EncoderCheck_f( void ) {
	if ( ex.state != EXPORT_IDLE )
		return;
	if ( CL_Export_FindEncoder() )
		Com_Printf( "Video export: %s%s\n", ex.encoder, ex.x264 ? " (H.264)" : "" );
	else
		Com_Printf( "Video export: ffmpeg was not found.\n" );
}

/* the sink's frame: raw BGR, bottom up, padded rows -> ffmpeg */
static void CL_Export_Video( const byte *bgr, int width, int height, int stride ) {
	int y, row = width * 3;

	if ( !ex.proc || ex.writeFailed || width != ex.width || height != ex.height )
		return;
	for ( y = 0; y < height; y++ )
		Com_Memcpy( ex.frame + y * row, bgr + y * stride, row );
	if ( !Sys_ProcessWrite( ex.proc, ex.frame, row * height ) )
		ex.writeFailed = qtrue;
}

static void CL_Export_Audio( const byte *pcm, int size ) {
	if ( !ex.wavFile )
		return;
	FS_Write( pcm, size, ex.wavFile );
	ex.wavBytes += size;
}

static void CL_Export_WavHeader( void ) {
	byte h[EXPORT_WAV_HEADER];
	int rate = ex.audioRate, blockAlign = 4;

#define LE32( o, v ) ( h[o] = (v) & 255, h[o + 1] = ( (v) >> 8 ) & 255, h[o + 2] = ( (v) >> 16 ) & 255, h[o + 3] = ( (unsigned)(v) >> 24 ) & 255 )
#define LE16( o, v ) ( h[o] = (v) & 255, h[o + 1] = ( (v) >> 8 ) & 255 )
	memcpy( h, "RIFF", 4 );
	LE32( 4, 36 + ex.wavBytes );
	memcpy( h + 8, "WAVEfmt ", 8 );
	LE32( 16, 16 );
	LE16( 20, 1 );				/* PCM */
	LE16( 22, 2 );				/* stereo */
	LE32( 24, rate );
	LE32( 28, rate * blockAlign );
	LE16( 32, blockAlign );
	LE16( 34, 16 );
	memcpy( h + 36, "data", 4 );
	LE32( 40, ex.wavBytes );
#undef LE32
#undef LE16
	FS_Seek( ex.wavFile, 0, FS_SEEK_SET );
	FS_Write( h, sizeof( h ), ex.wavFile );
}

static void CL_Export_Restore( void ) {
	Cvar_SetValue( "cl_aviFrameRate", ex.savedFrameRate );
	if ( ex.savedDraw2D[0] )
		Cvar_Set( "cg_draw2D", ex.savedDraw2D );
	Cvar_Set( "cl_exporting", "0" );
	ex.state = EXPORT_IDLE;
}

static void CL_Export_Fail( const char *why ) {
	Com_Printf( S_COLOR_YELLOW "Video export: %s\n", why );
	Cvar_Set( "cl_exportNotice", why );
}

/* the sink was closed (cl_avi.c): the demo ended, or was cancelled */
void CL_Export_SinkClosed( int frames ) {
	char line[MAX_OSPATH * 6];
	int status;
	qboolean ok;

	if ( ex.state != EXPORT_RUNNING )
		return;
	status = Sys_ProcessClose( ex.proc );
	ex.proc = NULL;
	if ( ex.frame ) {
		Z_Free( ex.frame );
		ex.frame = NULL;
	}
	if ( ex.wavFile ) {
		CL_Export_WavHeader();
		FS_FCloseFile( ex.wavFile );
		ex.wavFile = 0;
	}
	ok = ex.completed && status == 0 && !ex.writeFailed && frames > 0;
	if ( ok && ex.wav[0] && ex.wavBytes > 0 ) {
		/* the sound in: the picture as it is, AAC */
		line[0] = 0;
		CL_Export_Arg( line, sizeof( line ), ex.encoder );
		CL_Export_Args( line, sizeof( line ), "-hide_banner -loglevel error -y -i" );
		CL_Export_Arg( line, sizeof( line ), CL_Export_OSPath( ex.video ) );
		CL_Export_Args( line, sizeof( line ), "-i" );
		CL_Export_Arg( line, sizeof( line ), CL_Export_OSPath( ex.wav ) );
		CL_Export_Args( line, sizeof( line ), "-map 0:v -map 1:a -c:v copy -c:a aac -b:a 192k -shortest -movflags +faststart" );
		CL_Export_Arg( line, sizeof( line ), CL_Export_OSPath( ex.out ) );
		ok = Sys_ProcessRun( line, NULL, 0 ) == 0 ? qtrue : qfalse;
	} else if ( ok && strcmp( ex.video, ex.out ) ) {
		FS_Rename( ex.video, ex.out );
	}
	if ( ex.wav[0] ) FS_HomeRemove( ex.wav );
	if ( strcmp( ex.video, ex.out ) ) FS_HomeRemove( ex.video );
	if ( !ok ) FS_HomeRemove( ex.out );

	if ( ok ) {
		int seconds = frames / ( ex.fps > 0 ? ex.fps : 1 );
		Cvar_Set( "cl_exportNotice", va( "Video saved: %s (%d:%02d)", ex.out, seconds / 60, seconds % 60 ) );
		Com_Printf( "Video export: %s, %d frames\n", ex.out, frames );
	} else if ( !ex.completed ) {
		Cvar_Set( "cl_exportNotice", "Video export cancelled." );
	} else {
		CL_Export_Fail( va( "ffmpeg could not make the video (status %d).", status ) );
	}
	CL_Export_Restore();
	ex.toArchive = qtrue;
}

/* CL_DemoCompleted: the whole recording went through */
void CL_Export_DemoCompleted( void ) {
	if ( ex.state == EXPORT_RUNNING )
		ex.completed = qtrue;
}

/* the first frame of the demo: ffmpeg and the sink */
static void CL_Export_Begin( void ) {
	char line[MAX_OSPATH * 6], size[64];
	int audioRate = 0;

	ex.width = cls.glconfig.vidWidth;
	ex.height = cls.glconfig.vidHeight;
	if ( !CL_OpenVideoSink( ex.fps, CL_Export_Video, CL_Export_Audio, &audioRate ) ) {
		CL_Export_Fail( "the video capture could not start." );
		CL_Export_Restore();
		return;
	}
	ex.audioRate = audioRate;
	ex.wav[0] = 0;
	ex.wavBytes = 0;
	Q_strncpyz( ex.video, ex.out, sizeof( ex.video ) );
	if ( audioRate > 0 ) {
		COM_StripExtension( ex.out, ex.wav, sizeof( ex.wav ) );
		Q_strncpyz( ex.video, ex.wav, sizeof( ex.video ) );
		Q_strcat( ex.wav, sizeof( ex.wav ), ".export.wav" );
		Q_strcat( ex.video, sizeof( ex.video ), ".export.mp4" );
		ex.wavFile = FS_FOpenFileWrite( ex.wav );
		if ( ex.wavFile ) {
			byte zero[EXPORT_WAV_HEADER] = { 0 };
			FS_Write( zero, sizeof( zero ), ex.wavFile );
		} else {
			ex.wav[0] = 0;
			Q_strncpyz( ex.video, ex.out, sizeof( ex.video ) );
		}
	}
	/* the folder for ffmpeg */
	FS_CreatePath( (char *)CL_Export_OSPath( ex.video ) );

	ex.frame = Z_Malloc( ex.width * 3 * ex.height );
	line[0] = 0;
	CL_Export_Arg( line, sizeof( line ), ex.encoder );
	Com_sprintf( size, sizeof( size ), "%dx%d -r %d", ex.width, ex.height, ex.fps );
	CL_Export_Args( line, sizeof( line ), va( "-hide_banner -loglevel error -y -f rawvideo -pix_fmt bgr24 -s %s -i - -vf", size ) );
	CL_Export_Arg( line, sizeof( line ), "vflip,scale=trunc(iw/2)*2:trunc(ih/2)*2" );
	CL_Export_Args( line, sizeof( line ), ex.x264 ? "-c:v libx264 -preset veryfast -crf 20 -pix_fmt yuv420p -movflags +faststart"
	                                              : "-pix_fmt yuv420p -q:v 2 -movflags +faststart" );
	CL_Export_Arg( line, sizeof( line ), CL_Export_OSPath( ex.video ) );
	ex.proc = Sys_ProcessOpenWrite( line );
	if ( !ex.proc ) {
		CL_Export_Fail( "ffmpeg did not start." );
		CL_CloseAVI();		/* -> CL_Export_SinkClosed, which only counts a running export */
		if ( ex.frame ) { Z_Free( ex.frame ); ex.frame = NULL; }
		if ( ex.wavFile ) { FS_FCloseFile( ex.wavFile ); ex.wavFile = 0; FS_HomeRemove( ex.wav ); }
		CL_Export_Restore();
		CL_Disconnect( qtrue );
		return;
	}
	ex.writeFailed = qfalse;
	ex.completed = qfalse;
	ex.startTime = cl.snap.serverTime;
	ex.state = EXPORT_RUNNING;
}

/* every frame (CL_Frame) */
void CL_Export_Frame( void ) {
	if ( ex.state == EXPORT_PENDING ) {
		if ( clc.demoplaying && clc.state == CA_ACTIVE && cl.snap.valid ) {
			CL_Export_Begin();
		} else if ( cls.realtime - ex.pendingSince > 60000 ||
		            ( clc.state == CA_DISCONNECTED && cls.realtime - ex.pendingSince > 2000 ) ) {
			CL_Export_Fail( "the recording could not be played." );
			CL_Export_Restore();
			ex.toArchive = qtrue;
		}
	} else if ( ex.state == EXPORT_RUNNING && ex.writeFailed ) {
		CL_Export_Fail( "ffmpeg stopped taking frames." );
		ex.completed = qfalse;
		CL_Disconnect( qtrue );
	}
	if ( ex.toArchive && ex.state == EXPORT_IDLE && clc.state == CA_DISCONNECTED && uivm ) {
		ex.toArchive = qfalse;
		VM_Call( uivm, UI_SET_ACTIVE_MENU, UIMENU_DEMOS );
	}
}

/* over the picture, after it was taken: how far it got */
void CL_Export_DrawOverlay( void ) {
	char text[96];
	float frac = 0.0f;
	int elapsed;
	vec4_t back = { 0.0f, 0.0f, 0.0f, 0.75f }, bar = { 1.0f, 0.33f, 0.0f, 1.0f };

	if ( ex.state != EXPORT_RUNNING || !cl.snap.valid )
		return;
	elapsed = cl.snap.serverTime - ex.startTime;
	if ( ex.length > 0 ) {
		frac = (float)elapsed / ex.length;
		if ( frac > 1.0f ) frac = 1.0f;
		Com_sprintf( text, sizeof( text ), "EXPORTING VIDEO  %d%%  -  ANY KEY CANCELS", (int)( frac * 100.0f ) );
	} else {
		Com_sprintf( text, sizeof( text ), "EXPORTING VIDEO  %d:%02d  -  ANY KEY CANCELS", elapsed / 60000, elapsed / 1000 % 60 );
	}
	SCR_FillRect( 0, 0, SCREEN_WIDTH, 22, back );
	if ( ex.length > 0 )
		SCR_FillRect( 0, 20, SCREEN_WIDTH * frac, 2, bar );
	SCR_DrawSmallStringExt( 8, (int)( 22.0f * cls.glconfig.vidHeight / 480.0f - SMALLCHAR_HEIGHT ) / 2, text,
	                        g_color_table[7], qtrue, qfalse );	/* in pixels */
}

/* the length the recording's label knows, in ms */
static int CL_Export_Length( const char *demo ) {
	char path[MAX_QPATH], info[MAX_INFO_STRING];
	fileHandle_t f;
	int len;

	COM_StripExtension( va( "demos/%s", demo ), path, sizeof( path ) );
	Q_strcat( path, sizeof( path ), ".txt" );
	len = FS_FOpenFileRead( path, &f, qtrue );
	if ( len <= 0 || !f ) {
		if ( f ) FS_FCloseFile( f );
		return 0;
	}
	if ( len >= (int)sizeof( info ) ) len = sizeof( info ) - 1;
	FS_Read( info, len, f );
	FS_FCloseFile( f );
	info[len] = 0;
	return atoi( Info_ValueForKey( info, "length" ) ) * 1000;
}

/* demoexport <file in demos/> */
static void CL_Export_f( void ) {
	char base[MAX_QPATH];
	const char *arg;
	int n;

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "demoexport <file in demos/>\n" );
		return;
	}
	if ( ex.state != EXPORT_IDLE ) {
		Com_Printf( "A video export is running.\n" );
		return;
	}
	arg = Cmd_Argv( 1 );
	if ( !arg[0] || strchr( arg, '/' ) || strchr( arg, '\\' ) || strstr( arg, ".." ) ||
	     !FS_FileExists( va( "demos/%s", arg ) ) ) {
		CL_Export_Fail( "no such recording." );
		return;
	}
	if ( !CL_Export_FindEncoder() ) {
		CL_Export_Fail( "ffmpeg was not found. Install it, or set cl_videoEncoder to its path." );
		return;
	}
	Q_strncpyz( ex.demo, arg, sizeof( ex.demo ) );
	COM_StripExtension( arg, base, sizeof( base ) );
	Com_sprintf( ex.out, sizeof( ex.out ), "videos/%s.mp4", base );
	for ( n = 2; FS_FileExists( ex.out ) && n < 100; n++ )
		Com_sprintf( ex.out, sizeof( ex.out ), "videos/%s_%d.mp4", base, n );
	ex.length = CL_Export_Length( arg );
	ex.fps = cl_exportFps->integer;
	if ( ex.fps < 24 ) ex.fps = 24;
	if ( ex.fps > 120 ) ex.fps = 120;

	ex.savedFrameRate = cl_aviFrameRate->integer;
	Cvar_SetValue( "cl_aviFrameRate", ex.fps );
	ex.savedDraw2D[0] = 0;
	if ( !cl_exportHud->integer ) {
		Q_strncpyz( ex.savedDraw2D, Cvar_VariableString( "cg_draw2D" ), sizeof( ex.savedDraw2D ) );
		Cvar_Set( "cg_draw2D", "0" );
	}
	Cvar_Set( "cl_exportNotice", "" );
	Cvar_Set( "cl_exporting", "1" );
	ex.state = EXPORT_PENDING;
	ex.pendingSince = cls.realtime;
	ex.toArchive = qfalse;
	Cbuf_ExecuteText( EXEC_APPEND, va( "demo \"%s\"\n", arg ) );
}

void CL_Export_Init( void ) {
	cl_videoEncoder = Cvar_Get( "cl_videoEncoder", "", CVAR_ARCHIVE | CVAR_PROTECTED );
	cl_exportFps = Cvar_Get( "cl_exportFps", "60", CVAR_ARCHIVE );
	cl_exportHud = Cvar_Get( "cl_exportHud", "1", CVAR_ARCHIVE );
	Cvar_Get( "cl_videoEncoderFound", "", CVAR_ROM );
	Cvar_Get( "cl_exportNotice", "", CVAR_ROM );
	Cvar_Get( "cl_exporting", "0", CVAR_ROM );
	Cmd_AddCommand( "demoexport", CL_Export_f );
	Cmd_AddCommand( "videoencodercheck", CL_Export_EncoderCheck_f );
}
