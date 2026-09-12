/* synsetfxmix.c -- alSynSetFXMix, vram 0x801CBE50-0x801CBEDC.
 * One function, which is the whole object.
 *
 * Named by the ROM: the type immediate is 0x10, which is AL_FILTER_SET_FXAMT.
 * The payload is masked with "andi $v0, $s2, 0xFF" before being stored as a
 * full word at +0x0C, so the third parameter is a u8 widened into the
 * message's s32 payload.
 *
 * notes/SDK_REGION_MAP.md had this object down as alSynSetPan and 0x801CBEE0
 * as alSynSetFXMix. The two type immediates -- 0x10 here, 0xC there -- swap
 * them back. The u8 payload is identical in both, so it does not discriminate;
 * the type id is the whole of the evidence and it is unambiguous.
 *
 * Boundaries: the lower seam is a real 8-byte pad ending at 0x801CBE50. The
 * upper seam at 0x801CBEE0 is a FLUSH bet.
 */
#include "synthInternals.h"

void alSynSetFXMix(ALSynth *drvr, ALVoice *v, u8 fxmix)
{
    ALParam *update;

    if (v->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + v->pvoice->offset;
            update->type = AL_FILTER_SET_FXAMT;
            update->data.i = fxmix;
            update->next = 0;
            (*v->pvoice->channelKnob->setParam)(v->pvoice->channelKnob,
                                                AL_FILTER_ADD_UPDATE, update);
        }
    }
}
