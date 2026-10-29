void func_801802E0(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        D_802972A0[i].unk00 = 0;
        for (j = 0; j < 10; j++) {
            D_802972A0[i].unk04[j] = 0;
            D_802972A0[i].unk2C[j] = 0;
            D_802972A0[i].unk54[j] = 0;
        }
        D_802972A0[i].unk80 = 0;
        D_802972A0[i].unk9F = 0;
    }
}