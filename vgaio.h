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
**  VGA screen I/O - VGA screen buffer interface routines
*/


#ifndef _VGAIO_H
#define _VGAIO_H

#include <pc.h>           /* For port access */
#include <sys/farptr.h>   /* For far pointer routines */
#include <go32.h>         /* For "_dos_ds" & "__tb" */
#include <dpmi.h>         /* For DPMI functions */
#include "vgacore.h"      /* For mode information and port routines */

#ifdef __cplusplus
extern "C" {
#endif


/* The following variables must be initialized by the calling application before using any of the routines below */

extern unsigned long _xResVga;
  /* Horizontal resolution in pixels */

extern unsigned long _yResVga;
  /* Vertiical resolution in pixels */

extern unsigned long _startAddressVga;
  /* Address of upper-left corner of current memory write-page */
  /* For page 0 of EGA and VGA compatible modes, this value should be set to A0000h */

/* 4-bit planar routines */

/* Draw routines */

void _putPixelPlanar4( int x, int y, unsigned char index );
  /* Plots a pixel at "x", "y", with color "index" */

/* 8-bit planar routines */

/* Draw routines */

void _putPixelPlanar8( int x, int y, unsigned char index );
  /* Plots a pixel at "x", "y", with color "index" */

/* 8-bit packed-pixel routines */

/* Draw routines */

void _putPixelPacked8( int x, int y, unsigned char index );
  /* Plots a pixel at "x", "y", with color "index" */


#ifdef __cplusplus
}
#endif

#endif
