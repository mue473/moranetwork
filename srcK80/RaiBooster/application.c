/* ======================================================================= */
/*   application.c - applic. part for booster project based on PIC18FxxK80 */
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
//#include "uart.h"
#include "application.h"

#define SVAL(x) (x/256),(x&255)
#define GREEN	0x31
#define YELLOW	0xF2
#define RED		0xC3
#define BLACK	0x00

struct can_frame txframe;
static short measval[3];
uint8_t  unexpected = 0;	// HACK: for debugging
static uint8_t commtime, seekstate, seekbytes;
static enum {NOCOMM, NOINPSIG, SWBOFF, SWBON, OVERLOAD} powerstate;
const unsigned char PATTERN[] = {0x0A, 0x33, 0x0F, 0xFF, 0x55}; 
uint8_t railsig;

enum E_SYSCMD {OLOAD = 0xA, MSEEK = 0x30, RESET = 0x80};

// CAN filter and mask values to reduce processor load
union uIdentifier u_cancomm_mask[2] = {0xFFEB0380L, 	 0xFF890380L};
struct sFilter u_cancomm_filter[2] = {{0x00080300L, 0}, {0x01880300L, 1}};

// device data in NW order   <-------- UID ------->  <- vers -> < booster >
unsigned char M_DEV_ID[] = { 0x76, 0x54, 0xB0, 0x01, 0x17, 0x09, 0x00, 0x00 };

// device description (index 0)
unsigned char M_DEV_STAT[][8] = {
	{0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
	{"64730\0\0"}, 		{"raboost"},
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

// current measurement description (index 1)
// example for 4A, sense R=.15, 2456 steps/Amp
#define MAXCURR 9824
const unsigned char M_DEV_CURR[][8] = {
	{0x01, 0xFD, GREEN, YELLOW, RED, BLACK, SVAL(15)},
	{SVAL(6140), SVAL(8842), SVAL(MAXCURR), SVAL(12280)},	// current range end values
	{0x54, 0x52, 0x41, 0x43, 0x4B, 0x00, 0x30, 0x2E },
	{0x30, 0x30, 0x00, 0x35, 0x2E, 0x30, 0x30, 0x00 },		// diplay 0 ... 5 A
	{0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }
};

// voltage measurement description (index 2)
// example for 1/16 division, 1024 steps/Volt
#define MAXVOLT 25600
const unsigned char M_DEV_VOLT[][8] = {
	{0x02, 0xFD, YELLOW, GREEN, YELLOW, RED, SVAL(10240)},
	{SVAL(12288), SVAL(23552), SVAL(MAXVOLT), SVAL(27648)},	// voltage range end values
	{0x56, 0x4F, 0x4C, 0x54, 0x00, 0x31, 0x30, 0x2E },
	{0x30, 0x30, 0x00, 0x32, 0x37, 0x2E, 0x30, 0x30 },		// display 10 ... 27 Volt
	{0x00, 0x56, 0x6F, 0x6C, 0x74, 0x00, 0x00, 0x00 }
};

// temperature measurement description (index 3)
// example KTY81-222 to GND, 5K6 to +5V
#define NULLTEMP 18604
#define MAXTEMP 8774
const unsigned char M_DEV_TEMP[][8] = {
	{0x03, 0xFF, GREEN, YELLOW, RED, BLACK, SVAL(1233)},
	{SVAL(6258), SVAL(7520), SVAL(MAXTEMP), SVAL(11260)},	// temperature range end values
	{"TEMP\0" "10"},	{"90\0°C\0"}
};

const short MEASLIMIT[3] = {MAXCURR, MAXVOLT, (MAXTEMP + NULLTEMP)};	// emergency trigger

// send single status message via CAN
void send_status(enum E_SYSCMD cmd, uint8_t d5)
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
}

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
					// System State
					case 0x0B:	if (memcmp(rxframe->data, M_DEV_ID, 4)) return;
								uint8_t  k = rxframe->data[5];
								if ((k == 0) || (k > 3)) return; // ignore wrong index
								txframe.dlc = 8;
								txframe.data[5] = rxframe->data[5];
								v = (uint16_t) measval[k - 1];
								if (k == 3) v -= NULLTEMP;
								txframe.data[6] = v >> 8;
								txframe.data[7] = v & 0xFF;
								break;
					// Mfx Seek
					case 0x30:	seekstate = rxframe->data[5];
								if (seekstate > 2) seekstate = 0;
								seekbytes = rxframe->data[6];
								// TODO: implement correct action
								unexpected = syscmd;	// HACK: break possibility
								return;
					// unhandled codes
					default:	unexpected = syscmd;	// HACK: break possibility
								return;
					}
					txframe.data[4] = syscmd;
					break;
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
					case 0x01:  send_datablock(M_DEV_CURR, sizeof M_DEV_CURR/8);
								break;
					case 0x02:  send_datablock(M_DEV_VOLT, sizeof M_DEV_VOLT/8);
								break;
					case 0x03:  send_datablock(M_DEV_TEMP, sizeof M_DEV_TEMP/8);
								break;
					default:	return;		// ignore wrong index
					}
					txframe.dlc = 6;
					txframe.data[4] = rxframe->data[4];
					break;
		/* unhandled codes */
		default:	unexpected = command & 0xFF;	// HACK: break possibility
					return;
	}
	// send response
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

	// prepare txframe
	memcpy(txframe.data, M_DEV_ID, 4);
	txframe.eidl = (M_DEV_ID[1] ^ M_DEV_ID[3]) & 0x7f;
	txframe.eidh = (M_DEV_ID[0] ^ M_DEV_ID[2]) | 0x3;	// calculate hash
	InitCAN(2, u_cancomm_mask, 2, u_cancomm_filter);

	// HACK: init CVREF to 1.09V for test
	CVRCON = 0xC7;		// 5V * 7 / 32
}

void execperiodic(void)			// called every 10ms
{
	static uint8_t adchannel = 0, slow, patpos;

	// read AD value and do low pass filtering
	short v = measval[adchannel];
	measval[adchannel] =  v + ((ADRESH << 8) | ADRESL) - (v >> 3);
	if (measval[adchannel] > MEASLIMIT[adchannel]) {
		if (powerstate != NOCOMM) {
			if (powerstate != OVERLOAD) send_status(OLOAD, adchannel + 1);
			powerstate = OVERLOAD;
		}
	}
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
	}
	PORTBbits.RB1 = (powerstate == SWBON);
}

