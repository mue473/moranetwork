/* ======================================================================= */
/*   angpos.c - Angle position sensor handling for projects based on       */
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


/*********************************************************************
*                            Includes
*********************************************************************/
#include <xc.h>
#include <stdint.h>
#include "angpos.h"
#include "i2c.h"


/*********************************************************************
*                            Variables
*********************************************************************/
int8_t rdres;


/*********************************************************************
*                       Read raw Angle and Status
*********************************************************************/
uint8_t rdAngPos(uint16_t *ang)
{
	uint8_t buf[4];

	switch (angtyp) {
	case E_AS5600:	buf[0] = 0xB;
					rdres = I2C_Transfer(0x36, 1, 3, buf);
					if (rdres != 4) return APSFAIL;
					if (ang) *ang = (uint16_t)((buf[2] << 12) | buf[3] << 4);
					return ((buf[1] ^ 0x20) & 0x38);
	case E_MT6701:	buf[0] = 3;
					rdres = I2C_Transfer(6, 1, 3, buf);
					if (rdres != 4) return APSFAIL;
					if (ang) *ang = (uint16_t)((buf[1] << 8) | buf[2]);
					return (buf[3] & 0xB);
	default:		return E_UNKNOWN;
	}
}


/*********************************************************************
*                       Check which sensor is used
*********************************************************************/
uint8_t probeAngPos(void)
{
	uint8_t err;

	angtyp = E_AS5600;
	err = rdAngPos(NULL);
	if (err != APSFAIL) return err;

	angtyp = E_MT6701;
	err = rdAngPos(NULL);
	if (err != APSFAIL) return err;

	return APSFAIL;
}
