/* libc/ldiv.c -- the two division-with-remainder routines, vram
 * 0x801D2E60-0x801D3018 (ROM 0xD3E60-0xD4018).
 *
 * Both seams are pad-proofs: the twelve nops at 0x801D2E54 that end _Litob
 * below, and the eight at 0x801D3018 that pad up to _Ldtob at 0x801D3020.
 * There is no padding between the two functions, so they are one object, and
 * the reference decompilations' ldiv.c holds exactly this pair in exactly this
 * order -- the "reference file whose function set matches an unpadded run"
 * corroboration, the same one that named string.c.
 *
 * NOTE, recorded against notes/SDK_REGION_MAP.md rather than assumed: the map
 * called this object "llcvt.c" on the strength of it being called by both
 * _Ldtob and _Litob. That is wrong. llcvt.c holds the long-long/floating
 * conversions (__d_to_ll and its seven siblings), none of which appear here.
 * What is here is ldiv and lldiv: each divides, multiplies the quotient back,
 * subtracts to get the remainder, and then applies the same C89 truncation
 * fixup (if the quotient came out negative and the remainder positive, step
 * the quotient up by one and take a divisor off the remainder). ldiv works in
 * 32 bits with a single div/mflo; lldiv does the same in 64 by calling the
 * compiler's __divdi3 at 0x801D3AA0 and doing the multiply-back with
 * multu/mfhi plus two mults for the cross terms.
 *
 * Both return their structure through the hidden pointer in $a0, which is what
 * fixes the field order: quot is stored first, rem second.
 *
 * Emits no rodata, data or bss and references none.
 */
#include <stdlib.h>

ldiv_t ldiv(long num, long denom) {
    ldiv_t val;

    val.quot = num / denom;
    val.rem = num - denom * val.quot;
    if (val.quot < 0 && val.rem > 0) {
        val.quot++;
        val.rem -= denom;
    }
    return val;
}

lldiv_t lldiv(long long num, long long denom) {
    lldiv_t val;

    val.quot = num / denom;
    val.rem = num - denom * val.quot;
    if (val.quot < 0 && val.rem > 0) {
        val.quot++;
        val.rem -= denom;
    }
    return val;
}
