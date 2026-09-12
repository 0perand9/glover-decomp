/* io/conteepread -- carved, not yet decompiled.
 *
 * Two functions, no pad between them:
 *
 *   0x801D0030  osEepromRead
 *   0x801D01C4  __osPackEepReadData
 *
 * Same shape as conteepwrite.c one door down, over the same PIF image at
 * 0x802AE940/0x802AE950/0x802AE98C, and calling __osEepStatus (0x801CFE9C) in
 * that object. Its own second function is called from here and nowhere else.
 *
 * Boundaries: FLUSH on BOTH sides -- 0x801D0030 and 0x801D0280 are both 16-byte
 * boundaries reached with no pad. Two bets, argued from the reference's file
 * split and from the fact that osEepromLongRead (0x801D0370) calls
 * osEepromRead rather than being part of it.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/conteepread/osEepromRead.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/conteepread/__osPackEepReadData.s")
