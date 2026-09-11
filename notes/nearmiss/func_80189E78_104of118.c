#include "common.h"

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

typedef struct Req {
    /* 0x00 */ Vec3 pos;
    /* 0x0C */ Vec3 dir;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
    /* 0x1A */ u8 unk1A;
    /* 0x1B */ u8 unk1B;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
} Req;

extern Req D_802989D0[50];
extern Vec3 D_8028F914;
extern s16 D_801EC7DA;

void func_80149398(Vec3 *dst, Vec3 *a, f32 wa, Vec3 *b, f32 wb);
f32 func_80148EBC(Vec3 *a, Vec3 *b);

void func_80189E78(Vec3 *pos, Vec3 *dir, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u16 arg6,
                   u16 arg7, f32 arg8, f32 arg9) {
    Vec3 mid;
    s32 i;

    func_80149398(&mid, pos, 0.5f, dir, 0.5f);
    if (func_80148EBC(&mid, &D_8028F914) > (f32)(D_801EC7DA * D_801EC7DA)) {
        return;
    }
    for (i = 0; i < 50; i++) {
        if (D_802989D0[i].unk1C == 0) {
            break;
        }
    }
    if (i == 50) {
        return;
    }
    D_802989D0[i].pos = *pos;
    D_802989D0[i].dir = *dir;
    D_802989D0[i].unk18 = arg2;
    D_802989D0[i].unk19 = arg3;
    D_802989D0[i].unk1A = arg4;
    D_802989D0[i].unk1B = arg5;
    D_802989D0[i].unk1E = arg7;
    D_802989D0[i].unk20 = arg8;
    D_802989D0[i].unk24 = arg9;
    D_802989D0[i].unk1C = arg6;
}
