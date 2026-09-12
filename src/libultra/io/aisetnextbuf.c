/* io/aisetnextbuf.c -- osAiSetNextBuffer, vram 0x801CE430-0x801CE4C4. One
 * function, which is the whole object.
 *
 * Identified from behaviour, and specifically from the hardware workaround
 * that is this function's signature in libultra: a static byte flag at
 * 0x801F46F0 is tested, and when it is set the caller's buffer pointer is
 * backed up by 0x2000 before use; the flag is then recomputed as "(bufPtr +
 * size) is a multiple of 0x2000". After that the function refuses if
 * __osAiDeviceBusy(), and otherwise writes osVirtualToPhysical(bufPtr) to
 * AI_DRAM_ADDR_REG and the size to AI_LEN_REG.
 *
 * Left as assembly rather than matched because the flag is this object's own
 * static: writing it in C would mean declaring the .bss slot at 0x801F46F0 out
 * of this file, and the .bss layout of this segment is not carved yet.
 *
 * Boundaries: 8-byte pad ending at 0x801CE430 below, 12-byte pad at
 * 0x801CE4C4 above.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/aisetnextbuf/osAiSetNextBuffer.s")
