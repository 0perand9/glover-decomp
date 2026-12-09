s32 func_801C0CD4(s32 id, s32 value) {
    SeqTrack *tr;
    s32 i;
    s32 n;

    if (!id) {
        return 0;
    }
    i = 0;
    tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044) {
            tr->unk0AC = value;
            tr->unk0BA = 0xFF;
            n++;
        }
        tr++;
    }
    return n;
}
