/*
 * code_8018E380 -- vram 0x8018E380-0x8018E660, 3 functions, 736 bytes.
 *
 * Object 3 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 39, ROM 0xA7D0..0xA810
 * (vram 0x801097D0..0x80109810).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x801097F4 is referenced by func_8018E380 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018E380.  FILL -- "?str" at 0x8018E37C.
 *
 * UPPER SEAM 0x8018E660.  FILL -- "@QAEAAV1" at 0x8018E658, MSVC name mangling out of the
  Windows-hosted linker's own image.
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

/* This object's registry. The count comes FIRST, ahead of the sentinel, which
 * is why func_8018E5F0 reaches the sentinel with "+4" where the other
 * registries in main1f use a negative offset off the count's own address. */
typedef struct NodeE {
    /* 0x00 */ struct NodeE *prev;
    /* 0x04 */ struct NodeE *next;
    /* 0x08 */ Plat *unk08;         /* func_80188A5C (code_80182090.c), opcode 0x82 */
} NodeE; /* 0xC: the func_8013FCDC size */

typedef struct ListE {
    /* 0x00 */ s32 count;
    /* 0x04 */ NodeE sentinel;
} ListE;

extern ListE D_80299488;

typedef struct ActCol {
    /* 0x000 */ u8  pad000[0x70];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ u8  pad074[0x114];
    /* 0x188 */ u8  unk188;
} ActCol;

extern s32 D_801EFDC0;
void func_801B0DDC(void);
f32 sqrtf(f32 x);

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 39, ROM 0xA7D0..0xA810,
 * declared as a ".rodata, code_8018E380" subsegment in glover.yaml.  So a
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
#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E380/D_801097D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E380/D_801097F0.s")

void func_8018E380(void) {
    NodeE *n;
    Actor *a;
    Vec3f pos;

    for (n = D_80299488.sentinel.prev; n != &D_80299488.sentinel; n = n->prev) {
        pos = n->unk08->act.unk34;
        for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
            if (a == &D_802902D8) {
                if (VEC_LEN_XZ(&D_802902D8.unk58) > 1.6
                    || D_802902D8.unkD8->unk188 == 0) {
                    if (func_80148E48(&a->unk34, &pos) < D_802902D8.unkD8->unk070 + 1.0 + D_801EFDC0) {
                        func_801743A8(0, 1);
                    }
                }
            } else if (a == &D_8029F978) {
                if (D_8029F468.unk1E != 2) {
                    if (func_80148E48(&a->unk34, &pos) < D_8029F978.unk30 + 1.0 + D_801EFDC0) {
                        func_801B0DDC();
                    }
                }
            } else if (a->unk20 == 0x1C) {
                if (func_80148E48(&a->unk34, &pos) < a->unkD8->unk070 + 4.0 + D_801EFDC0) {
                    func_80195D50(&D_802996E8[a->unkD4->unk02]);
                }
            }
        }
    }
}

/* Not a literal: the zero word that pads run 39 out to 0x80109810. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E380/D_8010980C.s")

void func_8018E5F0(void) {
    D_80299488.count = 0;
    D_80299488.sentinel.next = &D_80299488.sentinel;
    D_80299488.sentinel.prev = &D_80299488.sentinel;
}

/* Appends at the tail. sentinel.prev is the tail and sentinel.next the head,
 * so (NodeE *)&sentinel is itself a usable node and the list is never
 * null-checked. */
void func_8018E610(NodeE *n) {
    if (n->prev == NULL) {
        D_80299488.count++;
        n->next = &D_80299488.sentinel;
        n->prev = D_80299488.sentinel.prev;
        D_80299488.sentinel.prev->next = n;
        D_80299488.sentinel.prev = n;
    }
}
