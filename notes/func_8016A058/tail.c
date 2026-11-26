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
void func_801B7344(Vec3 *a, s32 b, f32 c);
void func_80178134(s32 a, Vec3 *b, s32 c, s32 d);

void tail(void) {
    Vec3 sp28;
    f32 t;
    f32 tt;
    f32 lim;
    s32 n;
    /* fp stands in for a member access and should go: D_8029F468 is a member
     * of some aggregate (la + lw/sw 0($t0) here; func_80174058 and
     * func_801AEE04 reach it the same way), and with it declared as one,
     * plain `D_8029F468.unk00` at all three sites is byte-identical to this
     * (fp_member.patch).  Not applied only because case 42 also reads the
     * symbol and its declaration has to change with it. */
    s32 *fp;

    if (D_8028FBD8.unk16 == 2) {
        t = 1.0e1f;
        sp28 = D_802902D8.unk034;
        /* The jitter goes through the function-wide float: 0x801714CC..D4 is
         * mtc1/cvt.s.w/div.s all into $f22, a callee-saved register the value
         * never needs (no call between its set and its use), as the head's
         * own jitter at 0x8016A14C.  Converted first, divided in place: with
         * `(f32)(..) / t` in one expression the conversion lands in $f0. */
        lim = (f32)(func_80147000(0x1E) - 0xF);
        lim = lim / t;
        sp28.x = sp28.x + lim;
        lim = (f32)(func_80147000(0x1E) - 0xF);
        lim = lim / t;
        sp28.y = sp28.y + lim;
        lim = (f32)(func_80147000(0x1E) - 0xF);
        lim = lim / t;
        sp28.z = sp28.z + lim;
        func_801B66D4(6, &sp28, &D_801ED3C4, 0, 0);
        D_802902D8.unk024 = D_802902D8.unk024 - 1;
        if (D_802902D8.unk024 == 0) {
            D_8028FBD8.unk16 = 0;
        }
    }
    fp = &D_8029F468;
    if (*fp == 0) {
        if (D_8029F480 >= 0x13 && D_8029F978.unk0D8->unk18A != 0 &&
            /* 2026-10-30 VALUE FIXES in this tail (all four were placeholder 0.5's,
             * exposed by ./w pool once .rodata linked at the ROM address):
             *   unk068 < -14.25  (pool 0x801081AC, double 0xC02C8000_00000000)
             *   unk068 < -7.0    (0x801081B4) and unk058.y == -15.0 (0x801081BC): two
             *                    DISTINCT doubles, so the == test reloads (+3 rows the
             *                    old CSE'd 0.5 had swallowed)
             *   unk070 * 0.8     (0x801081D0) */
            D_8029F978.unk0D8->unk18A != 8 && D_8029F978.unk068 < -14.25) {
            *fp = 0x1E;
            D_8029F486 = 2;
            func_801785E0(D_8029014C, 0x114, 0x64, &D_802902D8.unk034, 0x8C);
        }
        if (D_8029F480 >= 0x29) {
            /* After a label: a member address here is a single-use pseudo and
             * folds (0x8017163C `lui $at` / `sw -0xB98($at)`), so this one is
             * spelled without fp. */
            D_8029F468 = 0x1E;
            D_8029F486 = 2;
            func_801785E0(D_8029014C, 0x114, 0x64, &D_802902D8.unk034, 0x8C);
        }
    }
    if (D_802902D8.unk0D8->unk188 == 1 && D_8028FBF0 == 0 &&
        func_8015C4C8() == 0 && D_8029011E == 0) {
        if (D_802902D8.unk068 < -7.0) {
            if (D_802902D8.unk058.y == -15.0) {
                func_80133998(&D_802902D8, 0x50, 0, 0, 0.0f);
                func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
                D_8028FBD8.unk00 = 0x438;
            }
            sp28 = D_802902D8.unk034;
            sp28.y = sp28.y - 1.0e1f;
            if ((D_80290134 & 1) == 0) {
                func_801B7344(&sp28, 4, 0);
            }
        }
        /* CLAMP (0x80171790..17E8) — v-clamp family, the sec42 arm-order lever
         * (HANDOFF 2026-10-30b) applied: ROM emits THREE tests:
         *   7A0 mtc1 $zero,$f4   (0.0 materialized ONCE, at its FIRST use — the
         *                         hoisted literal; $f4 survives because the value
         *                         lives across all three test sites)
         *   7A4 c.lt.s $f2,$f4 / nop / 7AC bc1tl +0xF / dS 7B0 addu $a2,zero,zero
         *   7B4 lui $at,0x8011 / 7B8 lwc1 $f0,-0x7E34 / 7BC c.lt.s $f2,$f0 /
         *   7C4 bc1fl +9 / dS 7C8 addiu $a2,$zero,0x80
         *   7CC c.lt.s $f2,$f4 (REDUNDANT re-test) / nop / 7D4 bc1t +5 /
         *   dS 7D8 addu $a2,zero,zero, then 7DC-7E8 trunc/mfc1/sll/sra -> $a2.
         * The `A || B` outer with the INNER re-test is the only spelling that
         * produces 3 tests: test#1 true exits straight to the call (flow merges
         * the inner if's out-of-line `n=0` arm into it), and cse's SINGLE-slot
         * qty_comparison record holds t<128 by the time test#3 is looked up, so
         * the t<0 folding cannot fire and the redundant test SURVIVES.  The old
         * plain nesting (128 outer) materialized 0.0 late (mtc1 $zero,$f0 at
         * 7C8), had only 2 tests, and left 5 REMOVED rows at 717A0. */
        /* CLAMP v3 (0x80171790..17E8).  The || spelling (v2, 7244) compiled the
         * outer as a BITWISE fold (addiu 1 / addu 1 / or / beql = 5 rows) — wrong.
         * The ROM is a 3-test CHAIN, every setting made in a branch-delay slot:
         *   7A0 mtc1 $zero,$f4 (0.0 hoisted to first use, $f4 lives across all
         *       three tests), 7A4 c.lt.s $f2,$f4 / nop / 7AC bc1tl +0xF /
         *       dS 7B0 addu $a2=0      <- first t<0 test exits with n=0
         *   7B4 lui/lwc1 $f0=128.0 / 7BC c.lt.s $f2,$f0 / nop / 7C4 bc1fl +9 /
         *       dS 7C8 addiu $a2,0x80  <- >=128 exits with 0x80 (INVERTED jump:
         *       the v-clamp arm-order lever — the 0x80 arm is reached by a
         *       TRUE-jumping condition so the jump flips to bc1fl)
         *   7CC c.lt.s $f2,$f4 (redundant re-test — survives precisely because
         *       cse's single qty_comparison record was overwritten by the 128
         *       test above) / nop / 7D4 bc1t +5 / dS 7D8 addu $a2=0
         *   7DC-7E8 trunc/mfc1/sll/sra -> $a2 = (s16)tt (fallthrough).
         * Chain semantics == clamp semantics here: for tt<0 the first test exits
         * before the rest can overwrite; for 0<=tt the later writes win in
         * sequence (n=0 then 0x80 then trunc for tt>=128).  Spelled as the
         * INVERTED nesting the v-clamp landing note prescribes. */
        /* CLAMP v5: the v-clamp landing pattern mapped 1:1 (sec42 note: the arm
         * the ROM reaches with a TRUE-jumping compare is spelled as the `else`,
         * so gcc lays it out bc1t out-of-line).  ROM test order is
         * t<0(bc1tl,exit0) / t<128(bc1fl,exit 0x80) / t<0(bc1t,exit 0) / cvt
         * fallthrough — i.e. the FIRST t<0 test is the OUTER if, spelled with the
         * !( ) shape the landing note prescribes, and the inner body carries the
         * redundant re-test because cse's single qty_comparison slot was clobbered
         * by the 128 test between the two t<0 sites (why it survives).  v1 (plain
         * nesting, outer 128) emitted only 2 tests; v2 (|| outer) compiled as a
         * BITWISE or-fold (5 rows); v3 (4-statement chain) skewed the tail +3. */
        tt = -D_802902D8.unk068 * 15.0f;
        if (!(tt < 0.0f)) {
            if (tt < 128.0f) {
                if (!(tt < 0.0f)) {
                    n = (s16)tt;
                } else {
                    n = 0;
                }
            } else {
                n = 0x80;
            }
        } else {
            n = 0;
        }
        func_80178134(0x9A, &D_802902D8.unk034, n, 0x80);
    }
    if (D_8029F978.unk0D8->unk188 == 1 && D_8029F484 == 0 &&
        D_8029F978.unk0D8->unk000 != NULL && D_8029F978.unk0D8->unk000->unk74 != 5) {
        sp28 = D_8029F978.unk034;
        sp28.y = sp28.y - D_8029F978.unk0D8->unk070 * 0.8;
        if (D_8029F978.unk068 < (-1.0e1f)) {
            func_801B66D4(0, &sp28, &D_801ED3C4, 0, 0);
        }
    }
}
