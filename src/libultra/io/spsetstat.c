/* io/spsetstat.c -- __osSpSetStatus, vram 0x801CE750-0x801CE760. Four
 * instructions: write the argument to SP_STATUS_REG.
 *
 * Boundaries: 8-byte pad ending at 0x801CE750 below; above, __osSpSetPc starts
 * flush on the 16-byte boundary at 0x801CE760, so the upper seam is a flush
 * bet. It is a safe one -- these are two different accessors, each of which is
 * its own object everywhere else in this library, and 0x801CE760's own upper
 * seam lands exactly on sprawdma.c, already carved.
 */
#include "common.h"
#include <PR/rcp.h>
#include <PR/os_internal.h>

void __osSpSetStatus(u32 status) {
    IO_WRITE(SP_STATUS_REG, status);
}
