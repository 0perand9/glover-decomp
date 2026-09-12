/* func_80193B14 -- code_80191120.c, 53/70 LCS (flat 1/70; the flat number is
 * pure misalignment and means nothing here).  Built 66 instructions against
 * the ROM's 70.
 *
 * Measured with:
 *   SEGSCORE=1 bash tools/try_match.sh \
 *       notes/nearmiss/func_80193B14_53of70_LCS.c func_80193B14 '-O2 -G0'
 *
 * THE RESIDUAL IS ONE EXTRA POINTER PSEUDO, and it is the same phenomenon
 * func_80191548 was closed on (see src/code_80191120.c): the ROM carries the
 * object pointer in TWO callee-saved registers --
 *
 *     addu $s1, $a0, $zero     ; the parameter
 *     addu $s0, $s1, $zero     ; a second pseudo, copied from it
 *
 * -- which is an inlined call's parameter.  It costs four instructions
 * (the copy, plus $s2 becoming necessary for `pos` and so one more
 * save/restore pair).
 *
 * WHAT MAKES THIS ONE HARD is which references use which register:
 *
 *   $s0 (the copy):  0x10C, the FIRST 0x25C, 0x34/0x38/0x3C, 0x88, 0x7C
 *   $s1 (the param): 0x100, the SECOND 0x25C
 *
 * i.e. every statement BODY reads the copy and only the two if-TESTS of the
 * middle block read the parameter.  Those uses are not contiguous, so no
 * single inlined call can produce them: an inline's parameter pseudo covers
 * one contiguous body.  A decomposition into four inline helpers (block 1,
 * the then-body, the else-body, the return expression) would do it and is not
 * plausible source.
 *
 * EXCLUDED:
 *   - one pointer variable, this file: 66 insn, the copy is coalesced away
 *   - a three-parameter signature: the call sites settle it at two.
 *     asm/nonmatchings/code_80197360/func_8019787C.s:167 passes $a0 = the
 *     object and $a1 = a caller-stack Vec3, twice.
 *
 * Do NOT "fix" it by writing `Unk300 *p = o;` and then sprinkling `o` on the
 * two middle tests and `p` everywhere else.  That reaches the byte count by
 * fitting the register allocator, with no reason an author would mix them --
 * the same category as the rejected candidates in HANDOFF.md.
 *
 * Everything else is confirmed by the segment alignment, including:
 *   - the local Vec3 `d` being written and never read (gcc 2.7 does not
 *     dead-store-eliminate stack MEMs, which is why the three swc1 survive
 *     while the values also stay in $f12/$f14 for the call);
 *   - the return being `func_8014944C(...) < D_8010A19C` with the f64 compare,
 *     0.1 at a 4-mod-8 address now declared in hardcoded_syms.txt.
 */
#include "common.h"

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

typedef struct Unk300 {
    /* 0x000 */ u8   pad000[0x34];
    /* 0x034 */ Vec3 unk034;
    /* 0x040 */ u8   pad040[0x3C];
    /* 0x07C */ f32  unk07C;
    /* 0x080 */ u8   pad080[0x8];
    /* 0x088 */ f32  unk088;
    /* 0x08C */ u8   pad08C[0x74];
    /* 0x100 */ s32  unk100;
    /* 0x104 */ u8   pad104[0x8];
    /* 0x10C */ s32  unk10C;
    /* 0x110 */ u8   pad110[0x14C];
    /* 0x25C */ s32  unk25C;
    /* 0x260 */ u8   pad260[0xA0];
} Unk300;

extern f32 D_8010A198;
extern f64 D_8010A19C;

extern void func_80133998(void *o, s32 a, s32 b, s32 c, f32 d);
extern f32  func_80147460(f32 y, f32 x);
extern f32  func_801496C8(f32 a);
extern s32  func_80147000(s16 arg0);
extern f32  func_8014944C(f32 a, f32 b);

s32 func_80193B14(Unk300 *o, Vec3 *pos) {
    Vec3 d;

    if (!(o->unk10C & 0x4000)) {
        if (o->unk25C == 0) {
            func_80133998(o, 0xF, 1, 0, 0.0f);
        }
    }
    if (o->unk100 == 0) {
        d.x = pos->x - o->unk034.x;
        d.y = pos->y - o->unk034.y;
        d.z = pos->z - o->unk034.z;
        o->unk088 = func_801496C8(func_80147460(d.x, d.z));
    } else if (o->unk25C == 0) {
        o->unk088 = func_80147000(0x274) / D_8010A198;
    }
    return func_8014944C(o->unk088, o->unk07C) < D_8010A19C;
}
