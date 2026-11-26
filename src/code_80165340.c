#include "common.h"

/* Object 0x80165340-0x801779BC, rodata run 29 (pair 0x80107710).  The largest
 * of the five objects carved out of the main1d blob -- 35 functions, 0x12680
 * bytes.  -O2, measured: no `addu $fp,$sp,$zero` anywhere in the object.
 *
 * Lower seam: FILL, eight bytes of ASCII "      0 " at 0x80165338, after
 * func_80165230's jr $ra and its delay slot.  Upper seam: FILL, the one
 * non-zero word 0x00000300 at 0x801779BC.  Both are proofs; the derivation
 * and the rcsid-run partition behind them are in notes/MAIN1D_CARVE.md.
 */

/* 45 bytes per row.  The row scale is synthesized as (x*3)<<4 - (x*3), which
 * is how cc1 multiplies by 45; a 45-byte row is what makes arg0 the row. */
extern u8 D_801EEC44[][45];

typedef struct Sub {
    /* 0x00 */ u8  pad00[0x70];
    /* 0x70 */ f32 unk70;
} Sub;

typedef struct Top {
    /* 0x000 */ u8   pad000[0x178];
    /* 0x178 */ Sub *unk178;
} Top;

extern Top *D_802903B0;

/* The head of this object's .rodata run (rcsid run 29, ROM 0x8710..0x9570):
 * the unreferenced "$Revision:" pair every source file in this ROM emits, and
 * the zero word that 8-aligns func_8016536C's jump table behind it.  Nothing
 * points at it, so splat cannot place it by migration; it has to lead the
 * file's rodata by hand or every later literal in the run is emitted 0x28
 * bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/D_80107710.s")

u8 func_80165340(s32 arg0, s32 arg1) {
    return D_801EEC44[arg0][arg1];
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8016536C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80167604.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8016A058.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80171924.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801735E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80173CE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80173D28.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80173F6C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80174058.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801743A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017479C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801748D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80174B58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80174D4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80175388.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017541C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801754C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80175560.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017574C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801758D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80175EC0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801764A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801766C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80176758.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80176AFC.s")

/* The `&&` is the ROM's own shape, not a stylistic choice: the "false" value
 * is materialised in the `beqz` delay slot, which is what short-circuit
 * evaluation of a boolean-valued expression produces.  The 0.0f comparand
 * comes from `mtc1 $zero` rather than from a pool literal, which is how cc1
 * spells the float constant zero. */
s32 func_80176C3C(void) {
    Sub *s = D_802903B0->unk178;

    return (s != NULL) && (s->unk70 != 0.0f);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80176C70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80176E9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017723C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80177390.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017753C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80177888.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80177910.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017797C.s")
