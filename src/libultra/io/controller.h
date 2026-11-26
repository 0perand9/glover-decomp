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

/* ---------------------------------------------------------------------------
 * The controller side: io/controller.c (0x801CF8C0) and io/contreaddata.c
 * (0x801CF530). Every layout below is read off those six functions.
 */

/* The number of joyports osContInit asks the PIF about, the
 * "addiu $v0, $zero, 0x4" it stores into __osMaxControllers at 0x801CF9A4. */
#define MAXCONTROLLERS 4

/* The two caller-facing records. The SDK keeps these in its public header;
 * this tree has no counterpart for it, so they sit with their only users.
 *
 * OSContStatus is four bytes: __osContGetInitData steps `data` by 4
 * ("addiu $t1, $t1, 0x4" at 0x801CFB00), stores a halfword at +0, a byte at
 * +2 and the error nibble at +3. OSContPad is six: osContGetReadData steps by
 * 6, stores a halfword at +0, bytes at +2 and +3 and the error nibble at +4.
 */
typedef struct {
    /* 0x0 */ u16 type;
    /* 0x2 */ u8  status;
    /* 0x3 */ u8  errno;
} OSContStatus;

typedef struct {
    /* 0x0 */ u16 button;
    /* 0x2 */ s8  stick_x;
    /* 0x3 */ s8  stick_y;
    /* 0x4 */ u8  errno;
} OSContPad;

/* The image handed to the PIF, 0x40 bytes: __osSiRawStartDma moves exactly
 * 64. Fifteen words of command stream and a status word -- both pack
 * functions clear the first fifteen with a word loop counting 14 down to 0
 * and then store 1 at +0x3C on its own.
 */
typedef struct {
    /* 0x00 */ u32 ramarray[15];
    /* 0x3C */ u32 pifstatus;
} OSPifRam;

/* One joyport's slot in the command stream, eight bytes either way (both
 * loops step by 8 and copy with a lwl/lwr pair, so the record has no
 * alignment the compiler could rely on at the destination). The first four
 * bytes are common; the reply half differs by command. __osPackReadData
 * writes +4 as a halfword and +6/+7 as bytes; __osPackRequestData writes
 * four separate bytes there, and __osContGetInitData reads +4, +5 and +6 as
 * bytes, building the type as (+5 << 8) | +4.
 */
typedef struct {
    /* 0x0 */ u8  dummy;
    /* 0x1 */ u8  txsize;
    /* 0x2 */ u8  rxsize;
    /* 0x3 */ u8  cmd;
    /* 0x4 */ u16 button;
    /* 0x6 */ s8  stick_x;
    /* 0x7 */ s8  stick_y;
} __OSContReadFormat;

typedef struct {
    /* 0x0 */ u8 dummy;
    /* 0x1 */ u8 txsize;
    /* 0x2 */ u8 rxsize;
    /* 0x3 */ u8 cmd;
    /* 0x4 */ u8 typeh;
    /* 0x5 */ u8 typel;
    /* 0x6 */ u8 status;
    /* 0x7 */ u8 dummy1;
} __OSContRequesFormat;

/* The PIF reports a channel error in the top two bits of the rxsize byte it
 * hands back: "andi $v0, $v0, 0xC0" then "srl $v0, $v0, 4" in both readers. */
#define CHNL_ERR_MASK 0xC0
#define CHNL_ERR(format) (((format).rxsize & CHNL_ERR_MASK) >> 4)

#define ARRLEN(x) ((s32)(sizeof(x) / sizeof(x[0])))

/* Command bytes and their transmit/receive lengths, each an immediate in one
 * of the two pack functions: the status request is cmd 0 with tx 1 / rx 3
 * (0x801CFB58, 0x801CFB60), the button read is cmd 1 with tx 1 / rx 4
 * (0x801CF694, 0x801CF69C). 0xFF pads, 0xFE ends the stream, and 1 in the
 * status word tells the PIF to run it. */
#define CONT_CMD_REQUEST_STATUS 0
#define CONT_CMD_READ_BUTTON    1

#define CONT_CMD_REQUEST_STATUS_TX 1
#define CONT_CMD_READ_BUTTON_TX    1

#define CONT_CMD_REQUEST_STATUS_RX 3
#define CONT_CMD_READ_BUTTON_RX    4

#define CONT_CMD_NOP 0xFF
#define CONT_CMD_END 0xFE
#define CONT_CMD_EXE 1

extern s32 __osSiRawStartDma(s32 direction, void *dramAddr);

extern void __osContGetInitData(u8 *pattern, OSContStatus *data);
extern void __osPackRequestData(u8 cmd);

/* The controller-side globals, 0x802AE8C0-0x802AE941, in address order. Their
 * widths are read off the accesses: the two u8s are only ever lbu/sb, the PIF
 * image is word-stored and handed to a 64-byte DMA, and the timer queue and
 * its one-slot buffer are the pair osContInit gives osCreateMesgQueue with a
 * count of 1. __osEepromTimer is not touched by either controller object --
 * its only users are the EEPROM objects, which hand it to osSetTimer.
 */
extern OSTimer     __osEepromTimer;     /* 0x802AE8C0, 0x20 */
extern OSMesgQueue __osEepromTimerQ;    /* 0x802AE8E0, 0x18 */
extern OSMesg      __osEepromTimerMsg;  /* 0x802AE8F8 */
extern u8          __osMaxControllers;  /* 0x802AE8FC */
extern OSPifRam    __osContPifRam;      /* 0x802AE900, 0x40 */
extern u8          __osContLastCmd;     /* 0x802AE940 */

/* ---------------------------------------------------------------------------
 * The EEPROM side: io/conteepprobe.c, conteepwrite.c, conteepread.c and the
 * two long-transfer objects. Every value below is an immediate in one of
 * those objects' functions.
 */

/* Both range checks are "address > blocks", read off the "sltiu $v0, $v0,
 * 0x41" at 0x801CFCC0 and 0x801D008C. The 16-kbit one compares a u8 against
 * 256, can never be true, and leaves no instruction at all. */
#define EEPROM_MAXBLOCKS 64
#define EEP16K_MAXBLOCKS 256

/* The device-type bits of the status halfword and the busy bit of the status
 * byte: "andi $v1, $v1, 0xC000" then compares against 0x8000 and 0xC000, and
 * "andi $v0, $v0, 0x80" in the wait loops at 0x801CFD00 and 0x801D00CC. */
#define CONT_EEPROM      0x8000
#define CONT_EEP16K      0x4000
#define CONT_EEPROM_BUSY 0x80

/* "addiu $v0, $zero, 0x8" at 0x801CFCF0 and 0x801D00BC. */
#define CONT_NO_RESPONSE_ERROR 0x8

/* The 12-byte EEPROM record: three unaligned words in every copy. */
typedef struct {
    /* 0x0 */ u8 txsize;
    /* 0x1 */ u8 rxsize;
    /* 0x2 */ u8 cmd;
    /* 0x3 */ u8 address;
    /* 0x4 */ u8 data[EEPROM_BLOCK_SIZE];
} __OSContEepromFormat;

/* The EEPROM command bytes and their transmit/receive lengths, each an
 * immediate stored into a record by one of the three packers. */
#define CONT_CMD_READ_EEPROM  4
#define CONT_CMD_WRITE_EEPROM 5

#define CONT_CMD_READ_EEPROM_TX  2
#define CONT_CMD_WRITE_EEPROM_TX 10

#define CONT_CMD_READ_EEPROM_RX  8
#define CONT_CMD_WRITE_EEPROM_RX 1

/* 0x802AE950, 0x40 bytes: the EEPROM objects' own PIF image, whose status
 * word is the 0x802AE98C the two packers and __osEepStatus store through. */
extern OSPifRam __osEepPifRam;

/* The status probe, io/conteepwrite.c at 0x801CFE9C. conteepread.c and
 * conteepprobe.c both call INTO that object for it, never the other way
 * round, which is what fixes which file owns it. It fills an OSContStatus:
 * the body stores a halfword at +0 and bytes at +2 and +3 through its second
 * argument, and both callers read "lhu 0x0" / "lbu 0x2" off the same local. */
extern s32 __osEepStatus(OSMesgQueue *mq, OSContStatus *data);

#endif
