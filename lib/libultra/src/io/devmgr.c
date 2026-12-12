/* io/devmgr -- __osDevMgrMain, vram 0x801D13E0-0x801D1798. One function plus
 * its own dead tail: the function body ends at 0x801D1774 with "j
 * 0x801D1410", an infinite loop, so the 36-byte register-restore epilogue
 * (func_801D1774) is never entered; cc1 emits it anyway and compiling the
 * function reproduces it -- the shape io/vimgr.c documented for viMgrMain and
 * io/pimgr.c for itself, which is why the two GLOBAL_ASM pragmas this file
 * used to carry are gone.
 *
 * It is the PI manager's thread entry -- osCreatePiManager (io/pimgr.c)
 * installs this address and passes &__osPiDevMgr as the argument -- and the
 * seven-entry jump table at 0x8010C6F0 dispatches inside it, at
 * 0x801D1618..0x801D1740. The object now emits its own .rodata run, the eight
 * words 0x8010C6F0..0x8010C710: seven table entries (the source-order case
 * bodies below, since each entry is an ABSOLUTE word pinning its block's
 * address: dma pair first, then the edma pair, then the plain forward, then
 * the shared -1) and the 4 bytes of inter-section padding at 0x8010C70C,
 * carried by fixup_asm's --pad-rodata16 exactly as io/sirawdma.c does.
 *
 * The record it works from is io/pimgr.c's, and the field use here settles the
 * reading: +0x08 cmdQueue (the first osRecvMesg, at 0x801D1410), +0x0C
 * evtQueue, +0x10 acsQueue (io/piacs.c's mutex queue), +0x14/+0x18 the dma/
 * edma function pointers, invoked with four and five arguments -- the fifth,
 * the message's size at +0x10, via the stack slot at 0x10($sp) at
 * 0x801D16C4/1700 -- exactly as piint.h's OSDevMgr types them.
 *
 * The stack picture fixes the local-variable shape: 0x18($sp) receives every
 * osRecvMesg(dm->cmdQueue, ...) and is then read back with "lw $v0,
 * 0x18($sp)" to index the message itself, so the command-message pointer
 * variable IS the receive slot; 0x1C($sp) is the acsQueue slot, 0x20($sp) the
 * evtQueue slot, and 0x24($sp) the bare-u32 slot __osEPiRawReadIo writes at
 * 0x801D1564 before its value is tested against 0x02000000. The message the
 * completion sends forward is the pointer itself -- "lw $a1, 0x18($sp)"
 * feeding both osSendMesg calls at 0x801D15BC and 0x801D1750 -- not a copy.
 *
 * The transferInfo member's internal layout, which piint.h now types, is read
 * off this function: the guard tests cmdType with a folded "sltiu $v0, $v0,
 * 0x2" at 0x801D1440 over the lw at 0x801D143C; the per-loop bookkeeping
 * reads transferMode (lhu 0x18, against 3 and 2), blockNum (lhu 0x1A, the
 * selector) and writes sectorNum (sw 0x1C, -1); block[] starts at +0x2C with
 * a 36-byte stride (the sll/addu/sll chain at 0x801D1454-0x801D1460 and the
 * addiu at 0x801D1468), its +0 word holding the error status the epilogue
 * tests against 0x1D and stores 4 into, +4 dramAddr and +C sectorSize being
 * what the subtract-and-store at 0x801D1478-0x801D1484 moves.
 *
 * What the first half shows of the compiler is worth naming, because this
 * file's first draft got it wrong: the blockInfo address does NOT land as one
 * source expression. $s0 receives piHandle once (0x801D1424) and keeps it
 * across the loop, yet the chain that builds the entry pointer is split --
 * lhu 0x1A, then the sectorNum store, then the three-step 36*chan multiply,
 * then "addu $v0, $s0, $v0", then a fresh lhu 0x18, then "addiu $s1, $v0,
 * 0x2C". The per-loop recompute at 0x801D14F0-0x801D150C runs the same
 * address in six uninterrupted words, and it is the loop that carries the
 * loop's version.
 *
 * The reloads of mb->piHandle at 0x801D14D0/1540/1558/15D4/1728 while $s0
 * still holds the same value are transcribed as written -- mb->piHandle
 * expressions, not the cached variable -- because the ROM shows the original
 * compiler did not have the expression available for reuse there.
 *
 * Structure, statement order and naming follow the SDK's own text as the two
 * reference decompilations (the clones on disk: decompals/ultralib and
 * n64decomp/libreultra src/io/devmgr.c) carry it -- this ROM's function is
 * that one: the three-test guard chain over mb->piHandle, the "readblock1:"
 * label and goto rather than a spelled-out inner loop, and (the tell that no
 * reconstruction of mine reproduced) the epilogue's two-part re-entry test
 * fused into one "&&": messageSend == 1 selects the test, errStatus == 0
 * jumps back to readblock1, and the messageSend = 0 assignment executes on
 * BOTH exits, hoisted into the branch delay slot at 0x801D15E0.
 *
 * Boundaries: 4-byte pad below at 0x801D13DC, 8-byte pad above at
 * 0x801D1798.
 */
#include <PR/os_internal.h>
#include "piint.h"

extern s32 osRecvMesg(OSMesgQueue *, OSMesg *, s32);
extern s32 osSendMesg(OSMesgQueue *, OSMesg, s32);
extern void osYieldThread(void);
extern void __osSetGlobalIntMask(u32);
extern void __osResetGlobalIntMask(u32);
extern s32 __osEPiRawWriteIo(OSPiHandle *, u32, u32);
extern s32 __osEPiRawReadIo(OSPiHandle *, u32, u32 *);

void __osDevMgrMain(void *args) {
    OSIoMesg *mb;
    OSMesg dummy;
    OSMesg em;
    s32 ret;
    OSDevMgr *dm;
    s32 messageSend;

    messageSend = 0;
    mb = NULL;
    ret = 0;
    dm = (OSDevMgr *)args;
    while (1) {
        osRecvMesg(dm->cmdQueue, (OSMesg *)&mb, OS_MESG_BLOCK);
        if (mb->piHandle != NULL && mb->piHandle->type == DEVICE_TYPE_64DD &&
            (mb->piHandle->transferInfo.cmdType == LEO_CMD_TYPE_0 ||
             mb->piHandle->transferInfo.cmdType == LEO_CMD_TYPE_1)) {
            __OSBlockInfo *blockInfo;
            __OSTranxInfo *info;
            info = &mb->piHandle->transferInfo;
            blockInfo = &info->block[info->blockNum];
            info->sectorNum = -1;
            if (info->transferMode != LEO_SECTOR_MODE) {
                blockInfo->dramAddr = (void *)((u32)blockInfo->dramAddr - blockInfo->sectorSize);
            }
            if (info->transferMode == LEO_TRACK_MODE && mb->piHandle->transferInfo.cmdType == LEO_CMD_TYPE_0) {
                messageSend = 1;
            } else {
                messageSend = 0;
            }
            osRecvMesg(dm->acsQueue, &dummy, OS_MESG_BLOCK);
            __osResetGlobalIntMask(OS_IM_PI);
            __osEPiRawWriteIo(mb->piHandle, LEO_BM_CTL, (info->bmCtlShadow | LEO_BM_CTL_START));
        readblock1:
            osRecvMesg(dm->evtQueue, &em, OS_MESG_BLOCK);
            info = &mb->piHandle->transferInfo;
            blockInfo = &info->block[info->blockNum];
            if (blockInfo->errStatus == LEO_ERROR_29) {
                u32 stat;
                __osEPiRawWriteIo(mb->piHandle, LEO_BM_CTL, info->bmCtlShadow | LEO_BM_CTL_RESET);
                __osEPiRawWriteIo(mb->piHandle, LEO_BM_CTL, info->bmCtlShadow);
                __osEPiRawReadIo(mb->piHandle, LEO_STATUS, &stat);
                if (stat & LEO_STATUS_MECHANIC_INTERRUPT) {
                    __osEPiRawWriteIo(mb->piHandle, LEO_BM_CTL, info->bmCtlShadow | LEO_BM_CTL_CLR_MECHANIC_INTR);
                }
                blockInfo->errStatus = LEO_ERROR_4;
                IO_WRITE(PI_STATUS_REG, PI_CLR_INTR);
                __osSetGlobalIntMask(OS_IM_PI | SR_IBIT4);
            }
            osSendMesg(mb->hdr.retQueue, mb, OS_MESG_NOBLOCK);
            if (messageSend == 1 && mb->piHandle->transferInfo.block[0].errStatus == LEO_ERROR_GOOD) {
                messageSend = 0;
                goto readblock1;
            }
            osSendMesg(dm->acsQueue, NULL, OS_MESG_NOBLOCK);
            if (mb->piHandle->transferInfo.blockNum == 1) {
                osYieldThread();
            }
        } else {
            switch (mb->hdr.type) {
                case OS_MESG_TYPE_DMAREAD:
                    osRecvMesg(dm->acsQueue, &dummy, OS_MESG_BLOCK);
                    ret = dm->dma(OS_READ, mb->devAddr, mb->dramAddr, mb->size);
                    break;
                case OS_MESG_TYPE_DMAWRITE:
                    osRecvMesg(dm->acsQueue, &dummy, OS_MESG_BLOCK);
                    ret = dm->dma(OS_WRITE, mb->devAddr, mb->dramAddr, mb->size);
                    break;
                case OS_MESG_TYPE_EDMAREAD:
                    osRecvMesg(dm->acsQueue, &dummy, OS_MESG_BLOCK);
                    ret = dm->edma(mb->piHandle, OS_READ, mb->devAddr, mb->dramAddr, mb->size);
                    break;
                case OS_MESG_TYPE_EDMAWRITE:
                    osRecvMesg(dm->acsQueue, &dummy, OS_MESG_BLOCK);
                    ret = dm->edma(mb->piHandle, OS_WRITE, mb->devAddr, mb->dramAddr, mb->size);
                    break;
                case OS_MESG_TYPE_LOOPBACK:
                    osSendMesg(mb->hdr.retQueue, mb, OS_MESG_NOBLOCK);
                    ret = -1;
                    break;
                default:
                    ret = -1;
                    break;
            }
            if (ret == 0) {
                osRecvMesg(dm->evtQueue, &em, OS_MESG_BLOCK);
                osSendMesg(mb->hdr.retQueue, mb, OS_MESG_NOBLOCK);
                osSendMesg(dm->acsQueue, NULL, OS_MESG_NOBLOCK);
            }
        }
    }
}
