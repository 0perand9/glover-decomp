/* func_8014ED9C -- 372/380 LCS (flat 347/380).  Previous best: 368/380.
 *
 * The unlink at 0x8014F1F0..0x8014F21C is an INLINED COPY of func_8014AAB8.
 * With that, the counter update at 0x8014F20C is byte-exact and the old
 * one-field `Counter` wrapper -- which was inadmissible anyway -- is gone.
 * The counter is `D_8028D9C0.count`, the member at +0x74, one declaration
 * shared with the five byte-exact functions in code_8014A5C0.c.
 * See func_8014E9F4_inline_203of206.c for the mechanism.
 *
 * `static` on the inline is a packaging artifact of this candidate file only.
 *
 * VERIFIED IN THE REAL TU.  The 0x8014E760 split has been reverted, and this
 * body compiled inside src/code_8014A5C0.c -- against that file's own
 * non-static `__inline func_8014AAB8` and its shared declarations -- links at
 * exactly the same 372/380.  Splitting `unk24[0x50]` into
 * `unk24[0x48] / s32 unk6C / u8 pad70[4]`, which is what the TU's Slot needs
 * for func_8014E9F4, leaves this score unchanged.
 *
 * Remaining: 8 words, and only half of them are the delay slot.
 *
 * (a) 0x8014F324 `j func_8014F33C` with an EMPTY delay slot.  The ROM puts
 *     `mul.s $f0,$f22,$f0` *before* the jump and leaves the slot a nop; cc1
 *     moves the mul into the slot, which is one insn fewer and drags the
 *     `beqz` at 0x8014F2D4 and the `bc1f` at 0x8014F310 one off with it.
 *     4 words in total.
 *
 * (b) 0x8014F0D4/D8 and 0x8014F154/58: the ROM reads `$a0`, cc1 reads `$a1`.
 *     4 words of register allocation, NOT a delay slot.  Both clamps keep the
 *     field's value in two hard registers -- `addu $a1,$a0,$zero` sits in the
 *     delay slot at 0x8014F094 and we emit it -- and the ROM then uses `$a1`
 *     in the then-arm and `$a0` in the else-arm, where cc1 coalesces both arms
 *     onto `$a1`.  Hoisting the two fields into explicit `s32 a` / `s32 b`
 *     locals is much worse (355/380), so the direct `p->unk84` spelling
 *     stays. */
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

/* One declaration, shared with func_8014AAB8: the counter is L.count, the
 * member at D_8028D9C0 + 0x74. The ROM's bare %hi/%lo addressing here is not
 * a second declaration -- it is what expand_inline_function produces when
 * func_8014AAB8 is open-coded into this function. */
typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ u8 pad08[0x1C];
    /* 0x24 */ u8 unk24[0x50];
} ObjB; /* 0x74 */

typedef struct ListB {
    /* 0x00 */ ObjB head;
    /* 0x74 */ s32 count;
} ListB;

extern ListB D_8028D9C0;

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

/* The list remove, shared with the out-of-line copy at 0x8014AAB8. Declared
 * __inline in the real source, so the TU emits both the standalone function
 * and this open-coded copy; `static` here only so this candidate file builds
 * with func_8014ED9C alone at the start of .text for try_match. */
static __inline void func_8014AAB8(ObjB *node) {
    if (node->next != NULL) {
        func_80141720(&node->unk24);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->next = NULL;
        D_8028D9C0.count--;
    }
}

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
        func_8014AAB8((ObjB *)p);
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
