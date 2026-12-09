void func_801C249C(SeqBank *bank, u8 *base) {
    s32 i;
    SeqBank *b = bank;
    s32 v;
    f32 f;

    if (bank->flags & 0x80000000) {
        return;
    }
    bank->flags |= 0x80000000;
    func_801C2A84((u32 *)&bank->unk24, (u32)bank, 3);
    func_801C2A84((u32 *)bank->waves, (u32)bank, bank->numWaves);
    for (i = 0; i < b->numWaves; i++) {
        v = *(u8 *)&bank->unk28[i];
        if (v & 0x80) {
            f = -(0x100 - v);
        } else {
            f = v;
        }
        bank->unk28[i] = f / 100.0;
        v = (u8)(bank->unk24[i] - 0x30);
        if (v & 0x80) {
            f = -(0x100 - v);
        } else {
            f = v;
        }
        bank->unk28[i] += f;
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
