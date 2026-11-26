/* io/leointerrupt.c -- the 64DD interrupt handler, vram 0x801D0C90-0x801D1320.
 * Three functions with no pad between them, which is the whole object:
 *
 *   0x801D0C90  __osLeoInterrupt       323 instructions
 *   0x801D119C  __osLeoAbnormalResume   52
 *   0x801D126C  __osLeoResume           45
 *
 * The first is named outright by the 64DD ASIC registers it reads -- 0xA5000508
 * and 0xA5000510, which nothing else in the ROM touches -- and by its use of
 * __OSGlobalIntMask (0x801F43E0). The other two are called from it and from
 * nowhere else, and the reference file holds exactly these three in this
 * order. Nothing in the ROM says whether the two helpers were static; they are
 * declared so here because no other object reaches them.
 *
 * __osLeoInterrupt is the PI-interrupt half of a disk transfer that
 * io/devmgr.c starts: it works on the transfer record inside *__osDiskHandle
 * (io/leodiskinit.c plants that pointer) and on the block entry the record's
 * blockNum selects, held in $s0 and $s1 for the whole function, with the
 * LEO_STATUS word in $s2. Each sector's interrupt either starts the next
 * sector's DMA, hands the block back through __osLeoResume, or aborts through
 * __osLeoAbnormalResume with an error status in the block entry.
 *
 * What the ROM decides about the spelling, each measured against cc1-sn0001
 * by changing only the one thing named:
 *
 *  * pi_stat is volatile in __osLeoInterrupt and plain in
 *    __osLeoAbnormalResume. The handler stores every PI_STATUS_REG read to
 *    0x18($sp) and loads it straight back before testing it (0x801D0CC0/CD0,
 *    then 0x801D0D14/D18 and every other read inside its three busy-waits);
 *    the helper keeps the same macro's value in $v1. Dropping the qualifier
 *    from the first makes the object 406 instructions against 420, adding it
 *    to the second 428.
 *  * The C2 test is "sectorNum + 1 != 88", with the add kept: 0x801D0FF8 loads
 *    0x58, 0x801D1000 adds 1, 0x801D1004 compares. Spelled "sectorNum != 87"
 *    it folds and the object comes out one instruction short. The two
 *    reference decompilations differ from each other on exactly this line.
 *  * The second LEO_STATUS read, in the buffer-manager-error arm, is ASSIGNED
 *    to stat although nothing reads it afterwards: the load at 0x801D0E18
 *    lands in $s2. Left as a bare read it lands in a scratch register.
 *  * The block[0] pointer in the track-mode tail is a local: 0x801D10D4
 *    materialises "info + 0x18" into $a2 and the clearing store at 0x801D110C
 *    goes through it, while the error store at 0x801D1104 is folded back to
 *    0x18($s0). Spelled info->block[0] at each use both stores take the folded
 *    form and the addiu is gone, two words off.
 *  * C1ErrNum is unsigned where it is range-tested ("sltiu $v0, $a0, 0x4" at
 *    0x801D0F9C) and cast to signed where it is compared with sectorNum (the
 *    "slt" at 0x801D0F38), so sectorNum is the signed member.
 *
 * Three shapes in the ROM that are NOT separate source constructs, recorded
 * so nobody goes looking for one: the word loads of transferMode and blockNum
 * together at 0x801D1014 and 0x801D10BC, compared with 0x20000 and 0x20001,
 * are cc1 merging two adjacent halfword equality tests joined by "&&"; the
 * "(bm_stat & 0x600000) == 0x600000" at 0x801D0F7C-0x801D0F84 is the same
 * merge over two single-bit tests; and every "errStatus = n; abort; return 1"
 * arm is written out in full, cc1 cross-jumping them into the shared tail at
 * 0x801D1174-0x801D1180.
 *
 * What the ROM does not decide, where the choice here is only the plainer
 * one: the cmdType dispatch reads the same as early returns or as an
 * else-if chain; the SECTOR_MODE bound compiles identically with its operands
 * either way round; "C1ErrNum += 1" and "++" are the same; and a local
 * holding C1ErrNum for the C1ErrSector index, or an initial "stat = 0", leave
 * no trace at all, so neither is written.
 *
 * The call at 0x801D0F04/109C/1154 is to 0x801D06E0, which this tree names
 * __osEPiRawStartDma (io/epirawdma.c); one reference spells the callee
 * without the underscores.
 *
 * The object emits no .rodata. Its .bss is leoDiskStack, 0x1000 bytes at
 * 0x802AFC60, which none of the three functions here touches: the one
 * reference to it in the image is os/exceptasm.s's cartridge-interrupt arm,
 * "lui/addiu $sp, 0x802AFC60" then "addiu $sp, $sp, 0xFF0" at
 * 0x801C68BC-0x801C68C4, ahead of its indirect call through slot 1 of the
 * hardware-interrupt table at 0x801F43B0. The size is exact on both sides:
 * 0xFF0 is 0x1000 less one 16-byte frame, and 0x802AFC60 + 0x1000 is
 * 0x802B0C60, where io/driverominit.c's handle begins.
 *
 * That the stack is THIS object's and not exceptasm.s's own is argued from
 * two measurements, not taken from the reference layout:
 *
 *  * Position. It lies between io/leodiskinit.c's .bss and
 *    io/driverominit.c's, which is where this object's text lies and nowhere
 *    near exceptasm.s's (0x801C6620), and it is 16-aligned with eight bytes
 *    of pad below it at 0x802AFC58 -- the alignment a global (COMMON) of this
 *    size takes under the rule the other io objects established.
 *  * Nothing in the image takes __osLeoInterrupt's address. There is no jal
 *    or j to 0x801D0C90, no lui/addiu pair forming it, and no data word
 *    holding it; the table slot exceptasm.s calls through is zero in .data
 *    and nothing stores this function there. So the handler is dead code in
 *    this game, and a library object none of whose functions is referenced
 *    is linked only if it DEFINES something that is -- which leaves
 *    leoDiskStack, and __osDiskHandle (see io/leodiskinit.c on that one).
 *
 * Boundaries: 12-byte pad below at 0x801D0C84. FLUSH above: osDriveRomInit
 * starts on the 16-byte boundary at 0x801D1320 with no pad. The bet is argued
 * from subsystem -- the interrupt handler and the rom-init accessor are
 * different files in every reference layout -- and from the call graph, which
 * does not cross.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "piint.h"

extern OSPiHandle *__osDiskHandle;

/* The stack is 0x1000 because 0x802AFC60 + 0x1000 is exactly where
 * DriveRomHandle sits, and exceptasm.s's 0xFF0 is that less one frame. The
 * macro's name is this tree's, in the style of io/pimgr.c's. */
#define LEO_STACKSIZE 0x1000

u8 leoDiskStack[LEO_STACKSIZE];

extern s32 __osEPiRawStartDma(OSPiHandle *, s32, u32, void *, u32);

/* The PI event's slot in __osEventStateTab: the two loads in __osLeoResume
 * are of 0x802AD5A0 and 0x802AD5A4, which is the table base 0x802AD560 plus
 * eight 8-byte entries. io/pimgr.c installs the same number. */
#define OS_EVENT_PI 8

static void __osLeoAbnormalResume(void);
static void __osLeoResume(void);

s32 __osLeoInterrupt(void) {
    u32 stat;
    volatile u32 pi_stat;
    u32 bm_stat;
    __OSTranxInfo *info;
    __OSBlockInfo *blockInfo;

    info = &__osDiskHandle->transferInfo;
    blockInfo = &info->block[info->blockNum];
    pi_stat = IO_READ(PI_STATUS_REG);
    if (pi_stat & PI_STATUS_DMA_BUSY) {
        __OSGlobalIntMask = __OSGlobalIntMask & ~SR_IBIT4;
        blockInfo->errStatus = LEO_ERROR_29;
        __osLeoResume();
        return 1;
    }
    WAIT_ON_IOBUSY(pi_stat);
    stat = IO_READ(LEO_STATUS);
    if (stat & LEO_STATUS_MECHANIC_INTERRUPT) {
        WAIT_ON_IOBUSY(pi_stat);
        IO_WRITE(LEO_BM_CTL, info->bmCtlShadow | LEO_BM_CTL_CLR_MECHANIC_INTR);
        blockInfo->errStatus = LEO_ERROR_GOOD;
        return 0;
    }
    if (info->cmdType == LEO_CMD_TYPE_2) {
        return 1;
    }
    if (stat & LEO_STATUS_BUFFER_MANAGER_ERROR) {
        WAIT_ON_IOBUSY(pi_stat);
        stat = IO_READ(LEO_STATUS);
        blockInfo->errStatus = LEO_ERROR_22;
        __osLeoResume();
        IO_WRITE(PI_STATUS_REG, PI_CLR_INTR);
        __OSGlobalIntMask |= OS_IM_PI;
        return 1;
    }
    if (info->cmdType == LEO_CMD_TYPE_1) {
        if ((stat & LEO_STATUS_DATA_REQUEST) == 0) {
            if (info->sectorNum + 1 != info->transferMode * 85) {
                blockInfo->errStatus = LEO_ERROR_24;
                __osLeoAbnormalResume();
                return 1;
            }
            IO_WRITE(PI_STATUS_REG, PI_CLR_INTR);
            __OSGlobalIntMask |= OS_IM_PI;
            blockInfo->errStatus = LEO_ERROR_GOOD;
            __osLeoResume();
            return 1;
        }
        blockInfo->dramAddr = (void *)((u32)blockInfo->dramAddr + blockInfo->sectorSize);
        info->sectorNum++;
        __osEPiRawStartDma(__osDiskHandle, OS_WRITE, LEO_SECTOR_BUFF, blockInfo->dramAddr, blockInfo->sectorSize);
        return 1;
    }
    if (info->cmdType == LEO_CMD_TYPE_0) {
        if (info->transferMode == LEO_SECTOR_MODE) {
            if ((s32)blockInfo->C1ErrNum + 17 < info->sectorNum) {
                blockInfo->errStatus = LEO_ERROR_GOOD;
                __osLeoAbnormalResume();
                return 1;
            }
            if ((stat & LEO_STATUS_DATA_REQUEST) == 0) {
                blockInfo->errStatus = LEO_ERROR_23;
                __osLeoAbnormalResume();
                return 1;
            }
        } else {
            blockInfo->dramAddr = (void *)((u32)blockInfo->dramAddr + blockInfo->sectorSize);
        }
        bm_stat = IO_READ(LEO_BM_STATUS);
        if ((bm_stat & LEO_BM_STATUS_C1SINGLE && bm_stat & LEO_BM_STATUS_C1DOUBLE) || bm_stat & LEO_BM_STATUS_MICRO) {
            if (blockInfo->C1ErrNum > 3) {
                if (info->transferMode != LEO_SECTOR_MODE || info->sectorNum > 0x52) {
                    blockInfo->errStatus = LEO_ERROR_23;
                    __osLeoAbnormalResume();
                    return 1;
                }
            } else {
                blockInfo->C1ErrSector[blockInfo->C1ErrNum] = info->sectorNum + 1;
            }
            blockInfo->C1ErrNum++;
        }
        if (stat & LEO_STATUS_C2_TRANSFER) {
            /* No return on this error: the abort runs and the handler carries
             * on into the C2 read, "jal" at 0x801D100C falling through to
             * 0x801D1014. */
            if (info->sectorNum + 1 != 88) {
                blockInfo->errStatus = LEO_ERROR_24;
                __osLeoAbnormalResume();
            }
            if (info->transferMode == LEO_TRACK_MODE && info->blockNum == 0) {
                info->blockNum = 1;
                info->sectorNum = -1;
                info->block[1].dramAddr = (void *)((u32)info->block[1].dramAddr - info->block[1].sectorSize);
                blockInfo->errStatus = LEO_ERROR_22;
            } else {
                IO_WRITE(PI_STATUS_REG, PI_CLR_INTR);
                __OSGlobalIntMask |= OS_IM_PI;
                info->cmdType = LEO_CMD_TYPE_2;
                blockInfo->errStatus = LEO_ERROR_GOOD;
            }
            __osEPiRawStartDma(__osDiskHandle, OS_READ, LEO_C2_BUFF, blockInfo->C2Addr, blockInfo->sectorSize * 4);
            return 1;
        }
        if (info->sectorNum == -1 && info->transferMode == LEO_TRACK_MODE && info->blockNum == 1) {
            __OSBlockInfo *bptr = &info->block[0];

            if (bptr->C1ErrNum == 0) {
                if (((u32 *)bptr->C2Addr)[0] | ((u32 *)bptr->C2Addr)[1] | ((u32 *)bptr->C2Addr)[2] |
                    ((u32 *)bptr->C2Addr)[3]) {
                    bptr->errStatus = LEO_ERROR_24;
                    __osLeoAbnormalResume();
                    return 1;
                }
            }
            bptr->errStatus = LEO_ERROR_GOOD;
            __osLeoResume();
        }
        info->sectorNum++;
        if (stat & LEO_STATUS_DATA_REQUEST) {
            if (info->sectorNum > 0x54) {
                blockInfo->errStatus = LEO_ERROR_24;
                __osLeoAbnormalResume();
                return 1;
            }
            __osEPiRawStartDma(__osDiskHandle, OS_READ, LEO_SECTOR_BUFF, blockInfo->dramAddr, blockInfo->sectorSize);
            blockInfo->errStatus = LEO_ERROR_GOOD;
            return 1;
        }
        if (info->sectorNum <= 0x54) {
            blockInfo->errStatus = LEO_ERROR_24;
            __osLeoAbnormalResume();
            return 1;
        }
        return 1;
    }
    blockInfo->errStatus = LEO_ERROR_4;
    __osLeoAbnormalResume();
    return 1;
}

static void __osLeoAbnormalResume(void) {
    __OSTranxInfo *info;
    u32 pi_stat;

    info = &__osDiskHandle->transferInfo;
    WAIT_ON_IOBUSY(pi_stat);
    IO_WRITE(LEO_BM_CTL, info->bmCtlShadow | LEO_BM_CTL_RESET);
    WAIT_ON_IOBUSY(pi_stat);
    IO_WRITE(LEO_BM_CTL, info->bmCtlShadow);
    __osLeoResume();
    IO_WRITE(PI_STATUS_REG, PI_CLR_INTR);
    __OSGlobalIntMask |= OS_IM_PI;
}

static void __osLeoResume(void) {
    __OSEventState *es;
    OSMesgQueue *mq;
    s32 last;

    es = &__osEventStateTab[OS_EVENT_PI];
    mq = es->messageQueue;
    if (mq == NULL || mq->validCount >= mq->msgCount) {
        return;
    }
    last = (mq->first + mq->validCount) % mq->msgCount;
    mq->msg[last] = es->message;
    mq->validCount++;
    if (mq->mtqueue->next != NULL) {
        __osEnqueueThread(&__osRunQueue, __osPopThread(&mq->mtqueue));
    }
}
