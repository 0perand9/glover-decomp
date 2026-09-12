/* drvrnew.c -- the constructors for every stage of libaudio's synthesis graph.
 * vram 0x801C7EB0-0x801C86DC, eight functions, six of them C here.
 *
 * Boundary evidence. The run is unpadded from end to end: every one of the
 * seven internal seams is a jr $ra delay slot immediately followed by the next
 * function's first instruction, with no 4- or 8-byte gap anywhere. The lower
 * seam is pad-proved -- the 4 zero bytes at 0x801C86DC follow alSaveNew's
 * FILLED delay slot ("addiu $sp, $sp, 0x18"), so they cannot be a delay-slot
 * artefact, and alAdpcmPull begins the next object at 0x801C86E0.
 *
 * The whole object HAS been recovered as C: the all-C version builds 523 out
 * of 523 words of this run, byte for byte, once one three-instruction sequence
 * cc1 emits twice is rewritten to the two instructions the ROM has (see
 * below). The two functions that contain that sequence are left as pragmas
 * here so this file can land as it stands; their C is kept beside this one.
 *
 *   0x801C7EC8 (in _init_lpfilter)  and  0x801C831C (in alFxNew's inlined copy
 *   of it) are `lp->fc >> 1` -- a signed 16-bit field shifted right by one.
 *   The ROM lowers it as "lh $v1, 0x0($a0)" / "sra $v1, $v1, 1". Every gcc in
 *   tools/ -- sn272 cc1-sn0001 and cc1-sn0006, gcc272, gcc272kmc, gcc281pm,
 *   sn64gcc -- lowers it as "lhu" / "sll 16" / "sra 17" instead, for all six
 *   source spellings tried, because combine's simplify_shift_const folds the
 *   sign extension into the shift. Nothing about the C chooses between the
 *   two, and the merged form appears NOWHERE in this ROM: over the whole 2 MB
 *   there are zero "sra r,r,17"-style merged right shifts and exactly two
 *   "lh -> sra r,r,1" pairs, which are these two sites.
 *
 * This object owns the .data run 0x801F4420-0x801F45B0: the six effect
 * parameter tables alFxNew's switch selects between. They are .data and not
 * .rodata, so they are non-const in the source, and they belong to alFxNew --
 * they stay splats while it does. The slot order inside a section is fixed
 * independently by reverb.c: alFxParamHdl splits its parameter id as
 * (id-2)%8 / (id-2)/8 and dispatches 0..7 as input, output, fbcoef, ffcoef,
 * gain, chorus rate, chorus depth, lowpass cutoff -- exactly the order alFxNew
 * walks params[2 + 8*s + p] in.
 *
 * It also owns one .rodata pool per function in 0x8010C440-0x8010C478:
 * _init_lpfilter's 16384.0 at 0x8010C440, alFxNew's jump table at 0x8010C448
 * and then alFxNew's own 16384.0, 173123.4 and 2^32. The same 16384.0 appears
 * twice in that run because cc1 pools constants per FUNCTION -- one entry for
 * the out-of-line _init_lpfilter and one for the copy inlined into alFxNew.
 *
 * What the ROM proved here that was not already known:
 *
 *   AL_ADPCM IS 0, NOT 2. alLoadNew fills alFilterNew's delay slot with a
 *   register spill and sets $a3 three instructions earlier, with
 *   "addu $a3, $zero, $zero" at 0x801C84D0. The id nothing in this ROM ever
 *   passes is 2, not 0.
 *
 *   _init_lpfilter is an `inline` function in gcc's C89 sense -- the body is
 *   emitted out-of-line at the head of this object AND expanded into alFxNew.
 *   The expansion is not a guess: in alFxNew the pointer is loaded from d->lp
 *   exactly ONCE, at 0x801C8300, into $a1, and all fourteen accesses in the
 *   filter-building block go through that register. Writing the block as
 *   source text against `d->lp` instead reloads the pointer at every
 *   statement, because the stores through it kill the load; only an inlined
 *   call's single parameter evaluation gives the ROM's shape.
 *
 *   alFxNew's switch arms are emitted SMALLROOM, BIGROOM, ECHO, CHORUS,
 *   FLANGE, CUSTOM -- read off the case bodies at 0x801C7FE0..0x801C801C
 *   against jtbl_8010C448's fxType-1 indexing, which pairs fxType 5 with the
 *   third arm. cc1 lays case bodies out in source order, so the source really
 *   does list echo before chorus.
 *
 *   alEnvmixerNew initialises lratm/lratl TWICE and rratm/rratl never. The
 *   four stores at 0x801C8468-0x801C8474 are "sh $v0, 0x26" / "sh $zero, 0x24"
 *   repeated verbatim, and nothing in the function ever writes +0x2A or +0x2C.
 *   This is the SDK's own copy-paste slip, preserved below because the ROM
 *   requires all four stores.
 */
#include "synthInternals.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/drvrnew/_init_lpfilter.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/drvrnew/alFxNew.s")

/* The envelope mixer. Every field is given a starting value except rratm and
 * rratl -- see the note at the head of the file about the duplicated lratm /
 * lratl pair, which is why the two rate halfwords for the right channel are
 * left as the heap hands them over. */
void alEnvmixerNew(ALEnvMixer *e, ALHeap *hp)
{
    alFilterNew(&e->filter, alEnvmixerPull, alEnvmixerParam, AL_ENVMIX);

    e->state    = alHeapAlloc(hp, 1, sizeof(ENVMIX_STATE));
    e->first    = 1;
    e->motion   = AL_STOPPED;
    e->volume   = 1;
    e->ltgt     = 1;
    e->rtgt     = 1;
    e->cvolL    = 1;
    e->cvolR    = 1;
    e->dryamt   = 0;
    e->wetamt   = 0;
    e->lratm    = 1;
    e->lratl    = 0;
    e->lratm    = 1;
    e->lratl    = 0;
    e->delta    = 0;
    e->segEnd   = 0;
    e->pan      = 0;
    e->ctrlList = 0;
    e->ctrlTail = 0;
    e->sources  = 0;
}

/* The decoder. Its handler starts as the ADPCM puller and alLoadParam swaps in
 * alRaw16Pull when a raw wavetable arrives. The client's DMA factory is handed
 * the ADDRESS of the filter's own dmaState word ("addiu $a0, $s0, 0x34" at
 * 0x801C8518) and what it returns is the per-stream read procedure. */
void alLoadNew(ALLoadFilter *f, ALDMANew dmaNew, ALHeap *hp)
{
    alFilterNew(&f->filter, alAdpcmPull, alLoadParam, AL_ADPCM);

    f->state   = alHeapAlloc(hp, 1, sizeof(ADPCM_STATE));
    f->lstate  = alHeapAlloc(hp, 1, sizeof(ADPCM_STATE));
    f->dma     = (*dmaNew)(&f->dmaState);
    f->lastsam = 0;
    f->first   = 1;
    f->memin   = 0;
}

/* The resampler. The four fields the constructor sets in this order are the
 * same four, in the same order, that alResampleParam's AL_FILTER_RESET arm
 * re-sets at 0x801CA3F4: delta, first, motion, upitch. */
void alResampleNew(ALResampler *r, ALHeap *hp)
{
    alFilterNew(&r->filter, alResamplePull, alResampleParam, AL_RESAMPLE);

    r->state    = alHeapAlloc(hp, 1, sizeof(RESAMPLE_STATE));
    r->delta    = 0.0;
    r->first    = 1;
    r->motion   = AL_STOPPED;
    r->upitch   = 0;
    r->ctrlList = 0;
    r->ctrlTail = 0;
    r->ratio    = 1.0;
}

/* The two mixing busses. Both carry an empty source list and the caller's
 * array and capacity; the aux bus differs from the main bus only in its filter
 * type and its pair of handlers. */
void alAuxBusNew(ALAuxBus *m, void *sources, s32 maxSources)
{
    alFilterNew(&m->filter, alAuxBusPull, alAuxBusParam, AL_AUX_BUS);

    m->sourceCount = 0;
    m->maxSources  = maxSources;
    m->sources     = sources;
}

void alMainBusNew(ALMainBus *m, void *sources, s32 maxSources)
{
    alFilterNew(&m->filter, alMainBusPull, alMainBusParam, AL_MAIN_BUS);

    m->sourceCount = 0;
    m->maxSources  = maxSources;
    m->sources     = sources;
}

/* The tail of the graph. It has no heap of its own: the DRAM address arrives
 * later through AL_FILTER_SET_DRAM. */
void alSaveNew(ALSave *f)
{
    alFilterNew(&f->filter, alSavePull, alSaveParam, AL_SAVE);

    f->dramout = 0;
    f->first   = 1;
}
