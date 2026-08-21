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
**  VGA functions
*/


#include "vga.h"


int storeModeVga( modeTableVga* table )
{

  /* Set default values for "table" */
  table->stateBuffer = NULL;
  table->textArray = NULL;

  /* Check that hardware is 256k VGA compatible */
  _modeInfoBlockVga vgaInfo;
  int err = _getModeInfoVga(&vgaInfo);
  int displayType = vgaInfo.activeDisplayCombinationCode;
  if
  (
    err ||
    (vgaInfo.totalVideoMemory<0x03) ||
    (displayType!=_VGA_DISPLAY_CODE_VGA_MONO && displayType!=_VGA_DISPLAY_CODE_VGA_COLOR )
  )
  {
    table->vgaBiosSupported = 0;
    return 1;
  }
  else
    table->vgaBiosSupported = 1;

  /* Store mode */
  table->mode = _getModeVga();
  table->bpc = vgaInfo.bytesPerCharacter;
  table->graphicsMode = _getRegisterIndexBitVga(0x3c1, 0x20 | 0x10, 0);

  /* Store BIOS settings */
  /*** Add check for windowed mode and fail restore function if necessary or a force full mode ***/
  _storeModeSettingsVga(_VGA_STATE_HARDWARE|_VGA_STATE_BIOS|_VGA_STATE_PALETTE, &(table->stateBuffer));

  /* Check memory mode type */
  unsigned char gr6 = _getRegisterIndexVga(0x3ce, 0x06);
  int graphicsMemoryMode = gr6&0x01;
  int memoryMap = (gr6&0x0c)>>2;
  unsigned long map[4] = {0xa0000, 0xa0000, 0xb0000, 0xb8000};
  unsigned long videoAddress = map[memoryMap];

  table->graphicsMemoryMode = graphicsMemoryMode;
  table->videoAddress = videoAddress;

  /* Store video information for text modes */
  if( !graphicsMemoryMode )
  {

    /* Store 32k of screen text at mem-map loc */
    table->textArray = (unsigned char*)malloc(0x8000);
    if( table->textArray!=NULL )
      dosmemget(videoAddress, 0x8000, table->textArray);

  }

  return 0;

}

void restoreModeVga( modeTableVga* table )
{

  /* A value of 1 in "error" indicates hardware is not VGA compatible */
  if( !(table->vgaBiosSupported) )
    return;

  _disableDisplayVga();  /* Turn off video output to reduce screen noise */

  /* Set mode with default settings */
  /* This is needed to reset DOS row and column information in some modes */
  _setModeVga(table->mode|_VGA_MODE_CLEAR_OFF);

  /* Load original font for text modes */
  if( !(table->graphicsMode) )
    _setBpcTextVga(table->bpc);

  _disableDisplayVga();  /* Turn off video output again in case mode-set restored it */

  /* Restore BIOS settings */
  /*** Add check for windowed mode and a way to force full mode for this case ***/
  _restoreModeSettingsVga(_VGA_STATE_HARDWARE|_VGA_STATE_BIOS|_VGA_STATE_PALETTE, table->stateBuffer);

  /* Restore video information for text modes, clear for graphics modes */
  if( table->graphicsMemoryMode )
    _clearScreenBufferVga();  /* Clear video buffer and return cursor to home */
  else
    if( table->textArray!=NULL )
      dosmemput(table->textArray, 0x8000, table->videoAddress);  /* Write 32k of video data at mem-map loc */

  /* Call INT 21 - function 44h, ch (IOCTL - DOS 3.3 and above) */
  /* This function resets DOS screen parameters to accomodate multiple-line modes */
  __dpmi_regs reg;
  unsigned long bufferAddress = __tb;
  reg.h.ah = 0x44;
  reg.h.al = 0x0c;
  reg.x.bx = 0x01;  /* STDOUT handle */
  reg.h.ch = 0x03;  /* Select CON device */
  reg.h.cl = 0x7f;  /* Get display info */
  reg.x.ds = _flatToSegment(bufferAddress);
  reg.x.dx = _flatToOffset(bufferAddress);
  __dpmi_int(0x21, &reg);

  _enableDisplayVga();  /* Restore screen output */

}
