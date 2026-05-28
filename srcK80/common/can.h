/* ======================================================================= */
/*   can.h - CAN-Handling for projects based on PIC18FxxK80                */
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

#ifndef _CAN_H
#define _CAN_H

/*********************************************************************
*                             Structures
*********************************************************************/
// can frame adapted to ECAN of PIC18FxxK80
struct can_frame { uint8_t sidh, sidl, eidh, eidl, dlc, data[8]; };

// Identifier for filters and masks
union uIdentifier {
	unsigned long sideid;
	struct { uint8_t eidl, eidh, sidl, sidh; } s;
};

struct sFilter {
	union uIdentifier id;
	uint8_t masksel;
};

/*********************************************************************
*                        Function Prototypes
*********************************************************************/
void InitCAN(uint8_t, union uIdentifier *, uint8_t, struct sFilter *);

void CANqueueTx(const struct can_frame *txf);
void CAN_Transmit(void);

uint8_t CAN_Receive(uint8_t maxbufs);	// returns link communication status
void handleRXCAN(struct can_frame *rxf);


#endif		// _CAN_H
