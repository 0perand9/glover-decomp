/* synallocfx.c -- alSynAllocFX, vram 0x801CBF70-0x801CC004.
 * One function, which is the whole object.
 *
 * What the ROM says it is. The index arithmetic on the s16 second argument is
 * a five-step multiply by 0x4C -- sll 2, addu, sll 2, subu, sll 2 -- which is
 * exactly sizeof(ALAuxBus), so the argument indexes the driver's aux-bus
 * array at ALSynth+0x34. The constant 0x20 added to each of the four resulting
 * addresses is ALAuxBus::fx, and the three calls are, in order: alFxNew on
 * that embedded effects unit (0x801C7F54, the constructor whose type argument
 * to alFilterNew is AL_FX), alFxParam with the immediate 1 to hang the aux bus
 * underneath it as its source, and alMainBusParam with the immediate 2 to add
 * the effects unit as a source of the main bus at ALSynth+0x30. So this is the
 * only caller of alFxNew outside drvrnew.c, and it is alMainBusParam it calls,
 * not alAuxBusParam -- the wet path is spliced in between the aux bus and the
 * main bus.
 *
 * The address is recomputed from ALSynth+0x34 for each of the four uses --
 * four separate "lw 0x34($s1)" -- rather than being held in a register across
 * the calls. The source therefore spells the sub-object out at each site, and
 * only the index multiply is common-subexpressioned into $s0.
 *
 * That is measured, not assumed. Hoisting the address into a named local
 * (`ALFx *fx = &s->auxBus[bus].fx[0];` and passing `fx` three times) builds 36
 * instructions against the ROM's 37 and scores 10/37: gcc keeps the pointer in
 * a saved register, which also shifts the whole register assignment by one --
 * the ROM's $s1 becomes $s2 from the second instruction onwards. The four
 * reloads are what the codegen requires.
 *
 * The return value is that same address, computed a fourth time after the last
 * call. Nothing in this ROM calls alSynAllocFX, so the return value's use is
 * not visible; it is typed ALFx * here because that is the object the function
 * builds. ALFx and ALAuxBus's 0x4C-byte layout are both already pinned by
 * reverb.c and auxbus.c, which are byte-exact in the tree.
 *
 * Boundaries. The lower seam at 0x801CBF70 is a FLUSH bet -- alSynSetPan ends
 * exactly on the 16-byte line (recorded in synsetpan.c). The upper seam is
 * PAD-proved: three zero words at 0x801CC004 pad this object up to 0x801CC010,
 * where the sprite library's small objects begin, and the word above them is
 * this function's own filled jr $ra delay slot.
 */
#include "synthInternals.h"

extern void alFxNew(ALFx *r, ALSynConfig *c, ALHeap *hp);

ALFx *alSynAllocFX(ALSynth *s, s16 bus, ALSynConfig *c, ALHeap *hp)
{
    alFxNew(&s->auxBus[bus].fx[0], c, hp);
    alFxParam(&s->auxBus[bus].fx[0], AL_FILTER_SET_SOURCE, &s->auxBus[bus]);
    alMainBusParam(s->mainBus, AL_FILTER_ADD_SOURCE, &s->auxBus[bus].fx[0]);

    return &s->auxBus[bus].fx[0];
}
