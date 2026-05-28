/* ======================================================================= */
/*   i2c.h - I2C-Handling for projects based on PIC18FxxK80                */
/*   (c) 2026 Rainer Müller    	                                           */
/* ======================================================================= */

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef _I2C_H
#define _I2C_H

/***************************************************************************
*                        Definitions
****************************************************************************/

#define I2C_NOTIDLE		-1
#define I2C_NOTXACK		-2
#define I2C_NORXACK		-3

/***************************************************************************
*                        Function Prototypes
****************************************************************************/

void InitI2C(void);

int8_t I2C_Transfer(uint8_t i2caddr, uint8_t ntx, uint8_t nrx, uint8_t *buf);


#endif		// _I2C_H
