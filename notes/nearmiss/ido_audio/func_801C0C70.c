s32 func_801C0C70(s32 id, s32 value) {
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
            tr->unk09A = value;
            n++;
        }
        tr++;
    }
    return n;
}
