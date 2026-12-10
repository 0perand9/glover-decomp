/* os/resetglobalintmask.c -- __osResetGlobalIntMask, vram
 * 0x801D17A0-0x801D17E8. One function, which is the whole object.
 *
 * THE REGION MAP HAS THIS OBJECT AND ITS NEIGHBOUR THE WRONG WAY ROUND. It
 * lists 0x801D17A0 as __osSetGlobalIntMask and 0x801D17F0 as
 * __osResetGlobalIntMask. The ROM says the opposite, and the constant settles
 * it: this function clears bits, the one above sets them.
 *
 *   nor  $s0, $zero, $s0     ~mask
 *   ori  $s0, $s0, 0x401     ~mask | OS_IM_RCP
 *   and  $v1, $v1, $s0       __OSGlobalIntMask &= that
 *
 * 0x401 is OS_IM_RCP, the pair of RCP bits that must never be cleared from the
 * global mask, and it appears here because "~(mask & ~OS_IM_RCP)" is
 * "~mask | OS_IM_RCP" by De Morgan -- which is exactly the nor/ori pair the
 * compiler emitted. A setter has no reason to mention OS_IM_RCP at all, and
 * the object at 0x801D17F0 indeed does not: it is a plain "or".
 *
 * The write is bracketed by __osDisableInt/__osRestoreInt so the mask cannot
 * be observed half-updated by an interrupt.
 *
 * Boundaries: 8-byte pads at both ends. Both pad-proved.
 */
#include "osint.h"

void __osResetGlobalIntMask(OSHWIntr mask) {
    register u32 saveMask = __osDisableInt();

    __OSGlobalIntMask &= ~(mask & ~OS_IM_RCP);

    __osRestoreInt(saveMask);
}
