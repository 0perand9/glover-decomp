/*
 * vram 0x80110520-0x80112830 (0x2310 bytes, 5 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 3: 0x80100220-0x80100400. First literal 0x80100244 (= pair +
 * 0x24), last one referenced from this text range 0x801003F0. Nothing
 * outside 0x80110520-0x80112830 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x80110520 -- FILL. jr $ra at 0x80110510, delay slot 0x80110514, then two words of
 * non-zero fill 0x80110518..0x80110520 reading "len\0__im" -- _tcslen next
 * to the PE import-thunk prefix __imp_. Not code, not program data.
 *
 * UPPER boundary 0x80112830 -- FILL. jr $ra at 0x80112824, delay slot 0x80112828 (sltiu $v0,$v0,1), then
 * one word 0x0A00CCA8 at 0x8011282C. find_boundaries.py does NOT report
 * this seam because that word decodes as a syntactically valid `j`; its
 * target is 0x800332A0, which is not in the ROM's address space, so it
 * cannot be an instruction that ever executes.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_80110520/func_80110520.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80110520/func_80110598.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80110520/func_80112338.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80110520/func_801126C4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80110520/func_80112808.s")
