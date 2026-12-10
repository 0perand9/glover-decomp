/* io/epidma.c -- the PI manager's EXTENDED DMA entry point, osEPiStartDma,
 * vram 0x801D08B0-0x801D0944. One function, 37 instructions, which is the
 * whole object.
 *
 * THE FUNCTION IS THE EXTENDED ENTRY POINT, NOT osPiStartDma. It was carved
 * under that name, in a file called pidma.c, and the ROM disagrees three ways:
 *
 *  * It takes THREE arguments. $a0 is stored to the message's +0x14 (the
 *    OSPiHandle), $a1 is the message itself and $a2 is the direction; $a3 is
 *    never touched. Its one caller at 0x801C358C passes exactly three. The
 *    plain osPiStartDma takes seven and fills the message itself.
 *  * The message types it stamps are 15 and 16, which are the EDMAREAD /
 *    EDMAWRITE pair. The non-extended entry point stamps 11 and 12.
 *  * It plants a handle into the message at all, which is the defining
 *    difference between the two.
 *
 * The plain seven-argument osPiStartDma is a different object, at 0x801D1C50:
 * it stamps 11 or 12 ("addiu $v0, $zero, 0xC" / "0xB" at 0x801D1C84/88),
 * fills +0x02..+0x10 from its own arguments and stores ZERO at +0x14.
 *
 * THE FILE NAME is the reference decompilations' and not the ROM's: this
 * object emits no rodata, so nothing in the image spells it. Both references
 * keep osEPiStartDma in io/epidma.c and osPiStartDma in io/pidma.c, and with
 * the function identities settled by the ROM the file names follow the
 * functions. This file was lib/libultra/src/io/pidma.c until the object at
 * 0x801D1C50 was carved; that name now belongs to that object.
 *
 * Two things the ROM decides:
 *
 *  * The priority test is spelled AGAINST high priority. The ROM has
 *    "bne $v1, $v0, .L801D091C" with the literal 1 in $v0, so the osJamMesg
 *    call is the FALL-THROUGH and osSendMesg is at the branch target. Spelled
 *    the other way round -- `if (pri == OS_MESG_PRI_HIGH) jam; else send;` --
 *    cc1 emits "beq" and puts the two arms the other way about, 36/37 with
 *    every other word identical. The else-placement is not what decides it:
 *    the same `==` test written as an early return with no else gives the
 *    identical wrong branch sense, so the polarity of the test is the thing
 *    the ROM is recording. The comparison constant is 1, not 0, so the source
 *    does compare against OS_MESG_PRI_HIGH and not OS_MESG_PRI_NORMAL.
 *    (Later refinement, measured when io/pidma.c landed: that holds among
 *    spellings that return each call's result directly. The references' own
 *    `register s32 ret; if (pri == OS_MESG_PRI_HIGH) ret = jam; else ret =
 *    send; return ret;` also links byte-identical for this object and for
 *    pidma.c, so the ROM fixes a (polarity, result-local) pair, not a
 *    polarity alone. See pidma.c's header; respell both files or neither.)
 *  * Both arms RETURN the send's result. The jam arm ends "j func_801D0934"
 *    with the epilogue reached in $v0's live range, and the send arm falls
 *    into it, so neither discards the value.
 *
 * Boundaries: 4-byte pad below at 0x801D08AC, 12-byte pad above at 0x801D0944.
 */
#include "common.h"
#include <PR/os_internal.h>
#include "piint.h"

s32 osEPiStartDma(OSPiHandle *pihandle, OSIoMesg *mb, s32 direction) {
    if (!__osPiDevMgr.active) {
        return -1;
    }

    mb->piHandle = pihandle;
    if (direction == OS_READ) {
        mb->hdr.type = OS_MESG_TYPE_EDMAREAD;
    } else {
        mb->hdr.type = OS_MESG_TYPE_EDMAWRITE;
    }

    if (mb->hdr.pri != OS_MESG_PRI_HIGH) {
        return osSendMesg(osPiGetCmdQueue(), (OSMesg)mb, OS_MESG_NOBLOCK);
    } else {
        return osJamMesg(osPiGetCmdQueue(), (OSMesg)mb, OS_MESG_NOBLOCK);
    }
}
