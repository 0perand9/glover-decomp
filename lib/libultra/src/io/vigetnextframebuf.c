/* io/vigetnextframebuf.c -- osViGetNextFramebuffer, vram
 * 0x801CEA60-0x801CEA98. One function, which is the whole object.
 *
 * Instruction-for-instruction the same shape as vigetcurrframebuf.c one object
 * below, with the context pointer taken from 0x801F4764 instead of 0x801F4760.
 * 0x801F4760 is the word __osViGetCurrentContext returns, so 0x801F4764 is
 * __osViNext and this is the "next" getter.
 *
 * Boundaries: 12-byte pad ending at 0x801CEA60 below, 8-byte pad at
 * 0x801CEA98 above. Both are proofs, not flush bets.
 */
#include "viint.h"

void *osViGetNextFramebuffer(void) {
    void *fp;
    u32 saveMask = __osDisableInt();

    fp = __osViNext->framep;
    __osRestoreInt(saveMask);
    return fp;
}
