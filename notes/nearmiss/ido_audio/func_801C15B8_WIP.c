void func_801C15B8(SeqTrack *t, s32 voice) {
    u8 *p = t->unk004;
    u8 cmd;
    s32 note;
    u16 sound;
    SeqBank *bank;
    u32 start;
    ALWaveTable *wave;

    if (p != NULL) {
        cmd = *p;
        while (cmd >= 0x80) {
            p = D_801F40C0[cmd & 0x7F](t, p + 1);
            if (p == NULL) {
                break;
            }
            cmd = *p;
        }
    }
    t->unk004 = p;
    if (p != NULL) {
        t->unk04C = t->unk050;
        note = *t->unk004++;
        if (t->unk0CE) {
            t->unk0B7 = *t->unk004++;
        } else {
            t->unk0B7 = t->unk0CF;
        }
        if (t->unk0A8) {
            if (!t->unk0B3) {
                t->unk096 = t->unk0A8;
            } else {
                t->unk0B3 = 0;
                cmd = *t->unk004++;
                if (cmd < 0x80) {
                    t->unk096 = cmd;
                } else {
                    t->unk096 = *t->unk004++ + ((cmd & 0x7F) << 8);
                }
            }
        } else {
            cmd = *t->unk004++;
            if (cmd < 0x80) {
                t->unk096 = cmd;
            } else {
                t->unk096 = ((cmd & 0x7F) << 8) + *t->unk004++;
            }
        }
        start = t->unk03C;
        t->unk03C += t->unk096 << 8;
        t->unk0A6 = 0;
        t->unk0CD = 0;
        t->unk040 = start;
        t->unk0CC = t->unk0CB;
        if (note != 0x60) {
            bank = (SeqBank *)t->unk078;
            if (t->unk080 != NULL) {
                t->unk0AA = t->unk080[note * 4];
                t->unk0B9 = t->unk080[note * 4 + 2] / 2;
                func_801BF88C(t, t->song->unk10 + t->unk080[note * 4 + 1] * 7);
                note = t->unk080[note * 4 + 3];
            }
            if (!t->unk0D2) {
                func_801C1D48(t);
            }
            if (t->unk0D0) {
                func_801C1FBC(t);
            }
            sound = t->unk0AA;
            if (!t->unk0D3) {
                wave = bank->waves[sound];
                t->unk008 = (s32)wave;
                if (t->unk0C5 && t->unk09C) {
                    t->unk09C = 0;
                    alSynSetVol(&D_802AB2C8.drvr, &D_802AB03C[voice], 0, D_802AB050);
                } else {
                    func_801C19FC(t, voice);
                }
            }
            cmd = t->unk0B5 * (1 - t->unk0B6);
            t->unk02C = bank->unk28[sound] + (f32)note;
            t->unk02C += (f32)(cmd & 0x80) ? -(0x100 - cmd) : cmd;
            if (t->unk0C8 != t->unk0C6) {
                t->unk0C8 = t->unk0C6;
                alSynSetFXMix(&D_802AB2C8.drvr, &D_802AB03C[voice], t->unk0C7 + (((0x80 - t->unk0C7) * t->unk0C6) >> 7));
            }
        } else if (t->unk0BF < 4) {
            t->unk0BF = 4;
            t->unk0C1 = 1;
            t->unk054 = t->unk00C;
            t->unk0C9 = t->unk0C0;
        }
    } else if (t->unk0C5) {
        t->unk0C5 = 0;
        alSynSetVol(&D_802AB2C8.drvr, &D_802AB03C[voice], 0, D_802AB050);
        alSynStopVoice(&D_802AB2C8.drvr, &D_802AB03C[voice]);
    }
}
