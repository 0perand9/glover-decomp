/* heapinit.c -- libaudio's bump allocator, constructor half.
 * vram 0x801CB240-0x801CB274, one function, C here.
 *
 * Boundaries: both seams are real pads -- 4 bytes ending at 0x801CB240 below
 * (sl.c sits under it) and 12 bytes at 0x801CB274 above (heapalloc.c sits over
 * it), where functions in this region are only 4-aligned. So this one function
 * is the whole object, which is also how the reference decompilations lay the
 * heap out: one file per entry point.
 *
 * Two facts come straight out of the ROM. The alignment constant is 16: the
 * function masks `base` with `andi 0xF` and subtracts the result from an
 * `addiu $v0, $zero, 0x10`, then compares the difference against that same 16
 * to decide whether the pointer was already aligned. And the whole if/else is
 * really an if/else rather than a conditional add -- the ROM has an explicit
 * `j` over the else arm, which is what gcc 2.7 emits for two stores to the
 * same lvalue in two arms.
 */
#include "synthInternals.h"

void alHeapInit(ALHeap *hp, u8 *base, s32 len)
{
    s32 extraAlign = (AL_CACHE_ALIGN + 1) - ((s32)base & AL_CACHE_ALIGN);

    if (extraAlign != AL_CACHE_ALIGN + 1)
        hp->base = base + extraAlign;
    else
        hp->base = base;

    hp->len = len;
    hp->cur = hp->base;
    hp->count = 0;
}
