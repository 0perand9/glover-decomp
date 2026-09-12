/* reverb.c -- libaudio's effects filter: a DRAM delay line with per-tap
 * feedback, low-pass and chorus modulation. vram 0x801CA480-0x801CB054, eight
 * functions.
 *
 * Written as the SDK's own source rather than as recovered C. The object names
 * itself: alFxPull hands the pair ("EX", "reverb.c") and line 75 to the assert
 * handler at 0x801CA030, which is the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument.
 *
 * The names, signatures and struct layouts are the SDK's, cross-checked against
 * decompals/ultralib (SDK 2.0I-2.0L), whose src/audio/reverb.c carries this
 * exact filename. This object holds the same eight functions in the same order
 * as that version, so unlike env.c and synthesizer.c there is no structural
 * difference to record -- only that Glover linked an assert-ENABLED build.
 *
 * .rodata run 0x8010C5B0-0x8010C610: the assert pair, alFxParamHdl's 8-entry
 * jump table at 0x8010C5C0, then one constant pool per function -- 173123.4 and
 * 2^32 for alFxParamHdl, 1.0 for _loadOutputBuffer, and 2.0/4.0/1.0 for
 * _doModFunc. 1.0 appears three times in that one run because cc1 pools
 * constants per function rather than per file. The functions that need it are
 * still assembly, so this file emits no rodata.
 */
#include "synthInternals.h"
#include <PR/os_internal.h>
#include <assert.h>

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/alFxPull.s")

/* Param handler. The only parameter this filter takes is its upstream filter;
 * everything else is ignored and the return is always 0. Anything that
 * configures the effect itself goes through alFxParamHdl instead. */
s32 alFxParam(void *filter, s32 paramID, void *param)
{
    ALFilter *f = (ALFilter *)filter;

    switch (paramID) {
        case AL_FILTER_SET_SOURCE:
            f->source = (ALFilter *)param;
            break;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/alFxParamHdl.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/_loadOutputBuffer.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/_loadBuffer.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/_saveBuffer.s")

/* Emit the three-packet sequence that runs one tap's one-pole low-pass filter
 * in place over `count` samples at DMEM address `buff`, and return the packet
 * pointer past them. `first` is the ucode's "reload the filter state" flag, set
 * by whoever last changed the coefficients and cleared here once the ucode has
 * been told to honour it.
 *
 * Note fgain, not fc: the ROM's "lhu 0x2(lp)" is a real s16 field at +0x02 and
 * not a narrowed load of the 32-bit field at +0x00. tools/MATCHING_GUIDE.md
 * claims the opposite for this site; the two spellings are indistinguishable
 * here because _SHIFTL masks to 16 bits either way, but ALLowPass really does
 * carry fc and fgain as two adjacent halfwords and only fgain is a gain. */
Acmd *_filterBuffer(ALLowPass *lp, s32 buff, s32 count, Acmd *p)
{
    Acmd *ptr = p;

    aSetBuffer(ptr++, 0, buff, buff, count << 1);
    aLoadADPCM(ptr++, 32, osVirtualToPhysical(lp->fcvec.fccoef));
    aPoleFilter(ptr++, lp->first, lp->fgain, osVirtualToPhysical(lp->fstate));
    lp->first = 0;

    return ptr;
}

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/_doModFunc.s")
