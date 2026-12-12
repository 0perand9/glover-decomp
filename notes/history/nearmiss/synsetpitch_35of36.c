/* alSynSetPitch, 0x801CBD00 -- 35/36 as the tree stands, 36/36 with
 * notes/fixup_asm-mtc1-hazard.patch applied.
 *
 * This file is the candidate src/libaudio/synsetpitch.c's comment refers to;
 * it had been recorded as preserved but was missing from the tree, so it is
 * rebuilt here from the ROM and the five byte-exact sibling setters.
 *
 * The residual is ONE word and it is an assembler-layer nop, not a C problem:
 * the ROM has a nop at 0x801CBD20 between "mtc1 $a2, $f20" and the following
 * beqz, and fixup_asm does not emit it because its COPMOVE pattern matches
 * only moves OUT of a coprocessor, so pass 1c has never seen an mtc1. Without
 * that word every later instruction is shifted by one and the positional
 * harness reports 8/36; the LCS-aligned figure is 35/36, and the diff head
 * shows the first eight words matching and the rest matching one slot late.
 *
 * The measurement behind the fix, and why the previously proposed
 * "unconditional nop after mtc1" rule is wrong by 147 counterexamples, is in
 * notes/history/LIBAUDIO.md. Apply the patch pair and this file goes into
 * src/libaudio/synsetpitch.c in place of its GLOBAL_ASM pragma.
 */
#include "synthInternals.h"

void alSynSetPitch(ALSynth *drvr, ALVoice *v, f32 pitch)
{
    ALParam *update;

    if (v->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + v->pvoice->offset;
            update->type = AL_FILTER_SET_PITCH;
            update->data.f = pitch;
            update->next = 0;
            (*v->pvoice->channelKnob->setParam)(v->pvoice->channelKnob,
                                                AL_FILTER_ADD_UPDATE, update);
        }
    }
}
