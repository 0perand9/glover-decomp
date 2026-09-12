/* alSynSetPitch at 0x801CBD00 -- 35/36 words, blocked at the assembler layer.
 *
 *   SDK=1 AS_OPT=-O2 bash tools/try_match.sh <this file> func_801CBD00 '-O2 -G0'
 *
 * Every word is in the right order and the only difference is one missing nop
 * at 0x801CBD20, immediately after the mtc1 that moves the incoming f32 into
 * $f20:
 *
 *     801CBD18  lw    $v0, 0x8($s0)
 *     801CBD1C  mtc1  $a2, $f20
 *     801CBD20  nop                      <- fixup_asm/as do not emit this
 *     801CBD24  beqz  $v0, .L801CBD78
 *     801CBD28   addu $s1, $a0, $zero
 *
 * This is not the coprocessor-hazard rule that --sdk already implements. That
 * rule fires when the instruction following a coprocessor move reads the
 * move's destination register. Here the next instruction is a branch on an
 * integer register and $f20 is not read until the "swc1 $f20, 0xC($a2)"
 * twenty words later, so GNU as with -march=mips2 sees no hazard and inserts
 * nothing, while the period assembler evidently flushed an mtc1 into an FP
 * register unconditionally.
 *
 * Proposed rule, gated on --sdk: emit a nop after any mtc1/dmtc1 whose
 * destination is an FP register, regardless of what the next instruction
 * reads.
 *
 * The diagnosis is safe because the five sibling objects in the same run of
 * setters -- synstopvoice, synstartvoice, synsetvol, synsetfxmix, synsetpan --
 * are all byte-exact with the identical body. The only structural difference
 * here is the f32 parameter, and therefore the mtc1.
 *
 * Note also the statement order: the delta assignment has to come FIRST in the
 * parameter-fill block. That is what puts drvr in $s1 and the payload argument
 * in $s2 rather than the other way round, and it is worth 26 words on its own
 * across each of these six functions. See the commit message for the carve.
 */
#include "synthInternals.h"

void alSynSetPitch(ALSynth *drvr, ALVoice *v, f32 ratio)
{
    ALParam *update;

    if (v->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + v->pvoice->offset;
            update->type = AL_FILTER_SET_PITCH;
            update->data.f = ratio;
            update->next = 0;
            (*v->pvoice->channelKnob->setParam)(v->pvoice->channelKnob,
                                                AL_FILTER_ADD_UPDATE, update);
        }
    }
}
