#ifndef _CONTROLLER_H_
#define _CONTROLLER_H_

#include "common.h"
#include "../os/osint.h"

/* The controller/EEPROM private header. The SDK keeps one beside these
 * sources, the same arrangement siint.h, piint.h and viint.h already use in
 * this directory; everything declared here is established from this ROM.
 *
 * The EEPROM page is 8 bytes: osEepromLongRead's loop at 0x801D03B4 advances
 * the buffer by 8 and the remaining length by -8 per osEepromRead call, and
 * osEepromLongWrite's does the same.
 */
#define EEPROM_BLOCK_SIZE 8

/* osEepromProbe's two answers, the immediates in its "addiu $s0, $zero, 0x1"
 * and "addiu $s0, $zero, 0x2" at 0x801CFC20 and 0x801CFC10, selected on the
 * status halfword's top two bits being 0x8000 or 0xC000. */
#define EEPROM_TYPE_4K  1
#define EEPROM_TYPE_16K 2

extern s32 osEepromRead(OSMesgQueue *mq, u8 address, u8 *buffer);
extern s32 osEepromWrite(OSMesgQueue *mq, u8 address, u8 *buffer);

/* The status probe, io/conteepwrite.c at 0x801D0230. conteepread.c and
 * conteepprobe.c both call INTO that object for it, never the other way
 * round, which is what fixes which file owns it. */
extern s32 __osEepStatus(OSMesgQueue *mq, u16 *status);

#endif
