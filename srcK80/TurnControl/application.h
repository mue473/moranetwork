/* ======================================================================= */
/*   application.h - applic. for turncontrol project based on PIC18FxxK80  */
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

#ifndef _APPLICATION_H
#define _APPLICATION_H

/*********************************************************************
*         Parameters backed-up in the EEP with default values
*********************************************************************/
#define EEBYTE(n, v) uint8_t n;
#define EEWORD(n, v) uint16_t n;

struct sEepParms {
	#include "param.dat"
} eepParms;

#undef EEBYTE
#undef EEWORD

#ifdef EEPR_INIT

#define EEBYTE(n, v) __asm("\tdb\t" ___mkstr(v));
#define EEWORD(n, v) __asm("\tdw\t" ___mkstr(v));

	__asm("\tpsect eeprom_data,class=EEDATA,noexec");
	#include "param.dat"

#if _EEPROMSIZE < 256
	#error("EEPROM space too small");
#endif

#endif		// EEPR_INIT

/*********************************************************************
*                        Function Prototypes
*********************************************************************/
void initApplication(void);
void execperiodic(void);
void canError(void);


#endif		// _APPLICATION_H
