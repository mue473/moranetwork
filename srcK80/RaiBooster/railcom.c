/* ======================================================================= */
/*   railcom.c - railcom handling for booster project based on PIC18FxxK80 */
/*   (c) 2026 Rainer Müller                                                */
/* ======================================================================= */

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/


#include <xc.h>
#include "config.h"

#define CCPCLKS(x) ((OSCCLOCKFREQ / 8000000) * x)
#define CUTBEGIN CCPCLKS(26)
#define CUTTIME  CCPCLKS(450)

//	HW Configuration:
//	timer3	->	capture2	<-	RC2
//	timer3	->	compare5	->	RB5

void initRailcom(void)
{
	CCP2CON = 4;			// capture2 edge mode
	CCPTMRS = 0x12;			// capture2 + compare5 use timer3
	T3CON = 0x13 + USEPICPLL * 0x20;	// inc @ 2MHz
	T3GCON = 0;
	PIE3bits.CCP2IE = 1;	// enable capture2 interupt
}

enum { E_IDLE, E_HSYNC, E_DATA, E_TERM };
static uint8_t dat, check, edges, status = E_IDLE;
static uint16_t oldcap;
extern uint8_t railsig;

void railcomIntr(void)
{
	uint16_t capval = (uint16_t)(CCPR2H << 8) | CCPR2L;
	uint16_t diff = capval - oldcap;
	oldcap = capval;
	uint8_t lpulse = (diff > CCPCLKS(82)) ? 1 : 0;	// limit 82µs

	if ((status == E_TERM) && (lpulse == 0)) {	// within 20µs from interrupt!
		capval += CUTBEGIN;
		CCPR5H = HIGH_BYTE(capval);
		CCPR5L = LOW_BYTE(capval);
		CCP5CON = 8;			// compare mode: activate cutout High @ RB5
	}
	edges++;
	switch (status) {
		case E_IDLE:	if (lpulse) {
							if (edges >= 24) status = E_HSYNC;
							else edges = 0;
						}
						break;
		case E_HSYNC:	edges = 0;
						if (lpulse) {
							status = E_DATA;
							check = 0;
						}
						else status = E_IDLE;
						break;
		case E_DATA:	switch (edges) {
							case 17:	check ^= dat;
										if ((lpulse == 0) && (check == 0)) {
											status = E_TERM;
											PIR4bits.CCP5IF = 0;
										}
										break;
							case 18:	edges = 0;
										break;
							default:	if (edges & 1) {
											dat <<= 1;
											if (lpulse == 0) dat++;
										}
						}
						break;
		case E_TERM:	if (lpulse == 0) {
							while (PIR4bits.CCP5IF == 0);	// wait for cutout
							capval += CUTTIME;
							CCPR5H = HIGH_BYTE(capval);
							CCPR5L = LOW_BYTE(capval);
							CCP5CON = 9;	// finalyze cutout High @ RB5
						}
						status = E_IDLE;
						edges = 0;
						break;
	}
	railsig = 0;
	CCP2CON ^= 1;			// change expected edge
	PIR3bits.CCP2IF = 0;	// clear capture interupt
}
