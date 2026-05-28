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


#ifndef _UART_H
#define _UART_H

#define BAUDDIV(b) (((_XTAL_FREQ / 4 + (b) / 2) / (b)) - 1)
#include <stdbool.h>

/*  Channel 1 */
void initSer1(uint16_t baudrate, bool enable);
void clearSerRx1(bool enable);
int16_t statusSerRx1(void);
uint8_t readSer1(uint8_t* buf, uint8_t num);
uint8_t writeSer1(const uint8_t* buf, uint8_t num);

/*  Channel 2 */


#endif  // _UART_H
