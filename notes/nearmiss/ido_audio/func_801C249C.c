void func_801C249C(SeqBank *bank, u8 *base) {
    s32 i;
    s32 v;
    SeqBank *b = bank;

    if (bank->flags & 0x80000000) {
        return;
    }
    bank->flags |= 0x80000000;
    func_801C2A84((u32 *)&bank->unk24, (u32)bank, 3);
    func_801C2A84((u32 *)bank->waves, (u32)bank, bank->numWaves);
    for (i = 0; i < b->numWaves; i++) {
        v = *(u8 *)&bank->unk28[i];
        bank->unk28[i] = ((v & 0x80) ? -(0x100 - v) : v) / 100.0;
        v = (u8)(bank->unk24[i] - 0x30);
        bank->unk28[i] += (v & 0x80) ? -(0x100 - v) : v;
        if (!bank->waves[i]->flags) {
            if (((u32)bank->waves[i]->base & 0xFF000000) != 0xFF000000) {
                bank->waves[i]->base += (u32)base;
            }
            bank->waves[i]->flags = 1;
            if (bank->waves[i]->waveInfo.adpcmWave.loop) {
                bank->waves[i]->waveInfo.adpcmWave.loop = (ALADPCMloop *)((u32)bank->waves[i]->waveInfo.adpcmWave.loop + (u32)bank);
            }
            if (bank->waves[i]->type == AL_ADPCM_WAVE) {
                bank->waves[i]->waveInfo.adpcmWave.book = (ALADPCMBook *)((u32)bank->waves[i]->waveInfo.adpcmWave.book + (u32)bank);
            }
        }
    }
    osWritebackDCacheAll();
}
