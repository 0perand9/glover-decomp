/* synsetvol.c -- alSynSetVol, vram 0x801CBD90-0x801CBE44.
 * One function, which is the whole object.
 *
 * Named by the ROM: the type immediate is 0xB, which is AL_FILTER_SET_VOLUME.
 * Two further things distinguish it from every other setter in this run, and
 * both are read off the instructions rather than assumed:
 *
 *  * it takes FOUR arguments, not three. $a3 survives into $s3 and is handed
 *    to _timeToSamples, whose result lands in the message's second payload
 *    word at +0x10 -- so the extra argument is a ramp time in microseconds and
 *    this is the only setter that converts one.
 *  * the volume payload is sign-extended with "sll 16 / sra 16" before being
 *    stored as a full word at +0x0C, which makes the parameter an s16 widened
 *    into the message's s32 payload, not an s32 in its own right.
 *
 * notes/SDK_REGION_MAP.md had this object down as alSynSetPitch. The type id,
 * the argument count and the integer payload all disagree with that.
 *
 * Boundaries: the upper seam is a real 8-byte pad at 0x801CBE44. The lower
 * seam at 0x801CBD90 is a FLUSH bet -- alSynSetPitch ends exactly on the
 * 16-byte line below it.
 */
#include "synthInternals.h"

void alSynSetVol(ALSynth *drvr, ALVoice *v, s16 vol, ALMicroTime delta)
{
    ALParam *update;

    if (v->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + v->pvoice->offset;
            update->type = AL_FILTER_SET_VOLUME;
            update->data.i = vol;
            update->moredata.i = _timeToSamples(drvr, delta);
            update->next = 0;
            (*v->pvoice->channelKnob->setParam)(v->pvoice->channelKnob,
                                                AL_FILTER_ADD_UPDATE, update);
        }
    }
}
