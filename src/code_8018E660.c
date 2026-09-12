/*
 * code_8018E660 -- vram 0x8018E660-0x80191120, 15 functions, 10944 bytes.
 *
 * Object 4 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 40, ROM 0xA810..0xAA50
 * (vram 0x80109810..0x80109A50).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x80109834 is referenced by func_8018E738 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018E660.  FILL -- "@QAEAAV1" at 0x8018E658.
 *
 * UPPER SEAM 0x80191120.  FILL -- "ackfail@stdi" at 0x80191114, 12 bytes.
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E660.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E698.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E6D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E6E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E6F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E738.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E7A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E7F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E888.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E914.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E9AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018FE98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018FF50.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_80191024.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_801910AC.s")
