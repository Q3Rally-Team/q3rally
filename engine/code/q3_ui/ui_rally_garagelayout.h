/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

Layout for the four-bay overview and individual setup editor.
*/

#ifndef UI_RALLY_GARAGELAYOUT_H
#define UI_RALLY_GARAGELAYOUT_H

#include "ui_rally_frontpage.h"

#define GARAGE_PICKERS		5		/* vehicle, paint, wheels, driver, license plate */
#define GARAGE_PLATE		4
#define GARAGE_SLOTS		4
#define GARAGE_USE_CAR		"Use this Car"
#define GARAGE_SAVE_USE		"Save & use"

extern const char *garagePickerLabel[GARAGE_PICKERS];

/* a card of a carousel: its box and what it shows, top to bottom */
typedef struct {
	wsRect_t	box;
	wsRect_t	image;		/* the img box (object-fit: contain inside) */
	float		nameX, nameW, nameY, lockY, countY;
} garageCard_t;

typedef struct {
	/* inputs */
	int				count, index;
	qboolean		locked[3];		/* before, current, after */

	float			labelY;
	wsRect_t		box;			/* .garage-carousel */
	wsRect_t		previous, next;	/* the arrows */
	qboolean		short_;			/* fewer than three: no neighbors */
	garageCard_t	card[3];		/* before, current, after */
} garagePicker_t;

typedef struct {
	/* inputs */
	qboolean		used;
	const char		*load;			/* "Alpine / Blue", "Empty" */

	wsRect_t		box;
	float			labelY;
	wsRect_t		loadButton, use;
	wsLines_t		loadLines, useLines;
} garageSlot_t;

typedef struct {
	/* inputs */
	const char		*vehicle;		/* the showroom's h2 */
	qboolean		view3d, paintshopAvailable;
	const char		*status;
	const char		*baySaveLabel;
	garagePicker_t	picker[GARAGE_PICKERS];
	garageSlot_t	slot[GARAGE_SLOTS];
	float			scroll;

	wsFrontPage_t	page;
	wsRect_t		back;
	wsRect_t		showroom, config, bays;
	float			showroomX, showroomW, configX, configW;
	float			showroomLabelY, vehicleY, configLabelY, configH2Y;
	qboolean		configTitle;	/* "Make it yours" as an h2; on short screens it moves into the label */
	wsTextStyle_t	h2;
	wsLines_t		vehicleLines;
	wsRect_t		image;			/* #vehicle-image, or #vehicle-3d */
	wsRect_t		toggle, reset, paintshop;
	float			viewStatusX, viewStatusY;
	wsRect_t		baySave, bayUse;	/* "Save to Bay N", "Save & use" */
	wsRect_t		baysScene;
	float			statusY;
	wsLines_t		statusLines;
	float			pageHeight;
	qboolean		pageBar;
	wsRect_t		viewport, pageThumb;
} garageLayout_t;

void Garage_Layout( garageLayout_t *layout, float width, float height );
void Garage_OverviewLayout( garageLayout_t *layout, float width, float height );

#endif
