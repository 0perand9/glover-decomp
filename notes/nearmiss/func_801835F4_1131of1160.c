#include "common.h"

typedef struct V3 { f32 x; f32 y; f32 z; } V3;
typedef struct V4 { f32 x; f32 y; f32 z; f32 w; } V4;

typedef struct Sprite {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
} Sprite;

typedef struct Tip {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ V3  unk08;
    /* 0x14 */ u8  unk14;
    /* 0x15 */ u8  pad15[0x3];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ u8  pad1A[0x12];
    /* 0x2C */ u8  unk2C;
    /* 0x2D */ u8  pad2D[0x4B];
    /* 0x78 */ u8  unk78[0x8];
    /* 0x80 */ Sprite *unk80;
    /* 0x84 */ V3  unk84;
    /* 0x90 */ s16 unk90;
    /* 0x92 */ s16 unk92;
    /* 0x94 */ u8  pad94[0x1];
    /* 0x95 */ u8  unk95;
    /* 0x96 */ u8  unk96;
    /* 0x97 */ u8  unk97;
    /* 0x98 */ u8  unk98;
    /* 0x99 */ u8  unk99;
    /* 0x9A */ s8  unk9A;
    /* 0x9B */ s8  unk9B;
    /* 0x9C */ u8  pad9C[0x14];
    /* 0xB0 */ s16 unkB0;
    /* 0xB2 */ u8  padB2[0x6];
} Tip;

typedef struct Light {
    /* 0x00 */ u8  pad00[0x9];
    /* 0x09 */ u8  unk09;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ u8  pad0C[0x48];
    /* 0x54 */ f32 unk54;
} Light;

typedef struct CamSph {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ u8  pad0C[0xC];
    /* 0x18 */ s32 unk18;
    /* 0x1C */ u8  pad1C[0x6];
    /* 0x22 */ s16 unk22;
} CamSph;

typedef struct CamHolder {
    /* 0x00 */ u8  pad00[0x3C];
    /* 0x3C */ CamSph *unk3C;
} CamHolder;

typedef struct Geom2 {
    /* 0x00 */ u8  pad00[0x14];
    /* 0x14 */ s16 *unk14;
    /* 0x18 */ u8  pad18[0x1A];
    /* 0x32 */ u16 unk32;
} Geom2;

typedef struct Model2 {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ Geom2 *unk0C;
} Model2;

typedef struct Act {
    /* 0x00 */ u8  pad00[0x20];
    /* 0x20 */ s16 unk20;
    /* 0x22 */ u8  pad22[0x6];
    /* 0x28 */ s32 unk28;
    /* 0x2C */ u8  pad2C[0x8];
    /* 0x34 */ f32 unk34;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ u8  pad40[0x5C];
    /* 0x9C */ V4  unk9C;
    /* 0xAC */ u8  padAC[0x10];
    /* 0xBC */ f32 unkBC;
    /* 0xC0 */ f32 unkC0;
    /* 0xC4 */ f32 unkC4;
    /* 0xC8 */ Model2 *unkC8;
    /* 0xCC */ u8  padCC[0x18];
} Act;

typedef struct Wind {
    /* 0x00 */ V3  unk00;
    /* 0x0C */ V3  unk0C;
    /* 0x18 */ V3  unk18;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ u8  pad34[0x8];
} Wind;

typedef struct Water {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ Act *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ u8  pad28[0x4];
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ f32 unk34;
    /* 0x38 */ s16 unk38;
    /* 0x3A */ u8  pad3A[0x2];
} Water;

typedef struct BdNode {
    /* 0x00 */ struct BdNode *next;
} BdNode;

typedef struct Bd {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ BdNode *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8  pad14[0x34];
    /* 0x48 */ Sprite *unk48;
    /* 0x4C */ u8  pad4C[0x8];
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s16 unk58;
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
    /* 0x60 */ u8  pad60[0x2];
    /* 0x62 */ s16 unk62;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ u8  pad68[0x4];
    /* 0x6C */ u8  unk6C;
    /* 0x6D */ u8  unk6D;
    /* 0x6E */ u8  unk6E;
    /* 0x6F */ u8  unk6F;
} Bd;

typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

extern s8   D_801E7530[];
extern s16  D_801EAB24;
extern u8   D_801EAA55[];
extern u8   D_801EAA56[];
extern u8   D_801EAA57[];
extern u8   D_801ED680[];
extern Sprite *D_802AA798;
extern u8   D_802991A0[];
extern V3   D_801EFCC0;
extern V3   D_8029030C;
extern V3   D_801EFCCC;
extern V3   D_8029F9AC;
extern s32  D_801EFD00;
extern s32  D_801EFCFC;
extern s32  D_801EFCF8;
extern s32  D_8029F9A4;
extern V3   D_8028F914;
extern f32  D_8028F958;
extern V3   D_8028FA00;
extern u8   D_801ED400;
extern u8   D_801ED401;
extern u8   D_801ED402;
extern u8   D_801ED403;
extern s16  D_801ED404;
extern Fog  D_8028D7E0;
extern s16  D_801EC7DA;
extern u8   D_801ED40C[];
extern u8   D_801ED40D[];
extern u8   D_801ED40E[];
extern V3   D_801F95C8;
extern V3   D_801F95F0;
extern CamSph *D_801E76B0;
extern s16  D_80297C20;
extern Act *D_801EFCF0;
extern s16  D_801EFD44;
extern u8   D_80297C10[];
extern u8   D_80297C18[];
extern V4   D_801ED3D0;
extern BdNode D_8028F350;

extern void *func_801D211C(void *dst, void *src, s32 n);
extern void  func_80178A58(s32 a, s32 b, s32 c);
extern void  func_80178B6C(s32 a, s32 b, f32 *c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i, f32 j);
extern void *func_8013FCDC(s32 size, s32 arg1, void *name);
extern s32   func_80147000(s32 arg0);
extern void  func_801B7BD0(Tip *tip);
extern void  func_8014AC1C(void *arg0, s32 arg1);
extern void  func_801890EC(Light *l, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, f32 g, f32 h, f32 i);
extern void  func_80188FD8(Light *l);
extern void  func_801891E4(void *arg0, s32 a, s32 b, s32 c);
extern void *func_80152220(void *arg0, s32 arg1);
extern void  func_8015C350(V4 *dst, f32 *src);
extern void  func_80151FD0(Model2 **dst, s32 arg1, u8 *name, s32 arg3);
extern void  func_80142700(Act *actor, s32 arg1);
extern void  func_80133998(Act *actor, s32 a, s32 b, s32 c, f32 d);
extern void  func_8015C840(Act *actor);
extern void  func_8018A9F8(Wind *w);
extern void  func_801B4030(Water *w);
extern void  func_8014AA20(Bd *b);
extern void  func_8014FCF8(Sprite **dst, s32 arg1, s32 arg2);
extern void  func_80181DC8(u8 *r, u8 *g, u8 *b);

static __inline void setupModel(Act *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5) {
    func_80151FD0(&actor->unkC8, arg1, D_80297C18, 1);
    if (actor->unkC8 != NULL) {
        func_80142700(actor, arg5);
        actor->unk34 = x;
        actor->unk38 = y;
        actor->unk3C = z;
        actor->unkBC = actor->unkC0 = actor->unkC4 = 1.0f;
        actor->unk9C = D_801ED3D0;
        if (!(actor->unk28 & 4)) {
            if (actor->unkC8->unk0C->unk14[0] == 0) {
                actor->unk28 |= 4;
            }
        }
    }
}

s32 func_801835F4(s16 arg0, u8 **pp) {
    s16 sp28[8];
    f32 sp38[3];
    f32 sp48;
    f32 sp4C;
    f32 sp50;
    s32 sp54;
    s32 sp58;
    Tip *tip;
    Light *light;
    CamHolder *ch;
    Act *act;
    Wind *wind;
    Water *water;
    Bd *bd;
    s16 *hdr;
    s16 n;
    s16 m;
    Fog *fog;
    u8 alpha;

    if (arg0 == 0xBD) {
        func_801D211C(sp28, *pp, 6);
        *pp = *pp + 6;
        if (D_801E7530[0] != 0xF) {
            func_80178A58(sp28[0], sp28[1], sp28[2]);
        }
        return 1;
    }
    if (arg0 == 0xBE) {
        func_801D211C(sp28, *pp, 0x10);
        *pp = *pp + 0x10;
        func_801D211C(sp38, *pp, 0xC);
        *pp = *pp + 0xC;
        func_801D211C(&sp48, *pp, 4);
        *pp = *pp + 4;
        if (D_801E7530[0] != 0xF) {
            func_80178B6C(sp28[0], sp28[1], sp38, sp28[2], sp28[3], sp28[4], sp28[5], sp28[6], sp28[7], sp48);
        }
        return 1;
    }
    if (arg0 == 0xA9) {
        func_801D211C(D_801ED680, *pp, 4);
        *pp = *pp + 4;
        return 1;
    }
    if (arg0 == 0xBB) {
        func_801D211C(&sp48, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&sp4C, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&sp50, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(sp28, *pp, 2);
        *pp = *pp + 2;
        tip = func_8013FCDC(0xB8, 1, "tip");
        tip->unk14 = 0;
        n = sp28[0];
        tip->unk18 = n;
        if (D_801EAA55[D_801EAB24 * 0x1C] == 0) {
            if (n == 0xE) {
                tip->unk18 = 0x20;
            }
        }
        tip->unk08.x = sp48;
        tip->unk08.y = sp4C;
        tip->unk08.z = sp50;
        tip->unkB0 = func_80147000(100);
        tip->unk99 |= 1;
        alpha = 0xFF;
        tip->unk2C = alpha;
        if (D_801EAA55[D_801EAB24 * 0x1C] == 0 && tip->unk18 == 0x1F) {
            return 1;
        }
        func_801B7BD0(tip);
        tip->unk80 = D_802AA798;
        tip->unk84 = tip->unk08;
        tip->unk90 = tip->unk92 = 0x2C;
        tip->unk95 = tip->unk96 = tip->unk97 = tip->unk98 = alpha;
        tip->unk9A = -tip->unk80->unk0C / 2;
        tip->unk9B = -tip->unk80->unk0E / 2;
        func_8014AC1C(tip->unk78, 0);
        return 1;
    }
    if (arg0 == 0x97) {
        func_801D211C(sp28, *pp, 6);
        *pp = *pp + 6;
        func_801D211C(&sp48, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&sp4C, *pp, 4);
        *pp = *pp + 4;
        light = func_8013FCDC(0x58, 1, "Light");
        func_801890EC(light, (u8)sp28[0], (u8)sp28[1], (u8)sp28[2], (u8)sp28[0], (u8)sp28[1], (u8)sp28[2], sp48, sp4C, 1.0f);
        func_80188FD8(light);
        light->unk0A = -1;
        light->unk09 = 0;
        light->unk54 = 0.2f;
        return 1;
    }
    if (arg0 == 0x98) {
        func_801D211C(sp28, *pp, 6);
        *pp = *pp + 6;
        func_801891E4(D_802991A0, (u8)sp28[0], (u8)sp28[1], (u8)sp28[2]);
        return 1;
    }
    if (arg0 == 1) {
        func_801D211C(&D_801EFCC0, *pp, 0xC);
        *pp = *pp + 0xC;
        D_8029030C = D_801EFCC0;
        return 1;
    }
    if (arg0 == 2) {
        func_801D211C(sp28, *pp, 2);
        *pp = *pp + 2;
        if (D_801EFD00 != D_801E7530[1]) {
            if (sp28[0] != arg0 || D_801EAA56[D_801EAB24 * 0x1C] == D_801EAA57[D_801EAB24 * 0x1C]) {
                func_801D211C(&D_801EFCCC, *pp, 0xC);
                *pp = *pp + 0xC;
                if (sp28[0] == 3 || (D_801EFD00 != -1 && D_801EFD00 != D_801E7530[1])) {
                    D_801EFCFC = arg0;
                } else {
                    D_801EFCFC = sp28[0];
                }
                D_8029F9AC = D_801EFCCC;
                D_801EFCF8 = 0;
                D_8029F9A4 = 0;
            }
        }
        if (D_801E7530[1] == 0x2A && D_801EFCFC == 0) {
            D_801EFCF8 = 1;
        }
        return 1;
    }
    if (arg0 == 3) {
        func_801D211C(&D_8028F914, *pp, 0xC);
        *pp = *pp + 0xC;
        func_801D211C(&D_8028F958, *pp, 8);
        *pp = *pp + 8;
        D_8028FA00 = D_8029030C;
        return 1;
    }
    if (arg0 == 0xA5) {
        func_801D211C(&D_801ED403, *pp, 1);
        *pp = *pp + 1;
        func_801D211C(&D_801ED400, *pp, 1);
        *pp = *pp + 1;
        func_801D211C(&D_801ED401, *pp, 1);
        *pp = *pp + 1;
        func_801D211C(&D_801ED402, *pp, 1);
        *pp = *pp + 1;
        func_801D211C(&D_801ED404, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(&D_801EC7DA, *pp, 2);
        *pp = *pp + 2;
        fog = (Fog *)&D_801ED400;
        func_80181DC8(&fog->r, &fog->g, &fog->b);
        D_8028D7E0 = *fog;
        return 1;
    }
    if (arg0 == 0xBF) {
        func_801D211C(sp28, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(&sp54, *pp, 4);
        *pp = *pp + 4;
        ch = func_80152220(D_801EFCF0->unkC8->unk0C, sp54);
        if (sp28[0] == 0) {
            D_801E76B0 = func_8013FCDC(0x168, 1, "CamColSph");
            D_80297C20 = 0;
            ch->unk3C = (CamSph *)&D_801F95C8;
            D_801F95C8.x = D_801F95C8.y = D_801F95C8.z = 0.0f;
        } else if (sp28[0] == 1) {
            ch->unk3C = (CamSph *)&D_801F95F0;
            ch->unk3C->unk00 = 0.0f;
            ch->unk3C->unk04 = 0.0f;
            ch->unk3C->unk08 = 100.0f;
        } else {
            m = D_80297C20;
            D_80297C20 = m + 1;
            ch->unk3C = &D_801E76B0[m];
            ch->unk3C->unk00 = 0.0f;
            ch->unk3C->unk04 = 0.0f;
            ch->unk3C->unk08 = 0.0f;
        }
        ch->unk3C->unk22 = 0x10;
        ch->unk3C->unk18 = 0;
    }
    if (arg0 == 0x91 || arg0 == 0x92 || arg0 == 0xBC) {
        if (arg0 == 0x91 || arg0 == 0xBC) {
            act = func_8013FCDC(0xE4, 1, "Bkg_Actor");
            act->unk28 = 0x10004;
            D_801EFD44 = arg0;
            D_801EFCF0 = act;
        } else if (arg0 == 0x92) {
            act = func_8013FCDC(0xE4, 1, "Land_Actor");
            act->unk28 = 0x10000;
            D_801EFD44 = 0x92;
            D_801EFCF0 = act;
        }
        func_801D211C(&sp58, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&D_80297C10[8], *pp, 8);
        *pp = *pp + 8;
        func_801D211C(&sp48, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&sp4C, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&sp50, *pp, 4);
        *pp = *pp + 4;
        if (arg0 == 0xBC) {
            act->unk20 = 0x3F;
            setupModel(act, sp58, sp48, sp4C, sp50, 4);
            if (D_801E7530[1] < 0x2E && D_801E7530[1] != 0x12) {
                func_80133998(act, 0, 1, 0, 1.0f);
            } else {
                func_80133998(act, 0, 0, 0, 1.0f);
            }
        } else {
            act->unk20 = 0x3C;
            setupModel(act, sp58, sp48, sp4C, sp50, 0);
        }
        func_8015C840(act);
        return 1;
    }
    if (arg0 == 0x93) {
        func_801D211C(sp38, *pp, 0xC);
        *pp = *pp + 0xC;
        func_8015C350(&D_801EFCF0->unk9C, sp38);
        return 1;
    }
    if (arg0 == 0x94) {
        func_801D211C(&D_801EFCF0->unkBC, *pp, 0xC);
        *pp = *pp + 0xC;
        return 1;
    }
    if (arg0 == 0x8C) {
        wind = func_8013FCDC(0x3C, 1, "Wind");
        func_801D211C(&wind->unk00, *pp, 0xC);
        *pp = *pp + 0xC;
        func_801D211C(&wind->unk0C, *pp, 0xC);
        *pp = *pp + 0xC;
        func_801D211C(&wind->unk18, *pp, 0xC);
        *pp = *pp + 0xC;
        func_801D211C(&wind->unk28, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&wind->unk2C, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&wind->unk24, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&wind->unk30, *pp, 4);
        *pp = *pp + 4;
        func_8018A9F8(wind);
        return 1;
    }
    if (arg0 == 0xA0) {
        water = func_8013FCDC(0x3C, 1, "Water");
        func_801D211C(&water->unk0C, *pp, 0xC);
        *pp = *pp + 0xC;
        func_801D211C(&water->unk18, *pp, 0xC);
        *pp = *pp + 0xC;
        func_801D211C(&water->unk30, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&water->unk24, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&water->unk2C, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&water->unk38, *pp, 2);
        *pp = *pp + 2;
        func_801B4030(water);
        water->unk34 = water->unk30;
        if (water->unk30 - 25.0f < water->unk10) {
            water->unk10 = water->unk30 - 25.0f;
        }
        if (water->unk1C < (water->unk30 + 25.0f) - water->unk10) {
            water->unk1C = (water->unk30 + 25.0f) - water->unk10;
        }
        act = func_8013FCDC(0xE4, 1, "Wtr_Actor");
        act->unk20 = 0x3E;
        act->unk28 |= 0x10004;
        func_801D211C(&sp58, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&D_80297C10[8], *pp, 8);
        *pp = *pp + 8;
        func_801D211C(&sp48, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&sp4C, *pp, 4);
        *pp = *pp + 4;
        func_801D211C(&sp50, *pp, 4);
        *pp = *pp + 4;
        setupModel(act, sp58, sp48, sp4C, sp50, 0);
        func_8015C840(act);
        water->unk08 = act;
        act->unkC8->unk0C->unk32 |= 0x20;
        return 1;
    }
    if (arg0 == 0x99) {
        bd = func_8013FCDC(0x70, 1, "Backdrop");
        func_8014AA20(bd);
        func_801D211C(&sp54, *pp, 4);
        *pp = *pp + 4;
        func_8014FCF8(&bd->unk48, sp54, 1);
        bd->unk48->unk0E = bd->unk48->unk0E - 1;
        hdr = sp28;
        func_801D211C(hdr, *pp, 6);
        *pp = *pp + 6;
        bd->unk0C = sp28[0];
        bd->unk10 = sp28[1];
        bd->unk54 = sp28[2];
        func_801D211C(&bd->unk66, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(&bd->unk58, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(&bd->unk5A, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(&bd->unk5C, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(&bd->unk5E, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(&bd->unk62, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(&bd->unk64, *pp, 2);
        *pp = *pp + 2;
        func_801D211C(hdr, *pp, 2);
        *pp = *pp + 2;
        if ((u8)D_801E7530[1] < 8) {
            bd->unk6C = D_801ED40C[D_801E7530[1] * 4];
            bd->unk6D = D_801ED40D[D_801E7530[1] * 4];
            bd->unk6E = D_801ED40E[D_801E7530[1] * 4];
            bd->unk6F = 0xFF;
        } else {
            bd->unk6C = 0xFF;
            bd->unk6D = 0xFF;
            bd->unk6E = 0xFF;
            bd->unk6F = 0xFF;
        }
        if (sp28[0] != 0) {
            bd->unk08 = &D_8028F350;
            for (sp58 = 0; sp58 < sp28[0]; sp58++) {
                bd->unk08 = bd->unk08->next;
            }
        }
        return 1;
    }
    return 0;
}
