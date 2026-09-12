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

/* The effect's own parameter handler, reached through alFxParam's setParam
 * slot rather than through alFxParam itself.
 *
 * Tap parameters are packed into one id space: id 2 is tap 0's input address
 * and every further group of eight walks one tap along, so the id splits into
 * a tap index and a slot within that tap. The ROM's own arithmetic is
 * "(paramID - 2) / 8" and "(paramID - 2) % 8", and the bgez/addiu pair ahead
 * of the shift is just gcc rounding the signed divide toward zero. `param`
 * always points at an s32.
 *
 * The return is unconditionally 0; the eight slots are the jump table at
 * 0x8010C5C0, which is what fixes the numbering below at 0..7 with no gaps. */
#define FX_INPUT        0
#define FX_OUTPUT       1
#define FX_FBCOEF       2
#define FX_FFCOEF       3
#define FX_GAIN         4
#define FX_CHORUSRATE   5
#define FX_CHORUSDEPTH  6
#define FX_LPFILT       7

/* The chorus modulator runs over [-RANGE, RANGE]. */
#define RANGE 2.0

/* Hundredths of a cent to a log ratio: 120000/ln(2), so a depth given in
 * hundredths of a cent becomes a fraction of the tap's own length. */
#define CONVERT 173123.404906676

s32 alFxParamHdl(void *filter, s32 paramID, void *param)
{
    ALFx *f = (ALFx *)filter;
    s32   p = (paramID - 2) % 8;
    s32   s = (paramID - 2) / 8;
    s32   val = *(s32 *)param;

    switch (p) {
        case FX_INPUT:
            /* Both addresses are DMA endpoints, so they are forced to an
             * 8-byte boundary. */
            f->delay[s].input = (u32)val & 0xFFFFFFF8;
            break;
        case FX_OUTPUT:
            f->delay[s].output = (u32)val & 0xFFFFFFF8;
            break;
        case FX_FFCOEF:
            f->delay[s].ffcoef = (s16)val;
            break;
        case FX_FBCOEF:
            f->delay[s].fbcoef = (s16)val;
            break;
        case FX_GAIN:
            f->delay[s].gain = (s16)val;
            break;
        case FX_CHORUSRATE:
            /* val is in millihertz. One increment per output sample carries
             * the modulator across the whole range twice per cycle. */
            f->delay[s].rsinc = ((((f32)val) / 1000) * RANGE) /
                                alGlobals->drvr.outputRate;
            break;
        case FX_CHORUSDEPTH:
            f->delay[s].rsgain = (((f32)val) / CONVERT) *
                                 (f->delay[s].output - f->delay[s].input);
            break;
        case FX_LPFILT:
            if (f->delay[s].lp) {
                f->delay[s].lp->fc = (s16)val;
                _init_lpfilter(f->delay[s].lp);
            }
            break;
    }
    return 0;
}

/* Load one tap's output into `buff`, resampling it if the tap is chorused.
 *
 * Without a resampler this is a straight read of the delay line at
 * -d->output. With one, the read point is modulated: _doModFunc returns a
 * signed offset in samples, which is turned into a pitch ratio against the
 * tap's own length, quantised to the resampler's 1/32768 resolution, and used
 * to decide how many source samples this frame needs. rsdelta tracks how far
 * the read point has drifted from where it started, and the resampler's own
 * delta carries the fractional sample across frames.
 *
 * ramalign is the number of samples the read has to back up by to reach an
 * 8-byte boundary; those extra samples are loaded and then skipped by starting
 * the resampler's input that far in. */
Acmd *_loadOutputBuffer(ALFx *r, ALDelay *d, s32 buff, s32 incount, Acmd *p)
{
    Acmd *ptr = p;
    s32   ratio, count, rbuff = AL_TEMP_2;
    s16  *out_ptr;
    f32   fincount, fratio, delta;
    s32   ramalign = 0, length;

    if (d->rs) {
        length = d->output - d->input;
        delta = _doModFunc(d, incount);

        /* Turn the sample offset into a pitch ratio and quantise it to what
         * the microcode can actually represent. */
        delta /= length;
        delta = (s32)(delta * UNITY_PITCH);
        delta = delta / UNITY_PITCH;
        fratio = 1.0 - delta;

        fincount = d->rs->delta + (fratio * (f32)incount);
        count = (s32)fincount;
        d->rs->delta = fincount - (f32)count;

        out_ptr = &r->input[-(d->output - d->rsdelta)];
        ramalign = ((s32)out_ptr & 0x7) >> 1;

        ptr = _loadBuffer(r, out_ptr - ramalign, rbuff, count + ramalign, ptr);

        ratio = (s32)(fratio * UNITY_PITCH);
        aSetBuffer(ptr++, 0, rbuff + (ramalign << 1), buff, incount << 1);
        aResample(ptr++, d->rs->first, ratio, osVirtualToPhysical(d->rs->state));

        d->rs->first = 0;
        d->rsdelta += count - incount;
    } else {
        out_ptr = &r->input[-d->output];
        ptr = _loadBuffer(r, out_ptr, buff, incount, ptr);
    }

    return ptr;
}

/* Read `count` samples out of the DRAM delay line at `curr_ptr` into the DMEM
 * buffer `buff`. curr_ptr is forced back inside the line if it has run below
 * the base, and a read that would run off the end is split in two and wrapped.
 * The trailing aSetBuffer restores the count for whatever comes next. */
Acmd *_loadBuffer(ALFx *r, s16 *curr_ptr, s32 buff, s32 count, Acmd *p)
{
    Acmd *ptr = p;
    s32   after_end, before_end;
    s16  *updated_ptr, *delay_end;

    delay_end = &r->base[r->length];

    if (curr_ptr < r->base)
        curr_ptr += r->length;
    updated_ptr = curr_ptr + count;

    if (updated_ptr > delay_end) {
        after_end = updated_ptr - delay_end;
        before_end = delay_end - curr_ptr;

        aSetBuffer(ptr++, 0, buff, 0, before_end << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(curr_ptr));
        aSetBuffer(ptr++, 0, buff + (before_end << 1), 0, after_end << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(r->base));
    } else {
        aSetBuffer(ptr++, 0, buff, 0, count << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(curr_ptr));
    }

    aSetBuffer(ptr++, 0, 0, 0, count << 1);

    return ptr;
}

/* The mirror image: write `count` samples from DMEM back into the delay line,
 * wrapping the same way. Note the trailing aSetBuffer is inside the wrapping
 * arm here, not after the if -- that asymmetry with _loadBuffer above is the
 * ROM's, and it is what the two functions' identical 92-instruction lengths
 * come out of. */
Acmd *_saveBuffer(ALFx *r, s16 *curr_ptr, s32 buff, s32 count, Acmd *p)
{
    Acmd *ptr = p;
    s32   after_end, before_end;
    s16  *updated_ptr, *delay_end;

    delay_end = &r->base[r->length];

    if (curr_ptr < r->base)
        curr_ptr += r->length;
    updated_ptr = curr_ptr + count;

    if (updated_ptr > delay_end) {
        after_end = updated_ptr - delay_end;
        before_end = delay_end - curr_ptr;

        aSetBuffer(ptr++, 0, 0, buff, before_end << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(curr_ptr));
        aSetBuffer(ptr++, 0, 0, buff + (before_end << 1), after_end << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(r->base));
        aSetBuffer(ptr++, 0, 0, 0, count << 1);
    } else {
        aSetBuffer(ptr++, 0, 0, buff, count << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(curr_ptr));
    }

    return ptr;
}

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

/* Advance one tap's chorus modulator by `count` samples and return how far
 * back the read pointer should be pulled, in samples.
 *
 * rsval carries a bipolar sawtooth that wraps once it passes +RANGE; folding
 * its sign turns that into a triangle over [0, RANGE], and taking off half the
 * range recentres it on zero. rsgain is the depth, in samples, so the result
 * is already in the units _loadOutputBuffer wants.
 *
 * The two stores to rsval are the two arms of the wrap's conditional
 * expression; cc1 puts one of them in each of the following branches' delay
 * slots, which is why the ROM stores the field twice. */
f32 _doModFunc(ALDelay *d, s32 count)
{
    f32 val;

    d->rsval += d->rsinc * count;
    d->rsval = (d->rsval > RANGE) ? d->rsval - (RANGE * 2) : d->rsval;

    val = d->rsval;
    val = (val < 0) ? -val : val;
    val -= RANGE / 2;

    return d->rsgain * val;
}
