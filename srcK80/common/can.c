/* ======================================================================= */
/*   can.c - CAN-Handling for projects based on PIC18FxxK80                */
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


/*********************************************************************
*                            Includes
*********************************************************************/
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "config.h"
#include "can.h"


/*********************************************************************
*                            Variables
*********************************************************************/
static struct can_frame transmitCANbuf[CANTXQUEUESIZE];
static uint8_t cantxwr, cantxrd;


/*********************************************************************
*                       Configure the CAN Module
*********************************************************************/
void InitCAN(uint8_t nrmasks, union uIdentifier * mask,
				uint8_t nrfilters, struct sFilter * filter)
{
	// Enter CAN module into config mode
	CANCON = 0x80;    //REQOP<2:0>=100
	while(!(CANSTATbits.OPMODE == 0x04));

	// Enter CAN module into Mode 2
	ECANCON = 0x80;

	// Initialize CAN Timing
	BRGCON1 = 0x80 + (_XTAL_FREQ / CANDATARATE / 32) - 1;
	BRGCON2 = 0xB8; //1011 1000  //SEG2PHTS 1  sampled once  PS1=8TQ  PropagationT 1TQ
	BRGCON3 = 0x05; //0000 0101  //PS2  6TQ

	// Setup Programmable buffers
	BSEL0 = 0x00;				//  B0 to B5 are receive buffers

	// Initialize Receive Masks
	switch (nrmasks) {
		case 3: RXF15EIDH = mask[2].s.eidh;		// if 3 masks
				RXF15EIDL = mask[2].s.eidl;
				RXF15SIDH = mask[2].s.sidh;
				RXF15SIDL = mask[2].s.sidl;

		case 2: RXM1EIDH = mask[1].s.eidh;		// if 2 or 3 masks
				RXM1EIDL = mask[1].s.eidl;
				RXM1SIDH = mask[1].s.sidh;
				RXM1SIDL = mask[1].s.sidl;

		case 1: RXM0EIDH = mask[0].s.eidh;		// if 1, 2, or 3 masks
				RXM0EIDL = mask[0].s.eidl;
				RXM0SIDH = mask[0].s.sidh;
				RXM0SIDL = mask[0].s.sidl;
	}

	// Enable Filters
	RXFCON0 = 0xFFU >> (8 - nrfilters);
	RXFCON1 = 0x00;     //Disable 8 to 15

	// Initialize Receive Filters and assign Filters to Masks
	switch (nrfilters) {
		case 7: MSEL1bits.FIL6 = filter[6].masksel; // if 7 filters
				RXF6EIDH = filter[6].id.s.eidh;
				RXF6EIDL = filter[6].id.s.eidl;
				RXF6SIDH = filter[6].id.s.sidh;
				RXF6SIDL = filter[6].id.s.sidl;

		case 6: MSEL1bits.FIL5 = filter[5].masksel; // if min 6 filters
				RXF5EIDH = filter[5].id.s.eidh;
				RXF5EIDL = filter[5].id.s.eidl;
				RXF5SIDH = filter[5].id.s.sidh;
				RXF5SIDL = filter[5].id.s.sidl;

		case 5: MSEL1bits.FIL4 = filter[4].masksel; // if min 5 filters
				RXF4EIDH = filter[4].id.s.eidh;
				RXF4EIDL = filter[4].id.s.eidl;
				RXF4SIDH = filter[4].id.s.sidh;
				RXF4SIDL = filter[4].id.s.sidl;

		case 4: MSEL0bits.FIL3 = filter[3].masksel; // if min 4 filters
				RXF3EIDH = filter[3].id.s.eidh;
				RXF3EIDL = filter[3].id.s.eidl;
				RXF3SIDH = filter[3].id.s.sidh;
				RXF3SIDL = filter[3].id.s.sidl;

		case 3: MSEL0bits.FIL2 = filter[2].masksel; // if min 3 filters
				RXF2EIDH = filter[2].id.s.eidh;
				RXF2EIDL = filter[2].id.s.eidl;
				RXF2SIDH = filter[2].id.s.sidh;
				RXF2SIDL = filter[2].id.s.sidl;

		case 2: MSEL0bits.FIL1 = filter[1].masksel; // if min 2 filters
				RXF1EIDH = filter[1].id.s.eidh;
				RXF1EIDL = filter[1].id.s.eidl;
				RXF1SIDH = filter[1].id.s.sidh;
				RXF1SIDL = filter[1].id.s.sidl;

		case 1: MSEL0bits.FIL0 = filter[0].masksel; // if min 1 filter
				RXF0EIDH = filter[0].id.s.eidh;
				RXF0EIDL = filter[0].id.s.eidl;
				RXF0SIDH = filter[0].id.s.sidh;
				RXF0SIDL = filter[0].id.s.sidl;
	}

	// Enter CAN module into normal mode
	CANCON = 0x00;
	while(!(CANSTATbits.OPMODE == 0x00));
}


/*********************************************************************
*                Check the buffers, if they have messages
*********************************************************************/
volatile uint8_t * canRXchannels[] = {
	&RXB0CON, &RXB1CON, &B0CON, &B1CON, &B2CON, &B3CON, &B4CON, &B5CON };

uint8_t CAN_Receive(uint8_t maxbufs)
{
	do {
		volatile uint8_t * srcptr = canRXchannels[CANCON & 0x07U];
		if ((*srcptr & 0x80) == 0) break;

		handleRXCAN((struct can_frame *)(srcptr+1));
		*srcptr = 0;		// buffer available again
	}
	while (--maxbufs > 0);
	return COMSTAT;			// returns link communication status
}


/*********************************************************************
* Enqueue Transmit Mesaages
*********************************************************************/
void CANqueueTx(const struct can_frame *txf)
{
	memcpy(&transmitCANbuf[cantxwr], txf, sizeof(struct can_frame));
	if (++cantxwr >= CANTXQUEUESIZE) cantxwr = 0;
}


/*********************************************************************
* Transmit Mesaage from Queue
*********************************************************************/
void CAN_Transmit(void)
{
	if (TXB0CONbits.TXREQ == 0) {
		if (cantxrd != cantxwr) {
			memcpy((void *)&TXB0SIDH, &transmitCANbuf[cantxrd],
											sizeof(struct can_frame));
			if (++cantxrd >= CANTXQUEUESIZE) cantxrd = 0;
			TXB0CONbits.TXREQ = 1; 		//Set buffer ready for transmission
		}
	}
}
