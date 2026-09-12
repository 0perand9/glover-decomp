#ifndef _PIINT_H_
#define _PIINT_H_

#include <PR/rcp.h>
#include "../os/osint.h"

/* The SDK's PI busy-wait, named as libreultra's src/io/pirawread.c calls it.
 * The shape is read off the ROM at 0x801D0414-0x801D043C: PI_STATUS_REG is
 * loaded once before the test and again at the top of each iteration, which is
 * what a leading read followed by a while loop produces. A plain
 * "while (IO_READ(PI_STATUS_REG) & 3);" does not, because it would re-test
 * before the first load. */
#define WAIT_ON_IOBUSY(stat)                                    \
    stat = IO_READ(PI_STATUS_REG);                              \
    while (stat & (PI_STATUS_DMA_BUSY | PI_STATUS_IO_BUSY)) {   \
        stat = IO_READ(PI_STATUS_REG);                          \
    }

/* OSPiHandle. Every offset below is an instruction in this ROM, and the two
 * objects that establish them are osCartRomInit (0x801D0AB0), which writes the
 * whole record for the cartridge, and __osEPiRawStartDma (0x801D06E0), which
 * reads four of the bytes out to the PI domain registers:
 *
 *   0x00 next        osCartRomInit links the handle onto __osPiTable with
 *                    "sw $v1, -0xC($s1)" where $s1 is handle + 0xC
 *   0x04 type        "sb $zero" -- the cartridge is device type 0
 *   0x05 latency     -> PI_BSD_DOM*_LAT, and the low byte of the header word
 *   0x06 pageSize    -> PI_BSD_DOM*_PGS, bits 16-19 of the header word
 *   0x07 relDuration -> PI_BSD_DOM*_RLS, bits 20-23 of the header word
 *   0x08 pulse       -> PI_BSD_DOM*_PWD, bits 8-15 of the header word
 *   0x09 domain      indexes the current-handle array and selects DOM1/DOM2
 *   0x0C baseAddress compared against and set to 0xB0000000, and or'ed with
 *                    the device address at every raw accessor
 *   0x10 speed       "sw $zero"
 *   0x14 transferInfo  osCartRomInit bzeroes 0x60 bytes from handle + 0x14,
 *                    which is the only thing that fixes this member's size;
 *                    nothing in the ROM reads a field inside it, so it is
 *                    declared as opaque words rather than given an invented
 *                    shape.
 */
typedef struct OSPiHandle_s {
    /* 0x00 */ struct OSPiHandle_s *next;
    /* 0x04 */ u8 type;
    /* 0x05 */ u8 latency;
    /* 0x06 */ u8 pageSize;
    /* 0x07 */ u8 relDuration;
    /* 0x08 */ u8 pulse;
    /* 0x09 */ u8 domain;
    /* 0x0C */ u32 baseAddress;
    /* 0x10 */ u32 speed;
    /* 0x14 */ u32 transferInfo[0x18];
} OSPiHandle;

/* The head of the singly linked handle list, at 0x801F55DC. Every rom-init
 * accessor pushes its own handle onto it under __osDisableInt; the list is
 * threaded through OSPiHandle's own +0x00 member. */
extern OSPiHandle *__osPiTable;

/* The two PI domains, as __osEPiRawStartDma's "bnez $a2" at 0x801D0754
 * separates them: domain 0 takes the DOM1 register set and anything else the
 * DOM2 set. */
#define PI_DOMAIN1 0
#define PI_DOMAIN2 1

/* The device types the rom-init accessors stamp into OSPiHandle's +0x04 byte.
 * The ROM fixes the VALUES and nothing else: osCartRomInit stores a zero,
 * osDriveRomInit an immediate 1, osLeoDiskInit an immediate 2. The names are
 * the reference decompilations' and are not confirmed by anything here. */
#define DEVICE_TYPE_CART 0
#define DEVICE_TYPE_BULK 1
#define DEVICE_TYPE_64DD 2

/* The message header and I/O message. Identical to the pair io/vimgr.c
 * derives for itself from the VI manager's own messages; the offsets here are
 * re-established independently from osEPiStartDma (0x801D08B0), which stores
 * the type with "sh $v0, 0x0($s0)", tests the priority with
 * "lbu $v1, 0x2($s0)" and plants the handle with "sw $a0, 0x14($s0)", and
 * from its caller at 0x801C3568-0x801C3584, which fills +0x02, +0x04, +0x08,
 * +0x0C and +0x10 and leaves +0x00 and +0x14 to the callee. */
typedef struct {
    /* 0x00 */ u16 type;
    /* 0x02 */ u8 pri;
    /* 0x03 */ u8 status;
    /* 0x04 */ OSMesgQueue *retQueue;
} OSMesgHdr;

typedef struct {
    /* 0x00 */ OSMesgHdr hdr;
    /* 0x08 */ void *dramAddr;
    /* 0x0C */ u32 devAddr;
    /* 0x10 */ u32 size;
    /* 0x14 */ OSPiHandle *piHandle;
} OSIoMesg;

/* The message priorities. Only HIGH is pinned by this ROM, and it is pinned
 * hard: osEPiStartDma materialises the literal 1 into a register and compares
 * the priority byte against it. */
#define OS_MESG_PRI_NORMAL 0
#define OS_MESG_PRI_HIGH   1

/* Message types, every one of them a halfword immediate stored into a
 * message's header somewhere in this ROM. 13 and 14 come from io/vimgr.c's
 * two event messages; 15 and 16 come from osEPiStartDma's direction test,
 * "addiu $v0, $zero, 0xF" for OS_READ and "addiu $v0, $zero, 0x10"
 * otherwise. The gap at 10-12 is the SDK's non-extended set, which nothing
 * carved so far stores, so those three are not declared here.
 */
#define OS_MESG_TYPE_VRETRACE  13
#define OS_MESG_TYPE_COUNTER   14
#define OS_MESG_TYPE_EDMAREAD  15
#define OS_MESG_TYPE_EDMAWRITE 16

/* The device-manager record, same shape io/vimgr.c derives for the VI side.
 * osPiGetCmdQueue fixes two of the fields from a different object: it reads
 * +0x00 as the active flag and returns the WORD at +0x08, so cmdQueue is a
 * pointer field and not an embedded queue. */
typedef struct {
    /* 0x00 */ s32 active;
    /* 0x04 */ OSThread *thread;
    /* 0x08 */ OSMesgQueue *cmdQueue;
    /* 0x0C */ OSMesgQueue *evtQueue;
    /* 0x10 */ OSMesgQueue *acsQueue;
    /* 0x14 */ s32 (*dma)(s32, u32, void *, u32);
    /* 0x18 */ s32 (*edma)(OSPiHandle *, s32, u32, void *, u32);
} OSDevMgr;

/* The PI device manager at 0x801F55C0, read by osPiGetCmdQueue and
 * osEPiStartDma and written by osCreatePiManager. */
extern OSDevMgr __osPiDevMgr;

extern OSMesgQueue *osPiGetCmdQueue(void);

#endif
