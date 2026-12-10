/* heapalloc.c -- libaudio's bump allocator, allocation half.
 * vram 0x801CB280-0x801CB2C8, one function, C here.
 *
 * Boundaries: both seams are real pads -- 12 bytes ending at 0x801CB280 below
 * (heapinit.c sits under it) and 8 bytes at 0x801CB2C8 above (the already
 * carved lib/libultra/src/libaudio/copy.c sits over it).
 *
 * The five-argument signature is read off the ROM: the fifth argument arrives
 * on the stack at 0x10($sp) and is multiplied by $a3, the heap is $a2, and the
 * first two arguments are never touched. That last point is the interesting
 * one -- it says Glover's libaudio was built with _DEBUG OFF even though it
 * was built with asserts ON. A debug heap would have to use `file` and `line`,
 * bump hp->count, and reserve a per-block header; this function does none of
 * those, and its whole body is the rounding, the bounds test and the bump.
 * The two arguments survive because they are part of the library's ABI, which
 * is also why the public alHeapAlloc is a macro that passes (0, 0).
 *
 * Nothing here reconstructs what the original guarded out of a debug build:
 * that code contributes no bytes to this ROM and is not recoverable from it.
 *
 * `bytes` is rounded with `+0xF` then `and` against an `addiu $a0, $zero,
 * -0x10`, i.e. the same 16-byte cache alignment heapinit.c uses. The bounds
 * test is an `sltu`, unsigned, because both sides are u8 pointers.
 */
#include "synthInternals.h"

void *alHeapDBAlloc(u8 *file, s32 line, ALHeap *hp, s32 num, s32 size)
{
    s32 bytes;
    u8 *ptr = 0;

    bytes = (num * size + AL_CACHE_ALIGN) & ~AL_CACHE_ALIGN;

    if ((hp->cur + bytes) <= (hp->base + hp->len)) {
        ptr = hp->cur;
        hp->cur += bytes;
    }

    return ptr;
}
