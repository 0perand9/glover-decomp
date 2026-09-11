#include "common.h"

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

typedef struct Slot {
    /* 0x00 */ struct Slot *unk00;
    /* 0x04 */ struct Slot *unk04;
    /* 0x08 */ void *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  unk20[3];
    /* 0x23 */ u8  unk23;
    /* 0x24 */ u8  unk24[0x50];
    /* 0x74 */ f32 unk74;
    /* 0x78 */ f32 unk78;
    /* 0x7C */ u8  pad7C[4];
    /* 0x80 */ s16 unk80;
    /* 0x82 */ s16 unk82;
    /* 0x84 */ s16 unk84;
    /* 0x86 */ s16 unk86;
    /* 0x88 */ s16 unk88;
    /* 0x8A */ s16 unk8A;
    /* 0x8C */ u8  unk8C;
    /* 0x8D */ u8  unk8D;
    /* 0x8E */ u8  unk8E;
    /* 0x8F */ u8  unk8F;
} Slot; /* 0x90 */

/* The ListB counter (D_8028D9C0 + 0x74) under its own name. Spelling it
 * D_8028D9C0.count is what func_8014AAB8 does, but here it has to be a
 * reference whose base offset is 0: as a member of the list object the
 * address is a PLUS, which cc1 forces into a register (`la`), and the ROM
 * addresses it with a bare %hi/%lo pair. It still has to be a struct
 * reference rather than a plain `extern s32`, because a non-struct
 * non-varying load floats above the neighbouring link stores and the ROM
 * keeps it below them. */
typedef struct Counter { s32 count; } Counter;
extern Counter D_8028DA34;

extern void *D_8028D7D8;
extern void *D_8028D8D0;

extern f32 D_8028F938;
extern f32 D_8028F940;
/* D_8028F95C and D_8028FB88 are the second element of these pairs. The array
 * spelling is load-bearing for D_8028F958: a symbol+offset address is not a
 * legitimate MIPS address here, so cc1 materialises it once into $s0 and
 * reads it through that register for both uses, which is what the ROM has.
 * D_8028FB84[1] additionally keeps its load below the p->unk0C store (an
 * array reference has MEM_IN_STRUCT_P set, so it conflicts). */
extern f32 D_8028F958[];
extern f32 D_8028FB84[];
extern f32 D_801ED65C;
extern f32 D_801ED660;
extern f32 D_801ED664;
extern f32 D_801ED668;

typedef struct Env {
    /* 0x00 */ u8 pad00[6];
    /* 0x06 */ u8 unk06;
    /* 0x07 */ u8 pad07[2];
    /* 0x09 */ s8 unk09;
    /* 0x0A */ u8 unk0A;
} Env;
extern Env D_802AAFE0;

extern void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);
extern f32  func_801494CC(f32 a, f32 b);
extern f32  func_80149724(f32 a, f32 b, s32 c);
extern void func_80141720(void *arg0);
extern f32  func_801C6000(f32 a);

/* Per-frame update for one HUD/debris slot. The twelve pooled literals below
 * are this object's own .rodata (0x801065B4..0x801065F0) and are written as
 * plain C literals in first-use order; 256.0, 0.25, 0.9 and 0.5 are doubles
 * there, so those expressions are written in double precision. */
void func_8014ED9C(Slot *p) {
    Vec3f v;
    f32 ang;
    f32 base;
    s32 m;
    f32 t;
    s32 n;

    if (p->unk08 == D_8028D8D0 || p->unk08 == D_8028D7D8) {
        v.x = 1.0f;
        v.z = 0.0f;
        func_801490AC(&v, &v, D_8028F958[1]);
        p->unk0C = p->unk0C - (v.x * D_8028F938 + v.z * D_8028F940) * (f32)p->unk84 * (f32)p->unk84 / D_801ED65C;
        p->unk0C = p->unk0C + func_801494CC(D_8028FB84[1], D_8028F958[1]) * (f32)p->unk84 * (f32)p->unk84 / D_801ED660;
        if (p->unk0C > 360.0f) {
            p->unk0C = p->unk0C - 400.0f;
        } else if (p->unk0C < -40.0f) {
            p->unk0C = p->unk0C + 400.0f;
        }
        if (p->unk08 == D_8028D8D0) {
            p->unk74 = func_80149724(10.0f, (f32)p->unk8A, 0) * (f32)p->unk84 / 256.0;
            func_801490AC(&v, &v, 1.5707964f);
            t = v.x * D_8028F938 + v.z * D_8028F940;
            p->unk84 = p->unk86 = (f32)p->unk86 + t * D_801ED664;
            if ((f32)p->unk86 > D_801ED668 || p->unk86 < 100) {
                p->unk84 = p->unk86 = D_801ED668;
            }
            n = D_802AAFE0.unk06 >> 1;
            p->unk80 = p->unk82 = (f32)n + (f32)((255 - n) * p->unk84) / D_801ED668;
            p->unk78 = D_802AAFE0.unk09 * 0.25 + (f32)(D_802AAFE0.unk09 * p->unk84) / D_801ED668;
        }
    }

    if (p->unk84 < p->unk86) {
        s32 d = (p->unk86 - p->unk84) / 2;
        if (d > 100) {
            d = 100;
        }
        p->unk84 = p->unk84 + d;
    } else {
        s32 d = (p->unk84 - p->unk86) / 2;
        if (d < -100) {
            p->unk84 = p->unk84 + 100;
        } else {
            p->unk84 = p->unk84 - d;
        }
    }

    if (p->unk8E != 0) {
        p->unk8E = p->unk8E - 1;
    } else if (p->unk8A & 1) {
        if (p->unk80 < p->unk82) {
            s32 d = (p->unk82 - p->unk80) / 2;
            if (d > 1) {
                d = 1;
            }
            p->unk80 = p->unk80 + d;
        } else {
            s32 d = (p->unk80 - p->unk82) / 2;
            if (d < -1) {
                p->unk80 = p->unk80 + 1;
            } else {
                p->unk80 = p->unk80 - d;
            }
        }
    }

    p->unk23 = p->unk80;
    p->unk18 = p->unk1C = p->unk84;
    if (!(p->unk8D & 8)) {
        p->unk8A = p->unk8A - 1;
    }

    if (p->unk8A == 0 ||
        ((p->unk08 == D_8028D7D8 || p->unk08 == D_8028D8D0) && p->unk10 > 240.0f)) {
        p->unk88 = 0;
        p->unk8C = 0;
        if (p->unk00 != NULL) {
            func_80141720(&p->unk24);
            p->unk04->unk00 = p->unk00;
            p->unk00->unk04 = p->unk04;
            p->unk00 = NULL;
            D_8028DA34.count--;
        }
    }

    p->unk0C = p->unk0C + p->unk74;
    p->unk10 = p->unk10 - p->unk78;
    if (p->unk8D & 1) {
        p->unk74 = p->unk74 * 0.9;
        if (p->unk78 > 0.0f || (p->unk8D & 0x10)) {
            p->unk78 = p->unk78 * 0.9;
        }
    }
    if (p->unk8D & 2) {
        p->unk78 = p->unk78 - 0.5;
    }
    if (p->unk8D & 4) {
        t = (f32)p->unk8F;
        ang = t / 2.0f;
        base = (f32)p->unk18;
        if (func_801C6000(ang) > 0.0f) {
            m = (s32)(base * func_801C6000(ang));
        } else {
            m = (s32)(base * -func_801C6000(ang));
        }
        p->unk18 = m + 1;
    }
    p->unk8C = p->unk8C + 1;
    p->unk8F = p->unk8F + 1;
}
