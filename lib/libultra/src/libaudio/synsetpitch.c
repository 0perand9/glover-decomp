/* synsetpitch.c -- alSynSetPitch, vram 0x801CBD00-0x801CBD90.
 * One function, which is the whole object.
 *
 * Named by the ROM twice over: the type immediate is 7, which is
 * AL_FILTER_SET_PITCH, and the payload is the only floating-point one in the
 * whole run of setters -- the third argument arrives in $a2, goes through
 * "mtc1 $a2, $f20" and is stored with "swc1 $f20, 0xC", so it is an f32
 * parameter passed in an integer register on this ABI.
 *
 * notes/SDK_REGION_MAP.md had this object down as alSynSetVol and 0x801CBD90
 * as alSynSetPitch. The f32 payload and the type id both say otherwise, and
 * 0x801CBD90's own type id (0xB = AL_FILTER_SET_VOLUME) closes it.
 *
 * Boundaries: the lower seam is a real 12-byte pad ending at 0x801CBD00. The
 * upper seam at 0x801CBD90 is a FLUSH bet -- this function ends exactly on the
 * 16-byte line.
 *
 * STILL ASSEMBLY, and the reason is the assembler layer, not the C. The
 * candidate in notes/history/nearmiss/synsetpitch_35of36.c is 35/36 words with every
 * one of them in the right order; the single missing word is a nop at
 * 0x801CBD20, immediately after the "mtc1 $a2, $f20" that moves the incoming
 * f32 into a saved FP register:
 *
 *     801CBD1C  mtc1  $a2, $f20
 *     801CBD20  nop                  <- fixup_asm/as do not emit this
 *     801CBD24  beqz  $v0, .L801CBD78
 *
 * This is NOT the hazard rule --sdk already implements. That one fires when
 * the instruction after a coprocessor move reads the move's destination; here
 * the next instruction is a branch on an integer register, and $f20 is not
 * read until the swc1 twenty words later. So GNU as sees no hazard and emits
 * nothing, while the period assembler flushed the mtc1 unconditionally.
 *
 * It is the same shape of finding as the two already recorded in
 * notes/history/LIBAUDIO.md, and like those it is reported rather than fixed, because
 * tools/ is outside this work's commit scope. The five sibling setters in this
 * run are all byte-exact, which is what makes the diagnosis safe: they have
 * the identical body and differ only in having no f64/f32 move in the
 * prologue.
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
