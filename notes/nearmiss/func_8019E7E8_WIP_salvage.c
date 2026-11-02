#include "common.h"

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

typedef struct Vec4 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 w;
} Vec4;

typedef struct UnkCC {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8  pad04[0x4];
    /* 0x08 */ f32 unk08;
} UnkCC;

typedef struct UnkD0 {
    /* 0x00 */ u8  pad00[0x18];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8  pad1C[0x9];
    /* 0x25 */ u8  unk25;
    /* 0x26 */ u8  pad26[0x2];
    /* 0x28 */ f32 unk28;
    /* 0x2C */ u8  pad2C[0x1C];
    /* 0x48 */ f32 unk48;
    /* 0x4C */ u8  pad4C[0x4];
} UnkD0;

typedef struct UnkD4 {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  pad01[0x1];
    /* 0x02 */ s8  unk02;
    /* 0x03 */ u8  pad03[0x5];
    /* 0x08 */ u8  unk08;
    /* 0x09 */ u8  unk09;
    /* 0x0A */ u8  pad0A[0x26];
    /* 0x30 */ s16 unk30;
} UnkD4;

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

typedef struct SfxSlot {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ u8  pad08[0x30];
} SfxSlot;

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
    /* 0x074 */ u8  pad074[0x8];
    /* 0x07C */ f32 unk07C;
    /* 0x080 */ u8  pad080[0x4];
    /* 0x084 */ f32 unk084;
    /* 0x088 */ f32 unk088;
    /* 0x08C */ f32 unk08C;
    /* 0x090 */ u8  pad090[0x4];
    /* 0x094 */ f32 unk094;
    /* 0x098 */ u8  pad098[0x14];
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
    /* 0x27C */ u8  pad27C[0x14];
    /* 0x290 */ Vec3 unk290;
    /* 0x29C */ Vec3 unk29C;
    /* 0x2A8 */ u8  pad2A8[0x20];
    /* 0x2C8 */ SfxSlot unk2C8;
} Unk300;

typedef struct Mat {
    /* 0x00 */ u8  pad00[0x70];
    /* 0x70 */ f32 unk70;
    /* 0x74 */ f32 unk74;
} Mat;

typedef struct Part {
    /* 0x000 */ u8  pad000[0x8];
    /* 0x008 */ u8  unk08[0x28];
    /* 0x030 */ s32 unk30;
    /* 0x034 */ u8  pad34[0x4];
    /* 0x038 */ f32 unk38;
    /* 0x03C */ u8  pad3C[0xA4];
    /* 0x0E0 */ Mat *unkE0;
    /* 0x0E4 */ u8  padE4[0x3A];
    /* 0x11E */ s16 unk11E;
    /* 0x120 */ s16 unk120;
} Part;

typedef struct Pcl {
    /* 0x000 */ u8  pad000[0x100];
    /* 0x100 */ s16 unk100;
    /* 0x102 */ s16 unk102;
    /* 0x104 */ u8  pad104[0x5];
    /* 0x109 */ u8  unk109;
    /* 0x10A */ u8  pad10A[0xA];
    /* 0x114 */ u16 unk114;
    /* 0x116 */ u16 unk116;
} Pcl;

typedef struct Spawn {
    /* 0x000 */ u8  pad000[0x188];
    /* 0x188 */ u8  unk188;
} Spawn;

typedef struct GlobalF9A4 {
    /* 0x00 */ s32  unk00;
    /* 0x04 */ u8   pad04[0x4];
    /* 0x08 */ Vec3 unk08;
    /* 0x14 */ u8   pad14[0x18];
    /* 0x2C */ Vec3 unk2C;
} GlobalF9A4;

extern Unk300 D_802996E8[];
extern s32 D_802004E0;

extern Spawn *D_8029FA50;
extern s16 D_8028FBF6;
extern u8  D_8028FBFB;
extern GlobalF9A4 D_8029F9A4;
extern Vec4 D_801ED3E0;

extern const f32 D_8010AA94;
extern const f32 D_8010AA98;
extern const f32 D_8010AA9C;
extern const f32 D_8010AAA0;
extern const f32 D_8010AAA4;
extern const f32 D_8010AAA8;
extern const f32 D_8010AAAC;
extern const f64 D_8010AAB0;
extern const f32 D_8010AAB8;
extern const f32 D_8010AABC;
extern const f64 D_8010AAC0;
extern const f64 D_8010AAC8;
extern const f32 D_8010AAD0;
extern const f32 D_8010AAD4;
extern const f32 D_8010AAD8;
extern const f32 D_8010AADC;
extern const f32 D_8010AAE0;
extern const f32 D_8010AAE4;
extern const f32 D_8010AAE8;
extern const f64 D_8010AAEC;
extern const f32 D_8010AAF4;
extern const f32 D_8010AAF8;
extern const f32 D_8010AAFC;
extern const f32 D_801F0DA0;

extern s32  func_801A2944(f32 x, Unk300 *o);
extern void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
extern void func_801490AC(Vec3 *dst, Vec3 *src, f32 angle);
extern void func_8014932C(Vec3 *a, Vec3 *b);
extern void func_80149318(Vec3 *dst, Vec3 *src);
extern void func_80149604(Vec3 *v);
extern void func_80148D50(Vec3 *a, Vec3 *b, f32 s);
extern void func_80149428(Vec3 *dst, Vec3 *a, Vec3 *b);
extern void func_801B614C(Vec3 *a0, Vec3 *a1, s32 a2, f32 a3, f32 a4, Vec4 *a5);
extern Pcl  *func_801B66D4(s32 arg0, Vec3 *arg1, Vec3 *arg2, s32 arg3, s32 arg4);
extern Part *func_801A9054(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80142700(void *arg0, s32 arg1);
extern void func_801A02A0(Vec3 *p, s32 a, f32 b, f32 c);
extern void func_801B9974(Vec3 *p, s32 a, f32 b, f32 c, s32 d, s32 e);
extern void func_801B9894(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4);
extern void func_801785E0(void *arg0, s32 arg1, s32 arg2, Vec3 *arg3, s32 arg4);
extern void func_80178704(void *arg0);
extern f32  func_801496C8(f32 a);
extern s32  func_80147000(s16 arg0);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80195D50(Unk300 *o);
extern f32  sqrtf(f32 x);

void func_8019E7E8(Unk300 *o) {
    Vec3 sp18;
    Vec3 sp28;
    s32 s4;
    s32 i;
    f32 angle;
    Pcl *pcl;
    Part *part;

    if (o->unkD4->unk30 != 0) {
        o->unkD4->unk30 = o->unkD4->unk30 - 1;
    }

    if (o->unkD8->unk188 != 0 && o->unkCC->unk00 <= o->unk030 + D_8010AA98) {
        o->flags &= ~0x80000;
    } else {
        o->flags |= 0x80000;
    }

    if (o->unkDC->unk02 == 0xF) {
        if (func_801A2944(D_8010AA9C, o) != 0) {
            func_80178134(0xE, &o->unk034, 0x64, 0x80);
        } else if (func_801A2944(D_8010AAA0, o) != 0) {
            func_80178134(0xF, &o->unk034, 0x64, 0x80);
        }
    }

    if (o->unkD4->unk09 != 0) {
        sp18.x = 0.0f;
        sp18.z = D_8010AAA4;
        func_801490AC(&sp18, &sp18, o->unk07C);
        func_8014932C(&sp18, &o->unk034);
        sp18.y = o->unk034.y;
        func_801B614C(&sp18, (Vec3 *)&o->unk058, 0, -7.5f, D_8010AAA8, &D_801ED3E0);
        if ((o->unk094 != 0.0f && D_802004E0 % 3 == 0) || D_802004E0 % 10 == 0) {
            sp28.x = (f32)(func_80147000(5) - 2);
            sp28.y = (f32)(func_80147000(9) + 4);
            sp28.z = (f32)(func_80147000(5) - 2);
            sp18.y = sp18.y - D_8010AAAC;
            pcl = func_801B66D4(3, &sp18, &sp28, 0, 0);
            if (pcl != 0) {
                if (func_80147000(0xA) < 5) {
                    pcl->unk109 |= 2;
                }
            }
        }
    }

    if (o->unk26C != 2) {
        f32 t = o->unk094;
        if ((0.0f < t ? t : -t) < D_8010AAB0) {
            o->unk278 = 0;
            o->unkD0->unk25 = 1;
            o->unk094 = 0.0f;
        }
    }

    if (o->unkDC->unk02 == 0xC) {
        if (D_8010AAB8 <= o->unkDC->start && o->unkDC->start <= D_8010AABC) {
            if (o->unk2C8.unk00 == 0) {
                func_801785E0(&o->unk2C8, 0xC, 0x64, &o->unk034, 0x80);
            }
            part = func_801A9054(o, 0xD, 0);
            if (part != 0) {
                part->unk30 |= 8;
                part->unk120 = 0xB;
                part->unk11E = 0xB;
                func_80142700(&part->unk08, 2);
                part->unk38 = D_801F0DA0;
                part->unkE0->unk74 = D_801F0DA0;
                part->unkE0->unk70 = D_801F0DA0;
            }
        }
    } else {
        if (o->unk2C8.unk00 != 0) {
            o->unk2C8.unk04 = o->unk2C8.unk04 - 5;
            if (o->unk2C8.unk04 <= 0) {
                func_80178704(&o->unk2C8);
            }
        }
    }

    if (o->unkDC->unk02 == 8 && o->unkD8->unk188 != 0 && o->unkD8->unk189 == 0) {
        func_80178134(0xD, &o->unk034, 0xFF, 0x80);
        func_801A02A0(&o->unk034, 0x15, (f32)(-o->unk030 / D_8010AAC0), -0.7f);
        func_801B9974(&o->unk034, 5, 5000.0f, 2500.0f, 1, 3);
        angle = (f32)func_80147000(6);
        for (i = 0; i < 5; i++) {
            sp18.x = D_8010AAD0;
            sp18.z = 0.0f;
            func_801490AC(&sp18, &sp18, angle);
            sp18.y = D_8010AAD4;
            func_80149318(&sp28, &sp18);
            sp28.z = (f32)((f64)sp28.z * D_8010AAC8);
            sp28.x = (f32)((f64)sp28.x * D_8010AAC8);
            sp28.y = 0.0f;
            sp18.x = sp18.x + o->unk034.x;
            sp18.y = sp18.y + o->unk034.y;
            sp18.z = sp18.z + o->unk034.z;
            angle = angle + D_8010AA94;
            pcl = func_801B66D4(0, &sp18, &sp28, 0, 0);
            if (pcl != 0) {
                if (i & 1) {
                    pcl->unk109 |= 2;
                }
                pcl->unk100 = pcl->unk100 << 1;
                pcl->unk102 = pcl->unk102 << 1;
                pcl->unk116 = pcl->unk116 << 1;
                pcl->unk114 = pcl->unk114 << 1;
            }
        }
    }

    if ((o->flags & 0x4000000) && o->unk278 == 0 && D_8029FA50->unk188 == 0 &&
        D_8028FBF6 == 0 && (D_8029F9A4.unk00 == 0 || D_8028FBFB != 0)) {
        func_80178134(0x75, &o->unk034, 0x64, 0x46);
        o->unkD4->unk30 = 0x14;
        s4 = (s8)(o->unkD4->unk00 = o->unkD4->unk00 - 1);
        if (s4 == 2) {
            func_80149428(&sp18, &D_8029F9A4.unk08, &o->unk034);
            o->flags &= ~0x19;
            func_80149604(&sp18);
            func_80148D50(&D_8029F9A4.unk08, &sp18, D_8010AAD8);
            func_80148D50(&D_8029F9A4.unk2C, &sp18, D_8010AAD8);
            func_80148D50((Vec3 *)&o->unk058, &sp18, -15.0f);
            o->flags &= ~1;
            o->unkD0->unk18 = D_8010AADC;
            o->unk070 = D_8010AADC;
            o->unk26C = s4;
            o->unkD0->unk28 = D_8010AAE0;
            o->unk278 = 0x2710;
            o->unk248 = 0x2710;
            func_80197794(&D_802996E8[1], 1, 1);
            D_802996E8[1].flags |= 0x111;
            D_802996E8[1].unk26C = 1;
            D_802996E8[1].unkD4->unk08 = 0;
            func_80197794(&D_802996E8[2], 1, 1);
            D_802996E8[2].flags |= 0x110;
            D_802996E8[2].unk26C = 1;
            D_802996E8[2].unk248 = 0x96;
        } else {
            o->unk278 = 0x2710;
            if (D_802004E0 & 1) {
                o->unk094 = D_8010AAE4;
            } else {
                o->unk094 = D_8010AAE8;
            }
            o->unkD0->unk25 = 0;
        }
    }

    if (o->unk26C == 2) {
        f32 len;
        o->unk088 = o->unk07C = func_801496C8((f32)((f64)o->unk07C + D_8010AAEC));
        o->unk05C = 0.0f;
        len = sqrtf(o->unk034.x * o->unk034.x + o->unk034.z * o->unk034.z);
        if (D_8010AAF4 < len) {
            func_80178134(0xD, &o->unk034, 0xFF, 0x80);
            func_801B9894(6, 1000, 500, 1, o->unk26C);
            o->unkD0->unk18 = D_8010AAF8;
            o->unkD0->unk28 = D_8010AAFC;
            func_80195D50(o);
        }
    }
}
