/* synthesizer.c -- libaudio's synthesis driver: builds one audio frame's worth
 * of RSP command list, services the clients whose events fall inside it, and
 * owns the physical-voice and parameter-message pools. vram
 * 0x801CB310-0x801CB9A8, ten functions.
 *
 * Written as the SDK's own source rather than as recovered C. The object names
 * itself: __nextSampleTime hands the pair ("EX", "synthesizer.c") and line 307
 * to the assert handler at 0x801CA030, which is the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument.
 *
 * WHAT THIS FILE SAYS ABOUT GLOVER'S SDK VERSION. The premise this work started
 * from was that synthesizer.c is a pre-split monolith holding ~twenty alSyn*
 * entry points that 2.0I later broke into one file each. That is NOT what this
 * object is, and the correction is the most useful thing here:
 *
 *   * decompals/ultralib DOES have src/audio/synthesizer.c, and it holds nine
 *     functions -- __nextSampleTime, alSynNew, alAudioFrame, __allocParam,
 *     __freeParam, _collectPVoices, _freePVoice, _timeToSamplesNoRound and
 *     _timeToSamples. This object holds all nine, in that file's own order.
 *   * The twenty syn*.c files (synaddplayer.c, synallocvoice.c, synallocfx.c,
 *     synfreevoice.c, syngetfxref.c, synsetfxparam.c, synremoveplayer.c, ...)
 *     were never in synthesizer.c at all. In this ROM they are the object
 *     ABOVE this one, starting at 0x801CB9B0 -- already separate, already
 *     calling into this file's __allocParam through a global symbol.
 *   * The one real difference is at the end: alSynDelete is still IN this file
 *     here, as a tenth function after __nextSampleTime. By 2.0I it has been
 *     split out into its own syndelete.c. That single split is the dating
 *     signal, and it is a much narrower claim than "the monolith".
 *
 * .rodata run 0x8010C620-0x8010C660, three per-function pools in function
 * order: 1e6/0.5 for _timeToSamplesNoRound, the SAME pair again for
 * _timeToSamples, then the assert pair for __nextSampleTime. The duplicate is
 * direct evidence that cc1 pools constants per function, not per file.
 */
#include "synthInternals.h"
#include <assert.h>

/* Defined below, in the ROM's order; alAudioFrame reaches it from above. The
 * forward declaration is the file's own. It is spelled extern rather than
 * static only because the definition is still a GLOBAL_ASM pragma, which emits
 * a global label. */
extern s32 __nextSampleTime(ALSynth *drvr, ALPlayer **client);

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/alSynNew.s")

/* Build one audio frame's command list. Services every client whose next event
 * falls inside the frame, then walks the output filter over the frame in runs
 * of at most maxOutSamples, prefixing each run with a segment command. Returns
 * the end of the command list and writes its length, in commands, through
 * cmdLen.
 *
 * `ptr` and `out` are cursors over the two buffers the caller owns; `ptr`'s
 * original is still needed at the end for the command count, and both are
 * advanced together by the loop. Keeping `out` rather than advancing the
 * parameter is load-bearing: sched2's tie-break among the equal-priority
 * argument copies is a stable sort on generation order, so the ROM's
 * `addu $s5, $a2, $zero` landing *after* `addu $s4, $s7, $zero` can only come
 * from a copy of the third argument generated after the body's first
 * statements, which combine then folds back into the entry copy. Advancing
 * outBuf itself puts the copy in ABI order and moves six prologue words. */
Acmd *alAudioFrame(Acmd *cmdList, s32 *cmdLen, s16 *outBuf, s32 outLen)
{
    ALSynth  *drvr = &alGlobals->drvr;
    Acmd     *ptr = cmdList;
    s16      *out = outBuf;
    ALPlayer *client;
    s16       dmemOut = 0;
    s32       count;
    ALFilter *f;

    if (drvr->head == NULL) {
        *cmdLen = 0;
        return ptr;
    }

    drvr->curSamples = __nextSampleTime(drvr, &client);
    while (drvr->curSamples - drvr->paramSamples < outLen) {
        drvr->curSamples &= ~0xF;
        client->samplesLeft +=
            _timeToSamplesNoRound(drvr, (*client->handler)(client));
        drvr->curSamples = __nextSampleTime(drvr, &client);
    }
    drvr->curSamples &= ~0xF;

    while (outLen > 0) {
        count = drvr->maxOutSamples;
        if (outLen < count) {
            count = outLen;
        }
        ptr->w0 = 0x07000000;
        ptr->w1 = 0;
        f = drvr->outputFilter;
        (*f->setParam)(f, AL_FILTER_SET_DRAM, out);
        ptr = (*f->handler)(f, &dmemOut, count, drvr->paramSamples, ptr + 1);
        outLen -= count;
        out += count * 2;
        drvr->paramSamples += count;
    }

    *cmdLen = ptr - cmdList;
    _collectPVoices(drvr);
    return ptr;
}

/* Pop the head off the driver's parameter-message free list, or NULL if it is
 * empty. The popped node's `next` is cleared so the caller cannot walk out of
 * its own node. The long spelling is what the ROM has: initialising `param` to
 * the head and testing it afterwards keeps one pseudo and comes out an
 * instruction shorter. */
ALParam *__allocParam(void)
{
    ALSynth *drvr = &alGlobals->drvr;
    ALParam *param = NULL;

    if (drvr->paramList != NULL) {
        param = drvr->paramList;
        drvr->paramList = param->next;
        param->next = NULL;
    }
    return param;
}

/* Push a message back onto that free list. */
void __freeParam(ALParam *param)
{
    ALSynth *drvr = &alGlobals->drvr;

    param->next = drvr->paramList;
    drvr->paramList = param;
}

/* Reclaim every voice that was released during the frame. _freePVoice only
 * moves a voice onto the allocated list; this, called at the end of
 * alAudioFrame, is what actually returns them to the free list, so a voice
 * stays addressable for the whole frame it was freed in. */
void _collectPVoices(ALSynth *drvr)
{
    ALLink *dl;

    while ((dl = drvr->pAllocList.next) != NULL) {
        alUnlink(dl);
        alLink(dl, &drvr->pFreeList);
    }
}

/* Release one physical voice: unlink it from wherever it is and park it on the
 * allocated list for _collectPVoices to sweep up. */
void _freePVoice(ALSynth *drvr, PVoice *pvoice)
{
    alUnlink((ALLink *)pvoice);
    alLink((ALLink *)pvoice, &drvr->pAllocList);
}

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/_timeToSamplesNoRound.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/_timeToSamples.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/__nextSampleTime.s")

/* Shut the driver down. One store, and it is the whole function -- by 2.0I this
 * is a file of its own, syndelete.c. */
void alSynDelete(ALSynth *drvr)
{
    drvr->head = NULL;
}
