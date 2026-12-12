/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

The driving school's pages in the menus (see the header).
*/

#include "ui_local.h"
#include "ui_rally_schoollayout.h"

#define REM		WS_REM
#define LU		WS_LU

const char *schoolTabs[2] = { "01 / LESSONS", "02 / GAME MODES" };
const char *schoolModeGroups[SCHOOL_MODE_GROUPS] = { "Racing", "Weapons on the track", "Arena", "Objectives" };
const schoolMode_t schoolModes[SCHOOL_MODES] = {
	{ "Racing", "Racing", "laps", "Laps against the field: the first over the line wins." },
	{ "Racing", "Team Racing", "laps \xb7 teams", "Racing in teams: the team with the better average place wins." },
	{ "Racing", "Sprint", "point to point", "From A to B through every checkpoint, one run." },
	{ "Racing", "Ghost Race", "solo", "Alone against a ghost: your best lap or a time from the ladder." },
	{ "Racing", "Drag Race", "duel \xb7 tournament", "A quarter mile, two lanes: launch revs, the tree, a clean shift." },
	{ "Weapons on the track", "Racing Deathmatch", "laps \xb7 weapons", "Racing with weapons: places and frags both count." },
	{ "Weapons on the track", "Elimination", "laps \xb7 weapons", "The last car is out at regular intervals until one is left." },
	{ "Arena", "Demolition Derby", "arena", "Crash into the others for points; rear hits count the most." },
	{ "Arena", "Last Car Standing", "arena \xb7 weapons", "Keep your integrity: the last car still driving wins." },
	{ "Arena", "Deathmatch", "weapons", "Frags against everyone; Team Deathmatch in teams." },
	{ "Objectives", "Capture the Flag", "teams", "Take the other team's flag home; 4-Team CTF with four bases." },
	{ "Objectives", "Domination", "teams", "Hold the zones: every held zone scores for your team." },
	{ "Objectives", "King of the Hill", "everyone", "Stand on the hill and keep the others off it." },
	{ "Objectives", "Autoball", "teams", "Car football: push the ball into the other team's goal." },
};
const char *schoolLessonTitles[SCHOOL_LESSONS] = {
	"Driving", "Braking", "Corners", "Handbrake", "NOS", "Terrain and lights", "Weapons", "Race"
};
const char *schoolOfferText = "The driving school teaches you the game in eight short lessons on a test site in the "
	"desert: driving, braking, the racing line, the handbrake, NOS, terrain and lights, weapons, and a first race "
	"against two bots. Each lesson takes a minute or two and gives you a medal.";
const char *schoolOfferNote = "You find it any time in the main menu: DRIVING SCHOOL.";

static void School_Style( wsTextStyle_t *s, wsFont_t font, float size, float lineHeight, float spacing, qboolean upper ) {
	s->font = font;
	s->size = size;
	s->lineHeight = lineHeight;
	s->spacing = spacing;
	s->uppercase = upper;
}

/* the offline setup's header: label, h1 and Back, then the steps (here the tabs) */
static void School_Header( schoolLayout_t *l, float width, float height, qboolean *desktop ) {
	wsTextStyle_t label, h1, h1em, mono;
	float main, titleW, top;

	*desktop = width >= 64.0f * REM && height >= 44.0f * REM;
	WS_LabelStyle( &label );
	School_Style( &mono, WS_MONO, 0.9f * REM, 16.0f, 0.0f, qfalse );
	l->pageWidth = width - WS_SCROLLBAR_GUTTER;
	main = l->pageWidth < 105.0f * REM ? l->pageWidth : 105.0f * REM;
	l->padX = WS_Clamp( REM, 0.04f * width, 5.0f * REM );
	l->padY = *desktop ? WS_Clamp( REM, 0.03f * height, 2.0f * REM ) : l->padX;
	l->contentX = ( l->pageWidth - main ) * 0.5f + l->padX;
	l->contentW = main - 2.0f * l->padX;

	l->h1Size = *desktop ? WS_Clamp( 3.0f * REM, 0.06f * width, 5.5f * REM ) : WS_Clamp( 3.0f * REM, 0.08f * width, 7.0f * REM );
	School_Style( &h1, WS_CONDENSED, l->h1Size, l->h1Size, 0.0f, qtrue );
	h1em = h1;
	h1em.font = WS_CONDENSED_ITALIC;
	titleW = WS_StyledWidth( &h1, "Learn to " ) + WS_StyledWidth( &h1em, "race." );
	if ( WS_StyledWidth( &label, "Q3RALLY / DRIVING SCHOOL" ) > titleW ) titleW = WS_StyledWidth( &label, "Q3RALLY / DRIVING SCHOOL" );
	l->labelY = l->padY;
	l->h1Y = l->padY + LU( WS_LABEL_LINE ) + WS_HEADING_MARGIN;
	top = l->h1Y + l->h1Size + WS_HEADING_MARGIN;
	l->back.w = WS_ButtonWidth( "Back to main menu" );
	l->back.h = WS_BUTTON_HEIGHT;
	if ( titleW + REM + l->back.w <= l->contentW ) {
		l->back.x = l->contentX + l->contentW - l->back.w;
		l->back.y = l->padY;
	} else {
		l->back.x = l->contentX;
		l->back.y = top + REM;
		top = l->back.y + l->back.h;
	}
	top += *desktop ? REM : 2.0f * REM;

	/* the tabs: like .offline-steps, gap 2rem */
	l->tabY = top;
	l->tabHit[0].x = l->contentX;
	l->tabHit[0].y = top - 4.0f;
	l->tabHit[0].w = WS_TextWidth( &mono, schoolTabs[0], strlen( schoolTabs[0] ) );
	l->tabHit[0].h = 24.0f;
	l->tabHit[1] = l->tabHit[0];
	l->tabHit[1].x = l->tabHit[0].x + l->tabHit[0].w + 2.0f * REM;
	l->tabHit[1].w = WS_TextWidth( &mono, schoolTabs[1], strlen( schoolTabs[1] ) );
	l->top = top + 16.0f + ( *desktop ? REM : 1.5f * REM );
}

static void School_LessonsLayout( schoolLayout_t *l, float width, float height, qboolean desktop ) {
	float gap = 1.5f * REM, column1, column2, pad, avail, rowGap = 0.5f * REM, leftH, rightH, y, bottom, marksW, blockH,
		learnH, marksH, room, numberW;
	qboolean twoColumns = width > 48.0f * REM, stacked;
	int i;

	bottom = height - l->padY;
	avail = bottom - l->top;
	if ( avail < 26.0f * REM ) avail = 26.0f * REM;
	if ( twoColumns ) {
		column1 = ( l->contentW - gap ) * 0.435f;
		if ( column1 < 20.0f * REM ) column1 = 20.0f * REM;
		column2 = l->contentW - gap - column1;
	} else {
		column1 = column2 = l->contentW;
	}
	pad = WS_Clamp( REM, 0.02f * width, 1.6f * REM );

	/* the list: the tally, then eight rows */
	l->left.x = l->contentX;
	l->left.y = l->top;
	l->left.w = column1;
	l->leftX = l->left.x + 1.0f + pad;
	l->leftW = column1 - 2.0f - 2.0f * pad;
	l->summaryY = 1.0f + pad;
	y = l->summaryY + WS_LABEL_LINE + 0.75f * REM;
	{
		float rowH = ( avail - y - pad - 1.0f - 7.0f * rowGap ) / 8.0f;
		rowH = WS_Clamp( 2.75f * REM, rowH, 3.6f * REM );
		School_Style( &l->numberStyle, WS_MONO, 1.15f * REM, 1.15f * REM, 0.0f, qfalse );
		School_Style( &l->rowTitleStyle, WS_CONDENSED, WS_Clamp( 1.05f * REM, 0.4f * rowH, 1.45f * REM ),
		              WS_Clamp( 1.05f * REM, 0.4f * rowH, 1.45f * REM ), 0.0f, qtrue );
		School_Style( &l->placeStyle, WS_BODY, 0.75f * REM, 0.95f * REM, 0.0f, qfalse );
		School_Style( &l->valueStyle, WS_MONO, REM, 1.2f * REM, 0.0f, qfalse );
		numberW = WS_TextWidth( &l->numberStyle, "00", 2 );
		l->rowTextX = 0.9f * REM + numberW + 0.9f * REM;
		l->rowTitleY = ( rowH - ( l->rowTitleStyle.lineHeight + 3.0f + l->placeStyle.lineHeight ) ) * 0.5f;
		l->rowPlaceY = l->rowTitleY + l->rowTitleStyle.lineHeight + 3.0f;
		l->medalSize = WS_Round( 0.52f * rowH );
		for ( i = 0; i < SCHOOL_LESSONS; i++ ) {
			l->row[i].x = l->leftX;
			l->row[i].w = l->leftW;
			l->row[i].y = y;
			l->row[i].h = rowH;
			y += rowH + ( i + 1 < SCHOOL_LESSONS ? rowGap : 0.0f );
		}
	}
	leftH = y + pad + 1.0f;

	/* the chosen lesson: label, title, the picture, what it teaches beside the marks, Start */
	l->right.x = twoColumns ? l->contentX + column1 + gap : l->contentX;
	l->right.w = column2;
	l->rightX = l->right.x + 1.0f + pad;
	l->rightW = column2 - 2.0f - 2.0f * pad;
	l->lessonLabelY = 1.0f + pad;
	School_Style( &l->titleStyle, WS_CONDENSED, WS_Clamp( 1.8f * REM, 0.03f * width, 3.2f * REM ),
	              WS_Clamp( 1.8f * REM, 0.03f * width, 3.2f * REM ), 0.0f, qtrue );
	l->titleY = l->lessonLabelY + WS_LABEL_LINE + 0.4f * REM;
	y = l->titleY + l->titleStyle.lineHeight + 0.9f * REM;
	School_Style( &l->learnStyle, WS_BODY, 0.95f * REM, 1.45f * 0.95f * REM, 0.0f, qfalse );
	/* the medals beside the text; under it when the column is narrow
	   (medal, name, value: 32px + 5.5rem + the widest value) */
	marksW = 13.0f * REM;
	if ( marksW > 0.45f * l->rightW ) marksW = 0.45f * l->rightW;
	stacked = marksW < 11.5f * REM;
	l->learnW = stacked ? l->rightW : l->rightW - marksW - 1.5f * REM;
	WS_Wrap( &l->learnStyle, l->learn, l->learnW, &l->learnLines );
	l->markLine = 1.7f * REM;
	learnH = WS_LABEL_LINE + 0.5f * REM + ( l->learnLines.count > 0 ? l->learnLines.count : 1 ) * l->learnStyle.lineHeight;
	marksH = WS_LABEL_LINE + 0.6f * REM + 3.0f * l->markLine;
	blockH = stacked ? learnH + 1.0f * REM + marksH : learnH > marksH ? learnH : marksH;
	/* the picture takes the room that is left, 16:9 at most */
	rightH = twoColumns ? leftH : 0.0f;
	room = ( rightH > 0.0f ? rightH : 1.0e6f ) - y - 1.0f - pad - WS_BUTTON_HEIGHT - 1.2f * REM - blockH - 0.9f * REM;
	l->shot.x = l->rightX;
	l->shot.y = y;
	l->shot.w = l->rightW;
	l->shot.h = WS_Round( l->rightW * 9.0f / 16.0f );
	if ( !twoColumns && l->shot.h > 12.0f * REM ) l->shot.h = 12.0f * REM;
	if ( room < l->shot.h ) l->shot.h = room;
	if ( l->shot.h < 5.0f * REM ) l->shot.h = 0.0f;
	if ( l->shot.h > 0.0f ) y += l->shot.h + 0.9f * REM;
	l->learnLabelY = y;
	l->learnY = y + WS_LABEL_LINE + 0.5f * REM;
	l->marksX = stacked ? l->rightX : l->rightX + l->rightW - marksW;
	l->marksLabelY = stacked ? y + learnH + 1.0f * REM : y;
	l->marksY = l->marksLabelY + WS_LABEL_LINE + 0.6f * REM;
	y += blockH + 1.2f * REM;
	if ( y + WS_BUTTON_HEIGHT + pad + 1.0f > rightH ) rightH = y + WS_BUTTON_HEIGHT + pad + 1.0f;
	if ( twoColumns && rightH > leftH ) leftH = rightH;
	l->start.x = l->rightX;
	l->start.w = WS_ButtonWidth( "Start lesson 8" );
	l->start.h = WS_BUTTON_HEIGHT;
	l->start.y = rightH - 1.0f - pad - WS_BUTTON_HEIGHT;
	l->placeX = l->start.x + l->start.w + REM;
	l->placeY = l->start.y + ( WS_BUTTON_HEIGHT - WS_BODY_LINE ) * 0.5f;

	/* place the sections */
	l->left.h = leftH;
	l->right.h = rightH;
	l->right.y = twoColumns ? l->top : l->top + leftH + 1.5f * REM;
	l->summaryY += l->left.y;
	for ( i = 0; i < SCHOOL_LESSONS; i++ ) l->row[i].y += l->left.y;
	l->lessonLabelY += l->right.y;
	l->titleY += l->right.y;
	l->shot.y += l->right.y;
	l->learnLabelY += l->right.y;
	l->learnY += l->right.y;
	l->marksLabelY += l->right.y;
	l->marksY += l->right.y;
	l->start.y += l->right.y;
	l->placeY += l->right.y;
	l->pageHeight = l->right.y + l->right.h + l->padY;
	if ( l->left.y + l->left.h + l->padY > l->pageHeight ) l->pageHeight = l->left.y + l->left.h + l->padY;
}

static void School_ModesLayout( schoolLayout_t *l, float width ) {
	float gap = 0.75f * REM, cardW, y, rowTop, rowH, cardsY;
	int cols = width >= 56.0f * REM ? 5 : 2, col = 0, g, i, lines, maxLines = 0, first = 0;

	l->cardPad = 0.9f * REM;
	School_Style( &l->cardTitleStyle, WS_CONDENSED, 1.15f * REM, 1.15f * REM, 0.0f, qtrue );
	School_Style( &l->cardTagStyle, WS_MONO, 0.7f * REM, 1.05f * REM, 0.1f * 0.7f * REM, qtrue );
	School_Style( &l->cardTextStyle, WS_BODY, 0.82f * REM, 1.3f * 0.82f * REM, 0.0f, qfalse );
	cardW = ( l->contentW - ( cols - 1 ) * gap ) / cols;
	for ( i = 0; i < SCHOOL_MODES; i++ ) {
		WS_Wrap( &l->cardTextStyle, schoolModes[i].text, cardW - 2.0f * l->cardPad - 2.0f, &l->cardLines[i] );
		if ( l->cardLines[i].count > maxLines ) maxLines = l->cardLines[i].count;
	}
	lines = maxLines > 0 ? maxLines : 1;
	rowH = 2.0f + 2.0f * l->cardPad + l->cardTitleStyle.lineHeight + 0.35f * REM + l->cardTagStyle.lineHeight + 0.4f * REM
		+ lines * l->cardTextStyle.lineHeight;

	/* a group starts a row; in five columns the arena shares the second row with the weapons */
	y = l->top;
	rowTop = y;
	for ( g = 0; g < SCHOOL_MODE_GROUPS; g++ ) {
		qboolean share = cols == 5 && g == 2;
		if ( !share || col + 3 > cols ) {
			if ( g > 0 ) rowTop += WS_LABEL_LINE + 0.5f * REM + rowH + 0.9f * REM;
			col = 0;
		}
		l->groupX[g] = l->contentX + col * ( cardW + gap );
		l->groupY[g] = rowTop;
		cardsY = rowTop + WS_LABEL_LINE + 0.5f * REM;
		for ( i = first; i < SCHOOL_MODES && !Q_stricmp( schoolModes[i].group, schoolModeGroups[g] ); i++ ) {
			if ( col >= cols ) {	/* wrap inside the group */
				col = 0;
				rowTop = cardsY + rowH + 0.75f * REM - WS_LABEL_LINE - 0.5f * REM;
				cardsY = rowTop + WS_LABEL_LINE + 0.5f * REM;
			}
			l->card[i].x = l->contentX + col * ( cardW + gap );
			l->card[i].y = cardsY;
			l->card[i].w = cardW;
			l->card[i].h = rowH;
			col++;
		}
		first = i;
	}
	l->play.w = WS_ButtonWidth( "Play offline" );
	l->play.h = WS_BUTTON_HEIGHT;
	if ( col < cols ) {
		/* the last row has room: Play offline in its free slot, the hint under it */
		l->play.x = l->contentX + col * ( cardW + gap );
		l->play.y = cardsY;
		l->hintX = l->play.x;
		l->hintY = cardsY + WS_BUTTON_HEIGHT + 0.6f * REM;
		l->hintW = cardW;
		y = cardsY + rowH;
	} else {
		y = rowTop + WS_LABEL_LINE + 0.5f * REM + rowH + 1.3f * REM;
		l->play.x = l->contentX;
		l->play.y = y;
		l->hintX = l->play.x + l->play.w + REM;
		l->hintY = y + ( WS_BUTTON_HEIGHT - WS_BODY_LINE ) * 0.5f;
		l->hintW = l->contentX + l->contentW - l->hintX;
		y += WS_BUTTON_HEIGHT;
	}
	l->pageHeight = y + l->padY;
}

void School_Layout( schoolLayout_t *l, float width, float height ) {
	qboolean desktop;

	School_Header( l, width, height, &desktop );
	if ( l->tab == SCHOOL_TAB_MODES ) School_ModesLayout( l, width );
	else School_LessonsLayout( l, width, height, desktop );
}

void School_OfferLayout( schoolOfferLayout_t *l, float width, float height ) {
	wsTextStyle_t label;
	float pad = 2.2f * REM, w, y, tileGap = 0.5f * REM, tileW, x;
	int i;

	WS_LabelStyle( &label );
	w = 58.0f * REM;
	if ( w > 0.92f * ( width - WS_SCROLLBAR_GUTTER ) ) w = 0.92f * ( width - WS_SCROLLBAR_GUTTER );
	l->box.w = w;
	l->box.x = ( width - WS_SCROLLBAR_GUTTER - w ) * 0.5f;
	l->x = l->box.x + 1.0f + pad;
	l->w = w - 2.0f - 2.0f * pad;
	School_Style( &l->titleStyle, WS_CONDENSED, WS_Clamp( 2.2f * REM, 0.04f * width, 3.2f * REM ),
	              WS_Clamp( 2.2f * REM, 0.04f * width, 3.2f * REM ), 0.0f, qtrue );
	School_Style( &l->textStyle, WS_BODY, 1.05f * REM, 1.55f * 1.05f * REM, 0.0f, qfalse );
	School_Style( &l->tileStyle, WS_CONDENSED, 0.85f * REM, 0.95f * REM, 0.0f, qtrue );

	y = 4.0f + pad;
	l->labelY = y;
	y += WS_LABEL_LINE + 0.6f * REM;
	l->titleY = y;
	y += l->titleStyle.lineHeight + 0.8f * REM;
	l->textY = y;
	WS_Wrap( &l->textStyle, schoolOfferText, l->w, &l->textLines );
	y += l->textLines.count * l->textStyle.lineHeight + 1.1f * REM;
	/* the eight lessons as tiles; two rows of four when narrow */
	{
		int perRow = l->w >= 48.0f * REM ? SCHOOL_OFFER_TILES : SCHOOL_OFFER_TILES / 2;
		/* number, then up to two lines of title */
		float tileH = 1.0f * REM + WS_LABEL_LINE + 4.0f + 2.0f * l->tileStyle.lineHeight;
		tileW = ( l->w - ( perRow - 1 ) * tileGap ) / perRow;
		for ( i = 0; i < SCHOOL_OFFER_TILES; i++ ) {
			x = l->x + ( i % perRow ) * ( tileW + tileGap );
			l->tile[i].x = x;
			l->tile[i].y = y + ( i / perRow ) * ( tileH + tileGap );
			l->tile[i].w = tileW;
			l->tile[i].h = tileH;
		}
		y += ( SCHOOL_OFFER_TILES / perRow ) * ( tileH + tileGap ) - tileGap + 1.2f * REM;
	}
	l->sepY = y;
	y += 1.0f + 1.2f * REM;
	l->go.x = l->x;
	l->go.y = y;
	l->go.w = WS_ButtonWidth( "Start the driving school" );
	l->go.h = WS_BUTTON_HEIGHT;
	l->later.x = l->go.x + l->go.w + REM;
	l->later.y = y;
	l->later.w = WS_ButtonWidth( "Later" );
	l->later.h = WS_BUTTON_HEIGHT;
	{
		wsTextStyle_t body;
		WS_BodyStyle( &body );
		l->never.w = 1.25f * REM + 0.6f * REM + WS_StyledWidth( &body, "Do not ask again" );
		l->never.h = WS_BODY_LINE;
		if ( l->later.x + l->later.w + 1.5f * REM + l->never.w <= l->x + l->w ) {
			l->never.x = l->x + l->w - l->never.w;
			l->never.y = y + ( WS_BUTTON_HEIGHT - WS_BODY_LINE ) * 0.5f;
			y += WS_BUTTON_HEIGHT;
		} else {
			l->never.x = l->x;
			l->never.y = y + WS_BUTTON_HEIGHT + 0.8f * REM;
			y = l->never.y + WS_BODY_LINE;
		}
	}
	y += 1.0f * REM;
	l->noteY = y;
	y += WS_BODY_LINE + pad + 1.0f;
	l->box.h = y;
	l->box.y = ( height - l->box.h ) * 0.42f;
	if ( l->box.y < REM ) l->box.y = REM;
	l->labelY += l->box.y;
	l->titleY += l->box.y;
	l->textY += l->box.y;
	for ( i = 0; i < SCHOOL_OFFER_TILES; i++ ) l->tile[i].y += l->box.y;
	l->sepY += l->box.y;
	l->go.y += l->box.y;
	l->later.y += l->box.y;
	l->never.y += l->box.y;
	l->noteY += l->box.y;
}
