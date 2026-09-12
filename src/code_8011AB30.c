/*
 * vram 0x8011AB30-0x8011C720 (0x1BF0 bytes, 7 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 8: 0x80100C30-0x80100DC0. First literal 0x80100C54 (= pair +
 * 0x24), last one referenced from this text range 0x80100DBC. Nothing
 * outside 0x8011AB30-0x8011C720 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x8011AB30 -- FILL, the ".idata$5" tail described as code_80118B70.c's upper seam.
 *
 * UPPER boundary 0x8011C720 -- LANGUAGE, corroborated by FLUSH. 0x8011C720 is the start of the RSP boot
 * microcode, carved in glover.yaml as main_asmblob_8011C720: it programs
 * the RSP's coprocessor-0 registers (DMA_CACHE, DMA_DRAM,
 * DMA_READ_LENGTH, DMA_BUSY, SP_RESERVED), ends in `break 0`, and jumps to
 * IMEM addresses. cc1 cannot emit mtc0 or break, so that blob cannot be
 * part of this or any C object. Independently, func_8013A018 in the
 * already-matching code_80139D70.c stores &D_8011C720 into an OSTask with
 * &D_8011C7F0 - &D_8011C720 as its length, so both of the blob's ends are
 * named by matching C.
 * The last function of THIS object ends flush: jr $ra at 0x8011C718, delay
 * slot 0x8011C71C, no fill. Taken alone that would be a ~78%% bet; the
 * language argument is what makes it a proof.
 * NOTE: find_boundaries.py reports 0x8011C780 here instead, which is
 * INSIDE the microcode blob. It is a false positive -- see
 * notes/MAIN_CARVE.md.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011AB30/func_8011AB30.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011AB30/func_8011BB3C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011AB30/func_8011BBD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011AB30/func_8011BCB8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011AB30/func_8011BD60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011AB30/func_8011BDE0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011AB30/func_8011C36C.s")
