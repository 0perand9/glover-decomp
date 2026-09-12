/* libc/xldtob.c -- the floating-point conversion behind printf's
 * %e/%E/%f/%g/%G, vram 0x801D3020-0x801D3A98 (ROM 0xD4020-0xD4A98). Three
 * functions; _Ldunscale is written, _Ldtob and _Genld are still GLOBAL_ASM.
 *
 * What the carve rests on:
 *
 *   Boundaries. Both seams are pad-proofs: the eight nops at 0x801D3018 that
 *   end ldiv.c below, and the eight at 0x801D3A98 that pad up to libgcc's
 *   __divdi3 at 0x801D3AA0 above. Nothing pads between the three functions, so
 *   they are one object.
 *
 *   Identity. The object owns the .rodata run at 0x8010C8B0: nine doubles
 *   10, 100, 1e4, 1e8, 1e16, 1e32, 1e64, 1e128, 1e256 -- a binary ladder, each
 *   the square of the one before, which is how a double gets scaled into
 *   decimal range in log2(exponent) steps and not by repeated division. The
 *   three bytes at 0x8010C8F8 are "NaN" and the three at 0x8010C8FC are "Inf",
 *   which is what the conversion substitutes for the reserved exponent; 1.0 at
 *   0x8010C900 and 1e8 at 0x8010C908 are scaling constants; and "0" at
 *   0x8010C910 is the pad the digit generator emits. Nothing outside this run
 *   of text refers to any of it.
 *
 *   The split into three. _Ldtob is the entry point _Putfld calls, and it is
 *   the only caller anywhere in the ROM of either of the other two: 0x801D3460
 *   takes a double apart into mantissa and binary exponent (hence
 *   _Ldunscale), and 0x801D34F8 turns the scaled value into digits and owns
 *   the "0" pad and the divide-by-ten constants (hence _Genld).
 *
 *   The three function names and the file name are the reference
 *   decompilations' and are not spelled by this ROM -- the object does not
 *   assert. The grouping, the order and the call structure are the ROM's.
 *
 * When the other two are written, the rodata run at 0x8010C8B0-0x8010C918 has
 * to move out of main_rdata2c2e (it was main_rdata2c2d until xprintf.c's own
 * run was carved out from under it) into a ".rodata, libultra/libc/xldtob"
 * subsegment. _Ldunscale needs none of it, which is why it can be written
 * first without disturbing the layout. The order inside that run is already
 * known, and it is the order the C has to declare things in: the nine-double
 * ladder and the "NaN"/"Inf" strings are file-scope statics, emitted at parse
 * time, so they come first and in declaration order; 1.0 and 1e8 are cc1's
 * pooled literals for _Ldtob and land after its body; "0" is _Genld's, after
 * its body.
 *
 * _Ldtob has a preserved candidate at 143/272 flat and 246/272 LCS, one
 * instruction long -- notes/nearmiss/_Ldtob_246of272.c, whose header lists the
 * six codegen facts it pinned and the two spellings it ruled out. _Genld has
 * not been attempted; its signature is settled by its only caller, which
 * passes (px, code, p, nsig, xexp) with xexp as a fifth word at sp+0x10 and
 * the last two as sign-extended shorts.
 */
#include "xstdio.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xldtob/_Ldtob.s")

/* Split a double into a mantissa in [1, 2) left in place and a binary exponent
 * written through pex, and classify it. Two details are the ROM's and not a
 * choice made here:
 *
 *   the exponent field is forced to 0x3FF (_DBIAS + 1) while the exponent
 *   reported is xchar - _DBIAS, so the caller reads the result as m/2 * 2^pex
 *   with m in [1, 2);
 *
 *   the final arm tests "xchar < 0" and returns _NAN. That arm is unreachable
 *   -- xchar comes out of a mask-and-shift and cannot be negative -- but the
 *   ROM contains it: 0x801D34DC is a bltz on the same register the blez above
 *   it already proved non-positive, with the zero case falling through to
 *   "*pex = 0; return 0". Spelling the last two arms the other way round
 *   (testing "0 == xchar" first) compiles to a bnez and reorders the tail;
 *   that is the difference between 26/38 and 38/38.
 */
short _Ldunscale(short *pex, double *px) {
    unsigned short *ps = (unsigned short *)px;
    short xchar = (*ps & _DMASK) >> _DOFF;

    if (xchar == _DMAX) {
        *pex = 0;
        return (*ps & _DFRAC) != 0 || ps[1] != 0 || ps[2] != 0 || ps[3] != 0 ? _NAN : _INF;
    } else if (0 < xchar) {
        *ps = (*ps & ~_DMASK) | ((_DBIAS + 1) << _DOFF);
        *pex = xchar - _DBIAS;
        return _FINITE;
    } else if (xchar < 0) {
        return _NAN;
    } else {
        *pex = 0;
        return 0;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xldtob/_Genld.s")
