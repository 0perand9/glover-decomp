/* mainbus.c -- libaudio's main (dry) mixing bus, the stage below save.c.
 * vram 0x801CA060-0x801CA1D0, two functions, both C here.
 *
 * Registered as a pair the same way auxbus.c is: alMainBusNew at 0x801C863C
 * loads 0x801CA060 into $a1 and 0x801CA1A0 into $a2 for one alFilterNew call,
 * with filter type 7.
 *
 * Boundaries: the 4-byte pad ending at 0x801CA060 below is proof (the object
 * under it is filter.c). The upper seam at 0x801CA1D0 is a FLUSH bet:
 * alMainBusParam ends exactly on the 16-byte line with no pad, so the padding
 * oracle cannot see it. What supports it anyway is the handler registration --
 * 0x801CA1D0 and 0x801CA3BC are the pair alResampleNew installs, a different
 * filter from this one -- and the fact that this object references no data at
 * all while nothing outside 0x801CA060..0x801CA1D0 touches an ALMainBus.
 *
 * The difference from alAuxBusPull is the three commands this one appends
 * after each source: the aux bus's two buffers are mixed down into the main
 * pair at unity gain (0x7FFF), which is what makes this the bus that everything
 * finally lands in.
 */
#include "synthInternals.h"

Acmd *alMainBusPull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset,
                    Acmd *p)
{
    Acmd      *ptr = p;
    ALMainBus *m = (ALMainBus *)filter;
    ALFilter **sources = m->sources;
    s32        i;

    /* Clear both dry buffers before anything mixes into them. */
    aClearBuffer(ptr++, AL_MAIN_L_OUT, outCount << 1);
    aClearBuffer(ptr++, AL_MAIN_R_OUT, outCount << 1);

    for (i = 0; i < m->sourceCount; i++) {
        ptr = (sources[i]->handler)(sources[i], outp, outCount, sampleOffset,
                                    ptr);
        aSetBuffer(ptr++, 0, 0, 0, outCount << 1);
        aMix(ptr++, 0, 0x7fff, AL_AUX_L_OUT, AL_MAIN_L_OUT);
        aMix(ptr++, 0, 0x7fff, AL_AUX_R_OUT, AL_MAIN_R_OUT);
    }

    return ptr;
}

s32 alMainBusParam(void *filter, s32 paramID, void *param)
{
    ALMainBus *m = (ALMainBus *)filter;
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
