/* synstopvoice.c -- alSynStopVoice, vram 0x801CBBE0-0x801CBC5C.
 * One function, which is the whole object.
 *
 * This is one of seven one-function objects between 0x801CB9B0 and 0x801CBF70
 * that all have the same shape: bail out if the virtual voice has no physical
 * voice behind it, allocate a parameter message, fill it in, and hand it to
 * the voice's channel knob as an AL_FILTER_ADD_UPDATE. The ROM names each one
 * of them, because the message type is an immediate stored straight into the
 * message's type field -- here "addiu $v0, $zero, 0xF" then "sh $v0, 0x8",
 * and 0xF is AL_FILTER_STOP_VOICE.
 *
 * That is worth stating plainly because notes/SDK_REGION_MAP.md had this
 * object and its neighbour the other way round. The type ids settle it: 0xF
 * here is STOP, and 0xE at 0x801CBC60 is START.
 *
 * Boundaries: the upper seam is a real 4-byte pad at 0x801CBC5C. The lower
 * seam at 0x801CBBE0 is a FLUSH bet -- alSynAllocVoice's helper ends exactly
 * on the 16-byte line above it. What supports the split anyway is that the
 * reference decompilations give every one of these entry points its own file,
 * and that three of the four seams in this run of setters ARE padded, so the
 * run is certainly a sequence of small objects rather than one big one.
 *
 * The delta is the driver's next parameter time plus the physical voice's own
 * offset within the frame, which is what lets several voices queue updates for
 * different sample positions in the same frame.
 */
#include "synthInternals.h"

void alSynStopVoice(ALSynth *drvr, ALVoice *v)
{
    ALParam *update;

    if (v->pvoice) {
        update = __allocParam();
        if (update) {
            update->delta = drvr->paramSamples + v->pvoice->offset;
            update->type = AL_FILTER_STOP_VOICE;
            update->next = 0;
            (*v->pvoice->channelKnob->setParam)(v->pvoice->channelKnob,
                                                AL_FILTER_ADD_UPDATE, update);
        }
    }
}
