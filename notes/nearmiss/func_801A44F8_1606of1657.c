/* func_801A44F8 (src/code_8019A990.c, 1657 instructions) -- CHECKPOINT, 1606/1657 aligned
 * (built 1664 words) on its FIRST build.  Structure, calls, stores and the
 * 13-way switch are right; what is left when this was written:
 *  - the prologue's order (the 0x802903B0 load and the move of the parameter);
 *  - the loop over D_8029F140/144 at 0x801A4C0C starts at the wrong index
 *    (the ROM walks &D_8029F144[i] in $s1 and indexes D_8029F140 by $s4);
 *  - the six-effect loop's counter is $s1 in the ROM, $s4 here (two variables);
 *  - `D_8029F140[D_8029F148]--` is read back at 0x801A4FBC here, tested in
 *    the register in the ROM;
 *  - 0.4f / 1.0f at 0x801A51F0 are in each other's registers ($f24/$f26);
 *  - two loads exchanged at 0x801A4B30.
 * It needs, in this file's types: Hit.unk20/unk21 (u8), NmeAi.unk1A4/unk1A5
 * (u8), and of the shared Plat: unk38 (a path with an s16 at 0x50) and
 * unk2C->unk6C (f32).  Replaced by the next checkpoint or the landing. */
typedef struct TexAnim {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ s16 unk08;
} TexAnim;

extern u8  D_8029F140[3];
extern u8  D_8029F144[3];
extern u8  D_8029F148;
extern s32 D_8029F14C;
extern s32 D_8029F150;
extern s32 D_8029F154;
extern u8  D_801F020C[5][3];
extern s32 D_801F021C;
extern s32 D_801F0220;
extern f32 D_801F0224;
void func_8010EEF8(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz, f32 sx, f32 sy, f32 sz, s32 alpha);

void func_801A44F8(Unk300 *o) {
    Vec3f sp30;
    Vec3f sp40;
    Effect *e;
    Pcl *p;
    Plat *pl1;
    Plat *pl2;
    s32 i;
    u8 c;

    D_802902D8.unkD0->unk48 = 180.0f;
    D_802902D8.unkD8->unk58[0].unk18 = D_802902D8.unkD8->unk58[0].unk1C = 180.0f;
    D_8029F14C++;
    if (o->actor.unkD4->unk30 != 0) {
        o->actor.unkD4->unk30 = o->actor.unkD4->unk30 - 1;
    }
    if (D_802004E0 == 1) {
        D_8029F140[0] = D_8029F140[1] = D_8029F140[2] = 3;
        if (D_8028F780[D_801F0220] != 0) {
            ((TexAnim *)D_8028F780[D_801F0220])->unk08 = 8;
        }
    }
    if (o->actor.unkD4->unk00 == 1) {
        if (D_8028F780[D_801F0220] != 0) {
            ((TexAnim *)D_8028F780[D_801F0220])->unk08 = 8;
        }
        if ((o->actor.unk28 & 0x4000000) && D_8029F144[2] == 0) {
            func_80178134(0x79, &o->actor.unk34, 0xDC, 0x3C);
            D_8029F144[2] = 0x14;
            if (o->ai.unk188 < D_801F021C / 2) {
                o->ai.unk18C = 0.0f;
            }
            D_8029F140[2]--;
            if (D_8029F140[2] == 0) {
                o->actor.unkD4->unk00 = 0;
                o->actor.unkD4->unk30 = 0x14;
                o->actor.unk58.x *= 0.6;
                o->actor.unk58.z *= 0.6;
                if (o->actor.unk58.y < 0.0f) {
                    o->actor.unk58.y = 0.0f;
                }
                return;
            }
        }
    }
    if (o->actor.unkD4->unk00 == 0) {
        e = func_801AA5BC(0x11);
        e->actor.unk34 = o->actor.unkD8->unk58[3].unk00;
        e->actor.unk34.y += 90.0f;
        e->actor.unk58.x = o->actor.unk58.x + (func_80147000(4) - 2) * 2;
        e->actor.unk58.z = o->actor.unk58.z + (func_80147000(4) - 4);
        e->actor.unk58.y = o->actor.unk58.y + 12.0f;
        func_801A96A8(e, 0, 0);
        e->unk104 = e->unk106 = e->unk118 = e->unk11A = (func_80147000(0x38) + 0x9C) * 3;
        func_801A8E54(e);
        if (D_802004E0 % 8 == 0 && func_80147000(10) < 6) {
            func_80178134(0x6A, &o->actor.unk34, 0x96, func_80147000(0x3C) + 0x50);
            sp30.x = o->actor.unk30 / 3.0f + func_80147000((u32)(o->actor.unk30 / 2.0f));
            if (func_80147000(2)) {
                sp30.x = -sp30.x;
            }
            sp30.y = o->actor.unk30 / 3.0f + func_80147000((u32)(o->actor.unk30 / 2.0f));
            if (func_80147000(2)) {
                sp30.y = -sp30.y;
            }
            sp30.z = o->actor.unk30 / 3.0f + func_80147000((u32)(o->actor.unk30 / 2.0f));
            if (func_80147000(2)) {
                sp30.z = -sp30.z;
            }
            VADD(&sp40, &o->actor.unk34, &sp30);
            for (i = 0; i < 6; i++) {
                sp30.x = func_80147000(0x15) - 10;
                sp30.y = func_80147000(0x15) - 10;
                sp30.z = func_80147000(0x15) - 10;
                e = func_801AA5BC(4);
                e->actor.unk34 = sp40;
                e->actor.unk58 = sp30;
                func_801A96A8(e, 0, 0);
                func_801A8E54(e);
                e->unk118 = func_80147000(0x100) + 0x138;
                e->unk11A = func_80147000(0x38) + 0x164;
                e->unk150 = func_80147000(0x100) + 0x138;
                e->unk152 = func_80147000(0x38) + 0x164;
                e->actor.unk28 &= ~0x20000;
            }
        }
        o->actor.unk58.y -= D_801ED680 / 10.0f;
        o->actor.unk58.x *= 0.6;
        o->actor.unk58.z *= 0.6;
        o->actor.unk78.z += 0.01;
        o->ai.unk194 = 5;
        if (o->unk2C8[0].handle != 0) {
            if (func_80147000(0x28) < 4) {
                func_80178704(&o->unk2C8[0]);
            }
        } else if (func_80147000(0x28) < 4) {
            func_801785E0(&o->unk2C8[0], 0x153, 0xA0, &o->actor.unk34, 0x50);
        }
        if (o->actor.unk34.y <= o->actor.unk30 * 3.0f / 4.0f) {
            func_80195D50(o);
        }
        return;
    }
    for (i = 0; i < 3; i++) {
        if (D_8029F144[i] != 0) {
            D_8029F144[i]--;
        }
        if (D_8029F140[i] != 0 && D_8029F140[i] < 3) {
            if (D_8029F140[i] == 1 || func_80147000(0x14) < 7) {
                e = func_801AA5BC(0x11);
                e->actor.unk34 = o->actor.unkD8->unk58[i + 1].unk00;
                e->actor.unk34.y += 90.0f;
                e->actor.unk58.x = o->actor.unk58.x + (func_80147000(4) - 2) * 2;
                e->actor.unk58.z = o->actor.unk58.z + (func_80147000(4) - 4);
                e->actor.unk58.y = o->actor.unk58.y + 12.0f;
                func_801A96A8(e, 0, 0);
                e->unk104 = e->unk106 = e->unk118 = e->unk11A = (func_80147000(0x38) + 0x9C) * 3;
                func_801A8E54(e);
            }
        }
    }
    if (o->ai.unk19E != 0) {
        o->actor.unk58.y += func_80149724(o->ai.unk19E, 0.0f, D_8029F14C);
    }
    if (o->ai.unk170 == 1) {
        if (o->ai.unk19E == 0) {
            func_8010EEF8("panel.ndo", 0.0f, 0.0f, -300.0f, 0.0f, 3.1415927f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
            o->ai.unk19E = 8;
            D_8029F14C = 0;
            D_8029F150 = 0;
            D_8029F154 = 0;
            o->ai.unk18C = 5.0f;
        }
        D_8029F150++;
        D_802996E8[0].actor.unkDC->unk0C = MIN(D_8029F150 / 40.0f, D_802996E8[0].actor.unkDC->unk48[5].unk04);
    }
    for (D_8029F148 = 0; D_8029F148 < 2; D_8029F148++) {
        if (D_8029F144[D_8029F148] != 0) {
            func_8017DBA0(D_8029F148 + 1)->unk38->unk50 = -3;
            func_8017DBA0(D_8029F148 + 4)->unk38->unk50 = -3;
        } else {
            pl1 = func_8017DBA0(D_8029F148 + 1);
            pl2 = func_8017DBA0(D_8029F148 + 4);
            if (pl1->unk38->unk50 > 0 || pl2->unk38->unk50 > 0) {
                pl1->unk38->unk50 = -3;
                pl2->unk38->unk50 = -3;
                D_8029F144[D_8029F148] = 0x14;
                if (D_8029F148 == 0) {
                    o->actor.unk90[1] = 0.3f;
                    o->actor.unk78.y = func_801496C8(o->actor.unk78.y + 0.35);
                } else {
                    o->actor.unk90[1] = -0.3f;
                    o->actor.unk78.y = func_801496C8(o->actor.unk78.y - 0.35);
                }
                D_8029F140[D_8029F148]--;
                if (D_8029F140[D_8029F148] == 0) {
                    if (o->actor.unkDC->unk02 >= 5 && o->actor.unkDC->unk02 <= 6 && o->actor.unkDC->unk08 == 0) {
                        o->actor.unkDC->unk08 = 1;
                    }
                    for (i = 0; i < 10; i++) {
                        e = func_801AA5BC(4);
                        e->actor.unk34 = pl1->act.unk34;
                        e->actor.unk58.x = (pl1->act.unk34.x - o->actor.unk34.x) / 8.0f + func_80147000(0x1F) - 15.0f;
                        e->actor.unk58.y = func_80147000(0x1F) - 15;
                        e->actor.unk58.z = func_80147000(0x1F) - 15;
                        func_801A96A8(e, 0, 0);
                        func_801A8E54(e);
                        e->unk118 = func_80147000(0x100) + 0x138;
                        e->unk11A = func_80147000(0x38) + 0x164;
                        e->unk150 = func_80147000(0x100) + 0x138;
                        e->unk152 = func_80147000(0x38) + 0x164;
                        e->actor.unk28 &= ~0x20000;
                    }
                    func_80178134(0x6A, &pl1->act.unk34, 0x64, 0x80);
                    o->actor.unkD8->unk58[D_8029F148 + 1].unk20 = o->actor.unkD8->unk58[D_8029F148 + 1].unk21 = 0;
                    o->actor.unkD8->unk58[D_8029F148 + 4].unk20 = o->actor.unkD8->unk58[D_8029F148 + 4].unk21 = 0;
                    VSUB(&pl1->act.unk58, &pl1->act.unk34, &o->actor.unk34);
                    VSCALE(&pl1->act.unk58, 0.2);
                    pl1->act.unk58.y += 10.0f;
                    func_80162B60(&pl1->act);
                    pl1->act.unkAC.w = 0.4f;
                    pl1->unk2C->unk6C = 1.0f;
                    VSUB(&pl2->act.unk58, &pl2->act.unk34, &o->actor.unk34);
                    VSCALE(&pl2->act.unk58, 0.18);
                    pl2->act.unk58.y += 6.0f;
                    func_80162B60(&pl2->act);
                    pl2->act.unkAC.w = 0.4f;
                    pl2->unk2C->unk6C = 1.0f;
                    o->actor.unkD4->unk30 = 0x14;
                    o->actor.unkD4->unk00--;
                    func_80178134(0x63, &pl1->act.unk34, 0xB4, 0xC8);
                } else {
                    func_80178134(0x79, &pl1->act.unk34, 0xDC, 0x3C);
                }
            }
        }
    }
    if (o->ai.unk19E != 0 && (D_802004E0 & 1)) {
        sp30.x = 80.0f;
        sp30.y = -100.0f;
        sp30.z = 0.0f;
        func_801490AC(&sp30, &sp30, D_801F0224);
        sp40.x = 0.0f;
        sp40.y = -20.0f;
        sp40.z = 0.0f;
        VADD(&sp30, &sp30, &o->actor.unk34);
        VADD(&sp40, &o->actor.unk58, &sp40);
        D_801F0224 += 0.4;
        p = func_801B66D4(0x15, &sp30, &sp40, 0, 0);
        if (p != NULL) {
            c = func_80147000(5);
            p->unk105 = D_801F020C[c][0];
            p->unk106 = D_801F020C[c][1];
            p->unk107 = D_801F020C[c][2];
            p->unk114 *= 5;
            p->unk116 *= 5;
            p->unk100 *= 5;
            p->unk102 *= 5;
        }
        sp30.x = -80.0f;
        sp30.y = -100.0f;
        sp30.z = 0.0f;
        func_801490AC(&sp30, &sp30, D_801F0224);
        VADD(&sp30, &sp30, &o->actor.unk34);
        p = func_801B66D4(0x15, &sp30, &sp40, 0, 0);
        if (p != NULL) {
            c = func_80147000(5);
            p->unk105 = D_801F020C[c][0];
            p->unk106 = D_801F020C[c][1];
            p->unk107 = D_801F020C[c][2];
            p->unk114 *= 5;
            p->unk116 *= 5;
            p->unk100 *= 5;
            p->unk102 *= 5;
        }
    }
    if (o->ai.unk188 != 0) {
        o->ai.unk194 = 3;
        if (o->ai.unk188 <= D_801F021C) {
            if (o->ai.unk188 >= 0x8D) {
                o->ai.unk18C = 5.0f;
                o->unk2C8[0].unk04 = MAX(0x14, o->unk2C8[0].unk04 - 2);
                o->actor.unk28 |= 0x1000000;
                sp30.x = o->actor.unk34.x;
                sp30.y = 2000.0f;
                sp30.z = o->actor.unk34.z;
                func_80193298(o, &sp30, 100.0f, 2);
            } else {
                o->unk2C8[0].unk04 = MIN(o->unk2C8[0].unk04 + 2, 0xA0);
                o->actor.unkD0->unk04 = 10.0f;
                o->actor.unk28 &= ~0x1000000;
                sp30.x = o->actor.unk34.x;
                sp30.y = 350.0f;
                sp30.z = o->actor.unk34.z;
                if (func_80193298(o, &sp30, 100.0f, 2)) {
                    o->ai.unk188 = 1;
                }
                D_8029F14C = 0;
            }
        }
        o->ai.unk188--;
        if (o->ai.unk188 == 0) {
            o->actor.unkD0->unk04 = 5.0f;
        }
    }
    if (o->ai.unk188 >= 0x3C) {
        return;
    }
    if (o->ai.unk194 != 0) {
        VSUB(&sp30, &D_802902D8.unk34, &o->actor.unk34);
        o->actor.unk84.y = func_801496C8(func_80147460(sp30.x, sp30.z));
    }
    if (D_801E7530[0].unk12 != 0) {
        return;
    }
    switch (o->actor.unkDC->unk02) {
    case 5:
    case 6:
        if (o->actor.unkDC->unk08 == 1) {
            if ((o->actor.unkD4->unk00 == 1 && (D_802004E0 & 1) == 0) || o->actor.unkDC->unk0C == 0.0f || (D_802004E0 % 20 == 0 && func_80147000(0x32) < 0x28)) {
                o->actor.unkDC->unk08 = 0;
                if (o->actor.unkD4->unk00 == 1 || func_80147000(10) < 5) {
                    o->ai.unk1A5 = 0;
                    if (o->actor.unkD4->unk00 == 1 && o->ai.unk18C == 0.0f) {
                        func_80133998(o, 0xB, 0, 0.0f < o->actor.unkDC->unk0C, 0.0f);
                        func_80133998(o, func_80147000(2) + 5, 1, 1, 0.0f);
                    } else {
                        if (o->ai.unk18C != 0.0f) {
                            o->ai.unk18C -= 1.0f;
                        }
                        func_80133998(o, 0xC, 0, 0.0f < o->actor.unkDC->unk0C, 0.0f);
                        if (o->actor.unkD4->unk00 >= 2 && func_80147000(10) < 6) {
                            func_80133998(o, func_80147000(2) + 5, 1, 1, 0.0f);
                        }
                    }
                } else if (func_80147000(10) < 5 && D_8029F140[0] != 0 && D_8029F140[1] != 0) {
                    func_80133998(o, 0xA, 0, 0.0f < o->actor.unkDC->unk0C, 0.0f);
                    func_80133998(o, func_80147000(2) + 5, 1, 1, 0.0f);
                } else {
                    if (D_8029F140[0] != 0) {
                        func_80133998(o, 0, 0, 0.0f < o->actor.unkDC->unk0C, 0.0f);
                    }
                    if (D_8029F140[1] != 0) {
                        func_80133998(o, 1, 0, 0.0f < o->actor.unkDC->unk0C || D_8029F140[0] != 0, 0.0f);
                    }
                    func_80133998(o, func_80147000(2) + 5, 1, 1, 0.0f);
                }
            }
        }
        break;
    case 11:
        if (func_801A2944(178.0f, o)) {
            func_80178134(0x78, &o->actor.unk34, 0x8C, 0x32);
        }
        if (func_801A2944(210.0f, o)) {
            func_80178134(0x78, &o->actor.unk34, 0x8C, 0x32);
            o->ai.unk188 = D_801F021C + 1;
        }
        if (func_801A2944(198.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            o->ai.unk1A4 = 2;
            func_801A9054(o, 0x1C, 0);
            func_80178134(0x5D, &o->actor.unk34, 0x8C, 0x32);
        }
        break;
    case 12:
        if (func_801A2944(156.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            o->ai.unk1A4 = 1;
            func_801A9054(o, 0x1B, 0);
            func_80178134(0x54, &o->actor.unk34, 0x8C, 0x32);
        }
        if (o->actor.unkDC->unk10 == -1) {
            if (o->actor.unkDC->unk04 == 0xD || 175.5 <= o->actor.unkDC->unk4C) {
                o->actor.unkDC->unk02 = 5;
                o->actor.unkDC->unk0C = 0.0f;
                o->actor.unkDC->unk08 = 1;
            }
        }
        break;
    case 10:
        if (func_801A2944(65.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            if (D_8029F140[0] != 0 && D_8029F140[1] != 0) {
                o->ai.unk1A4 = 2;
                o->ai.unk1A5 = 0;
            } else {
                o->ai.unk1A4 = 1;
                if (D_8029F140[0] != 0) {
                    o->ai.unk1A5 = 0;
                } else {
                    o->ai.unk1A5 = 1;
                }
            }
            func_801A9054(o, 0x1A, 0);
            func_80178134(0x6A, &o->actor.unk34, 0xFA, 0x50);
        }
        break;
    case 0:
        if (func_801A2944(93.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            if (D_8029F140[0] != 0) {
                o->ai.unk1A4 = 1;
                o->ai.unk1A5 = 0;
                func_801A9054(o, 0x1A, 0);
                func_80178134(0x6A, &o->actor.unk34, 0x8C, 0x50);
            }
        }
        break;
    case 1:
        if (func_801A2944(121.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            if (D_8029F140[1] != 0) {
                o->ai.unk1A4 = 1;
                o->ai.unk1A5 = 1;
                func_801A9054(o, 0x1A, 0);
                func_80178134(0x6A, &o->actor.unk34, 0x8C, 0x50);
            }
        }
        break;
    }
}
