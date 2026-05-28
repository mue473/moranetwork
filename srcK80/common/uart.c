/* ======================================================================= */
/*   uart.c - UART-Handling for mobnet project based on PIC18FxxK80        */
/*   (c) 2014 - 2026 Rainer Müller                                         */
/* ======================================================================= */

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/


#include <xc.h>				/* XC8 General Include File */
#include <stdint.h>			/* For uint8_t definition */
#include "config.h"
#include "uart.h"

/******************************************************************************/
/* Definitions of the queues                                                  */
/******************************************************************************/
#ifdef USART1RXSUPPORT
	static uint8_t serrx1buf[USART1RXSUPPORT];
	static uint8_t serrx1wr, serrx1rd, serrx1sta;
#endif

#ifdef USART1TXSUPPORT
	static uint8_t sertx1buf[USART1TXSUPPORT];
	static uint8_t sertx1wr, sertx1rd;
#endif

/******************************************************************************/
/* Reception                                                                  */
/******************************************************************************/
#ifdef USART1RXSUPPORT
	void clearSerRx1(bool enable)
	{
		RC1IE = 0;
		uint8_t dummy = RCREG1;
		serrx1wr = serrx1rd = serrx1sta = 0;
		RC1IE = enable;
	}

	int16_t statusSerRx1(void)
	{
		if (serrx1sta) return (int16_t) (0xFF00 + serrx1sta);	// error code
		return ((serrx1wr >= serrx1rd) ? (serrx1wr - serrx1rd) :
									(USART1RXSUPPORT - serrx1rd + serrx1wr));
	}

	uint8_t readSer1(uint8_t* buf, uint8_t num)
	{
		uint8_t i;

		for(i = 0; i < num; i++) {
			if(serrx1wr != serrx1rd) {
				buf[i] = serrx1buf[serrx1rd++];
				if (serrx1rd >= USART1RXSUPPORT) serrx1rd = 0;
			}
			else break;		// if queue is read completely
		}
		return i;
	}
#endif

/******************************************************************************/
/* Initialisation                                                             */
/******************************************************************************/
#if defined USART1RXSUPPORT || defined USART1TXSUPPORT
	void initSer1(uint16_t baudrate, bool enable)
	{
		BAUDCON1 = 0x08;	// normal polarity, 16 Bit baud rate
		SPBRG1 = baudrate & 0xFF;
		SPBRGH1 = baudrate >> 8;
		TXSTA1 = 0x04;		// async 8 bit, high baud rate
		RCSTA1 = 0x80;		// SPEN = enable Pins
	#ifdef USART1TXSUPPORT
		sertx1wr = sertx1rd = 0;
		TXEN1 = 1;
	#endif
	#ifdef USART1RXSUPPORT
		clearSerRx1(enable);
		CREN1 = 1;
	#endif
	}
#endif

/******************************************************************************/
/* Transmit                                                                   */
/******************************************************************************/
#ifdef USART1TXSUPPORT
	uint8_t writeSer1(const uint8_t* buf, uint8_t num)
	{
		uint8_t i;

		for(i = 0; i < num; i++) {
			sertx1buf[sertx1wr++] = buf[i];
			if (sertx1wr >= USART1TXSUPPORT) sertx1wr = 0;
		}
		TXIE = 1;
		return i;
	}
#endif

/******************************************************************************/
/* High-priority services Interrupt Routine                                   */
/******************************************************************************/
void __interrupt(high_priority) high_pri_isr(void)
{
#ifdef ADDINTR
	// process any other high priority interrupt here
	ADDINTR;
#endif
#ifdef USART1RXSUPPORT
	if (RC1IE && RC1IF) {
		serrx1sta |= (RCSTA1 & 6U);					// framing / overflow
		serrx1buf[serrx1wr++] = RCREG1;
		if (serrx1wr >= USART1RXSUPPORT) serrx1wr = 0;
		if (serrx1wr == serrx1rd) serrx1sta |= 1;	// queue overflow
	}
#endif
#ifdef USART1TXSUPPORT
	if (TXIE && TXIF) {
		if (sertx1rd != sertx1wr) {
			TXREG1 = sertx1buf[sertx1rd++];
			if (sertx1rd >= USART1TXSUPPORT) sertx1rd = 0;
		}
		if (sertx1rd == sertx1wr) TXIE = 0;			// queue empty
	}
#endif
}
