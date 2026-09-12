/* io/viswapcontext.c -- __osViSwapContext, vram 0x801CF0C0-0x801CF3AC. One
 * function, which is the whole object.
 *
 * Identified outright by its register footprint: it is the only object in this
 * region that writes the whole VI register block, 0xA4400004 through
 * 0xA4400034, and it does so after exchanging the two context pointers at
 * 0x801F4760 and 0x801F4764 and calling osVirtualToPhysical on the framebuffer.
 * That is the retrace-time context swap.
 *
 * It owns the .rodata run at 0x8010C690 -- one 30.0f, then zero padding to
 * 0x8010C6A0. The run lies between sprawdma.c's assert pair at 0x8010C680 and
 * sirawread.c's at 0x8010C6A0, which is exactly the band of .text this object
 * occupies, and it is the only rodata-emitting object in that band.
 *
 * Boundaries: 12-byte pad ending at 0x801CF0C0 below, 4-byte pad at 0x801CF3AC
 * above.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/viswapcontext/__osViSwapContext.s")
