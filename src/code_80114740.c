/*
 * vram 0x80114740-0x80117020 (0x28E0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 5: 0x80100600-0x80100840. First literal 0x80100624 (= pair +
 * 0x24), last one referenced from this text range 0x80100714. Nothing
 * outside 0x80114740-0x80117020 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x80114740 -- FILL, the "ength.__" words described as code_80112830.c's upper seam.
 *
 * UPPER boundary 0x80117020 -- FILL. jr $ra at 0x80117010, delay slot 0x80117014, then two words at
 * 0x80117018 reading "cspbrk._" -- _tcscspn / _tcspbrk.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80114740.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80114784.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80114C5C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80114CC0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80114F64.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80115144.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_801151C8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_8011541C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80115CE4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80116F4C.s")
