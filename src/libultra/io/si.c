/* io/si.c -- __osSiDeviceBusy, vram 0x801CF4A0-0x801CF4B8. Six instructions
 * that read SI_STATUS_REG (0xA4800018) and mask it; that register is the only
 * address the object touches and it makes no calls at all.
 *
 * The mask is 0x3, read straight off the "andi $v0, $v0, 0x3" at 0x801CF4AC,
 * and the return is "sltu $v0, $zero, $v0" -- the ordinary shape of
 * "(x & 3) ? 1 : 0" when the mask is not a power of two, so do_store_flag's
 * test-one-bit-with-a-shift shortcut cannot fire and expand emits the and plus
 * a compare against zero. Contrast __osAiDeviceBusy, whose single-bit mask
 * turns into a shift or a slti depending on the mask's signedness.
 *
 * The file name is the weakest claim here, exactly as for its SP twin: this
 * object emits no rodata, so nothing in the ROM spells it. "si.c" is the
 * libultra convention for the object holding only this predicate.
 *
 * Boundaries: FLUSH below -- sirawread.c's one function ends exactly on the
 * 16-byte boundary at 0x801CF4A0 -- and an 8-byte pad above. The flush seam is
 * taken on the same grounds as its SP twin: __osSpDeviceBusy at 0x801CE730 has
 * pads on BOTH sides, so this library gives the device-busy predicate its own
 * object.
 */
#include "common.h"
#include <PR/rcp.h>
#include <PR/os_internal.h>

#define SI_STATUS_DMA_BUSY 0x0001
#define SI_STATUS_IO_BUSY  0x0002

s32 __osSiDeviceBusy(void) {
    register u32 status = IO_READ(SI_STATUS_REG);

    if (status & (SI_STATUS_IO_BUSY | SI_STATUS_DMA_BUSY)) {
        return 1;
    }
    return 0;
}
