/*
 * func_801AEE04 (src/code_801AE510.c) -- WORK IN PROGRESS, first full transcription.
 * 1996/2038 LCS under try_match (-O2 -G0), built 2034 insns for 2038; only the speed clamp at 0x801B08E4..0x801B09D4 is left.
 * Scored against a prefix of src/code_801AE510.c (everything above the #ident
 * pair) with ActCol.unk058 as Hit[8], and a copy of include/structs.h in which
 * Unk164.unk108 is f32 and unk11C is two s32 (unk11C, unk120).
 * The remaining diff and the diagnosis are added as the segments are closed.
 */

void func_801AE2E8();
void func_8017479C(void);
f32 sqrtf(f32 x);
void func_801B10B8(Actor *a, Vec3f *dir, f32 speed, f32 max);
#define CLAMP(x, lo, hi) MIN(MAX(lo, x), hi)
extern f32 D_801F1A94;
extern s16 D_801F1AA4;
extern s16 D_801F1AA8[];
extern s16 D_801F1AB8[];
extern f32 D_801F1AC8;
extern f32 D_801F1ACC;
extern f32 D_801F1AD0;
extern f32 D_801F1AD4;
extern f32 D_801F1AD8[3];
extern s32 D_801F1AE4;
extern Vec3f D_801EFCCC;
extern s32 D_8028F1FC[];
extern u8 D_801F21A0;
extern Vec3f D_801EFDE8[];
extern u32 D_80297BEC;
struct PlatRest {
    /* 0x00 */ u8  pad00[2];
    /* 0x02 */ s16 unk02;
};

void func_801AEE04(void) {
    Vec3f v;
    Vec3f w;
    Pcl *p;
    s32 i;
    s32 n;
    Vec3f *d;
    f32 f;
    f32 len;

    if (D_801F1A90 != D_801F1A94) {
        D_801F1A90 += (D_801F1A94 - D_801F1A90) / 4.0f;
    }
    if (D_80297BEC & 0x10) {
        D_801F1AA4 = 8;
    } else {
        D_801F1AA4 = -1;
    }
    if (D_8029F468.unk162 != 0) {
        D_8029F468.unk162--;
        if (D_8029F468.unk00 == 0) {
            v.x = 0.0f;
            v.y = -1.0f;
            v.z = 0.0f;
            n = MAX(D_8029F468.unk161 - 1, 0);
            func_801499A0(&v, &v, &D_8029F5D8[n].unk9C);
            v.x *= 4.0f;
            v.y *= 4.0f;
            v.z *= 4.0f;
            v.x += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            v.y += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            v.z += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            func_80148CC8(&w, &D_8029F5D8[n].unk34, &v, D_8029F978.unk30 / sqrtf(v.x * v.x + v.y * v.y + v.z * v.z));
            p = func_801B66D4(0x10, &w, &v, 0, 0);
            if (p != NULL) {
                p->unkE8.unk20 = p->unkE8.unk24.unk06 = D_8029F468.unk162 * 3 + 0x3C;
                p->unkE8.unk24.unk07 = 0;
            }
            func_80148D0C(&D_8029F978.unk58, &v, -0.05f);
            if (D_8029F978.unkD0->unk30 != 0.0f && D_802004E0 % 3 == 0 && func_80147000(10) < 7) {
                func_80149568(&v);
                func_801B10B8(&D_8029F978, &v, (f32)func_80147000(7) * 0.01 + 0.07, D_8029F978.unkD0->unk30);
            }
            D_8029F468.unk124[1].unk04 = D_8029F468.unk162 * 3;
            D_8029F468.unk124[1].unk10 = D_8029F468.unk162 + 0xA0;
        } else {
            D_8029F468.unk124[1].unk04 = D_8029F468.unk162 * 1.6 + 80.0;
            D_8029F468.unk124[1].unk10 = (D_8029F468.unk162 >> 1) + 0xC8;
        }
        func_80178760(&D_8029F468.unk124[1]);
    } else if (D_8029F468.unk124[1].handle != 0) {
        func_80178704(&D_8029F468.unk124[1]);
    }
    if (D_8029F978.unkD8->unk188 != 0 && D_8029F978.unkD8->unk054[0] != 0) {
        D_8029F468.unk124[0].unk04 = CLAMP((D_8029F978.unk74 - D_801ED680) * 5.0f, 0, 100);
        if (D_8029F468.unk124[0].unk04 > 0) {
            D_8029F468.unk124[0].unk04 = MIN(D_8029F468.unk124[0].unk04 * D_801F1AB8[D_8029F468.unk1F] / 256, 100);
        }
        D_8029F468.unk124[0].unk10 = CLAMP(D_801F1AA8[D_8029F468.unk1F] + D_8029F978.unk74 * 30.0f, 0, 254);
        if (D_8029F468.unk124[0].handle == 0) {
            func_801785E0(&D_8029F468.unk124[0], 0x67, D_8029F468.unk124[0].unk04, &D_8029F978.unk34, D_8029F468.unk124[0].unk10);
        } else {
            func_80178760(&D_8029F468.unk124[0]);
        }
    } else if (D_8029F468.unk124[0].handle != 0) {
        D_8029F468.unk124[0].unk04 -= 0x1E;
        if (D_8029F468.unk124[0].unk04 <= 0) {
            func_80178704(&D_8029F468.unk124[0]);
        } else {
            func_80178760(&D_8029F468.unk124[0]);
        }
    }
    if (D_8029F468.unk160 != 0) {
        if (D_8029F468.unk160 > 0) {
            v.x = 0.0f;
            v.y = func_80149724(5.0f, 0.0f, D_802004E0) * 5.0f;
            v.z = D_8029F978.unk30 + 4.0f;
            func_801490AC(&v, &v, D_802004E0 / D_801F1AD4);
            v.x += D_8029F978.unk34.x;
            v.y += D_8029F978.unk34.y;
            v.z += D_8029F978.unk34.z;
            w.x = 0.0f;
            w.y = 5.0f;
            w.z = 0.0f;
            p = func_801B66D4(0x15, &v, &w, 0, 0);
            if (p != NULL) {
                p->unkE8.unk34 = 0x14;
                p->unkE8.unk24.unk0E = 0x14;
                p->unkE6 = 0x14;
                p->act.unk24 = 0x14;
                p->unkE8.unk1D = func_80149724(D_801F1AD8[0], D_802004E0, 0) * 26.0f + 230.0f;
                p->unkE8.unk1E = func_80149724(D_801F1AD8[1], D_802004E0, 0) * 26.0f + 230.0f;
                p->unkE8.unk1F = func_80149724(D_801F1AD8[2], D_802004E0, 0) * 26.0f + 230.0f;
                p->act.unk28 &= ~0x800000;
                p->act.unk70 = p->act.unkD0->unk18 = 0.8f;
                p->unkE8.unk24.unk07 = 0;
                p->unkE8.unk21 |= 1;
            }
        }
        if (D_8029F468.unk160 < 0) {
            D_8029F468.unk160++;
        }
    }
    if (D_801E7530[0].unk01 == 0x1C) {
        D_801F1AC8 = 0.2f;
    } else {
        D_801F1AC8 = 0.05f;
    }
    if (D_8029F468.unk15C == 0.0f && D_8029F468.unk11C <= D_801F1AD0) {
        func_801B39DC(D_8029F468.unk1F, D_8029F468.unk120, D_8029F468.unk11C / D_801F1AD0);
    }
    D_8029F468.unk11C++;
    if (D_801EFCFC != 0) {
        D_8029F978.unk28 &= ~0x19;
        if (D_801EFCF8 == 0) {
            D_8029F978.unk34 = D_801EFCCC;
            D_8029F978.unkD4->unk18.i = D_8029F978.unkD4->unk1C = 0;
            return;
        }
    }
    if (D_801F1AD0 < D_8029F468.unk11C && !(D_80297BEC & 0x80) && D_8029F468.unk160 == 0 && D_8029F468.unk1F != 6 &&
        D_8029F978.unkD8->unk000[0] != NULL &&
        (D_8029F978.unkD8->unk000[0]->unk74 == 10 || D_8029F978.unkD8->unk000[0]->unk74 == 11) &&
        sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x + D_8029F978.unk58.z * D_8029F978.unk58.z) > 3.0f) {
        if (D_8029F468.unk15C == 0.0f) {
            func_8018C700(0xB, 1);
        } else {
            D_8029F978.unkD8->unk058[0].unk1C =
                MIN(D_8029F978.unkD8->unk058[0].unk1C + D_801F1AC8, (D_801E7530[0].unk01 == 0x1C) ? 40.0f : 18.0f);
        }
    }
    if (D_8029F468.unk15C != 0.0f) {
        D_8029F468.unk15C =
            MAX(0.01, (D_8029F978.unkD8->unk058[0].unk18 - D_801ED938[D_8029F468.unk1F].unk00) / D_801F1ACC);
        func_801B39DC(5, D_8029F468.unk1F, D_8029F468.unk15C);
        D_8029F978.unkD0->unk00 = (D_8029F978.unkD8->unk058[0].unk18 - 9.0) * 10.0 / 18.0 + 10.0;
        D_8029F978.unkD0->unk04 = 4.5 / D_8029F978.unkD8->unk058[0].unk18;
        if (D_801E7530[0].unk01 != 0x1C || (D_802902D8.unk34.z < -42.0f && D_8029F978.unk34.z < -42.0f)) {
            if ((D_8029F468.unk10C & 8) ||
                (D_8029F978.unkD8->unk000[0] != NULL &&
                 sqrtf(D_8029F978.unk64.x * D_8029F978.unk64.x + D_8029F978.unk64.y * D_8029F978.unk64.y +
                       D_8029F978.unk64.z * D_8029F978.unk64.z) > 10.0f)) {
                func_801B3EF4(1.0f, 3.0f, 1.5f);
            }
        } else {
            if (D_8029F468.unk10C & 8) {
                func_801B3EF4(1.0f, 3.0f, 1.5f);
            }
            if (D_8029F978.unkD8->unk000[0] != NULL) {
                if (sqrtf(D_8029F978.unk64.x * D_8029F978.unk64.x + D_8029F978.unk64.y * D_8029F978.unk64.y +
                          D_8029F978.unk64.z * D_8029F978.unk64.z) > 5.0f &&
                    D_8029F978.unkD8->unk000[0]->n.y < 0.5) {
                    func_80178134(0xC6, &D_8029F978.unk34, 100, 0x80);
                    func_801B362C(&D_8029F978, D_8029F460, 8, 5.0f);
                    func_8018D39C(0xB);
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_8029F978.unk34.y += 100.0f;
                    func_801B760C(&D_8029F978.unk34);
                }
            }
        }
    }
    if ((D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 0x14) && D_801FAA90[D_80202218].unk004 == 0.0f) {
        D_8029F978.unk70 = MAX(0.0f, 1.0f - (1.0f - D_8029F978.unkD0->unk18) * 4.0f);
    } else {
        D_8029F978.unk70 = D_8029F978.unkD0->unk18;
    }
    if (D_8029F468.unk16 != 0) {
        D_8029F468.unk16--;
        if (D_8029F468.unk16 == 0) {
            D_8029F978.unk2C = NULL;
        }
    }
    if (D_8029F468.unk1F == 6 && D_8029F468.unk00 == 0) {
        D_8029F978.unk26 = func_80149724(5.0f, 0.0f, D_802004E0) * 30.0f + 110.0f;
        D_8029F978.unkCC->unk0C = D_8029F978.unkCC->unk0D = (f32)D_8029F978.unk26 * 1.8;
        if (D_8029F468.unk00 == 0 && D_802004E0 % 3 == 0) {
            v.x = D_8029F978.unk34.x + func_80147000(0xF) - 7.0f;
            v.y = D_8029F978.unk34.y + func_80147000(0xF) - 7.0f;
            v.z = D_8029F978.unk34.z + func_80147000(0xF) - 7.0f;
            func_80149318(&w, &D_8029F978.unk58);
            w.y = D_8029F978.unk58.y + D_801ED680;
            func_801B66D4(10, &v, &w, 0, 0);
        }
    }
    if (D_8029F468.unk104 != 0) {
        if (D_8029F468.unk104 < 0x28) {
            D_8029F468.unk108 = MAX(0, D_8029F468.unk108 - 0.025);
        } else {
            D_8029F468.unk108 = MIN(D_8029F468.unk108 + 0.05, 1.0);
        }
        for (i = 0; i < 3; i++) {
            D_8029F978.unkD8->unk058[i + 1].unk18 =
                (D_8029F978.unkD8->unk058[i + 1].unk1C + func_80149724(i / 2 + 3, i, D_802004E0) * 1.2) *
                D_8029F978.unkBC.x * D_8029F468.unk108 / 0.05;
            (&D_8029F978.unkD8->unk058[1])[i].unk00 = D_80297940[i].unk58;
            (&D_8029F978.unkD8->unk058[1])[i].unk00.x *= D_8029F978.unkBC.x * D_8029F468.unk108 * 1.2 / 0.05;
            (&D_8029F978.unkD8->unk058[1])[i].unk00.y *= D_8029F978.unkBC.x * D_8029F468.unk108 * 1.2 / 0.05;
            (&D_8029F978.unkD8->unk058[1])[i].unk00.z *= D_8029F978.unkBC.x * D_8029F468.unk108 * 1.2 / 0.05;
            func_801499A0(&v, &(&D_8029F978.unkD8->unk058[1])[i].unk00, &D_8029F978.unk9C);
            d = &D_80297940[i].unk34;
            d->x = D_8029F978.unk34.x + v.x;
            d->y = D_8029F978.unk34.y + v.y;
            d->z = D_8029F978.unk34.z + v.z;
            D_80297940[i].unk9C = D_8029F978.unk9C;
            D_80297940[i].unkBC.x = D_80297940[i].unkBC.y = D_80297940[i].unkBC.z =
                D_8029F978.unkD8->unk058[i + 1].unk18 * 0.05 / 9.0;
        }
        D_8029F468.unk104--;
        if (D_8029F468.unk104 == 0) {
            *D_8029F438 = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029F96C = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            *D_8029F45C = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029FA5C = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            *D_8029F968 = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029F5D0 = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            D_8029F978.unkD8->unk18B = 1;
            for (i = 0; i < 3; i++) {
                func_8015CB44(&D_80297940[i]);
            }
        }
    }
    if (D_8029F468.unk020.unkC8 != NULL) {
        if (D_8029F468.unk020.unk20 - 1000 == 0xE) {
            v.x = D_802902D8.unk30 + 5.0f;
        } else {
            v.x = D_8029F978.unk30 + 6.0f;
        }
        v.y = func_80149724(D_801F1AE4, 0.0f, D_802004E0) * 4.0f;
        v.z = 0.0f;
        func_801490AC(&v, &v, -D_8029F468.unk020.unk78.y);
        if (D_8029F468.unk020.unk20 - 1000 == 0xE && D_8029F978.unk30 <= 0.1) {
            D_8029F468.unk020.unk34.x = D_802902D8.unk34.x + v.x;
            D_8029F468.unk020.unk34.y = D_802902D8.unk34.y + v.y;
            D_8029F468.unk020.unk34.z = D_802902D8.unk34.z + v.z;
        } else {
            D_8029F468.unk020.unk34.x = D_8029F978.unk34.x + v.x;
            D_8029F468.unk020.unk34.y = D_8029F978.unk34.y + v.y;
            D_8029F468.unk020.unk34.z = D_8029F978.unk34.z + v.z;
        }
        D_8029F468.unk020.unk78.y = func_801496C8(D_8029F468.unk020.unk78.y + 0.3);
        func_8015C350(&D_8029F468.unk020.unk9C, &D_8029F468.unk020.unk78.x);
        if (D_8028F1FC[D_8029F468.unk020.unk20] < 0x1E) {
            D_8029F468.unk020.unkBC.x -= 0.01;
            D_8029F468.unk020.unkBC.y -= 0.01;
            D_8029F468.unk020.unkBC.z -= 0.01;
        }
        if (D_8028F1FC[D_8029F468.unk020.unk20] >= 0x10 && !(D_802004E0 & 1)) {
            v.x = v.z = 0.0f;
            v.y = 5.0f;
            func_801AE2E8(6, &D_8029F468.unk020.unk34, &v, D_8029F468.unk020.unk20 - 1000);
        }
    }
    if (D_8029F978.unkD4->unk0C == NULL) {
        if (D_80297BEC & 0x80) {
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                D_8029F978.unkD8->unk058[0].unk18 * D_801EFDE8[D_801F21A0].x / D_801ED938[D_801F21A0].unk00;
            if (D_8028FBD8.unk508->unk54->unk02 <= 0) {
                D_8029F978.unkD8->unk058[0].unk1C = D_801ED938[D_801F21A0].unk00;
            }
        } else {
            if ((D_80297BEC & 0x200) && D_8028FBD8.unk508->unk54->unk02 <= 0 && D_80290188[19] == 0) {
                D_8029F978.unkD8->unk058[0].unk1C = 20.0f;
            }
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z = D_8029F978.unkD8->unk058[0].unk18 * 0.05 / 9.0;
        }
    }
    D_8029F978.unkCC->unk08 = D_8029F978.unkD8->unk058[0].unk18 * 0.85;
    if (D_8029F468.unk1A > 0) {
        if (D_8029F468.unk1A >= 0x32) {
            f32 spd;
            f32 lim;

            func_801963AC();
            D_8029F978.unk28 &= ~1;
            v.x = D_802902D8.unk34.x - D_8029F978.unk34.x;
            v.y = D_802902D8.unk34.y - D_8029F978.unk34.y;
            v.z = D_802902D8.unk34.z - D_8029F978.unk34.z;
            func_80149568(&v);
            v.x *= 1.5;
            v.y *= 1.5;
            v.z *= 1.5;
            D_8029F978.unk58.x += v.x;
            D_8029F978.unk58.y += v.y;
            D_8029F978.unk58.z += v.z;
            spd = sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x + D_8029F978.unk58.y * D_8029F978.unk58.y +
                        D_8029F978.unk58.z * D_8029F978.unk58.z);
            lim = 0.6f;
            if (spd > lim) {
                D_8029F978.unk58.x *= MAX(0.9, lim / spd);
                D_8029F978.unk58.y *= MAX(0.9, lim / spd);
                D_8029F978.unk58.z *= MAX(0.9, lim / spd);
            }
            D_8029F978.unk74 = sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x + D_8029F978.unk58.y * D_8029F978.unk58.y +
                                     D_8029F978.unk58.z * D_8029F978.unk58.z);
        } else {
            D_8029F468.unk1A++;
        }
    }
    if (D_8029F468.unk1E == 2) {
        if (D_8028FBD8.unk1E == 0 && D_801EC740 != 2) {
            if (D_802902D8.unkD4->unk04 != 0x2A) {
                func_80167604(0x2A);
            } else {
                func_8014B7F0(D_8028FBD8.unk568[1], &D_801EFD64[1], 0);
                D_8028FBD8.unk564 = 0;
            }
        }
        D_802902D8.unk58.y -= D_801ED680;
        if (D_8029F468.unk00 <= 0) {
            return;
        }
        D_8029F978.unk28 &= ~9;
        if (D_8029F978.unkD0->unk30 != 0.0f) {
            p = func_801B66D4(0x10, &D_8029F978.unk34, &D_8029F978.unk58, 0, 0);
            if (p != NULL) {
                p->unkE8.unk24.unk07 = 0;
                func_801492D4(&p->act.unk58);
            }
            if ((D_8029F468.unk00 & 3) == 0) {
                v.x = func_80147000(10) - 5;
                v.y = func_80147000(10) - 5;
                v.z = func_80147000(10) - 5;
                func_80149568(&v);
                func_801B10B8(&D_8029F978, &v, (f32)(func_80147000(4) + 4) / 10.0, 10.0f);
                f = (0x50 - D_8029F468.unk00) * 10;
                v.x = (func_80147000((u32)f) - f / 2.0f) / 15.0f;
                v.z = (func_80147000((u32)f) - f / 2.0f) / 15.0f;
                v.y = func_80147000((u32)f) / 50.0f;
                D_8029F978.unk58 = v;
            }
        } else {
            D_8029F978.unk34 = D_8029F978.unk40;
        }
    }
    if (D_8029F468.unk00 > 0) {
        D_8029F468.unk00--;
        if (D_8029F468.unk00 == 0) {
            func_8017479C();
        }
    }
}
