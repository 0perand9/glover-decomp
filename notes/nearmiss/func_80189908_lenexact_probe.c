#include "common.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;

typedef struct Node {
    /* 0x00 */ struct Node *next;
    /* 0x04 */ struct Node *prev;
    /* 0x08 */ u8 id;
    /* 0x09 */ u8 unk09;
    /* 0x0A */ u8 unk0A[2];
    /* 0x0C */ Vec3 dir;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ Vec3 cur;
    /* 0x2C */ Vec3 tgt;
    /* 0x38 */ f32 rate;
    /* 0x3C */ f32 uv[2];
    /* 0x44 */ f32 duv[2];
    /* 0x4C */ f32 unk4C[2];
    /* 0x54 */ f32 unk54;
} Node;

f32 func_801494CC(f32 a, f32 b);
f32 func_801496C8(f32 v);
void func_8014915C(Vec3 *dst, Vec3 *src, f32 angle, s32 arg3);
void func_801490AC(Vec3 *dst, Vec3 *src, f32 angle);

void func_80189908(Node *n) {
    Vec3 v;
    f32 *u;
    f32 *p;
    f32 t;
    f32 d;
    s32 i;

    n->uv[0] += n->unk18;
    n->uv[1] += n->unk1C;
    for (i = 0; i < 2; i++) {
        u = &n->uv[i];
        d = func_801494CC(n->duv[i], n->uv[i]);
        if (0.0f < d) {
            t = n->uv[i];
            p = u;
            if (d < n->unk54) {
                *p = t + d;
            } else {
                *p = t + n->unk54;
            }
        } else {
            t = n->uv[i];
            p = u;
            if (d < -n->unk54) {
                *p = t - n->unk54;
            } else {
                *p = t + d;
            }
        }
        n->uv[i] = func_801496C8(n->uv[i]);
    }
    v.x = v.y = 0.0f;
    v.z = 127.0f;
    func_8014915C(&v, &v, n->uv[0], 0);
    func_801490AC(&v, &v, n->uv[1]);
    n->dir.x = v.x;
    n->dir.y = v.y;
    n->dir.z = v.z;
}
