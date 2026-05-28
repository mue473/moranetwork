/* ======================================================================= */
/*   eep.c - EEPROM-Handling for projects based on PIC18FxxK80             */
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


#include "eep.h"

#if _EEPROMSIZE > 0
/********************************************************************
*     Function Name:    Busy_eep                                    *
*     Return Value:     None										*
*     Parameters:       None										*
*     Description:      Checks & waits the status of WR bit in 		*
						EECON1 register     						*
********************************************************************/
void busy_eep ( void )
{
	while(EECON1bits.WR);
}


/********************************************************************
*     Function Name:    eep_write                                   *
*     Return Value:     None										*
*     Parameters:       unsigned int add, unsigned char data        *
*     Description:      Write single byte to Internal EEP           *
********************************************************************/
void eep_write( unsigned int badd, unsigned char bdat )
{
	char GIE_BIT_VAL = 0;
#if	_EEPROMSIZE > 256
	EEADRH = (badd >> 8) & 0x03;
#endif
	EEADR = (badd & 0x0ff);
	EEDATA = bdat;
  	EECON1bits.EEPGD = 0;
	EECON1bits.CFGS = 0;
	EECON1bits.WREN = 1;
	GIE_BIT_VAL = INTCONbits.GIE;
	INTCONbits.GIE = 0;
	EECON2 = 0x55;
	EECON2 = 0xAA;
	EECON1bits.WR = 1;
	while(EECON1bits.WR);				//Wait till the write completion
	INTCONbits.GIE = GIE_BIT_VAL;
	EECON1bits.WREN = 0;
}


/********************************************************************
*     Function Name:    eep_read                                 *
*     Return Value:     contents of EEDATA register                *
*     Parameters:       unsigned int add                           *
*     Description:      Read single byte from Internal EEP         *
********************************************************************/
unsigned char eep_read( unsigned int badd )
{
#if	_EEPROMSIZE > 256
	EEADRH = (badd >> 8) & 0x03;
#endif
	EEADR = (badd & 0x0ff);
  	EECON1bits.CFGS = 0;
	EECON1bits.EEPGD = 0;
	EECON1bits.RD = 1;
	Nop();							//Nop may be required for latency at high frequencies
	Nop();							//Nop may be required for latency at high frequencies
	return ( EEDATA );              // return with read byte
}

#endif
