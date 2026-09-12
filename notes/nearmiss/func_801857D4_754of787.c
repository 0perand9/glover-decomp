#include "common.h"

typedef struct Vec4f { f32 x; f32 y; f32 z; f32 w; } Vec4f;

typedef union Axes4 { s8 b[4]; s32 w; } Axes4;

typedef struct Mesh { u8 pad00[0x14]; s16 *unk14; } Mesh;
typedef struct Model { u8 pad00[0xC]; Mesh *unk0C; } Model;
typedef struct PolyInfo { f32 unk00; } PolyInfo;

typedef struct Owner { u8 pad00[0x58]; f32 unk58; } Owner;

typedef struct Orbit {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ s8  unk04[4];
    /* 0x08 */ u8  pad08[0x10];
    /* 0x18 */ f32 unk18[3];
    /* 0x24 */ u8  pad24[0x28];
} Orbit;

typedef struct Orbit98 {
    /* 0x00 */ f32   unk00;
    /* 0x04 */ Axes4 unk04;
    /* 0x08 */ u8    pad08[0x8];
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u8    pad12[0xA];
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ u8    pad20[0x8];
    /* 0x28 */ f32   unk28;
    /* 0x2C */ f32   unk2C;
    /* 0x30 */ f32   unk30;
    /* 0x34 */ u8    pad34[0x4];
    /* 0x38 */ f32   unk38[3];
    /* 0x44 */ u8    pad44[0x18];
    /* 0x5C */ f32   unk5C[3];
    /* 0x68 */ u8    unk68[4];
    /* 0x6C */ f32   unk6C;
    /* 0x70 */ f32   unk70;
    /* 0x74 */ u8    pad74[0x24];
} Orbit98;

typedef struct Plat {
    /* 0x000 */ u8       pad000[0x14];
    /* 0x014 */ s32      unk14;
    /* 0x018 */ u8       pad018[0x4];
    /* 0x01C */ f32      unk1C;
    /* 0x020 */ u8       pad020[0x8];
    /* 0x028 */ Orbit   *unk28;
    /* 0x02C */ Orbit98 *unk2C;
    /* 0x030 */ u8       pad030[0x8];
    /* 0x038 */ Owner   *unk38;
    /* 0x03C */ u8       pad03C[0x30];
    /* 0x06C */ s16      unk6C;
    /* 0x06E */ u8       pad06E[0x12];
    /* 0x080 */ u8       unk80[0x20];
    /* 0x0A0 */ s16      unkA0;
    /* 0x0A2 */ u8       padA2[0x6];
    /* 0x0A8 */ s32      unkA8;
    /* 0x0AC */ u8       padAC[0x8];
    /* 0x0B4 */ f32      unkB4[3];
    /* 0x0C0 */ u8       padC0[0x30];
    /* 0x0F0 */ f32      unkF0;
    /* 0x0F4 */ u8       padF4[0x28];
    /* 0x11C */ Vec4f    unk11C;
    /* 0x12C */ u8       pad12C[0x1C];
    /* 0x148 */ Model   *unk148;
    /* 0x14C */ u8       pad14C[0x14];
    /* 0x160 */ PolyInfo *unk160;
    /* 0x164 */ u8       pad164[0x1C];
} Plat;

typedef struct PlatRec {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ s32 unk0C;
} PlatRec;

extern void *memcpy(void *dst, void *src, s32 n);
extern s32   sprintf(void *buf, void *fmt, ...);

extern u8      D_80297C18[];
extern s16     D_80297C12;
extern s16     D_80297C22;
extern PlatRec D_80290430[];
extern Vec4f   D_801ED3D0;
extern u8      D_8025D578[];
extern char    D_801090B8[];

extern void *func_8013FCDC(s32 size, s32 arg1, void *name);
extern void  func_8013FBC0(void *ptr, s32 size);
extern void  func_80139D70(s32 arg0);
extern void  func_80179ECC(Plat *plat);
extern void  func_80142700(void *actor, s32 arg1);
extern void  func_80151FD0(Model **dst, s32 arg1, u8 *name, s32 arg3);
extern void  func_8015C840(void *actor);
extern void  func_80182F64(Plat *plat, f32 x, f32 y, f32 z, s32 arg4);
extern void  func_8017D21C(void *actor, f32 arg1);
extern void  func_8017CF00(void *arg0);

s32 func_801857D4(s16 arg0, u8 **pp) {
    f32 sp18[10];
    s16 sp40[8];
    s16 sp50;
    s32 sp54;
    f32 sp58;
    f32 sp5C;
    f32 sp60;
    f32 sp64;
    f32 sp68;
    f32 sp6C;
    f32 sp70;
    f32 sp74;
    f32 sp78;
    Plat *plat;
    s32 i;
    s32 j;
    s32 t;

    if (arg0 == 0x8D) {
        memcpy(sp40, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp50, *pp, 2);
        *pp = *pp + 2;
        memcpy(&sp54, *pp, 4);
        *pp = *pp + 4;
        memcpy(D_80297C18, *pp, 8);
        *pp = *pp + 8;
        memcpy(sp18, *pp, 0x1C);
        *pp = *pp + 0x1C;
        memcpy(&sp58, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp5C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp60, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp64, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp68, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp6C, *pp, 4);
        *pp = *pp + 4;

        D_80290430[D_80297C22].unk00 = D_80297C12;
        D_80290430[D_80297C22].unk08 = sp18[0];
        D_80290430[D_80297C22].unk04 = D_80297C12 + sp40[0] - 1;
        for (i = 0; i < sp40[0]; i++) {
            plat = func_8013FCDC(0x180, 1, "Rope_Plat");
            func_80179ECC(plat);
            plat->unkA0 = 0x3B;
            func_80142700(plat->unk80, 0);
            func_80151FD0(&plat->unk148, sp54, D_80297C18, 1);
            plat->unk160 = func_8013FCDC(plat->unk148->unk0C->unk14[0] * 0x78, 1, "Plat_Plane");
            plat->unkA8 = 4;
            func_8015C840(plat->unk80);
            plat->unk11C = D_801ED3D0;
            plat->unkF0 = 1.0f;
            func_80182F64(plat, sp58 + i * sp64, sp5C + i * sp68, sp60 + i * sp6C, 0);
            if (plat->unk2C == NULL) {
                plat->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
            } else {
                func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
                func_8013FBC0(plat->unk2C, 0x98);
            }
            plat->unk2C->unk10 |= 3;
            plat->unk2C->unk04.b[sp50] = 1;
            plat->unk2C->unk38[sp50] = plat->unk2C->unk30 = plat->unk2C->unk5C[sp50] = sp18[4];
            if (sp18[2] > 0.0f) {
                if (i == 0 || i == sp40[0] - 1) {
                    plat->unk2C->unk68[sp50] = 1;
                }
            }
            plat->unk14 |= 0x10;
            plat->unk6C = D_80297C12;
            D_80297C12 = D_80297C12 + 1;
            plat->unk2C->unk6C = sp18[1];
            plat->unk2C->unk1C = sp18[2];
            t = D_80290430[D_80297C22].unk04 - i - D_80290430[D_80297C22].unk00;
            if (t >= i) {
                plat->unk2C->unk28 = sp18[3] + i * sp18[6];
            } else {
                plat->unk2C->unk28 = sp18[3] + t * sp18[6];
            }
            plat->unk2C->unk2C = sp18[5];
            plat->unk2C->unk70 = (f32)sp40[1];
            func_8017D21C(plat, 0.0f);
        }
        if (sp18[6] == 0.0f) {
            D_80290430[D_80297C22].unk0C = 1;
        }
        D_80297C22 = D_80297C22 + 1;
        return 1;
    }
    if (arg0 == 0x90) {
        memcpy(sp40, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp54, *pp, 4);
        *pp = *pp + 4;
        memcpy(D_80297C18, *pp, 8);
        *pp = *pp + 8;
        memcpy(&sp58, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp5C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp60, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp64, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp68, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp6C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp70, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp74, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp78, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp18[0], *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp18[1], *pp, 4);
        *pp = *pp + 4;

        for (i = 0; i < sp40[0]; i++) {
            plat = func_8013FCDC(0x180, 1, "Sine_Plat");
            func_80179ECC(plat);
            plat->unkA0 = 0x3B;
            func_80142700(plat->unk80, 0);
            func_80151FD0(&plat->unk148, sp54, D_80297C18, 1);
            plat->unk160 = func_8013FCDC(plat->unk148->unk0C->unk14[0] * 0x78, 1, "Plat_Plane");
            plat->unkA8 = 4;
            func_8015C840(plat->unk80);
            plat->unk11C = D_801ED3D0;
            plat->unkF0 = 1.0f;
            func_80182F64(plat, sp58 + i * sp64, sp5C + i * sp68, sp60 + i * sp6C, 0);
            func_80182F64(plat, sp58 + i * sp64 + sp70, sp5C + i * sp68 + sp74,
                          sp60 + i * sp6C + sp78, 0);
            plat->unk1C = sp18[0];
            plat->unk38->unk58 = sp18[1];
            for (j = 0; j < i * sp40[1]; j++) {
                func_8017CF00(plat);
            }
        }
        return 1;
    }
    if (arg0 != 0x8F) {
        return 0;
    }
    memcpy(&sp50, *pp, 2);
    *pp = *pp + 2;
    memcpy(sp40, *pp, 6);
    *pp = *pp + 6;
    memcpy(&sp54, *pp, 4);
    *pp = *pp + 4;
    memcpy(D_80297C18, *pp, 8);
    *pp = *pp + 8;
    memcpy(&sp58, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp5C, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp60, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp64, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp68, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp6C, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp70, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp74, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp78, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp18[0], *pp, 4);
    *pp = *pp + 4;

    for (i = 0; i < sp40[0]; i++) {
        plat = func_8013FCDC(0x180, 1, "Orbit_Plat");
        func_80179ECC(plat);
        plat->unkA0 = 0x3B;
        func_80142700(plat->unk80, 0);
        func_80151FD0(&plat->unk148, sp54, D_80297C18, 1);
        plat->unk160 = func_8013FCDC(plat->unk148->unk0C->unk14[0] * 0x78, 1, "Plat_Plane");
        plat->unkA8 = 4;
        func_8015C840(plat->unk80);
        plat->unk11C = D_801ED3D0;
        plat->unkF0 = 1.0f;
        plat->unk28 = func_8013FCDC(0x4C, 1, "Plat_Orbit");
        plat->unk28->unk00 = sp18[0];
        plat->unk28->unk18[0] = sp58 + i * sp64;
        plat->unk28->unk18[1] = sp5C + i * sp64;
        plat->unk28->unk18[2] = sp60 + i * sp64;
        if (sp40[2] == -1) {
            plat->unkB4[0] = sp58 + i * sp64 + sp70;
            plat->unkB4[1] = sp5C + i * sp68 + sp74;
            plat->unkB4[2] = sp60 + i * sp6C + sp78;
        } else {
            if (sp40[0] - i - 1 >= i) {
                t = i + sp40[2];
            } else {
                t = (sp40[0] - i) + (sp40[2] - 1);
            }
            plat->unkB4[0] = sp58 + i * sp64 + t * sp70;
            plat->unkB4[1] = sp5C + i * sp68 + t * sp74;
            plat->unkB4[2] = sp60 + i * sp6C + t * sp78;
        }
        switch (sp50) {
        case 0x58:
            plat->unk28->unk04[0] = 1;
            break;
        case 0x59:
            plat->unk28->unk04[1] = 1;
            break;
        case 0x5A:
            plat->unk28->unk04[2] = 1;
            break;
        }
        for (j = 0; j < i * sp40[1]; j++) {
            func_8017CF00(plat);
        }
    }
    return 1;
}
