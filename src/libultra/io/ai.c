/* io/ai.c -- __osAiDeviceBusy, vram 0x801CE4D0-0x801CE4E4. Five instructions:
 * read AI_STATUS_REG and return whether its top bit is set, which is the
 * SDK's AI_STATUS_FIFO_FULL.
 *
 * Still assembly, and the reason is worth recording: the ROM ends this
 * function with "slti $v0, $v0, 0", while cc1 emits "srl $v0, $v0, 31" for
 * every spelling of the sign-bit test tried here -- (s32)x < 0, the same
 * written as an if/else, and the (x & 0x80000000) != 0 form. Four of the five
 * words match; the fifth does not, and no plausible source reaches it with
 * this compiler. That is a small, concrete disagreement between this ROM's
 * SDK build and the compiler the rest of the tree uses.
 *
 * The file name is the weakest claim here: the function name is certain (it is
 * osAiSetNextBuffer's only callee), but the object emits no rodata, so nothing
 * in the ROM spells its file. libultra keeps this predicate in its own object;
 * "ai.c" is that convention's name for it. What the ROM *does* prove is that
 * the predicate is a separate object from osAiSetNextBuffer, which is where
 * some libultra versions put it -- there is a 12-byte pad between them, and
 * pads never occur inside an object in this library.
 *
 * Boundaries: 12-byte pads on both sides, at 0x801CE4D0 and 0x801CE4E4.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/ai/__osAiDeviceBusy.s")
