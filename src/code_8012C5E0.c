/*
 * vram 0x8012C5E0-0x801326F0 (0x6110 bytes, 13 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 12: 0x801019D0-0x80101F70. First literal 0x801019F4 (= pair +
 * 0x24), last one referenced from this text range 0x80101F58. Nothing
 * outside 0x8012C5E0-0x801326F0 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x8012C5E0 -- FILL, the 0x00000177 word described as code_8012C2B0.c's upper seam.
 * Corroborated by optimisation level: -O0 below, -O2 here.
 *
 * UPPER boundary 0x801326F0 -- FILL. jr $ra at 0x801326DC, delay slot 0x801326E0, then three words at
 * 0x801326E4 -- 0x00000000 0x00000000 0x00000600. The last is not an
 * instruction, so this is FILL and not a two-word PAD.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012C5E0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012D22C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012D3D4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012D478.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012EFD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_801305D8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_80130620.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8013067C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8013072C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_801308A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_80131424.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_801320E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_80132648.s")
