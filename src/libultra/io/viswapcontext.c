/* io/viswapcontext.c -- __osViSwapContext, vram 0x801CF0C0-0x801CF3AC. One
 * function, which is the whole object.
 *
 * The only object in this region that writes the whole VI register block,
 * 0xA4400004 through 0xA4400034, which is what names it. It is the retrace
 * handler's back end: it resolves the pending context against the mode
 * descriptor, publishes the result to the hardware, and then swaps the two
 * context records over.
 *
 * What the ROM settles, beyond the register writes:
 *
 *  * The field index is the LOW BIT of VI_CURRENT_REG, and it indexes a pair
 *    of 0x14-byte records inside the mode descriptor -- the ROM multiplies by
 *    20 as "sll 2, addu, sll 2" off the mode pointer, four separate times.
 *    That, and the 0x50 spacing of the three mode tables, is where the
 *    OSViMode layout in viint.h comes from; every field in it is one this
 *    function loads.
 *  * The state bits drive six independent decisions, and two of them are new
 *    here: 0x40 (VI_STATE_REPEATLINE), which zeroes the y scale and drops the
 *    field origin offset, and 0x80 (VI_STATE_FADE), which replaces the y scale
 *    with the context's y.offset shifted into 0x03FF0000.
 *  * VI_STATE_BLACK does not branch. The ROM computes
 *    "-(!(state & 0x20))" with sltiu/negu and ANDs it into hStart, which is
 *    what this compiler makes of an if that assigns zero.
 *
 * .rodata: the eight bytes at 0x8010C690, 0x41F0000000000000 = 2^32 as a
 * double. As in aisetfreq.c this is not a program constant -- it is what cc1's
 * unsigned-int-to-float conversion asks the assembler for as "li.d", here to
 * convert "fldRegs[field].yScale & 0xFFF" before multiplying it by the
 * context's y factor. The "bgez $v0" at 0x801CF170 is the other half of that
 * conversion. (The region map recorded this run as "a lone 30.0f", which was
 * 0x41F00000 read as a single when it is the high word of the double.)
 *
 * The one word that held this function up was the nop at 0x801CF1B8, between
 * "mfc1 $a0, $f0" and the "j" behind it. The SDK assembler puts an extra
 * instruction of separation after a coprocessor move when it is the COMPILER
 * that filled the following branch's delay slot -- see the counts in pass 1c
 * of tools/fixup_asm.py. The narrower version of that rule, which required the
 * delay slot to read the register, matched io/aisetfreq.c and left this
 * function one word short.
 *
 * Boundaries: 12-byte pad ending at 0x801CF0C0 below, 4-byte pad at 0x801CF3AC
 * above.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "viint.h"

void __osViSwapContext(void) {
    OSViMode *modep;
    __OSViContext *vc;
    u32 origin;
    u32 nextField;
    u32 scale;
    u32 hStart;

    vc = __osViNext;
    nextField = IO_READ(VI_CURRENT_REG) & 1;
    modep = vc->modep;
    origin = osVirtualToPhysical(vc->framep) + modep->fldRegs[nextField].origin;

    if (vc->state & VI_STATE_XSCALE_UPDATED) {
        vc->x.scale |= modep->comRegs.xScale & ~0xFFF;
    } else {
        vc->x.scale = modep->comRegs.xScale;
    }

    if (vc->state & VI_STATE_YSCALE_UPDATED) {
        scale = vc->y.factor * (f32)(modep->fldRegs[nextField].yScale & 0xFFF);
        vc->y.scale = scale;
        vc->y.scale = scale | (modep->fldRegs[nextField].yScale & ~0xFFF);
    } else {
        vc->y.scale = modep->fldRegs[nextField].yScale;
    }

    hStart = modep->comRegs.hStart;
    if (vc->state & VI_STATE_BLACK) {
        hStart = 0;
    }

    if (vc->state & VI_STATE_REPEATLINE) {
        vc->y.scale = 0;
        origin = osVirtualToPhysical(vc->framep);
    }

    if (vc->state & VI_STATE_FADE) {
        vc->y.scale = (vc->y.offset << 16) & 0x03FF0000;
        origin = osVirtualToPhysical(vc->framep);
    }

    IO_WRITE(VI_ORIGIN_REG, origin);
    IO_WRITE(VI_WIDTH_REG, modep->comRegs.width);
    IO_WRITE(VI_BURST_REG, modep->comRegs.burst);
    IO_WRITE(VI_V_SYNC_REG, modep->comRegs.vSync);
    IO_WRITE(VI_H_SYNC_REG, modep->comRegs.hSync);
    IO_WRITE(VI_LEAP_REG, modep->comRegs.leap);
    IO_WRITE(VI_H_START_REG, hStart);
    IO_WRITE(VI_V_START_REG, modep->fldRegs[nextField].vStart);
    IO_WRITE(VI_V_BURST_REG, modep->fldRegs[nextField].vBurst);
    IO_WRITE(VI_INTR_REG, modep->fldRegs[nextField].vIntr);
    IO_WRITE(VI_X_SCALE_REG, vc->x.scale);
    IO_WRITE(VI_Y_SCALE_REG, vc->y.scale);
    IO_WRITE(VI_CONTROL_REG, vc->control);

    __osViNext = __osViCurr;
    __osViCurr = vc;
    *__osViNext = *__osViCurr;
}
