/* Candidate lifted out of notes/nearmiss/cents2ratio_202of202_REJECTED_BOUNDARY.c for scoring; that file is
 * the deliverable and carries the evidence. Only the function named in this
 * file's name is emitted here, so try_match compares against it.
 *   SDK=1 AS_OPT=-O2 bash tools/try_match.sh <this file> func_801C9D24 '-O2 -G0'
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
static __inline__ f64 _ldexpf(f64 in, s32 ex)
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

