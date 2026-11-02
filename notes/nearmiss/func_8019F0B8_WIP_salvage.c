#include "common.h"

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

typedef struct UnkD0 {
    /* 0x00 */ u8  pad00[0x4];
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  pad08[0x4];
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8  pad10[0x8];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8  pad1C[0xC];
    /* 0x28 */ f32 unk28;
    /* 0x2C */ u8  pad2C[0x1C];
    /* 0x48 */ f32 unk48;
    /* 0x4C */ u8  pad4C[0x4];
} UnkD0;

typedef struct UnkD8 {
    /* 0x000 */ u8  pad000[0x70];
    /* 0x070 */ f32 unk70;
    /* 0x074 */ f32 unk74;
    /* 0x078 */ u8  pad078[0x110];
    /* 0x188 */ u8  unk188;
    /* 0x189 */ u8  unk189;
} UnkD8;

typedef struct SpanR {
    /* 0x00 */ u8  pad00[0x2];
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ u8  pad08[0x4];
    /* 0x0C */ f32 len;
    /* 0x10 */ u8  pad10[0x38];
    /* 0x48 */ Vec3 *unk48;
    /* 0x4C */ f32 start;
} SpanR;

typedef struct Unk300 {
    /* 0x000 */ u8  pad000[0x22];
    /* 0x022 */ s8  unk022;
    /* 0x023 */ u8  pad023[0x5];
    /* 0x028 */ s32 flags;
    /* 0x02C */ u8  pad02C[0x4];
    /* 0x030 */ f32 unk030;
    /* 0x034 */ Vec3 unk034;
    /* 0x040 */ u8  pad040[0x18];
    /* 0x058 */ f32 unk058;
    /* 0x05C */ f32 unk05C;
    /* 0x060 */ f32 unk060;
    /* 0x064 */ u8  pad064[0xC];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ u8  pad074[0x4];
    /* 0x078 */ f32 unk078;
    /* 0x07C */ f32 unk07C;
    /* 0x080 */ u8  pad080[0x4];
    /* 0x084 */ f32 unk084;
    /* 0x088 */ f32 unk088;
    /* 0x08C */ f32 unk08C;
    /* 0x090 */ u8  pad090[0xC];
    /* 0x09C */ f32 unk09C[4];
    /* 0x0AC */ f32 unkAC;
    /* 0x0B0 */ f32 unkB0;
    /* 0x0B4 */ f32 unkB4;
    /* 0x0B8 */ f32 unkB8;
    /* 0x0BC */ f32 unkBC;
    /* 0x0C0 */ f32 unkC0;
    /* 0x0C4 */ f32 unkC4;
    /* 0x0C8 */ u8  pad0C8[0x4];
    /* 0x0CC */ void *unkCC;
    /* 0x0D0 */ UnkD0 *unkD0;
    /* 0x0D4 */ void *unkD4;
    /* 0x0D8 */ UnkD8 *unkD8;
    /* 0x0DC */ SpanR *unkDC;
    /* 0x0E0 */ u8  pad0E0[0x4];
    /* 0x0E4 */ s16 unkE4;
    /* 0x0E6 */ u8  pad0E6[0x162];
    /* 0x248 */ s16 unk248;
    /* 0x24A */ u8  pad24A[0xE];
    /* 0x258 */ s32 unk258;
    /* 0x25C */ s32 unk25C;
    /* 0x260 */ u8  pad260[0xC];
    /* 0x26C */ s32 unk26C;
    /* 0x270 */ u8  pad270[0x8];
    /* 0x278 */ s16 unk278;
    /* 0x27A */ s16 unk27A;
    /* 0x27C */ s32 unk27C;
    /* 0x280 */ u8  pad280[0x80];
} Unk300;

typedef struct Unk997C0 {
    /* 0x00 */ u8  pad00[0x7C];
    /* 0x7C */ Vec3 unk7C;
} Unk997C0;

/* run-43 pooled float constants (loaded lwc1 %lo in the ROM; externs so cc1
 * reproduces the loads without emitting a duplicate pool). */
extern f32 D_8010AB00, D_8010AB04;
extern f32 D_8010AB08, D_8010AB0C, D_8010AB10, D_8010AB14, D_8010AB18;
extern f32 D_8010AB1C, D_8010AB20, D_8010AB24, D_8010AB28;
extern f32 D_8010AB2C, D_8010AB30, D_8010AB34, D_8010AB38;
extern const f32 D_8010AB3C;   /* 4.0f, hoisted into $f20 across func_80160228 */
extern f32 D_8010AB40, D_8010AB44, D_8010AB48, D_8010AB4C;
extern f32 D_8010AB50, D_8010AB54, D_8010AB58, D_8010AB5C;
extern f32 D_8010AB60, D_8010AB64, D_8010AB70;
extern f32 D_8010AB8C, D_8010AB98, D_8010AB9C, D_8010ABA0;
extern f64 D_8010AB68, D_8010AB74, D_8010AB7C, D_8010AB84, D_8010AB90;

extern Vec3 D_8029030C;
extern Vec3 D_8029F9AC;
extern f32  D_8028FB24;
extern f32  D_8028FBCC;
extern f32  D_80299764;
extern f32  D_8029F9EC;
extern s32  D_8028FAF8;
extern Vec3 D_8028FAFC;
extern SpanR *D_802997C4;
extern Unk997C0 *D_802997C0;
extern s8   D_8029F486;
extern s8   D_8029F487;
extern s32  D_80290134;
extern s32  D_80290300;
extern f32  D_80290330[];
extern f32  D_80290338;
extern f32  D_80290348;
extern Unk300 D_80299CE8;
extern s32  D_801EEB70;
extern s32  D_80299F54;
extern s32  D_80299F40;
extern s16  D_80299F30;

extern f32  sqrtf(f32 x);
extern void func_80149568(Vec3 *v);
extern void func_80149374(Vec3 *dst, Vec3 *a, Vec3 *b);
extern void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
extern void func_80160228(Unk300 *o, s32 arg1);
extern s32  func_80160E00(Unk300 *o, Vec3 *p, f32 k);
extern f32  func_80148E48(Vec3 *a, Vec3 *b);
extern f32  func_80148DB0(Vec3 *a, Vec3 *b);
extern f32  func_80147460(f32 y, f32 x);
extern f32  func_801496C8(f32 a);
extern void func_801490AC(Vec3 *dst, Vec3 *src, f32 angle);
extern void func_8014932C(Vec3 *a, Vec3 *b);
extern void func_8015C350(void *a, void *b);
extern void func_80195D50(Unk300 *o);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80167604(s32 arg0);
extern void func_801A9054(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80160830(Unk300 *o, s32 arg1);
s32 func_801A2944(f32 x, Unk300 *o);

void func_8019F0B8(Unk300 *o) {
    Vec3 sp10;
    Vec3 sp20;
    f32 dist;
    f32 angle;

    sp10.x = o->unk034.x;
    sp10.y = D_8029030C.y;
    sp10.z = o->unk034.z;
    sp20.x = D_8029030C.x - sp10.x;
    sp20.y = D_8029030C.y - sp10.y;
    sp20.z = D_8029030C.z - sp10.z;
    func_80149568(&sp20);
    sp20.x = sp20.x * D_8028FB24;
    sp20.z = sp20.z * D_8028FB24;
    func_80149374(&sp10, &D_8029030C, &sp20);
    sp10.y = sp10.y + D_8010AB00;
    if (sqrtf(sp10.x * sp10.x + sp10.z * sp10.z) < D_8010AB04) {
        D_8028FAF8 = 1;
        D_8028FAFC = sp10;
    }

    if (o->unk26C == 0) {
        o->unkDC->len = D_802997C4->len;
        if (func_801A2944(D_8010AB08, o) || func_801A2944(D_8010AB0C, o) ||
            func_801A2944(D_8010AB10, o) || func_801A2944(D_8010AB14, o) ||
            func_801A2944(D_8010AB18, o) || func_801A2944(D_8010AB1C, o) ||
            func_801A2944(D_8010AB20, o) || func_801A2944(D_8010AB24, o) ||
            func_801A2944(D_8010AB28, o)) {
            func_80178134(0x10, &o->unk034, 0x64, 0x80);
        }
        o->unk034 = D_802997C0->unk7C;
        o->unk088 = o->unk07C = D_80299764;
        o->unkDC->len = 0.0f;
        o->unkDC->start = D_802997C4->start;
        return;
    }

    if (o->unkDC->unk02 == 15) {
        if (func_801A2944(D_8010AB2C, o) || func_801A2944(D_8010AB30, o) ||
            func_801A2944(D_8010AB34, o) || func_801A2944(D_8010AB38, o)) {
            func_80178134(0x10, &o->unk034, 0x64, 0x80);
        }
    }

    if (o->unk26C >= 10) {
        o->unkD0->unk28 = o->unkD0->unk28 * D_8010AB3C;
        func_80160228(o, 2);
        o->unkD0->unk28 = o->unkD0->unk28 / D_8010AB3C;
        o->unk248 = 2;
        o->unk26C = o->unk26C - 1;
        if (o->unk26C < 31) {
            o->unk08C = 0.0f;
            o->unk084 = 0.0f;
            if (o->unk26C == 30) {
                o->unk05C = D_8010AB40;
                o->unkD8->unk74 = o->unkD8->unk74 - D_8010AB44;
            }
            if (o->unk26C == 9) {
                o->unk26C = 1;
            }
            return;
        }
        if ((o->unk27C & 8) ||
            ((o->flags & 0x04000000) && D_8029F487 == 1 && D_8029F9EC > D_8010AB48)) {
            func_80195D50(o);
            D_801EEB70 = 300;
            func_80197794(&D_80299CE8, 0, 1);
            D_80299F54 = 2;
            D_80299F40 = 0;
            D_80299F30 = 0;
        }
        return;
    }

    o->unk078 = 0.0f;
    if ((o->unk27C & 8) ||
        ((o->flags & 0x04000000) && D_8029F487 == 1 && D_8029F9EC > D_8010AB4C)) {
        if ((D_80290134 & 1) || o->unkDC->unk02 != 15) {
            func_80167604(0x13);
        } else {
            o->unk26C = 250;
            func_80167604(0x13);
            o->unk08C = D_8010AB50;
            o->unk084 = D_8010AB54;
            o->unk05C = D_8010AB58;
            o->unkD8->unk74 = o->unkD8->unk74 + D_8010AB5C;
            D_80290348 = D_8028FBCC;
            D_80290300 = D_80290300 | 0x01002000;
            D_80290330[0] = D_80290330[0] + D_80290330[0];
            D_80290338 = D_80290338 + D_80290338;
        }
    } else {
        if (o->unk258 == 0) {
            if (o->unkD8->unk188 != 0 && o->unkDC->unk02 == 15 && D_8029F486 != 2) {
                if (func_80148E48(&o->unk034, &D_8029030C) < D_8010AB60 &&
                    func_80160E00(o, (Vec3 *)((u8 *)&D_8029030C - 0x34), 1.0f)) {
                    sp10.x = D_8029030C.x - o->unk034.x;
                    sp10.y = D_8029030C.y - o->unk034.y;
                    sp10.z = D_8029030C.z - o->unk034.z;
                    angle = func_80147460(sp10.x, sp10.z);
                } else {
                    sp10.x = D_8029F9AC.x - o->unk034.x;
                    sp10.y = D_8029F9AC.y - o->unk034.y;
                    sp10.z = D_8029F9AC.z - o->unk034.z;
                    dist = func_80148DB0(&D_8029F9AC, &o->unk034);
                    if (D_8010AB64 < dist) {
                        angle = (f32)((f64)func_80147460(sp10.x, sp10.z) + D_8010AB68);
                    } else if (dist < D_8010AB70) {
                        angle = (f32)((f64)func_80147460(sp10.x, sp10.z) + D_8010AB74);
                    } else {
                        angle = func_80147460(sp10.x, sp10.z);
                    }
                }
                o->unk088 = func_801496C8(angle);
                sp10.x = 0.0f;
                sp10.z = o->unkD0->unk04;
                func_801490AC(&sp10, &sp10, (f32)((f64)o->unk07C + D_8010AB7C));
                func_8014932C((Vec3 *)&o->unk058, &sp10);
            }
        } else {
            o->unk058 = (f32)((f64)o->unk058 * D_8010AB84);
            o->unk060 = (f32)((f64)o->unk060 * D_8010AB84);
        }

        if (o->unkDC->unk02 == 7) {
            if (o->unkDC->start < o->unkDC->len + D_8010AB8C) {
                sp10.x = o->unk034.x - D_8029F9AC.x;
                sp10.y = o->unk034.y - D_8029F9AC.y;
                sp10.z = o->unk034.z - D_8029F9AC.z;
                o->unk078 = func_801496C8((f32)((f64)func_80147460(sp10.y, sqrtf(sp10.x * sp10.x + sp10.z * sp10.z)) - D_8010AB90));
                func_8015C350(&o->unk09C, &o->unk078);
            }
            if (D_8010AB98 <= o->unkDC->start) {
                if (o->unkDC->start <= D_8010AB9C) {
                    o->unk05C = 0.0f;
                }
            }
            if (o->unk248 == 0) {
                if (D_8010ABA0 <= o->unkDC->start && o->unkDC->start < o->unkDC->len + D_8010ABA0) {
                    func_801A9054(o, 0xE, 0);
                    o->unk248 = 0xA;
                }
            }
        }
    }

    func_80160830(o, o->unkD0->unk0C);
}
