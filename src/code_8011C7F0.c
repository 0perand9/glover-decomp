/*
 * vram 0x8011C7F0-0x8012ACC0 (0xE4D0 bytes, 48 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 9: 0x80100DC0-0x80101890. First literal 0x80100DE4 (= pair +
 * 0x24), last one referenced from this text range 0x8010188C. Nothing
 * outside 0x8011C7F0-0x8012ACC0 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x8011C7F0 -- PAD. The RSP boot blob ends at 0x8011C7EC with one zero word of padding.
 * That word is NOT a delay slot -- 0x8011C7E4 is a `j` and 0x8011C7E8 is
 * its slot -- so check_boundaries.py's SLOT caveat does not apply.
 * Independently, the blob's end address is spelled out by matching C: see
 * code_8011AB30.c's upper-seam note.
 *
 * UPPER boundary 0x8012ACC0 -- FILL. jr $ra at 0x8012ACB0, delay slot 0x8012ACB4, then two words at
 * 0x8012ACB8 reading "INK 4.20" -- the LINK 4.20 version banner of the
 * Windows-hosted linker that laid this fill.
 *
 * The largest object in the blob: 0xE4D0 bytes, 48 functions. Run 9 is
 * correspondingly the largest run at 0xAD0 bytes and 416 distinct
 * literals.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011C7F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011C810.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011C870.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011C8F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011CAF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011CCF0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011CD50.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011D88C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011DF60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011E51C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011EAB8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011F9F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011FB8C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011FD64.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011FD80.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011FE48.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011FF08.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011FF40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80120A90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80120D18.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80121FCC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80121FF4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80122D68.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80122D90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80122F9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_801230A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80123514.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_801246AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80124F2C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80124FF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80125040.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012519C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80125294.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80125794.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012643C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012801C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_801282BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012860C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80128D34.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80128DF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80128F0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80128F74.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80129AFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012A738.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012A77C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012A850.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012ABFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012AC54.s")
