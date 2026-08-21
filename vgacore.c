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
**  VGA core functions
*/


#include "vgacore.h"


/* BIOS and memory routines */

#define _CRTC_ADDRESS_VGA  ( (inportb(0x3cc)&0x01) ? 0x3d4:0x3b4 )

unsigned char _getRegisterVga( unsigned short reg )
{

  return inportb(reg);

}

void _setRegisterVga( unsigned short reg, unsigned char i )
{

  outportb(reg, i);

}

unsigned char _getRegisterIndexVga( unsigned short reg, unsigned char index )
{

  unsigned char in;

  if( reg==0x3c1 )
  {
    inportb(0x3da);          /* Reset controller flip-flop */
    outportb(0x3c0, index);  /* Select register and index */
    in = inportb(0x3c1);     /* Get current value */
  }
  else
  {
    outportb(reg, index);    /* Select register and index */
    in = inportb(reg+1);     /* Get current value */
  }

  return in;

}

void _setRegisterIndexVga( unsigned short reg, unsigned char index, unsigned char i )
{

  if( reg==0x3c0 )
  {
    inportb(0x3da);          /* Reset controller flip-flop */
    outportb(0x3c0, index);  /* Select register and index */
    outportb(0x3c0, i);    /* Write new value to register */
  }
  else
  {
    outportb(reg, index);    /* Select register and index */
    outportb(reg+1, i);    /* Write new value to register */
  }

}

int _getRegisterIndexBitVga( unsigned short reg, unsigned char index, int bit )
{

  unsigned char in = _getRegisterIndexVga(reg, index);

  in &= (1<<bit);  /* Isolate specified bit */
  int bitStatus = (in!=0);  /* Normalize output */

  return bitStatus;

}

void _setRegisterIndexBitVga( unsigned short reg, unsigned char index, int bit, int setStatus )
{

  unsigned char out;

  if( reg==0x3c0 )
    out = _getRegisterIndexVga(reg, 0x3c1);
  else
    out = _getRegisterIndexVga(reg, index);

  /* Alter specified bit */
  if( setStatus )
    out |= (1<<bit);
  else
    out &= ~(1<<bit);

  _setRegisterIndexVga(reg, index, out);

}

/* Mode setting */

int _getModeInfoVga( _modeInfoBlockVga* buffer )
{

  __dpmi_regs reg;
  int k;

  /* Use temporary transfer buffer to store data */
  unsigned long bufferAddress = __tb;

  /* Intitialize transfer buffer to zero */
  for( k = 0; k<64; k += 4 )
    _farpokel(_dos_ds, bufferAddress+k, 0);

  /* Call INT 10 - function 1Bh (functionality/state information) */
  reg.h.ah = 0x1b;
  reg.x.bx = 0x0000;
  reg.x.es = _flatToSegment(bufferAddress);
  reg.x.di = _flatToOffset(bufferAddress);
  __dpmi_int(0x10, &reg);

  /* Copy resulting data to extended memory */
  dosmemget(bufferAddress, 64, buffer);

  /* Quit if BIOS function call was not supported */
  if( reg.h.al!=0x1b )
  {

    /* Set functionality table to 0 in case application does not check for errors */
    for( k = 0; k<16; k++ )
      buffer->functionalityTable[k] = 0x00;
    return 1;

  }

  /* Copy function table to extended memory */
  dosmemget(_segmentOffsetToFlat(buffer->functionalityTablePtr), 16, buffer->functionalityTable);

  return 0;

}

void _storeModeSettingsVga( unsigned char settingSelect, unsigned char** stateBuffer )
{

  __dpmi_regs reg;
  int k;

  /* Call INT 10 - function 1Ch (save/restore state) */
  reg.h.ah = 0x1c;
  reg.h.al = 0x00;  /* Return buffer size sub-function */
  reg.x.cx = settingSelect;  /* Select hardware, BIOS, and/or palette registers */
  __dpmi_int(0x10, &reg);

  if( reg.h.al!=0x1c )
  {
    /* Function not supported */
    *stateBuffer = NULL;
    return;
  }

  int bufferSize = ((int) reg.x.bx)<<6;  /* Size is returned in units of 64-byte blocks */

  *stateBuffer = (unsigned char*)malloc(bufferSize);
  if( *stateBuffer==NULL )
  {
    /* Error allocating physical memory */
    return;
  }

  unsigned long bufferAddress = __tb;

  /* Call INT 10 - function 1Ch (save/restore state) */
  reg.h.ah = 0x1c;
  reg.h.al = 0x01;  /* Store state sub-function */
  reg.x.cx = settingSelect;  /* Select hardware, BIOS, and/or palette registers */
  reg.x.es = _flatToSegment(bufferAddress);
  reg.x.bx = _flatToOffset(bufferAddress);
  __dpmi_int(0x10, &reg);

  dosmemget(bufferAddress, bufferSize, *stateBuffer);

}

void _restoreModeSettingsVga( unsigned char settingSelect, unsigned char* stateBuffer )
{

  if( stateBuffer==NULL )
    return;

  __dpmi_regs reg;

  /* Call INT 10 - function 1Ch (save/restore state) */
  reg.h.ah = 0x1c;
  reg.h.al = 0x00;    /* Return buffer size */
  reg.x.cx = settingSelect;  /* Select hardware, BIOS, and/or palette registers */
  __dpmi_int(0x10, &reg);

  if( reg.h.al!=0x1c )
    return;

  int bufferSize = ((int) reg.x.bx)<<6;  /* Size is returned in units of 64-byte blocks */
  unsigned long bufferAddress = __tb;
  dosmemput(stateBuffer, bufferSize, bufferAddress);

  /* Call INT 10 - function 1Ch (save/restore state) */
  reg.h.ah = 0x1c;
  reg.h.al = 0x02;    /* Restore state */
  reg.x.cx = settingSelect;  /* Select hardware, BIOS, and/or palette registers */
  reg.x.es = _flatToSegment(bufferAddress);
  reg.x.bx = _flatToOffset(bufferAddress);
  __dpmi_int(0x10, &reg);

}

int _storeModeSettingsVga2( unsigned char settingSelect, _go32_dpmi_seginfo* stateBuffer )
{

  __dpmi_regs reg;

  /* Call INT 10 - function 1Ch (save/restore state) */
  reg.h.ah = 0x1c;
  reg.h.al = 0x00;  /* Return buffer size */
  reg.x.cx = settingSelect;  /* Select hardware, BIOS, and/or palette registers */
  __dpmi_int(0x10, &reg);

  if( reg.h.al!=0x1c )
    return 1;  /* Function not supported */

  int bufferSize = ((int) reg.x.bx)<<6;  /* Size is returned in units of 64-byte blocks */
  /* Intitialize a state buffer */
  stateBuffer->size = bufferSize>>4;  /* Size is represented in units of 16-byte paragraphs */
  if( _go32_dpmi_allocate_dos_memory(stateBuffer) )
    return 2;  /* Error allocating memory */

  /* Call INT 10 - function 1Ch (save/restore state) */
  reg.h.ah = 0x1c;
  reg.h.al = 0x01;  /* Store state */
  reg.x.cx = settingSelect;  /* Select hardware, BIOS, and/or palette registers */
  reg.x.es = stateBuffer->rm_segment;
  reg.x.bx = 0x0000;
  __dpmi_int(0x10, &reg);

  return 0;

}

void _restoreModeSettingsVga2( unsigned char settingSelect, _go32_dpmi_seginfo* stateBuffer )
{

  __dpmi_regs reg;

  /* Call INT 10 - function 1Ch (save/restore state) */
  reg.h.ah = 0x1c;
  reg.h.al = 0x02;  /* Restore state */
  reg.x.cx = settingSelect;  /* Select hardware, BIOS, and/or palette registers */
  reg.x.es = stateBuffer->rm_segment;
  reg.x.bx = 0x0000;
  __dpmi_int(0x10, &reg);

}

unsigned char _getModeVga()
{

  __dpmi_regs reg;

  /* INT 10 - VGA function 0fh - get mode */
  reg.h.ah = 0x0f;
  __dpmi_int(0x10, &reg);

  return reg.h.al;

}

void _setModeVga( unsigned char mode )
{

  __dpmi_regs reg;

  /* INT 10 - VGA function 00h - set mode */
  reg.h.ah = 0x00;
  reg.h.al = mode;
  __dpmi_int(0x10, &reg);

}

void _setBpcTextVga( int bpc )
{

  __dpmi_regs reg;

  /* Call VGA function 11h (set font) */
  reg.h.ah = 0x11;
  reg.h.bl = 0x00;

  switch( bpc ){

  case 8:
    reg.h.al = 0x12;
    break;

  case 14:
    reg.h.al = 0x11;
    break;

  case 16:
    reg.h.al = 0x14;
    break;

  default:
    return;

  }

  __dpmi_int(0x10, &reg);

}

void _disableDisplayVga()
{
  _setRegisterIndexBitVga(0x3d4, 0x17, 7, 0);
}

void _enableDisplayVga()
{
  _setRegisterIndexBitVga(0x3d4, 0x17, 7, 1);
}

void _enableSetResetVga()
{

  /* Enable set/reset for all 4 planes */
  _setRegisterIndexVga(0x3ce, 0x01, 0x0f);

}

void _enablePlanar8Vga()
{

  _setRegisterIndexVga(0x3c4, 0x04, 0x06);  /* Turn off chain-4 */
  _setRegisterIndexVga(0x3d4, 0x14, 0x00);  /* Turn off double-word mode */
  _setRegisterIndexVga(0x3d4, 0x17, 0xe3);  /* Turn off word mode */

}

void _augmentYResVga()
{

  _setRegisterVga(0x3c2, 0xe3);                /* Sync polarity */
  _setRegisterIndexVga(0x3d4, 0x10, 0xea);     /* Vertical retrace start */
  _setRegisterIndexVga(0x3d4, 0x11, 0xac);     /* Vertical retrace end */
  _setRegisterIndexVga(0x3d4, 0x12, 0xdf);     /* Vertical display enable end */
  _setRegisterIndexVga(0x3d4, 0x15, 0xe7);     /* Vertical blank start */
  _setRegisterIndexVga(0x3d4, 0x16, 0x06);     /* Vertical blank end */
  _setRegisterIndexBitVga(0x3d4, 0x11, 7, 0);  /* Turn off write protect */
  _setRegisterIndexVga(0x3d4, 0x06, 0x0d);     /* Vertical total */
  _setRegisterIndexVga(0x3d4, 0x07, 0x3e);     /* Overflow register */
  _setRegisterIndexBitVga(0x3d4, 0x11, 7, 1);  /* Turn on write protect */

}

/* Display routines */

void _clearScreenBufferVga()
{

  unsigned char gr6 = _getRegisterIndexVga(0x3ce, 0x06);
  int graphicsMode = gr6&0x01;
  int memoryMap = (gr6&0x0c)>>2;
  unsigned long mapStart[4] = {0xa0000, 0xa0000, 0xb0000, 0xb8000};
  unsigned long mapEnd[4] = {0xc0000, 0xb0000, 0xb8000, 0xc0000};
  unsigned long videoStart = mapStart[memoryMap];
  unsigned long videoEnd = mapEnd[memoryMap];

  if( graphicsMode )
  {

    /*** Test to see if write mode altering or any other tweaks keep this function from working ***/

    unsigned char gr1 = _getRegisterIndexVga(0x3ce, 0x01);
    _setRegisterIndexVga(0x3ce, 0x01, 0x00);  /* Disable set/reset mode */
    unsigned char sr2 = _getRegisterIndexVga(0x3c4, 0x02);
    _setRegisterIndexVga(0x3c4, 0x02, 0x0f);  /* Select all 4 planes for writing */

    unsigned long address;
    _farsetsel(_dos_ds);
    for( address = videoStart; address<videoEnd; address += 4 )
      _farnspokel(address, 0);

    /* Restore registers */
    _setRegisterIndexVga(0x3ce, 0x01, gr1);
    _setRegisterIndexVga(0x3c4, 0x02, sr2);

  }
  else
  {

    unsigned long address;
    _farsetsel(_dos_ds);
    for( address = videoStart; address<videoEnd; address += 4 )
      _farnspokel(address, 0x07200720);

  }

  _setCursorPositionVga(0, 0);

}

unsigned int _truncatePaletteVga = 0;

void _setPaletteVga( unsigned short startIndex, unsigned short entries, unsigned long* palette )
{

  outportb(0x3c8, startIndex);  /* Set write palette start index */

  int k;
  for( k = startIndex; k<entries; k++ )
  {

    unsigned long entry;

    if( _truncatePaletteVga )
      entry = palette[entry]>>2;
    else
      entry = palette[entry];

    outportb(0x3c9, _componentRed32(entry));
    outportb(0x3c9, _componentGreen32(entry));
    outportb(0x3c9, _componentBlue32(entry));

  }

}

void _setActiveDisplayAddressVga( unsigned short offset )
{

  outportb(0x3d4, 0x0c);  /* Start address high byte */
  outportb(0x3d5, (unsigned char) (offset>>8));

  outportb(0x3d4, 0x0d);  /* Start address low byte */
  outportb(0x3d5, (unsigned char) offset);

}

void _setCursorPositionVga( unsigned char x, unsigned char y )
{

  __dpmi_regs reg;

  /* Call INT 10 - function 0Fh (get cursor page) */
  /* Stores active display page in register bh */
  reg.h.ah = 0x0f;
  __dpmi_int(0x10, &reg);

  /* Call INT 10 - function 02h (set cursor position) */
  reg.h.ah = 0x02;
  /* "reg.h.bh" already set to current page */
  reg.h.dh = y;
  reg.h.dl = x;
  __dpmi_int(0x10, &reg);

}
