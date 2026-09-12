/*
 * code_80197360 -- vram 0x80197360-0x8019A990, 22 functions, 13872 bytes.
 *
 * Object 6 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 42, ROM 0xB480..0xB830
 * (vram 0x8010A480..0x8010A830).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010A4A4 is referenced by func_80197360 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x80197360.  PAD -- two zero words below it; see code_80191120.
 *
 * UPPER SEAM 0x8019A990.  FILL -- 8 bytes at 0x8019A988, the words 0000C800 00000000, i.e.
  "sll $t9, $zero, 0" and a zero. splat labelled them "func_8019A988"
  because spimdisasm could disassemble them, but there is no jr $ra in
  them and a compiled function always returns, so they are fill, not a
  function. find_boundaries misses this one too (see code_8018B310).
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between code_80188F90's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * Nothing here is decompiled yet.  The point of the carve is that it can be:
 * a function in an uncarved blob cannot be worked at all, because its object's
 * rodata ownership and its neighbours are unknown.
 */

#include "common.h"

/* Only the seven fields func_801982F0 touches are recovered; everything else
 * is padding. unk250 is set to point at the object's own unk130 block. */
typedef struct ObjK {
    /* 0x000 */ u8 unk000[0xE8];
    /* 0x0E8 */ s32 unkE8;
    /* 0x0EC */ u8 unkEC[0x44];
    /* 0x130 */ u8 unk130[0x118];
    /* 0x248 */ s16 unk248;
    /* 0x24A */ u8 unk24A[6];
    /* 0x250 */ void *unk250;
    /* 0x254 */ u8 unk254;
    /* 0x255 */ u8 unk255;
    /* 0x256 */ u8 unk256[2];
    /* 0x258 */ s32 unk258;
} ObjK;

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 42, ROM 0xB480..0xB830,
 * declared as a ".rodata, code_80197360" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The pragma below carries the unreferenced 0x24-byte "$Revision:" pair at the
 * head of the run.  Nothing points at it, so rodata migration cannot place it
 * and splat drops it wherever its own ordering falls; it has to lead the
 * file's rodata by hand or every literal in the run lands 0x24 bytes early.
 * Every standalone D_* pragma in this file is an unreferenced or shared pool
 * entry, and they are listed ASCENDING BY RODATA ADDRESS along with the
 * function pragmas -- inside an owned block the order of the units in this .c
 * is the order of the bytes. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A480.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80197360.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A4E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_801975A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019764C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_801976F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80197794.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019787C.s")

void func_801982F0(ObjK *o) {
    o->unk258 = 0;
    o->unk250 = o->unk130;
    o->unk248 = o->unkE8;
    o->unk254 = o->unk255;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A5A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A5A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A5AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80198310.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80198A58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A620.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A628.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80198C20.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80198F60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80199008.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_801990D4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_801992E0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80199500.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80199758.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019993C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80199A9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019A018.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019A2C8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019A47C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019A668.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A828.s")
