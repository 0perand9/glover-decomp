/*
 * code_8018B310 -- vram 0x8018B310-0x8018E380, 20 functions, 12400 bytes.
 *
 * Object 2 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 38, ROM 0xA600..0xA7D0
 * (vram 0x80109600..0x801097D0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x80109624 is referenced by func_8018B4C4 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018B310.  FILL -- 0x5C8B0200 at 0x8018B30C, see code_8018A9D0.
  tools/find_boundaries.py does NOT report this boundary: its is_code()
  tests only the primary opcode, so a word with a legal opcode and an
  illegal reserved field reads as code and the fill is discarded. The
  measurement and the proposed fix are in notes/BOUNDARY_CANDIDATES.md.
  func_8018B310 and func_8018B358 are declared by hand in
  linker_scripts/symbol_addrs.txt: because the fill word ahead of them is
  not an instruction, spimdisasm gave up on the whole stretch and emitted
  0x8018B30C..0x8018B3B8 as one data blob.
 *
 * UPPER SEAM 0x8018E380.  FILL -- the 4 bytes at 0x8018E37C are the SN record "?str".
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B310.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B358.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B3B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B3D8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B3FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B44C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B47C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B48C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B4C4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018B650.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018BFA4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018C55C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018C584.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018C700.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018D39C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018DD18.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018DD54.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018DF4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018DFAC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018E260.s")
