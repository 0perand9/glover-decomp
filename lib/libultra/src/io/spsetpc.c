/* io/spsetpc.c -- __osSpSetPc, vram 0x801CE760-0x801CE790. Twelve
 * instructions: refuse unless SP_STATUS_REG's halt bit is set, then write the
 * argument to SP_PC_REG and return 0, or -1 if the RSP was not halted.
 *
 * SP_PC_REG is written with a bare lui/sw rather than the lui/ori/sw the other
 * accessors here use, because its low halfword is zero -- the same IO_WRITE
 * macro, not a different one.
 *
 * Boundaries: __osSpSetStatus ends flush on the 16-byte boundary at 0x801CE760
 * below, so the lower seam is a flush bet; above, the object ends exactly at
 * 0x801CE790, which is sprawdma.c's already-carved first byte, so the upper
 * seam is proved by the existing carve.
 */
#include "common.h"
#include <PR/rcp.h>
#include <PR/os_internal.h>

s32 __osSpSetPc(void *pc) {
    if (!(IO_READ(SP_STATUS_REG) & SP_STATUS_HALT)) {
        return -1;
    }
    IO_WRITE(SP_PC_REG, pc);
    return 0;
}
