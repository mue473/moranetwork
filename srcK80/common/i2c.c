/* ======================================================================= */
/*   i2c.c - I2C-Handling for projects based on PIC18FxxK80                */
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


/*********************************************************************
*                            Includes
*********************************************************************/
#include <xc.h>
#include <stdint.h>
#include "config.h"
#include "i2c.h"


/*********************************************************************
*                       Configure the I2C Module
*********************************************************************/
void InitI2C(void)
{
	SSPCON1 = 0x08;					// select master mode
	SSPADD  = (_XTAL_FREQ / I2CDATARATE / 4) - 1;	// baud rate
}


/*********************************************************************
* Transfer Message to / from I2C slave device
*********************************************************************/
int8_t I2C_Transfer(uint8_t i2caddr, uint8_t ntx, uint8_t nrx, uint8_t *buf)
{
	int8_t n = 0;

	if ((PORTC & 0x18) != 0x18) return I2C_NOTIDLE;
	SSPCON1bits.SSPEN = 1;			// Enable I2C
	if (ntx) {
		SSPCON2bits.SEN = 1;		// Send START condition
		while (SSPCON2bits.SEN);	// Wait for the end of the START condition
		PIR1bits.SSPIF = 0;
		SSPBUF = i2caddr * 2;		// Send address for write
		while (!PIR1bits.SSPIF);	// Wait until buffer sent
		if (SSPCON2bits.ACKSTAT) n = I2C_NOTXACK;
		else for (n = 0; n < ntx; n++) {
			SSPBUF = buf[n];      	// Write one byte of data
			while (SSPSTATbits.BF);	// Wait until buffer sent
		}
		SSPCON2bits.PEN = 1;		// Send STOP condition
		while (SSPCON2bits.PEN);	// Wait for the end of the STOP condition
		if (n < 0) {
			SSPCON1bits.SSPEN = 0;	// Disable I2C
			return n;
		}
	}
	if (nrx) {
		SSPCON2bits.SEN = 1;		// Send START condition
		while (SSPCON2bits.SEN);	// Wait for the end of the START condition
		PIR1bits.SSPIF = 0;
		SSPBUF = i2caddr * 2 + 1;	// Send address for read
		while (!PIR1bits.SSPIF);	// Wait until buffer sent
		if (SSPCON2bits.ACKSTAT) n = I2C_NORXACK;
		else for (; n < (ntx + nrx); n++) {
			SSPCON2bits.RCEN = 1;	// Start receive mode
			while (!SSPSTATbits.BF);// Wait until buffer filled
			buf[n] = SSPBUF;		// Read one byte of data
			SSPCON2bits.ACKDT = n < (ntx + nrx - 1)	? 0 : 1; // Send ACK or NACK
			SSPCON2bits.ACKEN = 1;
			while (SSPCON2bits.ACKEN);
		}
		SSPCON2bits.PEN = 1;		// Send STOP condition
		while (SSPCON2bits.PEN);	// Wait for the end of the STOP condition
	}
	SSPCON1bits.SSPEN = 0;			// Disable I2C
	return n;
}
