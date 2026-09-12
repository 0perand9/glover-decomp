/* io/sp.c -- __osSpDeviceBusy, vram 0x801CE730-0x801CE748. Six instructions:
 * read SP_STATUS_REG, mask 0x1C, and return whether anything is left.
 *
 * 0x1C is the SDK's DMA_BUSY | DMA_FULL | IO_FULL triple, which is what makes
 * this the SP busy predicate rather than a plain status read. The symbol was
 * already named in linker_scripts/symbol_addrs.txt from an earlier pass; this
 * carve only gives it a file.
 *
 * The file name is the weakest claim here. The function name is certain (it is
 * the callee of sprawdma.c's busy-wait, which the existing carve names), but
 * nothing in the ROM spells the file: this object emits no rodata at all, so
 * there is no assert string to read. "sp.c" is the libultra convention for the
 * object that holds only this predicate.
 *
 * Boundaries: 8-byte pads on both sides, at 0x801CE730 and 0x801CE748.
 */
#include "common.h"
#include <PR/rcp.h>
#include <PR/os_internal.h>

#define SP_STATUS_DMA_BUSY 0x0004
#define SP_STATUS_DMA_FULL 0x0008
#define SP_STATUS_IO_FULL  0x0010

s32 __osSpDeviceBusy(void) {
    register u32 status = IO_READ(SP_STATUS_REG);

    if (status & (SP_STATUS_IO_FULL | SP_STATUS_DMA_FULL | SP_STATUS_DMA_BUSY)) {
        return 1;
    }
    return 0;
}
