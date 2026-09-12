/* env.c -- libaudio's envelope mixer, the per-voice pan/volume stage of the
 * synthesis graph. vram 0x801C9300-0x801C9D00, four functions.
 *
 * Written as the SDK's own source rather than as recovered C. The object names
 * itself: alEnvmixerPull and _pullSubFrame both hand the pair ("EX", "env.c")
 * and a line number to the assert handler at 0x801CA030, which is the IRIX
 * assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. The
 * names, signatures and ALEnvMixer layout are the SDK's, cross-checked against
 * decompals/ultralib (SDK 2.0I-2.0L), whose src/audio/env.c carries this exact
 * filename.
 *
 * TWO DIFFERENCES FROM 2.0I, both recorded rather than smoothed over:
 *
 *  1. 2.0I's env.c holds seven functions -- alEnvmixerPull, alEnvmixerParam,
 *     _pullSubFrame, _getRate, _getVol, _frexpf and _ldexpf. This object holds
 *     four. _getRate is not missing: it is at 0x801C9D24, in the object ABOVE
 *     this one, and _pullSubFrame calls across the object boundary to reach it.
 *     The boundary is not a guess -- that function's constants are a log2 table
 *     starting at 0x8010C4F0, which is 16-aligned where every rodata section
 *     start in this region is, while this object's own pool at 0x8010C4D8 is
 *     only 8-aligned and so cannot begin a section. So in Glover's SDK the rate
 *     and volume helpers had not yet been folded into env.c.
 *
 *  2. _frexpf survives here with no caller anywhere in the ROM -- its only user
 *     would have been _getRate/_getVol, which now live elsewhere. gcc 2.7 emits
 *     an unreferenced static, so this is exactly what the source below produces.
 *
 * .rodata run 0x8010C480-0x8010C4F0, and this object owns it: the assert pair
 * and alEnvmixerPull's 17-entry jump table at 0x8010C490 both come from the
 * source below, and _frexpf's 1.0/0.5/0.5 pool rides in on its pragma. The
 * table having exactly seventeen live entries is what fixes the AL_FILTER_*
 * numbering at 0..16 with no gaps.
 */
#include "synthInternals.h"
#include <PR/os_internal.h>
#include <assert.h>

/* The equal-power pan table: 128 s16 entries, indexed by pan for the left
 * channel and by 127-pan for the right. It is this object's own private table
 * -- the only three references in the ROM are at 0x801C9354, 0x801C9A40 and
 * 0x801C9AAC, all inside this file -- but it still lives in the uncarved data
 * segment, so it is reached as an extern until that region is carved. */
#define EQPOWER_LENGTH     128
#define AL_MAX_RSP_SAMPLES 160
#define AL_RESAMPLER_OUT   0
extern s16 eqpower[];

/* Defined below, in the ROM's order; alEnvmixerPull reaches it from above. The
 * declaration is kept on one line deliberately: tools/asm_processor.py decides
 * each function's position in the object from the first top-level line that
 * looks like its declarator, and it only recognises a prototype by the
 * semicolon at the end of that line. Wrapped, this prototype would be taken for
 * the definition and the function would be emitted here instead of at its own
 * address. */
static Acmd *_pullSubFrame(void *filter, s16 *inp, s16 *outp, s32 outCount, s32 sampleOffset, Acmd *p);

/* Build this voice's share of the frame's command list.
 *
 * The envelope is driven by a queue of parameter messages, each stamped with
 * the sample offset it takes effect at. This walks that queue, emits a
 * sub-frame of audio up to each message's offset, applies the message, and
 * repeats; whatever is left of the frame is emitted as one last sub-frame.
 *
 * `outp` is accepted for the filter-handler signature and not used: the
 * envelope mixer always reads the resampler's output at DMEM 0 and writes the
 * four bus buffers, so both cursors it hands to _pullSubFrame are its own.
 *
 * The two asserts bracket each message's offset against the frame. Both are
 * really there -- Glover linked the assert-enabled build -- and their line
 * numbers, 104 and 105, are exactly the numbers ultralib's own version
 * arranges for a pre-2.0J build with an explicit "#line 103". */
Acmd *alEnvmixerPull(void *filter, s16 *outp, s32 outCount, s32 sampleOffset,
                     Acmd *p)
{
    Acmd       *ptr = p;
    ALEnvMixer *e = (ALEnvMixer *)filter;
    s16         inp;
    s32         lastOffset;
    s32         thisOffset = sampleOffset;
    s32         samples;
    s16         loutp = 0;
    s32         fVol;
    ALParam    *thisParam;

    /* The input is always the resampler's output buffer. */
    inp = AL_RESAMPLER_OUT;

    while (e->ctrlList != 0) {
        lastOffset = thisOffset;
        thisOffset = e->ctrlList->delta;
        samples = thisOffset - lastOffset;
        if (samples > outCount)
            break;

/* The directive must sit INSIDE the body: at file scope cc1 emits a .file for
 * it, which collides with the one asm_processor's stripped copy already
 * occupies ("file table slot 1 is already occupied"). 104 and 105 are the
 * immediates of the two "addiu $a2, $zero" filling these calls' delay slots. */
#line 104 "env.c"
        assert(samples >= 0);
        assert(samples <= AL_MAX_RSP_SAMPLES);
/* ...and back, before the next function's .ent re-announces a second file name
 * into the assembler's slot 1. */
#line 63 "build/src/libaudio/env.stripped.c"

        switch (e->ctrlList->type) {
          case AL_FILTER_START_VOICE_ALT:
              {
                  ALStartParamAlt *param = (ALStartParamAlt *)e->ctrlList;
                  ALFilter *f = (ALFilter *)e;
                  s32 tmp;

                  if (param->unity) {
                      (*e->filter.setParam)(&e->filter,
                                            AL_FILTER_SET_UNITY_PITCH, 0);
                  }

                  (*e->filter.setParam)(&e->filter, AL_FILTER_SET_WAVETABLE,
                                        param->wave);
                  (*e->filter.setParam)(&e->filter, AL_FILTER_START, 0);

                  e->first = 1;
                  e->delta = 0;
                  e->segEnd = param->samples;

                  /* Squaring maps the linear control to something closer to
                   * loudness. */
                  tmp = ((s32)param->volume * (s32)param->volume) >> 15;
                  e->volume = (s16)tmp;
                  e->pan = param->pan;
                  e->dryamt = eqpower[param->fxMix];
                  e->wetamt = eqpower[EQPOWER_LENGTH - param->fxMix - 1];

                  if (param->samples) {
                      e->cvolL = 1;
                      e->cvolR = 1;
                  } else {
                      /* No attack segment: go straight to the target. */
                      e->cvolL = (e->volume * eqpower[e->pan]) >> 15;
                      e->cvolR = (e->volume *
                                  eqpower[EQPOWER_LENGTH - e->pan - 1]) >> 15;
                  }

                  if (f->source) {
                      union { f32 f; s32 i; } data;

                      data.f = param->pitch;
                      (*f->source->setParam)(f->source, AL_FILTER_SET_PITCH,
                                            (void *)data.i);
                  }
              }
              break;

          case AL_FILTER_SET_FXAMT:
          case AL_FILTER_SET_PAN:
          case AL_FILTER_SET_VOLUME:
              ptr = _pullSubFrame(e, &inp, &loutp, samples, sampleOffset, ptr);

              if (e->delta >= e->segEnd) {
                  /* The ramp has finished; recompute the target in case
                   * segEnd was zero, and clamp delta so it cannot run away. */
                  e->ltgt = (e->volume * eqpower[e->pan]) >> 15;
                  e->rtgt = (e->volume *
                             eqpower[EQPOWER_LENGTH - e->pan - 1]) >> 15;
                  e->delta = e->segEnd;
                  e->cvolL = e->ltgt;
                  e->cvolR = e->rtgt;
              } else {
                  /* Mid-ramp: estimate where the ucode has got to. */
                  e->cvolL = _getVol(e->cvolL, e->delta, e->lratm, e->lratl);
                  e->cvolR = _getVol(e->cvolR, e->delta, e->rratm, e->rratl);
              }

              /* Zero is a trap: an envelope started there can never leave. */
              if (e->cvolL == 0) e->cvolL = 1;
              if (e->cvolR == 0) e->cvolR = 1;

              if (e->ctrlList->type == AL_FILTER_SET_PAN)
                  e->pan = (s16)e->ctrlList->data.i;

              if (e->ctrlList->type == AL_FILTER_SET_VOLUME) {
                  e->delta = 0;
                  fVol = e->ctrlList->data.i;
                  fVol = (fVol * fVol) >> 15;
                  e->volume = (s16)fVol;
                  e->segEnd = e->ctrlList->moredata.i;
              }

              if (e->ctrlList->type == AL_FILTER_SET_FXAMT) {
                  e->dryamt = eqpower[e->ctrlList->data.i];
                  e->wetamt = eqpower[EQPOWER_LENGTH - e->ctrlList->data.i - 1];
              }

              e->first = 1;
              break;

          case AL_FILTER_START_VOICE:
              {
                  /* The voice was stopped, so there is nothing to pull -- just
                   * hand the wavetable down and start. */
                  ALStartParam *sp = (ALStartParam *)e->ctrlList;

                  if (sp->unity) {
                      (*e->filter.setParam)(&e->filter,
                                            AL_FILTER_SET_UNITY_PITCH, 0);
                  }

                  (*e->filter.setParam)(&e->filter, AL_FILTER_SET_WAVETABLE,
                                        sp->wave);
                  (*e->filter.setParam)(&e->filter, AL_FILTER_START, 0);
              }
              break;

          case AL_FILTER_STOP_VOICE:
              ptr = _pullSubFrame(e, &inp, &loutp, samples, sampleOffset, ptr);
              (*e->filter.setParam)(&e->filter, AL_FILTER_RESET, 0);
              break;

          case AL_FILTER_FREE_VOICE:
              {
                  ALSynth *drvr = &alGlobals->drvr;
                  ALFreeParam *param = (ALFreeParam *)e->ctrlList;

                  param->pvoice->offset = 0;
                  _freePVoice(drvr, param->pvoice);
              }
              break;

          default:
              /* Everything else is pulled up to and then passed downstream. */
              ptr = _pullSubFrame(e, &inp, &loutp, samples, sampleOffset, ptr);
              (*e->filter.setParam)(&e->filter, e->ctrlList->type,
                                    (void *)e->ctrlList->data.i);
              break;
        }
        loutp += (samples << 1);
        outCount -= samples;

        /* Return the message to the driver's free list. */
        thisParam = e->ctrlList;
        e->ctrlList = e->ctrlList->next;
        if (e->ctrlList == 0)
            e->ctrlTail = 0;

        __freeParam(thisParam);
    }

    ptr = _pullSubFrame(e, &inp, &loutp, outCount, sampleOffset, ptr);

    /* Keep delta from running past the segment and overflowing. */
    if (e->delta > e->segEnd)
        e->delta = e->segEnd;

    return ptr;
}

/* Param handler. AL_FILTER_SET_SOURCE rebinds the upstream filter;
 * AL_FILTER_ADD_UPDATE appends a parameter message to the pending list;
 * AL_FILTER_RESET and AL_FILTER_START latch state and then also pass the
 * request upstream, as does every unrecognised paramID.
 *
 * The two views of the same pointer are load-bearing, not cosmetic: `filter`
 * reaches this object both as an ALFilter -- the generic header every filter
 * in the graph shares -- and as the concrete ALEnvMixer. cse canonicalises
 * every reference along the dispatch path onto `f`, so `e` keeps its own
 * pseudo at exactly one site: the `e->ctrlTail = param` after the if/else
 * merge label, which cse's path from the entry block cannot reach. `f`
 * coalesces with the incoming $a0 and `e` lands in $v1, and its entry copy is
 * what reorg drops into the first dispatch branch's delay slot -- the ROM's
 * `addu $v1, $a0, $zero` plus `sw $a2, 0x40($v1)`. Written with one view the
 * function is exactly one instruction shorter. */
s32 alEnvmixerParam(void *filter, s32 paramID, void *param)
{
    ALEnvMixer *e = (ALEnvMixer *)filter;
    ALFilter   *f = (ALFilter *)filter;

    switch (paramID) {
        case AL_FILTER_SET_SOURCE:
            f->source = (ALFilter *)param;
            break;
        case AL_FILTER_ADD_UPDATE:
            if (e->ctrlTail != NULL) {
                e->ctrlTail->next = (ALParam *)param;
            } else {
                e->ctrlList = (ALParam *)param;
            }
            e->ctrlTail = (ALParam *)param;
            break;
        case AL_FILTER_RESET:
            e->first = 1;
            e->motion = AL_STOPPED;
            e->volume = 1;
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
        case AL_FILTER_START:
            e->motion = AL_PLAYING;
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
        default:
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
    }
    return 0;
}

/* Emit one contiguous run of envelope-mixed samples. alEnvmixerPull splits the
 * frame at every queued parameter change and calls this for each piece.
 *
 * `inp` and `outp` are cursors the caller owns: *inp is the DMEM address the
 * upstream filter should write to, and it is advanced here by the byte count
 * consumed; *outp is the DMEM offset added to each of the four output busses.
 *
 * The first sub-frame of a segment recomputes the left/right targets and the
 * per-sample ramp rates and emits the full five-command volume setup; later
 * sub-frames just continue the envelope the ucode is already running. */
static Acmd *_pullSubFrame(void *filter, s16 *inp, s16 *outp, s32 outCount,
                           s32 sampleOffset, Acmd *p)
{
    Acmd       *ptr = p;
    ALEnvMixer *e = (ALEnvMixer *)filter;
    ALFilter   *source = e->filter.source;

    if (e->motion != AL_PLAYING || !outCount)
        return ptr;

/* The directive must sit INSIDE the body; see alEnvmixerPull above for why.
 * 367 is the immediate of the "addiu $a2, $zero, 0x16F" filling this assert
 * call's delay slot. */
#line 367 "env.c"
    assert(source);
#line 270 "build/src/libaudio/env.stripped.c"

    ptr = (*source->handler)(source, inp, outCount, sampleOffset, p);

    aSetBuffer(ptr++, A_MAIN, *inp, AL_MAIN_L_OUT + *outp, outCount << 1);
    aSetBuffer(ptr++, A_AUX, AL_MAIN_R_OUT + *outp, AL_AUX_L_OUT + *outp,
               AL_AUX_R_OUT + *outp);

    if (e->first) {
        e->first = 0;

        e->ltgt = (e->volume * eqpower[e->pan]) >> 15;
        e->lratm = _getRate((f64)e->cvolL, (f64)e->ltgt, e->segEnd, &e->lratl);

        e->rtgt = (e->volume * eqpower[EQPOWER_LENGTH - e->pan - 1]) >> 15;
        e->rratm = _getRate((f64)e->cvolR, (f64)e->rtgt, e->segEnd, &e->rratl);

        aSetVolume(ptr++, A_LEFT | A_VOL, e->cvolL, 0, 0);
        aSetVolume(ptr++, A_RIGHT | A_VOL, e->cvolR, 0, 0);
        aSetVolume(ptr++, A_LEFT | A_RATE, e->ltgt, e->lratm, e->lratl);
        aSetVolume(ptr++, A_RIGHT | A_RATE, e->rtgt, e->rratm, e->rratl);
        aSetVolume(ptr++, A_AUX, e->dryamt, 0, e->wetamt);
        aEnvMixer(ptr++, A_INIT | A_AUX, osVirtualToPhysical(e->state));
    } else {
        aEnvMixer(ptr++, A_CONTINUE | A_AUX, osVirtualToPhysical(e->state));
    }

    *inp += (outCount << 1);
    e->delta += outCount;

    return ptr;
}

/* Split a double into a mantissa in [0.5, 1.0) and a power of two, the way
 * frexp() does, but by repeated scaling rather than by picking the exponent
 * field apart.  *eptr receives the exponent and the mantissa is returned with
 * the sign of the input.
 *
 * Nothing in the ROM calls this: the two functions that would have -- _getRate
 * and _getVol -- are separate objects here (see the file header), so all that
 * survives is the unreferenced static gcc 2.7 emits anyway.  The three pool
 * entries at 0x8010C4D8 are its 1.0 and its two 0.5s; cc1 pools per use, which
 * is why 0.5 appears twice. */
static f64 _frexpf(f64 value, s32 *eptr)
{
    f64 absvalue;

    *eptr = 0;
    if (value == 0.0) /* nothing to do for zero */
        return value;

    absvalue = (value > 0.0) ? value : -value;

    for (; absvalue >= 1.0; absvalue *= 0.5)
        ++*eptr;
    for (; absvalue < 0.5; absvalue += absvalue)
        --*eptr;

    return value > 0.0 ? absvalue : -absvalue;
}
