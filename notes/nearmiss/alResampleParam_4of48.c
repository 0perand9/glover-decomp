/* REJECTED, 4/48 and 52 instructions against the ROM's 48. Identical to the
 * 26/48 candidate except that the AL_FILTER_SET_PITCH arm reads the argument
 * back as a float -- "r->ratio = *(f32 *)&param". Taking the argument's
 * address homes `param` to 0x20($sp) at entry and turns the one-instruction
 * "sw $a2, 0x18($v1)" into a sw/lwc1/swc1 triple, which is the exclusion that
 * forces the store through the field's address instead. */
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
            f->ratio = *(f32 *)&param;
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
