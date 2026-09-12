/* io/viswapbuf.c -- osViSwapBuffer, vram 0x801CF070-0x801CF0B4. One function,
 * which is the whole object.
 *
 * Identified from the pair of operations it performs on __osViNext: the
 * argument is stored to +0x04, the framebuffer pointer that
 * osViGetNextFramebuffer reads back, and 0x10 is or-ed into the state
 * halfword.
 *
 * Boundaries: 12-byte pad ending at 0x801CF070 below, 12-byte pad at
 * 0x801CF0B4 above.
 */
#include "viint.h"

void osViSwapBuffer(void *frameBufPtr) {
    u32 saveMask = __osDisableInt();

    __osViNext->state |= VI_STATE_BUFFER_UPDATED;
    __osViNext->framep = frameBufPtr;
    __osRestoreInt(saveMask);
}
