/*
 * vram 0x80117020-0x80118B70 (0x1B50 bytes, 4 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 6: 0x80100840-0x80100A70. First literal 0x80100864 (= pair +
 * 0x24), last one referenced from this text range 0x80100A64. Nothing
 * outside 0x80117020-0x80118B70 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x80117020 -- FILL, the "cspbrk._" words described as code_80114740.c's upper seam.
 *
 * UPPER boundary 0x80118B70 -- FILL. jr $ra at 0x80118B60, delay slot 0x80118B64, then two words at
 * 0x80118B68 reading "tcstok._" -- _tcstok.
 *
 * Run 6 is referenced by 116 distinct literals from this text range and by
 * nothing outside it. Corroborating the seam from the rodata side: the 8 bytes
 * at 0x80100838, immediately before run 6's pair, read "char_tra" -- MSVC's
 * char_traits. The rodata inter-section padding is not zeroed any more than
 * the .text fill is; see notes/MAIN_CARVE.md for the same check on all 18
 * runs, and for why "pair - 0xC" must not be treated as a build stamp here.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_80117020/func_80117020.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80117020/func_801170DC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80117020/func_80118580.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80117020/func_80118590.s")
