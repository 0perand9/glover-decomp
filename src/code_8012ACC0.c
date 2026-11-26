/*
 * vram 0x8012ACC0-0x8012C2B0 (0x15F0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 10: 0x80101890-0x801019A0. First literal 0x801018B8 (= pair +
 * 0x24), last one referenced from this text range 0x80101994. Nothing
 * outside 0x8012ACC0-0x8012C2B0 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x8012ACC0 -- FILL, the "INK 4.20" banner described as code_8011C7F0.c's upper seam.
 *
 * UPPER boundary 0x8012C2B0 -- FILL. jr $ra at 0x8012C2A0, delay slot 0x8012C2A4, then two words at
 * 0x8012C2A8 -- 0x01000000 0x03002E74, the second of which is not an
 * instruction and ends in ".t", a section-name fragment.
 * Corroborated by optimisation level: the object above is -O0 (see
 * code_8012C2B0.c) and this one is -O2, and a different optimisation
 * level cannot be the same object.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012ACC0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012ACE4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012AD30.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012AE00.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012AE8C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012B048.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012BCA8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012BD44.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012BEE0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012C124.s")
