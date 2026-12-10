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
 *                    which is what fixes this member's size. io/devmgr.c reads
 *                    fields inside it, and those instructions pin the layout
 *                    below: see the two structs.
 */
/* The transfer-info record at +0x14, and its two block entries. The shape is
 * the reference decompilations' -- libreultra's PR/os.h spells both structs
 * with exactly these members in exactly this order -- and every field io/
 * devmgr.c touches is independently pinned here by its instruction:
 *
 *   cmdType       read by "lw $v0, 0x14($s0)" at 0x801D143C and range-tested
 *                against 2 ("sltiu $v0, $v0, 0x2" at 0x801D1440 -- the folded
 *                form of the guard's two ==0/==1 tests)
 *   transferMode  the halfword read by "lhu $v1, 0x18($s0)" at 0x801D1464 and
 *                twice more, compared against 3 (0x801D1470, LEO_SECTOR_MODE)
 *                and 2 (0x801D148C, LEO_TRACK_MODE)
 *   blockNum      the halfword read by "lhu $v1, 0x1A($s0)" at 0x801D144C --
 *                the block selector -- and re-read at 0x801D15FC to test == 1
 *   sectorNum     "sw $v0, 0x1C($s0)" at 0x801D1450, storing -1
 *   bmCtlShadow   "lw $v1, 0x24($s0)" at 0x801D14CC and three more times, the
 *                value or'ed with 0x80000000, 0x10000000 and 0x01000000
 *   block[2]      based at handle + 0x2C ("addiu $s1, $v0, 0x2C" at
 *                0x801D1468/150C) with a 36-byte stride ("sll $v0,$v1,3 /
 *                addu / sll $v0,$v0,2" = x9 then x4); block[0]'s first word is
 *                the error status (compared with 0x1D, then stored 4)
 *
 * Inside a block entry the ROM pins errStatus +0x00, dramAddr +0x04 (the
 * subtract-and-store at 0x801D1478-0x801D1484) and sectorSize +0x0C. What that
 * leaves unproven -- the entry's other members, and the devAddr and
 * seqCtlShadow words -- is the reference's shape, constrained only by fitting
 * the 0x60 bzero and the measured 36-byte stride.
 */
typedef struct {
    /* 0x00 */ u32   errStatus;
    /* 0x04 */ void *dramAddr;
    /* 0x08 */ void *C2Addr;
    /* 0x0C */ u32   sectorSize;
    /* 0x10 */ u32   C1ErrNum;
    /* 0x14 */ u32   C1ErrSector[4];
} __OSBlockInfo;

typedef struct {
    /* 0x00 */ u32   cmdType;
    /* 0x04 */ u16   transferMode;
    /* 0x06 */ u16   blockNum;
    /* 0x08 */ s32   sectorNum;
    /* 0x0C */ u32   devAddr;
    /* 0x10 */ u32   bmCtlShadow;
    /* 0x14 */ u32   seqCtlShadow;
    /* 0x18 */ __OSBlockInfo block[2];
} __OSTranxInfo;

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
    /* 0x14 */ __OSTranxInfo transferInfo;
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

/* The Leo/disk-controller constants io/devmgr.c uses, spelled as the
 * reference spells them (PRinternal/piint.h for the registers and bits, PR/os.h
 * for the modes, errors and command types). Every VALUE here is an immediate
 * in this ROM: the two register addresses arrive via "lui/ori" pairs at
 * 0x801D14C0 (0x05000510) and 0x801D1554 (0x05000508); the bmCtlShadow bits
 * via their "lui" halves at 0x801D14D4 (0x80000000), 0x801D152C (0x10000000)
 * and 0x801D158C (0x01000000); the status bit via "lui $v1, 0x200" at
 * 0x801D156C; LEO_CMD_TYPE_0/1 as the bounds of the 0x801D1440 range test;
 * LEO_TRACK_MODE and LEO_SECTOR_MODE as the 2 and 3 at 0x801D148C/146C; and
 * LEO_ERROR_29, LEO_ERROR_4 and LEO_ERROR_GOOD as the 0x1D addiu at
 * 0x801D1514, the 4 stored at 0x801D15A4 and the zero test at 0x801D15DC. */
#define LEO_STATUS                     0x05000508
#define LEO_BM_CTL                     0x05000510
#define LEO_BM_CTL_START               0x80000000
#define LEO_BM_CTL_RESET               0x10000000
#define LEO_BM_CTL_CLR_MECHANIC_INTR   0x01000000
#define LEO_STATUS_MECHANIC_INTERRUPT  0x02000000
#define LEO_CMD_TYPE_0                 0
#define LEO_CMD_TYPE_1                 1
#define LEO_TRACK_MODE                 2
#define LEO_SECTOR_MODE                3
#define LEO_ERROR_GOOD                 0
#define LEO_ERROR_4                    4
#define LEO_ERROR_29                   29

/* The rest of the Leo surface, which io/leointerrupt.c is the only user of.
 * Again every VALUE is an immediate in this ROM, all of them inside
 * __osLeoInterrupt: the two buffer addresses are the third argument of its
 * three __osEPiRawStartDma calls ("lui/ori 0x05000400" at 0x801D0F00 and
 * 0x801D1150, a bare "lui $a2, 0x500" at 0x801D10A0); LEO_BM_STATUS is the
 * READ side of the register LEO_BM_CTL names the write side of, loaded at
 * 0x801D0F70-0x801D0F78; the three LEO_STATUS bits are the "lui" masks at
 * 0x801D0DC8 (0x08000000), 0x801D0E64 (0x40000000) and 0x801D0FEC
 * (0x10000000); LEO_CMD_TYPE_2 is the 2 compared at 0x801D0DC4 and stored at
 * 0x801D106C; and LEO_ERROR_22/23/24 are the 0x16, 0x17 and 0x18 stored into
 * a block's errStatus.
 *
 * The three LEO_BM_STATUS bits arrive fused and the split between the first
 * two is NOT pinned: the ROM tests "(bm_stat & 0x00600000) == 0x00600000" at
 * 0x801D0F7C-0x801D0F84, one mask for the pair, so which half is "single" and
 * which "double" is the reference's naming and nothing here confirms it.
 * 0x02000000 is tested on its own at 0x801D0F88. */
#define LEO_C2_BUFF                      0x05000000
#define LEO_SECTOR_BUFF                  0x05000400
#define LEO_BM_STATUS                    0x05000510
#define LEO_BM_STATUS_MICRO              0x02000000
#define LEO_BM_STATUS_C1DOUBLE           0x00400000
#define LEO_BM_STATUS_C1SINGLE           0x00200000
#define LEO_STATUS_DATA_REQUEST          0x40000000
#define LEO_STATUS_C2_TRANSFER           0x10000000
#define LEO_STATUS_BUFFER_MANAGER_ERROR  0x08000000
#define LEO_CMD_TYPE_2                   2
#define LEO_ERROR_22                     22
#define LEO_ERROR_23                     23
#define LEO_ERROR_24                     24

/* The three transfer modes os.h names; only the two above are pinned by this
 * ROM, and LEO_BLOCK_MODE is included only because the range test at
 * 0x801D1440 makes {0,1} the exhaustive cmdType pair the modes sit beside. */
#define LEO_BLOCK_MODE                 1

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
 * otherwise. 10-12 are pinned by io/devmgr.c's jump table at 0x8010C6F0: the
 * switch is entered with "addiu $v1, $v0, -0xA" and "sltiu $v0, $v1, 0x7", so
 * the table covers exactly 10..16, and its seven words [1724, 1644, 1678,
 * 1734, 1734, 16AC, 16E8] put the plain forward at 10 and the dma pair at 11
 * and 12 -- which is the reference's LOOPBACK/DMAREAD/DMAWRITE triple. The
 * two shared 1734 targets are the unlabelled 13 and 14 falling to default.
 */
#define OS_MESG_TYPE_LOOPBACK  10
#define OS_MESG_TYPE_DMAREAD   11
#define OS_MESG_TYPE_DMAWRITE  12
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
