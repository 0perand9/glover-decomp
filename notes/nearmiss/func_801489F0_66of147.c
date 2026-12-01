/* NEAR-MISS, func_801489F0 (vram 0x801489F0, code_80147000): quaternion to
 * axis-angle -- angle = 2 * acos(src->w) by the interpolating acos table
 * (the open-coded body of func_80147260, "ACOSBETTER" diagnostic included),
 * dst->w = angle, s = sinf(angle / 2); if s != 0, dst->xyz = src->xyz / s
 * normalised (inline sqrtf), else dst->xyz = (0, 1, 0).
 * func_801499A0 calls it.
 *
 * Score: 66/147 flat, 115/147 LCS, built 146 vs 147 words, with
 *   AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <TU with this body> \
 *       func_801489F0 '-O2 -G0'
 * (needs the externs below added to the TU; try_match only compares the
 * FIRST function, so use a by-name variant).
 *
 * WHAT IS ESTABLISHED (measured):
 *  - control flow, statement order and the whole tail after sinf match the
 *    ROM except for the dst/table register swap: the s != 0 arm comes first
 *    (bc1t to the (0,1,0) arm at the end), dst->w is stored after sinf (it
 *    is in the bc1t delay slot), the normalise reloads dst->x/y.
 *  - 1.0f (D_80106304) has to be `extern const`: the ROM loads it once into
 *    $f22 before the func_80139D94 call and uses it after (same finding as
 *    the func_80147260 near-miss; code_80155B90.c already uses the idiom).
 *  - the range test is bitwise `|` of the two compares.
 *
 * WHAT IS LEFT, three things:
 *  1. THE ACOS RESULT IS A SEPARATE VALUE FROM THE ANGLE. The ROM ends the
 *     acos part with `mov.s $f2,$f20 ; add.s $f20,$f2,$f2` (and in the
 *     i == 10000 arm `mtc1 $zero,$f2 ; add.s $f20,$f2,$f2`): the result is
 *     joined in one pseudo and doubled into another. Every spelling tried
 *     here (a reused for both, a separate r = a, angle = r * 2.0f, and an
 *     actual `__inline` func_80147260 call using the 85/87 near-miss body)
 *     ties the two and gives add.s $f20,$f20,$f20 -- one word short.
 *  2. $s0/$s1: the ROM has dst in $s1 and the table base in $s0; every
 *     version here gets them swapped (allocation priority; not chased with
 *     the -da dumps yet).
 *  3. the interpolation arm's FP registers ($f6 for 20000.0f in the ROM)
 *     -- the same local-alloc ranking problem func_80147260's near-miss
 *     note diagnoses (Q1 vs Q2 priority), which suggests both are one
 *     __inline function in the original. If so, the honest source is
 *     `angle = func_80147260(src->w) * 2.0f` with func_80147260 __inline and
 *     its literals real literals, re-pooled per expansion -- which cannot
 *     be expressed with this file's extern-literal convention (the inline
 *     copy would reference func_80147260's own pool entries, not
 *     D_80106304..D_80106318). So this likely needs run-22 rodata ownership
 *     AND func_80147260 closed first. Do not grind the hand-expanded copy
 *     below past that point.
 */
extern char D_801061B4[];      /* "ACOSBETTER" */
extern const f32 D_80106304;   /* 1.0f */
extern f32 D_80106308;         /* -1.0f */
extern f64 D_8010630C;         /* 10000.0, 4 mod 8 (assembler-pooled li.d;
                                * needs a hardcoded_syms.txt line) */
extern f32 D_80106314;         /* 10000.0f */
extern f32 D_80106318;         /* 20000.0f */
extern f32 D_8010631C;         /* 2.0f */
extern f32 D_80106320;         /* 1.0f */

void func_801489F0(Quat *dst, Quat *src) {
    u16 *t = D_801D41D0;
    f32 x = src->w;
    f32 r;
    f32 a;
    f32 b;
    f32 g;
    f32 f;
    f32 angle;
    f32 s;
    f32 len;
    s32 i;

    if ((x > D_80106304) | (x < D_80106308)) {
        func_80139D94(D_801061B4);
    }
    i = x * D_8010630C;
    if (i == 10000) {
        r = 0.0f;
    } else {
        f = x * D_80106314;
        t += i + 10000;
        a = *t;
        a /= D_80106318;
        if (f > i) {
            f -= i;
            i++;
            if (i == 10000) {
                g = D_80106304 - f;
                a *= g;
            } else {
                b = D_801D41D0[i + 10000] / D_80106318;
                g = a * (D_80106304 - f);
                a = g + b * f;
            }
        }
        r = a;
    }
    angle = r * 2.0f;
    s = sinf(angle / D_8010631C);
    dst->w = angle;
    if (s != 0.0f) {
        dst->xyz.x = src->xyz.x / s;
        dst->xyz.y = src->xyz.y / s;
        dst->xyz.z = src->xyz.z / s;
        len = sqrtf(dst->xyz.x * dst->xyz.x + dst->xyz.y * dst->xyz.y + dst->xyz.z * dst->xyz.z);
        if (len != 0.0f) {
            dst->xyz.x /= len;
            dst->xyz.y /= len;
            dst->xyz.z /= len;
        }
    } else {
        dst->xyz.x = 0.0f;
        dst->xyz.y = D_80106320;
        dst->xyz.z = 0.0f;
    }
}
