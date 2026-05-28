/* ======================================================================= */
/*   eep.h - EEPROM-Handling for projects based on PIC18FxxK80             */
/*   (c) 2014 - 2020 Rainer Müller                                         */
/* ======================================================================= */

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/


#ifndef __EEP_H
#define __EEP_H

#include <xc.h>

/*********************************************************************
*                        Function Prototypes
*********************************************************************/
void busy_eep(void);
void eep_write(unsigned int badd, unsigned char bdat);
unsigned char eep_read(unsigned int badd);


#endif
