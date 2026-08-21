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

 
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "vga.h"


unsigned short getKey()
{

  /* This function would be much better if it took shift status, etc. into account using an interrupt, preferably one that started when a key was pressed */
  /* For low level interface, polling the shift status etc would be nice */

  unsigned short key = (unsigned short) getch();
  if( !key )
    return getch()|0x100;
  return key;

}

void circle12h()
{

  int xRes = 640;
  int yRes = 480;

  int xCtr = xRes>>1;
  int yCtr = yRes>>1;

  _disableDisplayVga();
  _setModeVga(0x12|_VGA_MODE_CLEAR_OFF);
  _disableDisplayVga();
  _enableSetResetVga();
  _clearScreenBufferVga();
  _enableDisplayVga();
  _xResVga = xRes;
  _yResVga = yRes;
  _startAddressVga = 0xa0000;

  int cOff;
  for( cOff = 0; !kbhit(); cOff++ )
  {

    unsigned int c = 0;
    float rad;
    float diam = yCtr*.9;

    while( _verticalScanInactiveVga )  /* If trace is already off, wait for next cycle */
      ;
    while( !_verticalScanInactiveVga )  /* Wait for screen-trace to finish */
      ;

    for( rad = 0.; rad<6.28; rad += (1./diam) )
    {

      int xc = (int) (cos(rad)*(diam));
      int yc = (int) (sin(rad)*(diam));

      _putPixelPlanar4(xCtr+xc, yCtr-yc, ((((cOff)>>0)+(c++))>>4)%16);

    }

  }

  getKey();

}

void circle13hPlanar()
{

  int xRes = 320;
  int yRes = 240;

  int xCtr = xRes>>1;
  int yCtr = yRes>>1;

  _disableDisplayVga();
  _setModeVga(0x13|_VGA_MODE_CLEAR_OFF);
  _disableDisplayVga();
  _enablePlanar8Vga();
  _augmentYResVga();
  _clearScreenBufferVga();
  _enableDisplayVga();
  _xResVga = xRes;
  _yResVga = yRes;
  _startAddressVga = 0xa0000;


  int cOff;
  for( cOff = 0; !kbhit(); cOff++ )
  {

    unsigned int c = 0;
    float rad;
    float diam = yCtr*.9;9;


    while( _verticalScanInactiveVga )  /* If trace is already off, wait for next cycle */
      ;
    while( !_verticalScanInactiveVga )  /* Wait for screen-trace to finish */
      ;

    for( rad = 0.; rad<6.28; rad += (1./diam) )
    {

      int xc = (int) (cos(rad)*(diam));
      int yc = (int) (sin(rad)*(diam));

    _putPixelPlanar8(xCtr+xc, yCtr-yc, 32+((((cOff)>>0)+(c++)>>2)%24));

    }

  }

  getKey();

}

void circle13hPacked()
{

  int xRes = 320;
  int yRes = 200;

  int xCtr = xRes>>1;
  int yCtr = yRes>>1;

  _disableDisplayVga();
  _setModeVga(0x13|_VGA_MODE_CLEAR_OFF);
  _disableDisplayVga();
  _clearScreenBufferVga();
  _enableDisplayVga();
  _xResVga = xRes;
  _yResVga = yRes;
  _startAddressVga = 0xa0000;

  int cOff;
  for( cOff = 0; !kbhit(); cOff++ )
  {

    unsigned int c = 0;
    float rad;
    float diam = yCtr*.9;9;


    while( _verticalScanInactiveVga )  /* If trace is already off, wait for next cycle */
      ;
    while( !_verticalScanInactiveVga )  /* Wait for screen-trace to finish */
      ;

    for( rad = 0.; rad<6.28; rad += (1./diam) )
    {

      int xc = (int) (cos(rad)*(diam));
      int yc = (int) (sin(rad)*(diam));

    _putPixelPacked8(xCtr+xc, yCtr-yc, 32+((((cOff)>>0)+(c++)>>2)%24));

    }

  }

  getKey();

}

int main()
{

  modeTableVga saveState;
  if( storeModeVga(&saveState) )
    return 1;

  circle12h();
  circle13hPlanar();
  circle13hPacked();

  restoreModeVga(&saveState);
  return 0;

}
