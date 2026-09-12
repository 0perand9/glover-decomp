/* resample.c -- libaudio's rate-conversion filter, the stage between the ADPCM
 * decoder and the envelope mixer in every physical voice.
 * vram 0x801CA1D0-0x801CA47C, two functions, both of them C here.
 *
 * BOUNDARIES.
 *
 * Lower seam, 0x801CA1D0: a FLUSH seam, not a pad.  mainbus.c's alMainBusParam
 * ends exactly on the 16-byte line, so there are no zero words to point at and
 * the padding oracle cannot see the cut.  What proves it instead is
 * the registration: alResampleNew, at 0x801C8560 in drvrnew.c, hands 0x801CA1D0
 * and 0x801CA3BC to ONE alFilterNew call as this filter's (handler, setParam)
 * pair together with the type immediate 1 = AL_RESAMPLE.  Neither address can
 * belong to a neighbouring object and both must belong to the same one.
 *
 * Upper seam, 0x801CA47C: a PAD seam.  alResampleParam's last instruction is
 * 0x801CA478, "addiu $sp, $sp, 0x18" -- a FILLED delay slot, not an empty one,
 * so the zero above it is not a slot this object owns.  Exactly ONE zero word
 * follows, at 0x801CA47C, which is precisely what it takes to carry 0x801CA47C
 * up to the 16-byte line at 0x801CA480 where reverb.c's alFxPull begins.
 *
 * WHAT THE ROM PROVED.
 *
 * The object emits no .data or .bss and no strings, so it cannot name itself;
 * the file name is the reference decompilations' (decompals/ultralib,
 * ninjagirl/libreultra), whose audio/resample.c holds exactly this pair of
 * functions in this order.  The function names are fixed by the alFilterNew
 * registration above and the signatures by the ALCmdHandler/ALSetParam
 * typedefs, which the byte-exact env.c/save.c/reverb.c in this tree already
 * use.
 *
 * It DOES own two pieces of .rodata, both of them cc1's own:
 *   0x8010C580  the f64 1.99996 that alResamplePull's ratio clamp compares
 *               against (ldc1 at 0x801CA274), and
 *   0x8010C588  alResampleParam's 9-entry jump table, which is what fixes the
 *               switch's id range at 1..9 with no gaps and tells us which five
 *               of those nine ids have arms of their own.
 * cc1 emits them in that order, each behind its own ".align 3", so the run is
 * ROM 0xD580..0xD5B0 -- the table's last entry is at 0x8010C5AC and the one
 * zero word above it is the align-3 pad closing the run where reverb.c's own
 * .rodata begins at 0x8010C5B0.
 *
 * MAX_RATIO is a DOUBLE, not a float, and the ROM says so twice: the compare at
 * 0x801CA274-0x801CA27C widens f->ratio with a cvt.d.s and does a c.lt.d
 * against the pooled f64, while the assignment two instructions later is a
 * single-precision li.s of 0x3FFFFEB0 -- the f32 nearest 1.99996.  A float
 * literal would have compared in single precision and needed no cvt.d.s.
 *
 * alResampleParam's AL_FILTER_SET_PITCH arm is the one place a type pun is
 * forced.  The caller, alEnvmixerPull at env.c:152, sends the pitch as its own
 * bit pattern cast to void * (that file is byte-exact and spells it with a
 * union local).  The receiver therefore has to put that word back into an f32
 * field, and the ROM does it in ONE instruction: "sw $a2, 0x18($v1)" in the
 * jump's delay slot at 0x801CA444.  Reading the argument back as a float
 * instead -- "f->ratio = *(f32 *)&param" -- takes the argument's address, which
 * homes it to the stack and costs a sw/lwc1/swc1 triple; that spelling builds
 * 52 instructions against the ROM's 48 and scores 4/48.  Storing through the
 * field's address is what the codegen requires.
 *
 * The two views of `filter` are the same idiom alEnvmixerParam needed and for
 * the same reason: `f` coalesces with the incoming $a0 and carries every
 * f->source access, `r` lands in $v1 and carries the rest.  With one view the
 * argument register is clobbered by the switch index and the whole dispatch
 * comes out permuted (26/48).
 */
#include "synthInternals.h"
#include <PR/os_internal.h>

/* The fastest the microcode will resample: two input samples per output one,
 * less one part in 32768. */
#define MAX_RATIO 1.99996

/* Resample one frame.  The upstream filter is asked for however many input
 * samples the current ratio calls for, and the ucode is then told to stretch
 * them into outCount output samples.  At unity pitch the resampler is skipped
 * entirely and the frame is just moved within DMEM.
 *
 * `inp` is a local the upstream filter writes through: it goes in carrying the
 * DMEM address to produce into and comes back unchanged, which is why its
 * address rather than its value is what gets passed. */
Acmd *alResamplePull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset,
                     Acmd *p)
{
    ALResampler *f = (ALResampler *)filter;
    ALFilter    *source = f->filter.source;
    Acmd        *ptr = p;
    s32          incount, ratio;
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

        /* Quantise the ratio to what the ucode can actually represent, so the
         * sample count below is computed from the rate that will really be
         * used rather than from the one that was asked for. */
        f->ratio = (s32)(f->ratio * UNITY_PITCH) / (f32)UNITY_PITCH;

        /* The fractional sample left over from the previous frame is carried
         * forward, so a non-integral ratio does not drift. */
        finCount = f->delta + (f->ratio * outCount);
        incount = (s32)finCount;
        f->delta = finCount - (f32)incount;

        ptr = (*source->handler)(source, &inp, incount, sampleOffset, ptr);

        ratio = (s32)(f->ratio * UNITY_PITCH);
        aSetBuffer(ptr++, 0, inp, *outp, outCount << 1);
        aResample(ptr++, f->first, ratio, osVirtualToPhysical(f->state));

        f->first = 0;
    }

    return ptr;
}

/* Param handler.  Five of the filter parameters mean something here and the
 * other four entries of the jump table, together with everything outside the
 * 1..9 range, are passed straight up to the source filter.  The return is
 * always 0. */
s32 alResampleParam(void *filter, s32 paramID, void *param)
{
    ALResampler *r = (ALResampler *)filter;
    ALFilter    *f = (ALFilter *)filter;

    switch (paramID) {
        case AL_FILTER_SET_SOURCE:
            f->source = (ALFilter *)param;
            break;
        case AL_FILTER_RESET:
            r->delta = 0.0;
            r->first = 1;
            r->motion = AL_STOPPED;
            r->upitch = 0;
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, AL_FILTER_RESET, 0);
            }
            break;
        case AL_FILTER_START:
            r->motion = AL_PLAYING;
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, AL_FILTER_START, 0);
            }
            break;
        case AL_FILTER_SET_PITCH:
            /* The pitch arrives as its own bit pattern in the pointer slot;
             * see the note at the head of the file. */
            *(s32 *)&r->ratio = (s32)param;
            break;
        case AL_FILTER_SET_UNITY_PITCH:
            r->upitch = 1;
            break;
        default:
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
    }
    return 0;
}
