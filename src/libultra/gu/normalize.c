/* gu/normalize.c -- guNormalize, vram 0x801C5E70-0x801C5F18. One function,
 * which is the whole object.
 *
 * Named by shape: it squares three values read through three pointers, takes
 * the square root of the sum, and scales all three back through the same
 * pointers. Nothing else in the library does that, and guRotateF at
 * 0x801C5B90 calls it on the address of its own (x, y, z) arguments -- the
 * axis-angle builder normalising its axis, which is what proves both this
 * function and rotate.c's identity.
 *
 * The ROM's inline "sqrt.s / c.eq.s / bc1t / jal sqrtf" is cc1's expansion of
 * the sqrtf() builtin, not source: the call is the NaN fixup path and it
 * reaches the two-instruction object at 0x801C4030 (gu/sqrtf.s), which is
 * already aliased in linker_scripts/hardcoded_syms.txt.
 *
 * Boundaries. Below: the 12-byte pad at 0x801C5E64, a proof. Above: the
 * 8-byte pad at 0x801C5F18, a proof. Both seams are pad-proved, so this
 * one-function object is certain.
 *
 * No .rodata, .data or .bss.
 */
#include "guint.h"

void guNormalize(f32 *x, f32 *y, f32 *z) {
    f32 m;

    m = 1.0f / sqrtf((*x) * (*x) + (*y) * (*y) + (*z) * (*z));
    *x *= m;
    *y *= m;
    *z *= m;
}
