s32 func_801C0B00(s32 mask) {
    SeqTrack *tr;
    s32 i = 0;
    s32 n;

    tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (tr->unk004) {
            if ((tr->unk0A2 && (mask & 1)) || (!tr->unk0A2 && (mask & 2))) {
                n++;
            }
        }
        tr++;
    }
    return n;
}
