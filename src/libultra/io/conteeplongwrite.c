/* io/conteeplongwrite -- carved, not yet decompiled.
 *
 * osEepromLongWrite, 0x801D0280-0x801D0364. One function, which is the whole
 * object: a loop that calls osEepromWrite (0x801CFC50) one 8-byte block at a
 * time with an osSetTimer/osRecvMesg delay between blocks, which is the only
 * thing in this directory that pairs those three calls.
 *
 * Boundaries: FLUSH below at 0x801D0280 (see conteepread.c), 12-byte pad above at
 * 0x801D0364.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/conteeplongwrite/osEepromLongWrite.s")
