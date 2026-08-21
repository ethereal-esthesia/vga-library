/*************************************************************************
 *                                                                       *
 *   Copyright (C) 2003, 2004, 2007 Shane Reilly                         *
 *                                                                       *
 *   This file is part of the VGA-Complete Library.                      *
 *                                                                       *
 *   This file is free software: it may be redistributed and/or          *
 *   modified under the terms of the GNU General Public License as       *
 *   published by the Free Software Foundation, either version 3 of the  *
 *   License, or any later version.                                      *
 *                                                                       *
 *   This file is distributed in the hope that it will be useful, but    *
 *   without any warranty including the implied warranty of              *
 *   merchantability or fitness for a particular purpose. See the        *
 *   GNU General Public License for more details.                        *
 *                                                                       *
 *   A copy of the GNU General Public License should accompany this      *
 *   file. If it does not, it may be found at                            *
 *   <http://www.gnu.org/licenses/>.                                     *
 *                                                                       *
 *   Shane Reilly                                                        *
 *   shane@cursorcorner.net                                              *
 *                                                                       *
 *************************************************************************/

/*
**  VGA function - VGA high-level routines
*/


#ifndef _VGA_H
#define _VGA_H

#include "vgacore.h"
#include "vgaio.h"

#ifdef __cplusplus
extern "C" {
#endif


typedef struct
{

  int vgaBiosSupported;
  unsigned char mode;
  unsigned char* stateBuffer;
  unsigned char graphicsMode;
  unsigned char bpc;
  int graphicsMemoryMode;
  unsigned long videoAddress;
  unsigned char* textArray;

} modeTableVga;

int storeModeVga( modeTableVga* table );
  /* Stores VGA mode settings and in "table" */
  /* Stores screen text as well for text modes */
  /* "stateBuffer" and "textArray" are allocated by this function */
  /* Returns 0 if successful */
  /* Returns 1 and fails function if hardware does not support 256k VGA BIOS */

void restoreModeVga( modeTableVga* table );
  /* Restores VGA mode settings from "table" */
  /* Restores screen text as well for text modes */
  /* "table" must be initialized with a prior call to "storeModeVga" */
  /* Function does not deallocate memory used by "stateBuffer" and "textArray" */


#ifdef __cplusplus
}
#endif

#endif
