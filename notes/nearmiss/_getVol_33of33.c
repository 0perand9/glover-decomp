/* Candidate lifted out of notes/nearmiss/cents2ratio_202of202_REJECTED_BOUNDARY.c for scoring; that file is
 * the deliverable and carries the evidence. Only the function named in this
 * file's name is emitted here, so try_match compares against it.
 *   SDK=1 AS_OPT=-O2 bash tools/try_match.sh <this file> func_801C9FA4 '-O2 -G0'
 */
#include "synthInternals.h"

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
