#ifndef _OS_INTERNAL_H_
#define _OS_INTERNAL_H_

#include "common.h"

/* Uncached (kseg1) access to the RCP register block -- the lone
 * "| 0xA0000000" the ROM shows at every one of these accessors. */
#define IO_READ(addr)        (*(volatile u32 *)(((addr) | 0xA0000000)))
#define IO_WRITE(addr, data) (*(volatile u32 *)(((addr) | 0xA0000000)) = (u32)(data))

#define OS_READ  0
#define OS_WRITE 1

/* kseg0/kseg1 to physical. The ROM spells it as a mask, not a subtraction:
 * "lui $a1, 0x1FFF / ori $a1, $a1, 0xFFFF / and $v1, $v1, $a1" in
 * __osPiRawStartDma at 0x801D0670-0x801D068C, applied to
 * "osRomBase | devAddr". */
#define K0_TO_PHYS(x) ((u32)(x) & 0x1FFFFFFF)

extern u32 osVirtualToPhysical(void *);

/* The cartridge base the PI accessors take their device addresses relative to,
 * one of libultra's low-memory OS globals at 0x80000308. Not a symbol of ours
 * -- it lives below the segments this ROM defines. */
extern u32 osRomBase;

/* The SP busy accessor, vram 0x801CE730 -- its own object, like everything in
 * this library. libreultra reaches it from src/os/osint.h, which this tree has
 * no counterpart for (there was no os/ directory here when this was written; there
 * is now, lib/libultra/src/os/osint.h), so it is declared here
 * with the rest of the internal OS surface. */
extern s32 __osSpDeviceBusy(void);

#endif
