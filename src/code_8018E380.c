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

/* This object's registry. The count comes FIRST, ahead of the sentinel, which
 * is why func_8018E5F0 reaches the sentinel with "+4" where the other
 * registries in main1f use a negative offset off the count's own address. */
typedef struct NodeE {
    /* 0x00 */ struct NodeE *prev;
    /* 0x04 */ struct NodeE *next;
} NodeE;

typedef struct ListE {
    /* 0x00 */ s32 count;
    /* 0x04 */ NodeE sentinel;
} ListE;

extern ListE D_80299488;

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E380/func_8018E380.s")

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
