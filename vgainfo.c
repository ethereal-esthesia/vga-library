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

#include <stdio.h>
#include <stdlib.h>
#include "vga.h"


int main( int argc, char* argv[] )
{

  int k;

  if( argc!=2 )
  {

     printf("VGA BIOS and mode information\n");
     printf("\n");
     printf("  Usage: VGAINFO.EXE [screen mode]\n");
     return 0;

  }

  modeTableVga saveState;
  if( storeModeVga(&saveState) )
    return 1;
  
  _modeInfoBlockVga vgaInfo;

  _setModeVga(atoi(argv[1]));
  _getModeInfoVga(&vgaInfo);
  int graphicsMode = _getRegisterIndexBitVga(0x3ce, 0x06, 0);
  int _9BitCharacterClock = _getRegisterIndexBitVga(0x3c0, 0x10, 2);
  unsigned char videoMemoryMode = (_getRegisterIndexVga(0x3ce, 0x06)&0x0c)>>2;
  _setModeVga(0x03);

  int videoMemoryStart, videoMemoryEnd;

  switch( videoMemoryMode )
  {

  case 0:
    videoMemoryStart = 0xa0000;
    videoMemoryEnd = 0xbffff;
    break;

  case 1:
    videoMemoryStart = 0xa0000;
    videoMemoryEnd = 0xaffff;
    break;

  case 2:
    videoMemoryStart = 0xb0000;
    videoMemoryEnd = 0xb7fff;
    break;

  case 3:
    videoMemoryStart = 0xb8000;
    videoMemoryEnd = 0xbffff;
    break;

  default:
    videoMemoryStart = 0;
    videoMemoryEnd = 0;
    break;

  }

  int xRes, yRes;
  int textXRes, textYRes;

  xRes = vgaInfo.numberOfCharacterColumns*(_9BitCharacterClock ? 9:8);
  yRes = vgaInfo.numberOfCharacterRows*vgaInfo.bytesPerCharacter;

/* When possible the following might be better to use for rows since some resolutions
     are not divisible by the default character height:

 3d4h index  6  (r/W): CRTC: Vertical Total Register
 bit 0-7  Lower 8 bits of the Vertical Total
          Bit 8 is found in 3d4h index 7 bit 0.
          (VGA) Bit 9 is found in 3d4h index 7 bit 5.
 Note: For the VGA this value is the number of scan lines in the display -2.

 3d4h index  7  (r/W): CRTC: Overflow Register
   bit 0  Bit 8 of Vertical Total (3d4h index 6)
       1  Bit 8 of Vertical Display End (3d4h index 12h)
       2  Bit 8 of Vertical Retrace Start (3d4h index 10h)
       3  Bit 8 of Start Vertical Blanking (3d4h index 15h)
       4  Bit 8 of Line Compare Register (3d4h index 18h)
       5  (VGA) Bit 9 of Vertical Total (3d4h index 6)
       6  (VGA) Bit 9 of Vertical Display End (3d4h index 12h)
       7  (VGA) Bit 9 of Vertical Retrace Start (3d4h index 10h)
*/

  textXRes = vgaInfo.numberOfCharacterColumns;
  textYRes = vgaInfo.numberOfCharacterRows;

  int bpp = -1, colors = vgaInfo.numberOfColors;
  while( colors )
  {
    colors >>= 1;
    bpp++;
  }

  restoreModeVga(&saveState);

  printf("Video Mode: %xh\n", vgaInfo.videoMode&0x7f);
  printf("Resolution: %ix%i\n", xRes, yRes);
  printf("Text: %ix%i", textXRes, textYRes);
  if( bpp==-1 )
    printf(" (monochrome)\n", xRes, yRes);
  else
  {
    if( graphicsMode )
      printf("x%ibpp\n", bpp);
    else
      printf("x%i colors\n", vgaInfo.numberOfColors);
  }


  printf("Memory reserved: %xh-%xh\n", videoMemoryStart, videoMemoryEnd);

  printf("Data Table:\n");
  for( k = 0; k<16; k++ )
    printf("functionTable[%i]: %xh\n", k, vgaInfo.functionalityTable[k]);
  printf("videoMode: %xh\n", vgaInfo.videoMode);
  printf("numberOfCharacterColumns: %xh\n", vgaInfo.numberOfCharacterColumns);
  printf("videoBufferLength: %xh\n", vgaInfo.videoBufferLength);
  printf("videoBufferOffset: %xh\n", vgaInfo.videoBufferOffset);
  for( k = 0; k<8; k++ )
    printf("cursorPositionTable[%i]: %xh\n", k, vgaInfo.cursorPositionTable[k]);
  printf("cursorEndLine: %xh\n", vgaInfo.cursorEndLine);
  printf("cursorStartLine: %xh\n", vgaInfo.cursorEndLine);
  printf("activeDisplayPage: %xh\n", vgaInfo.activeDisplayPage);
  printf("crtcRegisterAddress: %xh\n", vgaInfo.crtcRegisterAddress);
  printf("crtcRegisterSetting3x8: %xh\n", vgaInfo.crtcRegisterSetting3x8);
  printf("crtcRegisterSetting3x9: %xh\n", vgaInfo.crtcRegisterSetting3x9);
  printf("numberOfCharacterRows: %xh\n", vgaInfo.numberOfCharacterRows);
  printf("bytesPerCharacter: %xh\n", vgaInfo.bytesPerCharacter);
  printf("activeDisplayCombinationCode: %xh\n", vgaInfo.activeDisplayCombinationCode);
  printf("inactiveDisplayCombinationCode: %xh\n", vgaInfo.inactiveDisplayCombinationCode);
  printf("numberOfColors: %xh\n", vgaInfo.numberOfColors);
  printf("totalPagesSupported: %xh\n", vgaInfo.totalPagesSupported);
  printf("numberOfScanLines: %xh\n", vgaInfo.numberOfScanLines);
  printf("primaryCharacterBlock: %xh\n", vgaInfo.primaryCharacterBlock);
  printf("secondaryCharacterBlock: %xh\n", vgaInfo.secondaryCharacterBlock);
  printf("miscFlags: %xh\n", vgaInfo.miscFlags);
  for( k = 0; k<3; k++ )
    printf("reserved[%i]: %xh\n", k, vgaInfo.reserved[k]);
  printf("totalVideoMemory: %xh\n", vgaInfo.totalVideoMemory);
  printf("saveAreaFlags: %xh\n", vgaInfo.saveAreaFlags);
  for( k = 0; k<12; k++ )
    printf("reserved2[%i]: %xh\n", k, vgaInfo.reserved2[k]);

  printf("\n");

  return 0;

}
