/* func_801963AC -- code_80191120.c, 62/65 LCS (flat 6/65, depressed by 56
 * words of pure misalignment; segments 1..7 all match exactly).
 *
 * Measured with:
 *   SEGSCORE=1 bash tools/try_match.sh \
 *       notes/nearmiss/func_801963AC_62of65_LCS.c func_801963AC '-O2 -G0'
 *
 * THE WHOLE RESIDUAL IS TWO INSTRUCTIONS: the ROM materialises
 * D_8029F46C TWICE --
 *
 *     lui $v0,%hi(D_8029F46C) / lw $v0,%lo(D_8029F46C)($v0)  ; the NULL guard
 *     beqz $v0, <end>
 *     lui $v0,%hi(D_8029F46C) / lw $v0,%lo(D_8029F46C)($v0)  ; and again
 *     lw  $v0,0xD4($v0)
 *
 * -- and every spelling tried lets cse share the load across the branch, so
 * the second lui/lw never appears and the function comes out 63 instructions
 * against the ROM's 65.  cse follows the conditional jump at -O2, and there is
 * no store between the two reads for it to be invalidated by: the only thing
 * between them in the ROM is the "sw $s0,0x20($sp)" register save, which cse
 * never sees.
 *
 * EXCLUDED (all 63 insn, all identical output):
 *   - "if (D_8029F46C != NULL) { ... }" wrapping the body (this file)
 *   - "if (D_8029F46C == NULL) return;" as an early exit
 *   - the body in a "static __inline" helper that reads the global itself,
 *     so that the second read is generated after inlining
 *
 * THE .CSE DUMP HAS NOW BEEN READ (2026-10-30, -da on this very file), and
 * it REFUTES the framing above: cse never has two loads to share, because
 * the second load is never GENERATED. The RTL out of the front end already
 * chains the body onto the guard's value:
 *
 *   insn  9  (set (reg:SI 73) (mem:SI (symbol_ref:SI ("D_8029F46C"))))
 *   jump 11  (if_then_else (eq (reg 73) 0) (label 143) (pc))
 *   insn 17  (set (reg:SI 75) (mem/s:SI (plus:SI (reg 73) (const 212))))
 *
 * -- the body's first read is a COMPONENT_REF whose base expression IS the
 * same tree as the guard's test operand, so expand_expr emits one load and
 * every later pass merely sees its result feeding 0xD4(+212). The four
 * excluded spellings all fail for exactly this reason: they all keep one
 * shared tree. cse's dumps open with "Processing block from 2 to 143" --
 * the extended chain -- but that is downstream of a non-question: there is
 * nothing to de-duplicate. NOTE the `note 13 ... NOTE_INSN_DELETED` sitting
 * between jump and body in every dump -- the spot where the original's
 * second materialisation lives.
 *
 * WHAT THE ROM THEREFORE IS: two genuinely separate load trees -- guard's
 * result spilled (`sw $s0,0x20($sp)` is the ONLY thing between them), body
 * re-reading the symbol fresh, and cse following the jump yet NOT sharing
 * (why? the equivalence for a symbol_ref mem across a conditional branch
 * with a plain store in between -- true_dependence, no MEM_IN_STRUCT_P on
 * the stack slot -- the same dependence law that governs func_80186420).
 * So the lever is a source shape where the guard's value is stored
 * SOMEWHERE the body's re-read can alias-check against -- or simply where
 * the guard tests a DIFFERENT expression that cse cannot tie to the body's
 * read while both still name D_8029F46C's word. Untested candidates: guard
 * via a volatile-free u32 lvalue cast; guard reading the same word through
 * D_8029F468's pair (check whether an alias symbol exists at this address
 * in the main_data chain, per the D_802996E8 pattern in hardcoded_syms).
 * The neighbouring func_801964B0 is byte-exact (43/43) with the identical
 * index expression and NO guard, and it loads its global once -- so the
 * guard is what the ROM is reacting to.
 *
 * Everything else in the function is confirmed correct by the segment
 * alignment, including the last statement being a ternary and not an "if":
 * the ROM loads 0x248 both with "lh" (for the signed compare) and with "lhu"
 * (for the else value) and stores unconditionally, which is the ternary's
 * shape.
 */
#include "common.h"

typedef struct UnkD4 {
    /* 0x00 */ u8  pad00[0x2];
    /* 0x02 */ s8  unk02;
    /* 0x03 */ u8  pad03[0x2D];
    /* 0x30 */ s16 unk30;
} UnkD4;

typedef struct SpanR {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ s32 unk08;
} SpanR;

typedef struct Unk300 {
    /* 0x000 */ u8  pad000[0x20];
    /* 0x020 */ s16 unk020;
    /* 0x022 */ u8  pad022[0xB2];
    /* 0x0D4 */ UnkD4 *unkD4;
    /* 0x0D8 */ u8  pad0D8[0x4];
    /* 0x0DC */ SpanR *unkDC;
    /* 0x0E0 */ u8  pad0E0[0x168];
    /* 0x248 */ s16 unk248;
    /* 0x24A */ u8  pad24A[0xA];
    /* 0x254 */ u8  unk254;
    /* 0x255 */ u8  pad255[0x3];
    /* 0x258 */ s32 unk258;
    /* 0x25C */ u8  pad25C[0x1C];
    /* 0x278 */ s16 unk278;
    /* 0x27A */ u8  pad27A[0x86];
} Unk300;

extern Unk300 D_802996E8[];
extern Unk300 *D_8029F46C;

extern void func_801982F0(Unk300 *o);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80133B9C(Unk300 *o);
extern void func_80133998(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern void func_801B1344(s32 arg0);

void func_801963AC(void) {
    Unk300 *o;

    if (D_8029F46C != NULL) {
        o = &D_802996E8[D_8029F46C->unkD4->unk02];
        if (o->unk258 != 0) {
            func_801982F0(o);
            func_80197794(o, o->unk254, 0);
        }
        if (o->unk020 == 0x29) {
            o->unkDC->unk08 = 0;
            func_80133B9C(o);
            o->unk278 = 0x28;
            func_80133998(o, 0xB, 0, 0, 0);
            func_80133998(o, 6, 0, 1, 0);
            func_80133998(o, 1, 0, 1, 0);
        }
        o->unk248 = (o->unk248 < 0x3C) ? 0x3C : o->unk248;
        func_801B1344(1);
    }
}
