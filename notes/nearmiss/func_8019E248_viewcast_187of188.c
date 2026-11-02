#include "common.h"

typedef struct UnkCC {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ f32 unk08;
} UnkCC;

typedef struct UnkD0 {
    /* 0x00 */ u8  pad00[0x48];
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
    /* 0x000 */ u8  pad000[0x70];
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
    /* 0x02C */ u8  pad02C[0x8];
    /* 0x034 */ Vec3 unk034;
    /* 0x040 */ u8  pad040[0x18];
    /* 0x058 */ f32 unk058;
    /* 0x05C */ f32 unk05C;
    /* 0x060 */ f32 unk060;
    /* 0x064 */ u8  pad064[0x14];
    /* 0x078 */ f32 unk078;
    /* 0x07C */ f32 unk07C;
    /* 0x080 */ u8  pad080[0x4];
    /* 0x084 */ f32 unk084;
    /* 0x088 */ f32 unk088;
    /* 0x08C */ s32 unk08C;
    /* 0x090 */ u8  pad090[0xC];
    /* 0x09C */ f32 unk09C;
    /* 0x0A0 */ u8  padA0[0xC];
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
    /* 0x26C */ s32 unk26C;
    /* 0x270 */ u8  pad270[0x8];
    /* 0x278 */ s16 unk278;
    /* 0x27A */ s16 unk27A;
    /* 0x27C */ s32 unk27C;
    /* 0x280 */ u8  pad280[0x10];
    /* 0x290 */ Vec3 unk290;
    /* 0x29C */ Vec3 unk29C;
    /* 0x2A8 */ u8  pad2A8[0x20];
    /* 0x2C8 */ u8  unk2C8[0x38];
} Unk300;

typedef struct Mid {
    /* 0x000 */ u8  pad000[0x78];
    /* 0x078 */ f32 unk078;
    /* 0x07C */ f32 unk07C;
    /* 0x080 */ u8  pad080[0x8];
    /* 0x088 */ f32 unk088;
    /* 0x08C */ u8  pad08C[0x10];
    /* 0x09C */ f32 unk09C;
    /* 0x0A0 */ u8  padA0[0x3C];
    /* 0x0DC */ SpanR *unkDC;
} Mid;
typedef struct SMode  { s16 v; } SMode;
typedef struct STimer { u8 pad[0x178]; s32 v; } STimer;

extern f64 D_8010AA58;
extern f64 D_8010AA60;
extern f64 D_8010AA68;
extern f32 D_8010AA70;

extern void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
extern void func_801785E0(void *arg0, s32 arg1, s32 arg2, Vec3 *arg3, s32 arg4);
extern void func_80178704(void *arg0);
extern void func_80133998(void *o, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
extern f32  func_801494CC(f32 a, f32 b);
extern void func_8015C350(f32 *a, f32 *b);
extern void func_80133BD0(Unk300 *o);

void func_8019E248(Unk300 *o) {
    Mid *m = (Mid *)o;
    SMode  *sm = (SMode  *)((u8 *)m + 0xE4);
    STimer *stm = (STimer *)((u8 *)m + 0xE4);
    s32 fade;

    if (o->unkE4 != 9) {
        o->unk08C = 0;
    }
    if (o->unk258 == 2) {
        func_80178134(0x58, &o->unk034, 0x64, 0x80);
    }
    if (o->unkDC->unk02 == 15 || o->unkDC->unk02 == 13 || o->unkDC->unk02 == 9) {
        fade = (o->unkDC->unk02 == 9) ? 0x96 : 0x78;
        if (*(s32 *)o->unk2C8 == 0) {
            func_801785E0(o->unk2C8, 0x59, 0x64, &o->unk034, fade);
            func_801785E0(&o->unk2C8[0x1C], 0x5A, 0x64, &o->unk034, fade);
        }
    } else {
        func_80178704(o->unk2C8);
        func_80178704(&o->unk2C8[0x1C]);
    }
    if (o->unkE4 == 9) {
        if (o->unk25C == 1) {
            func_80133998(m, 9, 1, 0, 0.0f);
        }
    }
    if (sm->v == 2) {
        if (stm->v == 1) {
            double diff = func_801494CC(m->unk088, m->unk07C) - D_8010AA58;
            if (diff > 0.0 ? diff < D_8010AA60 : -diff < D_8010AA68) {
                func_80133998(m, 0xA, 0, 0, 0.0f);
            }
        }
        if (m->unkDC->unk02 == 0xA) {
            if (m->unkDC->unk04 == 0) {
                m->unk088 = m->unk07C;
            } else {
                m->unk07C = m->unk088;
                func_8015C350(&m->unk09C, &m->unk078);
                func_80133998(m, 5, 1, 0, 0.0f);
                func_80133BD0((Unk300 *)m);
            }
        }
    }
    if ((o->flags & 0x04000000) && o->unk258 == 0) {
        o->unk26C = 0x46;
        o->unk278 = 0x46;
        o->unk084 = D_8010AA70;
        o->unk27C |= 1;
        o->unkDC->len = 0.0f;
    }
    if (o->unk26C > 0) {
        o->unk26C = o->unk26C - 1;
        if (o->unk26C == 0xA) {
            o->unk084 = 0.0f;
            o->unk27C &= ~1;
            o->unkDC->len = o->unkDC->unk48[o->unkDC->unk02].y;
        }
    }
}
