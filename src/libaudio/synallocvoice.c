/* synallocvoice.c -- alSynAllocVoice and its allocator, vram
 * 0x801CBA00-0x801CBBDC. Two functions, both matching.
 *
 * Boundaries. Neither seam is padded. The word above 0x801CBA00 is
 * 0x27BD0020, the FILLED branch delay slot of alSynAddPlayer's "jr $ra", and
 * the word above 0x801CBBE0 is the same instruction closing _allocatePVoice,
 * so both runs end exactly on a 16-byte line with zero pad words between them
 * and their neighbours: FLUSH/SLOT below, FLUSH/SLOT above. What decides the
 * split is not padding but what the two neighbours are -- alSynAddPlayer below
 * touches nothing but osSetIntMask, and alSynStopVoice above is one of the six
 * one-message setters -- together with the reference decompilations' one file
 * per entry point.
 *
 * The interior seam is not a bet at all. _allocatePVoice starts at 0x801CBB28,
 * which is 8 mod 16, so it cannot be the head of an object: the two functions
 * are certainly one translation unit, and alSynAllocVoice's "jal 0x801CBB28"
 * at 0x801CBA48 is the only call to it in the ROM.
 *
 * What the ROM proved here, beyond the control flow:
 *
 *  - The request struct. Three fields, read by alSynAllocVoice's prologue and
 *    nowhere else: "lhu 0x0" at 0x801CBA14 with a sign-extending "lh 0x0" at
 *    0x801CBA44 on the same field (s16 priority), "lhu 0x2" at 0x801CBA30
 *    (s16 fxBus) and "lbu 0x4" at 0x801CBA24 (u8 unityPitch). Nothing in the
 *    ROM allocates one or steps an array of them, so its size is open.
 *
 *  - alSynAllocVoice returns a flag, not a voice: "sltu $v0, $zero, $v0" at
 *    0x801CBB0C turns the allocated PVoice pointer into 0 or 1.
 *
 *  - The six field stores in the prologue are in SOURCE order, not in offset
 *    order, and the order is tight. The order below is 74/74; moving the
 *    stores into ascending-offset order is 58/74, and four single-swap
 *    permutations of it score 70, 71, 72 and 58 -- every one of them the right
 *    LENGTH, so this is scheduling, not a different amount of work.
 *
 *  - The channel knob has to be read once into a local. Spelling both calls as
 *    (*pvoice->channelKnob->setParam)(pvoice->channelKnob, ...) builds 71
 *    instructions against the ROM's 74 and scores 2/74: gcc 2.7 reloads the
 *    pointer inside the branch instead of keeping it in $s1 across both calls,
 *    and $s1 is loaded at 0x801CBA5C before the "stolen" test, above the
 *    branch that is the only place it is used.
 *
 *  - The ramp-down message's length is read BACK out of the voice rather than
 *    folded. pvoice->offset is stored as 512 at 0x801CBA6C and reloaded at
 *    0x801CBA94 to compute 512-64; writing the constant directly is 72
 *    instructions and 31/74.
 *
 *  - The ramp-down message does not clear its own next pointer and does not
 *    check the allocation, while the stop message does both. Adding
 *    "update->next = 0" to the first one builds 75 instructions against 74.
 *    It is safe because __allocParam already zeroes next before returning.
 *
 *  - In _allocatePVoice the lame-list and free-list arms are byte-identical
 *    and the ROM shares one copy at 0x801CBB58, reached by "bnez $s0" from the
 *    first test. That is gcc 2.7 cross-jumping two identical blocks: writing
 *    the two arms as one short-circuited condition also gives 46/46, so the
 *    ROM cannot tell the two spellings apart. The if/else-if is kept because
 *    it is the only form in which the two lists can carry different comments.
 *
 *  - The stealing loop really does lower its own bar as it goes. The reload
 *    "lhu $a2, 0x16($v0)" at 0x801CBBB8 writes the candidate's priority back
 *    over the s16 parameter, and each iteration sign-extends it again with the
 *    sll/sra pair at 0x801CBB8C. Dropping that reload builds 44 instructions
 *    against 46 and scores 21/46.
 */
#include "synthInternals.h"

s32 _allocatePVoice(ALSynth *drvr, PVoice **pvoice, s16 priority);

s32 alSynAllocVoice(ALSynth *drvr, ALVoice *voice, ALVoiceConfig *vc)
{
    PVoice   *pvoice = 0;
    ALFilter *f;
    ALParam  *update;
    s32       stolen;

    voice->priority = vc->priority;
    voice->unity    = vc->unityPitch;
    voice->table    = 0;
    voice->fxMix    = vc->fxBus;
    voice->state    = AL_STOPPED;
    voice->pvoice   = 0;

    stolen = _allocatePVoice(drvr, &pvoice, vc->priority);

    if (pvoice) {
        f = pvoice->channelKnob;

        if (stolen) {
            /* The voice we took is still sounding. Give it half a frame to
             * fade out, and cut the note it belonged to loose first so that
             * nothing else can drive it while it does. */
            pvoice->offset = 512;
            pvoice->vvoice->pvoice = 0;

            update = __allocParam();
            update->delta      = drvr->paramSamples;
            update->type       = AL_FILTER_SET_VOLUME;
            update->data.i     = 0;
            update->moredata.i = pvoice->offset - 64;
            (*f->setParam)(f, AL_FILTER_ADD_UPDATE, update);

            /* ...and stop it once the ramp has run out, which is what makes
             * the new note safe to start at the same offset. */
            update = __allocParam();
            if (update) {
                update->delta = drvr->paramSamples + pvoice->offset;
                update->type  = AL_FILTER_STOP_VOICE;
                update->next  = 0;
                (*f->setParam)(f, AL_FILTER_ADD_UPDATE, update);
            }
        } else {
            pvoice->offset = 0;
        }

        pvoice->vvoice = voice;
        voice->pvoice  = pvoice;
    }

    return (pvoice != 0);
}

/* Hand out a physical voice, preferring one nothing wants: first the lame
 * list, which holds voices freed earlier in this same frame, then the free
 * list. Only if both are empty does it steal, and it returns whether it did,
 * because a stolen voice needs winding down and a fresh one does not. */
s32 _allocatePVoice(ALSynth *drvr, PVoice **pvoice, s16 priority)
{
    ALLink *dl;
    PVoice *pv;
    s32     stolen = 0;

    if ((dl = drvr->pLameList.next) != 0) {
        *pvoice = (PVoice *)dl;
        alUnlink(dl);
        alLink(dl, &drvr->pAllocList);
    } else if ((dl = drvr->pFreeList.next) != 0) {
        *pvoice = (PVoice *)dl;
        alUnlink(dl);
        alLink(dl, &drvr->pAllocList);
    } else {
        /* Walk the whole allocated list rather than stopping at the first
         * candidate: each acceptable voice lowers the bar to its own
         * priority, so what comes out is the least important voice in the
         * list. A voice whose offset is already set is one an earlier call
         * stole and has not finished ramping down, and is left alone. */
        for (dl = drvr->pAllocList.next; dl != 0; dl = dl->next) {
            pv = (PVoice *)dl;

            if ((pv->vvoice->priority <= priority) && (pv->offset == 0)) {
                *pvoice = pv;
                priority = pv->vvoice->priority;
                stolen = 1;
            }
        }
    }

    return stolen;
}
