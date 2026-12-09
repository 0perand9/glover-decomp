void func_801C1C1C(SeqTrack *t, s32 voice, f32 offset) {
    f32 pitch = t->unk02C;
    f32 ratio;

    if (t->unk0B4) {
        if (t->unk0B4 < t->unk0A6) {
            t->unk050 = pitch;
        } else {
            pitch = t->unk04C + (pitch - t->unk04C) / t->unk0B4 * t->unk0A6;
            t->unk050 = pitch;
        }
    }
    pitch += offset + t->unk024;
    if (pitch != t->unk028) {
        t->unk028 = pitch;
        ratio = func_801C2314(pitch * (1.0 / 12));
        if (ratio > 2.0) {
            ratio = 2.0f;
            t->unk0B7 = 0;
        }
        alSynSetPitch(&D_802AB2C8, &D_802AB03C[voice], ratio);
    }
}
