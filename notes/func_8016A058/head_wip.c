#include "common.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;
typedef struct Quat { f32 unk00; f32 unk04; f32 unk08; f32 unk0C; } Quat;

typedef struct Stat {                 /* *D_802903AC -- the state selector */
    /* 0x00 */ u8  unk00[4];
    /* 0x04 */ s16 unk04;
} Stat;

typedef struct Ctx {                  /* *D_802903B4 */
    /* 0x00 */ u8  unk00[2];
    /* 0x02 */ s16 unk02;
} Ctx;

typedef struct Hud {                  /* *D_802903B0, *D_8029F978.unk0D8 */
    /* 0x000 */ u8  unk000[0x178];
    /* 0x178 */ u32 unk178;
    /* 0x17C */ u32 unk17C;
    /* 0x180 */ u32 unk180;
    /* 0x184 */ u32 unk184;
    /* 0x188 */ u8  unk188;
} Hud;

typedef struct SfxSlot {
    /* 0x00 */ s32 handle;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 vol;
    /* 0x0C */ u8  pad0C[4];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ u8  pad12[0xA];
} SfxSlot;

typedef struct Pad190 {
    /* 0x000 */ u8 pad000[0x1B];
    /* 0x01B */ u8 unk01B;
    /* 0x01C */ u8 pad01C[0x174];
} Pad190;                             /* 0x190 */

typedef struct Ply {                  /* *D_80290000.unkE0 */
    /* 0x00 */ u8   unk00[0x54];
    /* 0x54 */ Ctx *unk54;
} Ply;

typedef struct Scene {                /* D_802902D8 / D_8029F978 */
    /* 0x00 */ u8 unk00[4];
} Scene;

typedef struct Cam {                  /* *D_802903A8 */
    /* 0x00 */ u8  unk00[0x28];
    /* 0x28 */ f32 unk28;
} Cam;

extern s32     D_802901B0;
extern s32     D_802004E0;
extern f32     D_80107B98;
extern f32     D_80107B9C;
extern f32     D_80107BA0;
extern f32     D_80107BA4;
extern Quat    D_80290374;
extern Vec3    D_8029030C;
extern void   *D_801EEBD0;
extern void   *D_801EEBD4;
extern Stat   *D_802903AC;
extern Ctx    *D_802903B4;
extern Hud    *D_802903B0;
extern SfxSlot D_80290168;
extern u32     D_80290300;
extern s32     D_80290304;
extern Cam    *D_802903A8;
extern s16     D_801E7460;
extern s16     D_8028FBF6;
extern u8      D_80202218;
extern Pad190  D_801FAA90[];
extern s32     D_8028FC04;
extern Scene   D_802902D8;
extern Scene   D_8029F978;
void  func_801499A0(Vec3 *dst, Vec3 *src, Quat *q);
s32   func_80147000(s32 arg0);
void  func_801BAF8C(void *arg0);
void  func_801BA700(void *a, Vec3 *b, Vec3 *c);
void  func_801785E0(void *arg0, s32 arg1, s32 arg2, Vec3 *arg3, s32 arg4);
void  func_80178704(SfxSlot *a);
void  func_801BB064(void *a);
void  func_80141720(void *arg0);
s32   func_8015C4C8(void);

void func_8016A058(void) {
    Scene *sc;
    SfxSlot *sfx;
    s16 *tp;
    Vec3 sp28;
    Vec3 sp38;
    s32 ti;
    f32 lim;

    if (D_802901B0 >= 0x28) {
        sp28.y = 0.0f;
        sp28.z = 0.0f;
        sp28.x = 8.0f;
        func_801499A0(&sp38, &sp28, &D_802902D8.unk09C);
        sp28.x = D_802902D8.unk034.x + sp38.x;
        sp28.y = D_802902D8.unk034.y + sp38.y;
        sp28.z = D_802902D8.unk034.z + sp38.z;
        sp38.x = D_802902D8.unk034.x - sp38.x;
        sp38.y = D_802902D8.unk034.y - sp38.y;
        sp38.z = D_802902D8.unk034.z - sp38.z;
        lim = (f32)(func_80147000(5) - 2);
        sp28.y = sp28.y + lim;
        sp38.y = sp38.y - lim;
        if (D_801EEBD0 == NULL) {
            /* "Blur" is a STRING LITERAL, not the D_80107B90 extern: cc1 emits it into
             * .rdata ahead of this function's li.s pool, which is exactly the ROM's
             * 0x80107B90 "Blur\0" + pad, followed by the first li.s literal at
             * 0x80107B98.  With the whole pool emitted by the C (2026-10-30) the
             * function's .rodata image is byte-identical to 0x80107B90..0x801081DC. */
            D_801EEBD0 = func_8013FCDC(0x578, 1, "Blur");
            func_801BAF8C(D_801EEBD0);
            func_801BA644(D_801EEBD0, &sp28, &sp38, 0xFF, 0xFF, 0x1E, 0x1E);
        } else {
            func_801BA700(D_801EEBD0, &sp28, &sp38);
        }
        if (D_802902D8.unk0DC->unk02 == 0x3A || D_802902D8.unk0DC->unk02 == 1) {
            D_8029014C[1].unk04 = 0x64;
            if (D_8029014C[1].handle == 0) {
                func_801785E0(&D_8029014C[1], 0x81, 0x64, &D_802902D8.unk034, 0xB4);
            } else if (D_802004E0 % 10 == 0) {
                /* the ROM reaches unk10 through a live base ($s0) for the
                 * four reads and derives $s1 = $s0+0xC for the store, rather
                 * than rematerialising the address each time. */
                tp = &D_8029014C[1].unk10;
                ti = *tp + func_80147000(0xD) - 6;
                if (ti >= 0xA0 && *tp + func_80147000(0xD) - 6 >= 0xC8) {
                    ti = 0xC8;
                } else if (*tp + func_80147000(0xD) - 6 < 0xA0) {
                    ti = 0xA0;
                } else {
                    ti = (u16)*tp + func_80147000(0xD) - 6;
                }
                *tp = ti;
            }
        } else {
            /* 0x8016A2F4: the ROM forms &slot into $a0 and reads the handle as
             * 0($a0) -- base +0, i.e. the STRUCT -- while folding the unk04
             * accesses that follow. Opposite of the sibling branch, which
             * wants a pointer to the FIELD. */
            sfx = &D_8029014C[1];
            if (sfx->handle != 0) {
                D_8029014C[1].unk04 = D_8029014C[1].unk04 - 0xA;
                if (D_8029014C[1].unk04 <= 0) {
                    func_80178704(sfx);
                }
            }
        }
    } else if (D_802901B0 == 1 || D_802004E0 == 1 ||
               (D_80290000.unkE0 != NULL && D_80290000.unkE0->unk54->unk02 != 0)) {
        if (D_801EEBD0 != NULL) {
            func_801BB064(D_801EEBD0);
            func_80141720(&D_801EEBD0);
        }
    }
    if (D_802004E0 == 1) {
        if (D_801EEBD4 != NULL) {
            func_801BB064(D_801EEBD4);
            func_80141720(&D_801EEBD4);
        }
    }
    if ((D_802902D8.unk0D4->unk04 == 0x29 && D_801E7460 == 0) ||
        ((D_802902D8.unk0D4->unk04 == 0xB ||
          (D_802902D8.unk0D4->unk04 == 0x2A && D_802902D8.unk0DC->unk02 != 0x32)) &&
         D_802902D8.unk0D8->unk188 == 0)) {
        D_802902D8.flags = D_802902D8.flags & ~1;
    } else {
        D_802902D8.flags = D_802902D8.flags | 1;
    }
    if (D_802902D8.unk0D4->unk04 != 5 && D_802902D8.unk0D4->unk04 != 0xB) {
        if (D_801E7530[0].unk01 == 0x28) {
            D_802902D8.unk0D0->unk28 = 0.5f;
        } else if (D_802902D8.unk0D4->unk04 == 0x21) {
            D_802902D8.unk0D0->unk28 = 0.2f;
        } else {
            D_802902D8.unk0D0->unk28 = 0.6f;
        }
    }
    if (D_802902D8.unk0D4->unk04 == 0xE || D_802902D8.unk0D4->unk04 == 0x21) {
        D_802902D8.flags = D_802902D8.flags | 0x40;
    } else {
        D_802902D8.flags = D_802902D8.flags & ~0x40;
    }
    if (D_802902D8.unk0D4->unk04 == 0x12) {
        D_802902D8.flags = D_802902D8.flags | 0x200;
    } else {
        D_802902D8.flags = D_802902D8.flags & ~0x200;
    }
    if (D_802902D8.unk0D4->unk04 != 0xE) {
        D_8028FBD8.unk08 = 0;
    }
    if (D_8028FBD8.unk04 > 0) {
        D_8028FBD8.unk04 = D_8028FBD8.unk04 - 1;
    }
    if (D_802902D8.unk0D4->unk04 == 3 || D_802902D8.unk0D4->unk04 == 5 ||
        D_802902D8.unk0D4->unk04 == 0xE) {
        D_802902D8.flags = D_802902D8.flags & ~0x18;
        D_802902D8.unk0D8->unk178 = D_8029F978.unk0D8->unk178;
        D_802902D8.unk0D8->unk17C = D_8029F978.unk0D8->unk17C;
        D_802902D8.unk0D8->unk180 = D_8029F978.unk0D8->unk180;
        D_802902D8.unk0D8->unk184 = D_8029F978.unk0D8->unk184;
        D_802902D8.unk0D8->unk188 = D_8029F978.unk0D8->unk188;
    } else if (D_8028FBF6 == 0 && D_802902D8.unk0D4->unk04 != 0x29) {
        D_802902D8.flags = D_802902D8.flags | 0x18;
    }
    if (D_802902D8.unk0D4->unk04 == 3) {
        if ((D_802902D8.flags & 0x2000) == 0) {
            D_8029F978.flags = D_8029F978.flags & ~0x1000000;
        }
        sc = &D_8029F978;
    } else {
        sc = &D_802902D8;
    }
    if (D_80290000.unkDC != 0) {
        D_80290000.unkDC = D_80290000.unkDC - 1;
    }
    if (func_8015C4C8() == 0 && D_802902D8.unk0D4->unk04 != 0x21 &&
        D_801FAA90[D_80202218].unk01B != 0) {
        D_80290000.unkDC = D_80290000.unkDC + 1;
    }
    if (D_802902D8.unk0D8->unk188 == 1 && D_802902D8.unk0D4->unk04 != 0x27) {
        D_8028FBD8.unk22 = 0;
        D_8028FC04 = 0;
    }
    /* One store, no goto: hoisting the `unk23 != 0` test into both arms lets
     * the final else be the single `= 0`, which is what the ROM has (it folds
     * that store at 0x8016A844 while using the $a1 base at 0x8016A7F8/0x820). */
    if (D_8028FBD8.unk23 != 0 && D_8029F978.unk02C == &D_802902D8) {
        D_8028FBD8.unk23 = D_8028FBD8.unk23 - 1;
        if (D_8028FBD8.unk23 == 0) {
            D_8029F978.unk02C = NULL;
        }
    } else if (D_8028FBD8.unk23 != 0 && D_802902D8.unk02C != 0) {
        D_8028FBD8.unk23 = D_8028FBD8.unk23 - 1;
        if (D_8028FBD8.unk23 == 0) {
            D_802902D8.unk02C = 0;
        }
    } else {
        D_8028FBD8.unk23 = 0;
    }
}
