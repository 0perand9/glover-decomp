#include "types.h"

extern s32   D_8029F468;
extern s16   D_8029F480;
extern s8    D_8029F484;
extern s8    D_8029F486;
extern s32   D_8028FBF0;
extern s16   D_8029011E;
extern s32   D_80290134;
extern f32   D_801081A8;
extern f32   D_801081C4;
extern f32   D_801081C8;
extern f32   D_801081CC;
extern f32   D_801081D8;

void func_80133998(void *a, s32 b, s32 c, s32 d, f32 e);
void func_801B7344(Vec3 *a, s32 b, s32 c);
void func_80178134(s32 a, Vec3 *b, s32 c, s32 d);

void tail(void) {
    Vec3 sp28;
    f32 t;
    s32 n;

    if (D_8028FBD8.unk16 == 2) {
        t = D_801081A8;
        sp28 = D_802902D8.unk034;
        sp28.x = sp28.x + (f32)(func_80147000(0x1E) - 0xF) / t;
        sp28.y = sp28.y + (f32)(func_80147000(0x1E) - 0xF) / t;
        sp28.z = sp28.z + (f32)(func_80147000(0x1E) - 0xF) / t;
        func_801B66D4(6, &sp28, &D_801ED3C4, 0, 0);
        D_802902D8.unk024 = D_802902D8.unk024 - 1;
        if (D_802902D8.unk024 == 0) {
            D_8028FBD8.unk16 = 0;
        }
    }
    if (D_8029F468 == 0) {
        if (D_8029F480 >= 0x13 && D_8029F978.unk0D8->unk18A != 0 &&
            D_8029F978.unk0D8->unk18A != 8 && D_8029F978.unk068 < 0.5) {
            D_8029F468 = 0x1E;
            D_8029F486 = 2;
            func_801785E0(D_8029014C, 0x114, 0x64, &D_802902D8.unk034, 0x8C);
        }
        if (D_8029F480 >= 0x29) {
            D_8029F468 = 0x1E;
            D_8029F486 = 2;
            func_801785E0(D_8029014C, 0x114, 0x64, &D_802902D8.unk034, 0x8C);
        }
    }
    if (D_802902D8.unk0D8->unk188 == 1 && D_8028FBF0 == 0 &&
        func_8015C4C8() == 0 && D_8029011E == 0) {
        if (D_802902D8.unk068 < 0.5) {
            if (D_802902D8.unk058.y == 0.5) {
                func_80133998(&D_802902D8, 0x50, 0, 0, 0.0f);
                func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
                D_8028FBD8.unk00 = 0x438;
            }
            sp28 = D_802902D8.unk034;
            sp28.y = sp28.y - D_801081C4;
            if ((D_80290134 & 1) == 0) {
                func_801B7344(&sp28, 4, 0);
            }
        }
        t = -D_802902D8.unk068 * D_801081C8;
        if (t < D_801081CC) {
            if (t < 0.0f) {
                n = 0;
            } else {
                n = (s16)t;
            }
        } else {
            n = 0x80;
        }
        func_80178134(0x9A, &D_802902D8.unk034, n, 0x80);
    }
    if (D_8029F978.unk0D8->unk188 == 1 && D_8029F484 == 0 &&
        D_8029F978.unk0D8->unk000 != NULL && D_8029F978.unk0D8->unk000->unk74 != 5) {
        sp28 = D_8029F978.unk034;
        sp28.y = sp28.y - D_8029F978.unk0D8->unk070 * 0.5;
        if (D_8029F978.unk068 < D_801081D8) {
            func_801B66D4(0, &sp28, &D_801ED3C4, 0, 0);
        }
    }
}
