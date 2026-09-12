/*
 * code_8019A990 -- vram 0x8019A990-0x801A6820, 36 functions, 48784 bytes.
 *
 * Object 7 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 43, ROM 0xB830..0xC0E0
 * (vram 0x8010A830..0x8010B0E0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010A854 is referenced by func_8019A990 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8019A990.  FILL -- 8 bytes of 0000C800 00000000 at 0x8019A988; see code_80197360.
  check_boundaries.py sees only the second of the two words and reports
  "PAD, 1 zero word", which on its own would be a bet, not a proof. The
  proof is the first word: cc1's nop is always 0x00000000 and it has no
  reason to shift $zero into $t9.
 *
 * UPPER SEAM 0x801A6820.  FILL -- 12 bytes at 0x801A6814, "  `.L....3.1".
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between code_80188F90's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * Nothing here is decompiled yet.  The point of the carve is that it can be:
 * a function in an uncarved blob cannot be worked at all, because its object's
 * rodata ownership and its neighbours are unknown.
 */

#include "common.h"

typedef struct SpanR {
    /* 0x00 */ u8 unk00[0xC];
    /* 0x0C */ f32 len;
    /* 0x10 */ u8 unk10[0x3C];
    /* 0x4C */ f32 start;
} SpanR;

typedef struct ObjR {
    /* 0x00 */ u8 unk00[0xDC];
    /* 0xDC */ SpanR *unkDC;
} ObjR;

extern s8 D_801E7531;

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019A990.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B02C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B078.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B3DC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B658.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B7AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B968.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019BF64.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019C020.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019C52C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019D294.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019D58C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019DB7C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019DCE4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019DEE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019E248.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019E538.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019E7E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019F0B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019F9F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A0064.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A02A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A0444.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A1558.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A21B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A28AC.s")

/* "does [x, x + len) contain start". The ROM's single nop after each FP
 * compare is the game assembler's hazard rule, not something the C controls. */
s32 func_801A2944(f32 x, ObjR *o) {
    SpanR *s = o->unkDC;

    if ((x <= s->start) && (s->start < (x + s->len))) {
        return 1;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A297C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A29F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A40F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A41B4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A446C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A44F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A5EDC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A6170.s")

s32 func_801A67E4(void) {
    if (D_801E7531 >= 0) {
        if (D_801E7531 < 3) {
            return 2;
        }
        if (D_801E7531 < 5) {
            return 1;
        }
    }
    return 0;
}
