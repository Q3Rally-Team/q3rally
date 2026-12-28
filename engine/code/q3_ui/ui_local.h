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
#ifndef __UI_LOCAL_H__
#define __UI_LOCAL_H__

#include "../qcommon/paintshop.h"
#include "../qcommon/q_shared.h"
#include "../renderercommon/tr_types.h"
//NOTE: include the ui_public.h from the new UI
#include "../ui/ui_public.h"
#include "../ui/ui_shared.h"
//redefine to old API version
#undef UI_API_VERSION
#define UI_API_VERSION	4
#include "../client/keycodes.h"
#include "../game/bg_public.h"
#include "../game/profile_shared.h"
#include "../qcommon/rally_plate_tools.h"
#include "../qcommon/rally_wheels.h"
#include "../qcommon/showroom_weather.h"

typedef void (*voidfunc_f)(void);

// STONELANCE
#define MENU_TRANSITION_TIME	665

#define	DEFAULT_MODEL			"sidepipe"
#define	DEFAULT_SKIN			"red"
#define	DEFAULT_TEAM_MODEL		"sidepipe"
#define	DEFAULT_TEAM_HEAD		"classic"
#define	DEFAULT_HEAD			"classic"
#define	DEFAULT_RIM				RALLY_DEFAULT_RIM3D
#define	DEFAULT_PLATE			"plate_usa"
#define	DEFAULT_PLATE_SKIN		"default"
// END

// STONELANCE
/*
extern vmCvar_t	ui_ffa_fraglimit;
extern vmCvar_t	ui_ffa_timelimit;

extern vmCvar_t	ui_tourney_fraglimit;
extern vmCvar_t	ui_tourney_timelimit;
*/
extern vmCvar_t	ui_racing_laplimit;
extern vmCvar_t	ui_racing_timelimit;

extern vmCvar_t	ui_team_racing_laplimit;
extern vmCvar_t	ui_team_racing_timelimit;
extern vmCvar_t	ui_team_racing_friendly;

extern vmCvar_t	ui_derby_timelimit;

extern vmCvar_t	ui_lcs_timelimit;

extern vmCvar_t	ui_dm_fraglimit;
extern vmCvar_t	ui_dm_timelimit;

extern vmCvar_t	ui_racing_tracklength;
extern vmCvar_t	ui_racing_trackreversed;
// END

extern vmCvar_t	ui_team_fraglimit;
extern vmCvar_t	ui_team_timelimit;
extern vmCvar_t	ui_team_friendly;

extern vmCvar_t	ui_ctf_capturelimit;
extern vmCvar_t	ui_ctf_timelimit;
extern vmCvar_t	ui_ctf_friendly;

extern vmCvar_t	ui_arenasFile;
extern vmCvar_t	ui_botsFile;
extern vmCvar_t	ui_spScores1;
extern vmCvar_t	ui_spScores2;
extern vmCvar_t	ui_spScores3;
extern vmCvar_t	ui_spScores4;
extern vmCvar_t	ui_spScores5;
extern vmCvar_t	ui_spAwards;
extern vmCvar_t	ui_spVideos;
extern vmCvar_t	ui_spSkill;

extern vmCvar_t	ui_spSelection;

extern vmCvar_t	ui_browserMaster;
extern vmCvar_t	ui_browserGameType;
extern vmCvar_t	ui_browserSortKey;
extern vmCvar_t	ui_browserShowFull;
extern vmCvar_t	ui_browserShowEmpty;
extern vmCvar_t ui_browserOnlyHumans;

extern vmCvar_t	ui_brassTime;
extern vmCvar_t	ui_drawCrosshair;
extern vmCvar_t	ui_drawCrosshairNames;
extern vmCvar_t	ui_marks;

extern vmCvar_t	ui_server1;
extern vmCvar_t	ui_server2;
extern vmCvar_t	ui_server3;
extern vmCvar_t	ui_server4;
extern vmCvar_t	ui_server5;
extern vmCvar_t	ui_server6;
extern vmCvar_t	ui_server7;
extern vmCvar_t	ui_server8;
extern vmCvar_t	ui_server9;
extern vmCvar_t	ui_server10;
extern vmCvar_t	ui_server11;
extern vmCvar_t	ui_server12;
extern vmCvar_t	ui_server13;
extern vmCvar_t	ui_server14;
extern vmCvar_t	ui_server15;
extern vmCvar_t	ui_server16;

extern vmCvar_t	ui_cdkey;
extern vmCvar_t	ui_cdkeychecked;
extern vmCvar_t	ui_ioq3;

// STONELANCE
extern vmCvar_t	ui_favoritecar1;
extern vmCvar_t	ui_favoritecar2;
extern vmCvar_t	ui_favoritecar3;
extern vmCvar_t	ui_favoritecar4;

extern vmCvar_t ui_trackReversed;


extern vmCvar_t	ui_metricUnits;
extern vmCvar_t	ui_controlMode;
extern vmCvar_t	ui_manualShift;
extern vmCvar_t	ui_transmissionMode;
extern vmCvar_t	ui_minSkidLength;
extern vmCvar_t	ui_drawRearView;
extern vmCvar_t	ui_checkpointArrowMode;
extern vmCvar_t	ui_atmosphericLevel;
extern vmCvar_t	ui_drawPositionSprites;
extern vmCvar_t	ui_engineSounds;
extern vmCvar_t	ui_ghostPlayback;
extern vmCvar_t	ui_ghostShare;
extern vmCvar_t	ui_useFuel;
extern vmCvar_t ui_drawMinimap;
extern vmCvar_t ui_controls_showDeveloper;
extern vmCvar_t	ui_tightCamTracking;
extern vmCvar_t	ui_rearViewRenderLevel;
extern vmCvar_t	ui_mainViewRenderLevel;
extern vmCvar_t	ui_mmap_size;
extern vmCvar_t	ui_mmap_fov;
// END

//
// ui_qmenu.c
//

#define RCOLUMN_OFFSET			( BIGCHAR_WIDTH )
#define LCOLUMN_OFFSET			(-BIGCHAR_WIDTH )

#define SLIDER_RANGE			10
#define	MAX_EDIT_LINE			256

#define MAX_MENUDEPTH			8


#define MTYPE_NULL				0
#define MTYPE_SLIDER			1	
#define MTYPE_ACTION			2
#define MTYPE_SPINCONTROL		3
#define MTYPE_FIELD				4
#define MTYPE_RADIOBUTTON		5
#define MTYPE_BITMAP			6	
#define MTYPE_TEXT				7
#define MTYPE_SCROLLLIST		8
#define MTYPE_PTEXT				9
#define MTYPE_BTEXT				10
#define MTYPE_LISTBOX			11

#define SB_WIDTH				16

#define SB_NONE					0
#define SB_LEFT					1
#define SB_RIGHT				2
#define SB_TOP					4
#define SB_BOTTOM				8
#define SB_HIDE					16

#define QMF_BLINK				((unsigned int) 0x00000001)
#define QMF_SMALLFONT			((unsigned int) 0x00000002)
#define QMF_LEFT_JUSTIFY		((unsigned int) 0x00000004)
#define QMF_CENTER_JUSTIFY		((unsigned int) 0x00000008)
#define QMF_RIGHT_JUSTIFY		((unsigned int) 0x00000010)
#define QMF_NUMBERSONLY			((unsigned int) 0x00000020)	// edit field is only numbers
#define QMF_HIGHLIGHT			((unsigned int) 0x00000040)
#define QMF_HIGHLIGHT_IF_FOCUS	((unsigned int) 0x00000080)	// steady focus
#define QMF_PULSEIFFOCUS		((unsigned int) 0x00000100)	// pulse if focus
#define QMF_HASMOUSEFOCUS		((unsigned int) 0x00000200)
#define QMF_NOONOFFTEXT			((unsigned int) 0x00000400)
#define QMF_MOUSEONLY			((unsigned int) 0x00000800)	// only mouse input allowed
#define QMF_HIDDEN				((unsigned int) 0x00001000)	// skips drawing
#define QMF_GRAYED				((unsigned int) 0x00002000)	// grays and disables
#define QMF_INACTIVE			((unsigned int) 0x00004000)	// disables any input
#define QMF_NODEFAULTINIT		((unsigned int) 0x00008000)	// skip default initialization
#define QMF_OWNERDRAW			((unsigned int) 0x00010000)
#define QMF_PULSE				((unsigned int) 0x00020000)
#define QMF_LOWERCASE			((unsigned int) 0x00040000)	// edit field is all lower case
#define QMF_UPPERCASE			((unsigned int) 0x00080000)	// edit field is all upper case
#define QMF_SILENT				((unsigned int) 0x00100000)
#define QMF_SCROLL_ONLY			((unsigned int) 0x00200000)

// callback notifications
#define QM_GOTFOCUS				1
#define QM_LOSTFOCUS			2
#define QM_ACTIVATED			3

typedef struct _tag_menuframework
{
	int	cursor;
	int cursor_prev;

	int	nitems;
	void *items[MAX_MENUITEMS];

	void (*draw) (void);
	sfxHandle_t (*key) (int key);

	qboolean	wrapAround;
	qboolean	fullscreen;
	qboolean	showlogo;

// STONELANCE
	qboolean	transparent;

	void		(*transition) (float frac);
	void		(*changeMenu) (int menuId);
	int			transitionMenu;
// END
} menuframework_s;

typedef struct
{
	int type;
	const char *name;
	int	id;
	int x, y;
	int left;
	int	top;
	int	right;
	int	bottom;
	menuframework_s *parent;
	int menuPosition;
	unsigned int flags;

	void (*callback)( void *self, int event );
	void (*statusbar)( void *self );
	void (*ownerdraw)( void *self );
} menucommon_s;

typedef struct {
	int		cursor;
	int		scroll;
	int		widthInChars;
	char	buffer[MAX_EDIT_LINE];
	int		maxchars;
} mfield_t;

typedef struct
{
	menucommon_s	generic;
	mfield_t		field;
} menufield_s;

typedef struct 
{
	menucommon_s generic;

	float minvalue;
	float maxvalue;
	float curvalue;

	float range;
} menuslider_s;

typedef struct
{
	menucommon_s generic;

	int	oldvalue;
	int curvalue;
	int	numitems;
	int	top;
		
	const char **itemnames;

	int width;
	int height;
	int	columns;
	int	separation;
// STONELANCE
	int scrollbarAlignment;
	int	dragY;
// END
} menulist_s;

typedef struct
{
	menucommon_s generic;
} menuaction_s;

typedef struct
{
	menucommon_s generic;
	int curvalue;
} menuradiobutton_s;

typedef struct
{
	menucommon_s	generic;
	char*			focuspic;	
	char*			errorpic;
	qhandle_t		shader;
	qhandle_t		focusshader;
	int				width;
	int				height;
	float*			focuscolor;
} menubitmap_s;

typedef struct
{
	menucommon_s	generic;
	char*			string;
	int				style;
	float*			color;
} menutext_s;

// STONELANCE
typedef enum
{
	MS_NUMSTARTS,
//	MS_LAPS,
	MS_LAPTIME,
	MS_NUMCHECKPOINTS,
	MS_NUMOBSERVERSPOTS,
	MS_NUMWEAPONS,
	MS_NUMPOWERUPS,
	MS_REVERSABLE,
	MS_TRACKLENGTHS,
    MS_BOTSUPPORT,
    MS_NUMTEAMS,

	MS_MAX_MAPSTATS
} mapstats_t;
// END

extern void			Menu_Cache( void );
extern void			Menu_Focus( menucommon_s *m );
extern void			Menu_AddItem( menuframework_s *menu, void *item );
extern void			Menu_AdjustCursor( menuframework_s *menu, int dir );
extern void			Menu_Draw( menuframework_s *menu );
extern void			*Menu_ItemAtCursor( menuframework_s *m );
extern sfxHandle_t	Menu_ActivateItem( menuframework_s *s, menucommon_s* item );
extern void *UI_Alloc( int size );
extern void UI_InitMemory( void );
extern qboolean outOfMemory;
extern void			Menu_SetCursor( menuframework_s *s, int cursor );
extern void			Menu_SetCursorToItem( menuframework_s *m, void* ptr );
extern sfxHandle_t	Menu_DefaultKey( menuframework_s *s, int key );
extern void			UI_ReflowPTextBounds( menutext_s *t );
extern void			Bitmap_Init( menubitmap_s *b );
extern void			Bitmap_Draw( menubitmap_s *b );
extern void			ScrollList_Draw( menulist_s *l );
extern sfxHandle_t	ScrollList_Key( menulist_s *l, int key );
extern sfxHandle_t	menu_in_sound;
extern sfxHandle_t	menu_move_sound;
extern sfxHandle_t	menu_out_sound;
extern sfxHandle_t	menu_buzz_sound;
extern sfxHandle_t	menu_null_sound;
extern sfxHandle_t	weaponChangeSound;
extern vec4_t		menu_text_color;
extern vec4_t		menu_grayed_color;
extern vec4_t		menu_dark_color;
extern vec4_t		menu_highlight_color;
extern vec4_t		menu_red_color;
extern vec4_t		menu_black_color;
extern vec4_t		menu_dim_color;
// STONELANCE
extern vec4_t		menu_back_color;
// END
extern vec4_t		color_black;
extern vec4_t		color_white;
extern vec4_t		color_yellow;
extern vec4_t		color_blue;
extern vec4_t		color_orange;
extern vec4_t		color_red;
extern vec4_t		color_dim;
extern vec4_t		name_color;
extern vec4_t		list_color;
extern vec4_t		listbar_color;
extern vec4_t		text_color_disabled; 
extern vec4_t		text_color_normal;
extern vec4_t		text_color_highlight;
// STONELANCE
extern vec4_t		text_color;
// END

extern char	*ui_medalNames[];
extern char	*ui_medalPicNames[];
extern char	*ui_medalSounds[];

//
// ui_mfield.c
//
extern void			MField_Clear( mfield_t *edit );
extern void			MField_KeyDownEvent( mfield_t *edit, int key );
extern void			MField_CharEvent( mfield_t *edit, int ch );
extern void			MField_Draw( mfield_t *edit, int x, int y, int style, vec4_t color );
extern void			MenuField_Init( menufield_s* m );
extern void			MenuField_Draw( menufield_s *f );
extern sfxHandle_t	MenuField_Key( menufield_s* m, int* key );

//
// ui_menu.c
//
extern void MainMenu_Prepare( void );
extern void UI_MainMenu(void);
extern void UI_RegisterCvars( void );
extern void UI_UpdateCvars( void );

//
// ui_credits.c
//
extern void UI_CreditMenu( void );

// STONELANCE
//
// ui_rally_gfxloading.c
//
extern void UI_GFX_Loading( void );

// ui_menu.c
extern void UI_StartMenuMusic( void );

//
// ui_rally_credits.c
//
extern void UI_Rally_CreditMenu( void );

// Q3RALLY DOWNLOADS START
//
// ui_rally_downloads.c
//
extern void UI_Rally_DownloadsMenu( void );

// ui_rally_ladder_wizard.c
extern void UI_LadderWizardMenu( void );
extern void UI_LadderWizard_MaybeShow( void );
extern void UI_LadderWizard_MarkProfileRegistered( void );
extern void UI_LadderWizard_MarkProfileDismissed( void );
extern void UI_LadderWizard_OnSuccess( void );
extern void UI_LadderWizard_OnError( const char *msg );

/* Profile creation wizard */
extern void     UI_ProfileWizard_MaybeShow( void );
extern void     UI_ProfileWizard_Show( void );
extern qboolean UI_ProfileWizard_IsActive( void );
extern void     UI_ProfileWizard_OnRegisterResult( qboolean success, const char *errorMsg );
extern void     UI_ProfileWizard_OnOfflineKeyResult( qboolean success, const char *errorMsg );

/* Profile data helpers — used by wizard and settings screens */
extern qboolean UI_Profile_WriteDefaultFile( const char *name );
extern qboolean UI_Profile_FindExisting( const char *name, char *out, int outSize );
extern void     UI_Profile_LogUuidEvent( const char *event, const char *name, const char *uuid );
extern qboolean UI_Profile_WriteFile( const char *name, const profile_info_t *info, const profile_stats_t *stats );
extern qboolean UI_Profile_ReadData( const char *name, profile_info_t *outInfo, profile_stats_t *outStats );
extern void     UI_Profile_MarkStatsDirty( void );
extern void     UI_Profile_ActivateProfile( const char *name );
// Q3RALLY DOWNLOADS END

//
// ui_rally_filelist.c
//
// extern int UI_BuildFileList( char *directory, char *extension, char *prefix, char *list[], int maxListItems);
// END

//
// ui_ingame.c
//
extern void InGame_Cache( void );
qboolean InGame_IsRace( void );	/* the server plays a race (else a match): the menus' words */
extern void UI_InGameMenu(void);

//
// ui_confirm.c
//
extern void ConfirmMenu_Cache( void );
extern void UI_ConfirmMenu( const char *question, void (*draw)( void ), void (*action)( qboolean result ) );
extern void UI_ConfirmMenu_Style( const char *question, int style, void (*draw)( void ), void (*action)( qboolean result ) );
extern void UI_Message( const char **lines );

//
// ui_setup.c
//
extern void UI_SetupMenu_Cache( void );
extern void UI_SetupMenu(void);

//
// ui_team.c
//
extern void UI_TeamMainMenu( void );
extern void TeamMain_Cache( void );

//
// ui_common.c
//
int UI_FetchDemoList( char *buffer, int bufSize, const char **list, int maxList, const char *(*copyFunc)(const char *) );

//
// ui_connect.c
//
extern void UI_DrawConnectScreen( qboolean overlay );

//
// ui_rally_controls.c
//
extern void UI_ControlsMenu( void );
extern void Controls_Cache( void );

//
// ui_demo2.c
//
extern void UI_DemosMenu( void );
extern void Demos_Cache( void );

//
// ui_cinematics.c
//
extern void UI_CinematicsMenu( void );
extern void UI_CinematicsMenu_f( void );
extern void UI_CinematicsMenu_Cache( void );

//
// ui_mods.c
//
extern void UI_ModsMenu( void );
extern void UI_ModsMenu_Cache( void );

//
// ui_cdkey.c
//
extern void UI_CDKeyMenu( void );
extern void UI_CDKeyMenu_Cache( void );
extern void UI_CDKeyMenu_f( void );

//
// ui_playermodel.c
//
// STONELANCE
// extern void UI_PlayerModelMenu( void );
extern void UI_PlayerModelMenu( const char *modelName );
// END
extern void PlayerModel_Cache( void );

//
// ui_playersettings.c
//
extern void UI_PlayerSettingsMenu( void );
extern void UI_GarageMenu( void );
extern void UI_PlayerStatsMenu( void );
extern void PlayerSettings_Cache( void );
extern const char *UI_RimBrandName( const char *rim );

/* Avatar presets shared by the first-start wizard and the driver profile. */
#define UI_MAX_AVATAR_PRESETS	32
typedef struct {
	const char	*path;		/* shader / image path without extension */
	const char	*name;		/* display name */
} uiAvatarPreset_t;
extern const uiAvatarPreset_t	uiAvatarPresets[];
extern const int				uiAvatarPresetCount;
int			UI_AvatarPresetIndex( const char *path );	/* -1 if not a preset */

/* Secret skins: hidden paints that unlock with the profile rank. */
typedef struct {
	const char	*skin;		/* skin file name, same for every car */
	const char	*name;		/* display name */
	int			rank;		/* rank index (0 = Rookie Driver) that unlocks it */
} uiSecretSkin_t;
extern const uiSecretSkin_t		uiSecretSkins[];
extern const int				uiSecretSkinCount;
int			UI_SecretSkinIndex( const char *skin );		/* "car/skin" or "skin"; -1 if not secret */
qboolean	UI_SkinUnlocked( const char *skin );
int			UI_Profile_UnlockedRank( void );			/* highest rank reached, -1 without profile */
const char	*UI_Profile_RankName( int index );
void		UI_EnforceSkinLocks( void );				/* also resets a locked secret car */

/* Secret cars: hidden vehicles that unlock with the odd profile ranks. */
typedef struct {
	const char	*car;		/* folder under models/players */
	const char	*name;		/* display name */
	int			rank;		/* rank index (0 = Rookie Driver) that unlocks it */
} uiSecretCar_t;
extern const uiSecretCar_t		uiSecretCars[];
extern const int				uiSecretCarCount;
int			UI_SecretCarIndex( const char *model );		/* "car" or "car/skin"; -1 if not secret */
qboolean	UI_CarUnlocked( const char *model );
void		UI_CarDefaultSkin( const char *car, char *out, int outSize );	/* red, or the car's first paint */

/* The Paintshop and the rims (garage_unlocks.h): what needs which rank. */
qboolean	UI_RankUnlocked( int rank );				/* rank 0 is open to everyone */
const char	*UI_DevUnlock( void );						/* name of a signed developer unlock, or "" */
int			UI_RimDesignRank( const char *design );		/* 0: open from the start */
int			UI_RimFinishRank( int finish );				/* rallyFinish_t */
int			UI_PaintFinishRank( int finish );			/* paintshopFinish_t */
const char	*UI_UnlockRim( rallyRim_t *rim, int *rank );	/* resets what is locked; what went, or NULL */
qboolean	UI_UnlockRimString( const char *in, char *out, int outSize );	/* qtrue if it changed */
extern void UI_RimModelName( const char *rim, char *out, int outSize );
extern int trap_UI_ImportAvatarPath( const char *profileName, const char *sourcePath,
								char *shaderPath, int shaderPathSize );
// STONELANCE
extern void PlayerSettings_Update( void );
extern void UI_PlateSelectionMenu( void );
// END

//
// ui_preferences.c
//
extern void UI_PreferencesMenu( void );
extern void Preferences_Cache( void );

//
// ui_specifyserver.c
//
extern void UI_SpecifyServerMenu( void );
extern void SpecifyServer_Cache( void );

//
// ui_servers2.c
//
#define MAX_FAVORITESERVERS 16

extern void UI_ArenaServersMenu( void );
extern void ArenaServers_Cache( void );

//
// ui_startserver.c
//
extern void UI_StartServerMenu( qboolean multiplayer );
extern void StartServer_Cache( void );
extern void ServerOptions_Cache( void );
extern void UI_BotSelectMenu( char *bot );
extern void UI_BotSelectMenu_Cache( void );

//
// ui_serverinfo.c
//
extern void UI_ServerInfoMenu( void );
extern void ServerInfo_Cache( void );

//
// ui_video.c
//
extern void UI_GraphicsOptionsMenu( void );
extern void GraphicsOptions_Cache( void );
extern void DriverInfo_Cache( void );
extern void UI_DriverInfoMenu( void );

//
// ui_players.c
//

//FIXME ripped from cg_local.h
typedef struct {
	int			oldFrame;
	int			oldFrameTime;		// time when ->oldFrame was exactly on

	int			frame;
	int			frameTime;			// time when ->frame will be exactly on

	float		backlerp;

	float		yawAngle;
	qboolean	yawing;
	float		pitchAngle;
	qboolean	pitching;

	int			animationNumber;	// may include ANIM_TOGGLEBIT
	animation_t	*animation;
	int			animationTime;		// time when the first frame of the animation will be exact
} lerpFrame_t;

typedef enum {
	SHOWROOM_CLASSIC,
	SHOWROOM_WINTER,
	SHOWROOM_SPRING,
	SHOWROOM_SUMMER,
	SHOWROOM_AUTUMN,
	SHOWROOM_SEASON_COUNT
} showroomSeason_t;

typedef enum {
	SHOWROOM_NO_HOLIDAY,
	SHOWROOM_CHRISTMAS,
	SHOWROOM_HALLOWEEN,
	SHOWROOM_EASTER,
	SHOWROOM_ANNIVERSARY	/* Q3Rally's 25th birthday: 2 March 2027 and the 30 days after it */
} showroomHoliday_t;

typedef struct {
	// model info
// STONELANCE
/*
	qhandle_t		legsModel;
	qhandle_t		legsSkin;
	lerpFrame_t		legs;

	qhandle_t		torsoModel;
	qhandle_t		torsoSkin;
	lerpFrame_t		torso;
*/
// END
	qhandle_t		headModel;
	qhandle_t		headSkin;
// STONELANCE
	qhandle_t		bodyModel;
	qhandle_t		bodySkin;

	qhandle_t		wheelModel;
	qhandle_t		wheelSkin;
	rallyWheel_t	wheel3d;		// 3D wheels (rally_wheels.h); wheel3d.base 0: the old flat rim skin
	vec3_t			wheelMins, wheelMaxs;

//	animation_t		animations[MAX_ANIMATIONS];

	// other models
	qhandle_t		plateModel;
	qhandle_t		plateShader;

	qhandle_t		suspCModel;
/*
	qhandle_t		suspFModel;
	qhandle_t		suspRModel;
*/

	float			wheelAngle;
// END

	qboolean		fixedlegs;		// true if legs yaw is always the same as torso yaw
	qboolean		fixedtorso;		// true if torso never changes yaw

	qhandle_t		weaponModel;
	qhandle_t		barrelModel;
	qhandle_t		flashModel;
	vec3_t			flashDlightColor;
	int				muzzleFlashTime;

	vec3_t			color1;
	byte			c1RGBA[4];

	// currently in use drawing parms
	vec3_t			viewAngles;
	vec3_t			moveAngles;
	weapon_t		currentWeapon;
	int				legsAnim;
	int				torsoAnim;

	// animation vars
	weapon_t		weapon;
	weapon_t		lastWeapon;
	weapon_t		pendingWeapon;
	int				weaponTimer;
	int				pendingLegsAnim;
	int				torsoAnimationTimer;

	int				pendingTorsoAnim;
	int				legsAnimationTimer;

	qboolean		chat;
	qboolean		newModel;

	qboolean		barrelSpinning;
	float			barrelAngle;
	int				barrelTime;

	int				realWeapon;
// STONELANCE
	qboolean		headLights;
	qboolean		brake;
	qboolean		reverse;
	char			plateName[MAX_QPATH];
// END
	showroomSeason_t	showroomSeason;
	showroomHoliday_t	showroomHoliday;
	showroomWeather_t	showroomWeather;
	qboolean		showroomNight;
	float			showroomLightning;
	float			showroomLightningPosition;
	float			showroomSnow;  /* accumulated cover from 0 to 1 */
	qhandle_t		showroomSnowModel;
} playerInfo_t;

void UI_DrawShowroomPlayer( float x, float y, float w, float h, playerInfo_t *pi, int time );
void UI_DrawPlayer( float x, float y, float w, float h, playerInfo_t *pi, int time );
qboolean UI_PickVehicleView( float x, float y, float w, float h, const playerInfo_t *pi,
                             float yaw, float elevation, float distance, float mouseX, float mouseY,
                             paintshopPick_t *pick );
qboolean UI_ProjectVehicleView( float x, float y, float w, float h, const playerInfo_t *pi,
                                float yaw, float elevation, float distance, const float *point,
                                float *screenX, float *screenY, float *eye );
/* what the car stands on: the showroom's turntable, or the Paintshop's
 * booth (the turntable on a floor grate) */
typedef enum { VEHICLE_STAGE_NONE, VEHICLE_STAGE_SHOWROOM, VEHICLE_STAGE_STUDIO } vehicleStage_t;
void UI_DrawVehicleStage( float x, float y, float w, float h, playerInfo_t *pi, int time,
                          float yaw, float elevationDegrees, float distanceRadii, vehicleStage_t stage );
void UI_DrawVehicleWebView( float x, float y, float w, float h, playerInfo_t *pi, int time,
                            float yaw, float elevationDegrees, float distanceRadii );
/* yaw: the camera swung round the bays, degrees (GARAGE_BAYS_MAX_YAW either way) */
#define GARAGE_BAYS_MAX_YAW	55.0f
int UI_GarageBayAt( float x, float y, float w, float h, int count, float yaw );
void UI_DrawGarageBays( float x, float y, float w, float h, float yaw, playerInfo_t *const *cars, int count,
                        int highlighted, int time );
// STONELANCE
// void UI_PlayerInfo_SetModel( playerInfo_t *pi, const char *model );
void UI_PlayerInfo_SetModel( playerInfo_t *pi, const char *model, const char *rim, const char *head, const char *plate );
// END
void UI_PlayerInfo_SetInfo( playerInfo_t *pi, int legsAnim, int torsoAnim, vec3_t viewAngles, vec3_t moveAngles, weapon_t weaponNum, qboolean chat );
// STONELANCE
// qboolean UI_RegisterClientModelname( playerInfo_t *pi, const char *modelSkinName );
qboolean UI_RegisterClientModelname( playerInfo_t *pi,  const char *modelSkinName, const char *rimName, const char *headName, const char *plateName );
// END

//
// ui_atoms.c
//
extern int propMap[128][3];

typedef struct {
	int					frametime;
	int					realtime;
	int					cursorx;
	int					cursory;
// STONELANCE
	int					cursorpx;	// previous position
	int					cursorpy;	// previous position
// END
	int					menusp;
	menuframework_s*	activemenu;
	menuframework_s*	stack[MAX_MENUDEPTH];
	glconfig_t			glconfig;
	qboolean			debug;
	qhandle_t			whiteShader;
	qhandle_t			menuBackShader;
	qhandle_t			menuBackShaderDefault;
	qhandle_t			menuBackNoLogoShader;
	qhandle_t			charset;
	qhandle_t			charsetProp;
	qhandle_t			charsetPropGlow;
	qhandle_t			charsetPropB;
	qhandle_t			cursor;
	qhandle_t			rb_on;
	qhandle_t			rb_off;
// STONELANCE
	qhandle_t			sbtop;
	qhandle_t			sbmid;
	qhandle_t			sbbot;
	qhandle_t			sb_u0;
	qhandle_t			sb_u1;
	qhandle_t			sb_d0;
	qhandle_t			sb_d1;
// END
	float				xscale;
	float				yscale;
	float				bias;
	qboolean			demoversion;
	qboolean			firstdraw;

// STONELANCE
	qhandle_t			cursorModel;
	qhandle_t			cursorShader;
	int					transitionIn;
	int					transitionOut;
	qboolean			mainMenu;

	qboolean			spinView;

	// car models
	qhandle_t			headLightGlow;
	qhandle_t			brakeLightGlow;
	qhandle_t			reverseLightGlow;

	// menu graphics
	qhandle_t			port;
	qhandle_t			select;
	qhandle_t			selected;
	qhandle_t			arrow_l0;
	qhandle_t			arrow_l1;
	qhandle_t			arrow_r0;
	qhandle_t			arrow_r1;

	// transition variables
	vec4_t				text_color;
	float				tFrac;
// END
	qboolean		profileOverlayShown;
	char			activeProfile[PROFILE_MAX_NAME];
	profile_stats_t	activeProfileStats;
	qboolean		activeProfileStatsValid;
	int			activeProfileLastRead;
	profile_info_t	activeProfileInfo;
	qboolean		activeProfileInfoValid;
	int			activeProfileInfoLastRead;

	/* hand-off from the loading screen to the main menu */
	qboolean		menuMusicCarryOver;	/* music already started, keep it playing */
	qboolean		frontendHandoff;	/* car stays in place during the menu fade-in */
} uiStatic_t;

extern void			UI_Init( void );
extern void			UI_Shutdown( void );
extern void			UI_KeyEvent( int key, int down );
extern void			UI_MouseEvent( int dx, int dy );
extern void			UI_Refresh( int realtime );
extern qboolean		UI_ConsoleCommand( int realTime );
extern float		UI_ClampCvar( float min, float max, float value );
extern void			UI_DrawNamedPic( float x, float y, float width, float height, const char *picname );
extern void			UI_DrawHandlePic( float x, float y, float w, float h, qhandle_t hShader ); 
extern void			UI_DrawBackground( qhandle_t shader );
extern void			UI_FillRect( float x, float y, float width, float height, const float *color );
extern void			UI_DrawRect( float x, float y, float width, float height, const float *color );
extern void			UI_UpdateScreen( void );
extern void			UI_SetColor( const float *rgba );
extern void			UI_LerpColor(vec4_t a, vec4_t b, vec4_t c, float t);
extern void			UI_DrawBannerString( int x, int y, const char* str, int style, vec4_t color );
extern float		UI_ProportionalSizeScale( int style );
extern void			UI_DrawProportionalString( int x, int y, const char* str, int style, vec4_t color );
extern void			UI_DrawScaledProportionalString( int x, int y, const char* str, int style, vec4_t color, float scale );
extern void			UI_DrawProportionalString_AutoWrapped( int x, int ystart, int xmax, int ystep, const char* str, int style, vec4_t color );
extern int			UI_ProportionalStringWidth( const char* str );
extern void			UI_DrawString( int x, int y, const char* str, int style, vec4_t color );
extern void			UI_DrawChar( int x, int y, int ch, int style, vec4_t color );
extern void			UI_RallySlider_Draw( void *self );
extern qboolean 	UI_CursorInRect (int x, int y, int width, int height);
extern void			UI_AdjustFrom640( float *x, float *y, float *w, float *h );
extern void			UI_DrawTextBox (int x, int y, int width, int lines);
extern qboolean		UI_IsFullscreen( void );
extern void			UI_UpdateMenuBackShader( qboolean force );
extern void			UI_SetActiveMenu( uiMenuCommand_t menu );
extern void			UI_PushMenu ( menuframework_s *menu );
extern void			UI_PopMenu (void);
extern void			UI_ForceMenuOff (void);
extern char			*UI_Argv( int arg );
extern char			*UI_Cvar_VariableString( const char *var_name );
extern void			UI_Refresh( int time );
extern void			UI_StartDemoLoop( void );
extern qboolean		m_entersound;
extern uiStatic_t	uis;
extern vmCvar_t	ui_profileActive;
extern vmCvar_t	ui_profileOverlaySeen;
extern vmCvar_t	ui_clUuid;

// Q3RALLY DOWNLOADS START
extern vmCvar_t	ui_dl_state;
extern vmCvar_t	ui_dl_progress;
extern vmCvar_t	ui_dl_filename;
extern vmCvar_t	ui_dl_error;
extern vmCvar_t	ui_schoolOffer;
// Q3RALLY DOWNLOADS END

void UI_ProfileOverlay_InitSession( void );
void UI_ProfileOverlay_Open( qboolean forceSelection );
void UI_ProfileOverlay_MaybeShow( void );
void UI_ProfileOverlay_ClearState( void );
void UI_Profile_MarkStatsDirty( void );
const char *UI_Profile_GetActiveName( void );
const profile_stats_t *UI_Profile_GetActiveStats( void );
const profile_info_t *UI_Profile_GetActiveInfo( void );
qboolean UI_Profile_GetRank( const profile_stats_t *stats, profile_rank_t *outRank );
qboolean UI_Profile_SaveActiveInfo( const profile_info_t *info );
qboolean UI_Profile_GetFavorite( int slot, profile_favorite_car_t *favorite );
qboolean UI_Profile_SaveFavorite( int slot, const profile_favorite_car_t *favorite );
qboolean UI_Profile_HasActiveProfile( void );

//
// ui_spLevel.c
//
void UI_SPLevelMenu_Cache( void );
void UI_SPLevelMenu( void );
void UI_SPLevelMenu_f( void );
void UI_BotsMenu( void );
void UI_SPLevelMenu_ReInit( void );

//
// ui_spArena.c
//
void UI_SPArena_Start( const char *arenaInfo );

//
// ui_spPostgame.c
//
void UI_SPPostgameMenu_Cache( void );
void UI_SPPostgameMenu_f( void );

//
// ui_spSkill.c
//
void UI_SPSkillMenu( const char *arenaInfo );
void UI_SPSkillMenu_Cache( void );

//
// ui_syscalls.c
//
void			trap_Print( const char *string );
void			trap_Error( const char *string ) __attribute__((noreturn));
int				trap_Milliseconds( void );
int				trap_RealTime( qtime_t *qtime );
void			trap_Cvar_Register( vmCvar_t *vmCvar, const char *varName, const char *defaultValue, int flags );
void			trap_Cvar_Update( vmCvar_t *vmCvar );
void			trap_Cvar_Set( const char *var_name, const char *value );
float			trap_Cvar_VariableValue( const char *var_name );
void			trap_Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );
void			trap_Cvar_SetValue( const char *var_name, float value );
void			trap_Cvar_Reset( const char *name );
void			trap_Cvar_Create( const char *var_name, const char *var_value, int flags );
void			trap_Cvar_InfoStringBuffer( int bit, char *buffer, int bufsize );
int				trap_Argc( void );
void			trap_Argv( int n, char *buffer, int bufferLength );
void			trap_Cmd_ExecuteText( int exec_when, const char *text );	// don't use EXEC_NOW!
int				trap_FS_FOpenFile( const char *qpath, fileHandle_t *f, fsMode_t mode );
void			trap_FS_Read( void *buffer, int len, fileHandle_t f );
void			trap_FS_Write( const void *buffer, int len, fileHandle_t f );
void			trap_FS_FCloseFile( fileHandle_t f );
int				trap_FS_GetFileList(  const char *path, const char *extension, char *listbuf, int bufsize );
int				trap_FS_Seek( fileHandle_t f, long offset, int origin ); // fsOrigin_t
int				trap_UI_ImportAvatar( const char *profileName, char *shaderPath, int shaderPathSize );
int				trap_UI_TakeDroppedFile( char *path, int pathSize );
int trap_Paintshop( int action, const char *vehicle, paintshopRecipe_t *recipe, char *paint );
int trap_PaintshopGallery( int action, int index, const char *text, const char *vehicle, const paintshopRecipe_t *recipe, void *result );
qboolean trap_PaintshopPick( const char *vehicle, const paintshopPick_t *pick, paintshopSticker_t *sticker );
int trap_PaintshopCopyOpposite( const char *vehicle, paintshopSticker_t *sticker );
int trap_PaintshopSticker( int query, const char *vehicle, const paintshopPick_t *pick, const paintshopRecipe_t *recipe,
                           int index, paintshopStickerFrame_t *frame );
qhandle_t		trap_R_RegisterModel( const char *name );
void			trap_R_ModelBounds( clipHandle_t model, vec3_t mins, vec3_t maxs );
qhandle_t		trap_R_RegisterSkin( const char *name );
qhandle_t		trap_R_RegisterShader( const char *name );
qhandle_t		trap_R_RegisterShaderNoMip( const char *name );
void			trap_R_RemapShader( const char *oldShader, const char *newShader, const char *timeOffset );
void			trap_R_ClearScene( void );
void			trap_R_AddRefEntityToScene( const refEntity_t *re );
void			trap_R_AddPolyToScene( qhandle_t hShader , int numVerts, const polyVert_t *verts );
void			trap_R_AddLightToScene( const vec3_t org, float intensity, float r, float g, float b );
void			trap_R_RenderScene( const refdef_t *fd );
void			trap_R_SetColor( const float *rgba );
void			trap_R_DrawStretchPic( float x, float y, float w, float h, float s1, float t1, float s2, float t2, qhandle_t hShader );
void			trap_UpdateScreen( void );
int				trap_CM_LerpTag( orientation_t *tag, clipHandle_t mod, int startFrame, int endFrame, float frac, const char *tagName );
void			trap_S_StartLocalSound( sfxHandle_t sfx, int channelNum );
sfxHandle_t	trap_S_RegisterSound( const char *sample, qboolean compressed );
void			trap_Key_KeynumToStringBuf( int keynum, char *buf, int buflen );
void			trap_Key_GetBindingBuf( int keynum, char *buf, int buflen );
void			trap_Key_SetBinding( int keynum, const char *binding );
qboolean		trap_Key_IsDown( int keynum );
qboolean		trap_Key_GetOverstrikeMode( void );
void			trap_Key_SetOverstrikeMode( qboolean state );
void			trap_Key_ClearStates( void );
int				trap_Key_GetCatcher( void );
void			trap_Key_SetCatcher( int catcher );
void			trap_GetClipboardData( char *buf, int bufsize );
void			trap_GetClientState( uiClientState_t *state );
void			trap_GetGlconfig( glconfig_t *glconfig );
int				trap_GetConfigString( int index, char* buff, int buffsize );
int				trap_LAN_GetServerCount( int source );
void			trap_LAN_GetServerAddressString( int source, int n, char *buf, int buflen );
void			trap_LAN_GetServerInfo( int source, int n, char *buf, int buflen );
int				trap_LAN_GetPingQueueCount( void );
int				trap_LAN_ServerStatus( const char *serverAddress, char *serverStatus, int maxLen );
void			trap_LAN_ClearPing( int n );
void			trap_LAN_GetPing( int n, char *buf, int buflen, int *pingtime );
void			trap_LAN_GetPingInfo( int n, char *buf, int buflen );
int				trap_MemoryRemaining( void );
void			trap_GetCDKey( char *buf, int buflen );
void			trap_SetCDKey( char *buf );

qboolean               trap_VerifyCDKey( const char *key, const char *chksum);

void			trap_SetPbClStatus( int status );

//
// ui_addbots.c
//
void UI_AddBots_Cache( void );
void UI_AddBotsMenu( void );

//
// ui_removebots.c
//
void UI_RemoveBots_Cache( void );
void UI_RemoveBotsMenu( void );

//
// ui_teamorders.c
//
extern void UI_TeamOrdersMenu( void );
extern void UI_TeamOrdersMenu_f( void );
extern void UI_TeamOrdersMenu_Cache( void );

//
// ui_loadconfig.c
//
void UI_LoadConfig_Cache( void );
void UI_LoadConfigMenu( void );

//
// ui_saveconfig.c
//
void UI_SaveConfigMenu_Cache( void );
void UI_SaveConfigMenu( void );

//
// ui_advanced_graphics.c
//
void UI_AdvancedGraphicsOptionsMenu_Cache( void );
void UI_AdvancedGraphicsOptionsMenu( void );

#define GFXROW_RESTART		1	// latched cvar: needs a renderer restart (Apply)
#define GFXROW_GL2			2	// greyed out unless cl_renderer is opengl2
#define GFX_NUM_PRESETS		4	// low, medium, high, ultra

typedef struct gfxRow_s {
	const char	*label;
	const char	**names;			// NULL terminated
	const char	**sets;				// per choice: "cvar=value;cvar=value"
	int			flags;
	int			(*read)( void );	// optional: current choice, -1 = custom
	void		(*apply)( int choice );	// optional: replaces sets
} gfxRow_t;

typedef struct {
	const char		*title;
	const char		*subtitle;
	const char		*section;
	const gfxRow_t	*rows;
	int				numRows;
	int				leftRows;		// rows in the left column
	int				slot;			// 0 graphics, 1 effects, 2 lighting
	qboolean		gl2Only;
} gfxPageDef_t;

extern const char *gfx_preset_names[];	// Low ... Ultra, NULL
void UI_GfxPage_Push( const gfxPageDef_t *def );
int UI_GfxPreset_Detect( void );
void UI_GfxPreset_Apply( int level );
void UI_GfxMarkRestart( void );
void UI_GfxSetCvar( const char *name, const char *value );
void UI_GfxSetCvarValue( const char *name, float value );
void UI_GfxGetCvar( const char *name, char *buf, int size );
float UI_GfxCvarValue( const char *name );
int UI_GfxMsaa_Read( void );
void UI_GfxMsaa_Set( int samples );
void UI_GfxEffectsMenu( void );
void UI_GfxLightingMenu( void );

//
// ui_display.c
//
void UI_DisplayOptionsMenu_Cache( void );
void UI_DisplayOptionsMenu( void );

//
// ui_sound.c
//
void UI_SoundOptionsMenu_Cache( void );
void UI_SoundOptionsMenu( void );


// STONELANCE
//
// ui_rally_tools.c
//

#define BL_INCLUDE		0
#define BL_EXCLUDE		1
#define BL_ONLY			2
void UI_InitRand( void );

float UI_Random( void );
int UI_RandomInt( int max );
int UI_BuildFileList( const char *directory, const char *extension, const char *prefix,
                                         qboolean excludeDirectory, qboolean excludeFileNames,
                                         int specialCases, int startIndex, char list[256][64]);

//
// ui_rally_favorites.c
//
qboolean GetValuesFromFavorite( const char *favorite, char *modelName, char *skinName, char *rimName, char *headName );


//
// ui_rally_options.c
//
qboolean isRaceObserver( int clientNum );
void UI_Q3ROptionsMenu( void );
// END


//
// ui_network.c
//
void UI_NetworkOptionsMenu_Cache( void );
void UI_NetworkOptionsMenu( void );

//
// ui_gameinfo.c
//
typedef enum {
	AWARD_ACCURACY,
	AWARD_IMPRESSIVE,
	AWARD_EXCELLENT,
	AWARD_GAUNTLET,
	AWARD_FRAGS,
	AWARD_PERFECT
} awardType_t;

const char *UI_GetArenaInfoByNumber( int num );
const char *UI_GetArenaInfoByMap( const char *map );

//
// ui_rally_school.c
//
const char *UI_SchoolArena( const char *map );
void UI_DrawSchoolScreen( const char *map, const char *info, qboolean ready, const char *detail, float progress );
void UI_SchoolBriefMenu( void );
void UI_SchoolMenu( void );
void UI_SchoolStartLesson( int lesson );
void UI_SchoolOfferMenu( const char *driver );
void UI_MainMenu_DrawBehind( void );
const char *UI_GetSpecialArenaInfo( const char *tag );
int UI_GetNumArenas( void );
int UI_GetNumSPArenas( void );
int UI_GetNumSPTiers( void );

char *UI_GetBotInfoByNumber( int num );
char *UI_GetBotInfoByName( const char *name );
int UI_GetNumBots( void );

void UI_GetBestScore( int level, int *score, int *skill );
void UI_SetBestScore( int level, int score );
int UI_TierCompleted( int levelWon );
qboolean UI_ShowTierVideo( int tier );
qboolean UI_CanShowTierVideo( int tier );
int  UI_GetCurrentGame( void );
void UI_NewGame( void );
void UI_LogAwardData( int award, int data );
int UI_GetAwardLevel( int award );

void UI_SPUnlock_f( void );
void UI_SPUnlockMedals_f( void );

void UI_InitGameinfo( void );

#endif

void UI_DemoSaveMenu(void);

/* Embedded frontend exports. Screen 1 is graphics loading, 2 is the main menu. */
int UI_WebLoadingScreen( void );
void UI_WebLoadingTick( int realtime );
int UI_WebLoadingProgress( void );

int UI_WebCreditCount( void );
int UI_WebCreditKind( int index );

int UI_WebRivalsScreen( void );
int UI_WebDownloadsScreen( void );
void UI_WebCatalogAction( int screen, int action, int index );
void UI_WebRivalsBack( void );

void UI_WebDriverMenu( void );
int UI_WebDriverScreen( void );
void UI_WebDriverAction( int action );
int UI_WebDriverValue( int field, int index );
int UI_WebAchievementChar( int category, int tier, int field, int character );

int UI_WebProfileMutation( int action );

int UI_WebOfflineScreen( void );
int UI_WebOfflineNumber( int field, int index );
int UI_WebOfflineChar( int kind, int index, int choice, int character );
void UI_WebOfflineAction( int action, int index, int value );

int UI_WebOnlineScreen( void );
int UI_WebOnlineNumber( int field, int index );
int UI_WebOnlineChar( int kind, int index, int character );
void UI_WebOnlineAction( int action, int index, int value );
void UI_WebOnlineTick( int realtime );

int UI_WebConfigScreen( void );
menuframework_s *UI_WebProfileWizardMenu( void );
int UI_WebProfileWizardPage( void );
const char *UI_WebProfileWizardDescription( void );
const char *UI_WebProfileWizardAvatar( const menucommon_s *item, int choice );
void UI_WebProfileWizardBack( void );
menuframework_s *UI_WebLadderWizardMenu( void );
const char *UI_WebLadderWizardDescription( void );
menuframework_s *UI_WebDemoSaveMenu( void );
const char *UI_WebDemoSaveDescription( void );
int UI_WebConfigNumber( int field, int index );
int UI_WebConfigChar( int kind, int index, int choice, int character );
void UI_WebConfigAction( int action, int index, int value );
menuframework_s *UI_WebSoundMenu( void );
menuframework_s *UI_WebDisplayMenu( void );
menuframework_s *UI_WebNetworkMenu( void );
menuframework_s *UI_WebPreferencesMenu( void );
menuframework_s *UI_WebRallyOptionsMenu( void );
menuframework_s *UI_WebDriverInfoMenu( void );
menuframework_s *UI_WebGraphicsMenu( void );
menuframework_s *UI_WebControlsMenu( void );
menuframework_s *UI_WebConfirmMenu( void );
const char *UI_WebGraphicsTitle( void );
const char *UI_WebConfirmQuestion( void );
const char *UI_WebControlText( int index, int field );
const char *UI_WebControlsPrompt( void );
void UI_WebControlsBind( int index, int key );

void UI_WebControlsSearch( const char *text );
int UI_WebControlsConfirm( void );
menuframework_s *UI_WebPauseMenu( void );

//
// ui_rally_vote.c
//
#define CONFIG_PAGE_VOTE	22		/* the web config page "Call a vote" */
#define CONFIG_PAGE_BENCHMARK	23	/* Settings > Graphics > Benchmark */
#define CONFIG_PAGE_SHOWROOM	24	/* Configuration > Showroom weather */
void UI_ShowroomSettings( void );
menuframework_s *UI_WebShowroomSettings( void );
const char *UI_ShowroomSettingsDescription( void );

// ui_rally_benchmark.c
void			UI_BenchmarkMenu( void );
menuframework_s	*UI_WebBenchmarkMenu( void );
const char		*UI_WebBenchmarkDescription( void );
qboolean		UI_Benchmark_Resume( qboolean showPage );
void			UI_Benchmark_Register( void );
void			UI_VoteMenu( void );
menuframework_s	*UI_WebVoteMenu( void );
const char		*UI_WebVoteDescription( void );
qboolean		UI_VoteAvailable( void );
menuframework_s *UI_WebAddBotsMenu( void );
menuframework_s *UI_WebRemoveBotsMenu( void );
menuframework_s *UI_WebTeamMenu( void );
menuframework_s *UI_WebTeamOrdersMenu( void );
menuframework_s *UI_WebServerInfoMenu( void );
const char *UI_WebServerInfo( void );

const char *UI_WebAddBotsLabel( int index );
const char *UI_WebRemoveBotsLabel( int index );
