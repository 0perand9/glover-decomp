/* synthesizer.c -- libaudio's synthesis driver: builds one audio frame's worth
 * of RSP command list, services the clients whose events fall inside it, and
 * owns the physical-voice and parameter-message pools. vram
 * 0x801CB310-0x801CB9A8, ten functions, all of them C here.
 *
 * Written as the SDK's own source rather than as recovered C. The object names
 * itself: __nextSampleTime hands the pair ("EX", "synthesizer.c") and line 307
 * to the assert handler at 0x801CA030, which is the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument.
 *
 * HOW THIS OBJECT COMPARES TO decompals/ultralib's src/audio/synthesizer.c.
 * That file holds nine functions; this object holds all nine, in that file's
 * order, and one more:
 *
 *   __nextSampleTime, alSynNew, alAudioFrame, __allocParam, __freeParam,
 *   _collectPVoices, _freePVoice, _timeToSamplesNoRound, _timeToSamples
 *
 * Two differences, both followed rather than smoothed over:
 *
 *  1. alSynDelete is a TENTH function at the end of this object. In 2.0I it is
 *     a file of its own, syndelete.c. It is not reached from anywhere inside
 *     this object -- alClose, two objects below at 0x801CB1BC, is its only
 *     caller -- so nothing but its address places it here, and its address is
 *     inside this object's padding-delimited extent.
 *
 *  2. _timeToSamples does not call _timeToSamplesNoRound here. It repeats the
 *     conversion inline and then masks, which is why the .rodata run carries
 *     the 1e6/0.5 pair TWICE. gcc 2.7 does not inline across two ordinary
 *     out-of-line functions at -O2, so this is a difference in the source, not
 *     in the compiler.
 *
 * One thing that is NOT a difference, and is worth recording because it is the
 * sharpest dating evidence in this file: __nextSampleTime's assert is at line
 * 307. ultralib carries an explicit "#line 306" guarded by
 * BUILD_VERSION < VERSION_J whose only purpose is to put that same assert on
 * line 307 for pre-J builds. Our ROM agrees with the pre-J numbering exactly,
 * so this file is line-for-line the same source as ultralib's, at or before
 * 2.0I. That is a much stronger statement than any filename argument, and it
 * is only visible at all because Glover linked the assert-enabled build.
 *
 * .rodata run 0x8010C620-0x8010C660, three per-function pools in function
 * order: 1e6/0.5 for _timeToSamplesNoRound, the SAME pair again for
 * _timeToSamples, then the assert pair for __nextSampleTime. The duplicate is
 * a consequence of difference 2 above, and it is also direct evidence that cc1
 * pools constants per function rather than per file.
 */
#include "synthInternals.h"
#include <assert.h>

#define AL_FX_NONE         0
#define AL_MAX_RSP_SAMPLES 160

#ifndef MIN
#   define MIN(a,b) (((a)<(b))?(a):(b))
#endif

/* Defined at the bottom of the file, in the ROM's order; alAudioFrame reaches
 * it from above. */
static s32 __nextSampleTime(ALSynth *drvr, ALPlayer **client);

/* Build the driver. Allocates everything out of the client's heap, wires the
 * fixed part of the filter graph -- physical voices into the aux bus, aux bus
 * into the main bus, main bus into the save filter -- and pre-builds the
 * free lists.
 *
 * Every allocation size here is the ROM's own alHeapAlloc immediate, and each
 * one pins a struct: 0x1C for ALSave, 0x4C for ALAuxBus, 0x20 for ALMainBus,
 * 0xDC for PVoice and 0x1C for ALParam. AL_MAX_RSP_SAMPLES is the literal 160
 * stored into maxOutSamples. */
void alSynNew(ALSynth *drvr, ALSynConfig *c)
{
    s32       i;
    PVoice   *voice;
    PVoice   *voices;
    ALHeap   *hp = c->heap;
    ALSave   *save;
    ALFilter *feeds;
    ALParam  *updates;
    ALParam  *update;

    drvr->head          = 0;
    drvr->numPVoices    = c->maxPVoices;
    drvr->curSamples    = 0;
    drvr->paramSamples  = 0;
    drvr->outputRate    = c->outputRate;
    drvr->maxOutSamples = AL_MAX_RSP_SAMPLES;
    drvr->dma           = c->dmaproc;

    save = alHeapAlloc(hp, 1, sizeof(ALSave));
    alSaveNew(save);
    drvr->outputFilter = (ALFilter *)save;

    /* One effects bus is all this version supports. */
    drvr->auxBus = alHeapAlloc(hp, 1, sizeof(ALAuxBus));
    drvr->maxAuxBusses = 1;
    feeds = alHeapAlloc(hp, c->maxPVoices, sizeof(ALFilter *));
    alAuxBusNew(drvr->auxBus, feeds, c->maxPVoices);

    drvr->mainBus = alHeapAlloc(hp, 1, sizeof(ALMainBus));
    feeds = alHeapAlloc(hp, c->maxPVoices, sizeof(ALFilter *));
    alMainBusNew(drvr->mainBus, feeds, c->maxPVoices);

    /* With an effect configured the aux bus feeds the effect, which feeds the
     * main bus; without one it feeds the main bus directly. */
    if (c->fxType != AL_FX_NONE)
        alSynAllocFX(drvr, 0, c, hp);
    else
        alMainBusParam(drvr->mainBus, AL_FILTER_ADD_SOURCE, &drvr->auxBus[0]);

    drvr->pFreeList.next = 0;
    drvr->pFreeList.prev = 0;
    drvr->pLameList.next = 0;
    drvr->pLameList.prev = 0;
    drvr->pAllocList.next = 0;
    drvr->pAllocList.prev = 0;

    voices = alHeapAlloc(hp, c->maxPVoices, sizeof(PVoice));
    for (i = 0; i < c->maxPVoices; i++) {
        voice = &voices[i];
        alLink((ALLink *)voice, &drvr->pFreeList);
        voice->vvoice = 0;

        alLoadNew(&voice->decoder, drvr->dma, hp);
        alLoadParam(&voice->decoder, AL_FILTER_SET_SOURCE, 0);

        alResampleNew(&voice->resampler, hp);
        alResampleParam(&voice->resampler, AL_FILTER_SET_SOURCE,
                        &voice->decoder);

        alEnvmixerNew(&voice->envmixer, hp);
        alEnvmixerParam(&voice->envmixer, AL_FILTER_SET_SOURCE,
                        &voice->resampler);

        alAuxBusParam(drvr->auxBus, AL_FILTER_ADD_SOURCE, &voice->envmixer);

        voice->channelKnob = (ALFilter *)&voice->envmixer;
    }

    alSaveParam(save, AL_FILTER_SET_SOURCE, drvr->mainBus);

    /* The parameter-message pool, threaded onto one singly-linked free list. */
    updates = alHeapAlloc(hp, c->maxUpdates, sizeof(ALParam));
    drvr->paramList = 0;
    for (i = 0; i < c->maxUpdates; i++) {
        update = &updates[i];
        update->next = drvr->paramList;
        drvr->paramList = update;
    }

    drvr->heap = hp;
}

/* Build one audio frame's command list. Called once per video frame, and the
 * video interrupt is what the clients use as their clock.
 *
 * First run down the client list and call back everything whose next parameter
 * change falls inside this frame -- those are executed "early", at the head of
 * the frame. paramSamples is the time of that next change and curSamples is the
 * running sample count, so their difference is the time until it happens. Then
 * walk the output filter over the frame in runs of at most maxOutSamples,
 * prefixing each run with a segment command.
 *
 * Declaration order is load-bearing, as it is in alSavePull: the two filter
 * pointers have to be born before the driver pointer and the cursors, or the
 * saved-register quantities come out permuted. */
Acmd *alAudioFrame(Acmd *cmdList, s32 *cmdLen, s16 *outBuf, s32 outLen)
{
    ALPlayer *client;
    ALFilter *output;
    ALSynth  *drvr = &alGlobals->drvr;
    s16       tmp = 0;              /* the DMEM buffer the chain starts in */
    Acmd     *cmdlEnd = cmdList;
    Acmd     *cmdPtr;
    s32       nOut;
    s16      *lOutBuf = outBuf;

    if (drvr->head == 0) {
        *cmdLen = 0;
        return cmdList;             /* nothing to do */
    }

    for (drvr->paramSamples = __nextSampleTime(drvr, &client);
         drvr->paramSamples - drvr->curSamples < outLen;
         drvr->paramSamples = __nextSampleTime(drvr, &client))
    {
        drvr->paramSamples &= ~0xf;
        client->samplesLeft +=
            _timeToSamplesNoRound(drvr, (*client->handler)(client));
    }

    /* Leave paramSamples on a 16-sample boundary whatever happened above, so a
     * handler called from outside this loop is timestamped with an aligned
     * value and gets serviced on the next frame rather than being skipped. */
    drvr->paramSamples &= ~0xf;

    while (outLen > 0) {
        nOut = MIN(drvr->maxOutSamples, outLen);

        cmdPtr = cmdlEnd;
        aSegment(cmdPtr++, 0, 0);
        output = drvr->outputFilter;
        (*output->setParam)(output, AL_FILTER_SET_DRAM, lOutBuf);
        cmdlEnd = (*output->handler)(output, &tmp, nOut, drvr->curSamples,
                                     cmdPtr);

        outLen -= nOut;
        lOutBuf += nOut << 1;       /* stereo */
        drvr->curSamples += nOut;
    }
    *cmdLen = (s32)(cmdlEnd - cmdList);

    _collectPVoices(drvr);          /* reclaim the voices freed this frame */

    return cmdlEnd;
}

/* Pop the head off the driver's parameter-message free list, or NULL if it is
 * empty. The popped node's `next` is cleared so the caller cannot walk out of
 * its own node. The long spelling is what the ROM has: initialising `update`
 * to the head and testing it afterwards keeps one pseudo and comes out an
 * instruction shorter. */
ALParam *__allocParam(void)
{
    ALParam *update = 0;
    ALSynth *drvr = &alGlobals->drvr;

    if (drvr->paramList) {
        update = drvr->paramList;
        drvr->paramList = update->next;
        update->next = 0;
    }
    return update;
}

/* Push a message back onto that free list. */
void __freeParam(ALParam *param)
{
    ALSynth *drvr = &alGlobals->drvr;

    param->next = drvr->paramList;
    drvr->paramList = param;
}

/* Reclaim every voice released during the frame. _freePVoice only parks a
 * voice on the lame list; this, called at the end of alAudioFrame, is what
 * returns them to the free list, so a voice stays addressable for the whole
 * frame in which it was freed. */
void _collectPVoices(ALSynth *drvr)
{
    ALLink *dl;

    while ((dl = drvr->pLameList.next) != 0) {
        alUnlink(dl);
        alLink(dl, &drvr->pFreeList);
    }
}

/* Release one physical voice: move it off the allocated list and onto the lame
 * list for _collectPVoices to sweep up at the end of the frame. */
void _freePVoice(ALSynth *drvr, PVoice *pvoice)
{
    alUnlink((ALLink *)pvoice);
    alLink((ALLink *)pvoice, &drvr->pLameList);
}

/* Microseconds to samples at the driver's output rate. The 0.5 is there to
 * centre the truncation error of the float-to-int cast rather than let it
 * always round down. */
s32 _timeToSamplesNoRound(ALSynth *synth, s32 micros)
{
    f32 tmp = ((f32)micros) * synth->outputRate / 1000000.0 + 0.5;

    return (s32)tmp;
}

/* The same, rounded down to a 16-sample boundary -- the granularity the RSP
 * works in. Spelled out rather than calling the function above; see difference
 * 2 in the header comment. */
s32 _timeToSamples(ALSynth *synth, s32 micros)
{
    f32 tmp = ((f32)micros) * synth->outputRate / 1000000.0 + 0.5;

    return (s32)tmp & ~0xf;
}

/* Find the client whose next event comes soonest, hand it back through
 * `client`, and return the sample time of that event. */
static s32 __nextSampleTime(ALSynth *drvr, ALPlayer **client)
{
    ALMicroTime delta = 0x7FFFFFFF;     /* max delta for an s32 */
    ALPlayer   *cl;

/* The directive must sit INSIDE the body: at file scope cc1 emits a .file for
 * it, which collides with the one asm_processor's stripped copy already
 * occupies ("file table slot 1 is already occupied"). 307 is the immediate of
 * the "addiu $a2, $zero, 0x133" filling the assert call's delay slot. */
#line 307 "synthesizer.c"
    assert(drvr->head);
/* ...and back again, before alSynDelete's .ent re-announces a second file name
 * into the assembler's slot 1. Only __FILE__'s value at the assert above
 * reaches the output; the .file directives themselves contribute no bytes. */
#line 194 "build/src/libaudio/synthesizer.stripped.c"

    *client = 0;

    for (cl = drvr->head; cl != 0; cl = cl->next) {
        if ((cl->samplesLeft - drvr->curSamples) < delta) {
            *client = cl;
            delta = cl->samplesLeft - drvr->curSamples;
        }
    }

    return (*client)->samplesLeft;
}

/* Shut the driver down. One store, and it is the whole function -- by 2.0I
 * this is a file of its own, syndelete.c. */
void alSynDelete(ALSynth *drvr)
{
    drvr->head = 0;
}

/* Not this object's bytes. cc1's constant pool ends at 0x8010C652 and the
 * original linker padded from there to the next object's 16-byte boundary,
 * leaving fourteen zero bytes. They have to be emitted from inside this file's
 * subsegment because that is the only place an .align resolving against the
 * object's own 16-aligned .rodata base can come from -- see save.c and
 * sirawwrite.c, which carry their tails the same way. */
#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/D_8010C654.s")
