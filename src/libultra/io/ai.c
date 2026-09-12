/* io/ai.c -- __osAiDeviceBusy, vram 0x801CE4D0-0x801CE4E4. Five instructions:
 * read AI_STATUS_REG and return whether its top bit is set, which is the
 * SDK's AI_STATUS_FIFO_FULL.
 *
 * The fifth word is the interesting one and it is now matched. The ROM ends
 * the function with "slti $v0, $v0, 0", where the obvious spellings of a
 * sign-bit test -- (s32)x < 0, the if/else form of the same, and
 * (x & 0x80000000u) != 0 -- all make this compiler emit "srl $v0, $v0, 31".
 * What produces the slti is the SIGNEDNESS of the mask: AI_STATUS_FIFO_FULL is
 * (1 << 31), an int, i.e. INT_MIN, and `status` is signed too, so the mask
 * survives the usual arithmetic conversions as a negative constant. gcc's
 * integer_pow2p tests the constant's high word, which sign-extends to -1 for a
 * negative int, and so answers "not a power of two"; do_store_flag's
 * test-one-bit-with-a-shift shortcut is skipped; expand emits the and plus a
 * compare against zero; and combine's simplify_comparison rewrites
 * (ne (and x signbit) 0) into (lt x 0), which matches the slt pattern with an
 * immediate. The and itself dies with the comparison, which is why five
 * instructions are enough. Make either side unsigned and the shortcut fires
 * again and the srl comes back.
 *
 * The file name is the weakest claim here: the function name is certain (it is
 * osAiSetNextBuffer's only callee), but the object emits no rodata, so nothing
 * in the ROM spells its file. Both reference decompilations put this predicate
 * in its own src/io/ai.c, which is where the name comes from, and the ROM
 * independently agrees that it is a separate object from osAiSetNextBuffer --
 * there is a 12-byte pad between them, and pads never occur inside an object
 * anywhere in this library.
 *
 * Boundaries: 12-byte pads on both sides, at 0x801CE4D0 and 0x801CE4E4.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>

s32 __osAiDeviceBusy(void) {
    register s32 status = IO_READ(AI_STATUS_REG);

    if (status & AI_STATUS_FIFO_FULL) {
        return 1;
    } else {
        return 0;
    }
}
