/*
 * code_801B6370 -- vram 0x801B6370-0x801B7B40, 10 functions, 6096 bytes.
 *
 * Object 12 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 48, ROM 0xCCC0..0xCDB0
 * (vram 0x8010BCC0..0x8010BDB0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BCE4 is referenced by func_801B6370 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801B6370.  FILL -- 12 bytes at 0x801B6364.
 *
 * UPPER SEAM 0x801B7B40.  FILL -- 12 bytes at 0x801B7B34, "ta$5" -- a ".idata$5" fragment.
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B6370.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B66D4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B6A78.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B6B3C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B70F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B7344.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B7494.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B760C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B7764.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B6370/func_801B7984.s")
