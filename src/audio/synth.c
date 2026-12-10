#include "common.h"
#include "libaudio/synthInternals.h"
#include "synth.h"

/* IDO-COMPILED AUDIO OBJECT 3 of 3: vram [0x801C3710, 0x801C4030), 9
 * functions in [0x801C3710, 0x801C4024), then IDO's padding of .text to 16
 * bytes, then gu/sqrtf.s. Lower seam pad-proved: two zero words after
 * amClearDma's spent delay slot.
 *
 * The game's own copy of the library's synthesizer set-up, built against
 * libaudio's internal types: synInit is alInit, synNew
 * alSynNew, synAllocFx alSynAllocFX and fxNew alFxNew, changed
 * so that the effect is always the custom one (fxSetDefault) and its
 * buffers are allocated once, at the largest size over a table of effect
 * settings (fxMaxSections/fxMaxLength); fxLoadParams loads one setting
 * into those buffers and fxSelect switches to setting n at run time.
 *
 * IDO 7.1 -O2 -mips2, like the two objects below it (Makefile, IDO_TUS;
 * notes/IDO_AUDIO.md).
 */

#define RANGE   2.0
#define CONVERT 173123.404906676

/* One record, not six globals: fxNew stores all six buffers off a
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

FxStore gFxStore;
/* The effect settings, in alFxNew's parameter layout: section count, buffer
 * length, then eight words per section. gFxSettings lists them for
 * fxSelect, NULL-terminated, with their count in gFxCount. */
s32 gFxSmallRoom[] = {
    3, 4000,
    0, 2160, 9830, -9830, 0, 0, 0, 0,
    760, 1520, 3276, -3276, 0x3FFF, 0, 0, 0,
    0, 2400, 5000, 0, 0, 0, 0, 0x5000,
};

s32 gFxBigRoom[] = {
    4, 4000,
    0, 2640, 9830, -9830, 0, 0, 0, 0,
    880, 2160, 3276, -3276, 0x3FFF, 0, 0, 0,
    2640, 3640, 3276, -3276, 0x3FFF, 0, 0, 0,
    0, 3760, 8000, 0, 0, 0, 0, 0x5000,
};

s32 gFxEcho[] = {
    1, 8000,
    0, 7160, 12000, 0, 0x7FFF, 0, 0, 0,
};

/* The ROM has 24 zero words after this setting's ten, referenced by nothing,
 * before the next one: the table's length is 34, the size of the largest
 * (four-section) setting. */
s32 gFxChorus[34] = {
    1, 800,
    0, 200, 0x4000, 0, 0x7FFF, 7600, 700, 0,
};

s32 gFxFlange[] = {
    1, 800,
    0, 200, 0, 0x5FFF, 0x7FFF, 380, 500, 0,
};

s32 gFxNone[] = {
    1, 800,
    0, 200, 0, 0, 0, 0, 0, 0,
};

s32 gFxCount = 6;

s32 *gFxSettings[] = {
    gFxNone, gFxSmallRoom, gFxBigRoom, gFxChorus, gFxFlange, gFxEcho, NULL,
};

void synNew(ALSynth *drvr, ALSynConfig *c);
ALFx *synAllocFx(ALSynth *s, s16 bus, ALSynConfig *c, ALHeap *hp);
void fxNew(ALFx *r, ALSynConfig *c, ALHeap *hp);
void fxLoadParams(s32 *params);
void fxSetDefault(ALSynConfig *c);
s32 fxMaxSections(void);
s32 fxMaxLength(void);

void synInit(ALGlobals *g, ALSynConfig *c) {
    if (!alGlobals) {
        alGlobals = g;
        fxSetDefault(c);
        synNew(&alGlobals->drvr, c);
    }
}

void synNew(ALSynth *drvr, ALSynConfig *c) {
    s32 i;
    /* vv and vvoices are declared and never used. The library's own alSynNew,
     * which this function copies, declares the same two unused locals in the
     * same places, and the ROM's frame requires them: without either it is 8
     * bytes short (0x70 for 0x78, 190/192), with only one the spill slots of
     * `save` and &drvr->pFreeList move (187/192). Owner's ruling of
     * 2026-12-09 (HANDOFF.md, second set). */
    ALVoice *vv;
    PVoice *pv;
    ALVoice *vvoices;
    PVoice *pvoices;
    ALHeap *hp = c->heap;
    ALSave *save;
    ALFilter **sources;
    ALParam *params;
    ALParam *paramPtr;

    drvr->head = NULL;
    drvr->numPVoices = c->maxPVoices;
    drvr->curSamples = 0;
    drvr->paramSamples = 0;
    drvr->outputRate = c->outputRate;
    drvr->maxOutSamples = 160;
    drvr->dma = c->dmaproc;

    save = alHeapAlloc(hp, 1, sizeof(ALSave));
    alSaveNew(save);
    drvr->outputFilter = (ALFilter *)save;

    drvr->auxBus = alHeapAlloc(hp, 1, sizeof(ALAuxBus));
    drvr->maxAuxBusses = 1;
    sources = alHeapAlloc(hp, c->maxPVoices, sizeof(ALFilter *));
    alAuxBusNew(drvr->auxBus, sources, c->maxPVoices);

    drvr->mainBus = alHeapAlloc(hp, 1, sizeof(ALMainBus));
    sources = alHeapAlloc(hp, c->maxPVoices, sizeof(ALFilter *));
    alMainBusNew(drvr->mainBus, sources, c->maxPVoices);

    if (c->fxType != AL_FX_NONE) {
        synAllocFx(drvr, 0, c, hp);
    } else {
        alMainBusParam(drvr->mainBus, AL_FILTER_ADD_SOURCE, drvr->auxBus);
    }

    drvr->pFreeList.next = NULL;
    drvr->pFreeList.prev = NULL;
    drvr->pLameList.next = NULL;
    drvr->pLameList.prev = NULL;
    drvr->pAllocList.next = NULL;
    drvr->pAllocList.prev = NULL;

    pvoices = alHeapAlloc(hp, c->maxPVoices, sizeof(PVoice));
    for (i = 0; i < c->maxPVoices; i++) {
        pv = &pvoices[i];
        alLink((ALLink *)pv, &drvr->pFreeList);
        pv->vvoice = NULL;

        alLoadNew(&pv->decoder, drvr->dma, hp);
        alLoadParam(&pv->decoder, AL_FILTER_SET_SOURCE, NULL);

        alResampleNew(&pv->resampler, hp);
        alResampleParam(&pv->resampler, AL_FILTER_SET_SOURCE, &pv->decoder);

        alEnvmixerNew(&pv->envmixer, hp);
        alEnvmixerParam(&pv->envmixer, AL_FILTER_SET_SOURCE, &pv->resampler);

        alAuxBusParam(drvr->auxBus, AL_FILTER_ADD_SOURCE, &pv->envmixer);

        pv->channelKnob = (ALFilter *)&pv->envmixer;
    }

    alSaveParam(save, AL_FILTER_SET_SOURCE, drvr->mainBus);

    params = alHeapAlloc(hp, c->maxUpdates, sizeof(ALParam));
    drvr->paramList = NULL;
    for (i = 0; i < c->maxUpdates; i++) {
        paramPtr = &params[i];
        paramPtr->next = drvr->paramList;
        drvr->paramList = paramPtr;
    }

    drvr->heap = hp;
}

ALFx *synAllocFx(ALSynth *s, s16 bus, ALSynConfig *c, ALHeap *hp) {
    gFxStore.synth = s;
    fxNew(&s->auxBus[bus].fx[0], c, hp);
    alFxParam(&s->auxBus[bus].fx[0], AL_FILTER_SET_SOURCE, &s->auxBus[bus]);
    alMainBusParam(s->mainBus, AL_FILTER_ADD_SOURCE, &s->auxBus[bus].fx[0]);
    return &s->auxBus[bus].fx[0];
}

void fxNew(ALFx *r, ALSynConfig *c, ALHeap *hp) {
    alFilterNew(&r->filter, 0, alFxParam, AL_FX);
    r->filter.handler = alFxPull;
    r->paramHdl = alFxParamHdl;

    gFxStore.delay = alHeapAlloc(hp, fxMaxSections(), sizeof(ALDelay));
    gFxStore.base = alHeapAlloc(hp, fxMaxLength(), sizeof(s16));
    gFxStore.rs = alHeapAlloc(hp, 1, sizeof(ALResampler));
    gFxStore.rsState = alHeapAlloc(hp, 1, sizeof(RESAMPLE_STATE));
    gFxStore.lp = alHeapAlloc(hp, 1, sizeof(ALLowPass));
    gFxStore.lpState = alHeapAlloc(hp, 1, sizeof(POLEF_STATE));
    fxLoadParams(c->params);
}

void fxLoadParams(s32 *params) {
    u16 i;
    u16 j;
    ALDelay *d;
    ALFx *r = &gFxStore.synth->auxBus->fx[0];

    j = 0;
    r->section_count = params[j++];
    r->length = params[j++];

    r->delay = gFxStore.delay;
    r->base = gFxStore.base;
    r->input = r->base;

    for (i = 0; i < r->length; i++) {
        r->base[i] = 0;
    }

    for (i = 0; i < r->section_count; i++) {
        d = &r->delay[i];

        d->input = params[j++];
        d->output = params[j++];
        d->fbcoef = params[j++];
        d->ffcoef = params[j++];
        d->gain = params[j++];

        if (params[j]) {
            d->rsinc = ((((f32)params[j++]) / 1000) * RANGE) / gFxStore.synth->outputRate;
            d->rsgain = (((f32)params[j++]) / CONVERT) * (d->output - d->input);
            d->rsval = 1.0;
            d->rsdelta = 0;
            d->rs = gFxStore.rs;
            d->rs->state = gFxStore.rsState;
            d->rs->delta = 0;
            d->rs->first = 1;
        } else {
            d->rs = NULL;
            j += 2;
        }

        if (params[j]) {
            d->lp = gFxStore.lp;
            d->lp->fstate = gFxStore.lpState;
            d->lp->fc = params[j++];
            _init_lpfilter(d->lp);
        } else {
            d->lp = NULL;
            j++;
        }
    }
}

void fxSetDefault(ALSynConfig *c) {
    c->fxType = AL_FX_CUSTOM;
    c->params = gFxBigRoom;
}

s32 fxMaxSections(void) {
    s32 max = 0;
    s32 i;
    s32 *params;

    for (i = 0; gFxSettings[i] != NULL; i++) {
        params = gFxSettings[i];
        if (max < params[0]) {
            max = params[0];
        }
    }
    return max;
}

s32 fxMaxLength(void) {
    s32 max = 0;
    s32 i;
    s32 *params;

    for (i = 0; gFxSettings[i] != NULL; i++) {
        params = gFxSettings[i];
        if (max < params[1]) {
            max = params[1];
        }
    }
    return max;
}

s32 fxSelect(s32 index) {
    if (index >= gFxCount) {
        return 1;
    }
    fxLoadParams(gFxSettings[index]);
    alFxParam(&gFxStore.synth->auxBus->fx[0], AL_FILTER_SET_SOURCE, gFxStore.synth->auxBus);
    return 0;
}
