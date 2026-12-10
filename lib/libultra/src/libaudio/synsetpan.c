/* synsetpan.c -- alSynSetPan, vram 0x801CBEE0-0x801CBF6C.
 * One function, which is the whole object.
 *
 * Named by the ROM: the type immediate is 0xC, which is AL_FILTER_SET_PAN.
 * Like alSynSetFXMix the payload is masked with "andi 0xFF" and stored as a
 * full word at +0x0C, so the third parameter is a u8.
 *
 * notes/SDK_REGION_MAP.md had this object down as alSynSetFXMix; the type ids
 * at this address and at 0x801CBE50 swap the pair back.
 *
 * Boundaries: both seams are FLUSH bets -- alSynSetFXMix ends exactly on the
 * 16-byte line at 0x801CBEE0 below, and this function ends exactly on the line
 * at 0x801CBF70 where alSynAllocFX begins. The split is nonetheless supported
 * by the reference decompilations' one-file-per-entry-point layout and by the
 * fact that the object above it, alSynAllocFX, is a different kind of function
 * entirely -- it is the only caller of alFxNew outside drvrnew.c.
 */
#include "synthInternals.h"

void alSynSetPan(ALSynth *drvr, ALVoice *v, u8 pan)
{
    ALParam *update;

    if (v->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + v->pvoice->offset;
            update->type = AL_FILTER_SET_PAN;
            update->data.i = pan;
            update->next = 0;
            (*v->pvoice->channelKnob->setParam)(v->pvoice->channelKnob,
                                                AL_FILTER_ADD_UPDATE, update);
        }
    }
}
