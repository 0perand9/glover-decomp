/*
 * vram 0x801326F0-0x80132940 (0x250 bytes, 2 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 13: 0x80101F70-0x80101FA0, which is the 0x24-byte rcsid pair
 * plus 0xC and NOTHING ELSE -- this object emitted no literals.
 *
 * LOWER boundary 0x801326F0 -- FILL, the 0x00000600 word described as code_8012C5E0.c's upper seam.
 *
 * UPPER boundary 0x80132940 -- FILL. jr $ra at 0x8013292C, delay slot 0x80132930, then three words at
 * 0x80132934 -- 0x04000577 0x48050000 0x00001300.
 * Corroborated by optimisation level: the object above is -O0 (see
 * code_80132940.c) and this one is -O2.
 *
 * Run 13 is 0x30 bytes -- the rcsid pair and nothing else -- so this object
 * has NO rodata literals. Two functions, 0x250 bytes: the smallest object
 * in the blob and the natural first target.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_801326F0/func_801326F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801326F0/func_80132880.s")
