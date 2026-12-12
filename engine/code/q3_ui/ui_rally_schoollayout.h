/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

Layout of the driving school in the menus (tools/ui_webstyle/hud_design
gen.py: school_menu, school_modes, school_offer): the page with its two tabs,
the lessons (the list and the chosen lesson) and the game modes, and the
offer at the end of the first-start wizard. In the look of the native menus
(ui_rally_offline: the compact header with Back and the steps). Kept apart
from the drawing so a test can check it at every size.
*/

#ifndef UI_RALLY_SCHOOLLAYOUT_H
#define UI_RALLY_SCHOOLLAYOUT_H

#include "ui_rally_webstyle.h"

#define SCHOOL_LESSONS		8
#define SCHOOL_MODES		14
#define SCHOOL_MODE_GROUPS	4

typedef enum {
	SCHOOL_TAB_LESSONS,
	SCHOOL_TAB_MODES
} schoolTab_t;

typedef struct {
	const char	*group, *name, *tags, *text;
} schoolMode_t;

extern const char *schoolTabs[2];
extern const char *schoolModeGroups[SCHOOL_MODE_GROUPS];
extern const schoolMode_t schoolModes[SCHOOL_MODES];

typedef struct {
	/* inputs */
	schoolTab_t	tab;
	char		learn[256];			/* the chosen lesson's "learn" */

	/* the header (like the offline setup's) and the tabs */
	float		pageWidth, padX, padY, contentX, contentW;
	float		labelY, h1Y, h1Size;
	wsRect_t	back;
	float		tabY;
	wsRect_t	tabHit[2];			/* the tabs' labels, to click */
	float		top;				/* what follows the tabs */
	float		pageHeight;

	/* the lessons: the list at the left */
	wsRect_t	left;
	float		leftX, leftW;
	float		summaryY;
	wsRect_t	row[SCHOOL_LESSONS];
	wsTextStyle_t numberStyle, rowTitleStyle, placeStyle, valueStyle;
	float		rowTextX;			/* title and place, from the row's x */
	float		rowTitleY, rowPlaceY;	/* from the row's y */
	float		medalSize;

	/* the chosen lesson at the right */
	wsRect_t	right;
	float		rightX, rightW;
	float		lessonLabelY;
	wsTextStyle_t titleStyle;
	float		titleY;
	wsRect_t	shot;				/* h 0: no room for the picture */
	float		learnLabelY, learnY, learnW;
	wsTextStyle_t learnStyle;
	wsLines_t	learnLines;
	float		marksX, marksLabelY, marksY, markLine;
	wsRect_t	start;				/* Start lesson n */
	float		placeX, placeY;		/* the place beside Start */

	/* the game modes: groups of cards, five to a row */
	float		groupX[SCHOOL_MODE_GROUPS], groupY[SCHOOL_MODE_GROUPS];
	wsRect_t	card[SCHOOL_MODES];
	wsTextStyle_t cardTitleStyle, cardTagStyle, cardTextStyle;
	wsLines_t	cardLines[SCHOOL_MODES];
	float		cardPad;
	wsRect_t	play;				/* Play offline */
	float		hintX, hintY, hintW;
} schoolLayout_t;

void School_Layout( schoolLayout_t *layout, float width, float height );

/* the offer at the end of the first-start wizard, centred over the main menu */
#define SCHOOL_OFFER_TILES	SCHOOL_LESSONS

typedef struct {
	char		welcome[96];		/* "Q3RALLY / WELCOME, <name>" */

	wsRect_t	box;
	float		x, w;				/* content box */
	float		labelY, titleY, textY;
	wsTextStyle_t titleStyle, textStyle;
	wsLines_t	textLines;
	wsRect_t	tile[SCHOOL_OFFER_TILES];
	wsTextStyle_t tileStyle;
	float		sepY;
	wsRect_t	go, later, never;	/* never: the box and its words */
	float		noteY;
} schoolOfferLayout_t;

extern const char *schoolOfferText;
extern const char *schoolOfferNote;
extern const char *schoolLessonTitles[SCHOOL_LESSONS];

void School_OfferLayout( schoolOfferLayout_t *layout, float width, float height );

#endif
