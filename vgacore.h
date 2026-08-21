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
**  VGA core functions - VGA BIOS interface routines
*/


#ifndef _VGACORE_H
#define _VGACORE_H

#include <pc.h>           /* For port access */
#include <sys/farptr.h>   /* For far pointer routines */
#include <go32.h>         /* For "_dos_ds" & "__tb" */
#include <dpmi.h>         /* For DPMI functions */
#include <stdlib.h>       /* For "NULL" definition */

#ifdef __cplusplus
extern "C" {
#endif


/* BIOS and memory interface routines */

#define _segmentOffsetToFlat( address )  ( (((address)&0xffff0000)>>12) + ((address)&0x0000ffff) )
  /* Converts a segment/offset pair represented in a single long word into the equivalent flat memory model address */

#define _flatToSegment( address )  ( ((address)>>4) & 0xffff )
  /* Returns the normalized segment of a flat memory model address */

#define _flatToOffset( address )  ( (address) & 0x000f )
  /* Returns the normalized offset of a flat memory model address */

/*
 * Overview of VGA ports
 *
 * These registers can be directly accessed using "_getRegisterVga" and "_setRegisterVga":
 *
 *   Write  Read
 *   3C2h   3CCh  Miscellaneous output
 *    -     3C2h  Input status register 0
 *   3C3h   3C3h  Motherboard sleep
 *   3C6h   3C6h  DAC pixel mask
 *   3C7h    -    Pixel address read mode
 *    -     3C7h  DAC state
 *   3C8h   3C8h  Pixel mask write mode
 *   3C9h   3C9h  Pixel data
 *   3DAh   3CAh  Feature control register (3BAh in monochrome modes)
 *    -     3DAh  Input Status register 1 (3BAh in monochrome modes)
 *
 * The following registers require an index to be specified when addressing them:
 *
 *   Write  Read
 *   3C0h   3C1h  Attribute controller
 *   3C4h   3C4h  Sequencer
 *   3CEh   3CEh  Graphics controller
 *   3D4h   3D4h  CRT controller index (3B4h in monochrome modes)
 */

unsigned char _getRegisterVga( unsigned short reg );
  /* Reads register, "reg" using index, "index" */
  /* When reading from port 3C1h, the index value must be ored with 20h to prevent the screen from blanking */

void _setRegisterVga( unsigned short reg, unsigned char i );
  /* Writes to register, "reg" using index, "index" */
  /* When writing to port 3C0h, the index must be ored with 20h to prevent the screen from blanking */
  /*   The palette can only be modified while blanking has been activated in this fashion */
unsigned char _getRegisterIndexVga( unsigned short reg, unsigned char index );
  /* Reads register, "reg" using index, "index" */
  /* When reading from port 3C1h, the index value must be ored with 20h to prevent the screen from blanking */

void _setRegisterIndexVga( unsigned short reg, unsigned char index, unsigned char i );
  /* Writes to register, "reg" using index, "index" */
  /* When writing to port 3C0h, the index must be ored with 20h to prevent the screen from blanking */
  /*   The palette can only be modified while blanking has been activated in this fashion */

int _getRegisterIndexBitVga( unsigned short reg, unsigned char index, int bit );
  /* Reads register, "reg" using index, "index" */
  /* Returns 1 if specified bit was active, otherwise 0 */
  /* Bits are numbered 0-7 */
  /* Note: When reading from port 3C1h, the index value must be ored with 20h to prevent the screen from blanking */

void _setRegisterIndexBitVga( unsigned short reg, unsigned char index, int bit, int setStatus );
  /* Writes "setStatus" to register, "reg" using index, "index" at the specified bit */
  /* Bits are numbered 0-7 */
  /* Note: When writing to port 3C0h, the index must be ored with 20h to prevent the screen from blanking */

#define _verticalScanInactiveVga  (inportb(0x3da)&8)

#define _horizontalScanInactiveVga  (inportb(0x3da)&1)

/* Mode setting */

typedef struct
{

  unsigned long   functionalityTablePtr;  /* Pointer to conventional memory address of functionality table */
  unsigned char   videoMode;
  unsigned short  numberOfCharacterColumns;
  unsigned short  videoBufferLength;
  unsigned short  videoBufferOffset;
  unsigned short  cursorPositionTable[8];
  unsigned char   cursorEndLine;
  unsigned char   cursorStartLine;
  unsigned char   activeDisplayPage;
  unsigned short  crtcRegisterAddress;
  unsigned char   crtcRegisterSetting3x8;
  unsigned char   crtcRegisterSetting3x9;
  unsigned char   numberOfCharacterRows;
  unsigned short  bytesPerCharacter;
  unsigned char   activeDisplayCombinationCode;  /* See below */
  unsigned char   inactiveDisplayCombinationCode;  /* See below */
  unsigned short  numberOfColors;
  unsigned char   totalPagesSupported;
  unsigned char   numberOfScanLines;  /* See below */
  unsigned char   primaryCharacterBlock;
  unsigned char   secondaryCharacterBlock;
  unsigned char   miscFlags;  /* See below */
  unsigned char   reserved[3];
  unsigned char   totalVideoMemory;  /* Actual available memory is ("totalVideoMemory" + 1) * 64k, up to 256k (see below) */
  unsigned char   saveAreaFlags;  /* See below */
  unsigned char   reserved2[12];

  unsigned char  functionalityTable[16];  /* Reserved for copy of functionality table data (see below) */

}  __attribute__ ((packed))  _modeInfoBlockVga;

/* Functionality table flags for bytes 0h-Eh */
#define _VGA_TABLE_0h_MODE_00h_SUPPORTED  0x01
#define _VGA_TABLE_0h_MODE_01h_SUPPORTED  0x02
#define _VGA_TABLE_0h_MODE_02h_SUPPORTED  0x04
#define _VGA_TABLE_0h_MODE_03h_SUPPORTED  0x08
#define _VGA_TABLE_0h_MODE_04h_SUPPORTED  0x10
#define _VGA_TABLE_0h_MODE_05h_SUPPORTED  0x20
#define _VGA_TABLE_0h_MODE_06h_SUPPORTED  0x40
#define _VGA_TABLE_0h_MODE_07h_SUPPORTED  0x80

#define _VGA_TABLE_1h_MODE_0Dh_SUPPORTED  0x20
#define _VGA_TABLE_1h_MODE_0Eh_SUPPORTED  0x40
#define _VGA_TABLE_1h_MODE_0Fh_SUPPORTED  0x80

#define _VGA_TABLE_2h_MODE_10h_SUPPORTED  0x01
#define _VGA_TABLE_2h_MODE_11h_SUPPORTED  0x02
#define _VGA_TABLE_2h_MODE_12h_SUPPORTED  0x04
#define _VGA_TABLE_2h_MODE_13h_SUPPORTED  0x08

#define _VGA_TABLE_7h_200_SCANLINES_SUPPORTED  0x01
#define _VGA_TABLE_7h_350_SCANLINES_SUPPORTED  0x02
#define _VGA_TABLE_7h_400_SCANLINES_SUPPORTED  0x04

/* "functionalityTable[0x08]" gives the maximum number of character sets allocated for text modes */

/* "functionalityTable[0x09]" gives the number of character sets active in text modes */

#define _VGA_TABLE_Ah_ALL_MODES_AND_DISPLAYS_SUPPORTED  0x01
#define _VGA_TABLE_Ah_GREY_SUMMING_SUPPORTED            0x02
#define _VGA_TABLE_Ah_FONT_LOADING_SUPPORTED            0x04
#define _VGA_TABLE_Ah_DEFAULT_PALETTE_SUPPORTED         0x08
#define _VGA_TABLE_Ah_CURSOR_EMULATION_SUPPORTED        0x10
#define _VGA_TABLE_Ah_EGA_PALETTE_SUPPORTED             0x20
#define _VGA_TABLE_Ah_VIDEO_DAC_SUPPORTED               0x40
#define _VGA_TABLE_Ah_COLOR_PAGING_SUPPORTED            0x80

#define _VGA_TABLE_Bh_LIGHT_PEN_SUPPORTED           0x01
#define _VGA_TABLE_Bh_SAVE_RESTORE_STATE_SUPPORTED  0x02
#define _VGA_TABLE_Bh_INTENSITY_BLINKING_SUPPORTED  0x04
#define _VGA_TABLE_Bh_DISPLAY_CODE_SUPPORTED        0x08

/* Functionality table byte Eh */
#define _VGA_TABLE_Eh_512_CHARACTER_SET_SUPPORTED       0x01
#define _VGA_TABLE_Eh_DYNAMIC_SAVE_AREA_SUPPORTED       0x02
#define _VGA_TABLE_Eh_ALPHA_FONT_OVERRIDE_SUPPORTED     0x04
#define _VGA_TABLE_Eh_GRAPHICS_FONT_OVERRIDE_SUPPORTED  0x08
#define _VGA_TABLE_Eh_PALETTE_OVERRIDE_SUPPORTED        0x10
#define _VGA_TABLE_Eh_DISPLAY_CODE_OVERRIDE_SUPPORTED   0x20

/* Display combination codes */
#define _VGA_DISPLAY_CODE_NO_ADAPTER          0x00
#define _VGA_DISPLAY_CODE_MDA_MONOCHROME      0x01
#define _VGA_DISPLAY_CODE_CGA_COLOR           0x02
#define _VGA_DISPLAY_CODE_EGA_COLOR           0x04
#define _VGA_DISPLAY_CODE_EGA_MONOCHROME      0x05
#define _VGA_DISPLAY_CODE_PGA_COLOR           0x06
#define _VGA_DISPLAY_CODE_VGA_MONO            0x07
#define _VGA_DISPLAY_CODE_VGA_COLOR           0x08
#define _VGA_DISPLAY_CODE_MCGA_DIGITAL_COLOR  0x0a
#define _VGA_DISPLAY_CODE_MCGA_MONOCHROME     0x0b
#define _VGA_DISPLAY_CODE_MCGA__ANALOG_COLOR  0x0c
#define _VGA_DISPLAY_CODE_UNKNOWN_ADAPTER     0xff

/* Number of scan lines */
#define _VGA_SCANLINES_200  0x00
#define _VGA_SCANLINES_350  0x01
#define _VGA_SCANLINES_400  0x02
#define _VGA_SCANLINES_480  0x03

/* Miscillaneous flags */
#define _VGA_MISC_FLAG_ALL_MODES_AND_DISPLAYS_SUPPORTED  0x01
#define _VGA_MISC_FLAG_GREY_SUMMING_SUPPORTED            0x02
#define _VGA_MISC_FLAG_MONO_DISPLAY_ATTACHED             0x04
#define _VGA_MISC_FLAG_DEFAULT_PALETTE_DISABLED          0x08
#define _VGA_MISC_FLAG_CURSOR_EMULATION_ENABLED          0x10
#define _VGA_MISC_FLAG_TEXT_BLINKING_ENABLED             0x20

/* Total video memory */
#define _VGA_TOTAL_MEMORY_64k   0x00
#define _VGA_TOTAL_MEMORY_128k  0x01
#define _VGA_TOTAL_MEMORY_192k  0x02
#define _VGA_TOTAL_MEMORY_256k  0x03

/* Save area flags */
#define _VGA_SAVE_AREA_FLAG_512_CHARACTER_SET_ACTIVE       0x01
#define _VGA_SAVE_AREA_FLAG_DYNAMIC_SAVE_AREA_ENABLED      0x02
#define _VGA_SAVE_AREA_FLAG_ALPHA_FONT_OVERRIDE_ACTIVE     0x04
#define _VGA_SAVE_AREA_FLAG_GRAPHICS_FONT_OVERRIDE_ACTIVE  0x08
#define _VGA_SAVE_AREA_FLAG_PALETTE_OVERRIDE_ACTIVE        0x10
#define _VGA_SAVE_AREA_FLAG_DCC_OVERRIDE_ACTIVE            0x20

int _getModeInfoVga( _modeInfoBlockVga* buffer );
  /* Stores VGA mode and controller information in "buffer" using INT 10 - function 1Bh */
  /* A copy of the function table specified by "functionTablePtr" is written to "functionTable" */
  /* Mode information corresponds to the VGA mode currently active */
  /* For further description of BIOS information see VGA standard specs */
  /* Returns 0 is successful */
  /* Returns 1 if function is not supported by BIOS and sets all values in "buffer" to 0 */

#define _VGA_STATE_HARDWARE  0x01
#define _VGA_STATE_BIOS      0x02
#define _VGA_STATE_PALETTE   0x04

void _storeModeSettingsVga( unsigned char settingSelect, unsigned char** stateBuffer );
  /* Stores VGA hardware, BIOS and palette information using INT 10 - function 1Ch */
  /* Allocates memory for "stateBuffer" and stores returned information there */
  /* Returns null value in "stateBuffer" if function is not supported by BIOS or if memory could not be allocated for the function */

void _restoreModeSettingsVga( unsigned char settingSelect, unsigned char* stateBuffer  );
  /* Restores VGA hardware, BIOS and palette information using INT 10 - function 1Ch */
  /* "stateBuffer" must first be initialized with a call to "_storeModeSettingsVga" */
  /* Function returns without performing any action if "stateBuffer" is a null pointer */

int _storeModeSettingsVga2( unsigned char settingSelect, _go32_dpmi_seginfo* stateBuffer );
  /* Stores VGA hardware, BIOS and/or palette information using INT 10 - function 1Ch */
  /* Settings can be combined with a logical or, e.g. "_VGA_STATE_HARDWARE | _VGA_STATE_BIOS" */
  /* Allocates a buffer for state data in real-mode memory and stores the pointer in "modeBlockAddress" */
  /* The memory block can be freed by passing "stateBuffer" to "_go32_dpmi_free_dos_memory" */
  /* Returns 0 is successful */
  /* Returns 1 if function is not supported by BIOS */
  /* Returns 2 if unable to allocate a conventional memory block (memory below 1mb) */

void _restoreModeSettingsVga2( unsigned char settingSelect, _go32_dpmi_seginfo* stateBuffer  );
  /* Restores VGA hardware, BIOS and/or palette information using INT 10 - function 1Ch */
  /* "buffer" must first be initialized with a call to "storeModeSettingsVga" */
  /* The original settings used for "_storeModeSettingsVga" must be used while calling this function */

#define _VGA_MODE_CLEAR_OFF  0x80

unsigned char _getModeVga();
  /* Returns current VGA mode */
  /* If mode was set with bit 7 set (memory clear off), the mode number is returned with bit 7 set */

void _setModeVga( unsigned char mode );

  /* Initializes specified VGA mode */
  /* EGA and VGA standard controllers do not clear the screen if bit 7 of "mode" is set */
  /* "_getModeVga()" can be used to determine if the call was successful */

  /*
   * Overview of standard VGA modes:
   *
   *   Text Modes
   *   ----------
   *
   *   Mode  Resolution  Colors      Pages  Reserved Memory             Compatibility
   *   00h   40x25        16 (grey)  8      B8000h - BFFFFh             CGA
   *   01h   40x25        16         8      B8000h - BFFFFh             CGA
   *   02h   80x25        16 (grey)  8      B8000h - BFFFFh             CGA
   *   03h   80x25        16         8      B8000h - BFFFFh             CGA
   *   07h   80x25         2 (mono)  1      B0000h - B7FFFh             MDA
   *
   *   Graphics Modes
   *   --------------
   *
   *   Mode  Resolution  Colors      Pages  Reserved Memory             Compatibility
   *   04h   320x200       4         1      B8000h - BFFFFh             CGA
   *   05h   320x200       4 (grey)  1      B8000h - BFFFFh             CGA
   *   06h   640x200       2         1      B8000h - BFFFFh             CGA
   *   0Dh   320x200      16         8      A0000h - AFFFFh (4 planes)  EGA
   *   0Eh   640x200      16         4      A0000h - AFFFFh (4 planes)  EGA
   *   0Fh   640x350       2 (mono)  2      A0000h - AFFFFh             EGA
   *   10h   640x350      16         2      A0000h - AFFFFh (4 planes)  EGA
   *   11h   640x480       2         1      A0000h - AFFFFh             MCGA
   *   12h   640x480      16         1      A0000h - AFFFFh (4 planes)  VGA
   *   13h   320x200     256         1      A0000h - AFFFFh             MCGA
   *   6Ah*  800x600      16         1      A0000h - AFFFFh (4 planes)  SVGA
   *
   * (*) This mode was defined by the VESA SVGA standard, VS890401 in October 1989 and was adopted by many VGA cards
   *
   * Video standard timeline:
   *
   *   1981  MDA/CGA
   *   1984  EGA
   *   1987  VGA
   *   1989  SVGA
   */

/***

NEEDS TESTING:

  0Fh  640x350  mono  2?  A0000h - AFFFFh  EGA - How do you switch pages ??

  Regular vga set page might work
  From EGA library:

    void setPage(int page)
    {

      union REGS reg;

      reg.h.ah = 5;
      reg.h.al = page;
      int86 (0x10,&reg,&reg);
    }

***/

void _setBpcTextVga( int bpc );
  /* Sets bytes per character to "bpc" in text modes and loads appropriate font */
  /* Valid values are 8, 14, and 16 - all other values are ignored */
  /* This function should only be called immediately after a video mode set */

void _disableDisplayVga();
  /* Disables screen refresh until a call to "_enableDisplayVga" is made */
  /* Useful for shutting screen off while making register modifications */

void _enableDisplayVga();
  /* Enables screen refresh after a call to "_disableDisplayVga" was made */

void _enableSetResetVga();
  /* Enables set/reset plotting in 16 color modes */

void _enablePlanar8Vga();
  /* Enables planar memory addressing for mode 13h to allow access to 256k instead of 64k */

void _augmentYResVga();
  /* Displays 240 and 480 scan-lines under 200 and 400 scan-line modes respectively */

/* Display routines */

void _clearScreenBufferVga();
  /* Clears all VGA memory on all four planes to 00h when in a graphics mode */
  /* Clears all VGA memory on planes 0 and 1 to spaces with attribute 07h when in a text mode */
  /* Positions the cursor to the upper-left corner of current page */
  /* All modified VGA registers are restored before function returns */

#define _componentRed32( color )  ( (unsigned char) ((color)>>16) )
#define _componentGreen32( color )  ( (unsigned char) ((color)>>8) )
#define _componentBlue32( color )  ( (unsigned char) (color) )
#define _rgbToColor32( r, g, b )  ( ((unsigned long)(r)<<16) | ((unsigned long)(g)<<8) | ((unsigned long)(b)) )

extern unsigned int _truncatePaletteVga;

void _setPaletteVga( unsigned short startIndex, unsigned short entries, unsigned long* palette );
  /* Sets hardware palette entries for color EGA/VGA graphic modes */
  /* Palette writes begin at "startIndex" and continue for the number of entries specified */
  /* "palette" must contain the entries to be written, in XRGB format */
  /* Unless the "_truncatePaletteVga" flag is set, entries are written in the format they are currently in */
  /* If "_truncatePaletteVga" is set, palette entries are truncated to the VGA standard 6bpp before being written */
  /* "_truncatePaletteVga" is set to 0 by default */

void _setActiveDisplayAddressVga( unsigned short offset );
  /* Sets visible video start offset */

void _setCursorPositionVga( unsigned char x, unsigned char y );
  /* Sets cursor position for text and graphics modes */
  /* Top left corner is 0, 0 */


#ifdef __cplusplus
}
#endif

#endif
