#ifndef _CONTEEP_PENDING_H_
#define _CONTEEP_PENDING_H_

/* PENDING: the driver folds this file into controller.h at merge. It exists
 * only because controller.h is owned by the controller.c/contreaddata.c work
 * while the three EEPROM objects (conteepwrite.c, conteepread.c,
 * conteeplongwrite.c) land; everything here is established from those three
 * objects' code in this ROM.
 *
 * It is written to work both after controller.h and without it, and the
 * second case is not a convenience: controller.h declares
 * "__osEepStatus(OSMesgQueue *, u16 *)", and the function's own body at
 * 0x801CFE9C writes a halfword at +0, a byte at +2 and a byte at +3 through
 * that pointer, i.e. it takes an OSContStatus *. The two prototypes cannot be
 * visible together, so conteepwrite.c (which defines the function) and
 * conteepread.c (which passes it an OSContStatus) include this file INSTEAD
 * of controller.h until the header is corrected. conteeplongwrite.c needs
 * neither prototype and includes both.
 */
#include "common.h"
#include "../os/osint.h"

#ifndef EEPROM_BLOCK_SIZE
#define EEPROM_BLOCK_SIZE 8
#endif

/* Four controller channels precede the EEPROM's in a PIF command image: every
 * packer and unpacker in these objects steps over exactly four bytes
 * ("addiu $v0, $zero, 0x3" counting down to -1) before the request record. */
#ifndef MAXCONTROLLERS
#define MAXCONTROLLERS 4
#endif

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

/* The top two bits of a record's rxsize byte come back as the channel's error
 * and are returned shifted down: "andi $v0, $v0, 0xC0" / "srl ..., 4". */
#define CHNL_ERR_MASK    0xC0
#define CHNL_ERR(format) (((format).rxsize & CHNL_ERR_MASK) >> 4)

#define ARRLEN(x) ((s32)(sizeof(x) / sizeof(x[0])))

/* The 64-byte PIF RAM image: fifteen command words and the status word. The
 * split at 0x3C is the ROM's -- both packers fill words 14..0 with 0xFF and
 * then store the status word separately through its own address. */
typedef struct {
    /* 0x00 */ u32 ramarray[15];
    /* 0x3C */ u32 pifstatus;
} OSPifRam;

/* What __osEepStatus hands back: "sh" at +0, "sb" at +2 and +3. */
typedef struct {
    /* 0x0 */ u16 type;
    /* 0x2 */ u8 status;
    /* 0x3 */ u8 errno;
} OSContStatus;

/* The 8-byte status request record, built on __osEepStatus's stack at
 * 0x10($sp)..0x17($sp) and copied in and out of the image as two unaligned
 * words. */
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

/* The 12-byte EEPROM record: three unaligned words in every copy. */
typedef struct {
    /* 0x0 */ u8 txsize;
    /* 0x1 */ u8 rxsize;
    /* 0x2 */ u8 cmd;
    /* 0x3 */ u8 address;
    /* 0x4 */ u8 data[EEPROM_BLOCK_SIZE];
} __OSContEepromFormat;

/* Command bytes and their transmit/receive lengths, each an immediate stored
 * into a record by one of the three packers. */
#define CONT_CMD_REQUEST_STATUS 0
#define CONT_CMD_READ_EEPROM    4
#define CONT_CMD_WRITE_EEPROM   5

#define CONT_CMD_REQUEST_STATUS_TX 1
#define CONT_CMD_READ_EEPROM_TX    2
#define CONT_CMD_WRITE_EEPROM_TX   10

#define CONT_CMD_REQUEST_STATUS_RX 3
#define CONT_CMD_READ_EEPROM_RX    8
#define CONT_CMD_WRITE_EEPROM_RX   1

#define CONT_CMD_NOP 0xFF
#define CONT_CMD_END 0xFE
#define CONT_CMD_EXE 1

/* 0x802AE950, 0x40 bytes. The SDK defines it in one of the EEPROM objects;
 * here its bytes are still in the .bss filler and ownership is pending. */
extern OSPifRam __osEepPifRam;

/* controller.c's: the last command byte sent to the PIF at 0x802AE940, and
 * the EEPROM timer, its queue and that queue's one-slot buffer at 0x802AE8C0,
 * 0x802AE8E0 and 0x802AE8F8 (osContInit creates the queue over the buffer at
 * 0x801CFA18). */
extern u8 __osContLastCmd;
extern OSTimer __osEepromTimer;
extern OSMesgQueue __osEepromTimerQ;
extern OSMesg __osEepromTimerMsg;

/* Neighbours' entry points these objects call and no header here declares
 * yet: si/sirawdma.c, os/recvmesg.c, os/settimer.c. */
extern s32 __osSiRawStartDma(s32 direction, void *dramAddr);
extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);
extern s32 osSetTimer(OSTimer *t, OSTime countdown, OSTime interval, OSMesgQueue *mq, OSMesg msg);

#ifndef _CONTROLLER_H_
extern s32 __osEepStatus(OSMesgQueue *mq, OSContStatus *data);
#endif

#endif
