/*
**  DOSINFO.C
*/

#include <stdio.h>
#include <dpmi.h>
#include <go32.h>


#define _segmentOffsetToFlat(addr)  ((((addr)&0xffff0000)>>12)+((addr)&0x0000ffff))
  /* Converts a segment/offset pair represented in a single long word into the equivalent flat memory model address */

#define _flatToSegment(addr)  (((addr)>>4)&0xffff)
/* Returns the normalized segment of a flat memory model address */

#define _flatToOffset(addr)  ((addr)&0x000f)
  /* Returns the normalized offset of a flat memory model address */


typedef struct
{

  unsigned char   level;             /* 0 for DOS 4.0 */
  unsigned char   reserved;
  unsigned short  lengthData;        /* Length of remainder of block (14) */
  unsigned short  controlFlags;      /* bit 0 set for blink, clear for intensity, others reserved */
  unsigned char   modeType;          /* Set to 1 for text mode, 2 for graphics mode */
  unsigned char   reserved2;
  unsigned short  colors;            /* Set to 0 for monochrome, otherwise to bpp */
  unsigned short  pixelColumns;
  unsigned short  pixelRows;
  unsigned short  characterColumns;
  unsigned short  characterRows;

}  __attribute__ ((packed))  _modeInfoBlockDos;

int _getModeInfoDos( _modeInfoBlockDos* buffer );
  /* Returns 0 if successful */
  /* Returns 1 if function is not supported */


int _getModeInfoDos( _modeInfoBlockDos* buffer )
{

  __dpmi_regs reg;
  int k;

  /* Use temporary transfer buffer to store data */
  unsigned long bufferAddress = __tb;

  /* Intitialize transfer buffer to zero */
  for( k = 0; k<18; k += 4 )
    _farpokel(_dos_ds, bufferAddress+k, 0);

  /* Call INT 21 - function 44h, ch (IOCTL - DOS 3.3 and above) */
  reg.h.ah = 0x44;
  reg.h.al = 0x0c;
  reg.x.bx = 0x01;  /* STDOUT handle */
  reg.h.ch = 0x03;  /* Select CON device */
  reg.h.cl = 0x7f;  /* Get display info */
  reg.x.ds = _flatToSegment(bufferAddress);
  reg.x.dx = _flatToOffset(bufferAddress);
  reg.x.flags = 0x0001;  /* Set to return error by default */
  __dpmi_int(0x21, &reg);

  /* Copy resulting data to extended memory */
  dosmemget(bufferAddress, 18, buffer);

  /* Return error if BIOS function call failed */
  if( !(reg.x.flags&0x0001) )
    return 1;  /* DOS error code is returned in AX */

  return 0;

}


int main()
{

  _modeInfoBlockDos info;
  if( _getModeInfoDos(&info) )
    printf("ERROR!!!\n");

  printf("level: %x\n", info.level);
  printf("reserved: %x\n", info.reserved);
  printf("lengthData: %x\n", info.lengthData);
  printf("control flag: %x\n", info.controlFlags);
  printf("mode type: %x\n", info.modeType);
  printf("reserved2: %x\n", info.reserved2);
  printf("colors: %x\n", info.colors);
  printf("pixelColumns: %x\n", info.pixelColumns);
  printf("pixelRows: %x\n", info.pixelRows);
  printf("characterColumns: %x\n", info.characterColumns);
  printf("characterRows: %x\n", info.characterRows);


  return 0;

}
