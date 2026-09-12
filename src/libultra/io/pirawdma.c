/* io/pirawdma -- carved, not yet decompiled.
 *
 * __osPiRawStartDma, 0x801D0610-0x801D06E0. One function. It writes
 * PI_DRAM_ADDR (0xA4600000), PI_CART_ADDR (0xA4600004) and one of
 * PI_RD_LEN/PI_WR_LEN (0xA4600008/0xA460000C via 0xA4600010's neighbourhood),
 * calls osVirtualToPhysical, and folds osRomBase (0x80000308) into the
 * cartridge address. No domain registers -- that is what separates it from
 * __osEPiRawStartDma next door.
 *
 * Boundaries: FLUSH on both sides, 0x801D0610 and 0x801D06E0. Both are argued from
 * pimgr.c, which stores the two addresses as two different fields of the
 * device-manager record.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/pirawdma/__osPiRawStartDma.s")
