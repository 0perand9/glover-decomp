/* os/setglobalintmask.c -- __osSetGlobalIntMask, vram 0x801D17F0-0x801D1830.
 * One function, which is the whole object.
 *
 * See the note in resetglobalintmask.c: the region map has this object and its
 * neighbour swapped. This is the setter, and the ROM shows it as a plain
 * "or $v1, $v1, $s0" with no mention of OS_IM_RCP -- nothing is masked off on
 * the way in, because turning a bit on can never drop the RCP bits the way
 * turning one off could.
 *
 * Sixteen instructions against the eighteen of the clearing twin; the two
 * extra there are exactly the nor/ori that build the inverted mask.
 *
 * Boundaries: 8-byte pad ending at 0x801D17F0 below. The seam at 0x801D1830 is
 * FLUSH -- this function happens to end 16-aligned and osYieldThread starts
 * there with no pad between, so that boundary is a bet, not a proof. It is a
 * well-supported one: the two functions share no data and the reference keeps
 * yieldthread in its own file.
 */
#include "osint.h"

void __osSetGlobalIntMask(OSHWIntr mask) {
    register u32 saveMask = __osDisableInt();

    __OSGlobalIntMask |= mask;

    __osRestoreInt(saveMask);
}
