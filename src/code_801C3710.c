#include "common.h"
#include "libaudio/synthInternals.h"

/* IDO-COMPILED AUDIO OBJECT 3 of 3: vram [0x801C3710, 0x801C4030), 9
 * functions in [0x801C3710, 0x801C4024), then IDO's padding of .text to 16
 * bytes, then gu/sqrtf.s. Lower seam pad-proved: two zero words after
 * func_801C35F0's spent delay slot.
 *
 * The game's own copy of the library's synthesizer set-up, built against
 * libaudio's internal types: func_801C3710 is alInit, func_801C3758
 * alSynNew, func_801C3A58 alSynAllocFX and func_801C3AFC alFxNew, changed
 * so that the effect is always the custom one (func_801C3F18) and its
 * buffers are allocated once, at the largest size over a table of effect
 * settings (func_801C3F30/func_801C3F78); func_801C3C34 loads one setting
 * into those buffers and func_801C3FC0 switches to setting n at run time.
 *
 * Two functions are still GLOBAL_ASM:
 *   func_801C3758  byte-exact only with two pointer locals that are declared
 *                  and never used (the frame is 0x78 with them, 0x70 with
 *                  none, and one shifts the spill slots: 187/192). They are
 *                  the two unused locals of the library's alSynNew, which
 *                  this is a copy of. Held for the owner's ruling;
 *                  notes/nearmiss/func_801C3758_192of192_PENDING_RULING.c.
 *   func_801C3C34  byte-exact as C, but it pools CONVERT as a double in
 *                  .rodata (0x8010C200), which this object does not own yet;
 *                  notes/nearmiss/func_801C3C34_185of185_NEEDS_RODATA.c.
 *
 * IDO 7.1 -O2 -mips2, like the two objects below it (Makefile, IDO_TUS;
 * notes/IDO_AUDIO.md).
 */

/* One record, not six globals: func_801C3AFC stores all six buffers off a
 * single base register. Nothing in these objects touches +0x04..+0x0F. */
typedef struct {
    /* 0x00 */ ALSynth *synth;
    /* 0x04 */ u8 pad04[0xC];
    /* 0x10 */ ALDelay *delay;
    /* 0x14 */ s16 *base;
    /* 0x18 */ ALResampler *rs;
    /* 0x1C */ RESAMPLE_STATE *rsState;
    /* 0x20 */ ALLowPass *lp;
    /* 0x24 */ POLEF_STATE *lpState;
} FxStore;

extern FxStore D_802AD370;
extern s32 D_801F41F8[];
extern s32 D_801F4380;
extern s32 *D_801F4384[];

void func_801C3758(ALSynth *drvr, ALSynConfig *c);
ALFx *func_801C3A58(ALSynth *s, s16 bus, ALSynConfig *c, ALHeap *hp);
void func_801C3AFC(ALFx *r, ALSynConfig *c, ALHeap *hp);
void func_801C3C34(s32 *params);
void func_801C3F18(ALSynConfig *c);
s32 func_801C3F30(void);
s32 func_801C3F78(void);

void func_801C3710(ALGlobals *g, ALSynConfig *c) {
    if (!alGlobals) {
        alGlobals = g;
        func_801C3F18(c);
        func_801C3758(&alGlobals->drvr, c);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3758.s")

ALFx *func_801C3A58(ALSynth *s, s16 bus, ALSynConfig *c, ALHeap *hp) {
    D_802AD370.synth = s;
    func_801C3AFC(&s->auxBus[bus].fx[0], c, hp);
    alFxParam(&s->auxBus[bus].fx[0], AL_FILTER_SET_SOURCE, &s->auxBus[bus]);
    alMainBusParam(s->mainBus, AL_FILTER_ADD_SOURCE, &s->auxBus[bus].fx[0]);
    return &s->auxBus[bus].fx[0];
}

void func_801C3AFC(ALFx *r, ALSynConfig *c, ALHeap *hp) {
    alFilterNew(&r->filter, 0, alFxParam, AL_FX);
    r->filter.handler = alFxPull;
    r->paramHdl = alFxParamHdl;

    D_802AD370.delay = alHeapAlloc(hp, func_801C3F30(), sizeof(ALDelay));
    D_802AD370.base = alHeapAlloc(hp, func_801C3F78(), sizeof(s16));
    D_802AD370.rs = alHeapAlloc(hp, 1, sizeof(ALResampler));
    D_802AD370.rsState = alHeapAlloc(hp, 1, sizeof(RESAMPLE_STATE));
    D_802AD370.lp = alHeapAlloc(hp, 1, sizeof(ALLowPass));
    D_802AD370.lpState = alHeapAlloc(hp, 1, sizeof(POLEF_STATE));
    func_801C3C34(c->params);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3C34.s")

void func_801C3F18(ALSynConfig *c) {
    c->fxType = AL_FX_CUSTOM;
    c->params = D_801F41F8;
}

s32 func_801C3F30(void) {
    s32 max = 0;
    s32 i;
    s32 *params;

    for (i = 0; D_801F4384[i] != NULL; i++) {
        params = D_801F4384[i];
        if (max < params[0]) {
            max = params[0];
        }
    }
    return max;
}

s32 func_801C3F78(void) {
    s32 max = 0;
    s32 i;
    s32 *params;

    for (i = 0; D_801F4384[i] != NULL; i++) {
        params = D_801F4384[i];
        if (max < params[1]) {
            max = params[1];
        }
    }
    return max;
}

s32 func_801C3FC0(s32 index) {
    if (index >= D_801F4380) {
        return 1;
    }
    func_801C3C34(D_801F4384[index]);
    alFxParam(&D_802AD370.synth->auxBus->fx[0], AL_FILTER_SET_SOURCE, D_802AD370.synth->auxBus);
    return 0;
}
