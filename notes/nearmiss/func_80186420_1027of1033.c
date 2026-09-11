#include "common.h"

typedef struct Vec3f { f32 x; f32 y; f32 z; } Vec3f;

typedef struct Mesh { u8 pad00[0x14]; s16 *unk14; u8 pad18[0x1A]; u16 unk32; } Mesh;
typedef struct Model { u8 pad00[0xC]; Mesh *unk0C; } Model;
typedef struct PolyInfo { f32 unk00; f32 unk04; u8 pad08[0x6C]; u8 unk74; u8 pad75[3]; } PolyInfo;

typedef struct UnkFCF0 {
    /* 0x00 */ u8     pad00[0x23];
    /* 0x23 */ u8     unk23;
    /* 0x24 */ u16    unk24;
    /* 0x26 */ u8     pad26[2];
    /* 0x28 */ s32    unk28;
    /* 0x2C */ u8     pad2C[0x9C];
    /* 0xC8 */ Model *unkC8;
} UnkFCF0;

typedef union Axes4 { s8 b[4]; s32 w; } Axes4;

typedef struct Orbit98 {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ Axes4 unk04;
    /* 0x08 */ u8  pad08[0x64];
    /* 0x6C */ f32 unk6C;
} Orbit98;

typedef struct Cat {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8  pad16[6];
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ u16 unk20;
    /* 0x22 */ u8  pad22[2];
} Cat;

typedef struct Fan {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ u8  pad0E[2];
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
} Fan;

typedef struct Rest {
    /* 0x00 */ u8    pad00[2];
    /* 0x02 */ s16   unk02;
    /* 0x04 */ Vec3f unk04;
    /* 0x10 */ u8    pad10[4];
    /* 0x14 */ s16   unk14;
    /* 0x16 */ u8    pad16;
    /* 0x17 */ u8    unk17;
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
} Rest;

typedef struct Crumb {
    /* 0x00 */ u8    pad00[2];
    /* 0x02 */ u16   unk02;
    /* 0x04 */ u16   unk04;
    /* 0x06 */ u8    pad06[2];
    /* 0x08 */ f32   unk08;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ u8    pad18[4];
    /* 0x1C */ s32   unk1C;
    /* 0x20 */ u8    pad20[4];
    /* 0x24 */ s32   unk24;
    /* 0x28 */ u16   unk28;
    /* 0x2A */ u16   unk2A;
    /* 0x2C */ u8    pad2C[8];
} Crumb;

typedef struct Push {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03;
    /* 0x04 */ f32 unk04;
} Push;

typedef struct Conf {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C[3];
} Conf;

struct Tele;

typedef struct Plat {
    /* 0x000 */ struct Plat *unk00;
    /* 0x004 */ u8           pad04[0x8];
    /* 0x00C */ f32          unk0C;
    /* 0x010 */ u8           unk10[0x4];
    /* 0x014 */ s32          unk14;
    /* 0x018 */ s32          unk18;
    /* 0x01C */ f32          unk1C;
    /* 0x020 */ struct Plat *unk20;
    /* 0x024 */ u8           unk24[0x4];
    /* 0x028 */ void        *unk28;
    /* 0x02C */ Orbit98     *unk2C;
    /* 0x030 */ s32          unk30;
    /* 0x034 */ void        *unk34;
    /* 0x038 */ void        *unk38;
    /* 0x03C */ Crumb       *unk3C;
    /* 0x040 */ Push        *unk40;
    /* 0x044 */ Conf        *unk44;
    /* 0x048 */ Fan         *unk48;
    /* 0x04C */ struct Tele *unk4C;
    /* 0x050 */ Cat         *unk50;
    /* 0x054 */ Rest        *unk54;
    /* 0x058 */ void        *unk58;
    /* 0x05C */ f32          unk5C[3];
    /* 0x068 */ f32          unk68;
    /* 0x06C */ u8           pad6C[0x4];
    /* 0x070 */ f32          unk70;
    /* 0x074 */ u8           unk74;
    /* 0x075 */ u8           unk75;
    /* 0x076 */ u8           unk76;
    /* 0x077 */ u8           pad77[0x9];
    /* 0x080 */ u8           unk80[0x20];
    /* 0x0A0 */ s16          unkA0;
    /* 0x0A2 */ u8           padA2;
    /* 0x0A3 */ u8           unkA3;
    /* 0x0A4 */ u8           padA4[0x2];
    /* 0x0A6 */ s16          unkA6;
    /* 0x0A8 */ s32          unkA8;
    /* 0x0AC */ u8           padAC[0x4];
    /* 0x0B0 */ f32          unkB0;
    /* 0x0B4 */ f32          unkB4[3];
    /* 0x0C0 */ u8           padC0[0x30];
    /* 0x0F0 */ f32          unkF0;
    /* 0x0F4 */ u8           padF4[0x54];
    /* 0x148 */ Model       *unk148;
    /* 0x14C */ u8           pad14C[0x14];
    /* 0x160 */ PolyInfo    *unk160;
    /* 0x164 */ u8           pad164[0x1C];
} Plat;

typedef struct Tele {
    /* 0x00 */ f32   unk00[3];
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u16   unk12;
    /* 0x14 */ Plat *unk14;
} Tele;

typedef struct Buzzer {
    /* 0x00 */ u8    pad00[0x8];
    /* 0x08 */ Vec3f unk08;
    /* 0x14 */ Vec3f unk14;
    /* 0x20 */ Plat *unk20;
    /* 0x24 */ Plat *unk24;
    /* 0x28 */ u16   unk28;
    /* 0x2A */ u16   unk2A;
    /* 0x2C */ u8    unk2C;
    /* 0x2D */ u8    unk2D;
    /* 0x2E */ u8    unk2E;
    /* 0x2F */ u8    unk2F;
    /* 0x30 */ u8    unk30;
    /* 0x31 */ u8    unk31;
    /* 0x32 */ s16   unk32;
    /* 0x34 */ s16   unk34[6];
    /* 0x40 */ s16   unk40[6];
    /* 0x4C */ s16   unk4C;
    /* 0x4E */ u8    pad4E[2];
    /* 0x50 */ f32   unk50;
    /* 0x54 */ f32   unk54;
    /* 0x58 */ u8    unk58[0x1C];
    /* 0x74 */ Vec3f unk74;
} Buzzer;

extern Buzzer  *D_801EFD04;
extern s16      D_801EFD44;
extern UnkFCF0 *D_801EFCF0;
extern f32      D_801EFCF4;
extern s16      D_80297C10;
extern s16      D_801EAB24;
extern u8       D_801EAA55[];
extern s8       D_801E7531;
extern u8       D_801E7534;
extern Plat    *D_802900E0;
extern Vec3f    D_8028F914;
extern u8       D_8025D578[];
extern s32      D_802904D0;
extern char     D_801090D0[];
extern char     D_801090B8[];

extern void *func_8013FCDC(s32 size, s32 arg1, void *name);
extern void *func_801D211C(void *dst, void *src, s32 n);
extern s32   func_801D2150(void *buf, void *fmt, ...);
extern void  func_80139D70(s32 arg0);
extern void  func_8013FBC0(void *ptr, s32 size);
extern Plat *func_8017DBA0(s16 arg0);
extern void  func_80141720(PolyInfo **arg0);
extern void  func_801785E0(void *arg0, s32 arg1, s32 arg2, void *arg3, s32 arg4);
extern void  func_80178704(void *arg0);
extern void  func_801B87E8(Buzzer *arg0);
extern void  func_801490AC(f32 *arg0, f32 *arg1, f32 arg2);
extern f32   func_801496C8(f32 arg0);

s32 func_80186420(s16 arg0, u8 **arg1, Plat *arg2) {
    s16 sp18[8];
    Plat *tgt;
    Tele *tele;
    s16 *hdr;
    s8 idx;

    if (arg0 == 0xB8) {
        arg2->unk14 |= 0x20000;
        return 1;
    }
    if (arg0 == 0xB3) {
        if (D_801EFD44 == 0x62) {
            arg2->unk148->unk0C->unk32 |= 0x20;
        } else {
            D_801EFCF0->unkC8->unk0C->unk32 |= 0x20;
        }
        return 1;
    }
    if (arg0 == 0xB7) {
        func_801D211C(&D_801EFCF4, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0xB5) {
        D_801EFD04 = func_8013FCDC(0x80, 1, "Buzzer");
        func_801D211C(&D_801EFD04->unk2A, *arg1, 2);
        *arg1 += 2;
        hdr = sp18;
        func_801D211C(hdr, *arg1, 4);
        *arg1 += 4;
        if (sp18[0] != 0) {
            D_801EFD04->unk20 = func_8017DBA0(sp18[0]);
        }
        if (sp18[1] != 0) {
            D_801EFD04->unk24 = func_8017DBA0(sp18[1]);
        }
        func_801D211C(&D_801EFD04->unk28, *arg1, 2);
        *arg1 += 2;
        func_801D211C(hdr, *arg1, 8);
        *arg1 += 8;
        D_801EFD04->unk2C = sp18[0];
        D_801EFD04->unk2D = sp18[1];
        D_801EFD04->unk2E = sp18[2];
        D_801EFD04->unk2F = sp18[3];
        func_801D211C(&D_801EFD04->unk08, *arg1, 0xC);
        *arg1 += 0xC;
        func_801D211C(&D_801EFD04->unk14, *arg1, 0xC);
        *arg1 += 0xC;
        func_801D211C(&D_801EFD04->unk50, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&D_801EFD04->unk54, *arg1, 4);
        *arg1 += 4;
        if (!(D_801EFD04->unk28 & 0x20)) {
            if (D_801EFD04->unk20 != NULL) {
                D_801EFD04->unk74.x = D_801EFD04->unk08.x + D_801EFD04->unk20->unkB4[0];
                D_801EFD04->unk74.y = D_801EFD04->unk08.y + D_801EFD04->unk20->unkB4[1];
                D_801EFD04->unk74.z = D_801EFD04->unk08.z + D_801EFD04->unk20->unkB4[2];
            } else {
                D_801EFD04->unk74 = D_801EFD04->unk08;
            }
            if (D_801EFD04->unk24 != NULL) {
                D_801EFD04->unk74.x += D_801EFD04->unk24->unkB4[0];
                D_801EFD04->unk74.y += D_801EFD04->unk24->unkB4[1];
                D_801EFD04->unk74.z += D_801EFD04->unk24->unkB4[2];
            }
            D_801EFD04->unk74.x += D_801EFD04->unk14.x;
            D_801EFD04->unk74.y += D_801EFD04->unk14.y;
            D_801EFD04->unk74.z += D_801EFD04->unk14.z;
            D_801EFD04->unk74.x *= 0.5;
            D_801EFD04->unk74.y *= 0.5;
            D_801EFD04->unk74.z *= 0.5;
            func_801785E0(D_801EFD04->unk58, 0x3C, 0x64, &D_801EFD04->unk74, 0x80);
            D_801EFD04->unk30 = 1;
        }
        D_801EFD04->unk31 = 1;
        func_801B87E8(D_801EFD04);
        return 1;
    }
    if (arg0 == 0xB6) {
        func_801D211C((s16 *)(D_801EFD04->unk32 * 2 + (s32)D_801EFD04 + 0x34), *arg1, 2);
        *arg1 += 2;
        func_801D211C((s16 *)(D_801EFD04->unk32 * 2 + (s32)D_801EFD04 + 0x40), *arg1, 2);
        *arg1 += 2;
        if (D_801EFD04->unk32 == 0) {
            if (D_801EFD04->unk40[0] == -1) {
                D_801EFD04->unk31 = 1;
            } else {
                D_801EFD04->unk31 = 0;
                func_80178704(D_801EFD04->unk58);
            }
            D_801EFD04->unk4C = D_801EFD04->unk34[0];
        }
        D_801EFD04->unk32++;
        return 1;
    }
    if (arg0 == 0xB4) {
        func_801D211C(sp18, *arg1, 2);
        *arg1 += 2;
        if (D_801EFD44 == 0x92) {
            D_801EFCF0->unk23 = sp18[0];
        } else if (D_801EFD44 == 0x62) {
            arg2->unkA3 = sp18[0];
        }
        return 1;
    }
    if (arg0 == 0xB9) {
        if (D_801EFD44 == 0x92) {
            D_801EFCF0->unk28 |= 0x20000000;
        } else if (D_801EFD44 == 0x62) {
            arg2->unkA8 |= 0x20000000;
        }
        return 1;
    }
    if (arg0 == 0xA8) {
        func_801D211C(sp18, *arg1, 2);
        *arg1 += 2;
        func_801D211C(&sp18[1], *arg1, 2);
        *arg1 += 2;
        arg2->unk18 = sp18[0];
        if (sp18[1] == 0) {
            arg2->unkA6 = 0;
            arg2->unk14 |= 4;
            func_80141720(&arg2->unk160);
        }
        return 1;
    }
    if (arg0 == 0x69) {
        arg2->unk50 = func_8013FCDC(0x24, 1, "Plat_Cat");
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
            arg2->unk2C->unk04.b[0] = 1;
        } else {
            func_80139D70(func_801D2150(D_8025D578, D_801090D0));
            func_8013FBC0(arg2->unk2C, 0x98);
        }
        arg2->unk2C->unk6C = 1.0f;
        func_801D211C(&arg2->unk50->unk20, *arg1, 2);
        *arg1 += 2;
        func_801D211C(arg2->unk50, *arg1, 0xC);
        *arg1 += 0xC;
        func_801D211C(&arg2->unk50->unk0C, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk50->unk10, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk50->unk1C, *arg1, 4);
        *arg1 += 4;
        arg2->unk50->unk14 = 1;
        return 1;
    }
    if (arg0 == 0x68) {
        arg2->unk14 |= 0x200;
        func_801D211C(&arg2->unk5C[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x9E) {
        arg2->unk14 |= 0x200;
        func_801D211C(&arg2->unk5C[0], *arg1, 0xC);
        *arg1 += 0xC;
        func_801D211C(&arg2->unk68, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x89) {
        func_801D211C(sp18, *arg1, 4);
        *arg1 += 4;
        tgt = func_8017DBA0(sp18[1]);
        if (tgt != NULL || sp18[1] == 0) {
            tele = func_8013FCDC(0x18, 1, "Plat_Tele");
            if (sp18[1] != 0) {
                tele->unk14 = tgt;
            }
            func_801D211C(&tele->unk10, *arg1, 2);
            *arg1 += 2;
            func_801D211C(&tele->unk12, *arg1, 2);
            *arg1 += 2;
            func_801D211C(tele, *arg1, 0xC);
            *arg1 += 0xC;
            tele->unk0E = 1;
            tele->unk0C = sp18[0];
            arg2->unk4C = tele;
        } else {
            func_80139D70(func_801D2150(D_8025D578,
                "WARNING!! Platform %d cannot TELEPORT - no such target tag %d\n",
                D_802904D0, sp18[1]));
        }
        return 1;
    }
    if (arg0 == 0x8A) {
        arg2->unk48 = func_8013FCDC(0x20, 1, "Plat_Fan");
        func_801D211C(&arg2->unk48->unk0C, *arg1, 2);
        *arg1 += 2;
        func_801D211C(arg2->unk48, *arg1, 0xC);
        *arg1 += 0xC;
        func_801D211C(&arg2->unk48->unk10, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk48->unk14, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk48->unk18, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk48->unk1C, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x8B) {
        arg2->unk48 = func_8013FCDC(0x20, 1, "Plat_Magnet");
        func_801D211C(&arg2->unk48->unk0C, *arg1, 2);
        *arg1 += 2;
        func_801D211C(arg2->unk48, *arg1, 0xC);
        *arg1 += 0xC;
        func_801D211C(&arg2->unk48->unk10, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk48->unk14, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk48->unk18, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk48->unk1C, *arg1, 4);
        *arg1 += 4;
        if (arg2->unk48->unk0C != 0) {
            arg2->unkA8 |= 0x400;
        }
        return 1;
    }
    if (arg0 == 0x63) {
        arg2->unk54 = func_8013FCDC(0x20, 1, "Plat_Rest");
        func_801D211C(sp18, *arg1, 2);
        *arg1 += 2;
        arg2->unk54->unk17 = sp18[0];
        func_801D211C(&arg2->unk54->unk1C, *arg1, 4);
        *arg1 += 4;
        if (D_80297C10 == 0 || D_801EAA55[D_801EAB24 * 0x1C] != 2) {
            arg2->unk54->unk14 = 1;
            arg2->unk54->unk18 = 1.0f;
        }
        if (++D_80297C10 == 1) {
            if ((u8)D_801E7531 < 8) {
                idx = D_801E7534 - 1;
                switch (idx) {
                case 0:
                    arg2->unkB4[0] = 0.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = 1253.0f;
                    arg2->unk54->unk1C = func_801496C8(3.141592741f);
                    break;
                case 1:
                    arg2->unkB4[0] = -1086.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = 630.0f;
                    arg2->unk54->unk1C = func_801496C8(8.341592789f);
                    break;
                case 2:
                    arg2->unkB4[0] = 1117.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = 636.0f;
                    arg2->unk54->unk1C = func_801496C8(4.271592617f);
                    break;
                case 3:
                    arg2->unkB4[0] = -1092.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = -623.0f;
                    arg2->unk54->unk1C = func_801496C8(7.341592789f);
                    break;
                case 4:
                    arg2->unkB4[0] = 1110.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = -631.0f;
                    arg2->unk54->unk1C = func_801496C8(5.231592655f);
                    break;
                case 5:
                    arg2->unkB4[0] = -10.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = -1250.0f;
                    arg2->unk54->unk1C = func_801496C8(6.301592827f);
                    break;
                }
            }
            D_802900E0 = arg2;
            arg2->unk54->unk04.x = 0.0f;
            if (D_801E7531 == 0x29) {
                arg2->unk54->unk04.y = 0.0f;
            } else {
                arg2->unk54->unk04.y = 195.0f;
            }
            arg2->unk54->unk04.z = 169.0f;
            func_801490AC(&arg2->unk54->unk04.x, &arg2->unk54->unk04.x, arg2->unk54->unk1C);
            arg2->unk54->unk04.x += arg2->unkB4[0];
            arg2->unk54->unk04.y += arg2->unkB4[1];
            arg2->unk54->unk04.z += arg2->unkB4[2];
            arg2->unk54->unk02 = 0x41;
            D_8028F914 = arg2->unk54->unk04;
            arg2->unk54->unk14 = 0;
        }
        return 1;
    }
    if (arg0 == 0x67) {
        arg2->unk3C = func_8013FCDC(0x34, 1, "Plat_Crumb");
        func_801D211C(&arg2->unk3C->unk02, *arg1, 2);
        *arg1 += 2;
        func_801D211C(&arg2->unk3C->unk04, *arg1, 2);
        *arg1 += 2;
        func_801D211C(&arg2->unk3C->unk08, *arg1, 4);
        *arg1 += 4;
        arg2->unk3C->unk0C = *(Vec3f *)&arg2->unkB4[0];
        return 1;
    }
    if (arg0 == 0xC7) {
        func_801D211C(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->unk3C->unk2A = sp18[0];
        arg2->unk3C->unk1C = sp18[1];
        arg2->unk3C->unk24 = sp18[1];
        arg2->unk3C->unk28 = sp18[2];
        return 1;
    }
    if (arg0 == 0x6E) {
        func_801D211C(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->unk74 = 1;
        }
        if (sp18[0] & 2) {
            arg2->unk75 = 1;
        }
        if (sp18[0] & 4) {
            arg2->unk76 = 1;
        }
        func_801D211C(&arg2->unk70, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x8E) {
        func_801D211C(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] != 0) {
            arg2->unk14 |= 0x4000;
        }
        arg2->unk14 |= 8;
        return 1;
    }
    if (arg0 == 0x5B) {
        arg2->unk40 = func_8013FCDC(8, 1, "Plat_Push");
        func_801D211C(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->unk40->unk00 = 1;
        }
        if (sp18[0] & 2) {
            arg2->unk40->unk01 = 1;
        }
        if (sp18[0] & 4) {
            arg2->unk40->unk02 = 1;
        }
        func_801D211C(&arg2->unk40->unk04, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unkF0, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk1C, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x72) {
        arg2->unk44 = func_8013FCDC(0x18, 1, "Plat_Conf");
        func_801D211C(arg2->unk44, *arg1, 0xC);
        *arg1 += 0xC;
        func_801D211C(&arg2->unk44->unk0C[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    return 0;
}
