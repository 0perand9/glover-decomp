/* os/resetglobalintmask -- carved, not yet decompiled.
 *
 * __osResetGlobalIntMask, 0x801D17F0-0x801D1830. One function: the same over
 * __OSGlobalIntMask with the bits cleared instead of set. Two objects rather
 * than one is the ROM's choice, not a guess -- there is an 8-byte pad between
 * them, and pads never occur inside an object anywhere in this library.
 *
 * Boundaries: 8-byte pad below at 0x801D17E8. FLUSH above: osYieldThread starts on the
 * 16-byte boundary at 0x801D1830 with no pad.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/os/resetglobalintmask/__osResetGlobalIntMask.s")
