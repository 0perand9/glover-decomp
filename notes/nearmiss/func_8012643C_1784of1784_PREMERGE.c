/* CHECKPOINT, taken before merging main @ 1615a0e (the header round that
 * replaces this file's private Plat with the shared one).
 *
 * func_8012643C scores 1784/1784 in the scratch build (whole-TU score, rcmp
 * FULL resolved) with the block below in place of its GLOBAL_ASM pragma. Not
 * landed yet: no linked `make verify` has been run on it. What it needs
 * besides the block:
 *  - the private Plat's pad40[0x40] split to reach the pointer at +0x54
 *    (`Port *unk54`: s16 at +0x02, Vec3f at +0x04, s16 at +0x14, as
 *    src/code_80179810.c has it) -- after the merge this is the shared Plat's
 *    member, whatever it is called there;
 *  - D_801E7665, D_801E7666, D_801E7667 in linker_scripts/hardcoded_syms.txt
 *    (the ROM reaches them as D_801E7664 + 1..3 and never through a shared
 *    base register, which a struct or an array would give: four u8 scalars);
 *  - the D_801010C0 ("%s") alias out of hardcoded_syms.txt.
 */
typedef struct Slot {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8  pad14[0x79];
    /* 0x8D */ u8  unk8D;
} Slot;

extern u8     D_801E7664;
extern u8     D_801E7665;
extern u8     D_801E7666;
extern u8     D_801E7667;
extern u8     D_801F21A1;
extern Slot  *D_801E7650;
extern Slot  *D_801E7654;
extern s32    D_801E765C;
extern f32    D_801E7660;
extern s16    D_801E76DC;
extern s16    D_801FA754;
extern s32    D_801E589C;
extern s32    D_801F8448;
extern s32    D_801F844C;
extern s32    D_801F8450;
extern Plat  *D_801F8454;
extern u8     D_801F8458[2];
extern u8     D_801F845C[4];
extern u8     D_801F8460;
extern u8     D_801F8464;
extern u8     D_801F2198[];
extern char  *D_801EAB48[];
extern char  *D_801EACE4[5][3];

void  func_8014ED9C(Slot *arg0);
Slot *func_8014E9F4(s32 x, s32 y, f32 arg2, f32 arg3, s32 kind, s32 force);
void  func_8014AB20(ObjB *node);
s32   func_801BB710(void);

void func_8012643C(void) {
    char buf[24];
    Plat *p;
    s32 i;
    s32 k;
    s32 t1;
    s32 t2;
    s16 y;
    u8 alpha;

    if (D_801EC7D2 != 0 || (D_801E7530[0].unk54 & 1)) {
        if (D_801E76DC == 0 && D_801F20F0 == 0 && D_801E7470 == 0 &&
            (D_801EAA44[D_801EAB24].unk11 != 2 || D_801FA754 != 0)) {
            D_801E7658 *= 0.9;
        }
        D_801E765A *= 0.9;
        func_801C066C(2, D_801E7658);
        func_8012A850();
    } else {
        t1 = D_801E65C0 * 0x7FFF / 160;
        t2 = D_801E65C4 * 0x7FFF / 160;
        D_801E765A += (t1 - D_801E765A) * 0.1;
        D_801E7658 += (t2 - D_801E7658) * 0.1;
        func_801C066C(2, D_801E7658);
        func_801C066C(1, D_801E765A);
    }
    if (D_801EC7D3 == 0) {
        return;
    }
    func_80145680(1);
    if (D_801E7650 != NULL) {
        func_8014ED9C(D_801E7650);
    }
    if (D_801E7654 != NULL) {
        func_8014ED9C(D_801E7654);
    }
    if (D_801E765C == 0) {
        func_8012C2B0(D_801F2198, 0xFF, 8);
        D_801F21A1 = 0;
        D_801E7654 = NULL;
        D_801E7650 = NULL;
        D_801F8460 = 1;
        D_801F845C[0] = 0;
        if (D_801EAA44[D_801EAB24].unk11 == 2 ||
            (D_801E7530[0].unk01 != 13 && D_801E7530[0].unk01 != 18 && D_801E7530[0].unk01 != 23 &&
             D_801E7530[0].unk01 != 28 && D_801E7530[0].unk01 != 33 && D_801E7530[0].unk12 == 0 &&
             D_801E7530[0].unk01 != 14 && D_801E7530[0].unk01 != 19 && D_801E7530[0].unk01 != 24 &&
             D_801E7530[0].unk01 != 29 && D_801E7530[0].unk01 != 34 && D_801E7530[0].unk01 != 41 &&
             (D_802902D8.unkD8->unk188 != 0 || D_8029F978.unk2C == &D_802902D8) &&
             D_8028FBD8.unk1E == 0 && D_8029F468.unk00 == 0 &&
             (D_801EFCFC != 0 || D_8029F978.unkD8->unk188 != 0 ||
              ((D_8029F978.unk28 & 0x200000) && D_8029F978.unkD4->unk09 != 0)))) {
            D_801F8458[0] = 1;
            D_801F845C[D_801F8460++] = 1;
        } else {
            D_801F8458[0] = 0;
        }
        if (D_801E589C == 0 && !(D_801E7530[0].unk01 >= 0 && D_801E7530[0].unk01 < 8)) {
            D_801F8458[1] = 1;
            D_801F845C[D_801F8460++] = 2;
        } else {
            D_801F8458[1] = 0;
        }
        D_801F845C[D_801F8460++] = 3;
        switch (D_801F8460) {
        case 2:
            D_801F8464 = 90;
            break;
        case 3:
            D_801F8464 = 80;
            break;
        case 4:
            D_801F8464 = 70;
            break;
        }
        D_801E7667 = 0;
        D_801EC7D2 = 1;
        D_801E7665 = 0;
        D_802AA828.unk0C = D_802AA828.unk10 = D_802AA720.unk0C = D_802AA720.unk10 = 0.0f;
        func_8014AB20(&D_802AA828);
        D_802AA720.unk18 = 0;
        D_802AA720.unk1C = 0;
        D_802AA828.unk18 = 0;
        D_802AA828.unk1C = 0;
        D_802AA828.unk23 = 200;
        D_802AA828.unk20 = 0;
        D_802AA828.unk21 = 200;
        D_802AA828.unk22 = 0;
        D_801E7664 = 0;
        D_801F844C = 0;
        D_801E7660 = 0.5f;
        for (p = D_802904D4.unk00; p != &D_802904D4; p = p->unk00) {
            if (p->unk54 != NULL && (p->unk54->unk14 == 0 || (D_80297BEC & 4))) {
                if (D_8028FBD8.unk508 == p) {
                    D_801F8448 = D_801F844C;
                }
                D_801F844C++;
            }
        }
        D_801F8450 = 0;
        D_801F8454 = D_8028FBD8.unk508;
    }
    if (D_801E765C > 6 && D_801E765C < 1000 && func_80128F0C() == 0 && D_801E7530[0].unk01 != 40 &&
        (u8)func_801BB710() != 0) {
        D_801E765C = 1000;
        if (D_801E7650 != NULL) {
            D_801E7650->unk8D &= ~8;
        }
        if (D_801E7654 != NULL) {
            D_801E7654->unk8D &= ~8;
        }
        D_801E7667 = 0;
    }
    if (D_801F8450 == 0) {
        if (D_801E7665 == 1 && D_801F844C >= 2 && D_801EAA44[D_801EAB24].unk11 != 2) {
            if (D_801FAA90[D_80202218].stickX >= 40) {
                func_801793DC(0xB4, 100, 0x80, 0x80);
                D_801F8448 = (D_801F8448 + 1) % D_801F844C;
                D_801F8450 = 5;
                p = &D_802904D4;
                for (i = 0; i < D_801F8448 + 1; i++) {
                    for (p = p->unk00; p != &D_802904D4; p = p->unk00) {
                        if (p->unk54 != NULL && (p->unk54->unk14 == 0 || (D_80297BEC & 4))) {
                            break;
                        }
                    }
                }
                D_801F8454 = p;
            }
            if (D_801FAA90[D_80202218].stickX < -39) {
                func_801793DC(0xB4, 100, 0x80, 0x80);
                D_801F8448 = (D_801F8448 + D_801F844C - 1) % D_801F844C;
                D_801F8450 = 5;
                p = &D_802904D4;
                for (i = 0; i < D_801F8448 + 1; i++) {
                    for (p = p->unk00; p != &D_802904D4; p = p->unk00) {
                        if (p->unk54 != NULL && (p->unk54->unk14 == 0 || (D_80297BEC & 4))) {
                            break;
                        }
                    }
                }
                D_801F8454 = p;
            }
        }
    }
    if (D_801F8450 > 0) {
        D_801F8450--;
    }
    if (D_801E765C < 6) {
        D_802AA720.unk0C += 26.0f;
        D_802AA720.unk10 += 18.0f;
        D_802AA720.unk18 += 0xE9;
        D_802AA720.unk1C += (D_801F8460 * 0x80 + 0x200) / 6;
        D_802AA828.unk0C += 26.0f;
        D_802AA828.unk10 += 18.0f;
        D_802AA828.unk18 += 0x3A5;
        D_802AA828.unk1C += (D_801F8460 * 0x80 + 0x200) * 4 / 6;
    } else if (D_801E765C < 12) {
        D_801E7664 += 0x2A;
        D_802AA720.unk0C = 160.0f;
        D_802AA720.unk10 = 110.0f;
        D_802AA720.unk18 = 0x578;
        D_802AA720.unk1C = D_801F8460 * 0x80 + 0x200;
        D_802AA828.unk0C = 160.0f;
        D_802AA828.unk10 = 110.0f;
        D_802AA828.unk18 = 0x15E0;
        D_802AA828.unk1C = (D_801F8460 * 0x80 + 0x200) * 4;
    }
    y = D_801F8464;
    func_80145680(0);
    func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, D_801E7664, 1.0f, 1.0f, 1, D_801EAB48[D_801E7530[0].unk56], 1);
    func_80145680(1);
    y += 30;
    if (D_801E7665 == 0 && !(D_80201004 & 4)) {
        alpha = D_801E7664 >> 1;
    } else {
        alpha = D_801E7664;
    }
    func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801E7665 == 0) ? 1.0f : 0.8f,
                  (D_801E7665 == 0) ? 1.0f : 0.8f, 1, D_801EACE4[0][D_801E7530[0].unk56], 1);
    y += 20;
    if (D_801F8458[0] != 0) {
        if (D_801F845C[D_801E7665] == 1 && !(D_80201004 & 4)) {
            alpha = D_801E7664 >> 1;
        } else {
            alpha = D_801E7664;
        }
        k = (D_801EAA44[D_801EAB24].unk11 == 2) ? 4 : 1;
        if (D_801F844C >= 2 && k == 1) {
            sprintf(buf, "%s %d/%d", D_801EACE4[1][D_801E7530[0].unk56], D_801F8448 + 1, D_801F844C);
        } else {
            sprintf(buf, "%s", D_801EACE4[k][D_801E7530[0].unk56]);
        }
        func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801F845C[D_801E7665] == 1) ? 1.0f : 0.8f,
                      (D_801F845C[D_801E7665] == 1) ? 1.0f : 0.8f, 1, buf, 1);
        y += 20;
    }
    if (D_801F8458[1] != 0) {
        if (D_801F845C[D_801E7665] == 2 && !(D_80201004 & 4)) {
            alpha = D_801E7664 >> 1;
        } else {
            alpha = D_801E7664;
        }
        if (D_801EAA44[D_801EAB24].unk11 == 2) {
            func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801F845C[D_801E7665] == 2) ? 1.0f : 0.8f,
                          (D_801F845C[D_801E7665] == 2) ? 1.0f : 0.8f, 1, D_801EADC8[D_801E7530[0].unk56],
                          1);
        } else {
            func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801F845C[D_801E7665] == 2) ? 1.0f : 0.8f,
                          (D_801F845C[D_801E7665] == 2) ? 1.0f : 0.8f, 1,
                          D_801EACE4[2][D_801E7530[0].unk56], 1);
        }
        y += 20;
    }
    if (D_801F845C[D_801E7665] == 3 && !(D_80201004 & 4)) {
        alpha = D_801E7664 >> 1;
    } else {
        alpha = D_801E7664;
    }
    func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801F845C[D_801E7665] == 3) ? 1.0f : 0.8f,
                  (D_801F845C[D_801E7665] == 3) ? 1.0f : 0.8f, 1, D_801EACE4[3][D_801E7530[0].unk56], 1);
    if (D_801FAA90[D_80202218].unk036[3] != 0 && D_801E765C > 12 && D_801E765C < 1000) {
        D_801E765C = 1000;
        D_801E7667 = 0;
        if (D_801E7650 != NULL) {
            D_801E7650->unk8D &= ~8;
        }
        if (D_801E7654 != NULL) {
            D_801E7654->unk8D &= ~8;
        }
    }
    if (D_801FAA90[D_80202218].unk036[0] != 0 && D_801E765C > 12 && D_801E765C < 1000) {
        func_801793DC(0xB5, 100, 0x80, 0x80);
        D_801FAA90[D_80202218].unk060[0] = 1;
        D_801E7666 = 0;
        D_801FAA90[D_80202218].unk0E0[0] = 99999;
        switch (D_801F845C[D_801E7665]) {
        case 0:
            D_801E765C = 1000;
            break;
        case 1:
            if (D_801EAA44[D_801EAB24].unk11 == 2) {
                if (D_801E7667 != 0) {
                    if (D_801E7667 == 1) {
                        D_801E765C = 1000;
                        D_80290188[2] = D_801E7500[D_801EAA44[D_801EAB24].unk11].unk00;
                        D_80290188[3] = 3;
                        func_80128DF8(0x18, 1, 0);
                        D_80299398 = 0;
                        D_80290188[0] = 0;
                        D_801E7667 = 0;
                    } else {
                        D_801E7667 = 0;
                        if (D_801E7650 != NULL) {
                            D_801E7650->unk8D &= ~8;
                        }
                        if (D_801E7654 != NULL) {
                            D_801E7654->unk8D &= ~8;
                        }
                    }
                } else {
                    D_801E7650 = func_8014E9F4(120, y - 40, 0.0f, 0.0f, 4, 1);
                    D_801E7654 = func_8014E9F4(200, y - 40, 0.0f, 0.0f, 5, 1);
                    D_801E7667 = 1;
                }
            } else {
                D_8028FBD8.unk508 = D_801F8454;
                D_8028FBD8.unk508->unk54->unk02 = 0x41;
                if (D_801F8454->unk54->unk14 != 0) {
                    D_801F8454->unk54->unk04 = D_801F8454->act.unk34;
                    D_801F8454->unk54->unk04.z += 100.0f;
                }
                D_801E765C = 1000;
            }
            break;
        case 2:
            if (D_801E7667 != 0) {
                if (D_801E7667 == 1) {
                    D_801E765C = 1000;
                    func_80128DF8(0xD, 1, 0);
                    D_80290188[3] = 3;
                    D_801E7667 = 0;
                } else {
                    D_801E7667 = 0;
                    if (D_801E7650 != NULL) {
                        D_801E7650->unk8D &= ~8;
                    }
                    if (D_801E7654 != NULL) {
                        D_801E7654->unk8D &= ~8;
                    }
                }
            } else {
                D_801E7650 = func_8014E9F4(120, y - 20, 0.0f, 0.0f, 4, 1);
                D_801E7654 = func_8014E9F4(200, y - 20, 0.0f, 0.0f, 5, 1);
                D_801E7667 = 1;
            }
            break;
        case 3:
            if (D_801E7667 != 0) {
                if (D_801E7667 == 1) {
                    D_801E765C = 1000;
                    func_80128DF8(0xF, 1, 0);
                    D_801E765C = 0;
                    D_801EC7D3 = 0;
                    D_801EC7D2 = 0;
                    D_801E7667 = 0;
                    D_802004E0 = 0;
                    D_801E747C = 0;
                    return;
                } else {
                    D_801E7667 = 0;
                    if (D_801E7650 != NULL) {
                        D_801E7650->unk8D &= ~8;
                    }
                    if (D_801E7654 != NULL) {
                        D_801E7654->unk8D &= ~8;
                    }
                }
            } else {
                D_801E7650 = func_8014E9F4(100, y, 0.0f, 0.0f, 4, 1);
                D_801E7654 = func_8014E9F4(220, y, 0.0f, 0.0f, 5, 1);
                D_801E7667 = 1;
            }
            break;
        }
    }
    if (!(D_801E765C >= 100 && D_801E765C < 1000)) {
        D_801E765C++;
    }
    if (D_801E765C >= 1000 && D_801E765C < 1007) {
        D_801E7664 -= 0x2A;
    }
    if (D_801E765C >= 1007) {
        D_802AA720.unk0C += 26.0f;
        D_802AA720.unk10 += 20.0f;
        D_802AA720.unk18 -= 0xE9;
        D_802AA720.unk1C -= (D_801F8460 * 0x80 + 0x200) / 6;
        D_802AA828.unk0C += 26.0f;
        D_802AA828.unk10 += 20.0f;
        D_802AA828.unk18 -= 0x3A5;
        D_802AA828.unk1C -= (D_801F8460 * 0x80 + 0x200) * 4 / 6;
        D_801E7664 = 0;
        D_801F21A1 = 0;
        func_8012C2B0(D_801F2198, 0xFF, 8);
    }
    if (D_801E765C == 1012) {
        D_801EC7D3 = 0;
        D_801EC7D2 = 0;
        func_8014AAB8(&D_802AA720);
        func_8014AAB8(&D_802AA828);
        D_801E765C = 0;
    }
    if (D_801E7667 == 0) {
        if (D_801FAA90[D_80202218].stickY > 50) {
            if (D_801E7666 == 0) {
                if (D_801E7665 != 0) {
                    D_801E7665--;
                    func_801793DC(0xB3, 100, 0x80, 0x80);
                }
            }
            D_801E7666 = 1;
        } else if (D_801FAA90[D_80202218].stickY < -50) {
            if (D_801E7666 == 0) {
                if (D_801E7665 < D_801F8460 - 1) {
                    D_801E7665++;
                    func_801793DC(0xB3, 100, 0x80, 0x80);
                }
            }
            D_801E7666 = 1;
        } else {
            D_801E7666 = 0;
        }
    } else {
        if (D_801E7650 != NULL) {
            D_801E7650->unk10 = y + func_80149724(1.0f, D_80201004 / 2, 0) * 6.0f;
        }
        if (D_801E7654 != NULL) {
            D_801E7654->unk10 = y + func_80149724(1.0f, D_80201004 / 2, 0) * 6.0f;
        }
        if (D_801F845C[D_801E7665] == 2) {
            if (D_801E7650 != NULL) {
                D_801E7650->unk10 -= 20.0f;
            }
            if (D_801E7654 != NULL) {
                D_801E7654->unk10 -= 20.0f;
            }
        }
        if (D_801F845C[D_801E7665] == 1) {
            if (D_801E7650 != NULL) {
                D_801E7650->unk10 -= 40.0f;
            }
            if (D_801E7654 != NULL) {
                D_801E7654->unk10 -= 40.0f;
            }
        }
        if (D_801E7667 == 2) {
            if (D_801E7650 != NULL) {
                D_801E7650->unk0C = 400.0f;
            }
            if (D_801E7654 != NULL) {
                D_801E7654->unk0C = 220.0f;
            }
        }
        if (D_801E7667 == 1) {
            if (D_801E7650 != NULL) {
                D_801E7650->unk0C = 220.0f;
            }
            if (D_801E7654 != NULL) {
                D_801E7654->unk0C = 400.0f;
            }
        }
        if ((D_801FAA90[D_80202218].stickX > 50 || D_801FAA90[D_80202218].stickY < -50) &&
            D_801E7667 == 1) {
            D_801E7667 = 2;
            func_801793DC(0xB3, 100, 0x80, 0x80);
        }
        if ((D_801FAA90[D_80202218].stickX < -50 || D_801FAA90[D_80202218].stickY > 50) &&
            D_801E7667 == 2) {
            D_801E7667 = 1;
            func_801793DC(0xB3, 100, 0x80, 0x80);
        }
    }
    func_80145680(0);
}
