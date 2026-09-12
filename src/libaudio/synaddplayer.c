/* synaddplayer.c -- alSynAddPlayer, vram 0x801CB9B0-0x801CBA00.
 * One function, which is the whole object.
 *
 * What the ROM says it is. The body brackets a singly-linked-list push with a
 * pair of osSetIntMask calls -- the first with the immediate 1 (interrupts
 * off), the second with the value the first returned -- and between them it
 * copies the driver's sample counter at +0x20 into the new client's +0x10 and
 * links the client in at the head of the chain at drvr+0x00. That is a client
 * registering with the synthesis driver, i.e. alSynAddPlayer; notes/
 * SDK_REGION_MAP.md had this address down as alSynGetPriority/alSynFreeVoice,
 * which it is not. The two fields are already named by synthesizer.c and
 * PR/libaudio.h, both byte-exact in the tree: ALSynth::head at +0x00,
 * ALSynth::curSamples at +0x20, ALPlayer::next at +0x00 and
 * ALPlayer::samplesLeft at +0x10.
 *
 * The three assignments are in the ROM's own order: samplesLeft first (it is
 * the only one that touches the driver's +0x20), then the two halves of the
 * list push, whose second half cc1 sinks into the closing call's delay slot.
 *
 * Boundaries. The lower seam at 0x801CB9B0 is PAD-proved: two zero words at
 * 0x801CB9A8 and 0x801CB9AC pad synthesizer.c up to the 16-byte line, and the
 * word above them is that object's own jr $ra delay slot, so the pad is 8
 * bytes and not a delay-slot artefact. The upper seam at 0x801CBA00 is a FLUSH
 * bet -- this function ends exactly on the line. What backs it is that
 * 0x801CBA00 begins alSynAllocVoice, a different kind of function entirely
 * (it walks the driver's three physical-voice lists and calls alLink), and
 * that every other object in this 0x801CB9B0-0x801CBF70 run is one entry point
 * per file.
 *
 * osSetIntMask is declared here rather than in a header because its own object
 * (os/setintmask.s, 0x801C63D0) is hand-written assembly that this carve does
 * not own; the mask type and the OS_IM_NONE spelling are the SDK's names for
 * what the ROM spells as an "addiu $a0, $zero, 0x1".
 */
#include "synthInternals.h"

typedef u32 OSIntMask;
#define OS_IM_NONE 0x00000001
extern OSIntMask osSetIntMask(OSIntMask);

void alSynAddPlayer(ALSynth *drvr, ALPlayer *client)
{
    OSIntMask mask = osSetIntMask(OS_IM_NONE);

    client->samplesLeft = drvr->curSamples;
    client->next = drvr->head;
    drvr->head = client;

    osSetIntMask(mask);
}
