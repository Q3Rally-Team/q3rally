/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2002-2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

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
// cg_players.c -- handle the media and animation for player entities
#include "cg_local.h"
#define RALLY_WHEELS_IMPLEMENTATION
#include "../qcommon/rally_wheels.h"

char	*cg_customSoundNames[MAX_CUSTOM_SOUNDS] = {
// Q3Rally Code Start
        "*horn.wav",
// END
        "*death1.wav",
        "*death2.wav",
        "*death3.wav",
        "*jump1.wav",
        "*pain25_1.wav",
        "*pain50_1.wav",
        "*pain75_1.wav",
        "*pain100_1.wav",
        "*falling1.wav",
        "*gasp.wav",
        "*drown.wav",
        "*fall1.wav",
        "*taunt.wav"
};


/*
================
CG_CustomSound

================
*/
sfxHandle_t	CG_CustomSound( int clientNum, const char *soundName ) {
	clientInfo_t *ci;
	int i;

        if ( !soundName ) {
                return 0;
        }

	if ( soundName[0] != '*' ) {
		return trap_S_RegisterSound( soundName, qfalse );
	}

	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		clientNum = 0;
	}
	ci = &cgs.clientinfo[ clientNum ];

	for ( i = 0 ; i < MAX_CUSTOM_SOUNDS && cg_customSoundNames[i] ; i++ ) {
		if ( !strcmp( soundName, cg_customSoundNames[i] ) ) {
			return ci->sounds[i];
		}
	}

	CG_Error( "Unknown custom sound: %s", soundName );
	return 0;
}



/*
=============================================================================

CLIENT INFO

=============================================================================
*/

#if 0 // ZTM: Not used by Q3Rally
/*
======================
CG_ParseAnimationFile

Read a configuration file containing animation counts and rates
models/players/visor/animation.cfg, etc
======================
*/
// Q3Rally Code Start (change function to do q3rally related stuff)
static qboolean	CG_ParseAnimationFile( const char *filename, clientInfo_t *ci ) {
	char		*text_p, *prev;
	char		*token;
	char		text[20000];
	fileHandle_t	f;
// Q3Rally Code Start
//	char		texturename[MAX_QPATH];

	// setup default incase this fails for some reason
	Q_strncpyz( ci->plateName, DEFAULT_PLATE, sizeof( ci->plateName ) );
// END

	// load the file
	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( len <= 0 ) {
		return qfalse;
	}
	if ( len >= sizeof( text ) - 1 ) {
		CG_Printf( "File %s too long\n", filename );
		trap_FS_FCloseFile( f );
		return qfalse;
	}
	trap_FS_Read( text, len, f );
	text[len] = 0;
	trap_FS_FCloseFile( f );

	// parse the text
	text_p = text;

	// read optional parameters
	while ( 1 ) {
		prev = text_p;	// so we can unget
		token = COM_Parse( &text_p );
		if ( !token ) {
			break;
		}

/*
		if ( !Q_stricmp( token, "plate" ) ) {
			token = COM_Parse( &text_p );
			if ( !token ) {
				break;
			}

			Com_sprintf( texturename, sizeof( texturename ), "models/players/plates/player%d.tga", ci->clientNum );
			if ( !Q_stricmp( token, "usa" ) ){
				Q_strncpyz( ci->plateName, "plate_usa", sizeof( ci->plateName ) );
				CreateLicensePlateImage(va("models/players/plates/%s_usa.tga", ci->plateSkinName), texturename, ci->name, 10);
			}
			else{
				Q_strncpyz( ci->plateName, "plate_eu", sizeof( ci->plateName ) );
				CreateLicensePlateImage(va("models/players/plates/%s_eu.tga", ci->plateSkinName), texturename, ci->name, 20);
			}

			continue;
		}
		else
*/
		if ( !Q_stricmp( token, "oppositeRoll" ) ) {
			token = COM_Parse( &text_p );
			if ( !token ) {
				ci->oppositeRoll = qfalse;
				break;
			}
			ci->oppositeRoll = atoi( token );
		}
		else {
			break;
		}
	}

	return qtrue;
}
// END
#endif

// SKWID( removed function )
/*
static qboolean	CG_ParseAnimationFile( const char *filename, clientInfo_t *ci ) {
	char		*text_p, *prev;
	int			len;
	int			i;
	char		*token;
	float		fps;
	int			skip;
	char		text[20000];
	fileHandle_t	f;
	animation_t *animations;

	animations = ci->animations;

	// load the file
	len = trap_FS_FOpenFile( filename, &f, FS_READ );
	if ( len <= 0 ) {
		return qfalse;
	}
	if ( len >= sizeof( text ) - 1 ) {
		CG_Printf( "File %s too long\n", filename );
		trap_FS_FCloseFile( f );
		return qfalse;
	}
	trap_FS_Read( text, len, f );
	text[len] = 0;
	trap_FS_FCloseFile( f );

	// parse the text
	text_p = text;
	skip = 0;	// quite the compiler warning

	ci->footsteps = FOOTSTEP_NORMAL;
	VectorClear( ci->headOffset );
	ci->gender = GENDER_MALE;
	ci->fixedlegs = qfalse;
	ci->fixedtorso = qfalse;

	// read optional parameters
	while ( 1 ) {
		prev = text_p;	// so we can unget
		token = COM_Parse( &text_p );
		if ( !token[0] ) {
			break;
		}
		if ( !Q_stricmp( token, "footsteps" ) ) {
			token = COM_Parse( &text_p );
			if ( !token[0] ) {
				break;
			}
			if ( !Q_stricmp( token, "default" ) || !Q_stricmp( token, "normal" ) ) {
				ci->footsteps = FOOTSTEP_NORMAL;
			} else if ( !Q_stricmp( token, "boot" ) ) {
				ci->footsteps = FOOTSTEP_BOOT;
			} else if ( !Q_stricmp( token, "flesh" ) ) {
				ci->footsteps = FOOTSTEP_FLESH;
			} else if ( !Q_stricmp( token, "mech" ) ) {
				ci->footsteps = FOOTSTEP_MECH;
			} else if ( !Q_stricmp( token, "energy" ) ) {
				ci->footsteps = FOOTSTEP_ENERGY;
			} else {
				CG_Printf( "Bad footsteps parm in %s: %s\n", filename, token );
			}
			continue;
		} else if ( !Q_stricmp( token, "headoffset" ) ) {
			for ( i = 0 ; i < 3 ; i++ ) {
				token = COM_Parse( &text_p );
				if ( !token[0] ) {
					break;
				}
				ci->headOffset[i] = atof( token );
			}
			continue;
		} else if ( !Q_stricmp( token, "sex" ) ) {
			token = COM_Parse( &text_p );
			if ( !token[0] ) {
				break;
			}
			if ( token[0] == 'f' || token[0] == 'F' ) {
				ci->gender = GENDER_FEMALE;
			} else if ( token[0] == 'n' || token[0] == 'N' ) {
				ci->gender = GENDER_NEUTER;
			} else {
				ci->gender = GENDER_MALE;
			}
			continue;
		} else if ( !Q_stricmp( token, "fixedlegs" ) ) {
			ci->fixedlegs = qtrue;
			continue;
		} else if ( !Q_stricmp( token, "fixedtorso" ) ) {
			ci->fixedtorso = qtrue;
			continue;
		}

		// if it is a number, start parsing animations
		if ( token[0] >= '0' && token[0] <= '9' ) {
			text_p = prev;	// unget the token
			break;
		}
		Com_Printf( "unknown token '%s' in %s\n", token, filename );
	}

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
		CG_Printf( "Error parsing animation file: %s\n", filename );
		return qfalse;
	}

	// crouch backward animation
	memcpy(&animations[LEGS_BACKCR], &animations[LEGS_WALKCR], sizeof(animation_t));
	animations[LEGS_BACKCR].reversed = qtrue;
	// walk backward animation
	memcpy(&animations[LEGS_BACKWALK], &animations[LEGS_WALK], sizeof(animation_t));
	animations[LEGS_BACKWALK].reversed = qtrue;
	// flag moving fast
	animations[FLAG_RUN].firstFrame = 0;
	animations[FLAG_RUN].numFrames = 16;
	animations[FLAG_RUN].loopFrames = 16;
	animations[FLAG_RUN].frameLerp = 1000 / 15;
	animations[FLAG_RUN].initialLerp = 1000 / 15;
	animations[FLAG_RUN].reversed = qfalse;
	// flag not moving or moving slowly
	animations[FLAG_STAND].firstFrame = 16;
	animations[FLAG_STAND].numFrames = 5;
	animations[FLAG_STAND].loopFrames = 0;
	animations[FLAG_STAND].frameLerp = 1000 / 20;
	animations[FLAG_STAND].initialLerp = 1000 / 20;
	animations[FLAG_STAND].reversed = qfalse;
	// flag speeding up
	animations[FLAG_STAND2RUN].firstFrame = 16;
	animations[FLAG_STAND2RUN].numFrames = 5;
	animations[FLAG_STAND2RUN].loopFrames = 1;
	animations[FLAG_STAND2RUN].frameLerp = 1000 / 15;
	animations[FLAG_STAND2RUN].initialLerp = 1000 / 15;
	animations[FLAG_STAND2RUN].reversed = qtrue;
	//
	// new anims changes
	//
//	animations[TORSO_GETFLAG].flipflop = qtrue;
//	animations[TORSO_GUARDBASE].flipflop = qtrue;
//	animations[TORSO_PATROL].flipflop = qtrue;
//	animations[TORSO_AFFIRMATIVE].flipflop = qtrue;
//	animations[TORSO_NEGATIVE].flipflop = qtrue;
	//
	return qtrue;
}
*/
// END


/*
==========================
CG_FileExists
==========================
*/
// Q3Rally Code Start
/*
static qboolean	CG_FileExists(const char *filename) {
	int len;

	len = trap_FS_FOpenFile( filename, NULL, FS_READ );
	if (len>0) {
		return qtrue;
	}
	return qfalse;
}
*/
// END


/*
==========================
CG_FindClientModelFile
==========================
*/
// Q3Rally Code Start
/*
static qboolean	CG_FindClientModelFile( char *filename, int length, clientInfo_t *ci, const char *teamName, const char *modelName, const char *skinName, const char *base, const char *ext ) {
	char *team, *charactersFolder;
	int i;

	if ( cgs.gametype >= GT_TEAM ) {
		switch ( ci->team ) {
			case TEAM_BLUE: {
				team = "blue";
				break;
			}
			default: {
				team = "red";
				break;
			}
		}
	}
	else {
		team = "default";
	}
	charactersFolder = "";
	while(1) {
		for ( i = 0; i < 2; i++ ) {
			if ( i == 0 && teamName && *teamName ) {
				//								"models/players/characters/james/stroggs/lower_lily_red.skin"
				Com_sprintf( filename, length, "models/players/%s%s/%s%s_%s_%s.%s", charactersFolder, modelName, teamName, base, skinName, team, ext );
			}
			else {
				//								"models/players/characters/james/lower_lily_red.skin"
				Com_sprintf( filename, length, "models/players/%s%s/%s_%s_%s.%s", charactersFolder, modelName, base, skinName, team, ext );
			}
			if ( CG_FileExists( filename ) ) {
				return qtrue;
			}
			if ( cgs.gametype >= GT_TEAM ) {
				if ( i == 0 && teamName && *teamName ) {
					//								"models/players/characters/james/stroggs/lower_red.skin"
					Com_sprintf( filename, length, "models/players/%s%s/%s%s_%s.%s", charactersFolder, modelName, teamName, base, team, ext );
				}
				else {
					//								"models/players/characters/james/lower_red.skin"
					Com_sprintf( filename, length, "models/players/%s%s/%s_%s.%s", charactersFolder, modelName, base, team, ext );
				}
			}
			else {
				if ( i == 0 && teamName && *teamName ) {
					//								"models/players/characters/james/stroggs/lower_lily.skin"
					Com_sprintf( filename, length, "models/players/%s%s/%s%s_%s.%s", charactersFolder, modelName, teamName, base, skinName, ext );
				}
				else {
					//								"models/players/characters/james/lower_lily.skin"
					Com_sprintf( filename, length, "models/players/%s%s/%s_%s.%s", charactersFolder, modelName, base, skinName, ext );
				}
			}
			if ( CG_FileExists( filename ) ) {
				return qtrue;
			}
			if ( !teamName || !*teamName ) {
				break;
			}
		}
		// if tried the heads folder first
		if ( charactersFolder[0] ) {
			break;
		}
		charactersFolder = "characters/";
	}

	return qfalse;
}
*/
// END


/*
==========================
CG_FindClientHeadFile
==========================
*/
// Q3Rally Code Start
/*
static qboolean	CG_FindClientHeadFile( char *filename, int length, clientInfo_t *ci, const char *teamName, const char *headModelName, const char *headSkinName, const char *base, const char *ext ) {
	char *team, *headsFolder;
	int i;

	if ( cgs.gametype >= GT_TEAM ) {
		switch ( ci->team ) {
			case TEAM_BLUE: {
				team = "blue";
				break;
			}
			default: {
				team = "red";
				break;
			}
		}
	}
	else {
		team = "default";
	}

	if ( headModelName[0] == '*' ) {
		headsFolder = "heads/";
		headModelName++;
	}
	else {
		headsFolder = "";
	}
	while(1) {
		for ( i = 0; i < 2; i++ ) {
			if ( i == 0 && teamName && *teamName ) {
				Com_sprintf( filename, length, "models/players/%s%s/%s/%s%s_%s.%s", headsFolder, headModelName, headSkinName, teamName, base, team, ext );
			}
			else {
				Com_sprintf( filename, length, "models/players/%s%s/%s/%s_%s.%s", headsFolder, headModelName, headSkinName, base, team, ext );
			}
			if ( CG_FileExists( filename ) ) {
				return qtrue;
			}
			if ( cgs.gametype >= GT_TEAM ) {
				if ( i == 0 &&  teamName && *teamName ) {
					Com_sprintf( filename, length, "models/players/%s%s/%s%s_%s.%s", headsFolder, headModelName, teamName, base, team, ext );
				}
				else {
					Com_sprintf( filename, length, "models/players/%s%s/%s_%s.%s", headsFolder, headModelName, base, team, ext );
				}
			}
			else {
				if ( i == 0 && teamName && *teamName ) {
					Com_sprintf( filename, length, "models/players/%s%s/%s%s_%s.%s", headsFolder, headModelName, teamName, base, headSkinName, ext );
				}
				else {
					Com_sprintf( filename, length, "models/players/%s%s/%s_%s.%s", headsFolder, headModelName, base, headSkinName, ext );
				}
			}
			if ( CG_FileExists( filename ) ) {
				return qtrue;
			}
			if ( !teamName || !*teamName ) {
				break;
			}
		}
		// if tried the heads folder first
		if ( headsFolder[0] ) {
			break;
		}
		headsFolder = "heads/";
	}

	return qfalse;
}
*/
// END


static void CG_RegisterClientPlate( clientInfo_t *ci ) {
	char filename[MAX_QPATH];
	char source[MAX_QPATH];
	const char *skin = ci->plateSkinName;
	const unsigned char *text;
	unsigned int hash = 2166136261u;
	qboolean usa;

	if ( !skin[0] || !Q_stricmp( skin, "bot_plate" ) ) {
		skin = "usa_california";
	}
	usa = !Q_stricmpn( skin, "usa_", 4 );
	Q_strncpyz( ci->plateName, usa ? "plate_usa" : "plate_eu", sizeof( ci->plateName ) );
	/* The renderer caches images by name. Include both the name and skin so
	 * renames and reused client slots cannot retain another driver's plate. */
	for ( text = (const unsigned char *)ci->name; *text; text++ ) {
		hash = (hash ^ *text) * 16777619u;
	}
	hash = (hash ^ 0xffu) * 16777619u;
	for ( text = (const unsigned char *)skin; *text; text++ ) {
		hash = (hash ^ *text) * 16777619u;
	}
	Com_sprintf( filename, sizeof( filename ), "models/players/plates/player%d_%08x.tga", ci->clientNum, hash );
	Com_sprintf( source, sizeof( source ), "models/players/plates/%s.tga", skin );
	CreateLicensePlateImage( source, filename, ci->name, usa ? 10 : 20 );
	ci->plateShader = trap_R_RegisterShader( filename );
	if ( !ci->plateShader ) {
		ci->plateShader = trap_R_RegisterShader( "models/players/plates/default" );
	}
	Com_sprintf( filename, sizeof( filename ), "models/players/plates/%s.md3", ci->plateName );
	ci->plateModel = trap_R_RegisterModel( filename );
}

/*
==========================
CG_RegisterClientSkin
==========================
*/
// STONELANCE( q3 player replaced with car )
//static qboolean	CG_RegisterClientSkin( clientInfo_t *ci, const char *teamName, const char *modelName, const char *skinName, const char *headModelName, const char *headSkinName ) {
static qboolean	CG_RegisterClientSkin( clientInfo_t *ci, const char *modelName, const char *skinName, const char *rimName, const char *headName ) {
	char		filename[MAX_QPATH];

/*
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/%slower_%s.skin", modelName, teamName, skinName );
	ci->legsSkin = trap_R_RegisterSkin( filename );
	if (!ci->legsSkin) {
		Com_Printf( "Leg skin load failure: %s\n", filename );
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/%supper_%s.skin", modelName, teamName, skinName );
	ci->torsoSkin = trap_R_RegisterSkin( filename );
	if (!ci->torsoSkin) {
		Com_Printf( "Torso skin load failure: %s\n", filename );
	}

	if( headModelName[0] == '*' ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/heads/%s/head_%s.skin", &headModelName[1], headSkinName );
	} else {
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/%shead_%s.skin", headModelName, teamName, headSkinName );
	}
	ci->headSkin = trap_R_RegisterSkin( filename );
	// if the head skin could not be found and we didn't load from the heads folder try to load from there
	if ( !ci->headSkin && headModelName[0] != '*' ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/heads/%s/head_%s.skin", headModelName, headSkinName );
		ci->headSkin = trap_R_RegisterSkin( filename );
	}
	if (!ci->headSkin) {
		Com_Printf( "Head skin load failure: %s\n", filename );
	}
	if ( !ci->legsSkin || !ci->torsoSkin || !ci->headSkin ) {
		return qfalse;
	}
*/

	if( cgs.gametype >= GT_TEAM ){
		switch ( ci->team ) {
			case TEAM_BLUE:
				skinName = "blue";
				break;
			case TEAM_GREEN:
				skinName = "green";
				break;
			case TEAM_YELLOW:
				skinName = "yellow";
				break;
			default:
				skinName = "red";
				break;
		}
	}

	Com_sprintf( filename, sizeof(filename), "models/players/%s/%s.skin", modelName, skinName );
	ci->bodySkin = trap_R_RegisterSkin( filename );
	if( !ci->bodySkin ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load car skin: %s\n", filename );

		// try loading default skin
		Com_sprintf( filename, sizeof(filename), "models/players/%s/%s.skin", modelName, DEFAULT_SKIN );
		ci->bodySkin = trap_R_RegisterSkin( filename );
		if( !ci->bodySkin ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default car skin: %s\n", filename );
			return qfalse;
		}
	}

	// load players icon
	Com_sprintf( filename, sizeof(filename), "models/players/%s/icon_%s.tga", modelName, skinName );
	ci->modelIcon = trap_R_RegisterShader( filename );

	// 3D rim: the rim string (rally_wheels.h); old rim names map to a design
	if ( !Rally_RegisterWheel( rimName, modelName, &ci->wheel3d ) ) {
		memset( &ci->wheel3d, 0, sizeof( ci->wheel3d ) );
	}

	// the flat rim skins (models/players/wheels) are gone since the 3D rims;
	// without a rim model the car's wheel.md3 is drawn with its own textures
	ci->wheelSkin = 0;
	if ( !ci->wheel3d.base ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: no 3D rim for: %s\n", rimName );
	}

	Com_sprintf( filename, sizeof(filename), "models/players/heads/%s.skin", headName );
	ci->headSkin = trap_R_RegisterSkin( filename );
	if( !ci->headSkin ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load head skin: %s\n", filename );

		// try loading default skin
		Com_sprintf( filename, sizeof(filename), "models/players/heads/%s.skin", DEFAULT_HEAD );
		ci->headSkin = trap_R_RegisterSkin( filename );
		if( !ci->headSkin ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default head skin: %s\n", filename );
			return qfalse;
		}
	}

	CG_RegisterClientPlate( ci );
// END

	return qtrue;
}

/*
==========================
CG_RegisterClientModelname
==========================
*/
// STONELANCE( q3 player replaced with car )
// static qboolean CG_RegisterClientModelname( clientInfo_t *ci, const char *modelName, const char *skinName, const char *headModelName, const char *headSkinName, const char *teamName ) {
static qboolean CG_RegisterClientModelname( clientInfo_t *ci, const char *modelName, const char *skinName, const char *rimName, const char *headName, const char *teamName ) {
	char	filename[MAX_QPATH];
/*
	const char		*headName;

	char	newTeamName[MAX_QPATH];

	if ( headModelName[0] == '\0' ) {
		headName = modelName;
	}
	else {
		headName = headModelName;
	}
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/lower.md3", modelName );
	ci->legsModel = trap_R_RegisterModel( filename );
	if ( !ci->legsModel ) {
		Com_Printf( "Failed to load model file %s\n", filename );
		return qfalse;
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/upper.md3", modelName );
	ci->torsoModel = trap_R_RegisterModel( filename );
	if ( !ci->torsoModel ) {
		Com_Printf( "Failed to load model file %s\n", filename );
		return qfalse;
	}

	if( headName[0] == '*' ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/heads/%s/%s.md3", &headModelName[1], &headModelName[1] );
	}
	else {
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/head.md3", headName );
	}
	ci->headModel = trap_R_RegisterModel( filename );
	// if the head model could not be found and we didn't load from the heads folder try to load from there
	if ( !ci->headModel && headName[0] != '*' ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/heads/%s/%s.md3", headModelName, headModelName );
		ci->headModel = trap_R_RegisterModel( filename );
	}
	if ( !ci->headModel ) {
		Com_Printf( "Failed to load model file %s\n", filename );
		return qfalse;
	}

	// if any skins failed to load, return failure
	if ( !CG_RegisterClientSkin( ci, teamName, modelName, skinName, headName, headSkinName ) ) {
		if( teamName && *teamName) {
			Com_Printf( "Failed to load skin file: %s : %s : %s, %s : %s\n", teamName, modelName, skinName, headName, headSkinName );
			if( ci->team == TEAM_BLUE ) {
				Com_sprintf(newTeamName, sizeof(newTeamName), "%s/", DEFAULT_BLUETEAM_NAME);
			}
			else {
				Com_sprintf(newTeamName, sizeof(newTeamName), "%s/", DEFAULT_REDTEAM_NAME);
			}
			if ( !CG_RegisterClientSkin( ci, newTeamName, modelName, skinName, headName, headSkinName ) ) {
				Com_Printf( "Failed to load skin file: %s : %s : %s, %s : %s\n", newTeamName, modelName, skinName, headName, headSkinName );
				return qfalse;
			}
		} else {
			Com_Printf( "Failed to load skin file: %s : %s, %s : %s\n", modelName, skinName, headName, headSkinName );
			return qfalse;
		}
	}

*/

	// load the data from the animation config
/*
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/animation.cfg", modelName );
	if ( !CG_ParseAnimationFile( filename, ci ) ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load animation file %s\n", filename );
//		return qfalse;
	}
*/

/*
	if( headName[0] == '*' ) {
		Com_sprintf( filename, sizeof( filename ), "models/players/heads/%s/icon_%s.tga", &headName[1], headSkinName );
	} else {
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/icon_%s.tga", headName, headSkinName );
	}
	ci->modelIcon = trap_R_RegisterShaderNoMip( filename );
	// if the model icon could not be found and we didn't load from the heads folder try to load from there
	if ( !ci->modelIcon && headName[0] != '*') {
		Com_sprintf( filename, sizeof( filename ), "models/players/heads/%s/icon_%s.tga", headName, headSkinName );
		ci->modelIcon = trap_R_RegisterShaderNoMip( filename );
	}
	if ( !ci->modelIcon ) {
		Com_Printf( "Failed to load icon file: %s\n", filename );
		return qfalse;
	}
*/

	// load cmodels before models so filecache works
	Com_sprintf( filename, sizeof( filename ), "models/players/%s/body.md3", modelName );
	ci->bodyModel = trap_R_RegisterModel( filename );
	if ( !ci->bodyModel ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Could not load car body model: %s\n", filename);
		return qfalse;

#if 0 // ZTM: Not used by Q3Rally
		// use default body model
		Com_sprintf( filename, sizeof(filename), "models/players/%s/body.md3", DEFAULT_MODEL );
		ci->bodyModel = trap_R_RegisterModel( filename );
		if( !ci->bodyModel ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default car body model: %s\n", filename );
			return qfalse;
		}
		modelName = "sidepipe";

		// STONELANCE - UPDATE team name always valid?
//		skinName = teamName;
//		trap_SendClientCommand("model \"sidepipe/default\"\n");
#endif
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/%s/wheel.md3", modelName );
	ci->wheelModel = trap_R_RegisterModel( filename );
	if ( !ci->wheelModel ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Could not load wheel model: %s\n", filename);

		// use default wheel model
		Com_sprintf( filename, sizeof(filename), "models/players/%s/wheel.md3", DEFAULT_MODEL );
		ci->wheelModel = trap_R_RegisterModel( filename );
		if( !ci->wheelModel ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default wheel model: %s\n", filename );
			return qfalse;
		}
	}
	if ( ci->wheelModel ) {
		trap_R_ModelBounds( ci->wheelModel, ci->wheelMins, ci->wheelMaxs );
	}

	Com_sprintf( filename, sizeof( filename ), "models/players/heads/%s.md3", headName );
	ci->headModel = trap_R_RegisterModel( filename );
	if ( !ci->headModel ) {
		Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load head model: %s\n", filename );

		// use default head model
		Com_sprintf( filename, sizeof(filename), "models/players/heads/%s.md3", DEFAULT_HEAD );
		ci->headModel = trap_R_RegisterModel( filename );
		if( !ci->headModel ) {
			Com_Printf( S_COLOR_RED "Q3R Error: Failed to load default head model: %s\n", filename );
			return qfalse;
		}
	}

	// load center suspension
	if (ci->bodyModel && (CG_TagExists(ci->bodyModel, "tag_suspcl") || CG_TagExists(ci->bodyModel, "tag_suspcr"))){
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/suspc.md3", modelName );
		ci->suspCModel = trap_R_RegisterModel( filename );
		if ( !ci->suspCModel ) {
			Com_Printf( S_COLOR_YELLOW "Q3R Warning: Failed to load center suspension model: %s\n", filename );
//			return qfalse;
		}
	}

	// Q3Rally: the panels that fly off when the car explodes and the wreck
	{
		static const char *const panels[6] = { "hood", "boot", "bumper_f", "bumper_r", "door_l", "door_r" };
		int i;

		Com_sprintf( filename, sizeof( filename ), "models/players/%s/wreck/wreck.md3", modelName );
		ci->wreckModel = trap_FS_FOpenFile( filename, NULL, FS_READ ) > 0 ? trap_R_RegisterModel( filename ) : 0;
		Com_sprintf( filename, sizeof( filename ), "models/players/%s/wreck/wreck_inner.md3", modelName );
		ci->wreckInnerModel = trap_FS_FOpenFile( filename, NULL, FS_READ ) > 0 ? trap_R_RegisterModel( filename ) : 0;
		for ( i = 0; i < 6; i++ ) {
			Com_sprintf( filename, sizeof( filename ), "models/players/%s/wreck/%s.md3", modelName, panels[i] );
			ci->panelModels[i] = trap_FS_FOpenFile( filename, NULL, FS_READ ) > 0 ? trap_R_RegisterModel( filename ) : 0;
		}
	}

	// if any skins failed to load, return failure
	if ( !CG_RegisterClientSkin( ci, modelName, skinName, rimName, headName ) ) {
		Com_Printf( S_COLOR_RED "Q3R Error: Failed to load skin files: %s : %s : %s : %s\n", modelName, skinName, rimName, headName );
		return qfalse;
	}
// END

	return qtrue;
}


/*
====================
CG_ColorFromString
====================
*/
static void CG_ColorFromString( const char *v, vec3_t color ) {
	int val;

	VectorClear( color );

	val = atoi( v );

	if ( val < 1 || val > 7 ) {
		VectorSet( color, 1, 1, 1 );
		return;
	}

	if ( val & 1 ) {
		color[2] = 1.0f;
	}
	if ( val & 2 ) {
		color[1] = 1.0f;
	}
	if ( val & 4 ) {
		color[0] = 1.0f;
	}
}

/*
===================
CG_RegisterEngineEventSounds

Registers <dir>/<base>1.wav .. <base><max>.wav (or .ogg) that exist.
===================
*/
static int CG_RegisterEngineEventSounds( const char *dir, const char *base, sfxHandle_t *out, int max ) {
	char path[MAX_QPATH];
	fileHandle_t f;
	int i, n, len;

	n = 0;
	for ( i = 1; i <= max; i++ ) {
		Com_sprintf( path, sizeof( path ), "%s/%s%i.wav", dir, base, i );
		len = trap_FS_FOpenFile( path, &f, FS_READ );
		if ( f ) {
			trap_FS_FCloseFile( f );
		}
		if ( len <= 0 ) {
			Com_sprintf( path, sizeof( path ), "%s/%s%i.ogg", dir, base, i );
			len = trap_FS_FOpenFile( path, &f, FS_READ );
			if ( f ) {
				trap_FS_FCloseFile( f );
			}
		}
		if ( len > 0 ) {
			out[n++] = trap_S_RegisterSound( path, qfalse );
		}
	}
	return n;
}

/*
===================
CG_LoadClientInfo

Load it now, taking the disk hits.
This will usually be deferred to a safe time
===================
*/
static sfxHandle_t CG_RegisterOptionalPlayerSound( const char *dir, const char *sound ) {
	/* Match the engine's fallback codec order. Missing legacy voice sounds
	   are optional for vehicles; do not register them as missing effects. */
	const char *extensions[] = { "wav", "mp3", "ogg", "opus" };
	char stem[MAX_QPATH], path[MAX_QPATH];
	int i;
	sfxHandle_t handle;
	COM_StripExtension( sound, stem, sizeof( stem ) );
	for ( i = 0; i < ARRAY_LEN( extensions ); i++ ) {
		Com_sprintf( path, sizeof( path ), "sound/player/%s/%s.%s", dir, stem, extensions[i] );
		if ( trap_FS_FOpenFile( path, NULL, FS_READ ) <= 0 ) continue;
		handle = trap_S_RegisterSound( path, qfalse );
		if ( handle ) return handle;
	}
	return 0;
}

static void CG_LoadClientInfo( int clientNum, clientInfo_t *ci ) {
	const char	*dir;
	int			i, modelloaded;
	const char	*s;
	char		teamname[MAX_QPATH];

	teamname[0] = 0;
#ifdef MISSIONPACK
	if( cgs.gametype >= GT_TEAM) {
		if( ci->team == TEAM_BLUE ) {
			Q_strncpyz(teamname, cg_blueTeamName.string, sizeof(teamname) );
		}
// Q3Rally Code Start

		else if( ci->team == TEAM_GREEN ) {
			Q_strncpyz(teamname, cg_greenTeamName.string, sizeof(teamname) );
		}
		else if( ci->team == TEAM_YELLOW ) {
			Q_strncpyz(teamname, cg_yellowTeamName.string, sizeof(teamname) );
		}

// END
		else {
			Q_strncpyz(teamname, cg_redTeamName.string, sizeof(teamname) );
		}
	}
	if( teamname[0] ) {
		strcat( teamname, "/" );
	}
#endif
	modelloaded = qtrue;

// Q3Rally Code Start
//	if ( !CG_RegisterClientModelname( ci, ci->modelName, ci->skinName, ci->headModelName, ci->headSkinName, teamname ) ) {
	if ( !CG_RegisterClientModelname( ci, ci->modelName, ci->skinName, ci->rimName, ci->headModelName, teamname ) ) {
// END
		if ( cg_buildScript.integer ) {
// Q3Rally Code Start
//			CG_Error( "CG_RegisterClientModelname( %s, %s, %s, %s %s ) failed", ci->modelName, ci->skinName, ci->headModelName, ci->headSkinName, teamname );
			CG_Error( "CG_RegisterClientModelname( %s, %s, %s, %s %s ) failed", ci->modelName, ci->skinName, ci->headModelName, ci->rimName, teamname );
// END
		}

		// fall back
		if( cgs.gametype >= GT_TEAM) {
			// keep skin name
			if( ci->team == TEAM_BLUE ) {
				Q_strncpyz(teamname, DEFAULT_BLUETEAM_NAME, sizeof(teamname) );
			}
            else if( ci->team == TEAM_GREEN ) {
                Q_strncpyz(teamname, DEFAULT_GREENTEAM_NAME, sizeof(teamname) );
            }
            else if( ci->team == TEAM_YELLOW ) {
                Q_strncpyz(teamname, DEFAULT_YELLOWTEAM_NAME, sizeof(teamname) );
            }
            else {
				Q_strncpyz(teamname, DEFAULT_REDTEAM_NAME, sizeof(teamname) );
			}
// Q3Rally Code Start
//			if ( !CG_RegisterClientModelname( ci, DEFAULT_TEAM_MODEL, ci->skinName, DEFAULT_TEAM_HEAD, ci->skinName, teamname ) ) {
			if ( !CG_RegisterClientModelname( ci, DEFAULT_TEAM_MODEL, ci->skinName, ci->rimName, DEFAULT_HEAD, teamname ) ) {
				CG_Error( "DEFAULT_TEAM_MODEL / skin (%s/%s) failed to register", DEFAULT_TEAM_MODEL, ci->skinName );
// END
			}
		} else {
// Q3Rally Code Start
//			if ( !CG_RegisterClientModelname( ci, DEFAULT_MODEL, "default", DEFAULT_MODEL, "default", teamname ) ) {
			if ( !CG_RegisterClientModelname( ci, DEFAULT_MODEL, DEFAULT_SKIN, DEFAULT_RIM, DEFAULT_HEAD, teamname ) ) {
				CG_Error( "DEFAULT_MODEL (%s) failed to register", DEFAULT_MODEL );
// END
			}
		}
		modelloaded = qfalse;
	}

	ci->newAnims = qfalse;
// STONELANCE UPDATE: change this to body maybe?
/*
	if ( ci->torsoModel ) {
		orientation_t tag;
		// if the torso model has the "tag_flag"
		if ( trap_R_LerpTag( &tag, ci->torsoModel, 0, 0, 1, "tag_flag" ) ) {
			ci->newAnims = qtrue;
		}
	}
*/
// END

	// Optional vehicle sounds, with the standalone default car as fallback.
	dir = ci->modelName;

	for ( i = 0 ; i < MAX_CUSTOM_SOUNDS ; i++ ) {
		s = cg_customSoundNames[i];
		if ( !s ) {
			break;
		}
		ci->sounds[i] = 0;
		// if the model didn't load use the sounds of the default model
		if (modelloaded) {
			ci->sounds[i] = CG_RegisterOptionalPlayerSound( dir, s + 1 );
		}
		if ( !ci->sounds[i] && ( !modelloaded || Q_stricmp( dir, DEFAULT_MODEL ) ) ) {
			ci->sounds[i] = CG_RegisterOptionalPlayerSound( DEFAULT_MODEL, s + 1 );
		}
	}

// Q3Rally Code Start
	// engine sound: the car's own engine.cfg (or legacy engine0..engine10),
	// else the shared default engine
	ci->engineSound = 0;
	if ( modelloaded ) {
		ci->engineSound = trap_S_RegisterEngine( va( "sound/player/%s", dir ) );
	}
	if ( !ci->engineSound ) {
		ci->engineSound = trap_S_RegisterEngine( CG_DEFAULT_ENGINE_SOUND );
	}
	{
		char carDir[MAX_QPATH];

		Com_sprintf( carDir, sizeof( carDir ), "sound/player/%s", dir );
		ci->engineNumPops = modelloaded ? CG_RegisterEngineEventSounds( carDir, "pop", ci->enginePops, 4 ) : 0;
		if ( !ci->engineNumPops ) {
			ci->engineNumPops = CG_RegisterEngineEventSounds( CG_DEFAULT_ENGINE_SOUND, "pop", ci->enginePops, 4 );
		}
		ci->engineNumShift = modelloaded ? CG_RegisterEngineEventSounds( carDir, "shift", ci->engineShift, 2 ) : 0;
		if ( !ci->engineNumShift ) {
			ci->engineNumShift = CG_RegisterEngineEventSounds( CG_DEFAULT_ENGINE_SOUND, "shift", ci->engineShift, 2 );
		}
	}
// END

	ci->deferred = qfalse;

	// reset any existing players and bodies, because they might be in bad
	// frames for this new model
	for ( i = 0 ; i < MAX_GENTITIES ; i++ ) {
		if ( cg_entities[i].currentState.clientNum == clientNum
			&& cg_entities[i].currentState.eType == ET_PLAYER ) {
			CG_ResetPlayerEntity( &cg_entities[i] );
		}
	}
}

/*
======================
CG_CopyClientInfoModel
======================
*/
static void CG_CopyClientInfoModel( clientInfo_t *from, clientInfo_t *to ) {
	VectorCopy( from->headOffset, to->headOffset );
	to->footsteps = from->footsteps;
	to->gender = from->gender;

// SKWID( replaced player with car )
	to->bodyModel = from->bodyModel;
	to->bodySkin = from->bodySkin;
	to->wheelModel = from->wheelModel;
	to->wheelSkin = from->wheelSkin;
	to->wheel3d = from->wheel3d;
	to->wreckModel = from->wreckModel;
	to->wreckInnerModel = from->wreckInnerModel;
	memcpy( to->panelModels, from->panelModels, sizeof( to->panelModels ) );
	VectorCopy( from->wheelMins, to->wheelMins );
	VectorCopy( from->wheelMaxs, to->wheelMaxs );
/*
	to->legsModel = from->legsModel;
	to->legsSkin = from->legsSkin;
	to->torsoModel = from->torsoModel;
	to->torsoSkin = from->torsoSkin;
*/
// END
	to->headModel = from->headModel;
// Q3Rally Code Start
//	to->headSkin = from->headSkin;

	/* Models can be shared; driver names and plate images cannot. */
	CG_RegisterClientPlate( to );
// END
	to->modelIcon = from->modelIcon;

	to->newAnims = from->newAnims;

// SKWID( no more need for animations )
//	memcpy( to->animations, from->animations, sizeof( to->animations ) );
// END
	memcpy( to->sounds, from->sounds, sizeof( to->sounds ) );
	to->engineSound = from->engineSound;
	memcpy( to->enginePops, from->enginePops, sizeof( to->enginePops ) );
	to->engineNumPops = from->engineNumPops;
	memcpy( to->engineShift, from->engineShift, sizeof( to->engineShift ) );
	to->engineNumShift = from->engineNumShift;
}

/*
======================
CG_ScanForExistingClientInfo
======================
*/
static qboolean CG_ScanForExistingClientInfo( clientInfo_t *ci ) {
	int		i;
	clientInfo_t	*match;

	for ( i = 0 ; i < cgs.maxclients ; i++ ) {
		match = &cgs.clientinfo[ i ];
		if ( !match->infoValid ) {
			continue;
		}
		if ( match->deferred ) {
			continue;
		}
		if ( !Q_stricmp( ci->modelName, match->modelName )
			&& !Q_stricmp( ci->skinName, match->skinName )
			&& !Q_stricmp( ci->headModelName, match->headModelName )
// Q3Rally Code Start
			&& !Q_stricmp( ci->rimName, match->rimName )
			&& !Q_stricmp( ci->plateName, match->plateName )
			&& !Q_stricmp( ci->plateSkinName, match->plateSkinName )
//			&& !Q_stricmp( ci->headSkinName, match->headSkinName ) 
// END
			&& !Q_stricmp( ci->blueTeam, match->blueTeam ) 
			&& !Q_stricmp( ci->redTeam, match->redTeam )
			&& (cgs.gametype < GT_TEAM || ci->team == match->team) ) {
			// this clientinfo is identical, so use its handles

			ci->deferred = qfalse;

			CG_CopyClientInfoModel( match, ci );

			return qtrue;
		}
	}

	// nothing matches, so defer the load
	return qfalse;
}

/*
======================
CG_SetDeferredClientInfo

We aren't going to load it now, so grab some other
client's info to use until we have some spare time.
======================
*/
static void CG_SetDeferredClientInfo( int clientNum, clientInfo_t *ci ) {
	int		i;
	clientInfo_t	*match;

	// if someone else is already the same models and skins we
	// can just load the client info
	for ( i = 0 ; i < cgs.maxclients ; i++ ) {
		match = &cgs.clientinfo[ i ];
		if ( !match->infoValid || match->deferred ) {
			continue;
		}
		if ( Q_stricmp( ci->skinName, match->skinName ) ||
			 Q_stricmp( ci->modelName, match->modelName ) ||
//			 Q_stricmp( ci->headModelName, match->headModelName ) ||
//			 Q_stricmp( ci->headSkinName, match->headSkinName ) ||
// Q3Rally Code Start
			 Q_stricmp( ci->rimName, match->rimName ) ||
			 Q_stricmp( ci->plateSkinName, match->plateSkinName ) ||
// END
			 (cgs.gametype >= GT_TEAM && ci->team != match->team) ) {
			continue;
		}

		// just load the real info cause it uses the same models and skins
		CG_LoadClientInfo( clientNum, ci );
		return;
	}

	// if we are in teamplay, only grab a model if the skin is correct
	if ( cgs.gametype >= GT_TEAM ) {
		for ( i = 0 ; i < cgs.maxclients ; i++ ) {
			match = &cgs.clientinfo[ i ];
			if ( !match->infoValid || match->deferred ) {
				continue;
			}
			if ( Q_stricmp( ci->skinName, match->skinName ) ||
				(cgs.gametype >= GT_TEAM && ci->team != match->team) ) {
				continue;
			}
			ci->deferred = qtrue;
			CG_CopyClientInfoModel( match, ci );
			return;
		}
		// load the full model, because we don't ever want to show
		// an improper team skin.  This will cause a hitch for the first
		// player, when the second enters.  Combat shouldn't be going on
		// yet, so it shouldn't matter
		CG_LoadClientInfo( clientNum, ci );
		return;
	}

	// find the first valid clientinfo and grab its stuff
	for ( i = 0 ; i < cgs.maxclients ; i++ ) {
		match = &cgs.clientinfo[ i ];
		if ( !match->infoValid ) {
			continue;
		}

		ci->deferred = qtrue;
		CG_CopyClientInfoModel( match, ci );
		return;
	}

	// we should never get here...
	CG_Printf( "CG_SetDeferredClientInfo: no valid clients!\n" );

	CG_LoadClientInfo( clientNum, ci );
}


/*
======================
CG_NewClientInfo
======================
*/
void CG_NewClientInfo( int clientNum ) {
	clientInfo_t *ci;
	clientInfo_t newInfo;
	const char	*configstring;
	const char	*v;
	char		*slash;

	ci = &cgs.clientinfo[clientNum];

	configstring = CG_ConfigString( clientNum + CS_PLAYERS );
	if ( !configstring[0] ) {
		memset( ci, 0, sizeof( *ci ) );
		return;		// player just left
	}

	// build into a temp buffer so the defer checks can use
	// the old value
	memset( &newInfo, 0, sizeof( newInfo ) );
// Q3Rally Code Start
	newInfo.clientNum = clientNum;
// END

	// isolate the player's name
	v = Info_ValueForKey(configstring, "n");
	Q_strncpyz( newInfo.name, v, sizeof( newInfo.name ) );

	// colors
	v = Info_ValueForKey( configstring, "c1" );
	CG_ColorFromString( v, newInfo.color1 );

	newInfo.c1RGBA[0] = 255 * newInfo.color1[0];
	newInfo.c1RGBA[1] = 255 * newInfo.color1[1];
	newInfo.c1RGBA[2] = 255 * newInfo.color1[2];
	newInfo.c1RGBA[3] = 255;

	v = Info_ValueForKey( configstring, "c2" );
	CG_ColorFromString( v, newInfo.color2 );

	newInfo.c2RGBA[0] = 255 * newInfo.color2[0];
	newInfo.c2RGBA[1] = 255 * newInfo.color2[1];
	newInfo.c2RGBA[2] = 255 * newInfo.color2[2];
	newInfo.c2RGBA[3] = 255;

	// bot skill
	v = Info_ValueForKey( configstring, "skill" );
	newInfo.botSkill = atoi( v );

	// handicap
	v = Info_ValueForKey( configstring, "hc" );
	newInfo.handicap = atoi( v );

	// wins
	v = Info_ValueForKey( configstring, "w" );
	newInfo.wins = atoi( v );

	// losses
	v = Info_ValueForKey( configstring, "l" );
	newInfo.losses = atoi( v );

	// team
	v = Info_ValueForKey( configstring, "t" );
	newInfo.team = atoi( v );

	// team task
	v = Info_ValueForKey( configstring, "tt" );
	newInfo.teamTask = atoi(v);

	// team leader
	v = Info_ValueForKey( configstring, "tl" );
	newInfo.teamLeader = atoi(v);

	v = Info_ValueForKey( configstring, "g_redteam" );
	Q_strncpyz(newInfo.redTeam, v, MAX_TEAMNAME);

	v = Info_ValueForKey( configstring, "g_blueteam" );
	Q_strncpyz(newInfo.blueTeam, v, MAX_TEAMNAME);

	// model
	v = Info_ValueForKey( configstring, "model" );
	if ( cg_forceModel.integer ) {
		// forcemodel makes everyone use a single model
		// to prevent load hitches
		char modelStr[MAX_QPATH];
		char *skin;

		if( cgs.gametype >= GT_TEAM ) {
			Q_strncpyz( newInfo.modelName, DEFAULT_TEAM_MODEL, sizeof( newInfo.modelName ) );
// Q3Rally Code Start
//			Q_strncpyz( newInfo.skinName, "default", sizeof( newInfo.skinName ) );
			Q_strncpyz( newInfo.skinName, DEFAULT_SKIN, sizeof( newInfo.skinName ) );
// END
		} else {
			trap_Cvar_VariableStringBuffer( "model", modelStr, sizeof( modelStr ) );
			if ( ( skin = strchr( modelStr, '/' ) ) == NULL) {
// Q3Rally Code Start
//				skin = "default";
				skin = DEFAULT_SKIN;
// END
			} else {
				*skin++ = 0;
			}

			Q_strncpyz( newInfo.skinName, skin, sizeof( newInfo.skinName ) );
			Q_strncpyz( newInfo.modelName, modelStr, sizeof( newInfo.modelName ) );
		}

		if ( cgs.gametype >= GT_TEAM ) {
			// keep skin name
			slash = strchr( v, '/' );
			if ( slash ) {
				Q_strncpyz( newInfo.skinName, slash + 1, sizeof( newInfo.skinName ) );
			}
		}

// Q3Rally Code Start
		trap_Cvar_VariableStringBuffer( "rim", ci->rimName, sizeof(ci->rimName));
		trap_Cvar_VariableStringBuffer( "plate", ci->plateSkinName, sizeof(ci->plateSkinName));
// END
	} else {
		Q_strncpyz( newInfo.modelName, v, sizeof( newInfo.modelName ) );

		slash = strchr( newInfo.modelName, '/' );
		if ( !slash ) {
			// modelName didn not include a skin name
// Q3Rally Code Start
//			Q_strncpyz( newInfo.skinName, "default", sizeof( newInfo.skinName ) );
			Q_strncpyz( newInfo.skinName, DEFAULT_SKIN, sizeof( newInfo.skinName ) );
// END
		} else {
			Q_strncpyz( newInfo.skinName, slash + 1, sizeof( newInfo.skinName ) );
			// truncate modelName
			*slash = 0;
		}

// Q3Rally Code Start
		v = Info_ValueForKey( configstring, "rim" );
		Q_strncpyz( newInfo.rimName, v, sizeof( newInfo.rimName ) );

		v = Info_ValueForKey( configstring, "plate" );
		Q_strncpyz( newInfo.plateSkinName, v, sizeof( newInfo.plateSkinName ) );
// END
	}

// Q3Rally Code Start
	v = Info_ValueForKey( configstring, "cm" );
	newInfo.controlMode = atoi(v);

	v = Info_ValueForKey( configstring, "ms" );
	newInfo.manualShift = atoi(v);

	v = Info_ValueForKey( configstring, "tm" );
	newInfo.transmissionMode = atoi(v);
// END

	// head model
	v = Info_ValueForKey( configstring, "hmodel" );
	if ( cg_forceModel.integer ) {
		// forcemodel makes everyone use a single model
		// to prevent load hitches
		char modelStr[MAX_QPATH];

// Q3Rally Code Start (removed)
/*
		char *skin;

		if( cgs.gametype >= GT_TEAM ) {
			Q_strncpyz( newInfo.headModelName, DEFAULT_TEAM_HEAD, sizeof( newInfo.headModelName ) );
			Q_strncpyz( newInfo.headSkinName, "default", sizeof( newInfo.headSkinName ) );
		} else {
			trap_Cvar_VariableStringBuffer( "headmodel", modelStr, sizeof( modelStr ) );
*/
			trap_Cvar_VariableStringBuffer( "head", modelStr, sizeof( modelStr ) );
/*
			if ( ( skin = strchr( modelStr, '/' ) ) == NULL) {
				skin = "default";
			} else {
				*skin++ = 0;
			}
			Q_strncpyz( newInfo.headSkinName, skin, sizeof( newInfo.headSkinName ) );
*/
			Q_strncpyz( newInfo.headModelName, modelStr, sizeof( newInfo.headModelName ) );
//		}
// END

// STONELANCE (removed)
/*
		if ( cgs.gametype >= GT_TEAM ) {
			// keep skin name
			slash = strchr( v, '/' );
			if ( slash ) {
				Q_strncpyz( newInfo.headSkinName, slash + 1, sizeof( newInfo.headSkinName ) );
			}
		}
*/
// END
	} else {
		Q_strncpyz( newInfo.headModelName, v, sizeof( newInfo.headModelName ) );

		slash = strchr( newInfo.headModelName, '/' );
// STONELANCE (removed)
/*
		if ( !slash ) {
			// modelName didn not include a skin name
			Q_strncpyz( newInfo.headSkinName, "default", sizeof( newInfo.headSkinName ) );
		} else {
			Q_strncpyz( newInfo.headSkinName, slash + 1, sizeof( newInfo.headSkinName ) );
			// truncate modelName
			*slash = 0;
		}
*/
		// hack off any extra crap if there is a /
		if ( slash ) {
			// truncate modelName
			*slash = 0;
		}
// END
	}

	// scan for an existing clientinfo that matches this modelname
	// so we can avoid loading checks if possible
	if ( !CG_ScanForExistingClientInfo( &newInfo ) ) {
		qboolean	forceDefer;

		forceDefer = trap_MemoryRemaining() < 4000000;

		// if we are defering loads, just have it pick the first valid
		if ( forceDefer || (cg_deferPlayers.integer && !cg_buildScript.integer && !cg.loading ) ) {
			// keep whatever they had if it won't violate team skins
			CG_SetDeferredClientInfo( clientNum, &newInfo );
			// if we are low on memory, leave them with this model
			if ( forceDefer ) {
				CG_Printf( "Memory is low. Using deferred model.\n" );
				newInfo.deferred = qfalse;
			}
		} else {
			CG_LoadClientInfo( clientNum, &newInfo );
		}
	}

	// replace whatever was there with the new one
	newInfo.infoValid = qtrue;
	*ci = newInfo;
}



/*
======================
CG_LoadDeferredPlayers

Called each frame when a player is dead
and the scoreboard is up
so deferred players can be loaded
======================
*/
void CG_LoadDeferredPlayers( void ) {
	int		i;
	clientInfo_t	*ci;

	// scan for a deferred player to load
	for ( i = 0, ci = cgs.clientinfo ; i < cgs.maxclients ; i++, ci++ ) {
		if ( ci->infoValid && ci->deferred ) {
			// if we are low on memory, leave it deferred
			if ( trap_MemoryRemaining() < 4000000 ) {
				CG_Printf( "Memory is low. Using deferred model.\n" );
				ci->deferred = qfalse;
				continue;
			}
			CG_LoadClientInfo( i, ci );
//			break;
		}
	}
}

/*
=============================================================================

PLAYER ANIMATION

=============================================================================
*/


/*
===============
CG_SetLerpFrameAnimation

may include ANIM_TOGGLEBIT
===============
*/
// SKWID( removed function )
/*
static void CG_SetLerpFrameAnimation( clientInfo_t *ci, lerpFrame_t *lf, int newAnimation ) {
	animation_t	*anim;

	lf->animationNumber = newAnimation;
	newAnimation &= ~ANIM_TOGGLEBIT;

	if ( newAnimation < 0 || newAnimation >= MAX_TOTALANIMATIONS ) {
		CG_Error( "Bad animation number: %i", newAnimation );
	}

	anim = &ci->animations[ newAnimation ];

	lf->animation = anim;
	lf->animationTime = lf->frameTime + anim->initialLerp;

	if ( cg_debugAnim.integer ) {
		CG_Printf( "Anim: %i\n", newAnimation );
	}
}
*/
// END

/*
===============
CG_RunLerpFrame

Sets cg.snap, cg.oldFrame, and cg.backlerp
cg.time should be between oldFrameTime and frameTime after exit
===============
*/
// SKWID( removed this function )
/*
static void CG_RunLerpFrame( clientInfo_t *ci, lerpFrame_t *lf, int newAnimation, float speedScale ) {
	int			f, numFrames;
	animation_t	*anim;

	// debugging tool to get no animations
	if ( cg_animSpeed.integer == 0 ) {
		lf->oldFrame = lf->frame = lf->backlerp = 0;
		return;
	}

	// see if the animation sequence is switching
	if ( newAnimation != lf->animationNumber || !lf->animation ) {
		CG_SetLerpFrameAnimation( ci, lf, newAnimation );
	}

	// if we have passed the current frame, move it to
	// oldFrame and calculate a new frame
	if ( cg.time >= lf->frameTime ) {
		lf->oldFrame = lf->frame;
		lf->oldFrameTime = lf->frameTime;

		// get the next frame based on the animation
		anim = lf->animation;
		if ( !anim->frameLerp ) {
			return;		// shouldn't happen
		}
		if ( cg.time < lf->animationTime ) {
			lf->frameTime = lf->animationTime;		// initial lerp
		} else {
			lf->frameTime = lf->oldFrameTime + anim->frameLerp;
		}
		f = ( lf->frameTime - lf->animationTime ) / anim->frameLerp;
		f *= speedScale;		// adjust for haste, etc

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
				lf->frameTime = cg.time;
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
		if ( cg.time > lf->frameTime ) {
			lf->frameTime = cg.time;
			if ( cg_debugAnim.integer ) {
				CG_Printf( "Clamp lf->frameTime\n");
			}
		}
	}

	if ( lf->frameTime > cg.time + 200 ) {
		lf->frameTime = cg.time;
	}

	if ( lf->oldFrameTime > cg.time ) {
		lf->oldFrameTime = cg.time;
	}
	// calculate current lerp value
	if ( lf->frameTime == lf->oldFrameTime ) {
		lf->backlerp = 0;
	} else {
		lf->backlerp = 1.0 - (float)( cg.time - lf->oldFrameTime ) / ( lf->frameTime - lf->oldFrameTime );
	}
}
*/
// END

/*
===============
CG_ClearLerpFrame
===============
*/
// SKWID( removed function )
/*
static void CG_ClearLerpFrame( clientInfo_t *ci, lerpFrame_t *lf, int animationNumber ) {
	lf->frameTime = lf->oldFrameTime = cg.time;
	CG_SetLerpFrameAnimation( ci, lf, animationNumber );
	lf->oldFrame = lf->frame = lf->animation->firstFrame;
}
*/
// END


/*
===============
CG_PlayerAnimation
===============
*/
// SKWID( removed function )
/*
static void CG_PlayerAnimation( centity_t *cent, int *legsOld, int *legs, float *legsBackLerp,
						int *torsoOld, int *torso, float *torsoBackLerp ) {
	clientInfo_t	*ci;
	int				clientNum;
	float			speedScale;

	clientNum = cent->currentState.clientNum;

	if ( cg_noPlayerAnims.integer ) {
		*legsOld = *legs = *torsoOld = *torso = 0;
		return;
	}

	if ( cent->currentState.powerups & ( 1 << PW_HASTE ) ) {
		speedScale = 1.5;
	} else {
		speedScale = 1;
	}

	ci = &cgs.clientinfo[ clientNum ];

	// do the shuffle turn frames locally
	if ( cent->pe.legs.yawing && ( cent->currentState.legsAnim & ~ANIM_TOGGLEBIT ) == LEGS_IDLE ) {
		CG_RunLerpFrame( ci, &cent->pe.legs, LEGS_TURN, speedScale );
	} else {
		CG_RunLerpFrame( ci, &cent->pe.legs, cent->currentState.legsAnim, speedScale );
	}

	*legsOld = cent->pe.legs.oldFrame;
	*legs = cent->pe.legs.frame;
	*legsBackLerp = cent->pe.legs.backlerp;

	CG_RunLerpFrame( ci, &cent->pe.torso, cent->currentState.torsoAnim, speedScale );

	*torsoOld = cent->pe.torso.oldFrame;
	*torso = cent->pe.torso.frame;
	*torsoBackLerp = cent->pe.torso.backlerp;
}
*/
// END

/*
=============================================================================

PLAYER ANGLES

=============================================================================
*/

#if 0 // ZTM: Not used by Q3Rally
/*
==================
CG_SwingAngles
==================
*/
static void CG_SwingAngles( float destination, float swingTolerance, float clampTolerance,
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
		move = cg.frametime * scale * speed;
		if ( move >= swing ) {
			move = swing;
			*swinging = qfalse;
		}
		*angle = AngleMod( *angle + move );
	} else if ( swing < 0 ) {
		move = cg.frametime * scale * -speed;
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

/*
=================
CG_AddPainTwitch
=================
*/
static void CG_AddPainTwitch( centity_t *cent, vec3_t torsoAngles ) {
	int		t;
	float	f;

	t = cg.time - cent->pe.painTime;
	if ( t >= PAIN_TWITCH_TIME ) {
		return;
	}

	f = 1.0 - (float)t / PAIN_TWITCH_TIME;

	if ( cent->pe.painDirection ) {
		torsoAngles[ROLL] += 20 * f;
	} else {
		torsoAngles[ROLL] -= 20 * f;
	}
}
#endif


/*
===============
CG_PlayerAngles

Handles separate torso motion

  legs pivot based on direction of movement

  head always looks exactly at cent->lerpAngles

  if motion < 20 degrees, show in head only
  if < 45 degrees, also show in torso
===============
*/
// SKWID( removed function )
/*
static void CG_PlayerAngles( centity_t *cent, vec3_t legs[3], vec3_t torso[3], vec3_t head[3] ) {
	vec3_t		legsAngles, torsoAngles, headAngles;
	float		dest;
	static	int	movementOffsets[8] = { 0, 22, 45, -22, 0, 22, -45, -22 };
	vec3_t		velocity;
	float		speed;
	int			dir, clientNum;
	clientInfo_t	*ci;

	VectorCopy( cent->lerpAngles, headAngles );
	headAngles[YAW] = AngleMod( headAngles[YAW] );
	VectorClear( legsAngles );
	VectorClear( torsoAngles );

	// --------- yaw -------------

	// allow yaw to drift a bit
	if ( ( cent->currentState.legsAnim & ~ANIM_TOGGLEBIT ) != LEGS_IDLE 
		|| ((cent->currentState.torsoAnim & ~ANIM_TOGGLEBIT) != TORSO_STAND 
		&& (cent->currentState.torsoAnim & ~ANIM_TOGGLEBIT) != TORSO_STAND2)) {
		// if not standing still, always point all in the same direction
		cent->pe.torso.yawing = qtrue;	// always center
		cent->pe.torso.pitching = qtrue;	// always center
		cent->pe.legs.yawing = qtrue;	// always center
	}

	// adjust legs for movement dir
	if ( cent->currentState.eFlags & EF_DEAD ) {
		// don't let dead bodies twitch
		dir = 0;
	} else {
		dir = cent->currentState.angles2[YAW];
		if ( dir < 0 || dir > 7 ) {
			CG_Error( "Bad player movement angle" );
		}
	}
	legsAngles[YAW] = headAngles[YAW] + movementOffsets[ dir ];
	torsoAngles[YAW] = headAngles[YAW] + 0.25 * movementOffsets[ dir ];

	// torso
	CG_SwingAngles( torsoAngles[YAW], 25, 90, cg_swingSpeed.value, &cent->pe.torso.yawAngle, &cent->pe.torso.yawing );
	CG_SwingAngles( legsAngles[YAW], 40, 90, cg_swingSpeed.value, &cent->pe.legs.yawAngle, &cent->pe.legs.yawing );

	torsoAngles[YAW] = cent->pe.torso.yawAngle;
	legsAngles[YAW] = cent->pe.legs.yawAngle;


	// --------- pitch -------------

	// only show a fraction of the pitch angle in the torso
	if ( headAngles[PITCH] > 180 ) {
		dest = (-360 + headAngles[PITCH]) * 0.75f;
	} else {
		dest = headAngles[PITCH] * 0.75f;
	}
	CG_SwingAngles( dest, 15, 30, 0.1f, &cent->pe.torso.pitchAngle, &cent->pe.torso.pitching );
	torsoAngles[PITCH] = cent->pe.torso.pitchAngle;

	//
	clientNum = cent->currentState.clientNum;
	if ( clientNum >= 0 && clientNum < MAX_CLIENTS ) {
		ci = &cgs.clientinfo[ clientNum ];
		if ( ci->fixedtorso ) {
			torsoAngles[PITCH] = 0.0f;
		}
	}

	// --------- roll -------------


	// lean towards the direction of travel
	VectorCopy( cent->currentState.pos.trDelta, velocity );
	speed = VectorNormalize( velocity );
	if ( speed ) {
		vec3_t	axis[3];
		float	side;

		speed *= 0.05f;

		AnglesToAxis( legsAngles, axis );
		side = speed * DotProduct( velocity, axis[1] );
		legsAngles[ROLL] -= side;

		side = speed * DotProduct( velocity, axis[0] );
		legsAngles[PITCH] += side;
	}

	//
	clientNum = cent->currentState.clientNum;
	if ( clientNum >= 0 && clientNum < MAX_CLIENTS ) {
		ci = &cgs.clientinfo[ clientNum ];
		if ( ci->fixedlegs ) {
			legsAngles[YAW] = torsoAngles[YAW];
			legsAngles[PITCH] = 0.0f;
			legsAngles[ROLL] = 0.0f;
		}
	}

	// pain twitch
	CG_AddPainTwitch( cent, torsoAngles );

	// pull the angles back out of the hierarchial chain
	AnglesSubtract( headAngles, torsoAngles, headAngles );
	AnglesSubtract( torsoAngles, legsAngles, torsoAngles );
	AnglesToAxis( legsAngles, legs );
	AnglesToAxis( torsoAngles, torso );
	AnglesToAxis( headAngles, head );
}
*/
// END


//==========================================================================

/*
===============
CG_HasteTrail
===============
*/
// STONELANCE - removed function
/*
static void CG_HasteTrail( centity_t *cent ) {
	localEntity_t	*smoke;
	vec3_t			origin;
	int				anim;

	if ( cent->trailTime > cg.time ) {
		return;
	}

// SKWID( removed animations )
//	anim = cent->pe.legs.animationNumber & ~ANIM_TOGGLEBIT;
//	if ( anim != LEGS_RUN && anim != LEGS_BACK ) {
//		return;
//	}
// END

	cent->trailTime += 100;
	if ( cent->trailTime < cg.time ) {
		cent->trailTime = cg.time;
	}

	VectorCopy( cent->lerpOrigin, origin );
	origin[2] -= 16;

	smoke = CG_SmokePuff( origin, vec3_origin, 
				  8, 
				  1, 1, 1, 1,
				  500, 
				  cg.time,
				  0,
				  0,
				  cgs.media.hastePuffShader );

	// use the optimized local entity add
	smoke->leType = LE_SCALE_FADE;
}
*/
// END

#ifdef MISSIONPACK
/*
===============
CG_BreathPuffs
===============
*/
static void CG_BreathPuffs( centity_t *cent, refEntity_t *head) {
	clientInfo_t *ci;
	vec3_t up, origin;
	int contents;

	ci = &cgs.clientinfo[ cent->currentState.number ];

	if (!cg_enableBreath.integer) {
		return;
	}
	if ( cent->currentState.number == cg.snap->ps.clientNum && !cg.renderingThirdPerson) {
		return;
	}
	if ( cent->currentState.eFlags & EF_DEAD ) {
		return;
	}
	contents = CG_PointContents( head->origin, 0 );
	if ( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) {
		return;
	}
	if ( ci->breathPuffTime > cg.time ) {
		return;
	}

	VectorSet( up, 0, 0, 8 );
	VectorMA(head->origin, 8, head->axis[0], origin);
	VectorMA(origin, -4, head->axis[2], origin);
       CG_SmokePuff( origin, up, 16, 1, 1, 1, 0.66f, 1500, cg.time, cg.time + 400, LEF_PUFF_DONT_SCALE, cgs.media.shotgunSmokePuffShader );
       ci->breathPuffTime = cg.time + 2000;
}
#endif

/*
===============
CG_DustTrail
===============
*/
static void CG_DustTrail( centity_t *cent ) {
	vec3_t end, vel;
	trace_t tr;

	if (!cg_enableDust.integer)
		return;

	if ( cent->dustTrailTime > cg.time ) {
		return;
	}

	cent->dustTrailTime += 40;
	if ( cent->dustTrailTime < cg.time ) {
		cent->dustTrailTime = cg.time;
	}

	VectorCopy(cent->currentState.pos.trBase, end);
	end[2] -= 64;
	CG_Trace( &tr, cent->currentState.pos.trBase, NULL, NULL, end, cent->currentState.number, MASK_PLAYERSOLID );

	if ( !(tr.surfaceFlags & SURF_DUST) )
		return;

	VectorCopy( cent->currentState.pos.trBase, end );
	end[2] -= 16;

	VectorSet(vel, 0, 0, -30);
	CG_SmokePuff( end, vel,
				  24,
				  .8f, .8f, 0.7f, 0.33f,
				  500,
                                  cg.time,
                                  0,
                                  0,
                                  cgs.media.dustPuffShader );
}

/*
===============
CG_SnowTrail
===============
*/
static void CG_SnowTrail( centity_t *cent ) {
//	int				anim;
	vec3_t end, vel;
	trace_t tr;

	if (!cg_enableSnow.integer)
		return;

	if ( cent->snowTrailTime > cg.time ) {
		return;
	}

	cent->snowTrailTime += 40;
	if ( cent->snowTrailTime < cg.time ) {
		cent->snowTrailTime = cg.time;
	}

	VectorCopy(cent->currentState.pos.trBase, end);
	end[2] -= 64;
	CG_Trace( &tr, cent->currentState.pos.trBase, NULL, NULL, end, cent->currentState.number, MASK_PLAYERSOLID );

	if ( !(tr.surfaceFlags & SURF_SNOW) )
		return;

	VectorCopy( cent->currentState.pos.trBase, end );
	end[2] -= 16;

	VectorSet(vel, 0, 0, -30);
	CG_SmokePuff( end, vel,
				  24,
				  .8f, .8f, 0.7f, 0.33f,
				  500,
				  cg.time,
				  0,
				  0,
				  cgs.media.snowPuffShader );
}



/*
===============
CG_SandTrail
===============
*/
static void CG_SandTrail( centity_t *cent ) {
//	int				anim;
	vec3_t end, vel;
	trace_t tr;

	if (!cg_enableSand.integer)
		return;

	if ( cent->sandTrailTime > cg.time ) {
		return;
	}

	cent->sandTrailTime += 40;
	if ( cent->sandTrailTime < cg.time ) {
		cent->sandTrailTime = cg.time;
	}

	VectorCopy(cent->currentState.pos.trBase, end);
	end[2] -= 64;
	CG_Trace( &tr, cent->currentState.pos.trBase, NULL, NULL, end, cent->currentState.number, MASK_PLAYERSOLID );

	if ( !(tr.surfaceFlags & SURF_SAND) )
		return;

	VectorCopy( cent->currentState.pos.trBase, end );
	end[2] -= 16;

	VectorSet(vel, 0, 0, -30);
        CG_SmokePuff( end, vel,
                                  24,
                                  .8f, .8f, 0.7f, 0.33f,
                                  500,
                                  cg.time,
                                  0,
                                  0,
                                  cgs.media.sandPuffShader );
}


/*
===============
CG_CarPennant

Q3Rally: a car carrying a flag shows a small pennant on a whip antenna at
the rear corner, like an off-road safety flag, instead of the full flag
model (81 units high, it hid most of the car). The antenna bends back with
the speed, the pennant flaps in the wind and fades out right in front of
the camera, so it never blocks the carrier's own view.
===============
*/
#define PENNANT_POLE_SEGS	6
#define PENNANT_STRIPS		6
#define PENNANT_POLE_LEN	72.0f
#define PENNANT_LEN			34.0f
#define PENNANT_DROP		24.0f

static void CG_PennantLerp( const vec3_t a, const vec3_t b, float t, vec3_t out ) {
	out[0] = a[0] + ( b[0] - a[0] ) * t;
	out[1] = a[1] + ( b[1] - a[1] ) * t;
	out[2] = a[2] + ( b[2] - a[2] ) * t;
}

static void CG_PennantQuad( const vec3_t a, const vec3_t b, const vec3_t c, const vec3_t d,
		const float *rgb, float shade, float alpha ) {
	polyVert_t	verts[4];
	const float	*pts[4];
	int			i, k;

	pts[0] = a; pts[1] = b; pts[2] = c; pts[3] = d;
	for ( i = 0; i < 4; i++ ) {
		VectorCopy( pts[i], verts[i].xyz );
		verts[i].st[0] = ( i == 1 || i == 2 ) ? 1 : 0;
		verts[i].st[1] = ( i >= 2 ) ? 1 : 0;
		for ( k = 0; k < 3; k++ ) {
			verts[i].modulate[k] = (byte)Com_Clamp( 0, 255, rgb[k] * shade * 255.0f );
		}
		verts[i].modulate[3] = (byte)( alpha * 255.0f );
	}
	trap_R_AddPolyToScene( cgs.media.pennantShader, 4, verts );
}

static void CG_CarPennant( centity_t *cent, refEntity_t *body, const vec3_t color ) {
	vec3_t	mins, maxs, base, up, wind, flat, side, dir, tmp;
	vec3_t	pole[PENNANT_POLE_SEGS + 1];
	vec3_t	ambient, directed, lightDir;
	vec3_t	poleColor, cloth;
	vec3_t	top, bottom, tip, hang, a, b, c, d, offA, offB;
	float	speed, sf, bend, wobble, t, ang, segLen, alpha, dist, light, phase;
	int		i;

	if ( !body->hModel || !cgs.media.pennantShader ) {
		return;
	}

	// mount: rear left corner of the body, in its upper part
	trap_R_ModelBounds( body->hModel, mins, maxs );
	VectorMA( body->origin, mins[0] + 10.0f, body->axis[0], base );
	VectorMA( base, maxs[1] - 8.0f, body->axis[1], base );
	VectorMA( base, mins[2] + ( maxs[2] - mins[2] ) * 0.65f, body->axis[2], base );
	VectorCopy( body->axis[2], up );
	VectorNormalize( up );

	// relative wind: against the driving direction (backwards when standing)
	VectorCopy( cent->currentState.pos.trDelta, flat );
	flat[2] = 0;
	speed = VectorNormalize( flat );
	if ( speed > 20.0f ) {
		VectorNegate( flat, wind );
	} else {
		VectorNegate( body->axis[0], wind );
		wind[2] = 0;
		VectorNormalize( wind );
	}
	sf = speed / 700.0f;
	if ( sf > 1.0f ) {
		sf = 1.0f;
	}
	phase = ( cent->currentState.clientNum & 7 ) * 0.9f;

	// the whip antenna bends back, more at the tip, and wobbles a little
	wobble = sin( cg.time * 0.009f + phase ) * ( 0.04f + 0.08f * sf );
	bend = 0.85f * sf + wobble;
	segLen = PENNANT_POLE_LEN / PENNANT_POLE_SEGS;
	VectorCopy( base, pole[0] );
	for ( i = 1; i <= PENNANT_POLE_SEGS; i++ ) {
		t = (float)i / PENNANT_POLE_SEGS;
		ang = bend * t * sqrt( t );
		VectorScale( up, cos( ang ), dir );
		VectorMA( dir, sin( ang ), wind, dir );
		VectorNormalize( dir );
		VectorMA( pole[i - 1], segLen, dir, pole[i] );
	}

	// fade out when the camera is right at the antenna (own car)
	dist = Distance( cg.refdef.vieworg, pole[PENNANT_POLE_SEGS / 2] );
	alpha = ( dist - 40.0f ) / 60.0f;
	if ( alpha <= 0.0f ) {
		return;
	}
	if ( alpha > 1.0f ) {
		alpha = 1.0f;
	}

	// simple lighting from the light grid
	trap_R_LightForPoint( pole[PENNANT_POLE_SEGS], ambient, directed, lightDir );
	light = ( ( ambient[0] + ambient[1] + ambient[2] ) + 0.6f * ( directed[0] + directed[1] + directed[2] ) ) / ( 3.0f * 170.0f );
	light = Com_Clamp( 0.3f, 1.25f, light );
	VectorSet( poleColor, 0.55f, 0.56f, 0.58f );

	// pole: two crossed thin strips per segment
	CrossProduct( up, wind, side );
	if ( VectorNormalize( side ) < 0.01f ) {
		VectorCopy( body->axis[1], side );
	}
	for ( i = 0; i < PENNANT_POLE_SEGS; i++ ) {
		float w = 1.3f - 0.7f * i / PENNANT_POLE_SEGS;
		VectorSubtract( pole[i + 1], pole[i], dir );
		VectorNormalize( dir );
		CrossProduct( dir, side, tmp );
		VectorMA( pole[i], -w, side, a );
		VectorMA( pole[i], w, side, b );
		VectorMA( pole[i + 1], w, side, c );
		VectorMA( pole[i + 1], -w, side, d );
		CG_PennantQuad( a, b, c, d, poleColor, light, alpha );
		VectorMA( pole[i], -w, tmp, a );
		VectorMA( pole[i], w, tmp, b );
		VectorMA( pole[i + 1], w, tmp, c );
		VectorMA( pole[i + 1], -w, tmp, d );
		CG_PennantQuad( a, b, c, d, poleColor, light, alpha );
	}

	// pennant: a triangle from the top of the pole, streaming with the wind,
	// hanging down a little when slow, flapping sideways
	VectorCopy( pole[PENNANT_POLE_SEGS], top );
	VectorSubtract( pole[PENNANT_POLE_SEGS - 2], pole[PENNANT_POLE_SEGS], dir );
	VectorNormalize( dir );
	VectorMA( top, PENNANT_DROP, dir, bottom );
	VectorScale( wind, 0.35f + 0.65f * sf, hang );
	VectorMA( hang, -( 0.75f * ( 1.0f - sf ) + 0.12f ), up, hang );
	VectorNormalize( hang );
	VectorAdd( top, bottom, tip );
	VectorScale( tip, 0.5f, tip );
	VectorMA( tip, PENNANT_LEN, hang, tip );
	CrossProduct( up, hang, side );
	VectorNormalize( side );

	VectorScale( color, light, cloth );
	for ( i = 0; i < PENNANT_STRIPS; i++ ) {
		float u0 = (float)i / PENNANT_STRIPS, u1 = (float)( i + 1 ) / PENNANT_STRIPS;
		float w0 = cg.time * ( 0.010f + 0.012f * sf ) - u0 * 5.0f + phase;
		float w1 = cg.time * ( 0.010f + 0.012f * sf ) - u1 * 5.0f + phase;
		float amp = 2.5f + 5.0f * sf;
		VectorScale( side, sin( w0 ) * amp * u0, offA );
		VectorScale( side, sin( w1 ) * amp * u1, offB );
		CG_PennantLerp( top, tip, u0, a );
		CG_PennantLerp( top, tip, u1, b );
		CG_PennantLerp( bottom, tip, u1, c );
		CG_PennantLerp( bottom, tip, u0, d );
		VectorAdd( a, offA, a );
		VectorAdd( d, offA, d );
		VectorAdd( b, offB, b );
		VectorAdd( c, offB, c );
		CG_PennantQuad( a, b, c, d, cloth, 0.82f + 0.18f * cos( w0 ), alpha );
	}
}


/*
===============
CG_PlayerFlag
===============
*/
static void CG_PlayerFlag( centity_t *cent, qhandle_t hSkin, refEntity_t *torso ) {
#if 0 // Not supported by Q3Rally
	clientInfo_t	*ci;
	refEntity_t	pole;
	refEntity_t	flag;
	vec3_t		angles, dir;
	int			legsAnim, flagAnim, updateangles;
	float		angle, d;

	// show the flag pole model
	memset( &pole, 0, sizeof(pole) );
	pole.hModel = cgs.media.flagPoleModel;
	VectorCopy( torso->lightingOrigin, pole.lightingOrigin );
	pole.shadowPlane = torso->shadowPlane;
	pole.renderfx = torso->renderfx;
	CG_PositionEntityOnTag( &pole, torso, torso->hModel, "tag_flag" );
	trap_R_AddRefEntityToScene( &pole );

	// show the flag model
	memset( &flag, 0, sizeof(flag) );
	flag.hModel = cgs.media.flagFlapModel;
	flag.customSkin = hSkin;
	VectorCopy( torso->lightingOrigin, flag.lightingOrigin );
	flag.shadowPlane = torso->shadowPlane;
	flag.renderfx = torso->renderfx;

	VectorClear(angles);

	updateangles = qfalse;
	legsAnim = cent->currentState.legsAnim & ~ANIM_TOGGLEBIT;
	if( legsAnim == LEGS_IDLE || legsAnim == LEGS_IDLECR ) {
		flagAnim = FLAG_STAND;
	} else if ( legsAnim == LEGS_WALK || legsAnim == LEGS_WALKCR ) {
		flagAnim = FLAG_STAND;
		updateangles = qtrue;
	} else {
		flagAnim = FLAG_RUN;
		updateangles = qtrue;
	}

	if ( updateangles ) {

		VectorCopy( cent->currentState.pos.trDelta, dir );
		// add gravity
		dir[2] += 100;
		VectorNormalize( dir );
		d = DotProduct(pole.axis[2], dir);
		// if there is enough movement orthogonal to the flag pole
		if (fabs(d) < 0.9) {
			//
			d = DotProduct(pole.axis[0], dir);
			if (d > 1.0f) {
				d = 1.0f;
			}
			else if (d < -1.0f) {
				d = -1.0f;
			}
			angle = Q_acos(d);

			d = DotProduct(pole.axis[1], dir);
			if (d < 0) {
				angles[YAW] = 360 - angle * 180 / M_PI;
			}
			else {
				angles[YAW] = angle * 180 / M_PI;
			}
			if (angles[YAW] < 0)
				angles[YAW] += 360;
			if (angles[YAW] > 360)
				angles[YAW] -= 360;

			//vectoangles( cent->currentState.pos.trDelta, tmpangles );
			//angles[YAW] = tmpangles[YAW] + 45 - cent->pe.torso.yawAngle;
			// change the yaw angle
			CG_SwingAngles( angles[YAW], 25, 90, 0.15f, &cent->pe.flag.yawAngle, &cent->pe.flag.yawing );
		}

		/*
		d = DotProduct(pole.axis[2], dir);
		angle = Q_acos(d);

		d = DotProduct(pole.axis[1], dir);
		if (d < 0) {
			angle = 360 - angle * 180 / M_PI;
		}
		else {
			angle = angle * 180 / M_PI;
		}
		if (angle > 340 && angle < 20) {
			flagAnim = FLAG_RUNUP;
		}
		if (angle > 160 && angle < 200) {
			flagAnim = FLAG_RUNDOWN;
		}
		*/
	}

	// set the yaw angle
	angles[YAW] = cent->pe.flag.yawAngle;
	// lerp the flag animation frames
	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
// STONELANCE (removed function)
//	CG_RunLerpFrame( ci, &cent->pe.flag, flagAnim, 1 );
// END
	flag.oldframe = cent->pe.flag.oldFrame;
	flag.frame = cent->pe.flag.frame;
	flag.backlerp = cent->pe.flag.backlerp;

	AnglesToAxis( angles, flag.axis );
	CG_PositionRotatedEntityOnTag( &flag, &pole, pole.hModel, "tag_flag" );

	trap_R_AddRefEntityToScene( &flag );
#endif
}


#ifdef MISSIONPACK
/*
===============
CG_PlayerTokens
===============
*/
static void CG_PlayerTokens( centity_t *cent, int renderfx ) {
	int			tokens, i, j;
	float		angle;
	refEntity_t	ent;
	vec3_t		dir, origin;
	skulltrail_t *trail;
	if ( cent->currentState.number >= MAX_CLIENTS ) {
		return;
	}
	trail = &cg.skulltrails[cent->currentState.number];
	tokens = cent->currentState.generic1;
	if ( !tokens ) {
		trail->numpositions = 0;
		return;
	}

	if ( tokens > MAX_SKULLTRAIL ) {
		tokens = MAX_SKULLTRAIL;
	}

	// add skulls if there are more than last time
	for (i = 0; i < tokens - trail->numpositions; i++) {
		for (j = trail->numpositions; j > 0; j--) {
			VectorCopy(trail->positions[j-1], trail->positions[j]);
		}
		VectorCopy(cent->lerpOrigin, trail->positions[0]);
	}
	trail->numpositions = tokens;

	// move all the skulls along the trail
	VectorCopy(cent->lerpOrigin, origin);
	for (i = 0; i < trail->numpositions; i++) {
		VectorSubtract(trail->positions[i], origin, dir);
		if (VectorNormalize(dir) > 30) {
			VectorMA(origin, 30, dir, trail->positions[i]);
		}
		VectorCopy(trail->positions[i], origin);
	}

	memset( &ent, 0, sizeof( ent ) );
	if( cgs.clientinfo[ cent->currentState.clientNum ].team == TEAM_BLUE ) {
		ent.hModel = cgs.media.redCubeModel;
	} else {
		ent.hModel = cgs.media.blueCubeModel;
	}
	ent.renderfx = renderfx;

	VectorCopy(cent->lerpOrigin, origin);
	for (i = 0; i < trail->numpositions; i++) {
		VectorSubtract(origin, trail->positions[i], ent.axis[0]);
		ent.axis[0][2] = 0;
		VectorNormalize(ent.axis[0]);
		VectorSet(ent.axis[2], 0, 0, 1);
		CrossProduct(ent.axis[0], ent.axis[2], ent.axis[1]);

		VectorCopy(trail->positions[i], ent.origin);
		angle = (((cg.time + 500 * MAX_SKULLTRAIL - 500 * i) / 16) & 255) * (M_PI * 2) / 255;
		ent.origin[2] += sin(angle) * 10;
		trap_R_AddRefEntityToScene( &ent );
		VectorCopy(trail->positions[i], origin);
	}
}
#endif


/*
===============
CG_PlayerPowerups
===============
*/
static void CG_PlayerPowerups( centity_t *cent, refEntity_t *torso ) {
	int		powerups;
	clientInfo_t	*ci;

	powerups = cent->currentState.powerups;
	if ( !powerups ) {
		return;
	}

	// quad gives a dlight
	if ( powerups & ( 1 << PW_QUAD ) ) {
//		trap_R_AddLightToScene( cent->lerpOrigin, 200 + (rand()&31), 0.2f, 0.2f, 1.0 );
        trap_R_AddLightToScene( cent->lerpOrigin, 200 + (rand()&31), 0.63f, 0.13f, 0.94f );
	}

	// flight plays a looped sound
// STOENLANCE
/*
	if ( powerups & ( 1 << PW_FLIGHT ) ) {
		trap_S_AddLoopingSound( cent->currentState.number, cent->lerpOrigin, vec3_origin, cgs.media.flightSound );
	}
*/
// END

	ci = &cgs.clientinfo[ cent->currentState.clientNum ];
	// redflag
	if ( powerups & ( 1 << PW_REDFLAG ) ) {
		if (ci->newAnims) {
			CG_PlayerFlag( cent, cgs.media.redFlagFlapSkin, torso );
		}
		else {
			{ vec3_t c = { 1.0f, 0.12f, 0.08f }; CG_CarPennant( cent, torso, c ); }
		}
		trap_R_AddLightToScene( cent->lerpOrigin, 200 + (rand()&31), 1.0, 0.2f, 0.2f );
	}

	// blueflag
	if ( powerups & ( 1 << PW_BLUEFLAG ) ) {
		if (ci->newAnims){
			CG_PlayerFlag( cent, cgs.media.blueFlagFlapSkin, torso );
		}
		else {
			{ vec3_t c = { 0.12f, 0.28f, 1.0f }; CG_CarPennant( cent, torso, c ); }
		}
		trap_R_AddLightToScene( cent->lerpOrigin, 200 + (rand()&31), 0.2f, 0.2f, 1.0 );
	}

    // greenflag
	if ( powerups & ( 1 << PW_GREENFLAG ) ) {
		if (ci->newAnims){
			CG_PlayerFlag( cent, cgs.media.greenFlagFlapSkin, torso );
		}
		else {
			{ vec3_t c = { 0.12f, 0.80f, 0.18f }; CG_CarPennant( cent, torso, c ); }
		}
		trap_R_AddLightToScene( cent->lerpOrigin, 200 + (rand()&31), 0.2f, 1.0, 0.2f );
	}

    // yellowflag
	if ( powerups & ( 1 << PW_YELLOWFLAG ) ) {
		if (ci->newAnims){
			CG_PlayerFlag( cent, cgs.media.yellowFlagFlapSkin, torso );
		}
		else {
			{ vec3_t c = { 1.0f, 0.82f, 0.08f }; CG_CarPennant( cent, torso, c ); }
		}
		trap_R_AddLightToScene( cent->lerpOrigin, 200 + (rand()&31), 1.0, 1.0, 0.2f );
	}

	// neutralflag
	if ( powerups & ( 1 << PW_NEUTRALFLAG ) ) {
		if (ci->newAnims) {
			CG_PlayerFlag( cent, cgs.media.neutralFlagFlapSkin, torso );
		}
		else {
			{ vec3_t c = { 0.95f, 0.95f, 0.95f }; CG_CarPennant( cent, torso, c ); }
		}
		trap_R_AddLightToScene( cent->lerpOrigin, 200 + (rand()&31), 1.0, 1.0, 1.0 );
	}

	// haste leaves smoke trails
// STONELANCE - no smoke from haste
/*
	if ( powerups & ( 1 << PW_HASTE ) ) {
		CG_HasteTrail( cent );
	}
*/
// END
}


/*
===============
CG_PlayerFloatSprite

Float a sprite over the player's head
===============
*/
static void CG_PlayerFloatSprite( centity_t *cent, qhandle_t shader ) {
	int				rf;
	refEntity_t		ent;

	if ( cent->currentState.number == cg.snap->ps.clientNum && !cg.renderingThirdPerson ) {
		rf = RF_THIRD_PERSON;		// only show in mirrors
	} else {
		rf = 0;
	}

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	ent.origin[2] += 48;
	ent.reType = RT_SPRITE;
	ent.customShader = shader;
	ent.radius = 10;
	ent.renderfx = rf;
	ent.shaderRGBA[0] = 255;
	ent.shaderRGBA[1] = 255;
	ent.shaderRGBA[2] = 255;
	ent.shaderRGBA[3] = 255;
	trap_R_AddRefEntityToScene( &ent );
}


// Q3Rally Code Start
/*
===============
CG_PlayerFloatSpriteField

Float a sprite over the player's head
===============
*/
static void CG_PlayerFloatSpriteField( centity_t *cent, int value ) {
	char	num[16], *ptr;
	int		l;
	int		frame;
	int				rf;
	refEntity_t		ent;
	int		width, radius;
	vec3_t	right;

	radius = 10;
	width = 2;

	AngleVectors(cent->currentState.apos.trBase, NULL, right, NULL);

	switch ( width ) {
	case 1:
		value = value > 9 ? 9 : value;
		value = value < 0 ? 0 : value;
		break;
	case 2:
		value = value > 99 ? 99 : value;
		value = value < -9 ? -9 : value;
		break;
	case 3:
		value = value > 999 ? 999 : value;
		value = value < -99 ? -99 : value;
		break;
	case 4:
		value = value > 9999 ? 9999 : value;
		value = value < -999 ? -999 : value;
		break;
	}

	if ( cent->currentState.number == cg.snap->ps.clientNum && !cg.renderingThirdPerson ) {
		rf = RF_THIRD_PERSON;		// only show in mirrors
	} else {
		rf = 0;
	}

	memset( &ent, 0, sizeof( ent ) );
	VectorCopy( cent->lerpOrigin, ent.origin );
	ent.origin[2] += 48;
	ent.reType = RT_SPRITE;
	ent.radius = radius;
	ent.renderfx = rf;
	ent.shaderRGBA[0] = 0;
	ent.shaderRGBA[1] = 255;
	ent.shaderRGBA[2] = 0;
	ent.shaderRGBA[3] = 127;
	ent.shaderTime = cg.time / 1000.0f;

	Com_sprintf (num, sizeof(num), "%i", value);
	l = strlen(num);
	if (l > width)
		l = width;

	if (l == width){
		VectorMA(ent.origin, -radius / 2, right, ent.origin);
	}

	ptr = num;
	while (*ptr && l)
	{
		if (*ptr == '-')
			frame = STAT_MINUS;
		else
			frame = *ptr -'0';

		ent.customShader = cgs.media.numberShaders[frame];
		trap_R_AddRefEntityToScene( &ent );

		VectorMA(ent.origin, radius, right, ent.origin);
		ptr++;
		l--;
	}
}
// END

/*
=================
CG_CalcEngineSoundFrac
=================
*/
static float CG_CalcEngineSoundFrac( int rpm ) {
	float frac;

	frac = ( rpm - CP_RPM_MIN ) / (float)( CP_RPM_MAX - CP_RPM_MIN );

	if ( frac < 0.0f ) {
		return 0.0f;
	}

	if ( frac > 1.0f ) {
		return 1.0f;
	}

	return frac;
}

#define CG_ENGINE_RPM_TAU		0.03f	// seconds, own car (predicted every frame)
#define CG_ENGINE_REMOTE_TAU	0.06f	// seconds, other cars (snapshot data)
#define CG_ENGINE_LOAD_ATTACK	0.05f
#define CG_ENGINE_LOAD_RELEASE	0.15f
#define CG_ENGINE_REMOTE_ATTACK	0.15f	// bots pump the throttle: smooth other cars more
#define CG_ENGINE_REMOTE_RELEASE	0.30f
#define CG_ENGINE_SHIFT_DEBOUNCE	300		// msec, ignore gear hunting
#define CG_ENGINE_POP_COOLDOWN	1500	// msec between two backfire bursts of one car
#define CG_ENGINE_DOPPLER_TAU	0.10f
#define CG_ENGINE_FOLLOW_LOAD	0.7f	// no usercmd when following another player
#define CG_ENGINE_SOUND_SPEED	9000.0f	// units per second, same as s_alDopplerSpeed
#define CG_ENGINE_MAX_DIST		3000.0f	// cars further away are not handed to the mixer
#define CG_ENGINE_NEAR_CARS		3		// opponents with two voices
#define CG_ENGINE_FAR_CARS		5		// further opponents with one voice
#define CG_ENGINE_CUT_MSEC		90		// ignition cut while changing gear
#define CG_ENGINE_CUT_VOLUME	0.35f
#define CG_ENGINE_LIMITER_BAND	330.0f	// rpm below CP_RPM_MAX where the rev limiter saws
#define CG_ENGINE_FORGET_MSEC	250		// a car not heard for this long starts fresh

static float CG_EngineSmooth( float cur, float target, float tau ) {
	float dt;

	dt = (float)( cg.frametime > 0 ? cg.frametime : 16 ) / 1000.0f;
	return cur + ( target - cur ) * ( dt / ( tau + dt ) );
}

/*
=================
CG_EngineLocalThrottle

Throttle of the local player from the current usercmd (as in PM_AddRoadForces).
=================
*/
static float CG_EngineLocalThrottle( const playerState_t *ps ) {
	usercmd_t cmd;
	float throttle;

	if ( cg.demoPlayback || ( ps->pm_flags & PMF_FOLLOW ) ) {
		return CG_ENGINE_FOLLOW_LOAD;
	}
	if ( !trap_GetUserCmd( trap_GetCurrentCmdNumber(), &cmd ) ) {
		return 0.0f;
	}

	throttle = cmd.forwardmove / 127.0f;
	if ( ps->stats[STAT_GEAR] < 0 ) {
		// reverse: either pedal direction drives the engine
		throttle = fabs( throttle );
	}
	if ( throttle < 0.0f ) {
		return 0.0f;	// braking
	}
	if ( throttle > 1.0f ) {
		return 1.0f;
	}
	return throttle;
}

/*
=================
CG_EngineRemoteState

Engine state of another car from the snapshot, rpm interpolated between snapshots.
=================
*/
static qboolean CG_EngineRemoteState( centity_t *cent, float *rpm, float *throttle, int *gear ) {
	float nextRpm, nextThrottle;
	int nextGear;

	if ( !BG_UnpackEngineState( cent->currentState.time2, rpm, throttle, gear ) ) {
		return qfalse;
	}
	if ( cent->interpolate && BG_UnpackEngineState( cent->nextState.time2, &nextRpm, &nextThrottle, &nextGear ) ) {
		*rpm += ( nextRpm - *rpm ) * cg.frameInterpolation;
	}
	return qtrue;
}

/*
=================
CG_EngineEvents

Gear change (ignition cut + clack) and backfires on lift-off.
=================
*/
static void CG_EngineEvents( centity_t *cent, clientInfo_t *ci, float rpm, float throttle, int gear, int rank ) {
	qboolean audible;
	int pop;

	// one-shots only for the own car and the nearest opponents
	audible = ( rank <= ENGINE_RANK_NEAR ) ? qtrue : qfalse;

	if ( gear != cent->engineLastGear && gear > 0 && cent->engineLastGear > 0 &&
		cg.time - cent->engineLastShift > CG_ENGINE_SHIFT_DEBOUNCE ) {
		cent->engineLastShift = cg.time;
		cent->engineCutTime = cg.time + CG_ENGINE_CUT_MSEC;
		if ( audible && ci->engineNumShift ) {
			trap_S_StartSound( NULL, cent->currentState.number, CHAN_AUTO,
				ci->engineShift[rand() % ci->engineNumShift] );
		}
	}

	if ( throttle > 0.5f ) {
		cent->enginePopsLeft = 0;
	} else if ( audible && ci->engineNumPops && !cent->enginePopsLeft && cg.time >= cent->engineNextBurst &&
		cent->engineLastThrottle >= 0.8f && throttle <= 0.1f && CG_CalcEngineSoundFrac( rpm ) >= 0.6f ) {
		cent->enginePopsLeft = 1 + rand() % 3;
		cent->enginePopTime = cg.time + 30 + rand() % 80;
		cent->engineNextBurst = cg.time + CG_ENGINE_POP_COOLDOWN;
	}

	if ( cent->enginePopsLeft > 0 && ci->engineNumPops && cg.time >= cent->enginePopTime ) {
		pop = rand() % ci->engineNumPops;
		if ( ci->engineNumPops > 1 && pop == cent->engineLastPop ) {
			pop = ( pop + 1 ) % ci->engineNumPops;
		}
		trap_S_StartSound( NULL, cent->currentState.number, CHAN_AUTO, ci->enginePops[pop] );
		cent->engineLastPop = pop;
		cent->enginePopsLeft--;
		cent->enginePopTime = cg.time + 60 + rand() % 120;
	}
}

/*
=================
CG_EngineSoundCar

Smooths the engine state of one car and hands it to the engine sound mixer.
=================
*/
static void CG_EngineSoundCar( centity_t *cent, clientInfo_t *ci, qboolean local,
	float rpm, float throttle, int gear, vec3_t origin, vec3_t velocity, int rank ) {
	engineSoundParams_t params;
	float targetFrac, targetLoad, doppler;
	qboolean limiterCut, shifting;
	vec3_t dir;

	if ( !ci->engineSound ) {
		return;
	}

	if ( !cent->engineSoundInitialized || cg.time - cent->engineHeardTime > CG_ENGINE_FORGET_MSEC ||
		cent->engineHeardTime > cg.time ) {
		cent->engineSoundFrac = CG_CalcEngineSoundFrac( rpm );
		cent->engineLoad = throttle;
		cent->engineDoppler = 1.0f;
		cent->engineLastRpm = rpm;
		cent->engineLastThrottle = throttle;
		cent->engineLastGear = gear;
		cent->engineCutTime = 0;
		cent->enginePopsLeft = 0;
		cent->engineLastShift = 0;
		cent->engineNextBurst = 0;
		cent->engineSoundInitialized = qtrue;
	}
	cent->engineHeardTime = cg.time;

	CG_EngineEvents( cent, ci, rpm, throttle, gear, rank );

	// rev limiter: the falling half of the saw tooth is a fuel cut
	// (own car only: snapshot rpm of other cars is too coarse and would cut all the time)
	limiterCut = ( local && rpm >= CP_RPM_MAX - CG_ENGINE_LIMITER_BAND && rpm < cent->engineLastRpm - 1.0f &&
		throttle > 0.01f ) ? qtrue : qfalse;
	shifting = ( cg.time < cent->engineCutTime ) ? qtrue : qfalse;

	targetFrac = CG_CalcEngineSoundFrac( rpm );
	targetLoad = ( limiterCut || shifting ) ? 0.0f : throttle;

	cent->engineSoundFrac = CG_EngineSmooth( cent->engineSoundFrac, targetFrac,
		local ? CG_ENGINE_RPM_TAU : CG_ENGINE_REMOTE_TAU );
	if ( limiterCut || shifting ) {
		cent->engineLoad = 0.0f;	// a cut is instant, the mixer ramps it over one block
	} else {
		if ( local ) {
			cent->engineLoad = CG_EngineSmooth( cent->engineLoad, targetLoad,
				targetLoad > cent->engineLoad ? CG_ENGINE_LOAD_ATTACK : CG_ENGINE_LOAD_RELEASE );
		} else {
			cent->engineLoad = CG_EngineSmooth( cent->engineLoad, targetLoad,
				targetLoad > cent->engineLoad ? CG_ENGINE_REMOTE_ATTACK : CG_ENGINE_REMOTE_RELEASE );
		}
	}

	// doppler from the motion of car and listener along the line between them
	doppler = 1.0f;
	if ( !local ) {
		float num, den;

		VectorSubtract( cg.refdef.vieworg, origin, dir );
		if ( VectorNormalize( dir ) > 1.0f ) {
			num = CG_ENGINE_SOUND_SPEED - DotProduct( cg.predictedPlayerState.velocity, dir );
			den = CG_ENGINE_SOUND_SPEED - DotProduct( velocity, dir );
			if ( den > 1.0f ) {
				doppler = num / den;
			}
		}
		if ( doppler < 0.8f ) {
			doppler = 0.8f;
		} else if ( doppler > 1.25f ) {
			doppler = 1.25f;
		}
	}
	cent->engineDoppler = CG_EngineSmooth( cent->engineDoppler, doppler, CG_ENGINE_DOPPLER_TAU );

	memset( &params, 0, sizeof( params ) );
	params.rpm = rpm;
	params.rpmFrac = cent->engineSoundFrac;
	params.load = cent->engineLoad;
	params.gear = gear;
	params.flags = local ? ENGINE_SOUND_LOCAL : 0;
	if ( limiterCut ) {
		params.flags |= ENGINE_SOUND_LIMITER;
	}
	if ( shifting ) {
		params.flags |= ENGINE_SOUND_SHIFTING;
	}
	VectorCopy( origin, params.origin );
	VectorCopy( velocity, params.velocity );
	params.rank = rank;
	params.doppler = cent->engineDoppler;
	params.volume = shifting ? CG_ENGINE_CUT_VOLUME : 1.0f;

	trap_S_UpdateEngine( cent->currentState.number, ci->engineSound, &params );

	cent->engineLastRpm = rpm;
	cent->engineLastThrottle = throttle;
	cent->engineLastGear = gear;
}

/*
=================
CG_EngineSoundFrame

Called once per frame after the packet entities: the own (or followed) car
with the full model, the nearest opponents with fewer voices.
=================
*/
typedef struct {
	centity_t	*cent;
	float		dist;
} cgEngineCandidate_t;

void CG_EngineSoundFrame( void ) {
	cgEngineCandidate_t cands[MAX_CLIENTS], tmp;
	playerState_t *ps;
	entityState_t *es;
	centity_t *cent;
	clientInfo_t *ci;
	float rpm, throttle, dist;
	int i, j, num, gear, localNum;

	if ( !cg_engineSounds.integer || !cg.snap ) {
		return;
	}

	ps = &cg.predictedPlayerState;
	localNum = ps->clientNum;

	// own or followed car
	if ( ( ps->persistant[PERS_TEAM] != TEAM_SPECTATOR || ( ps->pm_flags & PMF_FOLLOW ) ) &&
		ps->pm_type != PM_INTERMISSION && ps->stats[STAT_HEALTH] > 0 &&
		!( cgs.gametype == GT_DRAG && DRAG_EngineBlown( ps ) ) &&
		localNum >= 0 && localNum < MAX_CLIENTS ) {
		CG_EngineSoundCar( &cg_entities[localNum], &cgs.clientinfo[localNum], qtrue,
			ps->stats[STAT_RPM], CG_EngineLocalThrottle( ps ), ps->stats[STAT_GEAR],
			ps->origin, ps->velocity, ENGINE_RANK_FULL );
	}

	// opponents, nearest first
	num = 0;
	for ( i = 0; i < cg.snap->numEntities && num < MAX_CLIENTS; i++ ) {
		es = &cg.snap->entities[i];
		if ( es->eType != ET_PLAYER || ( es->eFlags & EF_DEAD ) ) {
			continue;
		}
		/* A blown Drag engine smokes (no damage exists there) and is silent. */
		if ( cgs.gametype == GT_DRAG && ( es->eFlags & EF_SMOKE_DARK ) ) {
			continue;
		}
		if ( es->clientNum < 0 || es->clientNum >= MAX_CLIENTS ||
		     ( es->clientNum == localNum && !( es->eFlags & EF_REPLAY ) ) ) {
			continue;
		}
		ci = &cgs.clientinfo[es->clientNum];
		if ( !ci->infoValid || !ci->engineSound ) {
			continue;
		}
		cent = &cg_entities[es->number];
		dist = Distance( cent->lerpOrigin, cg.refdef.vieworg );
		if ( dist > CG_ENGINE_MAX_DIST ) {
			continue;
		}
		cands[num].cent = cent;
		cands[num].dist = dist;
		num++;
	}

	for ( i = 1; i < num; i++ ) {
		tmp = cands[i];
		for ( j = i - 1; j >= 0 && cands[j].dist > tmp.dist; j-- ) {
			cands[j + 1] = cands[j];
		}
		cands[j + 1] = tmp;
	}

	for ( i = 0; i < num && i < CG_ENGINE_NEAR_CARS + CG_ENGINE_FAR_CARS; i++ ) {
		cent = cands[i].cent;
		if ( !CG_EngineRemoteState( cent, &rpm, &throttle, &gear ) ) {
			continue;
		}
		CG_EngineSoundCar( cent, &cgs.clientinfo[cent->currentState.clientNum], qfalse,
			rpm, throttle, gear, cent->lerpOrigin, cent->currentState.pos.trDelta,
			i < CG_ENGINE_NEAR_CARS ? ENGINE_RANK_NEAR : ENGINE_RANK_FAR );
	}
}

/*
===============
CG_PlayerSprites

Float sprites over the player's head
===============
*/
static void CG_PlayerSprites( centity_t *cent ) {
	int		team;

	if ( cent->currentState.eFlags & EF_CONNECTION ) {
		CG_PlayerFloatSprite( cent, cgs.media.connectionShader );
		return;
	}

	if ( cent->currentState.eFlags & EF_TALK ) {
		CG_PlayerFloatSprite( cent, cgs.media.balloonShader );
		return;
	}

	if ( ( cent->currentState.eFlags & EF_AWARD_MASK ) == EF_AWARD_IMPRESSIVE ) {
		CG_PlayerFloatSprite( cent, cgs.media.medalImpressive );
		return;
	}
    
    if ( ( cent->currentState.eFlags & EF_AWARD_MASK ) == EF_AWARD_IMPRESSIVETELEFRAG ) {
		CG_PlayerFloatSprite( cent, cgs.media.medalImpressiveTelefrag );
		return;
	}

	if ( ( cent->currentState.eFlags & EF_AWARD_MASK ) == EF_AWARD_EXCELLENT ) {
		CG_PlayerFloatSprite( cent, cgs.media.medalExcellent );
		return;
	}

	if ( ( cent->currentState.eFlags & EF_AWARD_MASK ) == EF_AWARD_GAUNTLET ) {
		CG_PlayerFloatSprite( cent, cgs.media.medalGauntlet );
		return;
	}

	if ( ( cent->currentState.eFlags & EF_AWARD_MASK ) == EF_AWARD_DEFEND ) {
		CG_PlayerFloatSprite( cent, cgs.media.medalDefend );
		return;
	}

	if ( ( cent->currentState.eFlags & EF_AWARD_MASK ) == EF_AWARD_ASSIST ) {
		CG_PlayerFloatSprite( cent, cgs.media.medalAssist );
		return;
	}

	if ( ( cent->currentState.eFlags & EF_AWARD_MASK ) == EF_AWARD_CAP ) {
		CG_PlayerFloatSprite( cent, cgs.media.medalCapture );
		return;
	}

// Q3Rally Code Start
	// UPDATE - enable this
	if ( cgs.gametype != GT_DRAG && cg_drawPositionSprites.integer && isRallyRace() &&
//	if ( isRallyRace() &&
		cg_entities[cent->currentState.number].currentPosition >= 1 &&
		cg_entities[cent->currentState.number].positionChangeTime + 5000 > cg.time) {
		CG_PlayerFloatSpriteField( cent, cg_entities[cent->currentState.number].currentPosition );
		return;
	}
// END

	team = cgs.clientinfo[ cent->currentState.clientNum ].team;
	if ( !(cent->currentState.eFlags & EF_DEAD) && 
		cg.snap->ps.persistant[PERS_TEAM] == team &&
// STONELANCE - dont draw friend sprite over yourself
		cent->currentState.clientNum != cg.snap->ps.clientNum &&
// END
		cgs.gametype >= GT_TEAM) {
		if (cg_drawFriend.integer) {
			CG_PlayerFloatSprite( cent, cgs.media.friendShader );
		}
		return;
	}
}

/*
===============
CG_PlayerShadow

Returns the Z component of the surface being shadowed

  should it return a full plane instead of a Z?
===============
*/
#define	SHADOW_DISTANCE		128
static qboolean CG_PlayerShadow( centity_t *cent, float *shadowPlane ) {
	vec3_t		end, mins = {-15, -15, 0}, maxs = {15, 15, 2};
// Q3Rally Code Start
	vec3_t		forward;
// END
	trace_t		trace;
	float		alpha;

	*shadowPlane = 0;

	if ( cg_shadows.integer == 0 ) {
		return qfalse;
	}

	// no shadows when invisible
	if ( cent->currentState.powerups & ( 1 << PW_INVIS ) ) {
		return qfalse;
	}

	// send a trace down from the player to the ground
	VectorCopy( cent->lerpOrigin, end );
	end[2] -= SHADOW_DISTANCE;

	trap_CM_BoxTrace( &trace, cent->lerpOrigin, end, mins, maxs, 0, MASK_PLAYERSOLID );

	// no shadow if too high
	if ( trace.fraction == 1.0 || trace.startsolid || trace.allsolid ) {
		return qfalse;
	}

	*shadowPlane = trace.endpos[2] + 1;

	if ( cg_shadows.integer != 1 ) {	// no mark for stencil or projection shadows
		return qtrue;
	}

	// fade the shadow out with height
	alpha = 1.0 - trace.fraction;

	// Q3Rally: with real-time sun shadows the blob only darkens the ground
	// right under the car (contact shadow)
	if ( cgs.sunShadows ) {
		alpha *= 0.5f;
	}

	// hack / FPE - bogus planes?
	//assert( DotProduct( trace.plane.normal, trace.plane.normal ) != 0.0f ) 

	// add the mark as a temporary, so it goes directly to the renderer
	// without taking a spot in the cg_marks array
// Q3Rally Code Start
	AngleVectors( cent->lerpAngles, forward, NULL, NULL );
	CG_ImpactMark2( cgs.media.shadowMarkShader, trace.endpos, trace.plane.normal, 
		forward, alpha, alpha, alpha, 1, qfalse, 64, qtrue );
// END
// SKWID( replaced player with car )
//	CG_ImpactMark( cgs.media.shadowMarkShader, trace.endpos, trace.plane.normal, 
//		cent->pe.legs.yawAngle, alpha,alpha,alpha,1, qfalse, 24, qtrue );
// END

	return qtrue;
}


/*
===============
CG_PlayerSplash

Draw a mark at the water surface
===============
*/
static void CG_PlayerSplash( centity_t *cent ) {
	vec3_t		start, end;
	trace_t		trace;
	int			contents;
	polyVert_t	verts[4];

	if ( !cg_shadows.integer ) {
		return;
	}

	VectorCopy( cent->lerpOrigin, end );
	end[2] -= 24;

	// if the feet aren't in liquid, don't make a mark
	// this won't handle moving water brushes, but they wouldn't draw right anyway...
	contents = CG_PointContents( end, 0 );
	if ( !( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) ) {
		return;
	}

	VectorCopy( cent->lerpOrigin, start );
	start[2] += 32;

	// if the head isn't out of liquid, don't make a mark
	contents = CG_PointContents( start, 0 );
	if ( contents & ( CONTENTS_SOLID | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) {
		return;
	}

	// trace down to find the surface
	trap_CM_BoxTrace( &trace, start, end, NULL, NULL, 0, ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) );

	if ( trace.fraction == 1.0 ) {
		return;
	}

	// create a mark polygon
	VectorCopy( trace.endpos, verts[0].xyz );
	verts[0].xyz[0] -= 32;
	verts[0].xyz[1] -= 32;
	verts[0].st[0] = 0;
	verts[0].st[1] = 0;
	verts[0].modulate[0] = 255;
	verts[0].modulate[1] = 255;
	verts[0].modulate[2] = 255;
	verts[0].modulate[3] = 255;

	VectorCopy( trace.endpos, verts[1].xyz );
	verts[1].xyz[0] -= 32;
	verts[1].xyz[1] += 32;
	verts[1].st[0] = 0;
	verts[1].st[1] = 1;
	verts[1].modulate[0] = 255;
	verts[1].modulate[1] = 255;
	verts[1].modulate[2] = 255;
	verts[1].modulate[3] = 255;

	VectorCopy( trace.endpos, verts[2].xyz );
	verts[2].xyz[0] += 32;
	verts[2].xyz[1] += 32;
	verts[2].st[0] = 1;
	verts[2].st[1] = 1;
	verts[2].modulate[0] = 255;
	verts[2].modulate[1] = 255;
	verts[2].modulate[2] = 255;
	verts[2].modulate[3] = 255;

	VectorCopy( trace.endpos, verts[3].xyz );
	verts[3].xyz[0] += 32;
	verts[3].xyz[1] -= 32;
	verts[3].st[0] = 1;
	verts[3].st[1] = 0;
	verts[3].modulate[0] = 255;
	verts[3].modulate[1] = 255;
	verts[3].modulate[2] = 255;
	verts[3].modulate[3] = 255;

	trap_R_AddPolyToScene( cgs.media.wakeMarkShader, 4, verts );
}



/*
===============
CG_AddRefEntityWithPowerups

Adds a piece with modifications or duplications for powerups
Also called by CG_Missile for quad rockets, but nobody can tell...
===============
*/
void CG_AddRefEntityWithPowerups( refEntity_t *ent, entityState_t *state, int team ) {

	if ( state->powerups & ( 1 << PW_INVIS ) ) {
		ent->customShader = cgs.media.invisShader;
		trap_R_AddRefEntityToScene( ent );
	} else {
		/*
		if ( state->eFlags & EF_KAMIKAZE ) {
			if (team == TEAM_BLUE)
				ent->customShader = cgs.media.blueKamikazeShader;
			else
				ent->customShader = cgs.media.redKamikazeShader;
			trap_R_AddRefEntityToScene( ent );
		}
		else {*/
			trap_R_AddRefEntityToScene( ent );
		//}

		if ( state->powerups & ( 1 << PW_QUAD ) )
		{
			if (team == TEAM_RED)
				ent->customShader = cgs.media.redQuadShader;
			else
				ent->customShader = cgs.media.quadShader;
			trap_R_AddRefEntityToScene( ent );
		}
		if ( state->powerups & ( 1 << PW_REGEN ) ) {
			if ( ( ( cg.time / 100 ) % 10 ) == 1 ) {
				ent->customShader = cgs.media.regenShader;
				trap_R_AddRefEntityToScene( ent );
			}
		}
// Q3Rally Code Start
		if ( state->powerups & ( 1 << PW_HASTE ) ) {
			ent->customShader = cgs.media.hasteShader;
			trap_R_AddRefEntityToScene( ent );
		}

		if ( state->powerups & ( 1 << PW_SHIELD ) ) {
			ent->customShader = cgs.media.shieldShader;
			trap_R_AddRefEntityToScene( ent );
		}

		/* Hot Potato: the bomb shield, a cyan shell */
		CG_HotPotato_ShieldShell( ent, state );

		// light blue shell while burning NOS, visible to everyone
		if ( state->powerups & ( 1 << PW_TURBO ) ) {
			ent->customShader = cgs.media.nosShader;
			trap_R_AddRefEntityToScene( ent );
		}
// END
		if ( state->powerups & ( 1 << PW_BATTLESUIT ) ) {
			ent->customShader = cgs.media.battleSuitShader;
			trap_R_AddRefEntityToScene( ent );
		}
	}
}


// STONELANCE( new functions )
static float surfaceColors[4][4] = { 
		{ 0.0f, 0.2f, 0.0f, 0.3f },		// grass
		{ 0.2f, 0.13f, 0.036f, 0.3f },		// dirt
		{ 0.95f, 0.95f, 0.95f, 0.3f },		// ashpalt
		{ 0.4f, 0.05f, 0.0f, 0.3f }		// fleshy
};

/*
===============
CG_TireSmokeKind

Q3Rally: which smoke or dust a skidding tyre makes on this surface
===============
*/
static int CG_TireSmokeKind( int surfaceFlags ) {
	if ( surfaceFlags & SURF_DUST )		return FX_SMOKE_DUST;
	if ( surfaceFlags & SURF_SAND )		return FX_SMOKE_SAND;
	if ( surfaceFlags & SURF_GRASS )	return FX_SMOKE_GRASS;
	if ( surfaceFlags & SURF_GRAVEL )	return FX_SMOKE_GRAVEL;
	if ( surfaceFlags & SURF_DIRT )		return FX_SMOKE_DIRT;
	return FX_SMOKE_TIRE;
}

/*
===============
CG_AddWetTireSpray

Adds road spray from a rolling tire on a wet surface.  This is deliberately
independent from skid mark generation: a rain-wet road should throw a misty
tail from normal rolling tires, while skidding only makes the spray heavier.
===============
*/
static void CG_AddWetTireSpray( centity_t *cent, vec3_t origin, vec3_t up, int tireNum, qboolean skidding ) {
	vec3_t		flatVelocity;
	vec3_t		sprayDir;
	vec3_t		sprayOrigin;
	float		speed;
	float		normalSpeed;
	int			interval;
	int			radius;
	float		particleSpeed;
	float		alpha;
	float		backScale;
	float		liftScale;
	float		originLift;
	qboolean	frontAxle;

	VectorCopy( cent->currentState.pos.trDelta, flatVelocity );
	VectorMA( flatVelocity, -DotProduct( flatVelocity, up ), up, flatVelocity );
	speed = VectorLength( flatVelocity );

	if ( speed < 80.0f ) {
		return;
	}

	interval = skidding ? 45 : 60;
	if ( cent->wetSprayTime[tireNum] > cg.time ) {
		return;
	}

	frontAxle = ( tireNum < 2 );
	normalSpeed = Com_Clamp( 0.0f, 1.0f, ( speed - 80.0f ) / 520.0f );

	if ( frontAxle ) {
		radius = 7 + (int)( normalSpeed * 6.0f ) + ( skidding ? 3 : 0 );
		particleSpeed = 28.0f + normalSpeed * 38.0f + ( skidding ? 10.0f : 0.0f );
		alpha = 0.34f + normalSpeed * 0.16f + ( skidding ? 0.10f : 0.0f );
		backScale = -0.72f;
		liftScale = 12.0f;
		originLift = 3.0f + normalSpeed * 2.0f;
	} else {
		radius = 9 + (int)( normalSpeed * 9.0f ) + ( skidding ? 6 : 0 );
		particleSpeed = 24.0f + normalSpeed * 34.0f + ( skidding ? 14.0f : 0.0f );
		alpha = 0.44f + normalSpeed * 0.20f + ( skidding ? 0.16f : 0.0f );
		backScale = -0.55f;
		liftScale = 30.0f;
		originLift = 6.0f + normalSpeed * 4.0f;
	}

	VectorScale( flatVelocity, backScale, sprayDir );
	VectorMA( sprayDir, liftScale, up, sprayDir );
	VectorNormalize( sprayDir );

	VectorMA( origin, originLift, up, sprayOrigin );
	// Q3Rally: soft, lit mist in the client particle pool
	VectorScale( sprayDir, particleSpeed * 2.4f, sprayDir );
	CG_FX_Spray( sprayOrigin, up, sprayDir, FX_SPRAY_WET, radius / 13.0f + alpha * 0.4f );
	cent->wetSprayTime[tireNum] = cg.time + interval - (int)( normalSpeed * 25.0f );
}

/*
===============
CG_AddSnowTireSpray

Adds powdery tire spray for packed/dynamic snow.  Front wheels cut a flatter
mist; rear wheels kick a denser, higher plume.
===============
*/
static void CG_AddSnowTireSpray( centity_t *cent, vec3_t origin, vec3_t up, int tireNum, qboolean skidding ) {
	vec3_t		flatVelocity;
	vec3_t		sprayDir;
	vec3_t		sprayOrigin;
	float		speed;
	float		normalSpeed;
	int			interval;
	int			radius;
	float		particleSpeed;
	float		alpha;
	float		backScale;
	float		liftScale;
	float		originLift;
	qboolean	frontAxle;

	VectorCopy( cent->currentState.pos.trDelta, flatVelocity );
	VectorMA( flatVelocity, -DotProduct( flatVelocity, up ), up, flatVelocity );
	speed = VectorLength( flatVelocity );

	if ( speed < 60.0f ) {
		return;
	}

	interval = skidding ? 55 : 80;
	if ( cent->wetSprayTime[tireNum] > cg.time ) {
		return;
	}

	frontAxle = ( tireNum < 2 );
	normalSpeed = Com_Clamp( 0.0f, 1.0f, ( speed - 60.0f ) / 500.0f );

	if ( frontAxle ) {
		radius = 8 + (int)( normalSpeed * 7.0f ) + ( skidding ? 3 : 0 );
		particleSpeed = 18.0f + normalSpeed * 24.0f + ( skidding ? 8.0f : 0.0f );
		alpha = 0.34f + normalSpeed * 0.16f + ( skidding ? 0.10f : 0.0f );
		backScale = -0.62f;
		liftScale = 14.0f;
		originLift = 3.5f + normalSpeed * 2.5f;
	} else {
		radius = 11 + (int)( normalSpeed * 11.0f ) + ( skidding ? 6 : 0 );
		particleSpeed = 20.0f + normalSpeed * 30.0f + ( skidding ? 12.0f : 0.0f );
		alpha = 0.46f + normalSpeed * 0.22f + ( skidding ? 0.16f : 0.0f );
		backScale = -0.48f;
		liftScale = 34.0f;
		originLift = 7.0f + normalSpeed * 5.0f;
	}

	VectorScale( flatVelocity, backScale, sprayDir );
	VectorMA( sprayDir, liftScale, up, sprayDir );
	VectorNormalize( sprayDir );

	VectorMA( origin, originLift, up, sprayOrigin );
	// Q3Rally: soft, lit powder in the client particle pool
	VectorScale( sprayDir, particleSpeed * 2.4f, sprayDir );
	CG_FX_Spray( sprayOrigin, up, sprayDir, FX_SPRAY_SNOW, radius / 14.0f + alpha * 0.4f );
	cent->wetSprayTime[tireNum] = cg.time + interval - (int)( normalSpeed * 20.0f );
}

/*
===============
CG_AddSplash

Ripped from CG_PlayerSplash.
Draws a splash effect for the tire if it is in the water and
returns true.  Returns false if the tire is not in the water.

===============
*/
static qboolean CG_AddSplash( centity_t *cent, vec3_t origin ) {
	vec3_t		start, end;
	trace_t		trace;
	int			contents;
	polyVert_t	verts[4];

	VectorCopy( origin, end );
	end[2] -= 10;

	// if the bottom isn't in liquid, don't make a mark
	contents = trap_CM_PointContents( end, 0 );
	if ( !( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) ) {
		return qfalse;
	}

	VectorCopy( origin, start );
	start[2] += 10;

	// if the top isn't out of liquid, don't make a mark
	contents = trap_CM_PointContents( start, 0 );
	if ( contents & ( CONTENTS_SOLID | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) {
//		Com_Printf("Entire tire in water\n");
		return qtrue;
	}

	// trace down to find the surface
	trap_CM_BoxTrace( &trace, start, end, NULL, NULL, 0, ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) );

	if ( trace.fraction == 1.0 ) {
		return qfalse;
	}

//	Com_Printf("Bottom of tire in water\n");

	// create a mark polygon
	VectorCopy( trace.endpos, verts[0].xyz );
	verts[0].xyz[0] -= 32;
	verts[0].xyz[1] -= 32;
	verts[0].st[0] = 0;
	verts[0].st[1] = 0;
	verts[0].modulate[0] = 255;
	verts[0].modulate[1] = 255;
	verts[0].modulate[2] = 255;
	verts[0].modulate[3] = 255;

	VectorCopy( trace.endpos, verts[1].xyz );
	verts[1].xyz[0] -= 32;
	verts[1].xyz[1] += 32;
	verts[1].st[0] = 0;
	verts[1].st[1] = 1;
	verts[1].modulate[0] = 255;
	verts[1].modulate[1] = 255;
	verts[1].modulate[2] = 255;
	verts[1].modulate[3] = 255;

	VectorCopy( trace.endpos, verts[2].xyz );
	verts[2].xyz[0] += 32;
	verts[2].xyz[1] += 32;
	verts[2].st[0] = 1;
	verts[2].st[1] = 1;
	verts[2].modulate[0] = 255;
	verts[2].modulate[1] = 255;
	verts[2].modulate[2] = 255;
	verts[2].modulate[3] = 255;

	VectorCopy( trace.endpos, verts[3].xyz );
	verts[3].xyz[0] += 32;
	verts[3].xyz[1] -= 32;
	verts[3].st[0] = 1;
	verts[3].st[1] = 0;
	verts[3].modulate[0] = 255;
	verts[3].modulate[1] = 255;
	verts[3].modulate[2] = 255;
	verts[3].modulate[3] = 255;

	trap_R_AddPolyToScene( cgs.media.wakeMarkShader, 4, verts );

	return qtrue;
}

/*
===============
CG_TyreSounds

Q3Rally: after the four tyres of a car (CG_SurfaceEffects): in snow the
tyres crunch while they roll, louder with the speed and while they slide;
on wet ground they hiss. A squealing skid on hard ground has the car's
loop to itself. The loop shares the car's looping sound slot with the skid,
its volume through trap_S_SetEntityVolume.
===============
*/
#define TYRE_SOUND_MIN_SPEED	40.0f
#define TYRE_SNOW_FULL_SPEED	1000.0f
#define TYRE_WET_FULL_SPEED		1300.0f

static void CG_TyreSounds( centity_t *cent ) {
	float		speed, volume;
	sfxHandle_t	sfx;

	if ( cent->tyreSoundFrame != cg.clientFrame || cent->tyreHardSkid ) {
		return;		// no tyre on the ground this frame, or the skid plays
	}

	speed = VectorLength( cent->currentState.pos.trDelta );
	if ( cent->tyreSnowContacts > 0 ) {
		sfx = cgs.media.snowRollSound;
		volume = Com_Clamp( 0.0f, 1.0f, ( speed - TYRE_SOUND_MIN_SPEED ) / ( TYRE_SNOW_FULL_SPEED - TYRE_SOUND_MIN_SPEED ) );
		volume = 0.15f + 0.6f * volume;
		if ( cent->tyreSoftSkid ) {
			volume += 0.3f;		// sliding sideways ploughs through it
		} else if ( speed < TYRE_SOUND_MIN_SPEED ) {
			return;
		}
		volume *= 0.4f + 0.6f * cent->tyreSnowContacts / 4.0f;
	} else if ( cent->tyreWetContacts > 0 && speed > TYRE_SOUND_MIN_SPEED ) {
		sfx = cgs.media.wetRollSound;
		volume = Com_Clamp( 0.0f, 1.0f, ( speed - TYRE_SOUND_MIN_SPEED ) / ( TYRE_WET_FULL_SPEED - TYRE_SOUND_MIN_SPEED ) );
		volume *= 0.4f + 0.6f * cent->tyreWetContacts / 4.0f;
	} else {
		return;
	}

	if ( !sfx || volume < 0.02f ) {
		return;
	}
	trap_S_AddLoopingSound( cent->currentState.clientNum, cent->lerpOrigin, cent->currentState.pos.trDelta, sfx );
	trap_S_SetEntityVolume( cent->currentState.clientNum, Com_Clamp( 0.0f, 1.0f, volume ) );
}

/*
===============
CG_SurfaceEffects

Draw skidmarks, dust, smoke, and tire splashes
===============
*/
static void CG_SurfaceEffects( centity_t *cent, vec3_t curOrigin, vec3_t up, int tireNum ){
	vec3_t			delta, origin, end;
	int				colorIndex;
	float			length;
	qhandle_t		shader;
	trace_t			tr;
	qboolean		wetSurface;
	qboolean		snowSurface;
	qboolean		skidding;
	qboolean		ribbon = qfalse;
	qboolean		splash;

	VectorMA(curOrigin, -(WHEEL_RADIUS * 2.0f), up, end);
	CG_Trace(&tr, curOrigin, NULL, NULL, end, cent->currentState.number, CONTENTS_SOLID);
	snowSurface = ( tr.surfaceFlags & SURF_SNOW ) || CG_AtmosphericPointSnow( tr.endpos ) > 0.3f;
	wetSurface = !snowSurface && ( ( tr.surfaceFlags & SURF_WET ) || CG_AtmosphericPointWet( tr.endpos ) > 0.15f );
	VectorSubtract(cent->lastSkidOrigin[tireNum], curOrigin, delta);
	skidding = cent->wheelSkidding[tireNum];

	if (tr.surfaceFlags & SURF_SKY) {
		CG_SkidRibbonStop( cent, tireNum );
		return;
	}

	// Q3Rally: what the tyres of this car are on, for CG_TyreSounds
	if ( cent->tyreSoundFrame != cg.clientFrame ) {
		cent->tyreSoundFrame = cg.clientFrame;
		cent->tyreSnowContacts = cent->tyreWetContacts = 0;
		cent->tyreHardSkid = cent->tyreSoftSkid = qfalse;
		cent->tyreSamples = 0;
		cent->tyreDirtRate = 0.0f;
		VectorClear( cent->tyreDirtColor );
		cent->tyreMudContacts = cent->tyreRoadContacts = cent->tyreDryRoadContacts = cent->tyreWaterContacts = 0;
	}
	if ( tr.fraction < 1.0f ) {
		if ( snowSurface || ( tr.surfaceFlags & SURF_ICE ) ) {
			cent->tyreSnowContacts++;
		} else if ( wetSurface ) {
			cent->tyreWetContacts++;
		}
	}

	// Q3Rally: what the tyre throws onto the car (cg_cardirt.c)
	splash = CG_AddSplash( cent, curOrigin );
	if ( splash || tr.fraction < 1.0f ) {
		CG_CarDirtContact( cent, tr.surfaceFlags, snowSurface, wetSurface, splash );
	}

	// teleportFlag - teleported so dont use old skid origin
	if ( !splash && tr.fraction != 1.0 && !cent->teleportFlag ){

		// FIXME: add leaves
		if (tr.surfaceFlags & SURF_SLICK){
			shader = -1;
			colorIndex = 2;
		}
		else if (tr.surfaceFlags & SURF_ICE){
			shader = cgs.media.SMIceShader;
			colorIndex = 2;
		}
		else if (snowSurface){
			shader = cgs.media.SMSnowShader;
			colorIndex = 2;
		}
		else if (tr.surfaceFlags & SURF_GRASS){
			shader = cgs.media.SMGrassShader;
			colorIndex = 0;
		}
		else if (tr.surfaceFlags & SURF_SAND){
			shader = cgs.media.SMSandShader;
			colorIndex = 1;
		}
		else if (tr.surfaceFlags & SURF_DUST){
			shader = cgs.media.SMDirtShader;
			colorIndex = 1;
		}
		else if (tr.surfaceFlags & SURF_DIRT) {
			shader = cgs.media.SMDirtShader;
			colorIndex = 1;
		}
		else if (tr.surfaceFlags & SURF_FLESH){
			shader = cgs.media.SMFleshShader;
			colorIndex = 3;
		}
		else if (tr.surfaceFlags & SURF_GRAVEL){ // like dirt but without so much dust
			shader = cgs.media.SMDirtShader;
			colorIndex = 1;
		}
		else if (tr.surfaceFlags & SURF_METAL){
			shader = cgs.media.SMAsphaltShader;
			colorIndex = 2;
		}
		else {
			// default: asphalt (also covers SURF_ASPHALT)
			shader = cgs.media.SMAsphaltShader;
			colorIndex = 2;
		}

		if ( snowSurface ) {
			CG_AddSnowTireSpray( cent, tr.endpos, up, tireNum, skidding );
		} else if ( wetSurface ) {
			CG_AddWetTireSpray( cent, tr.endpos, up, tireNum, skidding );
		}

		// Q3Rally: on lying snow the rear tyres leave ruts while rolling
		// too (the front ones run in the same tracks)
		if ( !skidding && tireNum >= 2 && !( tr.surfaceFlags & ( SURF_SNOW | SURF_ICE ) )
			&& CG_AtmosphericPointSnow( tr.endpos ) > 0.35f
			&& VectorLengthSquared( cent->currentState.pos.trDelta ) > 80.0f * 80.0f ) {
			CG_SkidRibbon( cent, tireNum, cgs.media.SMSnowShader, tr.endpos, tr.plane.normal );
			ribbon = qtrue;
		}

		if ( skidding && shader >= 0 ){
			length = VectorLength(delta) / 2;

			// Q3Rally: continuous skid mark ribbon
			CG_SkidRibbon( cent, tireNum, shader, tr.endpos, tr.plane.normal );
			ribbon = qtrue;

			// create smoke even if we arent moving because the car is being stopped from moving
			if ( cent->smokeTime[tireNum] < cg.time ) {
				if ( snowSurface ) {
					// snow surface: powder spray instead of smoke
					VectorMA( tr.endpos, 7.0f, up, origin );
					CG_FX_Spray( origin, up, vec3_origin, FX_SPRAY_SNOW, 1.2f );
				} else if ( wetSurface ) {
					// wet surface: spray instead of smoke — fast, small, bluish-white, short-lived
					VectorMA( tr.endpos, 7.0f, up, origin );
					CG_FX_Spray( origin, up, vec3_origin, FX_SPRAY_WET, 1.1f );
				} else if ( tr.surfaceFlags & SURF_ICE ) {
					CreateSmokeCloudEntity(tr.endpos, up, 10, 8, 500, surfaceColors[colorIndex][0], surfaceColors[colorIndex][1], surfaceColors[colorIndex][2], 0.6f, cgs.media.snowPuffShader);
				} else {
					// Q3Rally: billowing tyre smoke, or dust on loose ground
					CG_FX_TireSmoke( tr.endpos, up, cent->currentState.pos.trDelta, CG_TireSmokeKind( tr.surfaceFlags ), 1.0f );
				}
				cent->smokeTime[tireNum] = cg.time + 60;
			}

			if (length < cg_minSkidLength.integer){
				return;		// (the ribbon keeps going, see above)
			}

			VectorMA(curOrigin, 1/2.0F, delta, origin);

			// Q3Rally: tyres do not squeal on snow or ice, they slide
			// (CG_TyreSounds)
			if ( snowSurface || ( tr.surfaceFlags & SURF_ICE ) ) {
				cent->tyreSoftSkid = qtrue;
				return;
			}
			cent->tyreHardSkid = qtrue;

			trap_S_AddLoopingSound( cent->currentState.clientNum, origin, cent->currentState.pos.trDelta, cgs.media.skidSound );
			trap_S_SetEntityVolume( cent->currentState.clientNum, 1.0f );	// after a quieter tyre sound

			if( cent->skidSoundTime + 500 < cg.time )
			{
				trap_S_StartSound( origin, cent->currentState.clientNum, CHAN_VOICE, cgs.media.skidSound );
				cent->skidSoundTime = cg.time;
			}

		}
		else if ( wetSurface ) {
			// Q3Rally: wet ground makes no dust, only the spray above
		}
		else if ( tr.surfaceFlags & SURF_DUST ){
			// Q3Rally: rolling tyres throw up dust, more with speed
			if ( VectorLength(delta) > 5 && cent->smokeTime[tireNum] < cg.time ){
				CG_FX_TireSmoke( tr.endpos, up, cent->currentState.pos.trDelta, FX_SMOKE_DUST, 0.5f + VectorLength(delta) / 60.0f );
				cent->smokeTime[tireNum] = cg.time + 80;
			}
		}
		else if ( tr.surfaceFlags & SURF_DIRT ){
			// lighter passive dust than SURF_DUST — compacted dirt kicks up less
			if ( VectorLength(delta) > 8 && cent->smokeTime[tireNum] < cg.time ){
				CG_FX_TireSmoke( tr.endpos, up, cent->currentState.pos.trDelta, FX_SMOKE_DIRT, 0.4f + VectorLength(delta) / 90.0f );
				cent->smokeTime[tireNum] = cg.time + 120;
			}
		}
		else if ( tr.surfaceFlags & SURF_GRAVEL ){
			// very light dust on gravel at speed
			if ( VectorLength(delta) > 10 && cent->smokeTime[tireNum] < cg.time ){
				CG_FX_TireSmoke( tr.endpos, up, cent->currentState.pos.trDelta, FX_SMOKE_GRAVEL, 0.4f + VectorLength(delta) / 100.0f );
				cent->smokeTime[tireNum] = cg.time + 160;
			}
		}
		else if ( tr.surfaceFlags & SURF_SAND ){
			// sand: a light dust trail at speed
			if ( VectorLength(delta) > 10 && cent->smokeTime[tireNum] < cg.time ){
				CG_FX_TireSmoke( tr.endpos, up, cent->currentState.pos.trDelta, FX_SMOKE_SAND, 0.35f + VectorLength(delta) / 100.0f );
				cent->smokeTime[tireNum] = cg.time + 140;
			}
		}
		else if ( tr.surfaceFlags & SURF_ICE ){
			if ( VectorLength(delta) > 5 && cent->smokeTime[tireNum] < cg.time ){
				CreateSmokeCloudEntity( tr.endpos, up, 10, 8, 500, surfaceColors[colorIndex][0], surfaceColors[colorIndex][1], surfaceColors[colorIndex][2], 0.6f, cgs.media.snowPuffShader);
				cent->smokeTime[tireNum] = cg.time + 100;
			}
		}
	}

	if ( !ribbon ) {
		CG_SkidRibbonStop( cent, tireNum );
	}

	VectorCopy(curOrigin, cent->lastSkidOrigin[tireNum]);
}

void CG_PlayerEngineSmoke ( centity_t *cent, refEntity_t *body ){
	vec4_t	color;
	vec3_t	origin;
	vec3_t	dir = {0, 0, 1};
	float	radius = 32;

	if (cent->engineSmokeTime + 100 > cg.time)
		return;

	if( cent->currentState.eFlags & EF_SMOKE_DARK || cent->currentState.eFlags & EF_DEAD ){
		radius = 64;

		color[0] = color[1] = color[2] = 0.5f;
		color[3] = 1.0f;
	}
	else if( cent->currentState.eFlags & EF_SMOKE_LIGHT ){
		radius = 32;

		color[0] = color[1] = color[2] = 0.9f;
		color[3] = 1.0f;
	}
	else
		return;

	CG_GetTagPosition( body, body->hModel, "tag_smoke", origin );

	CreateSmokeCloudEntity( origin, dir, 75, radius, 1000, color[0], color[1], color[2], color[3], cgs.media.smokePuffShader );

	cent->engineSmokeTime = cg.time;
}
// END


// SKWID( new function )
/*
===============
CG_AddCarWheel

Q3Rally: adds one positioned wheel. With the 3D wheels (rally_wheels.h)
the car's wheel.md3 only gives the size: the shared tyre and the player's
rim are drawn in its place. Without them the old flat-rim wheel is drawn.
===============
*/
static void CG_AddCarWheel( clientInfo_t *ci, refEntity_t *wheel, entityState_t *state, float spin, float spinSpeed,
                            const vec3_t carForward, int caliper )
{
	refEntity_t parts[RALLY_WHEEL_PARTS];
	int i, n;

	n = Rally_WheelEntities( &ci->wheel3d, wheel, ci->wheelMins, ci->wheelMaxs, spin, spinSpeed, carForward, caliper, parts );
	if ( !n ) {
		CG_AddRefEntityWithPowerups( wheel, state, ci->team );
		return;
	}
	for ( i = 0; i < n; i++ ) {
		CG_AddRefEntityWithPowerups( &parts[i], state, ci->team );
	}
}

/*
===============
CG_AddWheels

Adds the wheels to the car body.
===============
*/
// Q3Rally Code Start
// FIXME: could increase the speed by only looking for components that
// need to be drawn once when the model is loaded
static void CG_AddWheels( centity_t *cent, refEntity_t *body, float angle )
{
	clientInfo_t	*ci;
	centity_t		*cent2;
	refEntity_t		wheel_fl, wheel_fr, wheel_rl, wheel_rr;
	refEntity_t		susp_cl, susp_cr;
//	refEntity_t		susp_fl, susp_fr;
	vec3_t			whlAngles;
	float			vel;
	int				i;
	float			springLength;
	qboolean		corpse;

	ci = &cgs.clientinfo[cent->currentState.clientNum];
	cent2 = CG_CarStateEntity( cent );	/* a replay copy: its own wheels */
// END

	memset( &wheel_fl, 0, sizeof(wheel_fl) );
	memset( &wheel_fr, 0, sizeof(wheel_fr) );
	memset( &wheel_rl, 0, sizeof(wheel_rl) );
	memset( &wheel_rr, 0, sizeof(wheel_rr) );

	corpse = (cent->currentState.eFlags & EF_DEAD) && !(cent2->currentState.eFlags & EF_DEAD);

// Q3Rally Code Start
	vel = DotProduct(cent2->currentState.pos.trDelta, body->axis[0]);
	if( cent->currentState.clientNum != cg.snap->ps.clientNum || cent2 == cent )
	{
		cent2->wheelSpeeds[3] = cent2->wheelSpeeds[2] = cent2->wheelSpeeds[1] = cent2->wheelSpeeds[0] = -vel / WHEEL_RADIUS;
	}

	if ( !corpse ){
		for (i = 0; i < 4; i++){
			cent2->wheelAngles[i] += 180.0f / M_PI * cent2->wheelSpeeds[i] * (cg.frametime / 1000.0f);
			cent2->wheelAngles[i] = AngleNormalize360(cent2->wheelAngles[i]);
		}
	}

	VectorClear(whlAngles);
	if ( !corpse )
		whlAngles[YAW] = angle;
// END

	VectorCopy( body->lightingOrigin, wheel_fl.lightingOrigin );
	VectorCopy( body->lightingOrigin, wheel_fr.lightingOrigin );
	VectorCopy( body->lightingOrigin, wheel_rl.lightingOrigin );
	VectorCopy( body->lightingOrigin, wheel_rr.lightingOrigin );

// Q3Rally Code Start
	wheel_fl.hModel      = ci->wheelModel;
	if ( CG_TagExists( body->hModel, "tag_wheelfl" ) && wheel_fl.hModel ){
		if ( !corpse )
			whlAngles[ROLL] = -cent2->wheelAngles[0];

		if( CG_TagExists( wheel_fl.hModel, "tag_polygonwheel" ) )
			wheel_fl.customSkin  = 0;
		else
			wheel_fl.customSkin  = ci->wheelSkin;
// END
		wheel_fl.shadowPlane = body->shadowPlane;
		wheel_fl.renderfx    = body->renderfx;
// Q3Rally Code Start
		AnglesToAxis(whlAngles, wheel_fl.axis);
		CG_PositionRotatedEntityOnTag( &wheel_fl, body, body->hModel, "tag_wheelfl" );
		
		if (!corpse && (cent->currentState.clientNum == cg.snap->ps.clientNum)){
//			VectorMA(wheel_fl.origin, 8.2 - CP_SPRING_MINLEN - cg.snap->ps.legsTimer / CP_SPRING_SCALE, body->axis[2], wheel_fl.origin);
			VectorMA(wheel_fl.origin, 8.2 - CP_SPRING_MINLEN - cg.predictedPlayerState.legsTimer / CP_SPRING_SCALE, body->axis[2], wheel_fl.origin);
		}
		CG_CarDirtApply( cent2, &wheel_fl, qtrue );
		CG_AddCarWheel( ci, &wheel_fl, &cent->currentState, whlAngles[ROLL], corpse ? 0.0f : cent2->wheelSpeeds[0], body->axis[0], RALLY_CALIPER_FRONT );

		// skids
		if (!(cent->currentState.eFlags & EF_DEAD))
			CG_SurfaceEffects(cent2, wheel_fl.origin, body->axis[2], 0);
	}
// END

// Q3Rally Code Start
	wheel_fr.hModel      = ci->wheelModel;
	if (CG_TagExists(body->hModel, "tag_wheelfr") && wheel_fr.hModel){
		if ( !corpse )
			whlAngles[ROLL] = cent2->wheelAngles[1];

		if( CG_TagExists( wheel_fr.hModel, "tag_polygonwheel" ) )
			wheel_fr.customSkin  = 0;
		else
			wheel_fr.customSkin  = ci->wheelSkin;
// END
		wheel_fr.shadowPlane = body->shadowPlane;
		wheel_fr.renderfx    = body->renderfx;
// Q3Rally Code Start
		AnglesToAxis(whlAngles, wheel_fr.axis);
		CG_PositionRotatedEntityOnTag( &wheel_fr, body, body->hModel, "tag_wheelfr" );
		
		if (!corpse && (cent->currentState.clientNum == cg.snap->ps.clientNum))
		{
			springLength = 8.2 - CP_SPRING_MINLEN - cg.predictedPlayerState.legsAnim / CP_SPRING_SCALE;
//			VectorMA(wheel_fr.origin, 8.2 - CP_SPRING_MINLEN - cg.snap->ps.legsAnim / CP_SPRING_SCALE, body->axis[2], wheel_fr.origin);
//			VectorMA(wheel_fr.origin, 8.2 - CP_SPRING_MINLEN - cg.predictedPlayerState.legsAnim / CP_SPRING_SCALE, body->axis[2], wheel_fr.origin);
			VectorMA(wheel_fr.origin, springLength, body->axis[2], wheel_fr.origin);
		}
		CG_CarDirtApply( cent2, &wheel_fr, qtrue );
		CG_AddCarWheel( ci, &wheel_fr, &cent->currentState, whlAngles[ROLL], corpse ? 0.0f : cent2->wheelSpeeds[1], body->axis[0], RALLY_CALIPER_FRONT );

		// skids
		if (!(cent->currentState.eFlags & EF_DEAD))
			CG_SurfaceEffects(cent2, wheel_fr.origin, body->axis[2], 1);
	}

	whlAngles[YAW] = 0;
	wheel_rl.hModel      = ci->wheelModel;
	if (CG_TagExists(body->hModel, "tag_wheelrl") && wheel_rl.hModel){
		if ( !corpse )
			whlAngles[ROLL] = -cent2->wheelAngles[2];

		if( CG_TagExists( wheel_rl.hModel, "tag_polygonwheel" ) )
			wheel_rl.customSkin  = 0;
		else
			wheel_rl.customSkin  = ci->wheelSkin;
// END
		wheel_rl.shadowPlane = body->shadowPlane;
		wheel_rl.renderfx    = body->renderfx;
// Q3Rally Code Start
		AnglesToAxis(whlAngles, wheel_rl.axis);
		CG_PositionRotatedEntityOnTag( &wheel_rl, body, body->hModel, "tag_wheelrl" );
		
		if (!corpse && (cent->currentState.clientNum == cg.snap->ps.clientNum))
		{
//			VectorMA(wheel_rl.origin, 8.2 - CP_SPRING_MINLEN - cg.snap->ps.torsoTimer / CP_SPRING_SCALE, body->axis[2], wheel_rl.origin);
			VectorMA(wheel_rl.origin, 8.2 - CP_SPRING_MINLEN - cg.predictedPlayerState.torsoTimer / CP_SPRING_SCALE, body->axis[2], wheel_rl.origin);
		}
		CG_CarDirtApply( cent2, &wheel_rl, qtrue );
		CG_AddCarWheel( ci, &wheel_rl, &cent->currentState, whlAngles[ROLL], corpse ? 0.0f : cent2->wheelSpeeds[2], body->axis[0], RALLY_CALIPER_REAR );

		// skids
		if (!(cent->currentState.eFlags & EF_DEAD))
			CG_SurfaceEffects(cent2, wheel_rl.origin, body->axis[2], 2);
	}
// END

// Q3Rally Code Start
	wheel_rr.hModel      = ci->wheelModel;
	if (CG_TagExists(body->hModel, "tag_wheelrr") && wheel_rr.hModel){
		if ( !corpse )
			whlAngles[ROLL] = cent2->wheelAngles[3];

		if( CG_TagExists( wheel_rr.hModel, "tag_polygonwheel" ) )
			wheel_rr.customSkin  = 0;
		else
			wheel_rr.customSkin  = ci->wheelSkin;
// END
		wheel_rr.shadowPlane = body->shadowPlane;
		wheel_rr.renderfx    = body->renderfx;
// Q3Rally Code Start
		AnglesToAxis(whlAngles, wheel_rr.axis);
		CG_PositionRotatedEntityOnTag( &wheel_rr, body, body->hModel, "tag_wheelrr" );

		if (!corpse && (cent->currentState.clientNum == cg.snap->ps.clientNum))
		{
			springLength = 8.2 - CP_SPRING_MINLEN - cg.predictedPlayerState.torsoAnim / CP_SPRING_SCALE;
//			VectorMA(wheel_rr.origin, 8.2 - CP_SPRING_MINLEN - cg.snap->ps.torsoAnim / CP_SPRING_SCALE, body->axis[2], wheel_rr.origin);
//			VectorMA(wheel_rr.origin, 8.2 - CP_SPRING_MINLEN - cg.predictedPlayerState.torsoAnim / CP_SPRING_SCALE, body->axis[2], wheel_rr.origin);
			VectorMA(wheel_rr.origin, springLength, body->axis[2], wheel_rr.origin);
		}
		CG_CarDirtApply( cent2, &wheel_rr, qtrue );
		CG_AddCarWheel( ci, &wheel_rr, &cent->currentState, whlAngles[ROLL], corpse ? 0.0f : cent2->wheelSpeeds[3], body->axis[0], RALLY_CALIPER_REAR );

		// skids
		if (!(cent->currentState.eFlags & EF_DEAD))
			CG_SurfaceEffects(cent2, wheel_rr.origin, body->axis[2], 3);
	}

	// Q3Rally: the sound of the tyres in snow or on wet ground
	if ( !( cent->currentState.eFlags & EF_DEAD ) ) {
		CG_TyreSounds( cent2 );
	}

	memset( &susp_cl, 0, sizeof(susp_cl) );
	memset( &susp_cr, 0, sizeof(susp_cr) );
//	memset( &susp_fl, 0, sizeof(susp_fl) );
//	memset( &susp_fr, 0, sizeof(susp_fr) );

	susp_cl.hModel      = ci->suspCModel;
	if (CG_TagExists(body->hModel, "tag_suspcl") && susp_cl.hModel){
		susp_cl.shadowPlane = body->shadowPlane;
		susp_cl.renderfx    = body->renderfx;

		VectorClear(whlAngles);
		whlAngles[PITCH] = -M_180_PI * atan2((8.2 - cg.snap->ps.legsTimer / 10.0f) - (8.2 - cg.snap->ps.torsoTimer / 10.0f), 2*WHEEL_FORWARD);
		AnglesToAxis(whlAngles, susp_cl.axis);
		CG_PositionRotatedEntityOnTag( &susp_cl, body, body->hModel, "tag_suspcl" );
		
		if (!corpse && (cent->currentState.clientNum == cg.snap->ps.clientNum)){
//			VectorMA(susp_cl.origin, ((8.2 - cg.snap->ps.legsTimer / 10.0f) + (8.2 - cg.snap->ps.torsoTimer / 10.0f))/2, body->axis[2], susp_cl.origin);
			VectorMA(susp_cl.origin, ((8.2 - cg.predictedPlayerState.legsTimer / 10.0f) + (8.2 - cg.predictedPlayerState.torsoTimer / 10.0f))/2, body->axis[2], susp_cl.origin);
		}
		trap_R_AddRefEntityToScene( &susp_cl );
	}

	susp_cr.hModel      = ci->suspCModel;
	if (CG_TagExists(body->hModel, "tag_suspcr") && susp_cr.hModel){
		susp_cr.shadowPlane = body->shadowPlane;
		susp_cr.renderfx    = body->renderfx;

		VectorClear(whlAngles);
		whlAngles[PITCH] = -M_180_PI * atan2((8.2 - cg.snap->ps.legsAnim / 10.0f) - (8.2 - cg.snap->ps.torsoAnim / 10.0f), 2*WHEEL_FORWARD);
		AnglesToAxis(whlAngles, susp_cr.axis);
		CG_PositionRotatedEntityOnTag( &susp_cr, body, body->hModel, "tag_suspcr" );
		
		if (!corpse && (cent->currentState.clientNum == cg.snap->ps.clientNum)){
//			VectorMA(susp_cr.origin, ((8.2 - cg.snap->ps.legsAnim / 10.0f) + (8.2 - cg.snap->ps.torsoAnim / 10.0f))/2, body->axis[2], susp_cr.origin);
			VectorMA(susp_cr.origin, ((8.2 - cg.predictedPlayerState.legsAnim / 10.0f) + (8.2 - cg.predictedPlayerState.torsoAnim / 10.0f))/2, body->axis[2], susp_cr.origin);
		}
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
		whlAngles[PITCH] = -M_180_PI * atan2(8.2 - cg.snap->ps.legsAnim / 10.0f, -DotProduct(delta, body->axis[1]));
		AnglesToAxis(whlAngles, susp_fr.axis);
		CG_PositionRotatedEntityOnTag( &susp_fr, body, body->hModel, "tag_suspfr" );
		
		trap_R_AddRefEntityToScene( &susp_fr );
	}

	if (CG_TagExists(body->hModel, "tag_suspfl")){
		susp_fl.hModel      = trap_R_RegisterModel("models/players/reaper/suspf.md3");
		susp_fl.customShader = trap_R_RegisterShader("models/players/reaper/parts_blue.tga");
		susp_fl.shadowPlane = body->shadowPlane;
		susp_fl.renderfx    = body->renderfx;

		CG_GetTagPosition(body, body->hModel, "tag_suspfl", susp_fl.origin);
		VectorSubtract(wheel_fl.origin, susp_fl.origin, delta);

		VectorClear(whlAngles);
		whlAngles[PITCH] = M_180_PI * atan2(8.2 - cg.snap->ps.legsTimer / 10.0f, DotProduct(delta, body->axis[1]));
		AnglesToAxis(whlAngles, susp_fl.axis);
		CG_PositionRotatedEntityOnTag( &susp_fl, body, body->hModel, "tag_suspfl" );
		
		trap_R_AddRefEntityToScene( &susp_fl );
	}
*/
	cent2->teleportFlag = 0;
// END
}
// END

/*
=================
CG_LightVerts
=================
*/
int CG_LightVerts( vec3_t normal, int numVerts, polyVert_t *verts )
{
	int				i, j;
	float			incoming;
	vec3_t			ambientLight;
	vec3_t			lightDir;
	vec3_t			directedLight;

	trap_R_LightForPoint( verts[0].xyz, ambientLight, directedLight, lightDir );

	for (i = 0; i < numVerts; i++) {
		incoming = DotProduct (normal, lightDir);
		if ( incoming <= 0 ) {
			verts[i].modulate[0] = ambientLight[0];
			verts[i].modulate[1] = ambientLight[1];
			verts[i].modulate[2] = ambientLight[2];
			verts[i].modulate[3] = 255;
			continue;
		} 
		j = ( ambientLight[0] + incoming * directedLight[0] );
		if ( j > 255 ) {
			j = 255;
		}
		verts[i].modulate[0] = j;

		j = ( ambientLight[1] + incoming * directedLight[1] );
		if ( j > 255 ) {
			j = 255;
		}
		verts[i].modulate[1] = j;

		j = ( ambientLight[2] + incoming * directedLight[2] );
		if ( j > 255 ) {
			j = 255;
		}
		verts[i].modulate[2] = j;

		verts[i].modulate[3] = 255;
	}
	return qtrue;
}

/*
===============
CG_Player
===============
*/
// Q3Rally: reach (units) and full cone angle (degrees) of the rear lights
#define TAILLIGHT_RADIUS		420.0f
#define TAILLIGHT_CONE			150.0f
#define BRAKELIGHT_RADIUS		640.0f
#define BRAKELIGHT_CONE			140.0f
#define REVERSELIGHT_RADIUS		760.0f
#define REVERSELIGHT_CONE		110.0f

/*
===============
CG_LightTagCenter

Q3Rally: average position of the light tags <prefix>1..<count> on the car
body (e.g. tag_blite1..3), qfalse if the model has none of them.
===============
*/
static qboolean CG_LightTagCenter( clientInfo_t *ci, const refEntity_t *body, const char *prefix, int count, vec3_t out ) {
	refEntity_t	tag;
	char		tagname[32];
	int			i, num = 0;

	VectorClear( out );
	for ( i = 0; i < count; i++ ) {
		Com_sprintf( tagname, sizeof(tagname), "%s%d", prefix, i + 1 );
		if ( !CG_TagExists( ci->bodyModel, tagname ) ) {
			continue;
		}
		memset( &tag, 0, sizeof(tag) );
		CG_PositionEntityOnTag( &tag, body, ci->bodyModel, tagname );
		VectorAdd( out, tag.origin, out );
		num++;
	}
	if ( !num ) {
		return qfalse;
	}
	VectorScale( out, 1.0f / num, out );
	return qtrue;
}

/*
===============
CG_RearLight

Q3Rally: one wide spot light from just behind the given rear light tags,
backwards and slightly down onto the road (renderer: no shadow map, those
are kept for the headlights).
===============
*/
static void CG_RearLight( clientInfo_t *ci, const refEntity_t *body, const char *prefix, int count,
						  float radius, float coneAngle, float r, float g, float b ) {
	vec3_t	org, dir;

	if ( !CG_LightTagCenter( ci, body, prefix, count, org ) ) {
		return;
	}
	VectorScale( body->axis[0], -1.0f, dir );
	VectorMA( org, 8.0f, dir, org );
	VectorMA( dir, -0.45f, body->axis[2], dir );
	VectorNormalize( dir );
	trap_R_AddSpotLightToScene( org, dir, radius, coneAngle, r, g, b, SPOTLIGHT_NOSHADOW );
}

void CG_Player( centity_t *cent ) {
	clientInfo_t	*ci;
// SKWID( replaced player with car )
	refEntity_t		body;
/*
	refEntity_t		legs;
	refEntity_t		torso;
*/
	refEntity_t		head;
	refEntity_t		plate;
	refEntity_t		turbo;
	refEntity_t		headlight;
	refEntity_t		backlight;
	refEntity_t		brakelight;
	refEntity_t		reverselight;
	refEntity_t		emergencylight;
// END
// Q3Rally Code Start
	centity_t		*other;
	char			filename[MAX_QPATH];
	vec3_t			angles;
	float			wheelAngle;
	int				i;
// END
	int				clientNum;
	int				renderfx;
	qboolean		shadow;
	float			shadowPlane;
#ifdef MISSIONPACK
	refEntity_t		skull;
	refEntity_t		powerup;
	int				t;
	float			c;
	float			angle;
// Q3Rally Code Start
//	vec3_t			dir;
#endif
	vec3_t			dir;
// END
	if ( cgs.gametype == GT_ELIMINATION &&
	     ( cent->eliminationOut || ( cent->currentState.eFlags & EF_NODRAW ) ) ) {
		return;
	}

	// the client number is stored in clientNum.  It can't be derived
	// from the entity number, because a single client may have
	// multiple corpses on the level using the same clientinfo
	clientNum = cent->currentState.clientNum;
	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) {
		CG_Error( "Bad clientNum on player entity");
	}
	ci = &cgs.clientinfo[ clientNum ];

	// it is possible to see corpses from disconnected players that may
	// not have valid clientinfo
	if ( !ci->infoValid ) {
		return;
	}

	// get the player model information
	renderfx = 0;
	if ( cent->currentState.number == cg.snap->ps.clientNum) {
		if (!cg.renderingThirdPerson) {
			renderfx = RF_THIRD_PERSON;			// only draw in mirrors
		} else {
			if (cg_cameraMode.integer) {
				return;
			}
		}
	}


// SKWID( replaced player with car )
	memset( &body, 0, sizeof(body) );
/*
	memset( &legs, 0, sizeof(legs) );
	memset( &torso, 0, sizeof(torso) );
*/
	memset( &head, 0, sizeof(head) );
	memset( &plate, 0, sizeof(plate) );
	memset( &headlight, 0, sizeof(headlight) );
        memset( &backlight, 0, sizeof(backlight) );
	memset( &brakelight, 0, sizeof(brakelight) );
	memset( &reverselight, 0, sizeof(reverselight) );
	memset( &emergencylight, 0, sizeof(emergencylight) );
	memset( &turbo, 0, sizeof(turbo) );
// END

// SKWID( removed animation )
/*
	// get the rotation information
	CG_PlayerAngles( cent, legs.axis, torso.axis, head.axis );
	
	// get the animation state (after rotation, to allow feet shuffle)
	CG_PlayerAnimation( cent, &legs.oldframe, &legs.frame, &legs.backlerp,
		 &torso.oldframe, &torso.frame, &torso.backlerp );
*/
// END

	// add the talk baloon or disconnect icon
	CG_PlayerSprites( cent );

	// add the shadow
	shadow = CG_PlayerShadow( cent, &shadowPlane );

	// add a water splash if partially in and out of water
	CG_PlayerSplash( cent );

	if ( cg_shadows.integer == 3 && shadow ) {
		renderfx |= RF_SHADOW_PLANE;
	}
	renderfx |= RF_LIGHTING_ORIGIN;			// use the same origin for all
#ifdef MISSIONPACK
	if( cgs.gametype == GT_HARVESTER ) {
		CG_PlayerTokens( cent, renderfx );
	}
#endif

// SKWID( replaced player with car )
	body.hModel = ci->bodyModel;
	if( !body.hModel)
		return;
	body.customSkin = ci->bodySkin;

// Q3Rally Code Start
//	if ( cg_entities[clientNum].finishRaceTime ) {
//		body.customShader = cgs.media.ghostCarShader;
//	}
// END

	VectorCopy( cent->lerpOrigin, body.origin );
	VectorCopy( cent->lerpOrigin, body.lightingOrigin );
	body.shadowPlane = shadowPlane;
	body.renderfx = renderfx;
	VectorCopy( body.origin, body.oldorigin );

// Q3Rally Code Start
	// UPDATE - need to use lerpAngles?
	VectorCopy( cent->lerpAngles, angles);
	if (ci->oppositeRoll)
		angles[ROLL] *= -1.0f;
	AnglesToAxis( angles, body.axis );

	// Q3Rally: dirt, wet and snow on the car
	if ( cent == &cg_entities[clientNum] || cent == &cg.predictedPlayerEntity ) {
		CG_CarDirtUpdate( &cg_entities[clientNum], cent );
	}
	CG_CarDirtApply( &cg_entities[clientNum], &body, qfalse );
	CG_CarDamageApply( cent, &body, CG_CarDamage( cent ) );

//	if (cg_entities[clientNum].finishRaceTime)
//		trap_R_AddRefEntityToScene( &body );
//	else
		CG_AddRefEntityWithPowerups( &body, &cent->currentState, ci->team );


	// engine sounds: see CG_EngineSoundFrame

	if (ci->controlMode == CT_MOUSE){
		wheelAngle = WheelAngle(cent->currentState.apos.trBase[YAW], cent->currentState.angles2[YAW]);
	}
	else {
		wheelAngle = cent->currentState.angles2[YAW];
	}

	// add the car wheels
//	CG_AddWheels(cent, &body, wheelAngle);
	// use this so proper angles are used when dead
	if( cent->currentState.clientNum == cg.snap->ps.clientNum && !( cent->currentState.eFlags & EF_REPLAY ) )
		CG_AddWheels( cent, &body, cg_entities[cent->currentState.clientNum].steeringAngle );
	else
		CG_AddWheels( cent, &body, wheelAngle );

	CG_PlayerEngineSmoke(cent, &body);
// END

// Q3Rally Code Start
#if 0
	//
	// add the legs
	//
	legs.hModel = ci->legsModel;
	legs.customSkin = ci->legsSkin;

	VectorCopy( cent->lerpOrigin, legs.origin );

	VectorCopy( cent->lerpOrigin, legs.lightingOrigin );
	legs.shadowPlane = shadowPlane;
	legs.renderfx = renderfx;
	VectorCopy (legs.origin, legs.oldorigin);	// don't positionally lerp at all

	CG_AddRefEntityWithPowerups( &legs, &cent->currentState, ci->team );

	// if the model failed, allow the default nullmodel to be displayed
	if (!legs.hModel) {
		return;
	}

	//
	// add the torso
	//
	torso.hModel = ci->torsoModel;
	if (!torso.hModel) {
		return;
	}

	torso.customSkin = ci->torsoSkin;

	VectorCopy( cent->lerpOrigin, torso.lightingOrigin );

	CG_PositionRotatedEntityOnTag( &torso, &legs, ci->legsModel, "tag_torso");

	torso.shadowPlane = shadowPlane;
	torso.renderfx = renderfx;

	CG_AddRefEntityWithPowerups( &torso, &cent->currentState, ci->team );

#ifdef MISSIONPACK
	if ( cent->currentState.eFlags & EF_KAMIKAZE ) {

		memset( &skull, 0, sizeof(skull) );

		VectorCopy( cent->lerpOrigin, skull.lightingOrigin );
		skull.shadowPlane = shadowPlane;
		skull.renderfx = renderfx;

		if ( cent->currentState.eFlags & EF_DEAD ) {
			// one skull bobbing above the dead body
			angle = ((cg.time / 7) & 255) * (M_PI * 2) / 255;
			if (angle > M_PI * 2)
				angle -= (float)M_PI * 2;
			dir[0] = sin(angle) * 20;
			dir[1] = cos(angle) * 20;
			angle = ((cg.time / 4) & 255) * (M_PI * 2) / 255;
			dir[2] = 15 + sin(angle) * 8;
			VectorAdd(torso.origin, dir, skull.origin);
			
			dir[2] = 0;
			VectorCopy(dir, skull.axis[1]);
			VectorNormalize(skull.axis[1]);
			VectorSet(skull.axis[2], 0, 0, 1);
			CrossProduct(skull.axis[1], skull.axis[2], skull.axis[0]);

			skull.hModel = cgs.media.kamikazeHeadModel;
			trap_R_AddRefEntityToScene( &skull );
			skull.hModel = cgs.media.kamikazeHeadTrail;
			trap_R_AddRefEntityToScene( &skull );
		}
		else {
			// three skulls spinning around the player
			angle = ((cg.time / 4) & 255) * (M_PI * 2) / 255;
			dir[0] = cos(angle) * 20;
			dir[1] = sin(angle) * 20;
			dir[2] = cos(angle) * 20;
			VectorAdd(torso.origin, dir, skull.origin);

			angles[0] = sin(angle) * 30;
			angles[1] = (angle * 180 / M_PI) + 90;
			if (angles[1] > 360)
				angles[1] -= 360;
			angles[2] = 0;
			AnglesToAxis( angles, skull.axis );

			/*
			dir[2] = 0;
			VectorInverse(dir);
			VectorCopy(dir, skull.axis[1]);
			VectorNormalize(skull.axis[1]);
			VectorSet(skull.axis[2], 0, 0, 1);
			CrossProduct(skull.axis[1], skull.axis[2], skull.axis[0]);
			*/

			skull.hModel = cgs.media.kamikazeHeadModel;
			trap_R_AddRefEntityToScene( &skull );
			// flip the trail because this skull is spinning in the other direction
			VectorInverse(skull.axis[1]);
			skull.hModel = cgs.media.kamikazeHeadTrail;
			trap_R_AddRefEntityToScene( &skull );

			angle = ((cg.time / 4) & 255) * (M_PI * 2) / 255 + M_PI;
			if (angle > M_PI * 2)
				angle -= (float)M_PI * 2;
			dir[0] = sin(angle) * 20;
			dir[1] = cos(angle) * 20;
			dir[2] = cos(angle) * 20;
			VectorAdd(torso.origin, dir, skull.origin);

			angles[0] = cos(angle - 0.5 * M_PI) * 30;
			angles[1] = 360 - (angle * 180 / M_PI);
			if (angles[1] > 360)
				angles[1] -= 360;
			angles[2] = 0;
			AnglesToAxis( angles, skull.axis );

			/*
			dir[2] = 0;
			VectorCopy(dir, skull.axis[1]);
			VectorNormalize(skull.axis[1]);
			VectorSet(skull.axis[2], 0, 0, 1);
			CrossProduct(skull.axis[1], skull.axis[2], skull.axis[0]);
			*/

			skull.hModel = cgs.media.kamikazeHeadModel;
			trap_R_AddRefEntityToScene( &skull );
			skull.hModel = cgs.media.kamikazeHeadTrail;
			trap_R_AddRefEntityToScene( &skull );

			angle = ((cg.time / 3) & 255) * (M_PI * 2) / 255 + 0.5 * M_PI;
			if (angle > M_PI * 2)
				angle -= (float)M_PI * 2;
			dir[0] = sin(angle) * 20;
			dir[1] = cos(angle) * 20;
			dir[2] = 0;
			VectorAdd(torso.origin, dir, skull.origin);
			
			VectorCopy(dir, skull.axis[1]);
			VectorNormalize(skull.axis[1]);
			VectorSet(skull.axis[2], 0, 0, 1);
			CrossProduct(skull.axis[1], skull.axis[2], skull.axis[0]);

			skull.hModel = cgs.media.kamikazeHeadModel;
			trap_R_AddRefEntityToScene( &skull );
			skull.hModel = cgs.media.kamikazeHeadTrail;
			trap_R_AddRefEntityToScene( &skull );
		}
	}

	if ( cent->currentState.powerups & ( 1 << PW_GUARD ) ) {
		memcpy(&powerup, &torso, sizeof(torso));
		powerup.hModel = cgs.media.guardPowerupModel;
		powerup.frame = 0;
		powerup.oldframe = 0;
		powerup.customSkin = 0;
		trap_R_AddRefEntityToScene( &powerup );
	}
	if ( cent->currentState.powerups & ( 1 << PW_SCOUT ) ) {
		memcpy(&powerup, &torso, sizeof(torso));
		powerup.hModel = cgs.media.scoutPowerupModel;
		powerup.frame = 0;
		powerup.oldframe = 0;
		powerup.customSkin = 0;
		trap_R_AddRefEntityToScene( &powerup );
	}
	if ( cent->currentState.powerups & ( 1 << PW_DOUBLER ) ) {
		memcpy(&powerup, &torso, sizeof(torso));
		powerup.hModel = cgs.media.doublerPowerupModel;
		powerup.frame = 0;
		powerup.oldframe = 0;
		powerup.customSkin = 0;
		trap_R_AddRefEntityToScene( &powerup );
	}
	if ( cent->currentState.powerups & ( 1 << PW_AMMOREGEN ) ) {
		memcpy(&powerup, &torso, sizeof(torso));
		powerup.hModel = cgs.media.ammoRegenPowerupModel;
		powerup.frame = 0;
		powerup.oldframe = 0;
		powerup.customSkin = 0;
		trap_R_AddRefEntityToScene( &powerup );
	}
	if ( cent->currentState.powerups & ( 1 << PW_INVULNERABILITY ) ) {
		if ( !ci->invulnerabilityStartTime ) {
			ci->invulnerabilityStartTime = cg.time;
		}
		ci->invulnerabilityStopTime = cg.time;
	}
	else {
		ci->invulnerabilityStartTime = 0;
	}
	if ( (cent->currentState.powerups & ( 1 << PW_INVULNERABILITY ) ) ||
		cg.time - ci->invulnerabilityStopTime < 250 ) {

		memcpy(&powerup, &torso, sizeof(torso));
		powerup.hModel = cgs.media.invulnerabilityPowerupModel;
		powerup.frame = 0;
		powerup.oldframe = 0;
		powerup.customSkin = 0;
		// always draw
		powerup.renderfx &= ~RF_THIRD_PERSON;
		VectorCopy(cent->lerpOrigin, powerup.origin);

		if ( cg.time - ci->invulnerabilityStartTime < 250 ) {
			c = (float) (cg.time - ci->invulnerabilityStartTime) / 250;
		}
		else if (cg.time - ci->invulnerabilityStopTime < 250 ) {
			c = (float) (250 - (cg.time - ci->invulnerabilityStopTime)) / 250;
		}
		else {
			c = 1;
		}
		VectorSet( powerup.axis[0], c, 0, 0 );
		VectorSet( powerup.axis[1], 0, c, 0 );
		VectorSet( powerup.axis[2], 0, 0, c );
		trap_R_AddRefEntityToScene( &powerup );
	}

	t = cg.time - ci->medkitUsageTime;
	if ( ci->medkitUsageTime && t < 500 ) {
		memcpy(&powerup, &torso, sizeof(torso));
		powerup.hModel = cgs.media.medkitUsageModel;
		powerup.frame = 0;
		powerup.oldframe = 0;
		powerup.customSkin = 0;
		// always draw
		powerup.renderfx &= ~RF_THIRD_PERSON;
		VectorClear(angles);
		AnglesToAxis(angles, powerup.axis);
		VectorCopy(cent->lerpOrigin, powerup.origin);
		powerup.origin[2] += -24 + (float) t * 80 / 500;
		if ( t > 400 ) {
			c = (float) (t - 1000) * 0xff / 100;
			powerup.shaderRGBA[0] = 0xff - c;
			powerup.shaderRGBA[1] = 0xff - c;
			powerup.shaderRGBA[2] = 0xff - c;
			powerup.shaderRGBA[3] = 0xff - c;
		}
		else {
			powerup.shaderRGBA[0] = 0xff;
			powerup.shaderRGBA[1] = 0xff;
			powerup.shaderRGBA[2] = 0xff;
			powerup.shaderRGBA[3] = 0xff;
		}
		trap_R_AddRefEntityToScene( &powerup );
	}
#endif // MISSIONPACK
#endif // Q3Rally

// STONELANCE( add head support )
/*
	//
	// add the head
	//
	head.hModel = ci->headModel;
	if (!head.hModel) {
		return;
	}
	head.customSkin = ci->headSkin;

	VectorCopy( cent->lerpOrigin, head.lightingOrigin );

	CG_PositionRotatedEntityOnTag( &head, &torso, ci->torsoModel, "tag_head");

	head.shadowPlane = shadowPlane;
	head.renderfx = renderfx;

	CG_AddRefEntityWithPowerups( &head, &cent->currentState, ci->team );
*/

	//
	// add the head
	//
	if ( CG_TagExists(ci->bodyModel, "tag_head") ){
		head.hModel = ci->headModel;
		if (!head.hModel) {
			return;
		}
		head.customSkin = ci->headSkin;

		VectorCopy( cent->currentState.angles2, angles );
		if (ci->controlMode == CT_MOUSE){
			angles[YAW] = Com_Clamp(-45, 45, AngleNormalize180(cent->currentState.apos.trBase[YAW] - angles[YAW]));
		}
		AnglesToAxis(angles, head.axis);

//		if ( cg_entities[clientNum].finishRaceTime ) {
//			head.customShader = cgs.media.ghostCarShader;
//		}

		VectorCopy( cent->lerpOrigin, head.lightingOrigin );
		CG_PositionRotatedEntityOnTag( &head, &body, ci->bodyModel, "tag_head");
		head.shadowPlane = shadowPlane;
		head.renderfx = renderfx;

		// check for head tag, if no tag the length of delta should be 0
//		if (cg_entities[clientNum].finishRaceTime)
//			trap_R_AddRefEntityToScene( &head );
//		else
			CG_AddRefEntityWithPowerups( &head, &cent->currentState, ci->team );
	}

	//
	// add the license plate
	//
	if (!(cent->currentState.powerups & ( 1 << PW_INVIS )) && CG_TagExists(ci->bodyModel, "tag_plate")){
		plate.frame = 0;
		plate.hModel = ci->plateModel;
		if (!plate.hModel) {
			return;
		}

		plate.customShader = ci->plateShader;

		VectorCopy( cent->lerpOrigin, plate.lightingOrigin );
		CG_PositionEntityOnTag( &plate, &body, ci->bodyModel, "tag_plate");
		plate.shadowPlane = shadowPlane;
		plate.renderfx = renderfx;

/*
		plate.radius = 20;
		plate.shaderRGBA[0] = 255;
		plate.shaderRGBA[1] = 255;
		plate.shaderRGBA[2] = 255;
		plate.shaderRGBA[3] = 255;
		plate.shaderTime = cg.time / 1000.0f;
*/
		trap_R_AddRefEntityToScene( &plate );
	}

/* Add the headlights: a glow model on each tag_hlite tag and one spot light
   per car from the middle of them along the car's forward axis (Q3Rally:
   the OpenGL2 renderer lights the road in a cone with the surface colours
   and shadows; OpenGL1 and r_headlights 0 draw it as point lights) */
if ( (cent->currentState.eFlags & EF_HEADLIGHTS) &&
     !(cent->currentState.powerups & (1 << PW_INVIS)) ) {

    vec3_t fwd, center, lightDir;
    int    i, numLights = 0;

    headlight.hModel = cgs.media.headLightGlow;
    if ( !headlight.hModel ) {
        goto skip_headlights;
    }

    VectorCopy( cent->lerpOrigin, headlight.lightingOrigin );
    headlight.shadowPlane = shadowPlane;
    headlight.renderfx    = renderfx;

    /* body.axis was built earlier from the car angles via AnglesToAxis, so axis[0] is forward */
    VectorCopy( body.axis[0], fwd );
    VectorClear( center );

    for ( i = 0; i < 4; i++ ) {
        char   tagname[32];

        Com_sprintf( tagname, sizeof(tagname), "tag_hlite%d", i + 1 );
        if ( !CG_TagExists( ci->bodyModel, tagname ) ) {
            continue;
        }

        /* Position the glow model on the tag (we ignore the tag's local forward axis for the beam) */
        CG_PositionEntityOnTag( &headlight, &body, ci->bodyModel, tagname );
        VectorAdd( center, headlight.origin, center );
        numLights++;

        /* Render the headlight glow model itself at the tag */
        trap_R_AddRefEntityToScene( &headlight );
    }

    if ( numLights ) {
        VectorScale( center, 1.0f / numLights, center );
        /* start a bit ahead of the bumper (the car itself is not lit or
           shadowed by its own lights), aim slightly down at the road */
        VectorMA( center, 12.0f, fwd, center );
        VectorMA( fwd, -0.10f, body.axis[2], lightDir );
        VectorNormalize( lightDir );
        trap_R_AddSpotLightToScene( center, lightDir, 1600.0f, 64.0f, 1.0f, 0.95f, 0.85f, 0 );
    }
}
skip_headlights:;

/* Ruecklichter — dim red glow whenever headlights are on, and a weak red
   spot light onto the road behind the car (the brake light spot replaces it
   while braking) */
if ( (cent->currentState.eFlags & EF_HEADLIGHTS) &&
     !(cent->currentState.powerups & (1 << PW_INVIS)) ) {
    int i;
    backlight.hModel = cgs.media.brakeLightGlow;
    if ( backlight.hModel ) {
        VectorCopy( cent->lerpOrigin, backlight.lightingOrigin );
        backlight.shadowPlane = shadowPlane;
        backlight.renderfx    = renderfx;
        for ( i = 0; i < 3; i++ ) {
            char   tagname[32];
            Com_sprintf( tagname, sizeof(tagname), "tag_blite%d", i + 1 );
            if ( !CG_TagExists( ci->bodyModel, tagname ) ) continue;
            CG_PositionEntityOnTag( &backlight, &body, ci->bodyModel, tagname );
            trap_R_AddRefEntityToScene( &backlight );
        }
    }
    if ( !(CG_CarStateEntity( cent )->currentState.eFlags & EF_BRAKE) ) {
        CG_RearLight( ci, &body, "tag_blite", 3, TAILLIGHT_RADIUS, TAILLIGHT_CONE, 0.15f, 0.0f, 0.0f );
    }
}

	//
	// add the red and blue lights for emergency vehicles
	//
        if (cent->currentState.eFlags & EF_HEADLIGHTS &&
                !(cent->currentState.powerups & ( 1 << PW_INVIS ))) {

		VectorCopy( cent->lerpOrigin, emergencylight.lightingOrigin );
		emergencylight.shadowPlane = shadowPlane;
		emergencylight.renderfx = renderfx;

		// red
		if ( CG_TagExists(ci->bodyModel, "tag_redlight") ){
			emergencylight.hModel = trap_R_RegisterModel( "gfx/flares/red_lite.md3" );
			if (!emergencylight.hModel) {
				goto skip_redlight;
			}

			CG_PositionEntityOnTag( &emergencylight, &body, ci->bodyModel, "tag_redlight");
			trap_R_AddRefEntityToScene( &emergencylight );
skip_redlight:;
		}

		// blue
		if ( CG_TagExists(ci->bodyModel, "tag_bluelight") ){
			emergencylight.hModel = trap_R_RegisterModel( "gfx/flares/blue_lite.md3" );
			if (!emergencylight.hModel) {
				goto skip_bluelight;
			}

			CG_PositionEntityOnTag( &emergencylight, &body, ci->bodyModel, "tag_bluelight");
			trap_R_AddRefEntityToScene( &emergencylight );
skip_bluelight:;
		}

		// yellow
		if ( CG_TagExists(ci->bodyModel, "tag_yellowlight") ) {
			emergencylight.hModel = trap_R_RegisterModel( "gfx/flares/yellow_lite.md3" );
			if (!emergencylight.hModel) {
				goto skip_yellowlight;
			}

			CG_PositionEntityOnTag( &emergencylight, &body, ci->bodyModel, "tag_yellowlight");
			trap_R_AddRefEntityToScene( &emergencylight );
skip_yellowlight:;
		}
	}

	//
	// add the brakelights
	//
	if ((CG_CarStateEntity( cent )->currentState.eFlags & EF_BRAKE) &&
		!(cent->currentState.powerups & ( 1 << PW_INVIS ))){
		brakelight.hModel = cgs.media.brakeLightGlow;
		if (!brakelight.hModel) {
			goto skip_brakelights;
		}

		VectorCopy( cent->lerpOrigin, brakelight.lightingOrigin );
		brakelight.shadowPlane = shadowPlane;
		brakelight.renderfx = renderfx;

		for (i = 0; i < 3; i++){
			Com_sprintf(filename, sizeof(filename), "tag_blite%d", i+1);
			if (!CG_TagExists(ci->bodyModel, filename)) continue;

			CG_PositionEntityOnTag( &brakelight, &body, ci->bodyModel, filename);
			trap_R_AddRefEntityToScene( &brakelight );
		}
		/* red spot light onto the road behind the vehicle */
		CG_RearLight( ci, &body, "tag_blite", 3, BRAKELIGHT_RADIUS, BRAKELIGHT_CONE, 0.60f, 0.02f, 0.0f );
	}
skip_brakelights:;

	//
	// add the reverselights
	//
	if ((CG_CarStateEntity( cent )->currentState.eFlags & EF_REVERSE) &&
		VectorLength(cent->currentState.pos.trDelta) > 10.0f && 
		!(cent->currentState.powerups & ( 1 << PW_INVIS ))){
		reverselight.hModel = cgs.media.reverseLightGlow;
		if (!reverselight.hModel) {
			goto skip_reverselights;
		}

		VectorCopy( cent->lerpOrigin, reverselight.lightingOrigin );
		reverselight.shadowPlane = shadowPlane;
		reverselight.renderfx = renderfx;

		for (i = 0; i < 2; i++){
			Com_sprintf(filename, sizeof(filename), "tag_rlite%d", i+1);
			if (!CG_TagExists(ci->bodyModel, filename)) continue;

			CG_PositionEntityOnTag( &reverselight, &body, ci->bodyModel, filename);
			trap_R_AddRefEntityToScene( &reverselight );
		}
		/* white spot light onto the road behind the vehicle */
		CG_RearLight( ci, &body, "tag_rlite", 2, REVERSELIGHT_RADIUS, REVERSELIGHT_CONE, 0.40f, 0.40f, 0.37f );
	}
skip_reverselights:;


	// Q3Rally: no rocket flame on tag_turbo any more while burning NOS, the
	// renderer blurs the view of the car's driver more strongly instead
	// (RDF_NOS, r_motionBlurNos)

	// floating arrow to checkpoint
	if (cgs.gametype != GT_DRAG && cg_checkpointArrowMode.integer == 2 && cent->currentState.clientNum == cg.snap->ps.clientNum){
		for (i = 0; i < MAX_GENTITIES; i++) {
			other = &cg_entities[i];
			if (other->currentState.eType != ET_CHECKPOINT) continue;
			if (other->currentState.weapon != cg.snap->ps.stats[STAT_NEXT_CHECKPOINT]) continue;

			break;
		}

		if (i != MAX_GENTITIES){
			turbo.hModel = cgs.media.checkpointArrow;
			if (!turbo.hModel) {
				return;
			}

			VectorSubtract(other->currentState.origin, cent->lerpOrigin, dir);

			VectorClear(angles);
			angles[YAW] = vectoyaw(dir);
			AnglesToAxis(angles, turbo.axis);

			VectorScale(turbo.axis[0], 0.5f, turbo.axis[0]);
			VectorScale(turbo.axis[1], 0.5f, turbo.axis[1]);
			turbo.nonNormalizedAxes = qtrue;

			VectorMA( cent->lerpOrigin, 24, turbo.axis[2], turbo.origin );
			VectorCopy( cent->lerpOrigin, turbo.lightingOrigin );
			turbo.shadowPlane = shadowPlane;
			turbo.renderfx = renderfx;

			trap_R_AddRefEntityToScene( &turbo );
		}
	}
    
 
        if ( cg_enableDust.integer ) {
                CG_DustTrail( cent );
        }
        if ( cg_enableSnow.integer ) {
                CG_SnowTrail( cent );
        }
        if ( cg_enableSand.integer ) {
                CG_SandTrail( cent );
        }
// END

	//
	// add the gun / barrel / flash
	//
// Q3Rally Code Start
//	CG_AddPlayerWeapon( &torso, NULL, cent, ci->team );
	CG_AddPlayerWeapon( &body, NULL, cent, ci->team );
// END

	// add powerups floating behind the player
// Q3Rally Code Start
//	CG_PlayerPowerups( cent, &torso );
	CG_PlayerPowerups( cent, &body );
// END
}


//=====================================================================

/*
===============
CG_ResetPlayerEntity

A player just came into view or teleported, so reset all animation info
===============
*/
void CG_ResetPlayerEntity( centity_t *cent ) {
	cent->errorTime = -99999;		// guarantee no error decay added
	cent->extrapolated = qfalse;	
	cent->engineSoundFrac = 0.0f;
	cent->engineLoad = 0.0f;
	cent->engineSoundInitialized = qfalse;

// SKWID( removed functions )
//	CG_ClearLerpFrame( &cgs.clientinfo[ cent->currentState.clientNum ], &cent->pe.legs, cent->currentState.legsAnim );
//	CG_ClearLerpFrame( &cgs.clientinfo[ cent->currentState.clientNum ], &cent->pe.torso, cent->currentState.torsoAnim );
// END

	BG_EvaluateTrajectory( &cent->currentState.pos, cg.time, cent->lerpOrigin );
	BG_EvaluateTrajectory( &cent->currentState.apos, cg.time, cent->lerpAngles );

	VectorCopy( cent->lerpOrigin, cent->rawOrigin );
	VectorCopy( cent->lerpAngles, cent->rawAngles );

// SKWID( replace player with car )
	memset( &cent->pe.body, 0, sizeof( cent->pe.body ) );
	cent->pe.body.yawAngle		= cent->rawAngles[YAW];
	cent->pe.body.yawing		= qfalse;
	cent->pe.body.pitchAngle	= cent->rawAngles[PITCH];
	cent->pe.body.pitching		= qfalse;

/*
	memset( &cent->pe.legs, 0, sizeof( cent->pe.legs ) );
	cent->pe.legs.yawAngle = cent->rawAngles[YAW];
	cent->pe.legs.yawing = qfalse;
	cent->pe.legs.pitchAngle = 0;
	cent->pe.legs.pitching = qfalse;

	memset( &cent->pe.torso, 0, sizeof( cent->pe.torso ) );
	cent->pe.torso.yawAngle = cent->rawAngles[YAW];
	cent->pe.torso.yawing = qfalse;
	cent->pe.torso.pitchAngle = cent->rawAngles[PITCH];
	cent->pe.torso.pitching = qfalse;

	if ( cg_debugPosition.integer ) {
		CG_Printf("%i ResetPlayerEntity yaw=%f\n", cent->currentState.number, cent->pe.torso.yawAngle );
	}
*/
// END
}

/*
===============
CG_DrawShowroomCar

A driver's car alone in a window of the screen (pixels), turning slowly:
body with its paint, the four wheels on their tags (the 3D tyre and rim
like on the track, CG_AddCarWheel), the plate. The end screen's podium.
===============
*/
static void CG_ShowroomWheel( refEntity_t *body, const cgShowroomCar_t *ci, char *tag, float roll, int caliper ) {
	refEntity_t wheel, parts[RALLY_WHEEL_PARTS];
	vec3_t angles;
	int i, n;
	if ( !ci->wheel || !CG_TagExists( body->hModel, tag ) ) return;
	memset( &wheel, 0, sizeof( wheel ) );
	wheel.hModel = ci->wheel;
	wheel.customSkin = CG_TagExists( ci->wheel, "tag_polygonwheel" ) ? 0 : ci->wheelSkin;
	VectorSet( angles, 0.0f, 0.0f, roll );
	AnglesToAxis( angles, wheel.axis );
	CG_PositionRotatedEntityOnTag( &wheel, body, body->hModel, tag );
	VectorCopy( body->lightingOrigin, wheel.lightingOrigin );
	wheel.renderfx = body->renderfx;
	n = ci->wheel3d.base ? Rally_WheelEntities( &ci->wheel3d, &wheel, ci->wheelMins, ci->wheelMaxs, roll, 0.0f,
		body->axis[0], caliper, parts ) : 0;
	if ( !n ) {
		trap_R_AddRefEntityToScene( &wheel );
		return;
	}
	for ( i = 0; i < n; i++ ) {
		parts[i].renderfx = body->renderfx;
		VectorCopy( body->lightingOrigin, parts[i].lightingOrigin );
		trap_R_AddRefEntityToScene( &parts[i] );
	}
}

void CG_DrawShowroomModel( float x, float y, float w, float h, const cgShowroomCar_t *ci, float yaw ) {
	refdef_t refdef;
	refEntity_t body, plate;
	vec3_t mins, maxs, centre, angles, viewAngles, forward;
	float radius, dist, fovX = 26.0f;

	if ( !ci || !ci->body || w < 2.0f || h < 2.0f ) return;

	memset( &refdef, 0, sizeof( refdef ) );
	refdef.rdflags = RDF_NOWORLDMODEL;
	refdef.x = x;
	refdef.y = y;
	refdef.width = w;
	refdef.height = h;
	refdef.fov_x = fovX;
	refdef.fov_y = atan2( tan( fovX * M_PI / 360.0f ) * h / w, 1.0f ) * 360.0f / M_PI;	/* the VM has atan2, not atan */
	refdef.time = cg.time;
	/* a little from above */
	VectorSet( viewAngles, 12.0f, 0.0f, 0.0f );
	AnglesToAxis( viewAngles, refdef.viewaxis );
	VectorClear( refdef.vieworg );

	/* the car's middle where the camera looks, far enough to fit */
	trap_R_ModelBounds( ci->body, mins, maxs );
	VectorAdd( mins, maxs, centre );
	VectorScale( centre, 0.5f, centre );
	radius = 0.5f * sqrt( ( maxs[0] - mins[0] ) * ( maxs[0] - mins[0] ) + ( maxs[1] - mins[1] ) * ( maxs[1] - mins[1] ) );
	if ( radius < 16.0f ) radius = 16.0f;
	/* far enough that the body fits at every angle: across (the plan's
	 * diagonal, the near corners a little larger) and up (its height and
	 * the roof seen 12 degrees from above); a low window wants more room */
	dist = radius / tan( fovX * M_PI / 360.0f ) * 1.04f;
	{
		float up = 0.5f * ( ( maxs[2] - mins[2] ) + 0.42f * radius ) / tan( refdef.fov_y * M_PI / 360.0f ) * 1.15f;
		if ( up > dist ) dist = up;
	}
	AngleVectors( viewAngles, forward, NULL, NULL );

	memset( &body, 0, sizeof( body ) );
	body.hModel = ci->body;
	body.customSkin = ci->bodySkin;
	body.renderfx = RF_NOSHADOW | RF_LIGHTING_ORIGIN;
	VectorSet( angles, 0.0f, yaw, 0.0f );
	AnglesToAxis( angles, body.axis );
	/* the body's own middle onto the point the camera looks at */
	VectorScale( forward, dist, body.origin );
	VectorMA( body.origin, -centre[0], body.axis[0], body.origin );
	VectorMA( body.origin, -centre[1], body.axis[1], body.origin );
	VectorMA( body.origin, -centre[2], body.axis[2], body.origin );
	VectorCopy( body.origin, body.oldorigin );
	VectorCopy( body.origin, body.lightingOrigin );

	trap_R_ClearScene();
	trap_R_AddRefEntityToScene( &body );
	CG_ShowroomWheel( &body, ci, "tag_wheelfl", 0.0f, RALLY_CALIPER_FRONT );
	CG_ShowroomWheel( &body, ci, "tag_wheelfr", 0.0f, RALLY_CALIPER_FRONT );
	CG_ShowroomWheel( &body, ci, "tag_wheelrl", 0.0f, RALLY_CALIPER_REAR );
	CG_ShowroomWheel( &body, ci, "tag_wheelrr", 0.0f, RALLY_CALIPER_REAR );
	if ( ci->plate && CG_TagExists( ci->body, "tag_plate" ) ) {
		memset( &plate, 0, sizeof( plate ) );
		plate.hModel = ci->plate;
		plate.customShader = ci->plateShader;
		CG_PositionEntityOnTag( &plate, &body, ci->body, "tag_plate" );
		VectorCopy( body.lightingOrigin, plate.lightingOrigin );
		plate.renderfx = body.renderfx;
		trap_R_AddRefEntityToScene( &plate );
	}
	/* a key light over the camera's shoulder */
	{
		vec3_t light;
		VectorMA( body.origin, -dist * 0.5f, forward, light );
		light[2] += radius * 2.0f;
		trap_R_AddLightToScene( light, radius * 6.0f, 1.0f, 0.95f, 0.9f );
	}
	trap_R_RenderScene( &refdef );
}

/* a client's car as the showroom draws it: the handles only, kept by whoever
 * wants to show it after the client is gone */
qboolean CG_ShowroomCarOf( int clientNum, cgShowroomCar_t *car ) {
	const clientInfo_t *ci;
	memset( car, 0, sizeof( *car ) );
	if ( clientNum < 0 || clientNum >= MAX_CLIENTS ) return qfalse;
	ci = &cgs.clientinfo[clientNum];
	if ( !ci->infoValid || !ci->bodyModel ) return qfalse;
	car->body = ci->bodyModel;
	car->bodySkin = ci->bodySkin;
	car->wheel = ci->wheelModel;
	car->wheelSkin = ci->wheelSkin;
	car->wheel3d = ci->wheel3d;
	VectorCopy( ci->wheelMins, car->wheelMins );
	VectorCopy( ci->wheelMaxs, car->wheelMaxs );
	car->plate = ci->plateModel;
	car->plateShader = ci->plateShader;
	return qtrue;
}

/* a car no client brings: a drag tournament's bot already sent away, from
 * its bot file's model ("viper/graphite"). Registers the models, so once
 * per car; slot keeps its plate image apart from the clients' ones. */
qboolean CG_ShowroomCarLoad( const char *name, const char *model, int slot, cgShowroomCar_t *car ) {
	static clientInfo_t ci;
	char *slash;
	memset( car, 0, sizeof( *car ) );
	if ( !model || !model[0] ) return qfalse;
	memset( &ci, 0, sizeof( ci ) );
	Q_strncpyz( ci.name, name ? name : "", sizeof( ci.name ) );
	ci.clientNum = slot;
	Q_strncpyz( ci.modelName, model, sizeof( ci.modelName ) );
	slash = strchr( ci.modelName, '/' );
	if ( slash ) {
		Q_strncpyz( ci.skinName, slash + 1, sizeof( ci.skinName ) );
		*slash = '\0';
	} else {
		Q_strncpyz( ci.skinName, DEFAULT_SKIN, sizeof( ci.skinName ) );
	}
	Q_strncpyz( ci.headModelName, ci.modelName, sizeof( ci.headModelName ) );
	if ( !CG_RegisterClientModelname( &ci, ci.modelName, ci.skinName, ci.rimName, ci.headModelName, "" ) || !ci.bodyModel ) {
		return qfalse;
	}
	CG_RegisterClientPlate( &ci );
	car->body = ci.bodyModel;
	car->bodySkin = ci.bodySkin;
	car->wheel = ci.wheelModel;
	car->wheelSkin = ci.wheelSkin;
	car->wheel3d = ci.wheel3d;
	VectorCopy( ci.wheelMins, car->wheelMins );
	VectorCopy( ci.wheelMaxs, car->wheelMaxs );
	car->plate = ci.plateModel;
	car->plateShader = ci.plateShader;
	return qtrue;
}

void CG_DrawShowroomCar( float x, float y, float w, float h, int clientNum, float yaw ) {
	cgShowroomCar_t car;
	if ( CG_ShowroomCarOf( clientNum, &car ) ) CG_DrawShowroomModel( x, y, w, h, &car, yaw );
}
