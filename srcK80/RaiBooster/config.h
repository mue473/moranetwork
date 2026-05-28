/* ======================================================================= */
/*   config.h - config definition for booster project based on PIC18FxxK80 */
/*   (c) 2020 - 2026 Rainer Müller                                         */
/* ======================================================================= */

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _CONFIG_H
#define _CONFIG_H

// PIC clock system
#define OSCCLOCKFREQ	16000000
#define USEPICPLL		0

#if USEPICPLL == 1
	#define	_XTAL_FREQ	(OSCCLOCKFREQ * 4)
#else
	#define	_XTAL_FREQ	(OSCCLOCKFREQ)
#endif


// CAN interface
#define CANDATARATE     250000
#define CANTXQUEUESIZE  18


// USART interfaces and their queue sizes	HACK: for baudrate test
#define USART1RXSUPPORT 32
#define USART1TXSUPPORT 32


//  Railcom Handling
void railcomIntr(void);
#define ADDINTR if (PIR3bits.CCP2IF) railcomIntr()


#endif
