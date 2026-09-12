/* REJECTED, 110/123. Identical to the 123/123 version except that the
 * aResample pitch is written inline as its third argument instead of being
 * computed into a local `ratio` ahead of the aSetBuffer. Right length, right
 * instructions, but the "lwc1 $f0, 0x18($s2)" / "mul.s $f0, $f0, $f20" pair
 * then sits AFTER the two aSetBuffer stores instead of being scheduled into
 * them, shifting 13 words. reverb.c's _loadOutputBuffer -- byte-exact in this
 * tree -- spells the same pair the same way, so the local is the house form
 * rather than a scheduling trick. */
#include "synthInternals.h"
#include <PR/os_internal.h>

/* Local override while include/PR/abi.h still masks the source dmem address to
 * 16 bits. The ROM masks 24 (see the 0x00FFFFFF at 0x801CA22C/0x801CA240). */
#undef aDMEMMove
#define aDMEMMove(pkt, i, o, c)                                              \
{                                                                            \
    Acmd *_a = (Acmd *)pkt;                                                  \
    _a->w0 = _SHIFTL(A_DMEMMOVE, 24, 8) | _SHIFTL(i, 0, 24);                 \
    _a->w1 = _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16);                         \
}

#define MAX_RATIO 1.99996

Acmd *alResamplePull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset, Acmd *p)
{
    ALResampler *f = (ALResampler *)filter;
    ALFilter    *source = f->filter.source;
    Acmd        *ptr = p;
    s32          incount;
    f32          finCount;
    s16          inp = AL_TEMP_1;

    if (outCount == 0)
        return ptr;

    if (f->upitch) {
        ptr = (*source->handler)(source, &inp, outCount, sampleOffset, ptr);
        aDMEMMove(ptr++, inp, *outp, outCount << 1);
    } else {
        if (f->ratio > MAX_RATIO)
            f->ratio = MAX_RATIO;

        f->ratio = (s32)(f->ratio * UNITY_PITCH) / (f32)UNITY_PITCH;

        finCount = f->delta + (f->ratio * outCount);
        incount = (s32)finCount;
        f->delta = finCount - (f32)incount;

        ptr = (*source->handler)(source, &inp, incount, sampleOffset, ptr);

        aSetBuffer(ptr++, 0, inp, *outp, outCount << 1);
        aResample(ptr++, f->first, (s32)(f->ratio * UNITY_PITCH),
                  osVirtualToPhysical(f->state));
        f->first = 0;
    }

    return ptr;
}
