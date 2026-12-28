/*
===========================================================================
Copyright (C) 2026 Q3Rally Team (Per Thormann - q3rally@gmail.com)

This file is part of q3rally source code.

q3rally source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================

The countdown on the main menu to Q3Rally v1.0 on the game's 25th birthday:
the first release came out on 2 March 2002. Pure date arithmetic, so the
tests can compile it on its own (tests/test_v1_countdown.py).
*/

#ifndef UI_RALLY_COUNTDOWN_H
#define UI_RALLY_COUNTDOWN_H

#define Q3R_FIRST_RELEASE_YEAR	2002
#define Q3R_BIRTHDAY_YEAR		2027	/* v1.0, 25 years */
#define Q3R_BIRTHDAY_MONTH		3		/* March */
#define Q3R_BIRTHDAY_DAY		2
#define Q3R_BIRTHDAY_PARTY_DAYS	30		/* the birthday wish stays up so long */

typedef enum {
	COUNTDOWN_NONE,			/* after the party: nothing on the menu */
	COUNTDOWN_RUNNING,		/* seconds to midnight of the birthday (local time) */
	COUNTDOWN_BIRTHDAY		/* the day and the weeks after it */
} countdownState_t;

/* the date as the calendar has it (year, month 1-12, day 1-31) and the time
 * of day; *seconds is the time left while COUNTDOWN_RUNNING */
countdownState_t UI_Countdown( int year, int month, int day, int hour, int minute, int second, int *seconds );

#endif
