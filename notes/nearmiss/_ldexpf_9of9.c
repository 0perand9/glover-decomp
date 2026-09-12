/* Candidate lifted out of notes/nearmiss/cents2ratio_202of202_REJECTED_BOUNDARY.c for scoring; that file is
 * the deliverable and carries the evidence. Only the function named in this
 * file's name is emitted here, so try_match compares against it.
 *   SDK=1 AS_OPT=-O2 bash tools/try_match.sh <this file> func_801C9D00 '-O2 -G0'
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

