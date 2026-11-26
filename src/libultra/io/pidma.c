/* io/pidma.c -- the PI manager's plain DMA entry point, osPiStartDma, vram
 * 0x801D1C50-0x801D1CF8. One function, 42 instructions, which is the whole
 * object.
 *
 * WHICH ENTRY POINT THIS IS. The ROM holds two and they are easy to tell
 * apart; this is the seven-argument one:
 *
 *  * It takes SEVEN arguments. $a0-$a3 are the message, the priority, the
 *    direction and the device address, and three more are read off the
 *    caller's frame at 0x28, 0x2C and 0x30($sp) -- 0x10, 0x14 and 0x18 above
 *    the 0x18-byte frame. All nine call sites in the image store three
 *    words at 0x10, 0x14 and 0x18($sp) ahead of the jal.
 *  * The message types it stamps are 11 and 12 ("addiu $v0, $zero, 0xC" in
 *    the delay slot at 0x801D1C84, "addiu $v0, $zero, 0xB" after it), the
 *    DMAREAD / DMAWRITE pair that devmgr.c's jump table routes to the plain
 *    dma entry. The extended entry point stamps 15 and 16.
 *  * It fills the message itself: priority to +0x02, the return queue to
 *    +0x04, dramAddr/devAddr/size to +0x08/+0x0C/+0x10, and it stores ZERO
 *    at +0x14, where the extended entry point plants its OSPiHandle.
 *
 * The three-argument osEPiStartDma is the object at 0x801D08B0, io/epidma.c.
 * That file was called pidma.c until this object was carved, and
 * notes/SDK_REGION_MAP.md had the two rows the wrong way round.
 *
 * THE FILE NAME is the reference decompilations' and not the ROM's: this
 * object emits no rodata, so nothing in the image spells it. Both references
 * keep osPiStartDma in io/pidma.c.
 *
 * What the ROM decides about the spelling:
 *
 *  * The priority test is spelled the way io/epidma.c spells its own, against
 *    high priority with each arm returning its call's result. The ROM has
 *    "bne $a1, $v0, .L801D1CD0" with the literal 1 in $v0, osJamMesg on the
 *    fall-through and osSendMesg at the target. `if (priority ==
 *    OS_MESG_PRI_HIGH) return jam; else return send;` gives "beq" and 41/42,
 *    the same single word epidma.c's header records for its twin.
 *  * The ROM does NOT separate that spelling from the references' own, which
 *    is `register s32 ret; if (priority == OS_MESG_PRI_HIGH) ret = jam; else
 *    ret = send; return ret;`. With the result carried in a local the `==`
 *    test compiles to the ROM's "bne", and it is the `!=` test that then
 *    comes out "beq" (41/42). Measured by a full linked verify with BOTH
 *    files respelled that way: byte-identical, 42/42 here and 37/37 on
 *    osEPiStartDma. So what the ROM records is one of two (polarity,
 *    result-local) pairs and not a polarity by itself. This file follows the
 *    sibling that is already in the tree rather than introduce a second
 *    spelling of one construct; if the pair is ever respelled it should be
 *    both files at once.
 *  * The direction test is the references' `if (direction == OS_READ)`. Here
 *    cc1 turns it into a conditional overwrite (load 12, skip the load of 11
 *    when direction is non-zero) where the same test in osEPiStartDma keeps
 *    its jump; that is the compiler's doing, not a difference in the source.
 *  * The six stores are in the references' order, which is also ascending
 *    offset: type, pri, retQueue, dramAddr, devAddr, size, piHandle.
 *
 * WHERE THE ROM DISAGREES WITH THE REFERENCES: nowhere in the text that is
 * compiled. One of the two (ultralib) also carries seven argument checks
 * under _DEBUG, each calling __osError; none of them is in the ROM, whose 42
 * instructions are exactly the non-_DEBUG body.
 *
 * Boundaries, both pad-proved: the 8-byte pad at 0x801D1C48 below, which ends
 * io/piacs.c, and the 8-byte pad at 0x801D1CF8 above, which runs up to
 * libc/bcopy.s at 0x801D1D00.
 */
#include "common.h"
#include <PR/os_internal.h>
#include "piint.h"

s32 osPiStartDma(OSIoMesg *mb, s32 priority, s32 direction, u32 devAddr, void *dramAddr, u32 size,
                 OSMesgQueue *mq) {
    if (!__osPiDevMgr.active) {
        return -1;
    }

    if (direction == OS_READ) {
        mb->hdr.type = OS_MESG_TYPE_DMAREAD;
    } else {
        mb->hdr.type = OS_MESG_TYPE_DMAWRITE;
    }

    mb->hdr.pri = priority;
    mb->hdr.retQueue = mq;
    mb->dramAddr = dramAddr;
    mb->devAddr = devAddr;
    mb->size = size;
    mb->piHandle = NULL;

    if (priority != OS_MESG_PRI_HIGH) {
        return osSendMesg(osPiGetCmdQueue(), (OSMesg)mb, OS_MESG_NOBLOCK);
    } else {
        return osJamMesg(osPiGetCmdQueue(), (OSMesg)mb, OS_MESG_NOBLOCK);
    }
}
