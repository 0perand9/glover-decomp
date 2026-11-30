/*
 * func_80120D18 (src/code_8011C7F0.c), the end-of-level screen: CHECKPOINT,
 * 1143/1197 LCS (built 1264 words for 1197), first complete build.
 *
 * Structure is complete and in order (the first-tick set-up with its eight
 * func_8010EEF8 calls and the seven Slide records, the slide loop, the box
 * actors, the trophy's scale, the four text lines, the stars, the exit).
 * Open at this checkpoint:
 *  - the slide loop indexes D_801F90D0[i] at every use and the ROM walks one
 *    pointer ($v1) with 0x00..0x1C off it;
 *  - the order of the ~60 record stores of the set-up block;
 *  - a few register rows in the text block.
 * Not compilable on its own: uses src/code_8011C7F0.c's types.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

typedef struct Slide {
    /* 0x00 */ f32   unk00;
    /* 0x04 */ f32   unk04;
    /* 0x08 */ f32   unk08;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ ObjB *unk14;
    /* 0x18 */ s16   unk18;
    /* 0x1A */ s16   unk1A;
    /* 0x1C */ s32   unk1C;
} Slide; /* 0x20 */

extern Slide  D_801F90D0[7];
extern ObjB   D_801F9280;
extern ObjB   D_801F94D0;
extern ObjB   D_801F9548;
extern u8     D_801F1CE4[][0x10];
extern s16    D_801E75B8[6];
extern u8     D_801E75C4;
extern s16    D_801F7F7C;
extern s32    D_801F7F80;
extern s32    D_801F7F84;
extern Actor *D_80269F40[];
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_8018E260(s32 arg0);
void func_8010EEF8(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz, f32 sx, f32 sy, f32 sz, s32 alpha);
void func_8014AA20(ObjC *node);
s32  func_8012801C(void);

void func_80120D18(void) {
    ObjC *bg;
    s32 i;
    s32 j;
    u8 r;
    u8 g;
    s32 b;
    f32 t;

    if (D_801E7530[0].unk54 & 1) {
        return;
    }
    func_8012643C();
    if (D_801E746C == 0) {
        D_801F7F84 = D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score;
        D_801F7F80 = func_8012801C();
        D_801EFC92 = 2;
        D_801F7F7C = -1;
        D_801E7530[0].unk0C = 300;
        D_801ED400.r = 0;
        D_801ED400.b = 0;
        D_801ED400.g = 0;
        D_801ED400.enable = 0;
        D_801EC7DA = 1000;
        D_802978E8.unk00.x = 5000.0f;
        if (D_801E7530[0].unk03 < 4) {
            func_8014F510(1);
        } else {
            func_8014F510(0xE);
        }
        func_80150EA4(0x46);
        func_8014D548();
        bg = func_8013FCDC(0x70, 1, "Backdrop");
        func_8014AA20(bg);
        func_8014FCF8(&bg->unk48, func_80139CA0(D_801E7390[D_801E7530[0].unk03].unk08), 1);
        bg->unk6C = bg->unk6D = bg->unk6E = bg->unk6F = 0xFF;
        bg->unk58 = 0x400;
        bg->unk5A = 0x400;
        func_801B6370();
        func_8014A50C(&D_801F92F8, "eolcl01.bmp", D_801E75B8[0] - 210, 0x3C, 2, 1);
        func_8014A50C(&D_801F9280, "trop0001.bmp", D_801E75B8[2] + 210, 0x6E, 2, 1);
        func_8014A50C(&D_801F94D0, "eolgb01.bmp", D_801E75B8[4] - 210, 0xA0, 2, 1);
        D_801F94D0.unk70 = D_801F1CE4[0];
        D_801F92F8.unk70 = D_801F1CE4[1];
        D_801F9280.unk70 = D_801F1CE4[2];
        for (i = 0; i < 7; i++) {
            D_801F90D0[i].unk08 = 0.0f;
            D_801F90D0[i].unk0C = 0;
            D_801F90D0[i].unk1A = 1;
        }
        func_8010EEF8("titleboxb.ndo", -110.0f, 150.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", -110.0f, 150.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        func_8010EEF8("titleboxb.ndo", 100.0f, 20.0f, 500.0f, 0.0f, -1.64f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", 100.0f, 20.0f, 500.0f, 0.0f, -1.64f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        func_8010EEF8("titleboxb.ndo", -120.0f, -60.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", -120.0f, -60.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        func_8010EEF8("titleboxb.ndo", 0.0f, -160.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 1.4f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", 0.0f, -160.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 1.4f, 1.4f, 0x80);
        D_801F90D0[0].unk00 = D_801E75B8[0] - 200;
        D_801F90D0[0].unk04 = 52.0f;
        D_801F90D0[0].unk10 = D_801E75B8[0];
        D_801F90D0[0].unk14 = &D_801F92F8;
        D_801F90D0[0].unk18 = 1;
        D_801F90D0[0].unk1C = 0;
        D_801F90D0[1].unk00 = D_801E75B8[1] + 200;
        D_801F90D0[1].unk04 = 52.0f;
        D_801F90D0[1].unk10 = D_801E75B8[1];
        D_801F90D0[1].unk14 = NULL;
        D_801F90D0[1].unk18 = 1;
        D_801F90D0[1].unk1C = 1;
        D_801F90D0[2].unk00 = D_801E75B8[2] + 200;
        D_801F90D0[2].unk04 = 110.0f;
        D_801F90D0[2].unk10 = D_801E75B8[2];
        D_801F90D0[2].unk14 = &D_801F9280;
        D_801F90D0[2].unk18 = 15;
        D_801F90D0[2].unk1C = 1;
        D_801F90D0[3].unk00 = D_801E75B8[3] - 200;
        D_801F90D0[3].unk04 = 118.0f;
        D_801F90D0[3].unk10 = D_801E75B8[3];
        D_801F90D0[3].unk14 = NULL;
        D_801F90D0[3].unk18 = 15;
        D_801F90D0[3].unk1C = 0;
        D_801F90D0[4].unk00 = D_801E75B8[4] - 200;
        D_801F90D0[4].unk04 = 165.0f;
        D_801F90D0[4].unk10 = D_801E75B8[4];
        D_801F90D0[4].unk14 = &D_801F94D0;
        D_801F90D0[4].unk18 = 30;
        D_801F90D0[4].unk1C = 0;
        D_801F90D0[5].unk00 = D_801E75B8[5] + 200;
        D_801F90D0[5].unk04 = 158.0f;
        D_801F90D0[5].unk10 = D_801E75B8[5];
        D_801F90D0[5].unk14 = NULL;
        D_801F90D0[5].unk18 = 30;
        D_801F90D0[5].unk1C = 1;
        D_801F90D0[6].unk00 = 160.0f;
        D_801F90D0[6].unk04 = 210.0f;
        D_801F90D0[6].unk14 = &D_801F9548;
        D_801F90D0[6].unk18 = 60;
        D_801F9548.unk18 = 0x2000;
        D_801F9548.unk1C = 0x2000;
        D_801F9548.unk23 = 0;
        func_8014E760();
        func_80177A14(0x3B);
        D_801E7530[0].unk54 &= ~1;
        func_80155AE4("eolscn");
    }
    if (D_801F7F7C > 0) {
        D_801F7F7C--;
    }
    func_8014ED2C();
    for (i = 0; i < 6; i++) {
        if (D_801F90D0[i].unk1A != 0) {
            if (D_801F90D0[i].unk18 != 0) {
                D_801F90D0[i].unk18--;
            } else {
                if (D_801F90D0[i].unk1C == 0) {
                    if (D_801F90D0[i].unk08 < 20.0f) {
                        D_801F90D0[i].unk08 += 0.6;
                    }
                    D_801F90D0[i].unk00 += D_801F90D0[i].unk08;
                    if (D_801F90D0[i].unk00 > D_801F90D0[i].unk10) {
                        if (D_801F90D0[i].unk08 < 5.0f) {
                            D_801F90D0[i].unk1A = 0;
                            D_801F90D0[i].unk00 = D_801F90D0[i].unk10;
                        }
                        D_801F90D0[i].unk00 = D_801F90D0[i].unk10;
                        D_801F90D0[i].unk08 = -D_801F90D0[i].unk08 * 0.3;
                    }
                } else {
                    if (D_801F90D0[i].unk08 > -20.0f) {
                        D_801F90D0[i].unk08 -= 0.6;
                    }
                    D_801F90D0[i].unk00 += D_801F90D0[i].unk08;
                    if (D_801F90D0[i].unk00 < D_801F90D0[i].unk10) {
                        if (D_801F90D0[i].unk08 > -5.0f) {
                            D_801F90D0[i].unk1A = 0;
                            D_801F90D0[i].unk00 = D_801F90D0[i].unk10;
                        }
                        D_801F90D0[i].unk00 = D_801F90D0[i].unk10;
                        D_801F90D0[i].unk08 = -D_801F90D0[i].unk08 * 0.3;
                    }
                }
                if (D_801F90D0[i].unk14 != NULL) {
                    D_801F90D0[i].unk14->unk0C = D_801F90D0[i].unk00;
                    D_801F90D0[i].unk14->unk10 = D_801F90D0[i].unk04;
                } else {
                    t = (D_801F90D0[i].unk00 - D_801F90D0[i].unk10) / 100.0f;
                    D_80269F40[i]->unk78.y = D_80269F40[i - 1]->unk78.y = MIN(MAX(-1.64, t), 1.5);
                }
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (D_80269F40[i]->unk78.y <= -1.63 || D_80269F40[i]->unk78.y >= 1.49) {
            D_80269F40[i]->unk26 = 0;
        } else {
            D_80269F40[i]->unk26 = 0xFF - (i % 2) * 0x7F;
        }
        D_80269F40[i]->unk78.z = func_80149724(15.0f, D_801E746C, (i / 2) * 60) / 9.0f;
    }
    for (j = 0; j < D_801EC860; j++) {
        func_8015C350(&D_80269F40[j]->unk9C, &D_80269F40[j]->unk78.x);
    }
    D_80269F40[6]->unkBC.x = D_80269F40[7]->unkBC.x = (f32)(MIN(D_801F90D0[6].unk14->unk23 * 2, 0xFF) * 2) / 255.0;
    D_80269F40[6]->unkBC.y = D_80269F40[7]->unkBC.y = (f32)(MIN(D_801F90D0[6].unk14->unk23 * 2, 0xFF) * 1.4) / 255.0;
    D_80269F40[6]->unkBC.z = D_80269F40[7]->unkBC.z = (f32)(MIN(D_801F90D0[6].unk14->unk23 * 2, 0xFF) * 1.4) / 255.0;
    if (D_801F90D0[6].unk18 != 0) {
        if (--D_801F90D0[6].unk18 == 0) {
            D_801F9548.unk23 = 5;
        }
    }
    if (D_801F90D0[6].unk18 == 0) {
        D_801F9548.unk18 -= (D_801F9548.unk18 - 0x400) / 3;
        D_801F9548.unk1C -= (D_801F9548.unk1C - 0x400) / 3;
        if (D_801F9548.unk23 < 0xFF) {
            D_801F9548.unk23 += 10;
        }
    }
    if (D_801E746C > 150) {
        if (D_80290188[1] != 0) {
            if (D_801E746C & 1) {
                D_80290188[1]--;
                func_801793DC(0x8C, 100, 0x80, 0x80);
                func_8018E260(10);
            }
        }
        if (D_80290188[1] == 0 && D_801F7F7C == -1) {
            D_801F7F7C = 60;
        }
    }
    if (D_801E746C > 0) {
        if (D_801E7530[0].unk54 & 2) {
            sprintf(D_802846F8, "%d:%02d", (s16)((s16)D_801F94CC / 60), (s16)((s16)D_801F94CC % 60));
        } else {
            sprintf(D_802846F8, "---");
        }
        func_801469E4((s16)D_801F90D0[1].unk00, (s16)D_801F90D0[1].unk04, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_802846F8, 1);
        sprintf(D_802846F8, "%d:%02d", (s16)(D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score / 60),
                (s16)(D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score % 60));
        func_801469E4((s16)D_801F90D0[3].unk00, (s16)D_801F90D0[3].unk04, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_802846F8, 1);
        if (D_801F7F80 != 0) {
            b = 0x80;
            r = g = func_80149724(4.0f, D_801E746C, 0) * 64.0f + 127.0f + 64.0f;
        } else {
            b = 0xFF;
            g = 0xFF;
            r = 0xFF;
        }
        sprintf(D_802846F8, "%4d/%d", D_80290188[1], D_80299394[0]);
        func_801469E4((s16)D_801F90D0[5].unk00, (s16)D_801F90D0[5].unk04, r, g, b, 0xFF, 1.0f, 1.0f, 1, D_802846F8, 1);
        sprintf(D_802846F8, "%6d", D_80290188[0]);
        func_801469E4((s16)D_801F90D0[6].unk00, (s16)D_801F90D0[6].unk04, 0xFF, 0xFF, 0xFF, D_801F9548.unk23, 1.0f,
                      1.0f, 1, D_802846F8, 1);
    }
    if (D_801F7F84 >= (s32)D_801F94CC && (D_801E7530[0].unk54 & 2) && (D_801E746C & 1)) {
        t = (s32)(func_80149724(15.0f, D_801E746C, 0) * 20.0f);
        func_8014E8B4(D_801F90D0[1].unk00 + t, D_801F90D0[1].unk04 + func_80147000(11) - 5.0f, func_80147000(3) + 3, 6);
    }
    D_801E746C++;
    if ((D_801E75C4 == 0 && D_801FAA90[D_80202218].unk036[0] != 0) || D_801F7F7C == 0) {
        D_801F7F7C = -1;
        D_801E75C4 = 200;
        func_8014D4D0();
        D_801EC7D2 = 1;
    }
    if (func_8014D5E0() != 0) {
        D_801E75C4 = 0;
        D_801EFC92 = 3;
        func_8014AAB8(&D_801F94D0);
        func_8014AAB8(&D_801F92F8);
        func_8014AAB8(&D_801F9280);
        D_801E746C = 0;
        func_8010F94C();
        func_8011CAF8();
        func_8018E260(D_80290188[1] * 10);
        func_8011FF40(D_801E7530[0].unk01);
    }
}
