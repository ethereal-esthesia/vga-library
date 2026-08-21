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

void displayFont( int bpc, unsigned char* table )
{

  if( table==NULL )
    return;

  /* Display font at specified address */

  int xRes = 640;
  int yRes = 480;

  _setModeVga(0x11);
  _initRes(xRes, yRes);

  int row = 0, col = 0;
  int character, arrayPointer, charRow;

  for( character = 0, arrayPointer = 0; character<256; character++ )
  {

    for( charRow = 0; charRow<bpc; charRow++, arrayPointer++ )
    {

      unsigned long outAddress = 0xa0000;
      outAddress += col/8;
      outAddress += (row+charRow)*(xRes>>3);
      _farpokeb(_dos_ds, outAddress, table[arrayPointer]);

    }

    col += 8;
    if( col+8 >= xRes )
    {

      col = 0;
      row += bpc;

    }

  }

  getKey();

}

void _readFontTableVga( unsigned long address, unsigned char** table )
{

  /* Get bytes-per-character */
  int charSize = (_getRegisterIndexVga(0x3d4, 0x09)&0x1f)+1;

  /* Set table size */
  *table = (unsigned char*)malloc(charSize<<8);
  if( *table==NULL )
    return;

  /* Enable font memory access and store original values */
  unsigned char gr4 = _getRegisterIndexVga(0x3ce, 0x04);
  _setRegisterIndexVga(0x3ce, 0x04, 0x02);  /* Set read plane to plane 2 */
  unsigned char gr5 = _getRegisterIndexVga(0x3ce, 0x05);
  _setRegisterIndexVga(0x3ce, 0x05, 0x00);  /* Odd/even off for graphics controller, write and read mode 0 */
  unsigned char gr6 = _getRegisterIndexVga(0x3ce, 0x06);
  _setRegisterIndexBitVga(0x3ce, 0x06, 1, 0);  /* Odd/even host addressing off */
  unsigned char sr4 = _getRegisterIndexVga(0x3c4, 0x04);
  _setRegisterIndexBitVga(0x3c4, 0x04, 2, 1);  /* Odd/even off for sequencer */


  int character, charRow, arrayPointer, videoPointer;
  for( character = 0, arrayPointer = 0, videoPointer = 0; character<256; character++, videoPointer += 32 )
    for( charRow = 0; charRow<charSize; charRow++, arrayPointer++ )
      (*table)[arrayPointer] = _farpeekb(_dos_ds, address+videoPointer+charRow);

  /* Restore registers */
  _setRegisterIndexVga(0x3ce, 0x04, gr4);
  _setRegisterIndexVga(0x3ce, 0x05, gr5);
  _setRegisterIndexVga(0x3ce, 0x06, gr6);
  _setRegisterIndexVga(0x3c4, 0x04, sr4);

}

void _writeFontTableVga( unsigned long address, unsigned char* table )
{

  if( table==NULL )
    return;

  /* Get bytes-per-character */
  int charSize = (_getRegisterIndexVga(0x3d4, 0x09)&0x1f)+1;

  /* Enable font memory access and store original values */
  unsigned char gr5 = _getRegisterIndexVga(0x3ce, 0x05);
  _setRegisterIndexVga(0x3ce, 0x05, 0x00);  /* Odd/even off for graphics controller, write and read mode 0 */
  unsigned char gr6 = _getRegisterIndexVga(0x3ce, 0x06);
  _setRegisterIndexBitVga(0x3ce, 0x06, 1, 0);  /* Odd/even host addressing off */
  unsigned char sr2 = _getRegisterIndexVga(0x3c4, 0x02);
  _setRegisterIndexVga(0x3c4, 0x02, 0x04);  /* Set write plane to plane 2 */
  unsigned char sr4 = _getRegisterIndexVga(0x3c4, 0x04);
  _setRegisterIndexBitVga(0x3c4, 0x04, 2, 1);  /* Odd/even off for sequencer */

  int character, charRow, arrayPointer, videoPointer;
  _farsetsel(_dos_ds);
  for( character = 0, arrayPointer = 0, videoPointer = 0; character<256; character++, videoPointer += 32 )
    for( charRow = 0; charRow<charSize; charRow++, arrayPointer++ )
      _farnspokeb(address+videoPointer+charRow, table[arrayPointer]);

  /* Restore registers */
  _setRegisterIndexVga(0x3ce, 0x05, gr5);
  _setRegisterIndexVga(0x3ce, 0x06, gr6);
  _setRegisterIndexVga(0x3c4, 0x02, sr2);
  _setRegisterIndexVga(0x3c4, 0x04, sr4);

}

int main()
{

  modeTableVga saveState;
  if( storeModeVga(&saveState) )
    return 1;

  unsigned char* primaryFontTable;
  unsigned char* secondaryFontTable;

  unsigned char gr6 = _getRegisterIndexVga(0x3ce, 0x06);
  int graphicsMode = gr6&0x01;
  int memoryMap = (gr6&0x0c)>>2;

  /* Store font if in a CGA text mode (memory map 3) */
  if( !graphicsMode && memoryMap==0x03 )
  {

    /* Store text font */
    unsigned long tableAddress = 0xb8000;

    unsigned char sr3 = _getRegisterIndexVga(0x3c4, 0x03);
    unsigned long offsetTable1 = ((sr3&0x03)<<14)|((sr3&0x10)<<9)+tableAddress;
    if( offsetTable1>= 0xc0000 )
      offsetTable1 -= 0x10000;  /* Wrap offset */
    unsigned long offsetTable2 = ((sr3&0x0c)<<12)|((sr3&0x20)<<8)+tableAddress;
    if( offsetTable2>= 0xc0000 )
      offsetTable2 -= 0x10000;  /* Wrap offset */

    _readFontTableVga(offsetTable1, &(primaryFontTable));
    if( offsetTable1!=offsetTable2 )
      _readFontTableVga(offsetTable2, &(secondaryFontTable));
    else
      secondaryFontTable = NULL;

  }

  if( primaryFontTable==NULL )
  {
    printf("No font table.\n");
    return 1;
  }

  int bpc = (_getRegisterIndexVga(0x3d4, 0x09)&0x1f)+1;

  displayFont(bpc, primaryFontTable);

  if( secondaryFontTable!=NULL )
    displayFont(bpc, secondaryFontTable);

  restoreModeVga(&saveState);
  return 0;

}
