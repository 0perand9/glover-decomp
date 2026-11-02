#include "common.h"

/* ---- typedefs copied from src/code_8019A990.c, with field additions ---- */
typedef struct UnkCC {
    /* 0x00 */ f32 unk00;        /* NEW: lwc1 0x0 */
    /* 0x04 */ u8  pad04[0x4];
    /* 0x08 */ f32 unk08;
} UnkCC;

typedef struct UnkD0 {
    /* 0x00 */ u8  pad00[0x4];
    /* 0x04 */ f32 unk04;        /* NEW: swc1 0x4 */
    /* 0x08 */ u8  pad08[0x20];
    /* 0x28 */ f32 unk28;        /* NEW: swc1 0x28 */
    /* 0x2C */ u8  pad2C[0x1C];
    /* 0x48 */ f32 unk48;
    /* 0x4C */ u8  pad4C[0x4];
} UnkD0;

typedef struct UnkD4 {
    /* 0x00 */ u8  pad00[0x2];
    /* 0x02 */ s8  unk02;
    /* 0x03 */ u8  pad03[0x2D];
    /* 0x30 */ s16 unk30;
} UnkD4;

typedef struct UnkD8 {
    /* 0x000 */ s32 unk00;       /* NEW: lw 0x0 */
    /* 0x004 */ u8  pad004[0x6C];
    /* 0x070 */ f32 unk70;
    /* 0x074 */ f32 unk74;
    /* 0x078 */ u8  pad078[0x110];
    /* 0x188 */ u8  unk188;
} UnkD8;

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

typedef struct SpanR {
    /* 0x00 */ u8  pad00[0x2];
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;        /* NEW: sw 0x8 */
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
    /* 0x030 */ f32 unk030;      /* NEW: lwc1 0x30 */
    /* 0x034 */ Vec3 unk034;
    /* 0x040 */ u8  pad040[0x18];
    /* 0x058 */ f32 unk058;
    /* 0x05C */ f32 unk05C;
    /* 0x060 */ f32 unk060;
    /* 0x064 */ u8  pad064[0x18];
    /* 0x07C */ f32 unk07C;
    /* 0x080 */ u8  pad080[0x8];
    /* 0x088 */ f32 unk088;
    /* 0x08C */ s32 unk08C;      /* NEW: sw 0x8C */
    /* 0x090 */ u8  pad090[0x1C];
    /* 0x0AC */ f32 unkAC;
    /* 0x0B0 */ f32 unkB0;
    /* 0x0B4 */ f32 unkB4;
    /* 0x0B8 */ f32 unkB8;
    /* 0x0BC */ f32 unkBC;
    /* 0x0C0 */ f32 unkC0;
    /* 0x0C4 */ f32 unkC4;
    /* 0x0C8 */ u8  pad0C8[0x4];
    /* 0x0CC */ UnkCC *unkCC;
    /* 0x0D0 */ UnkD0 *unkD0;
    /* 0x0D4 */ UnkD4 *unkD4;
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
    /* 0x26C */ s32 unk26C;      /* NEW: lw 0x26C */
    /* 0x270 */ u8  pad270[0x8];
    /* 0x278 */ s16 unk278;
    /* 0x27A */ s16 unk27A;
    /* 0x27C */ s32 unk27C;      /* NEW: lw/sw 0x27C */
    /* 0x280 */ u8  pad280[0x10];
    /* 0x290 */ Vec3 unk290;
    /* 0x29C */ Vec3 unk29C;
    /* 0x2A8 */ u8  pad2A8[0x20];
    /* 0x2C8 */ u8  unk2C8[0x38];
} Unk300;

/* Camera/view globals this function reads through pointer slots. */
typedef struct Unk997C0 {
    /* 0x00 */ u8   pad00[0xA0];
    /* 0xA0 */ Vec3 unkA0;
} Unk997C0;

typedef struct Unk997C4 {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ f32 unkC;
    /* 0x10 */ u8  pad10[0x3C];
    /* 0x4C */ f32 unk4C;
} Unk997C4;

extern Unk997C0 *D_802997C0;
extern Unk997C4 *volatile D_802997C4;
extern f32 D_80299764;
extern Vec3 D_8029030C;
extern s32 D_802902D8;
extern s32 D_801F19B8;
extern s32 D_801F19BC;

extern f32  sqrtf(f32);
extern void func_80149604(Vec3 *v);
extern void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
extern s32  func_801A2944(f32 x, Unk300 *o);
extern void func_801A9054(Unk300 *o, s32 arg1, s32 arg2);
extern s32  func_80147000(s16 arg0);
extern void func_80133998(void *o, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
extern s32  func_80160E00(Unk300 *o, void *p, f32 x);
extern void func_80133B9C(Unk300 *o);
extern void func_801A02A0(Vec3 *p, s32 a1, f32 a2, f32 a3);
extern void func_801B9974(Vec3 *p, s32 a, f32 b, f32 c, s32 d, s32 e);
extern void func_801490AC(Vec3 *a, Vec3 *b, f32 c);
extern void func_8014932C(Vec3 *a, Vec3 *b);
extern void func_801936CC(Unk300 *o, Vec3 *p, s32 a2, s32 a3);

void func_8019F9F4(Unk300 *o) {
    Vec3 sp18;

    if (o->unk26C == 0) {
        o->unk034 = D_802997C0->unkA0;
        o->unk034.y -= 8.0f;
        o->unk088 = o->unk07C = D_80299764;
        o->unkDC->len = D_802997C4->unkC;
        o->unkDC->start = D_802997C4->unk4C;
        if (137.0f <= o->unkDC->start) {
            if (o->unkDC->start < D_802997C4->unkC + 137.0f) {
                func_801A9054(o, 0xC, 0);
            }
        }
        return;
    }

    if (450.0f < sqrtf(o->unk034.x * o->unk034.x + o->unk034.z * o->unk034.z)) {
        func_80149604(&o->unk034);
        o->unk034.x = o->unk034.x * 450.0f;
        o->unk034.z = o->unk034.z * 450.0f;
    }

    if (o->unkDC->unk02 == 15) {
        if (func_801A2944(179.0f, o) != 0) {
            func_80178134(0x11, &o->unk034, 0x64, 0x80);
        }
    }

    if (o->unkDC->unk04 == 0xD) {
        if (D_801F19B8 != 0 && (D_801F19B8 >= 3 || func_80147000(0xA) < 7)) {
            if (D_801F19BC < 5) {
                func_801A9054(o, 0xC, 0);
            }
        } else {
            func_801A9054(o, 0xB, 0);
        }
        func_80133998(o, 0xF, 1, 1, 0.0f);
    }

    if (o->unk26C == 1) {
        o->unkD0->unk04 = 0.05f;
        o->unkD0->unk28 = 0.05f;
        if (o->unk248 != 0) {
            return;
        }
        if (o->unk26C != 0) {
            if (func_80160E00(o, &D_802902D8, 0.4f) == 0) {
                return;
            }
        }
        o->unk278 = 0x1E;
        o->unk248 = 0x96;
        o->unkDC->unk08 = 0;
        func_80133B9C(o);
        func_80133998(o, 0xC, 0, 1, 0.0f);
        func_80133998(o, 3, 0, 1, 0.0f);
        return;
    }

    o->unkD0->unk04 = 1.0f;
    o->unkD0->unk28 = 0.1f;
    if (o->unk258 != 0) {
        if (o->flags & 0x01000000) {
            if (o->unkD8->unk00 != 0) {
                func_80178134(0xD, &o->unk034, 0xFF, 0x80);
                func_80133998(o, 4, 0, 0, 0.0f);
                func_801A02A0(&o->unk034, 0x1E, -o->unk030 / 1.1, -0.7f);
                func_801B9974(&o->unk034, 5, 5000.0f, 2500.0f, 1, 3);
                o->unk248 = 0x7D0;
                o->unk258 = 0;
                o->unk27C |= 1;
                o->flags &= 0xFEF3FFFF;
                return;
            }
            if (o->unk248 == 0) {
                o->unkDC->unk08 = 0;
                func_80133998(o, 0, 0, 1, 0.0f);
                if (o->unkDC->unk02 == 0) {
                    o->unk05C = o->unk05C - 2.0f;
                }
                o->unk058 = o->unk058 * 0.8;
                o->unk060 = o->unk060 * 0.8;
                return;
            }
            o->unk058 = o->unk058 * 0.8;
            o->unk05C = o->unk05C * 0.8;
            o->unk060 = o->unk060 * 0.8;
            o->unk08C = 0;
            return;
        }
        sp18.x = 0.0f;
        sp18.z = 70.0f;
        func_801490AC(&sp18, &sp18, (f32)o->unk258 / 15.0f);
        func_8014932C(&sp18, &D_8029030C);
        func_801936CC(o, &sp18, 0, 0x2001);
        o->unk05C = o->unk05C + 0.05;
        if (D_8029030C.y + 250.0f <= o->unk034.y) {
            if (100.0f < o->unkCC->unk00) {
                o->unk248 = 0x19;
                o->flags |= 0x010C0000;
            }
        }
        return;
    }

    if (o->unkDC->unk02 == 4) {
        o->unk058 = o->unk05C = o->unk060 = 0.0f;
    } else if (o->unkDC->unk02 == 0xA) {
        o->unk05C = o->unk05C * 0.7;
    }
    if (o->unkDC->unk04 == 5) {
        func_80133998(o, 0xA, 0, 0, 0.0f);
        func_80133998(o, 0xF, 1, 1, 0.0f);
        o->unk05C = 12.0f;
    }
    if (o->unkDC->unk04 == 0xB) {
        o->unk248 = 0;
    }
    if (o->unk248 != 0) {
        return;
    }
    o->unk258 = 1;
    o->unk27C &= ~1;
}
