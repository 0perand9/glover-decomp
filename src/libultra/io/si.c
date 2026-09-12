/* io/si -- carved, not yet decompiled.
 *
 * __osSiDeviceBusy, 0x801CF4A0-0x801CF4B8. Six instructions that read
 * SI_STATUS_REG (0xA4800018) and mask it; that register is the only address
 * the object touches and it makes no calls at all.
 *
 * Boundaries: FLUSH below -- sirawread.c's one function ends exactly on the 16-byte
 * boundary at 0x801CF4A0 -- and an 8-byte pad above. The flush seam is taken
 * on the same grounds as its SP twin: __osSpDeviceBusy at 0x801CE730 has pads
 * on BOTH sides, so this library gives the device-busy predicate its own
 * object.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/si/__osSiDeviceBusy.s")
