/*
 * vram 0x80118B70-0x8011AB30 (0x1FC0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 7: 0x80100A70-0x80100C30. First literal 0x80100A94 (= pair +
 * 0x24), last one referenced from this text range 0x80100C24. Nothing
 * outside 0x80118B70-0x8011AB30 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x80118B70 -- FILL, the "tcstok._" words described as code_80117020.c's upper seam.
 *
 * UPPER boundary 0x8011AB30 -- FILL. jr $ra at 0x8011AB1C, delay slot 0x8011AB20, then three words at
 * 0x8011AB24 -- 0x24350000 0x00000400 0x00000301, i.e. "$5" and then two
 * small non-instruction words: the tail of an ".idata$5" section name.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_80118B70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_80118D54.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_80118FA4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_80118FE4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_801190BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_801198D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_8011A6EC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_8011A85C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_8011A900.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_8011A99C.s")
