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
**  VGA screen I/O
*/


#include "vgaio.h"


unsigned long _xResVga = 0;
unsigned long _yResVga = 0;
unsigned long _startAddressVga = 0xa0000;

/* 4-bit planar routines */

/* Draw routines */

void _putPixelPlanar4( int x, int y, unsigned char index )
{

  /* Set/reset enable */
  outportb(0x3ce, 0x00);
  outportb(0x3cf, index);

  /* Bit-mask */
  unsigned char mask = 0x80>>(x&0x07);
  outportb(0x3ce, 0x08);
  outportb(0x3cf, mask);

  /* Write pixel */
  unsigned int address = _startAddressVga + ((y*_xResVga+x)>>3);
  _farsetsel(_dos_ds);
  _farnspeekb(address);  /* Latch data */
  _farnspokeb(address, 0xff);  /* Write pixel */

}

/* 8-bit planar routines */

/* Draw routines */

void _putPixelPlanar8( int x, int y, unsigned char index )
{

  /* Write-plane select */
  outportb(0x3c4, 0x02);
  outportb(0x3c5, 0x01<<(x&3));

  /* Write pixel */
  _farpokeb(_dos_ds, _startAddressVga + ((y*_xResVga+x)>>2), index);

}

/* 8-bit packed-pixel routines */

/* Draw routines */

void _putPixelPacked8( int x, int y, unsigned char index )
{

  /* Write pixel */
  _farpokeb(_dos_ds, _startAddressVga + (y*_xResVga) + x, index);

}
