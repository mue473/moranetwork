/* ======================================================================= */
/*   angpos.h - Angle position sensor handling for projects based on       */
/*   PIC18FxxK80   (c) 2026 Rainer Müller    	                           */
/* ======================================================================= */

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _ANGPOS_H
#define _ANGPOS_H

/***************************************************************************
*                        Definitions
****************************************************************************/

#define	APSFAIL	0xFF

enum E_ANGDECODER {E_UNKNOWN, E_AS5600, E_MT6701} angtyp;

extern int8_t rdres;

/***************************************************************************
*                        Function Prototypes
****************************************************************************/

uint8_t rdAngPos(uint16_t *ang);

uint8_t probeAngPos(void);


#endif		// _ANGPOS_H
