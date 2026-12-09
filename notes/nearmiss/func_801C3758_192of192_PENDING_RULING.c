/* func_801C3758 (src/code_801C3710.c), the game's IDO-built copy of
 * libaudio's alSynNew. 192/192 words, scored by IDO 7.1 -O2 -mips2 against
 * the ROM; NOT landed, held for the owner's ruling.
 *
 * The question: `vv` and `vvoices` are declared and never used. Without them
 * the frame is 0x70 where the ROM's is 0x78 (190/192, the two $sp adjusts);
 * with only one of them the spill slots of `save` and &drvr->pFreeList move
 * (187/192); with both, in this order, it is byte-exact. So the ROM requires
 * two 4-byte locals that nothing reads, declared between `i` and `pvoices`.
 * The library's own alSynNew declares exactly these two unused locals in
 * exactly these places, and this function is a copy of it line for line
 * (checked against decompals/ultralib's synthesizer.c as an oracle only), so
 * they read as recovered declarations rather than frame padding. But the
 * project has so far treated frame-padding locals as an oddity
 * (func_8016A058), hence the hold.
 *
 * Builds in src/code_801C3710.c as it stands (its includes and externs).
 */

void func_801C3758(ALSynth *drvr, ALSynConfig *c) {
    s32 i;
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
        func_801C3A58(drvr, 0, c, hp);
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
