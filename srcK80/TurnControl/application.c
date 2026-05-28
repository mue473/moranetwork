/* ======================================================================= */
/*   application.c - applic. for turncontrol project based on PIC18FxxK80  */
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
#include <string.h>
#include "config.h"
#include "can.h"
#include "eep.h"
#include "angpos.h"
#define EEPR_INIT
#include "application.h"


struct can_frame txframe, fbframe;
static short measval[3];
uint8_t  unexpected = 0;	// HACK: for debugging
static uint8_t commtime, seekstate, seekbytes, turnccw;
static enum {NOCOMM, NOINPSIG, SWBOFF, SWBON, OVERLOAD} powerstate;
const unsigned char PATTERN[] = {0x0A, 0x33, 0x0F, 0xFF, 0x55}; 

enum E_SYSCMD {OLOAD = 0xA, MSEEK = 0x30, RESET = 0x80};

// CAN filter and mask values to reduce processor load
union uIdentifier u_cancomm_mask[] = {0xFE7F0380L,		0xFF3F0380L};
struct sFilter u_cancomm_filter[] = {{0x00080300L, 0}, {0x006A0300L, 1},
									 {0x002E0300L, 0}, {0x010A0300L, 1}};

// device data in NW order   <-------- UID ------->  <- vers ->  < turnctl >
unsigned char M_DEV_ID[] = { 0x00, 0x00, 0x00, 0x00, 0x1A, 0x04, 0x54, 0x54 };

// device description (index 0)
unsigned char M_DEV_STAT[][8] = {
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
	{"66520\0\0"}, 		{"turnctl"},
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

// send single status message via CAN
/*void send_status(enum E_SYSCMD cmd, uint8_t d5)
{
	memcpy(txframe.data, M_DEV_ID, 4);
	txframe.data[4] = (uint8_t) cmd;
	txframe.data[5] = d5;
	if (cmd == MSEEK) txframe.sidl = 8;		// command
	else {	
		txframe.sidl = 9;					// response
		txframe.dlc = 6;
	}
	txframe.sidh = 0;
	CANqueueTx(&txframe);
}	*/

// send data blocks via CAN
static void send_datablock(const unsigned char (*info)[8], uint8_t nmbr)
{
	struct can_frame frame;
	frame.dlc = 8;

	for (uint8_t pkts = 0; pkts < nmbr; pkts++) {
		memcpy(frame.data, info[pkts], 8);
		// frame.can_id = (0x003B0301 + pkts) | CAN_EFF_FLAG;
		frame.eidl = pkts + 1;
		frame.eidh = 3;
		frame.sidl = 0xCB;
		frame.sidh = 1;
		// send data block frame
		CANqueueTx(&frame);
	}
	txframe.data[5] = nmbr;
}

/* send feedback event frame */
static void send_feedback()
{
// struct can_frame { uint8_t sidh, sidl, eidh, eidl, dlc, data[8]; };
	fbframe.data[0] = HIGH_BYTE(eepParms.fbdevID);
	fbframe.data[1] = LOW_BYTE(eepParms.fbdevID);
//	fbframe.data[3] = HIGH_BYTE(txframe.data[6] * eepParms.stopPos) + 1;
//	fbframe.data[4] = res;
//	fbframe.data[5] = fbframe.data[3];
//	fbframe.data[6] = HIGH_BYTE(position);
//	fbframe.data[7] = LOW_BYTE(position);
	CANqueueTx(&fbframe);
}

void turncmd(uint8_t cmd)
{
	switch(cmd) {
		case 6:		turnccw = 0;	break;
		case 7:		turnccw = 1;	break;
	}
}

// CAN reception callback procedure
void handleRXCAN(struct can_frame *rxframe)
{
	uint8_t syscmd;

	if (powerstate == NOCOMM) powerstate = SWBOFF;	// communication possible
	commtime = 0;
	uint8_t rdlc = rxframe->dlc & 0xF;
	uint16_t v, command = ((uint16_t)rxframe->sidh << 8) | (rxframe->sidl & 0xEB);
	switch (command) {
		/* System Commands [00] */
		case 0x008:	syscmd = (rdlc < 5) ? (powerstate & 1) : rxframe->data[4];
				switch (syscmd) {
					// Stop and Go
					case 0x00:	case 0x01:
								if ((memcmp(rxframe->data, M_DEV_STAT[3], 4)) &&
									(memcmp(rxframe->data, M_DEV_ID, 4))) return;
								if (rdlc == 5) {
									if ((syscmd == 0) && (powerstate < OVERLOAD))
										powerstate = SWBOFF;
									if ((syscmd == 1) && (powerstate > NOINPSIG))
										powerstate = SWBON;
								}
								txframe.dlc = 5;
								break;
					// unhandled codes
					default:
#ifdef __DEBUG
								unexpected = syscmd;	// HACK: break possibility
#endif
								return;
					}
					txframe.data[4] = syscmd;
					break;
		/* Read [0E] and write [10] parms */
		case 0x06A:	if ((rdlc != 7) || (memcmp(rxframe->data, M_DEV_ID, 4))) return;
					// send read EEP bytes
					txframe.sidl = (command & 0xFF) | 1;
					txframe.sidh = rxframe->sidh;
					txframe.dlc = 7;
					memcpy(txframe.data, rxframe->data, 5);
					for (uint8_t i = 0; i < rxframe->data[6]; i++) {
						txframe.data[5] = rxframe->data[5] + i;
						if (txframe.data[5] < sizeof eepParms)
							txframe.data[6] = eep_read(txframe.data[5]);
						else {
							txframe.dlc = 6;	// do not read after end of data
							goto resp;
						}
						CANqueueTx(&txframe);
					}
					return;
					static uint8_t rb, *multiptr;
		case 0x088:	if ((rdlc != 8) || (memcmp(rxframe->data, M_DEV_ID, 4))) return;
					txframe.dlc = 8;
					memcpy(&txframe.data[4], &rxframe->data[4], 3);
					txframe.data[7] = 0;
					// write one EEP byte
					if (rxframe->data[5] < sizeof eepParms) {
						if (multiptr) {
							*multiptr = rb;		// delayed take-over
							multiptr = NULL;
						}
						eep_write(rxframe->data[5], rxframe->data[6]);
						rb = eep_read(txframe.data[5]);
						if (rb == rxframe->data[6]) {
							if (rxframe->data[7] & 0x40)	// multibyte indication
								multiptr = &((uint8_t *) &eepParms)[txframe.data[5]];
							else ((uint8_t *) &eepParms)[txframe.data[5]] = rb;
							txframe.data[7] = 0xC0;
						}
					}
					break;
		/* Accessory Control [16] */
		case 0x0AA:	if ((rdlc < 6) || rxframe->data[0] || rxframe->data[1]) return;
					uint16_t p = 2 * (((uint16_t)rxframe->data[2] << 8 |
											rxframe->data[3]) - eepParms.cntlID);
					if (p > (eepParms.stopPos + 4)) return;
					if (rxframe->data[5]) turncmd((uint8_t)p + (rxframe->data[4] & 1));
					txframe.dlc = rdlc;
					memcpy(txframe.data, rxframe->data, rdlc);
					goto resp;
		/* Feedback configuration [22] */
		case 0x10A:	if ((rdlc < 4) || ((rxframe->data[0] << 8 | rxframe->data[1]) !=
							eepParms.fbdevID)) return;
					uint8_t kend = rdlc > 6 ? rxframe->data[5] : rxframe->data[3];
					// TODO: to be implemented correctly
					for (uint8_t i = rxframe->data[3]; i <= kend; i++) {
						fbframe.data[3] = i;
						send_feedback();
					}
					return;
		/* Ping [36 and 30] */
		case 0x1AA:	if (rdlc == 5) {
						if (memcmp(rxframe->data, M_DEV_ID, 4)) return;
						// TODO: handle bootloader commands
						return;
					}   // else fall thru
		case 0x188: txframe.dlc = 8;
					memcpy(txframe.data, M_DEV_ID, 8);
					break;
		/* status data config [3A] */
		case 0x1CA:	if (memcmp(rxframe->data, M_DEV_ID, 4)) return;
				switch (rxframe->data[4]) {
					case 0x00:  send_datablock(M_DEV_STAT, sizeof M_DEV_STAT/8);
								break;
					default:	return;		// ignore wrong index
					}
					txframe.dlc = 6;
					txframe.data[4] = rxframe->data[4];
					break;
		/* unhandled codes */
		default:
#ifdef __DEBUG
					unexpected = command & 0xFF;	// HACK: break possibility
#endif
					return;
	}
	// send response
	memcpy(txframe.data, M_DEV_ID, 4);
resp:
	txframe.sidl = (command & 0xFF) | 1;
	txframe.sidh = rxframe->sidh;
	CANqueueTx(&txframe);
}


void canError(void)
{
	powerstate = NOCOMM;
}

void initApplication(void)
{
	powerstate = NOCOMM;

	const uint8_t *pt = (const uint8_t *) 0x0200000L;
	for (uint8_t i = 0; i < 4; i++) {			// copy UID from ID locations
		M_DEV_ID[i] = *(pt++);
		M_DEV_ID[i] = (uint8_t)(M_DEV_ID[i] << 4) | (*(pt++) & 0xF);
	}
	M_DEV_STAT[0][6] = M_DEV_ID[2];				// extract serial number
	M_DEV_STAT[0][7] = M_DEV_ID[3];

	// prepare txframe and fbframe
	fbframe.eidl = txframe.eidl = (M_DEV_ID[1] ^ M_DEV_ID[3]) & 0x7f;
	fbframe.eidh = txframe.eidh = (M_DEV_ID[0] ^ M_DEV_ID[2]) | 0x3;	// hash
	fbframe.sidh = 1;
	fbframe.sidl = 0xB;
	fbframe.dlc = 8;
	InitCAN(2, u_cancomm_mask, 4, u_cancomm_filter);

	// HACK: init CVREF to 1.09V for test
	CVRCON = 0xC7;		// 5V * 7 / 32

	// initialize RAM copy of parameters from EEP
	for (uint8_t i = 0; i < sizeof eepParms; i++)
		((uint8_t *) &eepParms)[i] = eep_read(i);

	uint8_t res = probeAngPos();
}

void execperiodic(void)			// called every 10ms
{
	static uint8_t adchannel = 0, slow, patpos;
	uint8_t res;
	uint16_t position;
	static uint16_t oldpos;

//__delay_ms(1000L);

	// read AD value and do low pass filtering
	short v = measval[adchannel];
	measval[adchannel] =  v + ((ADRESH << 8) | ADRESL) - (v >> 3);

	// start next conversion
	if (++adchannel > 2) adchannel = 0 ;	// increment index		
	ADCON0 = (uint8_t)(adchannel << 2) + 5; // AN1, AN2, AN3	
	GO_nDONE = 1;

	// show power state
	if (++slow >= 20) {
		slow = 0;
		if (++commtime >= 75) powerstate = NOCOMM;	// CAN communication timeout
		patpos <<= 1;
		if (patpos == 0) patpos = 1;
		if (PATTERN[powerstate] & patpos) PORTBbits.RB0 = 1;
		else PORTBbits.RB0 = 0;
		res = rdAngPos(&position);
		if (eepParms.ccwSens) position ^= 0xFFFF;
// struct can_frame { uint8_t sidh, sidl, eidh, eidl, dlc, data[8]; };
		fbframe.data[4] = res;
		fbframe.data[6] = HIGH_BYTE(position);
		fbframe.data[7] = LOW_BYTE(position);
		fbframe.data[3] = HIGH_BYTE(fbframe.data[6] * eepParms.stopPos) + 1;
		fbframe.data[5] = fbframe.data[3];
		if (position != oldpos) {
			oldpos = position;
			send_feedback();
		}
	}
	PORTBbits.RB1 = (powerstate == SWBON);
}

