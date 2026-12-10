/* auxbus.c -- libaudio's auxiliary (wet) mixing bus.
 * vram 0x801C91F0-0x801C92FC, two functions, both C here.
 *
 * The pair is registered together: alAuxBusNew at 0x801C85E0 loads 0x801C91F0
 * into $a1 and 0x801C92CC into $a2 for one alFilterNew call, i.e. as one
 * filter's pull and param handlers, with filter type 6. So the two functions
 * are one object even though the second starts flush.
 *
 * Boundaries: the 12-byte pad ending at 0x801C91F0 below is proof, and above
 * it the 4 bytes at 0x801C92FC pad up to env.c's start at 0x801C9300 -- both
 * real pads in a region where functions are only 4-aligned.
 *
 * The object emits no .rodata, .data or .bss, so the file name comes from the
 * reference decompilations rather than from the ROM; the two function names
 * are fixed by what the ROM does -- these clear and then accumulate into
 * AL_AUX_L_OUT/AL_AUX_R_OUT, which is the aux bus by definition.
 *
 * ALAuxBus's three fields are read off this object together with its
 * constructor: the source array comes from +0x1C and the loop re-reads the
 * count from +0x14 on every iteration, which is also why `sources` has to be
 * a local -- the ROM hoists it once and walks a cursor, but reloads the count.
 */
#include "synthInternals.h"

Acmd *alAuxBusPull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset,
                   Acmd *p)
{
    Acmd      *ptr = p;
    ALAuxBus  *m = (ALAuxBus *)filter;
    ALFilter **sources = m->sources;
    s32        i;

    /* Clear both wet buffers before anything mixes into them. outCount is a
     * sample count and the ucode wants bytes, hence the <<1. */
    aClearBuffer(ptr++, AL_AUX_L_OUT, outCount << 1);
    aClearBuffer(ptr++, AL_AUX_R_OUT, outCount << 1);

    for (i = 0; i < m->sourceCount; i++) {
        ptr = (sources[i]->handler)(sources[i], outp, outCount, sampleOffset,
                                    ptr);
    }

    return ptr;
}

s32 alAuxBusParam(void *filter, s32 paramID, void *param)
{
    ALAuxBus  *m = (ALAuxBus *)filter;
    ALFilter **sources = m->sources;

    switch (paramID) {

        case AL_FILTER_ADD_SOURCE:
            sources[m->sourceCount++] = (ALFilter *)param;
            break;

        default:
            break;
    }

    return 0;
}
