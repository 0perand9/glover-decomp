#include "common.h"

/* ---- typedefs copied verbatim from src/code_8019A990.c ---- */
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

/* The handle/volume record the mixer wants (0x1C bytes), canonical type for
 * D_802996E8's 0x2C8 block -- see src/code_8011C7F0.c / src/code_8011AB30.c,
 * which declare the SAME D_802996E8 object with "SfxSlot sfx[2]" at 0x2C8. */
typedef struct SfxSlot {
    /* 0x00 */ s32 handle;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 vol;
    /* 0x0C */ u8  pad0C[4];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ u8  pad12[0xA];
} SfxSlot; /* 0x1C */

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
    /* 0x0E6 */ u8  pad0E6[0x2];
    /* 0x0E8 */ u8  unkE8[0x18];
    /* 0x100 */ s32 unk100;
    /* 0x104 */ u8  pad104[0x8];
    /* 0x10C */ s32 unk10C;
    /* 0x110 */ u8  pad110[0x138];
    /* 0x248 */ s16 unk248;
    /* 0x24A */ u8  pad24A[0xA];
    /* 0x254 */ u8  unk254;
    /* 0x255 */ u8  pad255[0x3];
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
    /* 0x2C8 */ SfxSlot sfx[2];
} Unk300;

typedef struct ObjCam {
    /* 0x00 */ u8  pad00[0x34];
    /* 0x34 */ Vec3 unk034;
} ObjCam;

typedef struct Spawn {
    /* 0x00 */ u8  pad00[0x70];
    /* 0x70 */ f32 unk70;
} Spawn;

extern Unk300 *D_8029F46C;
extern s8      D_8029F487;
extern Vec3    D_8029F9D0;
extern Vec3    D_8029F9AC;
extern Spawn  *D_8029FA50;
extern s32     D_8029F9A0;
extern Unk300 *D_8029F9A4;
extern f32     D_8029F9A8;
extern s32     D_8029F574;
extern f32    *D_8029FA44;
extern Vec3    D_8029F470;
extern ObjCam  D_802902D8;

/* ---- run-43 pooled constants (linked verbatim; referenced as externs so cc1
 *      emits no new .rodata). Values named from baserom only. ---- */
extern f64       D_8010A9EC; /* 0.8                                   */
extern f64       D_8010A9F4; /* 0.7                                   */
extern const f32 D_8010A9FC; /* 4.0f  -- ROM keeps it in $f20 across  */
                             /*          func_80148D0C/sqrtf calls    */
extern f32       D_8010AA00; /* 150.0f                                */
extern f64       D_8010AA04; /* 3.141592654 (pi)                      */
extern f32       D_8010AA0C; /* -1.0f                                 */
extern f32       D_8010AA10; /* 50.0f                                 */
extern f32       D_8010AA14; /* 8.0f                                  */
extern f32       D_8010AA18; /* 5.0f                                  */

extern void func_801785E0(void *arg0, s32 arg1, s32 arg2, Vec3 *arg3, s32 arg4);
extern void func_80178704(SfxSlot *arg0);
extern s32  func_8015C4C8(void);
extern void func_80148D0C(Vec3 *a, Vec3 *b, f32 c);
extern f32  sqrtf(f32 x);
extern void func_80194D30(Unk300 *o, u8 *p, s32 a, s32 b);
extern void func_80133998(void *o, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern f32  func_80147460(f32 y, f32 x);
extern f32  func_801496C8(f32 a);
extern s32  func_80160E00(Unk300 *o, ObjCam *c, f32 r);
extern f32  func_80148DB0(Vec3 *a, Vec3 *b);
extern void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
extern void func_801A9054(Unk300 *o, s32 arg1, s32 arg2);
extern void func_801B1344(s16 arg0);
extern void func_801982F0(Unk300 *o);
extern void func_8016049C(Unk300 *o, f32 a, f32 b);

void func_8019D58C(Unk300 *o) {
    Vec3 sp18;
    Vec3 sp28;
    s32 s1;
    f32 d;

    if (D_8029F46C == o) {
        if (o->sfx[0].handle == 0) {
            func_801785E0(o->sfx, 0x17, 0x64, &o->unk034, 0x80);
        }
        o->flags |= 0x1000000;
        if (D_8029F487 == 1) {
            o->unk058 = o->unk058 * D_8010A9EC;
            o->unk060 = o->unk060 * D_8010A9EC;
        }
    } else {
        if (o->sfx[0].handle != 0) {
            o->sfx[0].unk04 = o->sfx[0].unk04 - 5;
            if (o->sfx[0].unk04 <= 0) {
                func_80178704(o->sfx);
            }
        }
        o->flags &= ~0x1000000;
    }

    if (o->unkDC->unk02 == 7 && (o->unk10C & 0x80)) {
        if (func_8015C4C8() == 0) {
            D_8029F9D0.x = D_8029F9D0.x * D_8010A9F4;
            D_8029F9D0.z = D_8029F9D0.z * D_8010A9F4;
        }
        sp18 = D_8029F9AC;
        sp18.y = sp18.y + (D_8029FA50->unk70 + o->unk030);
        sp28.x = sp18.x - o->unk034.x;
        sp28.y = sp18.y - o->unk034.y;
        sp28.z = sp18.z - o->unk034.z;
        s1 = 0;
        d = sqrtf(sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z);
        if (d <= D_8010A9FC) {
            s1 = 1;
        } else {
            func_80148D0C(&o->unk034, &sp28, D_8010A9FC / d);
            sp28.x = sp18.x - o->unk034.x;
            sp28.y = sp18.y - o->unk034.y;
            sp28.z = sp18.z - o->unk034.z;
            d = sqrtf(sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z);
            if (d <= D_8010A9FC) {
                s1 = 1;
            }
        }
        if (s1) {
            o->unk034 = sp18;
            func_80194D30(o, o->unkE8, o->unk100, o->unk10C);
            D_8029F9A0 |= 1;
            func_80133998(o, 9, 1, 1, 0.0f);
            *(Vec3 *)&o->unk058 = D_8029F9D0;
            D_8029F470.x = D_8029F9AC.x - o->unk034.x;
            D_8029F470.y = D_8029F9AC.y - o->unk034.y;
            D_8029F470.z = D_8029F9AC.z - o->unk034.z;
            func_80197794(o, o->unk254 + 1, 1);
        }
    } else {
        if (o->unkE4 != 0x17 && o->unkE4 != 9 && o->unkDC->unk02 != 0xA &&
            o->unkDC->unk02 != 8 && o->unk26C == 0 &&
            func_80160E00(o, &D_802902D8, 0.6f) != 0 &&
            func_80148DB0(&o->unk034, &D_802902D8.unk034) <= D_8010AA00) {
            func_80178134(0x15, &o->unk034, 0x64, 0x80);
            func_801A9054(o, 9, 0);
            o->unk26C = 0x32;
        } else if (o->unk26C != 0) {
            o->unk26C = o->unk26C - 1;
        }
    }

    if (o->unkE4 == 3 && D_8029F9A4 == o) {
        o->unk088 =
            func_801496C8(func_80147460(o->unk058, o->unk060) + D_8010AA04);
    }

    if ((o->unk27C & 8) || (D_8029F574 & 8) || *D_8029FA44 == D_8010AA0C ||
        D_8029F9A8 + D_8010AA10 < *D_8029FA44) {
        if (D_8029F46C == o) {
            func_80178134(0x7C, &o->unk034, 0x64, 0x87);
            func_801B1344(5);
            func_801982F0(o);
            func_80133998(o, 0xF, 1, 1, 0.0f);
            func_80197794(o, o->unk254, 0);
            o->unk05C = o->unk05C + D_8010AA14;
            func_8016049C(o, -3.0f, 20.0f);
            o->unk248 = 0x46;
            o->unk26C = 0x46;
        } else {
            if (o->unkD8->unk188 != 0 && (o->unk27C & 8)) {
                func_80178134(0x6D, &o->unk034, 0x64, 0x87);
                o->unk05C = D_8010AA18;
            }
        }
    }
}
