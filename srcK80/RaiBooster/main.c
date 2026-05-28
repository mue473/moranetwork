/* ======================================================================= */
/*   main.c - main program for booster project based on PIC18FxxK80        */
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


#include <xc.h>
#include <stdint.h>

// CONFIG1L
#pragma config RETEN = OFF      // VREG Sleep Enable bit (Ultra low-power regulator is Disabled (Controlled by REGSLP bit))
#pragma config INTOSCSEL = HIGH // LF-INTOSC Low-power Enable bit (LF-INTOSC in High-power mode during Sleep)
#pragma config SOSCSEL = HIGH   // SOSC Power Selection and mode Configuration bits (High Power SOSC circuit selected)
#pragma config XINST = OFF      // Extended Instruction Set (Disabled)

// CONFIG1H
#pragma config FOSC = HS1       // HS oscillator (Medium power, 4 MHz - 16 MHz)
#pragma config PLLCFG = OFF     // PLL x4 Enable bit (Disabled)
#pragma config FCMEN = OFF      // Fail-Safe Clock Monitor (Disabled)
#pragma config IESO = OFF       // Internal External Oscillator Switch Over Mode (Disabled)

// CONFIG2L
#pragma config PWRTEN = OFF     // Power Up Timer (Disabled)
#pragma config BOREN = SBORDIS  // Brown Out Detect (Enabled in hardware, SBOREN disabled)
#pragma config BORV = 3         // Brown-out Reset Voltage bits (1.8V)
#pragma config BORPWR = ZPBORMV // BORMV Power level (ZPBORMV instead of BORMV is selected)

// CONFIG2H
#pragma config WDTEN = SWDTDIS  // Watchdog Timer (WDT enabled in hardware; SWDTEN bit disabled)
#pragma config WDTPS = 1048576  // Watchdog Postscaler (1:1048576)

// CONFIG3H
#pragma config CANMX = PORTB    // ECAN Mux bit (ECAN TX and RX pins are located on RB2 and RB3, respectively)
#pragma config MSSPMSK = MSK7   // MSSP address masking (7 Bit address masking mode)
#pragma config MCLRE = ON       // Master Clear Enable (MCLR Enabled, RE3 Disabled)

// CONFIG4L
#pragma config STVREN = ON      // Stack Overflow Reset (Enabled)
#pragma config BBSIZ = BB2K     // Boot Block Size (2K word Boot Block size)

// CONFIG5L
#pragma config CP0 = OFF        // Code Protect 00800-03FFF (Disabled)
#pragma config CP1 = OFF        // Code Protect 04000-07FFF (Disabled)
#pragma config CP2 = OFF        // Code Protect 08000-0BFFF (Disabled)
#pragma config CP3 = OFF        // Code Protect 0C000-0FFFF (Disabled)

// CONFIG5H
#pragma config CPB = OFF        // Code Protect Boot (Disabled)
#pragma config CPD = OFF        // Data EE Read Protect (Disabled)

// CONFIG6L
#pragma config WRT0 = OFF       // Table Write Protect 00800-03FFF (Disabled)
#pragma config WRT1 = OFF       // Table Write Protect 04000-07FFF (Disabled)
#pragma config WRT2 = OFF       // Table Write Protect 08000-0BFFF (Disabled)
#pragma config WRT3 = OFF       // Table Write Protect 0C000-0FFFF (Disabled)

// CONFIG6H
#pragma config WRTC = OFF       // Config. Write Protect (Disabled)
#pragma config WRTB = OFF       // Table Write Protect Boot (Disabled)
#pragma config WRTD = OFF       // Data EE Write Protect (Disabled)

// CONFIG7L
#pragma config EBTR0 = OFF      // Table Read Protect 00800-03FFF (Disabled)
#pragma config EBTR1 = OFF      // Table Read Protect 04000-07FFF (Disabled)
#pragma config EBTR2 = OFF      // Table Read Protect 08000-0BFFF (Disabled)
#pragma config EBTR3 = OFF      // Table Read Protect 0C000-0FFFF (Disabled)

// CONFIG7H
#pragma config EBTRB = OFF      // Table Read Protect Boot (Disabled)

// ID locations - only for test, for production numers have to be individual
#pragma config IDLOC0 = 6,	IDLOC1 = 5,	 IDLOC2 = 4,	IDLOC3 = 3
#pragma config IDLOC4 = 0,	IDLOC5 = 1,	 IDLOC6 = 13,	IDLOC7 = 9


#include "config.h"
#include "can.h"
#include "uart.h"
#include "application.h"


volatile uint8_t flag10ms;
unsigned char DCC[] = { 0x55, 0x55, 0x55, 0xC6, 0xC6, 0xC6, 0xC6, 0x56 };


void main(void)
{
	// adjust oscillator and clock system
	OSCCON = 0x70;      // internal RC running 16 MHz
	#if USEPICPLL == 1
		PLLEN = 1;		// for x4 => 64 MHz
	#endif

	// configure Pins and Ports
	//		 7		 6		 5		 4		 3		 2		 1		 0
	// A:	CLKI	CLKO	---		na.		AIN3	AIN2	AIN1	CVREF
	// B:	PGD		PGC		cutout	---		CANRX	CANTX	RB1		RB0
	// C:	RX1		TX1		---		---		(REFO)	railsig	---		---
	CIOCON = 0x20;		// CANTX push-pull

	// Port A
	ANCON0 = 0xF;		// use AN0 ... 3
	
	// Port B
	ANCON1 = 0;			// all signals are digital
	TRISB = 0b11011000; // PB5, PB2, PB1 and PB0 are outputs
	RBPU = 0;
	WPUB = 0xFF;

	// Port C
	ROON = 1;			// use RC3/REFO as clock output for test

	// A/D-Converter
	ADCON0 = 0x01;		// activate
	ADCON1 = 0x20;		// use Vref = 2V and VSS as base
	ADCON2 = 0xA6;		// right justified, 8T acquisition, clock/64

	// Timer 2 as base for 1ms interrupt
	PR2 = (OSCCLOCKFREQ / 64000) - 1;
	T2CON = 0x7C + USEPICPLL;
	TMR2IF = 0;
	TMR2IE = 1;
	TMR2IP = 0;

	initApplication();
	initRailcom();
	initSer1(BAUDDIV(19200), true);			// HACK: for cutout test

	// Interrupt Handling
	IPEN = 1;			// use priorized interrupts
	GIEL = 1;			// enable low prio interrupts
	ei();				// enable all interrupts

	// main process loop
	while (1) {

		// execute every 10ms
		if (flag10ms) {
			flag10ms = 0;
			execperiodic();
			writeSer1((uint8_t *)DCC, 8);	// HACK: for cutout test
//            int16_t st = statusSerRx1();
		}

		// CAN message transfer
		if (CAN_Receive(8) & 0x38)
			canError();
		CAN_Transmit();
	}
}

void __interrupt(low_priority) low_pri_isr(void)
{
	static uint8_t tick1ms;

	if (TMR2IE && TMR2IF) {
		TMR2IF=0;
		if (++tick1ms >= 10) {
			tick1ms = 0;
			flag10ms = 1;
		}
	}
	// process any other low priority sources here
}
