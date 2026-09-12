/*
 * vram 0x80132940-0x80133900 (0xFC0 bytes, 43 functions), -O0.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 14: 0x80101FA0-0x80101FD0, which is the 0x24-byte rcsid pair
 * plus 0xC and NOTHING ELSE -- this object emitted no literals.
 *
 * LOWER boundary 0x80132940 -- FILL, the 0x04000577 words described as code_801326F0.c's upper seam.
 * Corroborated by optimisation level -- see below.
 *
 * UPPER boundary 0x80133900 -- FILL. jr $ra at 0x801338F0, delay slot 0x801338F4, then two words at
 * 0x801338F8 reading "D.dll/  " -- a DLL filename fragment from the
 * linker's own import table.
 *
 * THIS OBJECT IS -O0, which proves its lower seam independently: the object
 * below (code_801326F0) is -O2. Verified, not inferred -- 28 of the 43
 * functions set up a frame with "addu $fp, $sp, $zero", and func_80132DFC
 * spills its arguments to $fp-relative slots.
 * Run 14 is 0x30 bytes -- the rcsid pair and nothing else -- so this object
 * has NO rodata literals. 43 functions in 0xFC0 bytes: mostly two-line
 * accessors, which at -O0 are near-mechanical. This is the highest
 * function-count-per-byte object in the blob.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132940.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132990.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801329F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132A30.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132A84.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132A9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132AF4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132B08.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132B44.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132B5C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132B98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132BB0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132BEC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132C04.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132C40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132C58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132C94.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132CAC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132CE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132D00.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132D3C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132D54.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132D90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132DA8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132DE4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132DFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132FD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132FF4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_8013305C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801330C4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_8013312C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80133194.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801331FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80133264.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80133350.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801333D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80133498.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801334F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80133558.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80133580.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801335A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801336E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801337C4.s")
