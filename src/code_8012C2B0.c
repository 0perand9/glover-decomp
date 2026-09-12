/*
 * vram 0x8012C2B0-0x8012C5E0 (0x330 bytes, 9 functions), -O0.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 11: 0x801019A0-0x801019D0, which is the 0x24-byte rcsid pair
 * plus 0xC and NOTHING ELSE -- this object emitted no literals.
 *
 * LOWER boundary 0x8012C2B0 -- FILL, the 0x03002E74 word described as code_8012ACC0.c's upper seam.
 * Corroborated by optimisation level -- see below.
 *
 * UPPER boundary 0x8012C5E0 -- FILL. jr $ra at 0x8012C5D0, delay slot 0x8012C5D4, then two words at
 * 0x8012C5D8 -- 0x00000000 0x00000177. The second is not an instruction.
 * Corroborated by optimisation level -- see below.
 *
 * THIS OBJECT IS -O0 and both its neighbours are -O2, which is an
 * independent proof of both its seams: a different optimisation level
 * cannot be the same translation unit. The tell is verified, not inferred:
 * func_8012C2B0, func_8012C32C and func_8012C3BC build a real frame with
 * "addu $fp, $sp, $zero" and spill their incoming arguments to $fp-relative
 * slots. (MATCHING_GUIDE warns that "sra $fp, $v0, 1" is an ordinary
 * callee-saved use and not a frame; the instruction found here is the
 * frame-pointer setup itself.)
 * Run 11 is 0x30 bytes -- the rcsid pair and nothing else -- so this object
 * has NO rodata literals at all. Anything matched here needs no rodata
 * claim, which makes it the cheapest place in the blob to start.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C2B0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C318.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C32C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C3BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C420.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C428.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C5A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C5B0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C2B0/func_8012C5C0.s")
