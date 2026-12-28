/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

Where the in-game HUD of v0.9 puts things (the design: tools/ui_webstyle/
hud_design/gen.py, one 1600x900 board per game mode). Everything here is in
design pixels: the screen is 900 of them high, as wide as its aspect makes
it, and the drawing scales by the screen height. Kept apart from the drawing
so a test can hold it against what Chrome reports for the design
(tests/fixtures/hud_*_layout.json).
*/

#ifndef CG_HUD_MODERNLAYOUT_H
#define CG_HUD_MODERNLAYOUT_H

#include "../q3_ui/ui_rally_webstyle.h"

#define MH_DESIGN_HEIGHT	900.0f
#define MH_TEXT_MAX			96
#define MH_KV_MAX			6		/* the drag time slip: reaction, 60 ft .. trap */
#define MH_ROWS_MAX			6
#define MH_END_KEYS			4	/* the end screen's key hints */
#define MH_RPM_SEGMENTS		20
#define MH_RPM_HOT			16		/* segments from here on light in the accent */
#define MH_SLOTS_MAX		3		/* front, rear, item */
#define MH_TEAMS_MAX		4
#define MH_KILLS_MAX		3		/* the kill feed under the standings */
#define MH_CHAT_MAX			4		/* the chat under the card */
#define MH_CHAT_W			460.0f	/* a chat line at most this wide; longer messages wrap once */
#define MH_FLAGS_MAX		4		/* CTF: a line per flag */
#define MH_ZONES_MAX		5		/* Domination: a tile per control point */
#define MH_TREE_ROWS		6		/* Drag: PRE, STAGE, three ambers, GO */
#define MH_TACH_SEGMENTS	40		/* Drag: the tachometer's segments */
#define MH_ELLIPSIS			"\x9e"	/* the body faces' "..." */

typedef struct {
	wsTextStyle_t	style;
	char			text[MH_TEXT_MAX];	/* as drawn: transformed, cut with an ellipsis */
	wsRect_t		box;				/* the element's box: its line box */
} mhText_t;

typedef struct {
	/* inputs ------------------------------------------------------------- */
	float		viewWidth;			/* the screen width in design pixels */

	/* top left: the mode card */
	const char	*title;				/* "Race · Downtown" (shown in capitals) */
	const char	*pos, *of;			/* "P3" "/ 6", NULL: no position */
	const char	*posLabel;			/* the ghost race: "VS GHOST" over "-0.84" (of unused) */
	float		posSize;			/* the figure under posLabel, 0: 64 */
	qboolean	headerRow;			/* posLabel and pos on one baseline row (CTF: "YOUR TEAM" .. "Green") */
	int			flagCount;			/* CTF: icon, team, state, note, then a second line */
	const char	*flagName[MH_FLAGS_MAX], *flagState[MH_FLAGS_MAX], *flagNote[MH_FLAGS_MAX];
	const char	*labelRowLeft, *labelRowRight;	/* Drag: "YOU" "LANE LEFT", two labels on a row */
	const char	*hillLabel, *hillOwner;	/* KOTH: an icon, beside it "HILL HELD BY" over "Red" */
	int			zoneCount;			/* Domination: a row of tiles (A B C ..), then a row over a bar
									   (KOTH: the row and the bar only, zoneLabel set) */
	const char	*zoneName[MH_ZONES_MAX];
	const char	*zoneLabel, *zoneValue;	/* "CAPTURING C" "65%" */
	const char	*lapLabel, *lapValue;	/* "LAP" "2/5", NULL: none */
	qboolean	progress;			/* a sprint: the course as a bar, its checkpoints as ticks */
	int			progressTicks;
	const char	*progressLeft, *progressRight;	/* "CP 4 / 7" "58%" */
	const char	*derbyStatus;		/* derby: the car from above (110x170) and beside it the
									   worst zone ("FRONT CRITICAL") over a legend; NULL: none */
	qboolean	elim;				/* elimination: who goes out next, a bar, a line under it */
	const char	*elimLabel, *elimValue, *elimCaption;	/* "NEXT OUT" "LAP 3" "2 OF 3 THROUGH" */
	int			kvCount;
	const char	*kvKey[MH_KV_MAX], *kvValue[MH_KV_MAX];
	float		kvSize[MH_KV_MAX];	/* the value's size, 0: 17 */

	/* top right: the standings */
	qboolean	standings;
	const char	*orderTitle, *orderRight;
	int			teamCount;			/* the teams' standing over the rows, in their colours */
	const char	*teamName[MH_TEAMS_MAX], *teamValue[MH_TEAMS_MAX];
	qboolean	rowSwatch;			/* a square in the driver's team colour before the name */
	qboolean	rowBars;			/* name, a bar, a value 40px wide at the right (no place) */
	int			chatCount;			/* the chat under the card, oldest first: "Sam" "nice shot" */
	const char	*chatName[MH_CHAT_MAX], *chatMessage[MH_CHAT_MAX];
	int			chatInput;			/* typing: the line under the chat, "SAY" "hello wor|ld" */
	const char	*chatInputLabel, *chatInputText;
	int			chatInputCursor;	/* the caret before this character of chatInputText */
	int			killCount;			/* the kill feed, oldest first: "Player" "ROCKET" "Paul" */
	const char	*killA[MH_KILLS_MAX], *killWeapon[MH_KILLS_MAX], *killB[MH_KILLS_MAX];	/* killB "": none */
	int			rowCount;
	const char	*rowPos[MH_ROWS_MAX], *rowName[MH_ROWS_MAX], *rowValue[MH_ROWS_MAX];
	qboolean	tree;				/* Drag: under the standings, two lamps a row and a label */
	const char	*treeLabel[MH_TREE_ROWS];

	/* top centre: rear view and the notification lane */
	float		tutorialH;			/* the tutorial's card over them (MH_TutorialLayout), 0: none */
	qboolean	scorebug;			/* Autoball: red cell, the clock over a line, blue cell (in place of the mirror) */
	const char	*bugLeftLabel, *bugLeft, *bugClock, *bugSub, *bugRight, *bugRightLabel;
	qboolean	mirror;
	qboolean	toast, toastIcon;
	const char	*toastTag, *toastTitle, *toastSub;	/* toastSub NULL: two lines */

	/* bottom left: jukebox and the car */
	qboolean	jukebox, jukeboxOpen;
	const char	*jukeboxLine, *jukeboxTime;			/* closed: "Artist — Title" "1:42" */
	const char	*jukeboxTitle, *jukeboxArtist, *jukeboxState;	/* open */
	const char	*integrity, *armor;					/* armor NULL: not shown */
	float		vehicleWidth;						/* 0: 300 */
	int			slotCount;							/* weapons and items under a line */
	const char	*slotLabel[MH_SLOTS_MAX], *slotValue[MH_SLOTS_MAX], *slotName[MH_SLOTS_MAX];

	/* bottom centre: the drag tachometer (in place of minimap and cockpit) */
	qboolean	tach;
	const char	*tachRpm, *tachMidLabel, *tachMidValue, *tachGear, *tachUnit, *tachSpeed, *tachLeft, *tachRight;

	/* bottom right: minimap, slipstream, cockpit */
	qboolean	minimap;
	float		minimapSize;		/* its view, square (176) */
	qboolean	slipstream;
	const char	*slipValue;
	qboolean	weather;			/* the weather panel: rain, snow, wet track, the next shower */
	const char	*weatherLabel, *weatherValue;
	const char	*speed, *unit, *gear, *nos, *fuel;

	/* outputs ------------------------------------------------------------ */
	wsRect_t	card, sep;
	mhText_t	titleT, posLabelT, posT, ofT, lapLabelT, lapValueT;
	mhText_t	kvKeyT[MH_KV_MAX], kvValueT[MH_KV_MAX];
	wsRect_t	progressBar;		/* the ticks: drawn at i / (ticks + 1) of it, 2x12, 3px above */
	mhText_t	progressLeftT, progressRightT;
	mhText_t	elimLabelT, elimValueT, elimCaptionT;
	wsRect_t	derbyCar, derbySwatch[3];			/* the car in the design's 110x170 view box */
	wsRect_t	flagIcon[MH_FLAGS_MAX], sep2;
	wsRect_t	zoneTile[MH_ZONES_MAX], zoneBar, hillIcon;
	wsRect_t	bugBox, bugCell[3];			/* the border, then red, clock, blue */
	mhText_t	labelRowLeftT, labelRowRightT;
	wsRect_t	treeBox, treeLamp[MH_TREE_ROWS][2];
	mhText_t	treeTitleT, treeLabelT[MH_TREE_ROWS];
	wsRect_t	tachBox, tachSeg[MH_TACH_SEGMENTS];
	mhText_t	tachRpmLabelT, tachRpmT, tachMidLabelT, tachMidValueT, tachGearLabelT, tachGearT,
				tachUnitT, tachSpeedT, tachLeftT, tachRightT;
	mhText_t	bugLeftLabelT, bugLeftT, bugClockT, bugSubT, bugRightT, bugRightLabelT;
	mhText_t	hillLabelT, hillOwnerT;
	mhText_t	zoneNameT[MH_ZONES_MAX], zoneLabelT, zoneValueT;
	mhText_t	flagNameT[MH_FLAGS_MAX], flagStateT[MH_FLAGS_MAX], flagNoteT[MH_FLAGS_MAX];
	mhText_t	derbyStatusT, derbyLegendT[3];		/* OK, WORN, CRITICAL */
	wsRect_t	elimBar;

	wsRect_t	order, row[MH_ROWS_MAX];
	mhText_t	orderTitleT, orderRightT;
	mhText_t	rowPosT[MH_ROWS_MAX], rowNameT[MH_ROWS_MAX], rowValueT[MH_ROWS_MAX];
	wsRect_t	teamCell[MH_TEAMS_MAX], rowSwatchBox[MH_ROWS_MAX], rowBar[MH_ROWS_MAX];
	mhText_t	teamNameT[MH_TEAMS_MAX], teamValueT[MH_TEAMS_MAX];
	wsRect_t	chatBox[MH_CHAT_MAX];
	mhText_t	chatNameT[MH_CHAT_MAX], chatMessageT[MH_CHAT_MAX], chatMoreT[MH_CHAT_MAX];	/* chatMoreT: the wrapped rest, "" none */
	wsRect_t	chatInputBox, chatInputBar, chatInputCaret;	/* the bar: the mode's colour at the left edge */
	mhText_t	chatInputLabelT, chatInputTextT;	/* the text: the part that fits, around the caret */
	wsRect_t	killBox[MH_KILLS_MAX];
	mhText_t	killAT[MH_KILLS_MAX], killWeaponT[MH_KILLS_MAX], killBT[MH_KILLS_MAX];

	wsRect_t	mirrorBox, toastBox, toastIconBox;
	mhText_t	toastTagT, toastTitleT, toastSubT;

	wsRect_t	jukeboxBox, jukeboxIcon, jukeboxBar;
	mhText_t	jukeboxLineT, jukeboxTimeT;
	mhText_t	jukeboxStateT, jukeboxTitleT, jukeboxArtistT, jukeboxModesT;
	wsRect_t	jukeboxButton[3];

	wsRect_t	vehicle, integrityBar, vehicleSep, slotIcon[MH_SLOTS_MAX];
	mhText_t	integrityLabel, integrityT, armorLabel, armorT;
	mhText_t	slotLabelT[MH_SLOTS_MAX], slotValueT[MH_SLOTS_MAX], slotNameT[MH_SLOTS_MAX];

	wsRect_t	minimapBox, minimapView;

	wsRect_t	slip, slipBar;
	mhText_t	slipLabel, slipValueT;
	wsRect_t	weatherBox, weatherBar;
	mhText_t	weatherLabelT, weatherValueT;

	wsRect_t	cockpit, gearBox, rpm, nosBar, fuelBar;
	mhText_t	speedT, unitT, gearLabel, gearT, nosLabel, nosValue, fuelLabel, fuelValue;
} mhRaceLayout_t;

/* a big message in the middle (gen.py bigmsg): a title in the condensed face,
 * up to three lines under it in the label face, centred */
#define MH_SUB_MAX			3
#define MH_MESSAGE_TOP		300.0f

typedef struct {
	float		viewWidth;
	const char	*title;
	float		titleSize;			/* 96 countdown, 56 warnings, 44 the rest; shrunk to fit */
	int			subCount;
	const char	*sub[MH_SUB_MAX];
	float		top;				/* 0: MH_MESSAGE_TOP */

	mhText_t	titleT, subT[MH_SUB_MAX];
} mhMessageLayout_t;

/* the spectator's panel at the bottom in the middle (gen.py spectator) */
#define MH_SPECTATOR_W		300.0f

typedef struct {
	float		viewWidth;
	const char	*label, *name, *hint1, *hint2;	/* "FOLLOWING" "Sam" "FIRE NEXT" "ESC MENU" */
	float		bottom;				/* its lower edge, 0: MH_BOTTOM above the screen's (drag: over the tachometer) */

	wsRect_t	box;
	mhText_t	labelT, nameT, hint1T, hint2T;
} mhSpectatorLayout_t;

/* the frame rate (cg_drawFPS): a small dark chip in the top margin, right
 * aligned with the panels below it, readable on any sky or wall */
typedef struct mhFPSLayout_s {
	float		viewWidth;
	const char	*text;		/* "FPS 102" */

	wsRect_t	box;
	mhText_t	textT;
} mhFPSLayout_t;

/* Hot Potato's fuse, at the top in the middle under the mirror and the
 * toast, as wide as the mirror: "BOMB" and the seconds left, who has it
 * ("YOU HAVE THE BOMB" for the carrier), the fuse as a bar; with a bomb
 * shield (shieldTime set) a row "SHIELD" and its seconds, and its bar */
#define MH_FUSE_W			380.0f

typedef struct mhFuseLayout_s {
	float		viewWidth, top;
	const char	*label, *time, *text;	/* "BOMB" "18 S" "Chloe has it" */
	const char	*shieldLabel, *shieldTime;	/* "SHIELD" "12 S", NULL: no row */

	wsRect_t	box, bar, shieldBar;
	mhText_t	labelT, timeT, textT, shieldLabelT, shieldTimeT;
} mhFuseLayout_t;

/* a running vote, at the top in the middle under the mirror and the toast:
 * "VOTE" and the seconds left, what is voted on, the time as a bar, then
 * the keys with the yes and no counts */
#define MH_VOTE_W			380.0f

typedef struct mhVoteLayout_s {
	float		viewWidth, top;
	const char	*label, *time, *text, *yes, *no;	/* "VOTE" "24 S" "Map: Ridge Pass" "F1 YES  2" "F2 NO  0" */

	wsRect_t	box, bar;
	mhText_t	labelT, timeT, textT, yesT, noT;
} mhVoteLayout_t;

/* the next map, voted on the podium: at the bottom in the middle, a label
 * row, then a tile per candidate with its key, title, note and votes */
#define MH_PODIUM_VOTE_W	560.0f
#define MH_PODIUM_VOTE_MAX	3

typedef struct mhPodiumVoteLayout_s {
	float		viewWidth;
	float		x, w, bottom;			/* the column on the end screen; 0: centred, at the bottom */
	int			count;
	const char	*label, *status;		/* "NEXT MAP" "PRESS 1-3  12 S" */
	const char	*key[MH_PODIUM_VOTE_MAX], *title[MH_PODIUM_VOTE_MAX], *note[MH_PODIUM_VOTE_MAX], *votes[MH_PODIUM_VOTE_MAX];

	wsRect_t	box, tile[MH_PODIUM_VOTE_MAX];
	mhText_t	labelT, statusT;
	mhText_t	keyT[MH_PODIUM_VOTE_MAX], titleT[MH_PODIUM_VOTE_MAX], noteT[MH_PODIUM_VOTE_MAX], votesT[MH_PODIUM_VOTE_MAX];
} mhPodiumVoteLayout_t;

/* the design's text styles at a design size */
void	MH_Label( wsTextStyle_t *style, float size );	/* Share Tech Mono, .16em, capitals */
void	MH_Big( wsTextStyle_t *style, float size );		/* Barlow Condensed bold italic, line-height 1 */
void	MH_Mono( wsTextStyle_t *style, float size );		/* Share Tech Mono figures */
void	MH_Text( wsTextStyle_t *style, float size );		/* Barlow */

/* Domination: a control point in the scene, its letter on a tile in its
 * owner's colour and the distance under it */
typedef struct {
	float		x, y;				/* inputs: the tile's centre */
	const char	*letter, *distance;
	wsRect_t	tile;				/* outputs */
	mhText_t	letterT, distanceT;
} mhZoneMarker_t;

#define MH_MARKER_SIZE	26.0f

/* the end screen of a race (gen.py EndRacing): your result at the left, the
 * podium with the cars and the highlights in the middle, the classification
 * at the right, the keys and who is ready at the bottom. Laid out on a
 * 1600 x 900 page at least; a narrower screen scales the page down. */
#define MH_END_STATS		4
#define MH_END_LAPS			12		/* the lap chart: the last ones */
#define MH_END_ROWS			16		/* the classification; more: yours stays in */
#define MH_END_AWARDS		3
#define MH_END_TEAMS		4		/* team races: up to four teams */
#define MH_END_DOTS			16		/* a team's drivers on the time axis */
#define MH_END_MEMBERS		4		/* a team's drivers listed on its podium card */
#define MH_END_SLIP_ROWS	6		/* a drag time slip: reaction, 60 ft .. trap */
#define MH_PATH_ROWS		6		/* a tournament driver's way: a round a line */
#define MH_END_LADDER		8		/* a ghost race: the ghost ladder's rows */
#define MH_END_GOALS		6		/* Autoball: the goals in place of the chart (the last ones) */

typedef struct {
	/* inputs */
	float		viewWidth;			/* at least 1600 */
	float		top;				/* the page's offset (a scaled-down page sits in the middle) */
	float		columnX, columnW;	/* out: the middle column (podium or slips, highlights) */
	float		columnBottom;		/* out: its lowest edge */
	const char	*title, *subtitle;	/* "RACE RESULT" "DOWNTOWN · 5 LAPS · 8 DRIVERS" */
	const char	*pos, *of;			/* "P2" "/ 8" */
	const char	*doneLabel, *doneTime, *doneNote;	/* "FINISHED" "4:21.380" "+1.142 TO THE WINNER" */
	int			statCount;
	const char	*statLabel[MH_END_STATS], *statValue[MH_END_STATS], *statUnit[MH_END_STATS];
	const char	*chartTitle, *chartNote;	/* NULL: "YOUR LAPS" "LOST TO YOUR BEST" */
	int			lapCount;			/* the chart: the bars in 0..1, the line under each */
	float		lapFrac[MH_END_LAPS];
	const char	*lapValue[MH_END_LAPS], *lapName[MH_END_LAPS];
	const char	*lapPlace[MH_END_LAPS];	/* a sprint: under a rule, your place at the sector's end (NULL: none) */
	qboolean	lapDiverge;			/* a ghost race: bars up (lapFrac < 0, gained) and down from a middle line */
	float		posSize;			/* the big figure, 0: 168 (a ghost race's margin: 120) */
	/* a ghost race: you [0] and the ghost [1] side by side in place of the podium */
	qboolean	duel;
	const char	*duelTag[2], *duelName[2], *duelLap[2], *duelNote[2];
	/* a ghost race: the ghost ladder in a panel under the classification */
	int			ladderCount;
	const char	*ladderTitle, *ladderRight;
	const char	*ladderPos[MH_END_LADDER], *ladderName[MH_END_LADDER], *ladderLap[MH_END_LADDER], *ladderTag[MH_END_LADDER];
	qboolean	ladderMe[MH_END_LADDER];
	int			spreadCount;		/* team races, in place of the lap chart: a row per team, */
	int			spreadDots[MH_END_TEAMS];	/* its drivers on the time axis (0..1), */
	float		spreadDot[MH_END_TEAMS][MH_END_DOTS];
	float		spreadTick[MH_END_TEAMS];	/* its average, the gap at the right */
	const char	*spreadValue[MH_END_TEAMS];
	qboolean	teamPodium;			/* the podium of teams: a 3px top, lower cars, the drivers under */
	const char	*podiumYou;			/* NULL: "YOU" */
	int			podiumMembers[3];
	const char	*podiumMemberPos[3][MH_END_MEMBERS], *podiumMemberName[3][MH_END_MEMBERS];
	int			teamCellCount;		/* the classification: the teams over the drivers */
	const char	*teamCellName[MH_END_TEAMS], *teamCellValue[MH_END_TEAMS];
	qboolean	rowSwatch;			/* a square in the team's colour before each name */
	const char	*listHead[4];		/* NULL: POS DRIVER TIME BEST */
	qboolean	listMatches;		/* a tournament's matches: round, winner, heats (centred), beaten */
	int			goalCount;			/* Autoball, in place of the chart: the goals one by one */
	const char	*goalMinute[MH_END_GOALS], *goalName[MH_END_GOALS], *goalShot[MH_END_GOALS], *goalScore[MH_END_GOALS];
	int			pathCount;			/* in place of the lap chart: your way through a tournament */
	const char	*pathRound[MH_PATH_ROWS], *pathWhat[MH_PATH_ROWS], *pathTag[MH_PATH_ROWS];
	int			slipCount;			/* a drag duel, in place of the podium: a time slip a lane */
	const char	*slipTitle, *slipNote;
	const char	*slipLane[2], *slipName[2];
	qboolean	slipMe[2], slipWin[2];
	int			slipRows;
	const char	*slipLabel[MH_END_SLIP_ROWS], *slipValue[2][MH_END_SLIP_ROWS];
	int			podiumCount;		/* places 1..3 there are */
	const char	*podiumName[3], *podiumTime[3], *podiumGap[3], *podiumTag[3];
	qboolean	podiumMe[3];
	int			awardCount;
	const char	*awardLabel[MH_END_AWARDS], *awardName[MH_END_AWARDS], *awardValue[MH_END_AWARDS];
	const char	*listTitle, *listRight;	/* "FINAL CLASSIFICATION" "5 LAPS" */
	int			rowCount;
	qboolean	compact;			/* more than 8: lower rows */
	const char	*rowPos[MH_END_ROWS], *rowName[MH_END_ROWS], *rowTime[MH_END_ROWS], *rowBest[MH_END_ROWS];
	const char	*keyName[MH_END_KEYS], *keyAction[MH_END_KEYS];	/* the 4th: save the match replay */
	const char	*readyLabel, *readyValue;	/* "WAITING FOR 5 DRIVERS" "3 / 8 READY" */

	/* outputs, by place: [0] the winner, [1] second, [2] third */
	mhText_t	titleT, subtitleT, posT, ofT, doneLabelT, doneTimeT, doneNoteT;
	wsRect_t	sep[2];
	mhText_t	statLabelT[MH_END_STATS], statValueT[MH_END_STATS], statUnitT[MH_END_STATS];
	mhText_t	lapsTitleT, lapsNoteT, lapValueT[MH_END_LAPS], lapNameT[MH_END_LAPS];
	wsRect_t	lapSlot[MH_END_LAPS], lapBar[MH_END_LAPS], lapRule[MH_END_LAPS];
	mhText_t	lapPlaceT[MH_END_LAPS];
	wsRect_t	lapAxis[MH_END_LAPS];
	wsRect_t	duelCard[2], duelCar[2];
	mhText_t	duelTagT[2], duelNameT[2], duelLapT[2], duelNoteT[2], vsT;
	wsRect_t	ladder, ladderRow[MH_END_LADDER];
	mhText_t	ladderTitleT, ladderRightT, ladderPosT[MH_END_LADDER], ladderNameT[MH_END_LADDER], ladderLapT[MH_END_LADDER], ladderTagT[MH_END_LADDER];
	wsRect_t	podium[3], podiumCar[3], podiumRule[3];
	mhText_t	pathTitleT, pathRoundT[MH_PATH_ROWS], pathWhatT[MH_PATH_ROWS], pathTagT[MH_PATH_ROWS];
	mhText_t	goalMinuteT[MH_END_GOALS], goalNameT[MH_END_GOALS], goalShotT[MH_END_GOALS], goalScoreT[MH_END_GOALS];
	wsRect_t	goalSwatch[MH_END_GOALS];
	mhText_t	slipTitleT, slipNoteT, slipLaneT[2], slipYouT[2], slipTagT[2], slipNameT[2];
	mhText_t	slipLabelT[2][MH_END_SLIP_ROWS], slipValueT[2][MH_END_SLIP_ROWS];
	wsRect_t	slip[2], slipCar[2], slipRule[2][MH_END_SLIP_ROWS];
	mhText_t	podiumMemberPosT[3][MH_END_MEMBERS], podiumMemberNameT[3][MH_END_MEMBERS];
	wsRect_t	spreadSwatch[MH_END_TEAMS], spreadTrack[MH_END_TEAMS], spreadDotR[MH_END_TEAMS][MH_END_DOTS], spreadTickR[MH_END_TEAMS];
	mhText_t	spreadValueT[MH_END_TEAMS];
	wsRect_t	teamCell[MH_END_TEAMS], rowSwatchR[MH_END_ROWS];
	mhText_t	teamCellNameT[MH_END_TEAMS], teamCellValueT[MH_END_TEAMS];
	mhText_t	podiumPlaceT[3], podiumTagT[3], podiumYouT[3], podiumNameT[3], podiumTimeT[3], podiumGapT[3];
	mhText_t	awardsTitleT;
	wsRect_t	award[MH_END_AWARDS], awardIcon[MH_END_AWARDS];
	mhText_t	awardLabelT[MH_END_AWARDS], awardNameT[MH_END_AWARDS], awardValueT[MH_END_AWARDS];
	wsRect_t	list, row[MH_END_ROWS];
	mhText_t	listTitleT, listRightT, headT[4];
	mhText_t	rowPosT[MH_END_ROWS], rowNameT[MH_END_ROWS], rowTimeT[MH_END_ROWS], rowBestT[MH_END_ROWS];
	mhText_t	keyNameT[MH_END_KEYS], keyActionT[MH_END_KEYS], readyLabelT, readyValueT;
	wsRect_t	readyBar;
} mhEndLayout_t;

/* ---------------------------------------------------------------------------
   the TAB table (gen.py TabRacing, TabTeamRacing, TabDeathmatch, TabCTF):
   880 wide in the middle, the mode over it, the spectators under it. One
   table, or a panel a team side by side (four: two by two).
   --------------------------------------------------------------------------- */
#define MH_TAB_COLS			9
#define MH_TAB_ROWS			32		/* all rows, the sides' one after another */
#define MH_TAB_SIDES		4
#define MH_TAB_W			880.0f

typedef enum {
	MH_TAB_MONO,		/* mono 14 (the place, times, numbers) */
	MH_TAB_NAME,		/* the name, the car small after it */
	MH_TAB_SCORE,		/* big 24 (22 in a team's panel) */
	MH_TAB_SWATCH,		/* a 10px square in the team's colour */
	MH_TAB_PING			/* mono 13, "BOT" a label */
} mhTabKind_t;

typedef struct {
	/* inputs ------------------------------------------------------------- */
	float		viewWidth;
	const char	*mode, *sub;				/* "RACE", "DOWNTOWN · LAP 3 / 5 · 8 DRIVERS" */
	const char	*rightLabel, *rightValue;	/* "RACE TIME" "2:41.38" */
	int			colCount;
	const char	*colHead[MH_TAB_COLS];
	float		colW[MH_TAB_COLS];			/* 0: the rest */
	qboolean	colRight[MH_TAB_COLS];
	mhTabKind_t	colKind[MH_TAB_COLS];
	int			sideCount;					/* 0: one table; 2 or 4: a panel a team */
	const char	*sideTitle[MH_TAB_SIDES], *sideNote[MH_TAB_SIDES], *sideScore[MH_TAB_SIDES];
	int			sideRows[MH_TAB_SIDES];
	int			teamCellCount;				/* one table: the teams over it */
	const char	*teamCellName[MH_TAB_SIDES], *teamCellValue[MH_TAB_SIDES], *teamCellPlace[MH_TAB_SIDES];
	int			rowCount;
	const char	*cell[MH_TAB_ROWS][MH_TAB_COLS];
	const char	*rowCar[MH_TAB_ROWS];
	int			iconCol;					/* a flag before this column's value where rowIcon: -1 none */
	qboolean	rowIcon[MH_TAB_ROWS];
	qboolean	compact;					/* rows 24 high */
	const char	*spectators;				/* NULL: no spectators line */
	const char	*server;

	/* outputs ------------------------------------------------------------ */
	mhText_t	modeT, subT, rightLabelT, rightValueT;
	wsRect_t	panel[MH_TAB_SIDES];		/* one table: panel[0] */
	mhText_t	sideTitleT[MH_TAB_SIDES], sideNoteT[MH_TAB_SIDES], sideScoreT[MH_TAB_SIDES];
	wsRect_t	teamCell[MH_TAB_SIDES];
	mhText_t	teamCellNameT[MH_TAB_SIDES], teamCellValueT[MH_TAB_SIDES], teamCellPlaceT[MH_TAB_SIDES];
	mhText_t	headT[MH_TAB_SIDES][MH_TAB_COLS];
	wsRect_t	row[MH_TAB_ROWS], icon[MH_TAB_ROWS];
	mhText_t	cellT[MH_TAB_ROWS][MH_TAB_COLS];	/* right-aligned: the column's box */
	mhText_t	carT[MH_TAB_ROWS];
	mhText_t	specLabelT, specT, serverT;
} mhTabLayout_t;

void	MH_TabLayout( mhTabLayout_t *t );

/* ---------------------------------------------------------------------------
   the drag tournament's bracket (gen.py Tourney, Tourney16): the end
   screen's frame (its header and footer), the match up next and your way at
   the left, the bracket at the right: a column a round, a card a match, two
   lines a card, the winner and third place after the final.
   --------------------------------------------------------------------------- */
#define MH_BRACKET_ROUNDS	4		/* columns of matches: 16 drivers */
#define MH_BRACKET_SLOTS	16

typedef struct {
	const char	*name;				/* NULL: not known yet ("-") */
	const char	*wins;				/* "" before the match */
	qboolean	bot, me, out;
} mhBracketEntrant_t;

typedef struct {
	mhEndLayout_t	frame;			/* title, subtitle, keys, ready: as the end screen */

	/* inputs ------------------------------------------------------------- */
	const char	*upLabel, *upName;	/* "UP NEXT" "SEMI-FINAL" */
	const char	*vsName[2], *vsTag[2];	/* the two of it, "YOU" / "BOT" */
	int			pathCount;
	const char	*pathRound[MH_PATH_ROWS], *pathWhat[MH_PATH_ROWS], *pathTag[MH_PATH_ROWS];
	const char	*hintLabel, *hintText;	/* NULL: none */
	int			size;				/* 4, 8 or 16 */
	mhBracketEntrant_t	slot[MH_BRACKET_ROUNDS][MH_BRACKET_SLOTS], third[2];
	int			nextRound, nextPair;	/* the card up next (-1: none) */
	qboolean	nextThird;
	const char	*champion;			/* NULL: "?" */
	const char	*head[MH_BRACKET_ROUNDS + 1];

	/* outputs ------------------------------------------------------------ */
	int			rounds;				/* columns of matches */
	mhText_t	upLabelT, upNameT, vsNameT[2], vsTagT[2], againstT, pathTitleT;
	mhText_t	pathRoundT[MH_PATH_ROWS], pathWhatT[MH_PATH_ROWS], pathTagT[MH_PATH_ROWS];
	mhText_t	hintLabelT, hintTextT;
	wsRect_t	sep[2];
	mhText_t	headT[MH_BRACKET_ROUNDS + 1];
	wsRect_t	card[MH_BRACKET_ROUNDS][MH_BRACKET_SLOTS / 2], divider[MH_BRACKET_ROUNDS][MH_BRACKET_SLOTS / 2];
	mhText_t	nameT[MH_BRACKET_ROUNDS][MH_BRACKET_SLOTS], botT[MH_BRACKET_ROUNDS][MH_BRACKET_SLOTS];
	mhText_t	winsT[MH_BRACKET_ROUNDS][MH_BRACKET_SLOTS];
	wsRect_t	row[MH_BRACKET_ROUNDS][MH_BRACKET_SLOTS];
	mhText_t	upNextT;
	wsRect_t	line[48];
	int			lineCount;
	wsRect_t	winnerCard, trophy;
	mhText_t	winnerT, thirdLabelT;
	wsRect_t	thirdCard, thirdDivider, thirdRow[2];
	mhText_t	thirdNameT[2], thirdBotT[2], thirdWinsT[2];
} mhBracketLayout_t;

/* the HUD options, Shift+H (gen.py hud_panel): a panel in the middle, the
 * mode's toggles in groups on two columns, each with a small screen showing
 * where its part of the HUD is; buttons for the choices, sliders for the
 * minimap. Centred on the screen. */
#define MH_OPT_W			840.0f
#define MH_OPT_GROUPS		6
#define MH_OPT_ITEMS		16
#define MH_OPT_CHOICES		4

typedef enum { MH_OPT_CARD, MH_OPT_ORDER, MH_OPT_CAR, MH_OPT_MAP, MH_OPT_TRACK, MH_OPT_FX } mhOptionsRegion_t;

typedef struct {
	/* inputs */
	float		viewWidth;
	const char	*crumb;				/* "Live HUD � Race � Ridge Racer" */
	const char	*noun;				/* "race": "Your race. Your display." */
	const char	*back;				/* "Back to race" */
	int			groupCount;
	const char	*groupTitle[MH_OPT_GROUPS];
	int			groupRegion[MH_OPT_GROUPS];	/* mhOptionsRegion_t: the small screen's part */
	int			groupColumn[MH_OPT_GROUPS];	/* 0 left, 1 right */
	int			itemCount;			/* in the order of their groups */
	int			itemGroup[MH_OPT_ITEMS];
	const char	*itemLabel[MH_OPT_ITEMS], *itemHint[MH_OPT_ITEMS];	/* hint NULL: none */
	int			itemChoices[MH_OPT_ITEMS];	/* 0: a slider (itemValue, itemFrac) */
	const char	*itemChoice[MH_OPT_ITEMS][MH_OPT_CHOICES];
	qboolean	itemWide[MH_OPT_ITEMS];		/* the buttons under the label, the column wide */
	const char	*itemValue[MH_OPT_ITEMS];
	float		itemFrac[MH_OPT_ITEMS];

	/* outputs */
	wsRect_t	box;
	mhText_t	crumbT, titleT, emT, textT, hintT;
	wsRect_t	groupIcon[MH_OPT_GROUPS], groupLine[MH_OPT_GROUPS];
	mhText_t	groupTitleT[MH_OPT_GROUPS];
	mhText_t	itemLabelT[MH_OPT_ITEMS], itemHintT[MH_OPT_ITEMS];
	wsRect_t	itemButtons[MH_OPT_ITEMS];			/* the buttons' border */
	wsRect_t	itemButton[MH_OPT_ITEMS][MH_OPT_CHOICES];
	mhText_t	itemChoiceT[MH_OPT_ITEMS][MH_OPT_CHOICES];
	wsRect_t	sliderRule[MH_OPT_ITEMS], sliderTrack[MH_OPT_ITEMS], sliderThumb[MH_OPT_ITEMS];
	mhText_t	sliderValueT[MH_OPT_ITEMS];
	wsRect_t	backBox, consoleBox;
	mhText_t	backT, consoleT;
} mhOptionsLayout_t;

void	MH_OptionsLayout( mhOptionsLayout_t *o );

/* the tutorial's card (gen.py tut_card, tut_complete): at the top in the middle
 * a station's card, at the end the card in the middle that says it is done.
 * The text's keys are written [SPACE]: drawn as key caps in the line. */
#define MH_TUT_W			520.0f
#define MH_TUT_COMPLETE_W	640.0f
#define MH_TUT_COMPLETE_TOP	250.0f
#define MH_TUT_STEPS		12
#define MH_TUT_RUNS			32		/* the text's pieces: a stretch of words in a line, or a key */
#define MH_TUT_COUNT_MAX	8
#define MH_TUT_LINES		4		/* a done card's lines, each with a tick */

typedef struct {
	/* inputs ------------------------------------------------------------- */
	float		viewWidth;
	float		x, y, w;			/* 0, 0, 0: at the top in the middle (the end: in the middle, 640 wide) */
	qboolean	complete;			/* the card in the middle: a station done (ticks, next) or the end */
	qboolean	ticks;				/* the text's lines (split by \n) each with a green tick */
	float		icon;				/* a lesson's result: the medal, this square, before the title; 0: none */
	const char	*next;				/* the footer's "Next" (bold text), NULL: the time (mono) */
	const char	*label;				/* "Tutorial \xb7 3 / 8" (shown in capitals) */
	int			station, stations;	/* the steps at the right of the label (not on the end card) */
	const char	*title;				/* "Handbrake" (shown in capitals) */
	const char	*body;				/* "Hold [SPACE] and steer into the hairpin." */
	const char	*countWhat;			/* "Barrels", NULL: no count */
	int			got, need;
	const char	*status;			/* a line under it, NULL: none */
	const char	*timeLabel, *time;	/* the end card: "Your time" "5:12.40" */
	const char	*hint1, *hint2;		/* the end card: "Fire \xb7 main menu" "Esc \xb7 stay" */

	/* outputs ------------------------------------------------------------ */
	wsRect_t	box;
	mhText_t	labelT, titleT;
	wsRect_t	step[MH_TUT_STEPS];
	wsRect_t	iconBox;
	wsRect_t	bodyBox;
	int			tickCount;
	wsRect_t	tick[MH_TUT_LINES];
	int			runCount;
	mhText_t	runT[MH_TUT_RUNS];
	qboolean	runKey[MH_TUT_RUNS];
	wsRect_t	keyBox[MH_TUT_RUNS];		/* a key cap's box (runT: its letters) */
	mhText_t	countWhatT, countT;
	wsRect_t	countSeg[MH_TUT_COUNT_MAX];
	mhText_t	statusT;
	wsRect_t	sep;
	mhText_t	timeLabelT, timeT, hint1T, hint2T;
} mhTutorialLayout_t;

void	MH_TutorialLayout( mhTutorialLayout_t *t );

void	MH_BracketLayout( mhBracketLayout_t *b );
void	MH_EndLayout( mhEndLayout_t *e );
void	MH_ZoneMarkerLayout( mhZoneMarker_t *m );
void	MH_RaceLayout( mhRaceLayout_t *l );
void	MH_MessageLayout( mhMessageLayout_t *m );
void	MH_SpectatorLayout( mhSpectatorLayout_t *s );
void	MH_VoteLayout( struct mhVoteLayout_s *v );
void	MH_FuseLayout( struct mhFuseLayout_s *f );
void	MH_FPSLayout( struct mhFPSLayout_s *f );
void	MH_PodiumVoteLayout( struct mhPodiumVoteLayout_s *p );
float	MH_EndPageBottom( float top );

#endif
