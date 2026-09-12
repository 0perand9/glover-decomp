/*
 * code_801B7B40 -- vram 0x801B7B40-0x801BB710, 35 functions, 15312 bytes.
 *
 * Object 13 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 49, ROM 0xCDB0..0xCF40
 * (vram 0x8010BDB0..0x8010BF40).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BDD4 is referenced by func_801B7C0C -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801B7B40.  FILL -- "ta$5" at 0x801B7B34.
 *
 * UPPER SEAM 0x801BB710.  FILL -- 12 bytes at 0x801BB704, 00000800 00000700 8C003F3F. The third
  word is "lw $zero, 0x3F3F($zero)".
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B7B40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B7BD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B7C0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B80A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B87C4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B87E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B8824.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B889C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B8F84.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9140.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9164.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B91A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B91D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B922C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B97EC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9824.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B985C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9894.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9974.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9C44.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA030.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA0E0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA5BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA644.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA700.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA7B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA84C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BAF6C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BAF8C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB064.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB0A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB128.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB1DC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB554.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB5C4.s")
