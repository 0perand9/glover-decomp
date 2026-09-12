/* io/visetyscale.c -- osViSetYScale, vram 0x801CF020-0x801CF064. One function,
 * which is the whole object.
 *
 * Identified from the single float store: the argument arrives in $f12, is
 * held in $f20 across the interrupt-disable call, and lands at +0x24 of
 * __osViNext, with 0x04 or-ed into the state halfword. +0x24 is the second of
 * the two twelve-byte scale sub-structures the context carries, hence the Y
 * scale rather than the X one.
 *
 * Boundaries: 12-byte pad ending at 0x801CF020 below, 12-byte pad at
 * 0x801CF064 above.
 */
#include "viint.h"

void osViSetYScale(f32 scale) {
    u32 saveMask = __osDisableInt();

    __osViNext->state |= VI_STATE_YSCALE_UPDATED;
    __osViNext->y.factor = scale;
    __osRestoreInt(saveMask);
}
