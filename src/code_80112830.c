/*
 * vram 0x80112830-0x80114740 (0x1F10 bytes, 6 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 4: 0x80100400-0x80100600. First literal 0x80100424 (= pair +
 * 0x24), last one referenced from this text range 0x801005DC. Nothing
 * outside 0x80112830-0x80114740 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100424, 0x801005F8): the pair is an asm subsegment in front of it and the
 * non-zero debris after the last literal one behind it.
 *
 * LOWER boundary 0x80112830 -- FILL, the 0x0A00CCA8 word described as code_80110520.c's upper seam.
 *
 * UPPER boundary 0x80114740 -- FILL. jr $ra at 0x80114730, delay slot 0x80114734, then two words at
 * 0x80114738 reading "ength.__" -- the tail of _tcslen/wcslen next to
 * __imp_.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

extern s32 D_801E6608;

s32 func_80112F80(void *arg0, void *arg1);

#pragma GLOBAL_ASM("asm/nonmatchings/code_80112830/func_80112830.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80112830/func_801128C8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80112830/func_80112E18.s")

s32 func_80112F58(void *arg0, void *arg1) {
    func_80112F80(arg0, arg1);
    D_801E6608 = 0;
    return 1;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80112830/func_80112F80.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80112830/func_801145A4.s")
