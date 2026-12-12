/* env_onefile_842of842.c -- env.c with its tail put back.
 *
 * THIS IS THE HEADLINE RESULT. 842/842 words over 0x801C9300-0x801CA028 and
 * 0x100/0x100 bytes of .rodata over 0x8010C480-0x8010C580, in ONE translation
 * unit, seven functions:
 *
 *     alEnvmixerPull  alEnvmixerParam  _pullSubFrame  _frexpf
 *     _ldexpf         _getRate         _getVol
 *
 * i.e. exactly 2.0I's env.c, in exactly 2.0I's order, with nothing split out.
 * The "_getRate and _getVol are not in env.c" finding in notes/history/LIBAUDIO.md is
 * wrong, and so is the rodata-alignment argument behind it: env.c's own pool
 * at 0x8010C4D8 is three doubles, 0x18 bytes, and 0x8010C4D8 + 0x18 is
 * 0x8010C4F0 exactly. The log2 table starting on a 16-byte line is arithmetic,
 * not a section start.
 *
 * WHAT CHANGED against the committed lib/libultra/src/libaudio/env.c:
 *   1. `static f64 _frexpf` becomes `__inline__ f64 _frexpf`.
 *   2. `__inline__ f64 _ldexpf`, `_getRate` and `_getVol` are appended, in
 *      that order.
 * Nothing above _frexpf is touched, so the five assert line numbers the
 * dating argument rests on are unchanged.
 *
 * WHY `__inline__` AND NOT `static`. gcc 2.7 emits an out-of-line copy of a
 * non-static inline function, in source position, AND inlines every call to
 * it. That is precisely what the ROM has: bodies at 0x801C9C20 and 0x801C9D00
 * that no `jal` anywhere in the ROM reaches, while _getRate's one _frexpf call
 * and three _ldexpf calls appear inline -- the frexp loops open-coded with
 * `ex` in memory at 0x40($sp) because the inlined call took its address, and
 * the three _ldexpf calls constant-folded into the pooled 2^30, 16.0 and 2^30.
 * Measured exclusions: cc1-sn0001 at -O2 does not inline an ordinary static
 * (a static helper called once still gets a `jal`), and `static __inline__`
 * inlines but emits no out-of-line body, which loses 0x801C9D00's nine words.
 *
 * ONE TOOL CHANGE IS NEEDED: notes/history/patches/fixup_asm-mulmul-label.patch, two lines, so
 * that pass 1b's multiply->multiply nop crosses a label. Without it the object
 * is one word short at 0x801C9F40 and reads 784/841.
 *
 * This file is a candidate, not a merge: dropping it in means retiring the
 * planned cents2ratio.c object and the 0x801C9D00 split in glover.yaml, which
 * is the coordinator's call. notes/history/nearmiss/cents2ratio_202of202_REJECTED_BOUNDARY.c is the same three functions
 * carved as a separate object if the split is kept; it also reaches 202/202,
 * at the cost of a second copy of _frexpf.
 *
 * Verify with:  bash the two patches plus "make verify" -- run end to end, byte-identical
 * (that wrapper exists because the two #line switch-backs below name
 * build/lib/libultra/src/libaudio/env.stripped.c, which is right for the real build but
 * makes gas refuse a scratch compile -- "file table slot 1 is already
 * occupied". It rewrites them to whatever it is compiling, then runs
 * whole.sh at 0x801C9300 and rod.sh at 0x8010C480. The .rodata comparison
 * shows 17 words differing: those are alEnvmixerPull's jump table, which
 * still holds section-relative offsets before linking.)
 *
 * The original env.c header follows.
 */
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
 * NO DIFFERENCE FROM 2.0I IN CONTENT OR ORDER. Seven functions --
 * alEnvmixerPull, alEnvmixerParam, _pullSubFrame, _frexpf, _ldexpf, _getRate,
 * _getVol -- exactly 2.0I's set, in exactly 2.0I's order. The two helpers are
 * declared `__inline__` rather than plain static, which is what puts an
 * out-of-line body at 0x801C9C20 and 0x801C9D00 with no `jal` anywhere in the
 * ROM reaching either, while _getRate's calls to them are inlined.
 *
 * .rodata run 0x8010C480-0x8010C580, 0x100 bytes, and this object owns all of
 * it: the assert pair, alEnvmixerPull's 17-entry jump table at 0x8010C490,
 * _frexpf's 1.0/0.5/0.5 pool at 0x8010C4D8, _getRate's log2 table at
 * 0x8010C4F0 and its ten pooled doubles. The table having exactly seventeen
 * live entries is what fixes the AL_FILTER_* numbering at 0..16 with no gaps.
 * 0x8010C4D8 + 0x18 = 0x8010C4F0, which is why the log2 table looks like it
 * starts a 16-aligned section when it only continues this one.
 *
 * Function-by-function extents:
 *     0x801C9300  alEnvmixerPull   339 words
 *     0x801C984C  alEnvmixerParam   53 words
 *     0x801C9920  _pullSubFrame    192 words
 *     0x801C9C20  _frexpf          56 words, no callers
 *     0x801C9D00  _ldexpf           9 words, no callers
 *     0x801C9D24  _getRate        160 words
 *     0x801C9FA4  _getVol          33 words
 *     0x801CA028  8 bytes of pad up to __assert on the next 16-byte line
 */
#include "synthInternals.h"
#include <PR/os_internal.h>
#include <assert.h>

/* The equal-power pan table: 128 s16 entries, indexed by pan for the left
 * channel and by 127-pan for the right. This object's .data, vram
 * 0x801F45B0-0x801F46B0, exactly 0x100 bytes ending on reverb.c's 16-byte
 * line; the only three references in the ROM are at 0x801C9354, 0x801C9A40
 * and 0x801C9AAC, all inside this file. The values are the ROM's. */
#define EQPOWER_LENGTH     128
#define AL_MAX_RSP_SAMPLES 160
#define AL_RESAMPLER_OUT   0
static s16 eqpower[EQPOWER_LENGTH] = {
    32767, 32764, 32757, 32744, 32727, 32704, 32677, 32644,
    32607, 32564, 32517, 32464, 32407, 32344, 32277, 32205,
    32127, 32045, 31958, 31866, 31770, 31668, 31561, 31450,
    31334, 31213, 31087, 30957, 30822, 30682, 30537, 30388,
    30234, 30075, 29912, 29744, 29572, 29395, 29214, 29028,
    28838, 28643, 28444, 28241, 28033, 27821, 27605, 27385,
    27160, 26931, 26698, 26461, 26220, 25975, 25726, 25473,
    25216, 24956, 24691, 24423, 24151, 23875, 23596, 23313,
    23026, 22736, 22442, 22145, 21845, 21541, 21234, 20924,
    20610, 20294, 19974, 19651, 19325, 18997, 18665, 18331,
    17993, 17653, 17310, 16965, 16617, 16266, 15913, 15558,
    15200, 14840, 14477, 14113, 13746, 13377, 13006, 12633,
    12258, 11881, 11503, 11122, 10740, 10357,  9971,  9584,
     9196,  8806,  8415,  8023,  7630,  7235,  6839,  6442,
     6044,  5646,  5246,  4845,  4444,  4042,  3640,  3237,
     2833,  2429,  2025,  1620,  1216,   810,   405,     0
};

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
#line 63 "build/lib/libultra/src/libaudio/env.stripped.c"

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
#line 270 "build/lib/libultra/src/libaudio/env.stripped.c"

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
__inline__ f64 _frexpf(f64 value, s32 *eptr)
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

#define NBITS     3
#define NPOS      (1 << NBITS)
#define NFRACBITS 30

/* ln 2, to double precision. */
#define M_LN2     0.69314718055994530942

__inline__ f64 _ldexpf(f64 in, s32 ex)
{
    if (ex)
        in *= (f64)(1 << ex);

    return in;
}

s16 _getRate(f64 vol, f64 tgt, s32 count, u16 *ratel)
{
    f64 invn;
    s16 ratem;

    invn = 1.0 / count;

    if (count == 0) {
        if (vol <= tgt) {
            *ratel = 0xFFFF;
            return 0x7FFF;
        }
        *ratel = 0;
        return 0;
    }

    if (tgt < 1.0)
        tgt = 1.0;
    if (vol <= 0.0)
        vol = 1.0;

    {
        f64 logtbl[NPOS] = {
            -0.912537, -0.752072, -0.607683, -0.476438,
            -0.356144, -0.245112, -0.142019, -0.045804,
        };
        f64 mant;
        f64 eps;
        f64 rate;
        s32 ex;
        s32 indx;
        s32 i_invn;

        i_invn = _ldexpf(invn, NFRACBITS);

        mant = _frexpf(tgt / vol, &ex);
        indx = _ldexpf(mant, NBITS + 1);

        eps = (logtbl[indx - NPOS] + ex) * M_LN2 /
              _ldexpf(1.0, NFRACBITS);

        rate = 1.0;
        eps += 1.0;
        while (i_invn) {
            if (i_invn & 1)
                rate *= eps;
            i_invn >>= 1;
            eps *= eps;
        }

        rate *= rate;
        rate *= rate;
        rate *= rate;

        ratem = rate;
        *ratel = (s32)((rate - (f32)ratem) * 65535.0);
    }

    return ratem;
}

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
