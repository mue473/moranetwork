/* ======================================================================= */
/*   application.h - applic. part for booster project based on PIC18FxxK80 */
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

#ifndef _APPLICATION_H
#define _APPLICATION_H

/*********************************************************************
*                        Function Prototypes
*********************************************************************/
void initApplication(void);
void execperiodic(void);
void canError(void);
void initRailcom(void);

#endif		// _APPLICATION_H
