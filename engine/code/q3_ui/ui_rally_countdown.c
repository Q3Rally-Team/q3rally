/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

The countdown to Q3Rally v1.0 on its 25th birthday (ui_rally_countdown.h).
Local time, no time zones: the birthday starts at midnight wherever the
player is. Seconds fit an int (a QVM has no 64-bit integers) for the whole
range used here.
*/

#include "ui_rally_countdown.h"

/* days since 1 January 1970 of a date of the Gregorian calendar */
static int Countdown_Days( int year, int month, int day ) {
	int era, yoe, doy, doe;

	if ( month <= 2 )
		year--;
	era = year / 400;	/* years after 1970 only: never negative */
	yoe = year - era * 400;
	doy = ( 153 * ( month + ( month > 2 ? -3 : 9 ) ) + 2 ) / 5 + day - 1;
	doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + doe - 719468;
}

countdownState_t UI_Countdown( int year, int month, int day, int hour, int minute, int second, int *seconds ) {
	int today = Countdown_Days( year, month, day );
	int birthday = Countdown_Days( Q3R_BIRTHDAY_YEAR, Q3R_BIRTHDAY_MONTH, Q3R_BIRTHDAY_DAY );
	int days = birthday - today;

	if ( seconds )
		*seconds = 0;
	if ( year < Q3R_FIRST_RELEASE_YEAR || month < 1 || month > 12 || day < 1 || day > 31 )
		return COUNTDOWN_NONE;	/* no clock */
	if ( days > 0 ) {
		/* no more than a year ahead: a wrong clock shows nothing */
		if ( days > 366 )
			return COUNTDOWN_NONE;
		if ( seconds )
			*seconds = days * 86400 - ( hour * 3600 + minute * 60 + second );
		return COUNTDOWN_RUNNING;
	}
	if ( -days < Q3R_BIRTHDAY_PARTY_DAYS )
		return COUNTDOWN_BIRTHDAY;
	return COUNTDOWN_NONE;
}
