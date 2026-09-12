/* io/visetspecial.c -- osViSetSpecialFeatures, vram 0x801CEEB0-0x801CF014.
 * One function, which is the whole object.
 *
 * Identified from the run of per-feature set/clear pairs it performs on
 * __osViNext->control. Each pair is two "andi $s0, N" tests in the ROM against
 * consecutive bits of the argument, and the bit each one sets or clears in the
 * control word is the immediate beside it -- 0x8 and -0x9 for gamma, 0x4 and
 * -0x5 for gamma dither, 0x10 and -0x11 for divot. That structure, and the
 * 0xFFFEFFFF clear no other object in this directory performs, is what names
 * the function.
 *
 * Two shapes in the ROM pin the source exactly:
 *
 *  * the dither-filter ON case is ONE store (ori 0x10000 then and -0x301 then
 *    sw), so it is a single assignment of both edits;
 *  * the dither-filter OFF case is TWO stores of the same field, so it is two
 *    statements: clear the bit, then or the mode's own anti-alias bits back
 *    in. The second reads through __osViNext->modep at +0x08 and takes +0x04
 *    of it, which is the mode descriptor's control word.
 *
 * All of it runs under __osDisableInt, and the function finishes by or-ing
 * 0x08 into the context's state halfword -- the bit that tells
 * __osViSwapContext the control word changed.
 *
 * Boundaries: 4-byte pad ending at 0x801CEEB0 below, 12-byte pad at 0x801CF014
 * above.
 */
#include "viint.h"

void osViSetSpecialFeatures(u32 func) {
    u32 saveMask = __osDisableInt();

    if (func & OS_VI_GAMMA_ON) {
        __osViNext->control |= VI_CTRL_GAMMA_ON;
    }
    if (func & OS_VI_GAMMA_OFF) {
        __osViNext->control &= ~VI_CTRL_GAMMA_ON;
    }
    if (func & OS_VI_GAMMA_DITHER_ON) {
        __osViNext->control |= VI_CTRL_GAMMA_DITHER_ON;
    }
    if (func & OS_VI_GAMMA_DITHER_OFF) {
        __osViNext->control &= ~VI_CTRL_GAMMA_DITHER_ON;
    }
    if (func & OS_VI_DIVOT_ON) {
        __osViNext->control |= VI_CTRL_DIVOT_ON;
    }
    if (func & OS_VI_DIVOT_OFF) {
        __osViNext->control &= ~VI_CTRL_DIVOT_ON;
    }
    if (func & OS_VI_DITHER_FILTER_ON) {
        __osViNext->control =
            (__osViNext->control | VI_CTRL_DITHER_FILTER_ON) & ~VI_CTRL_ANTIALIAS_MASK;
    }
    if (func & OS_VI_DITHER_FILTER_OFF) {
        __osViNext->control &= ~VI_CTRL_DITHER_FILTER_ON;
        __osViNext->control |= __osViNext->modep->comRegs.ctrl & VI_CTRL_ANTIALIAS_MASK;
    }

    __osViNext->state |= VI_STATE_CTRL_UPDATED;
    __osRestoreInt(saveMask);
}
