/* REJECTED, and the rejection is the point. 202/202 words byte-exact over
 * 0x801C9D00-0x801CA028 plus 0x90/0x90 of .rodata -- and still WRONG, because
 * the boundary it assumes does not exist.
 *
 * These three functions are not an object called cents2ratio.c. They are the
 * tail of env.c, which is ONE translation unit running 0x801C9300-0x801CA028
 * and holding seven functions. That reading was proved by a full linked
 * verify: see notes/libaudio-env-onefile.patch, notes/history/nearmiss/
 * env_onefile_842of842.c and the write-up in notes/history/LIBAUDIO.md.
 *
 * Kept because a byte-exact candidate for a boundary we now believe is wrong
 * is exactly the thing that gets rediscovered and re-adopted by the next
 * person. If the one-file reading is ever overturned, this is the fallback and
 * it works; until then, do not carve it.
 */
/* cents2ratio.c -- the envelope mixer's rate/volume helpers.
 * vram 0x801C9D00-0x801CA028, three functions, C here.
 *
 * ================================ READ FIRST ================================
 * THIS FILE IS THE THREE-FUNCTION CARVE THE BRIEF ASKED FOR, AND THE ROM SAYS
 * THE CARVE IS WRONG. See notes/history/nearmiss/env_onefile_842of842.c: with _frexpf and _ldexpf
 * declared `__inline__`, ONE translation unit holding all seven functions --
 * alEnvmixerPull, alEnvmixerParam, _pullSubFrame, _frexpf, _ldexpf, _getRate,
 * _getVol -- assembles byte-for-byte identical to 0x801C9300-0x801CA028, all
 * 842 words, and emits exactly the 0x100 bytes of .rodata the ROM has at
 * 0x8010C480-0x8010C580. That is env.c, entire, and it needs no second object.
 *
 * This file still builds the right 202 words for 0x801C9D00-0x801CA028 and the
 * right 0x90 bytes of .rodata for 0x8010C4F0-0x8010C580, so it works if the
 * split is kept. What it costs is one implausibility: _frexpf has to be
 * `static __inline__` here so that no out-of-line copy is emitted (env.c's copy
 * at 0x801C9C20 is then a second, separate definition of the same function in
 * two files), where the one-file reading has a single `__inline__ _frexpf`
 * whose out-of-line copy IS the one at 0x801C9C20. Prefer the one-file reading.
 * ============================================================================
 *
 * Boundaries.
 *   Upper seam 0x801C9D00: FLUSH. env.c's last function, _frexpf, ends at
 *   0x801C9CFC with no pad. It is a boundary only because 0x801C9D00 is the
 *   next 16-byte line; every object start in this region is 16-aligned
 *   (0x801C7EB0, 0x801C91F0, 0x801C9300, 0x801CA030, 0x801CA040, 0x801CA060,
 *   0x801CB190, 0x801CB240, 0x801CB280, 0x801CBBE0, 0x801CBC60, 0x801CBD00,
 *   0x801CBD90, 0x801CBE50, 0x801CBEE0 -- 15 of 15). That same rule PROVES
 *   _ldexpf belongs with _getRate rather than with env.c: _getRate starts at
 *   0x801C9D24, which is not 16-aligned and carries no pad in front of it, so
 *   no object boundary can fall between _ldexpf and _getRate.
 *
 *   Lower seam 0x801CA028: PAD-PROVED. Two zero words at 0x801CA028/0x801CA02C
 *   take _getVol's end up to the 16-byte line at 0x801CA030, where the
 *   two-instruction __assert stub begins.
 *
 * .rodata run 0x8010C4F0-0x8010C580, 0x90 bytes, and every byte of it comes
 * from _getRate:
 *   0x8010C4F0  0x40  logtbl[8], the auto array below -- gcc puts a constant
 *                     aggregate initialiser in .rodata and block-copies it to
 *                     the frame, which is the 12-instruction loop at
 *                     0x801C9DBC. The eight values are log2((2k+1)/32) for
 *                     k = 8..15, rounded to six decimals, i.e. the log2 of the
 *                     midpoint of each of the eight 1/16-wide mantissa bins.
 *   0x8010C530  1.0   numerator of 1.0/count, and the clamp for tgt and vol --
 *                     one li.d, CSE'd across all three uses
 *   0x8010C538  2^30  _ldexpf(invn, NFRACBITS), inlined and folded
 *   0x8010C540  1.0   the inlined _frexpf's "absvalue >= 1.0"
 *   0x8010C548  0.5   the inlined _frexpf's "absvalue *= 0.5"
 *   0x8010C550  0.5   the inlined _frexpf's "absvalue < 0.5"
 *   0x8010C558  16.0  _ldexpf(mant, NBITS+1), inlined and folded
 *   0x8010C560  ln 2
 *   0x8010C568  2^30  _ldexpf(1.0, NFRACBITS), inlined and folded
 *   0x8010C570  1.0   "eps + 1.0" and the accumulator's seed, one li.d
 *   0x8010C578  65535.0
 * Ten pooled doubles for ten `li.d`s: with --no-construct-floats the assembler
 * pools each li.d separately and never dedupes, which is why 1.0 appears three
 * times and 0.5 twice from four and two source constants. _ldexpf and _getVol
 * emit no .rodata at all; _getVol's 65536.0 and 1.0 are li.s, expanded inline
 * by fixup_asm --sdk. The next object's rodata begins at the 16-aligned
 * 0x8010C580 (the 1.99996 that 0x801CA270 loads).
 *
 * What the code is. _getRate turns a volume ramp into a per-eight-sample
 * multiplier held as 16.16 fixed point -- an s16 integer part returned, a u16
 * fraction through *ratel -- and _getVol raises that multiplier to the
 * (samples>>3) by binary exponentiation. rate = (tgt/vol)^(8/count) is computed
 * without a pow(): log2 by table lookup on the top mantissa bits plus the frexp
 * exponent, scaled to a natural log, and then exp() as the compound-interest
 * limit (1 + u/2^30)^(2^30/count), whose exponent is an integer so the whole
 * thing is a square-and-multiply loop. NFRACBITS = 30 is that 2^30; NBITS = 3
 * and NPOS = 8 are the table's four mantissa bits and its eight entries.
 *
 * What the ROM proved, with the exclusion in each case:
 *
 *  * _ldexpf is `__inline__` and NOT static. gcc 2.7 emits an out-of-line copy
 *    of a non-static inline function, in source position, AND inlines every
 *    call; that is exactly what 0x801C9D00 is -- a body no `jal` anywhere in
 *    the ROM reaches, while _getRate's three _ldexpf calls appear as folded
 *    constants (2^30, 16.0, 2^30). Plain `static` costs three calls; plain
 *    `static __inline__` loses the out-of-line body and the object is nine
 *    words short.
 *  * _frexpf is inlined into _getRate, not called. `ex` lives in memory
 *    (0x40($sp), reloaded and stored at every ++/--) because the inlined call
 *    takes its address; writing the two loops out inline instead keeps `ex` in
 *    a register, drops the frame from 0x48 to 0x40, and loses six words.
 *    cc1-sn0001 at -O2 does not inline an ordinary static (measured: a static
 *    helper called once still gets a `jal`), so the `inline` is in the source.
 *  * logtbl is declared in an inner block. With it at the top of the function
 *    the block copy lands before the count == 0 test; the ROM has it after
 *    both clamps, which is where a declaration inside the following compound
 *    statement puts it.
 *  * _getRate's eps chain must be ONE expression. Splitting it as
 *    "eps = (...)*M_LN2; eps /= ...;" is the same instruction count but puts
 *    eps in $f4 and the pooled 2^30 in $f0, where the ROM has them the other
 *    way round -- six words.
 *  * The fraction stored through ratel is (rate - (f32)ratem), an f32
 *    round-trip: the ROM converts the s16 with cvt.s.w + cvt.d.s, while a
 *    plain "rate - ratem" is a single cvt.d.w. The (s32) cast on the product
 *    is required too -- assigning a double straight to the u16 makes gcc emit
 *    the 2^31-bias unsigned conversion, nine words.
 *  * _getVol's rate must be built in three statements. "(rate + ratel) /
 *    65536.0f" as one expression puts the sum in $f0 and the divisor in $f2,
 *    the reverse of the ROM; "rate += ratel; rate /= 65536.0f;" is byte-exact.
 *    The divisor is a float constant: 65536.0 promotes the whole thing to
 *    double and costs a cvt.d.s/cvt.s.d pair.
 *
 * One word is NOT reachable with tools/fixup_asm.py as committed: the nop at
 * 0x801C9F40, between the square-and-multiply loop's trailing "mul.d $f0,$f0,
 * $f0" (a branch delay slot) and the "mul.d $f2,$f2,$f2" at the loop-exit
 * label. Pass 1b's forward walk stops at the label and pass 1b2's backward
 * walk stops at it too, so neither fires. See notes/history/patches/fixup_asm-mulmul-label.patch:
 * two lines, and the measurement behind it is that all 114 FP multiply pairs
 * in the ROM carry exactly one nop and none is adjacent.
 */
#include "synthInternals.h"

/* The mantissa is split into 2^NBITS bins; NPOS is the index of the first,
 * since frexp leaves the mantissa in [0.5, 1.0). NFRACBITS is the exponent of
 * the fixed-point step the series below takes. */
#define NBITS     3
#define NPOS      (1 << NBITS)
#define NFRACBITS 30

/* ln 2, to double precision. */
#define M_LN2     0.69314718055994530942

/* Scale by a power of two. Only ever called with a positive, constant exponent
 * here, which is why it is a shift and not an exponent-field rewrite. */
__inline__ f64 _ldexpf(f64 in, s32 ex)
{
    if (ex)
        in *= (f64)(1 << ex);

    return in;
}

/* Split a double into a mantissa in [0.5, 1.0) and a power of two, the way
 * frexp() does, but by repeated scaling rather than by picking the exponent
 * field apart. *eptr receives the exponent and the mantissa is returned with
 * the sign of the input.
 *
 * Static here only because this object carries no out-of-line copy: the body
 * at 0x801C9C20, in the object below, is the one gcc emitted. */
static __inline__ f64 _frexpf(f64 value, s32 *eptr)
{
    f64 absvalue;

    *eptr = 0;
    if (value == 0.0)
        return value;

    absvalue = (value > 0.0) ? value : -value;

    for (; absvalue >= 1.0; absvalue *= 0.5)
        ++*eptr;
    for (; absvalue < 0.5; absvalue += absvalue)
        --*eptr;

    return value > 0.0 ? absvalue : -absvalue;
}

/* The per-eight-sample multiplier that takes `vol` to `tgt` in `count`
 * samples, as 16.16 fixed point: the integer part is returned and the
 * fraction goes through ratel.
 *
 * With no samples to ramp over there is nothing to interpolate, so the answer
 * is the largest representable rate if the volume has to rise and zero if it
 * does not. */
s16 _getRate(f64 vol, f64 tgt, s32 count, u16 *ratel)
{
    f64 invn;
    s16 ratem;

    invn = 1.0 / count;

    if (count == 0) {
        if (vol <= tgt) {
            *ratel = 0xFFFF;
            return 0x7FFF;
        }
        *ratel = 0;
        return 0;
    }

    /* Both ends have to be at least one step, or the ratio below is not a
     * ratio. */
    if (tgt < 1.0)
        tgt = 1.0;
    if (vol <= 0.0)
        vol = 1.0;

    {
        /* log2 of the midpoint of each mantissa bin: log2((2k+1)/32) for
         * k = NPOS..2*NPOS-1. */
        f64 logtbl[NPOS] = {
            -0.912537, -0.752072, -0.607683, -0.476438,
            -0.356144, -0.245112, -0.142019, -0.045804,
        };
        f64 mant;
        f64 eps;
        f64 rate;
        s32 ex;
        s32 indx;
        s32 i_invn;

        i_invn = _ldexpf(invn, NFRACBITS);

        mant = _frexpf(tgt / vol, &ex);
        indx = _ldexpf(mant, NBITS + 1);

        /* ln(tgt/vol) / 2^NFRACBITS, one step of the series below. */
        eps = (logtbl[indx - NPOS] + ex) * M_LN2 / _ldexpf(1.0, NFRACBITS);

        /* (1 + x/n)^n is e^x for large n, and n = 2^NFRACBITS/count is an
         * integer, so the power is square-and-multiply. */
        rate = 1.0;
        eps += 1.0;
        while (i_invn) {
            if (i_invn & 1)
                rate *= eps;
            i_invn >>= 1;
            eps *= eps;
        }

        /* One step of the envelope is eight samples. */
        rate *= rate;
        rate *= rate;
        rate *= rate;

        ratem = rate;
        *ratel = (s32)((rate - (f32)ratem) * 65535.0);
    }

    return ratem;
}

/* Apply `samples` samples' worth of the 16.16 rate above to a volume. */
f32 _getVol(f32 ivol, s32 samples, s16 ratem, u16 ratel)
{
    f32 rate;
    f32 result;
    s32 n;
    s32 i;

    n = samples >> 3;
    if (n == 0)
        return ivol;

    rate = ratem << 16;
    rate += ratel;
    rate /= 65536.0f;

    result = 1.0;
    for (i = 0; i < 32; i++) {
        if (n & 1)
            result *= rate;
        n >>= 1;
        if (n == 0)
            break;
        rate *= rate;
    }

    return ivol * result;
}
