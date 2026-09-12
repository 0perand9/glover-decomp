/* io/epirawdma -- carved, not yet decompiled.
 *
 * __osEPiRawStartDma, 0x801D06E0-0x801D08AC. One function: __osPiRawStartDma
 * with the four per-device domain registers added -- 0xA4600014, 0xA460001C,
 * 0xA4600020 and 0xA4600024 through 0xA4600030 -- which it programs from the
 * OSPiHandle before starting the transfer. It is the only function here that
 * touches that register group and osVirtualToPhysical together.
 *
 * Boundaries: FLUSH below at 0x801D06E0 (see pirawdma.c), 4-byte pad above at
 * 0x801D08AC.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/epirawdma/__osEPiRawStartDma.s")
