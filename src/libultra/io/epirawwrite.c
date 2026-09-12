/* io/epirawwrite -- carved, not yet decompiled.
 *
 * __osEPiRawWriteIo, 0x801D1A10-0x801D1B54. One function: __osEPiRawReadIo
 * instruction group for instruction group with the transfer reversed, over the
 * same domain registers 0xA4600014..0xA4600030. It does NOT assert, which is
 * consistent with the eleven assert-named objects being the complete set --
 * so its file name comes from the reference layout and not from the ROM.
 *
 * Boundaries: FLUSH below at 0x801D1A10 (see epirawread.c), 12-byte pad above at
 * 0x801D1B54.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/epirawwrite/__osEPiRawWriteIo.s")
