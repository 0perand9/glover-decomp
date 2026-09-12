/* REJECTED, 26/48. Keeps the pun that the ROM requires but uses ONE view of
 * `filter` (ALResampler * only) and a local `source` per arm. Right length (48
 * instructions) and every arm's body is right, but the switch index lands in
 * $a0 and `filter` is copied to $v1 at entry instead of in the dispatch
 * branch's delay slot, so the prologue, every source load and the store in the
 * SET_SOURCE arm all come out on the wrong base register. This is what proves
 * the ALResampler*/ /*ALFilter* pair in the 48/48 version. */
#include "synthInternals.h"

s32 alResampleParam(void *filter, s32 paramID, void *param)
{
    ALResampler *f = (ALResampler *)filter;
    ALFilter    *source;

    switch (paramID) {
        case AL_FILTER_SET_SOURCE:
            f->filter.source = (ALFilter *)param;
            break;

        case AL_FILTER_RESET:
            f->delta = 0.0;
            f->first = 1;
            f->motion = AL_STOPPED;
            f->upitch = 0;
            source = f->filter.source;
            if (source)
                (*source->setParam)(source, AL_FILTER_RESET, 0);
            break;

        case AL_FILTER_START:
            f->motion = AL_PLAYING;
            source = f->filter.source;
            if (source)
                (*source->setParam)(source, AL_FILTER_START, 0);
            break;

        case AL_FILTER_SET_PITCH:
            *(s32 *)&f->ratio = (s32)param;
            break;

        case AL_FILTER_SET_UNITY_PITCH:
            f->upitch = 1;
            break;

        default:
            source = f->filter.source;
            if (source)
                (*source->setParam)(source, paramID, param);
            break;
    }

    return 0;
}
