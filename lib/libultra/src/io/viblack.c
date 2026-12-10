/* io/viblack.c -- osViBlack, vram 0x801CF3B0-0x801CF40C. One function, which
 * is the whole object.
 *
 * Identified from the branch on the argument masked to a byte: one arm or-s
 * 0x20 into __osViNext's state halfword, the other and-s 0xFFDF out of it.
 * A set/clear pair on a single state bit driven by a u8 flag is osViBlack.
 *
 * Boundaries: 4-byte pad ending at 0x801CF3B0 below, 4-byte pad at 0x801CF40C
 * above -- and the object immediately above is sirawread.c, already carved,
 * so this closes the chain of VI objects against known territory.
 */
#include "viint.h"

void osViBlack(u8 active) {
    u32 saveMask = __osDisableInt();

    if (active) {
        __osViNext->state |= VI_STATE_BLACK;
    } else {
        __osViNext->state &= ~VI_STATE_BLACK;
    }
    __osRestoreInt(saveMask);
}
