/* drvrnew.c, all eight functions as C -- 523/523 words over
 * 0x801C7EB0-0x801C86DC, but ONLY with notes/fixup_asm-sdk-narrow-shift.patch
 * applied. Not in the tree; src/libaudio/drvrnew.c carries six of these eight
 * and keeps pragmas for _init_lpfilter and alFxNew.
 *
 * WHAT IS MISSING BEFORE THIS CAN LAND, beyond the tool patch. Once these two
 * functions are C, the object's constants become cc1's own and stop riding in
 * on their .s files, so glover.yaml needs TWO new subsegments that the
 * six-function version does not:
 *
 *   .rodata  ROM 0xD440..0xD480 (vram 0x8010C440..0x8010C480), which means
 *            shrinking main_rdata2c2gu2 (currently 0xD368..0xD480). cc1 emits
 *            _init_lpfilter's 16384.0 at 0xD440, alFxNew's six-entry jump
 *            table at 0xD448, then alFxNew's own 16384.0, 173123.4 and 2^32 at
 *            0xD460/468/470 -- ending at 0xD478. The 8 zero bytes at 0xD478
 *            are a tail pad cc1 does NOT emit, so they need a
 *            force_not_migration symbol carried INSIDE this file's own
 *            subsegment. src/libaudio/save.c's D_8010C61C is the worked
 *            example; resample.c in this tree is the other, where the four
 *            missing bytes were instead given their own splat blob after a
 *            full verify came back with 728 differing ranges, all of them a
 *            uniform four-byte slide.
 *
 *   .data    ROM 0xF5420..0xF55B0 (vram 0x801F4420..0x801F45B0), the six
 *            effect parameter tables. This one is the awkward half: that range
 *            sits INSIDE main_data (0xD51D0..0xF56F0), so landing it means
 *            cutting a large existing data segment into three. Note the
 *            standing trap that splat silently drops a trailing data symbol at
 *            the end of a `c` segment, so the tables must not be left to fall
 *            off the end of one.
 *
 * I stopped short of that integration deliberately: the tool patch cannot be
 * committed from this work's scope anyway, so the yaml surgery would have had
 * to be reverted, and cutting main_data in three is the trap-richest edit in
 * this project. Both halves of the result are nonetheless proved -- the pass's
 * ROM-wide safety by my own full verify (see the patch header), and the
 * 523/523 by the author's whole-object comparison.
 *
 * Read the patch's header before adopting this: the rule is a COMPILER-layer
 * difference being compensated at the assembler layer, which is a different
 * category from fixup_asm's four hazard-nop rules, and it should be deleted
 * rather than kept if the right cc1 is ever found.
 */

/* drvrnew.c -- the constructors for every stage of libaudio's synthesis graph.
 * vram 0x801C7EB0-0x801C86DC, eight functions, all of them C here.
 *
 * Boundary evidence. The run is unpadded from end to end: every one of the
 * seven internal seams is a jr $ra delay slot immediately followed by the next
 * function's first instruction, with no 4- or 8-byte gap anywhere. The lower
 * seam is pad-proved -- the 4 zero bytes at 0x801C86DC follow alSaveNew's
 * FILLED delay slot ("addiu $sp, $sp, 0x18"), so they cannot be a delay-slot
 * artefact, and alAdpcmPull begins the next object at 0x801C86E0.
 *
 * This object owns the .data run 0x801F4420-0x801F45B0: the six effect
 * parameter tables the switch in alFxNew selects between. They are .data and
 * not .rodata, so they are non-const in the source. Their contents are read
 * straight out of the ROM, and the slot order inside a section is fixed
 * independently by reverb.c: alFxParamHdl splits its parameter id as
 * (id-2)%8 / (id-2)/8 and dispatches 0..7 as input, output, fbcoef, ffcoef,
 * gain, chorus rate, chorus depth, lowpass cutoff -- exactly the order
 * alFxNew walks params[2 + 8*s + p] in.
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
 *   _init_lpfilter is an `inline` function, in gcc's C89 sense: the body is
 *   emitted out-of-line here AND expanded into alFxNew. The expansion is not a
 *   guess -- in alFxNew the pointer is loaded from d->lp exactly ONCE, at
 *   0x801C8300, into $a1, and all fourteen accesses in the filter-building
 *   block go through that register. Writing the block as source text against
 *   `d->lp` instead reloads the pointer at every statement, because the stores
 *   through it kill the load; only an inlined call's single parameter
 *   evaluation produces the ROM's shape.
 *
 *   alFxNew's switch arms are emitted in the order SMALLROOM, BIGROOM, ECHO,
 *   CHORUS, FLANGE, CUSTOM -- read off the case bodies at 0x801C7FE0..0x801C801C
 *   against the jump table's fxType-1 indexing, which pairs fxType 5 with the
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

/* The chorus modulator's range and the hundredths-of-a-cent-to-log-ratio
 * constant, the same two reverb.c uses: 2.0 becomes the "add.d $f0,$f0,$f0" at
 * 0x801C81A4 and 173123.4 is the pooled divisor at 0x8010C468. */
#define RANGE   2.0
#define CONVERT 173123.404906676

s32 SMALLROOM_PARAMS[] = {
    3, 4000,
       0, 2160,  9830, -9830,     0,    0,   0,     0,
     760, 1520,  3276, -3276, 16383,    0,   0,     0,
       0, 2400,  5000,     0,     0,    0,   0, 20480,
};

s32 BIGROOM_PARAMS[] = {
    4, 4000,
       0, 2640,  9830, -9830,     0,    0,   0,     0,
     880, 2160,  3276, -3276, 16383,    0,   0,     0,
    2640, 3640,  3276, -3276, 16383,    0,   0,     0,
       0, 3760,  8000,     0,     0,    0,   0, 20480,
};

s32 ECHO_PARAMS[] = {
    1, 8000,
       0, 7160, 12000,     0, 32767,    0,   0,     0,
};

s32 CHORUS_PARAMS[] = {
    1, 800,
       0,  200, 16384,     0, 32767, 7600, 700,     0,
};

s32 FLANGE_PARAMS[] = {
    1, 800,
       0,  200,     0, 24575, 32767,  380, 500,     0,
};

s32 NULL_PARAMS[] = {
    0, 0,
       0,    0,     0,     0,     0,    0,   0,     0,
};

/* Build the one-pole lowpass coefficient vector from its cutoff.
 *
 * fgain normalises the pole so the filter has unity gain at DC; fccoef[0..7]
 * are the ucode's own scratch and start cleared; fccoef[8..15] are the powers
 * of the pole, each the previous times fc/2/16384, which is why one
 * accumulator and one loop-invariant copy of the ratio ("mov.d $f6, $f4" at
 * 0x801C7F18) is all the ROM carries.
 *
 * The counted-down first loop is the ROM's: the guard at 0x801C7EE0 is a
 * "bgez $a1" on a counter walking 7 to -1 while the store address walks
 * DOWNWARD from fccoef[7], which an ascending loop does not produce. */
inline void _init_lpfilter(ALLowPass *lp)
{
    s32 i;
    s16 fc2;
    f64 pole, val;

    fc2 = lp->fc >> 1;
    lp->first = 1;
    lp->fgain = 0x4000 - fc2;

    for (i = 7; i >= 0; i--)
        lp->fcvec.fccoef[i] = 0;

    lp->fcvec.fccoef[8] = fc2;
    pole = (f64)fc2 / 16384.0;
    val  = pole;

    for (i = 9; i < 16; i++) {
        val *= pole;
        lp->fcvec.fccoef[i] = val * 16384.0;
    }
}

/* The effects filter: a DRAM delay line plus one ALDelay per tap.
 *
 * alFilterNew is handed a NULL command handler and alFxParam as the parameter
 * entry point, and the real puller is stored over the top of it afterwards
 * (0x801C7FA8); alFxParamHdl goes into the filter's own second parameter slot
 * at +0x28. That is the ROM's order and not a simplification of it -- $a1 is
 * "addu $a1, $zero, $zero" at 0x801C7F70.
 *
 * Both loop counters are u16: every use of either is masked with
 * "andi $v0, r, 0xFFFF" and both loop tests are unsigned (sltu at 0x801C80B0
 * and 0x801C83B0), so neither can be a signed type.
 *
 * The declaration order below is load-bearing. The delay-line clearing loop
 * needs its own counter: with one variable shared between the two loops it
 * lives across the alHeapAlloc calls inside the section loop and gcc gives it
 * a NINTH callee-saved register, which the ROM does not have -- the ROM's
 * clearing index is $a0 and its section index is $s4. */
void alFxNew(ALFx *r, ALSynConfig *c, ALHeap *hp)
{
    u16      i;
    u16      j;
    u16      s;
    s32     *params;
    ALDelay *d;

    alFilterNew(&r->filter, 0, alFxParam, AL_FX);
    r->filter.handler = alFxPull;
    r->paramHdl       = alFxParamHdl;

    switch (c->fxType) {
        case AL_FX_SMALLROOM: params = SMALLROOM_PARAMS; break;
        case AL_FX_BIGROOM:   params = BIGROOM_PARAMS;   break;
        case AL_FX_ECHO:      params = ECHO_PARAMS;      break;
        case AL_FX_CHORUS:    params = CHORUS_PARAMS;    break;
        case AL_FX_FLANGE:    params = FLANGE_PARAMS;    break;
        case AL_FX_CUSTOM:    params = c->params;        break;
        default:              params = NULL_PARAMS;      break;
    }

    j = 0;
    r->section_count = params[j++];
    r->length        = params[j++];

    r->delay = alHeapAlloc(hp, r->section_count, sizeof(ALDelay));
    r->base  = alHeapAlloc(hp, r->length, sizeof(s16));
    r->input = r->base;

    for (i = 0; i < r->length; i++)
        r->base[i] = 0;

    for (s = 0; s < r->section_count; s++) {
        d = &r->delay[s];

        d->input  = params[j++];
        d->output = params[j++];
        d->fbcoef = params[j++];
        d->ffcoef = params[j++];
        d->gain   = params[j++];

        /* A tap with a zero chorus rate is not modulated and gets no
         * resampler; its two modulation parameters are skipped rather than
         * read, which is the "addiu $s1, $a1, 0x6" at 0x801C8288. */
        if (params[j]) {
            d->rsinc   = ((((f32)params[j++]) / 1000) * RANGE) / c->outputRate;
            d->rsgain  = (((f32)params[j++]) / CONVERT) *
                         (d->output - d->input);
            d->rsval   = 1.0;
            d->rsdelta = 0;
            d->rs = alHeapAlloc(hp, 1, sizeof(ALResampler));
            d->rs->state = alHeapAlloc(hp, 1, sizeof(RESAMPLE_STATE));
            d->rs->delta = 0;
            d->rs->first = 1;
        } else {
            d->rs = 0;
            j += 2;
        }

        if (params[j]) {
            d->lp = alHeapAlloc(hp, 1, sizeof(ALLowPass));
            d->lp->fstate = alHeapAlloc(hp, 1, sizeof(POLEF_STATE));
            d->lp->fc = params[j++];
            _init_lpfilter(d->lp);
        } else {
            d->lp = 0;
            j++;
        }
    }
}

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
