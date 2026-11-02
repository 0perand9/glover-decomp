#include "common.h"

/* ---- typedefs copied verbatim from src/code_8019A990.c, with newly
 * discovered fields filled into the recovered padding (all additions are
 * reported in the handback). ---- */
typedef struct UnkCC {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ f32 unk08;
} UnkCC;

typedef struct UnkD0 {
    /* 0x00 */ u8  pad00[0x4];
    /* 0x04 */ s32 unk04;          /* NEW: func_8016049C arg1 */
    /* 0x08 */ u8  pad08[0x4];
    /* 0x0C */ s32 unk0C;          /* NEW: func_8016049C arg2 */
    /* 0x10 */ u8  pad10[0x38];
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
    /* 0x078 */ u8  pad078[0x20];
    /* 0x098 */ f32 unk98;          /* NEW: timer/cooldown float */
    /* 0x09C */ u8  pad09C[0xEC];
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
    /* 0x08 */ s32 unk08;          /* NEW: a flag, cleared to 0 in several places */
    /* 0x0C */ f32 len;
    /* 0x10 */ u8  pad10[0x34];
    /* 0x44 */ s16 unk44;          /* NEW */
    /* 0x46 */ u8  pad46[0x2];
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
    /* 0x064 */ u8  pad064[0x18];
    /* 0x07C */ f32 unk07C;
    /* 0x080 */ u8  pad080[0x8];
    /* 0x088 */ f32 unk088;
    /* 0x08C */ u8  pad08C[0x20];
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
    /* 0x0E6 */ u8  pad0E6[0x4A];
    /* 0x130 */ u8  unk130;         /* NEW: sub-object whose address is taken */
    /* 0x131 */ u8  pad131[0x117];
    /* 0x248 */ s16 unk248;
    /* 0x24A */ u8  pad24A[0x6];
    /* 0x250 */ void *unk250;       /* NEW */
    /* 0x254 */ u8  unk254;         /* NEW */
    /* 0x255 */ u8  pad255[0x3];
    /* 0x258 */ s32 unk258;
    /* 0x25C */ s32 unk25C;
    /* 0x260 */ u8  pad260[0xC];
    /* 0x26C */ s32 unk26C;         /* NEW */
    /* 0x270 */ f32 unk270;         /* NEW */
    /* 0x274 */ u8  pad274[0x4];
    /* 0x278 */ s16 unk278;
    /* 0x27A */ s16 unk27A;
    /* 0x27C */ s32 unk27C;         /* NEW: flag word */
    /* 0x280 */ u8  pad280[0x10];
    /* 0x290 */ Vec3 unk290;
    /* 0x29C */ Vec3 unk29C;
    /* 0x2A8 */ u8  pad2A8[0x10];
    /* 0x2B8 */ s16 unk2B8;         /* NEW */
    /* 0x2BA */ u8  pad2BA[0xE];
    /* 0x2C8 */ u8  unk2C8[0x38];
} Unk300;

extern Unk300 D_802996E8[];

/* The global that holds the "currently active" Unk300 and an adjacent Vec3.
 * Its container (the World object at -0x2C) is not recovered in this TU, so it
 * is declared here as its own aggregate and the World base is reached by the
 * offset the ROM uses. */
typedef struct ObjF {
    /* 0x00 */ Unk300 *unk00;
    /* 0x04 */ u8  pad04[0x4];
    /* 0x08 */ Vec3 unk08;
} ObjF;
extern ObjF D_8029F9A4;

extern Unk300 *D_8029F46C;
extern s8  D_8029F486;
extern f32 D_8029F9D4;

extern s32 D_802004E0;

extern Vec3 D_801ED3C4;

extern f32 D_8010AD6C;
extern f32 D_8010AD70;
extern f32 D_8010AD74;
extern f32 D_8010AD78;
extern f32 D_8010AD7C;
extern f32 D_8010AD80;
extern f32 D_8010AD84;
extern f32 D_8010AD88;
extern f32 D_8010AD8C;
extern f32 D_801F01EC;

extern void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
extern void func_80133998(void *o, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
extern s32  func_80147000(s16 arg0);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern s32  func_8015C4C8(void);
extern void func_8016049C(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80194D30(Unk300 *o, Vec3 *arg1, s32 arg2, s32 arg3);
extern void func_801936CC(Unk300 *o, Vec3 *arg1, s32 arg2, s32 arg3);
extern void func_80133B9C(Unk300 *o);
extern void func_801963AC(void);
extern void func_80160B6C(Unk300 *o, void *arg1, f32 arg2, f32 arg3);
extern void func_801982F0(Unk300 *o);
extern void func_801490AC(Vec3 *a, Vec3 *b, f32 c);
extern void func_8014932C(Vec3 *a, Vec3 *b);
extern void func_801971A8(Vec3 *a);
extern void func_801B0DDC(void);

void func_801A21B8(Unk300 *o) {
    Vec3 sp18;

    if (D_802004E0 == 1) {
        o->unk2B8 = 10000;
        o->unk26C = o->unkD4->unk02;
    }
    if (o->unk2B8 != 0) {
        return;
    }
    if (D_802004E0 < 500) {
        if (o->unkE4 == 9) {
            o->unk27A = 1;
        }
    }
    if (D_802004E0 % 50 == 0) {
        if (func_80147000(20) < 5) {
            func_80178134((s16)(func_80147000(2) + 0x4E), &o->unk034, 0x64, 0x80);
        }
    }
    if (o->unk258 != 0 && o->unkE4 == 7 && o->unk27A == -1 && o->unkDC->unk08 != 0) {
        o->unkDC->unk08 = 0;
        if (o->unkDC->unk44 == 0) {
            func_80133998(o, 9, 1, 1, 0.0f);
        }
    }
    if (o->unk248 < 2) {
        if (func_8015C4C8()) {
            o->unk248 = 2;
        }
    }
    if (o->unkDC->unk02 == 10) {
        if (D_8029F9A4.unk00 != o) {
            if ((o->unkDC->len + D_8010AD6C) >= o->unkDC->start) {
                s32 i = o->unkD4->unk02;
                i = 3 - i;
                D_802996E8[i].unk26C = 1;
                D_802996E8[i].unk248 = 0x46;
                if (&D_802996E8[i] == D_8029F9A4.unk00) {
                    D_802996E8[i].unk250 = &D_802996E8[i].unk130;
                    func_80197794(&D_802996E8[i], 4, 1);
                }
                func_80194D30(o, &D_801ED3C4, 2, 0x20080);
            }
        }
        func_8016049C(o, o->unkD0->unk04, o->unkD0->unk0C);
        o->unkD8->unk98 = 0.0f;
    } else {
        o->unkD8->unk98 = D_8010AD70;
    }
    if (D_8029F9A4.unk00 == o) {
        if (o->unk248 == 0x10) {
            o->unk250 = &o->unk130;
            func_80197794(o, 1, 1);
        } else {
            if ((f32)o->unk25C >= D_801F01EC) {
                if (func_80147000(5) == 0) {
                    o->unkDC->unk08 = 0;
                    func_80133B9C(o);
                    o->unk278 = 0x50;
                    func_80133998(o, 0xC, 0, 1, 0.0f);
                    func_80133998(o, 0, 0, 1, 0.0f);
                    func_80133998(o, 9, 1, 1, 0.0f);
                    {
                        s32 i = o->unkD4->unk02;
                        i = 3 - i;
                        o->unk26C = 0;
                        D_802996E8[i].unk26C = 0;
                    }
                    o->unk250 = &o->unk130;
                    func_80197794(o, 1, 1);
                    o->unk248 = 0x46;
                    o->unk278 = 2;
                }
            }
        }
    } else {
        if (o->unk26C == 1) {
            if (o->unk278 == 0) {
                func_801936CC(o, &D_8029F9A4.unk08, 0, 1);
            }
        } else if (o->unkE4 == 4) {
            o->unk250 = &o->unk130;
            func_80197794(o, 1, 1);
        }
    }
    if ((o->unk27C & 8) && o->unkDC->unk02 != 6 && o->unkDC->unk02 != 4) {
        if (D_8029F9A4.unk00 == o) {
            s32 i = o->unkD4->unk02;
            i = 3 - i;
            o->unk26C = 0;
            D_802996E8[i].unk26C = 0;
            func_801963AC();
            if (D_802996E8[i].unk258 == 0) {
                func_80197794(&D_802996E8[i], 1, 1);
            }
            D_8029F9D4 = D_8010AD74;
            func_80160B6C(o, (void *)((u8 *)&D_8029F9A4 - 0x2C), -3.0f, 30.0f);
        } else {
            o->unk248 = 0xAA;
            func_80133B9C(o);
            o->unkDC->unk08 = 0;
            func_80133998(o, 0xB, 0, 0, 0.0f);
            func_80133998(o, 6, 1, 1, 0.0f);
            func_80133998(o, 1, 0, 1, 0.0f);
            o->unk270 = D_8010AD78;
        }
    }
    if (o->unkDC->unk02 == 0xB || o->unkDC->unk02 == 1 || o->unkDC->unk02 == 6) {
        if (o->unkDC->unk04 == 2) {
            func_80133998(o, 9, 1, 0, 0.0f);
        }
        o->unk278 = 2;
    } else if (o->unkDC->unk02 == 0xC) {
        if (o->unkDC->start > D_8010AD7C) {
            if (D_8029F486 != 2) {
                D_8029F9A4.unk00 = 0;
                D_8029F46C = 0;
                func_80178134(0x51, &o->unk034, 0x96, 0x80);
                func_801B0DDC();
            }
        }
    }
    if (o->unkDC->unk02 == 6) {
        sp18.x = 0.0f;
        sp18.z = D_8010AD80;
        func_801490AC(&sp18, &sp18, o->unk07C);
        func_8014932C(&sp18, &o->unk034);
        sp18.y = o->unk034.y + D_8010AD84;
        func_801971A8(&sp18);
        if (o->unk270 != 0.0f) {
            o->unk270 = o->unk270 - D_8010AD88;
            if (o->unk270 == 0.0f) {
                o->unkDC->unk08 = 0;
            }
        }
        if (o->unk27C & 8) {
            if (o->unk258 != 0) {
                func_801982F0(o);
                func_80197794(o, o->unk254, 0);
            }
            func_80133998(o, 4, 0, 0, 0.0f);
            func_80133998(o, 6, 1, 1, 0.0f);
            func_80133998(o, 1, 0, 1, 0.0f);
            o->unk270 = D_8010AD8C;
        }
    }
}
