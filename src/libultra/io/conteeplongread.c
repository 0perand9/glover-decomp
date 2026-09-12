/* io/conteeplongread -- carved, not yet decompiled.
 *
 * osEepromLongRead, 0x801D0370-0x801D03E0. One function, and its whole call
 * graph is a single call to osEepromRead (0x801D0030) -- the read-side twin of
 * the object below, without the inter-block delay the write side needs.
 *
 * Boundaries: 12-byte pad below at 0x801D0364. FLUSH above: pirawread.c, already carved,
 * starts on the 16-byte boundary at 0x801D03E0 with no pad.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/conteeplongread/osEepromLongRead.s")
