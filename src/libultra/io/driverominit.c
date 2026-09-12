/* io/driverominit -- carved, not yet decompiled.
 *
 * osDriveRomInit, 0x801D1320-0x801D13DC. One function: the third of the
 * three rom-init accessors, over the 0xA6000000 block, with its own handle at
 * 0x802B0C60 and the same link onto 0x801F55DC.
 *
 * Boundaries: FLUSH below at 0x801D1320 (see leointerrupt.c), 4-byte pad above at
 * 0x801D13DC.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/driverominit/osDriveRomInit.s")
