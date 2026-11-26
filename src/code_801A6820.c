/*
 * code_801A6820 -- vram 0x801A6820-0x801A8E30, 16 functions, 9744 bytes.
 *
 * Object 8 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 44, ROM 0xC0E0..0xC200
 * (vram 0x8010B0E0..0x8010B200).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B104 is referenced by func_801A6844 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801A6820.  FILL -- 12 bytes at 0x801A6814.
 *
 * UPPER SEAM 0x801A8E30.  FILL -- 8 bytes at 0x801A8E28, " . `.ida" -- the tail of a PE ".idata"
  section name. Also labelled a function by splat and also containing no
  jr $ra.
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
#include "structs.h"
#include "functions.h"
#include "variables.h"

void func_8013CEEC(void);
void func_8013A874(void);
void func_8013A284(void);
void func_8013A1F4(void);

typedef struct NodeI {
    /* 0x00 */ struct NodeI *prev;
    /* 0x04 */ struct NodeI *next;
    /* 0x08 */ u8 unk08[0x88];
} NodeI;

typedef struct ListI {
    /* 0x00 */ NodeI sentinel;
    /* 0x90 */ s32 count;
} ListI;

extern ListI D_8029F170;

typedef struct ObjL {
    /* 0x00 */ u8 unk00[0x2F];
    /* 0x2F */ u8 unk2F;
    /* 0x30 */ u8 unk30[0x5B];
    /* 0x8B */ u8 unk8B;
} ObjL;

/* The chained assignment with `next` inner is required. The value
 * &sentinel == &D_8029F170 goes into $v0 and is then both the value stored and
 * the base for the offset-0 store; the offset-4 store is a separate lui/%lo
 * macro that cse never relates to $v0. Two plain statements make cc1 anchor on
 * whichever member is written first and address the other off it, which is
 * seven instructions rather than the ROM's nine: prev-then-next 6/9,
 * next-then-prev 2/9, and putting the count first 2/9. */
void func_801A6820(void) {
    D_8029F170.sentinel.prev = D_8029F170.sentinel.next = &D_8029F170.sentinel;
    D_8029F170.count = 0;
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 44, ROM 0xC0E0..0xC200,
 * declared as a ".rodata, code_801A6820" subsegment in glover.yaml.  So a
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
#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/D_8010B0E0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6844.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A69F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6AEC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6B5C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6C24.s")

void func_801A6FC0(ObjL *o) {
    o->unk2F = 0;
    o->unk8B = 5;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6FD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/D_8010B114.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A7360.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A76CC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A77D8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A7AC4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A7B8C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A8528.s")

void func_801A8794(void) {
    func_8013CEEC();
    func_8013A874();
    func_8013A284();
    func_8013A1F4();
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A87CC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/D_8010B1F0.s")
