/* synstartvoice.c -- alSynStartVoice, vram 0x801CBC60-0x801CBCF4.
 * One function, which is the whole object.
 *
 * Named by the ROM: "addiu $v0, $zero, 0xE" into the message's type field, and
 * 0xE is AL_FILTER_START_VOICE. notes/SDK_REGION_MAP.md had this and
 * 0x801CBBE0 swapped; the two immediates settle which is which.
 *
 * The message is the wider ALStartParam view of an ALParam: this function
 * writes the wavetable pointer at +0x0C and copies the virtual voice's unity
 * field from +0x1A into the message's own unity at +0x0A, which is what pins
 * both of those fields.
 *
 * Boundaries: both seams are real pads -- 4 bytes ending at 0x801CBC60 below
 * and 12 bytes at 0x801CBCF4 above.
 */
#include "synthInternals.h"

void alSynStartVoice(ALSynth *drvr, ALVoice *v, void *table)
{
    ALStartParam *update;

    if (v->pvoice) {
        update = (ALStartParam *)__allocParam();
        if (update) {
            update->delta = drvr->paramSamples + v->pvoice->offset;
            update->type = AL_FILTER_START_VOICE;
            update->wave = table;
            update->next = 0;
            update->unity = v->unity;
            (*v->pvoice->channelKnob->setParam)(v->pvoice->channelKnob,
                                                AL_FILTER_ADD_UPDATE, update);
        }
    }
}
