/*
 * code_801A6820 -- vram 0x801A6820-0x801A8E30, 16 functions, 9744 bytes.
 *
 * Object 8 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 44, ROM 0xC0E0..0xC200
 * (vram 0x8010B0E0..0x8010B200).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B104 is referenced by func_801A6844 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801A6820.  FILL -- 12 bytes at 0x801A6814.
 *
 * UPPER SEAM 0x801A8E30.  FILL -- 8 bytes at 0x801A8E28, " . `.ida" -- the tail of a PE ".idata"
  section name. Also labelled a function by splat and also containing no
  jr $ra.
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6820.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6844.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A69F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6AEC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6B5C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6C24.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6FC0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6FD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A7360.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A76CC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A77D8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A7AC4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A7B8C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A8528.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A8794.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A87CC.s")
