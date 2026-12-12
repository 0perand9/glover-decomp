/* gu/rotate.c -- guRotateF (0x801C5B90) and guRotate (0x801C5CEC),
 * 100 of 181 words over the whole object. NOT merged. Two reasons.
 *
 * ---------------------------------------------------------------- BLOCKER 1
 * The object owns a .data run. The "a *= dtor" at 0x801C5BD4 reads a float at
 * 0x801F43A0 whose value is 0x3C8EFA35 = pi/180 as a float, sitting on its own
 * 16-byte boundary with twelve zero bytes after it -- one object's .data, and
 * non-const (a const would be in .rodata). So the file below is right to
 * define it, but nothing in this build can emit those bytes yet: they are
 * inside the single flat `main_data` subsegment, and splitting that has not
 * been done. Carving it means adding
 *
 *     - [0xF53A0, .data, libultra/gu/rotate]
 *
 * plus an asm subsegment for the twelve bytes of padding at 0xF53A4, which
 * are the NEXT object's alignment and not this one's -- the same shape as the
 * .rodata trailing-pad problem cosf.c and sinf.c have, and solved the same
 * way. Until then guRotateF/guRotate stay in an asm subsegment.
 *
 * ---------------------------------------------------------------- BLOCKER 2
 * Two callee-saved FP registers are swapped, and that is the whole residual.
 *
 *     quantity   ROM    this file
 *     sine       $f30   $f30
 *     cosine     $f24   $f28
 *     ab         $f28   $f24
 *     bc         $f22   $f22
 *     ca         $f20   $f20
 *     1.0        $f26   $f26
 *
 * Everything up to 0x801C5BFC is byte-identical; the first diff is
 * "mul.s $f28,$f2,$f22" against "mul.s $f24,$f2,$f22", which is x*y landing
 * in the wrong register. The rest of the 81 differing words is the schedule
 * downstream of that.
 *
 * What the dumps say. cc1 -da on this file gives, for guRotateF:
 *
 *     77 (sine)    4 refs / 37 insns  -> 2*4/37  = 0.216   -> $f30
 *     78 (cosine)  5 refs / 34 insns  -> 2*5/34  = 0.294   -> $f28
 *     79 (ab)      3 refs / 23 insns  -> 1*3/23  = 0.130   -> $f24
 *     80 (bc)      3 refs / 34 insns  -> 1*3/34  = 0.088   -> $f22
 *     81 (ca)      3 refs / 28 insns  -> 1*3/28  = 0.107   -> $f20
 *     89 (1.0)     5 refs / 68 insns  -> 2*5/68  = 0.147   -> $f26
 *
 * so the registers are handed out in descending priority order as
 * $f28, $f30, $f26, $f24, $f20, $f22. The ROM's assignment is the same list
 * with cosine and ab swapped, i.e. the ROM's priority order is
 *
 *     ab > sine > 1.0 > cosine > ca > bc
 *
 * which needs ab above 0.216 and cosine between 0.107 and 0.147. With
 * floor_log2(R)*R/L that is ab at 4 refs (2*4/23 = 0.348) and cosine at
 * either 3 refs over 20-28 insns or 5 refs over 68-93. Neither is reachable
 * from a spelling that keeps the ROM's instruction multiset: cosine's five
 * references are one set, one "1.0 - cosine", and three diagonal terms, and
 * they are all visibly in the ROM.
 *
 * What was tried and did not move it:
 *   - dropping the `t` temporary and writing (1.0f - cosine) three times
 *     (cse rebuilds the same RTL, same ref counts);
 *   - row-major and column-major order for the nine matrix assignments;
 *   - guRotateF with and without __inline;
 *   - -O3, -mips2, plain -O2.
 *
 * The next thing to try is the .lreg/.greg trace on a build that DOES produce
 * the ROM's assignment -- i.e. find the perturbation first and then explain
 * it -- rather than more spellings. Note this is local-alloc's territory, not
 * global-alloc's: the whole function is one basic block ("in block 0" on every
 * quantity), so qty_compare and the suggested-register first pass decide it,
 * and both sine and cosine are copies out of $f0 and therefore both carry a
 * hard-register suggestion. That pass is the untested lever.
 *
 * The C below is otherwise a faithful recovery. The arithmetic is read
 * straight off the ROM, including the two spellings that are not the obvious
 * ones: the diagonal is "x*x + cosine*(1 - x*x)" (four operations: square,
 * subtract, multiply, add) and NOT the algebraically equal "x*x*t + cosine"
 * (three), and `ca` is z*x rather than x*z -- 0x801C5C10 is
 * "mul.s $f20,$f20,$f2" with z in $f20.
 */
#include "common.h"

typedef struct { u32 m[4][4]; } Mtx;

extern void guNormalize(f32 *x, f32 *y, f32 *z);
extern void guMtxIdentF(f32 mf[4][4]);
extern void guMtxF2L(f32 mf[4][4], Mtx *m);
extern f32 sinf(f32);
extern f32 cosf(f32);

static f32 dtor = 3.1415926535f / 180.0f;

__inline void guRotateF(f32 m[4][4], f32 a, f32 x, f32 y, f32 z) {
    f32 sine, cosine, ab, bc, ca, t;

    guNormalize(&x, &y, &z);

    a *= dtor;
    sine = sinf(a);
    cosine = cosf(a);
    t = 1.0f - cosine;
    ab = x * y * t;
    bc = y * z * t;
    ca = z * x * t;

    guMtxIdentF(m);

    m[0][0] = x * x + cosine * (1.0f - x * x);
    m[0][1] = ab + z * sine;
    m[0][2] = ca - y * sine;

    m[1][0] = ab - z * sine;
    m[1][1] = y * y + cosine * (1.0f - y * y);
    m[1][2] = bc + x * sine;

    m[2][0] = ca + y * sine;
    m[2][1] = bc - x * sine;
    m[2][2] = z * z + cosine * (1.0f - z * z);
}

void guRotate(Mtx *m, f32 a, f32 x, f32 y, f32 z) {
    f32 mf[4][4];

    guRotateF(mf, a, x, y, z);

    guMtxF2L(mf, m);
}
