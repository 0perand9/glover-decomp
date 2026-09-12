/* os/setglobalintmask -- carved, not yet decompiled.
 *
 * __osSetGlobalIntMask, 0x801D17A0-0x801D17E8. One function: it ors its
 * argument into __OSGlobalIntMask (0x801F43E0) under __osDisableInt and
 * republishes the result to the RCP. Called only from __osDevMgrMain and
 * __osLeoInterrupt.
 *
 * Boundaries: 8-byte pads on both sides, at 0x801D1798 and 0x801D17E8.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/os/setglobalintmask/__osSetGlobalIntMask.s")
