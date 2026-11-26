/* func_801B9974 -- BLOCKED ON tools/fixup_asm.py, not on source shape.
 *
 * SCORE with the repo's toolchain: 179 words built against 180, 176/180 LCS
 * (64/180 flat, everything after the missing word being one word early).
 * SCORE with notes/fixup_asm-fpcmp-hoisted-mul.patch applied: 180/180, and a
 * full `make verify` with this body in place of the pragma is byte-for-byte.
 * The patch was reverted afterwards and the function left a pragma, because
 * tools/ was not this agent's to change.
 *
 * THE REMAINING DIFF, exactly: one missing nop at 0x801B9A80 and the three
 * forward branches that span it (0x801B99B8, 0x801B99F0, 0x801B9A60), whose
 * offsets are one word short.
 *
 *     ROM                                   built
 *     801B9A7C  c.lt.s $f4,$f6              c.lt.s $f4,$f6
 *     801B9A80  nop                         mul.s  $f2,$f2,$f0
 *     801B9A84  mul.s  $f2,$f2,$f0          bc1t
 *     801B9A88  bc1t   .L801B9AAC           nop
 *     801B9A8C  nop
 *
 * DIAGNOSIS.  cc1 puts `hi *= 5.0f` in the delay slot of the first branch of
 * the clamp on `lo`.  fixup_asm hoists a multiply out of a delay slot (the
 * VR4300 workaround) and afterwards measures the compare-to-branch distance,
 * finds the hoisted multiply in the gap and pads nothing.  The period
 * assembler padded first and hoisted second.  14 of 14 such sites in the
 * game's .text carry the nop; all 14 are in functions still in assembly.
 * Counts and addresses are in the patch file's header.
 *
 * WHAT THE ROM DECIDED ABOUT THE SOURCE (each by exclusion, scored with the
 * patched tool so the one-word shift does not mask it):
 *
 *  - `lo = near - d; lo *= 0.2;` as two statements.  The one-expression
 *    spelling `lo = (near - d) * 0.2;` keeps the difference in $f0 and the
 *    distance in $f10; the ROM has the difference in the variable's own
 *    register ($f4, $f2) and the distance in $f12.  168/180 against 180/180.
 *  - The clamps are MIN(MAX(x, lo), hi) with both macros spelled on `<`.
 *    fold distributes the outer comparison over the inner ?: and the result
 *    is the ROM's re-test of `x < lo` after `x < hi` succeeds (0x801B9AA8,
 *    0x801B9AEC), which an if/else chain or a `>` spelling does not produce.
 *  - The tail is func_801B9894 open-coded, hence that function's __inline.
 *
 * TO LAND IT once the tool is fixed: the body below goes in place of the
 * pragma as it stands (it is written against src/code_801B7B40.c's own
 * declarations: Sub, Quake, MIN, func_80148E48, the __inline func_801B9894),
 * together with the MAX macro and the D_8028FAC8 extern.  The stand-in
 * declarations between here and the macro are only what makes this file
 * compile on its own.
 *
 * D_8028FAC8 is declared `Vec3 *` here because it is handed straight to
 * func_80148E48 (a Vec3 distance).  src/code_8011C7F0.c has it as `void *`
 * and src/code_8019A990.c as `u8 *`; none of the three is contradicted by
 * codegen, a pointer load being a pointer load.
 */
#include "common.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;
typedef struct Sub { s8 unk00; s8 unk01; } Sub;
typedef struct Quake { s32 unk00; s16 unk04; s16 unk06; s32 unk08; f32 unk0C; s32 unk10; } Quake;
extern Sub D_801E7530[];
extern Quake D_802AA708;
extern s32 D_801EC7F0;
f32 func_80148E48(Vec3 *a, Vec3 *b);
/* __inline in src/code_801B7B40.c, where this function follows it. */
void func_801B9894(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 flags);
#define MIN(a, b) ((a) < (b) ? (a) : (b))

extern Vec3 *D_8028FAC8;

#define MAX(a, b) ((a) < (b) ? (b) : (a))

void func_801B9974(Vec3 *pos, s16 arg1, f32 near, f32 far, s16 arg4, s32 flags) {
    f32 d;
    f32 lo;
    f32 hi;

    if (D_801EC7F0 == 2) {
        return;
    }
    d = func_80148E48(D_8028FAC8, pos);
    if (!(d < near) && D_801E7530[0].unk01 != 0x26) {
        return;
    }
    lo = near - d;
    lo *= 0.2;
    lo = MIN(lo, 1000.0f);
    hi = far - d;
    hi *= 0.2;
    hi = MIN(hi, 1000.0f);
    if (D_801E7530[0].unk01 == 0x26) {
        lo *= 5.0f;
        hi *= 5.0f;
        lo = MIN(MAX(lo, 50.0f), 800.0f);
        hi = MIN(MAX(hi, 25.0f), 400.0f);
    }
    if (D_802AA708.unk00 != 0 && !(D_802AA708.unk04 < d)) {
        return;
    }
    func_801B9894(arg1, lo, hi, arg4, flags);
}
