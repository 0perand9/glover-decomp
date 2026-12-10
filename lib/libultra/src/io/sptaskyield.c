/* io/sptaskyield.c -- osSpTaskYield, vram 0x801CE890-0x801CE8AC. Seven
 * instructions: one call to __osSpSetStatus with the immediate 0x400, which is
 * the set-SIG0 bit the RSP task list uses as its yield request.
 *
 * Boundaries: 8-byte pad ending at 0x801CE890 below (the tail of sprawdma.c,
 * already carved, which is what makes that pad's lower side certain); 4-byte
 * pad at 0x801CE8AC above, immediately before flags.c, also already carved.
 * Both sides are therefore closed against known objects.
 */
#include "common.h"

#define SP_SET_SIG0 0x400

extern void __osSpSetStatus(u32);

void osSpTaskYield(void) {
    __osSpSetStatus(SP_SET_SIG0);
}
