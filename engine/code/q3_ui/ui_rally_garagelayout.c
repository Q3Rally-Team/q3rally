/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

Layout for the native garage.
*/

#include "ui_local.h"
#include "ui_rally_garagelayout.h"

#define REM		WS_REM
#define LU		WS_LU

const char *garagePickerLabel[GARAGE_PICKERS] = { "Vehicle", "Paint", "Wheels", "Driver", "License plate" };

#define GARAGE_NAME_LINE	LU( 1.5f * 0.95f * REM )
#define GARAGE_ROW			LU( 4.0f * REM )		/* a picker's row */

/* A picker is one row: its picture, its label and the chosen name, the
 * count and a chevron; a click opens the grid with all options (the arrows
 * of the old carousel are gone, the wheel and the arrow keys still step).
 * card[1] is the row, its image the picture; nameY is the name's line,
 * countY the label's. Returns the row's height. */
static float Garage_Picker( garagePicker_t *p, float x, float y, float width ) {
	garageCard_t *c = &p->card[1];

	memset( p->card, 0, sizeof( p->card ) );
	memset( &p->previous, 0, sizeof( p->previous ) );
	memset( &p->next, 0, sizeof( p->next ) );
	p->short_ = qfalse;
	p->labelY = y;
	p->box.x = x;
	p->box.y = y;
	p->box.w = width;
	p->box.h = GARAGE_ROW;
	c->box = p->box;
	c->image.x = x + LU( 0.5f * REM );
	c->image.y = y + LU( 0.4f * REM );
	c->image.w = LU( 5.5f * REM );
	c->image.h = GARAGE_ROW - 2.0f * LU( 0.4f * REM );
	c->nameX = c->image.x + c->image.w + LU( 0.9f * REM );
	c->nameW = x + width - c->nameX - LU( 6.0f * REM );
	c->countY = y + ( GARAGE_ROW - LU( 1.5f * 0.7f * REM ) - GARAGE_NAME_LINE ) * 0.5f;
	c->nameY = c->countY + LU( 1.5f * 0.7f * REM );
	c->lockY = p->locked[1] ? c->countY : 0.0f;
	return GARAGE_ROW;
}

/* flex-wrap buttons (gap .5rem); returns the height */
static float Garage_Row( wsRect_t *buttons, int count, float x, float y, float width ) {
	float cx = x, cy = y;
	int i;
	for ( i = 0; i < count; i++ ) {
		if ( buttons[i].w <= 0.0f ) continue;
		if ( cx > x && cx + buttons[i].w > x + width + 0.01f ) {
			cx = x;
			cy += WS_BUTTON_HEIGHT + 0.5f * REM;
		}
		buttons[i].x = cx;
		buttons[i].y = cy;
		buttons[i].h = WS_BUTTON_HEIGHT;
		cx += buttons[i].w + 0.5f * REM;
	}
	return cy + WS_BUTTON_HEIGHT - y;
}

/* a button as wide as its column, its label wrapping inside */
static float Garage_WideButton( wsRect_t *button, wsLines_t *lines, const char *label, float x, float y, float width ) {
	wsTextStyle_t bold;
	WS_BodyStyle( &bold );
	bold.font = WS_BODY_BOLD;
	WS_StyledWrap( &bold, label, width - 2.0f - 2.0f * WS_BUTTON_PAD_X, lines );
	button->x = x;
	button->y = y;
	button->w = width;
	button->h = 2.0f * WS_LU( WS_BUTTON_PAD_Y ) + 2.0f + ( lines->count > 0 ? lines->count : 1 ) * WS_BODY_LINE;
	return button->h;
}

static void Garage_ScrollLayout( garageLayout_t *l, float width, float height ) {
	l->viewport.x = l->viewport.y = 0.0f;
	l->viewport.w = width;
	l->viewport.h = height;
	l->pageBar = l->pageHeight > height + 0.5f;
	l->scroll = l->pageBar ? WS_Clamp( 0.0f, floor( l->scroll + 0.5f ), floor( l->pageHeight - height + 0.5f ) ) : 0.0f;
	memset( &l->pageThumb, 0, sizeof( l->pageThumb ) );
	if ( l->pageBar ) WS_ScrollThumb( &l->viewport, l->pageHeight, l->scroll, &l->pageThumb );
}

void Garage_OverviewLayout( garageLayout_t *l, float width, float height ) {
	wsTextStyle_t body;
	float pad, y, gap = 0.5f * REM, column;
	int row, i, columns = width < 38.0f * REM ? 2 : GARAGE_SLOTS;

	WS_BodyStyle( &body );
	WS_FrontPageLabeled( &l->page, width, height, "Q3RALLY", "Your ", "garage.", "" );
	l->bays.y = WS_PlaceHeaderButton( &l->page, "Back to game menu", &l->back );
	pad = l->page.sectionPad;
	l->bays.x = l->page.contentX;
	l->bays.w = l->page.contentW;
	l->baysScene.x = l->bays.x + pad;
	l->baysScene.y = l->bays.y + pad;
	l->baysScene.w = l->bays.w - 2.0f * pad;
	l->baysScene.h = LU( WS_Clamp( 13.0f * REM, 0.285f * l->baysScene.w, 24.0f * REM ) );
	y = l->baysScene.y + l->baysScene.h + gap;
	column = ( l->baysScene.w - ( columns - 1 ) * gap ) / columns;
	for ( row = 0; row * columns < GARAGE_SLOTS; row++ ) {
		float nameHeight = 0.0f, actionHeight = 0.0f;
		float buttonY = y + WS_BODY_LINE + gap;
		int first = row * columns, end = first + columns;

		for ( i = first; i < end; i++ ) {
			garageSlot_t *slot = &l->slot[i];
			float left = l->baysScene.x + ( i - first ) * ( column + gap );
			float buttonHeight = Garage_WideButton( &slot->loadButton, &slot->loadLines,
			                                        slot->load, left, buttonY, column );
			slot->labelY = y;
			slot->box.x = left;
			slot->box.y = y;
			slot->box.w = column;
			if ( buttonHeight > nameHeight ) nameHeight = buttonHeight;
		}
		for ( i = first; i < end; i++ ) {
			garageSlot_t *slot = &l->slot[i];
			float actionY = buttonY + nameHeight + gap;
			memset( &slot->use, 0, sizeof( slot->use ) );
			slot->box.h = actionY - gap - y;
			if ( slot->used ) {
				float buttonHeight = Garage_WideButton( &slot->use, &slot->useLines, GARAGE_USE_CAR,
				                                        slot->box.x, actionY, column );
				slot->box.h = actionY + buttonHeight - y;
				if ( buttonHeight > actionHeight ) actionHeight = buttonHeight;
			}
		}
		y = buttonY + nameHeight + gap;
		if ( actionHeight > 0.0f ) y += actionHeight + gap;
	}
	l->statusY = y;
	WS_Wrap( &body, l->status ? l->status : "", l->baysScene.w, &l->statusLines );
	if ( l->statusLines.count ) y += l->statusLines.count * WS_BODY_LINE;
	l->bays.h = y + pad - l->bays.y;
	l->pageHeight = l->bays.y + l->bays.h + l->page.pad;
	Garage_ScrollLayout( l, width, height );
}

void Garage_Layout( garageLayout_t *l, float width, float height ) {
	wsTextStyle_t body;
	float top, pad, col1, col2, y, rowBottom, showroomBottom, configBottom, room;
	int i;

	WS_BodyStyle( &body );
	WS_FrontPageLabeled( &l->page, width, height, "Q3RALLY", "Your ", "garage.", "" );
	top = WS_PlaceHeaderButton( &l->page, "All bays", &l->back );
	pad = l->page.sectionPad;
	l->h2.font = WS_CONDENSED;
	l->h2.size = l->h2.lineHeight = LU( WS_Clamp( 1.5f * REM, 0.04f * width, 3.0f * REM ) );
	l->h2.spacing = 0.0f;
	l->h2.uppercase = qtrue;

	/* .layout: minmax(0, 1.3fr) minmax(0, 1fr), gap 1rem; one column up to 42rem */
	if ( width <= 42.0f * REM ) {
		col1 = col2 = l->page.contentW;
	} else {
		col1 = ( l->page.contentW - REM ) * 1.3f / 2.3f;
		col2 = l->page.contentW - REM - col1;
	}
	l->showroom.x = l->page.contentX;
	l->showroom.y = top;
	l->showroom.w = col1;
	l->showroomX = l->showroom.x + 1.0f + pad;
	l->showroomW = col1 - 2.0f - 2.0f * pad;

	/* the showroom: label, h2, the picture (or the 3D view), the actions */
	y = top + 1.0f + pad;
	l->showroomLabelY = y;
	l->vehicleY = y + LU( WS_LABEL_LINE ) + LU( WS_HEADING_MARGIN );
	WS_StyledWrap( &l->h2, l->vehicle ? l->vehicle : "", l->showroomW, &l->vehicleLines );
	y = l->vehicleY + ( l->vehicleLines.count ? l->vehicleLines.count : 1 ) * l->h2.size + LU( WS_HEADING_MARGIN );
	memset( &l->paintshop, 0, sizeof( l->paintshop ) );
	l->image.x = l->showroomX;
	l->image.y = y;
	l->image.w = l->showroomW;
	l->image.h = l->view3d ? LU( WS_Clamp( 14.0f * REM, 0.33f * width, 27.0f * REM ) ) : LU( WS_Clamp( 10.0f * REM, 0.27f * width, 22.0f * REM ) );
	room = 1.0e6f;
	if ( width > 42.0f * REM ) {
		/* the showroom ends with the screen: the 3D view takes all the height
		 * down to the page's margin (at least 12rem, at most a bit less than
		 * square); the photo gives way when the screen is short */
		float fit = height - l->page.pad - pad - 1.0f - WS_BUTTON_HEIGHT - 0.75f * REM - y;
		room = MAX( fit, height - 1.5f * REM - WS_BUTTON_HEIGHT - 0.75f * REM - y );
		if ( l->view3d ) l->image.h = LU( WS_Clamp( 12.0f * REM, fit, 0.85f * l->image.w ) );
		else if ( l->image.h > room ) l->image.h = LU( MAX( 12.0f * REM, room ) );
	}
	y += l->image.h + 0.75f * REM;
	l->paintshop.w = l->paintshopAvailable ? WS_ButtonWidth( "Paintshop" ) : 0.0f;
	l->toggle.w = WS_ButtonWidth( l->view3d ? "Photo view" : "3D view" );
	l->reset.w = l->view3d ? WS_ButtonWidth( "Reset view" ) : 0.0f;
	{
		/* Paintshop first, then the view's buttons */
		wsRect_t row[3];
		row[0] = l->paintshop;
		row[1] = l->toggle;
		row[2] = l->reset;
		y += Garage_Row( row, 3, l->showroomX, y, l->showroomW );
		l->paintshop = row[0];
		l->toggle = row[1];
		l->reset = row[2];
	}
	l->viewStatusX = ( l->reset.w > 0.0f ? l->reset.x + l->reset.w : l->toggle.x + l->toggle.w ) + 0.5f * REM;
	l->viewStatusY = l->toggle.y;
	showroomBottom = y + pad + 1.0f;

	/* The editor's carousels, save button, and status. */
	if ( width <= 42.0f * REM ) {
		l->config.x = l->page.contentX;
		l->config.y = 0.0f;	/* placed below the showroom */
	} else {
		l->config.x = l->page.contentX + col1 + REM;
		l->config.y = top;
	}
	l->config.w = col2;
	l->configX = l->config.x + 1.0f + pad;
	l->configW = col2 - 2.0f - 2.0f * pad;
	y = 1.0f + pad;
	l->configLabelY = y;
	l->configH2Y = y + LU( WS_LABEL_LINE ) + LU( WS_HEADING_MARGIN );
	/* all five pickers and the save row on one screen: short screens lose the h2 */
	l->configTitle = height >= 54.0f * REM || width <= 42.0f * REM;
	y = l->configTitle ? l->configH2Y + l->h2.size + LU( WS_HEADING_MARGIN ) + 0.25f * REM : l->configH2Y + 0.25f * REM;
	for ( i = 0; i < GARAGE_PICKERS; i++ ) {
		y += Garage_Picker( &l->picker[i], l->configX, y, l->configW );
		y += i + 1 < GARAGE_PICKERS ? 0.5f * REM : REM;
	}
	l->baySave.w = WS_ButtonWidth( l->baySaveLabel );
	l->baySave.h = WS_BUTTON_HEIGHT;
	l->baySave.x = l->configX;
	l->baySave.y = y;
	l->bayUse.w = WS_ButtonWidth( GARAGE_SAVE_USE );
	l->bayUse.h = WS_BUTTON_HEIGHT;
	if ( l->baySave.w + 0.5f * REM + l->bayUse.w <= l->configW ) {
		l->bayUse.x = l->baySave.x + l->baySave.w + 0.5f * REM;
		l->bayUse.y = y;
	} else {
		l->bayUse.x = l->configX;
		l->bayUse.y = y + l->baySave.h + 0.5f * REM;
		y = l->bayUse.y;
	}
	y += l->baySave.h + REM;
	l->statusY = y;
	WS_Wrap( &body, l->status ? l->status : "", l->configW, &l->statusLines );
	y += ( l->statusLines.count ? l->statusLines.count : 1 ) * WS_BODY_LINE + REM;
	configBottom = y + pad + 1.0f;

	/* the grid row: both sections as tall as the taller one */
	if ( width <= 42.0f * REM ) {
		l->showroom.h = showroomBottom - top;
		l->config.y = top + l->showroom.h + REM;
		l->config.h = configBottom;
		rowBottom = l->config.y + l->config.h;
	} else {
		float h = showroomBottom - top > configBottom ? showroomBottom - top : configBottom;
		float extra = MIN( h - ( showroomBottom - top ), room - l->image.h );
		l->showroom.h = l->config.h = h;
		rowBottom = top + h;
		if ( extra > 0.0f && l->view3d ) {
			/* a taller configuration: the 3D view takes the room, the buttons stay at the bottom */
			l->image.h += extra;
			l->paintshop.y += extra;
			l->toggle.y += extra;
			l->reset.y += extra;
			l->viewStatusY += extra;
		}
	}
	{
		float dy = l->config.y;
		l->configLabelY += dy; l->configH2Y += dy;
		for ( i = 0; i < GARAGE_PICKERS; i++ ) {
			garagePicker_t *p = &l->picker[i];
			int c;
			p->labelY += dy; p->box.y += dy; p->previous.y += dy; p->next.y += dy;
			for ( c = 0; c < 3; c++ ) {
				p->card[c].box.y += dy; p->card[c].image.y += dy; p->card[c].nameY += dy;
				if ( p->card[c].lockY ) p->card[c].lockY += dy;
				if ( p->card[c].countY ) p->card[c].countY += dy;
			}
		}
		l->baySave.y += dy;
		l->bayUse.y += dy;
		l->statusY += dy;
	}

	l->pageHeight = rowBottom + l->page.pad;
	Garage_ScrollLayout( l, width, height );
}
