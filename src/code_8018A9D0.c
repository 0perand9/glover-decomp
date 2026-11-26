/*
 * code_8018A9D0 -- vram 0x8018A9D0-0x8018B310, 5 functions, 2368 bytes.
 *
 * Object 1 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 37, ROM 0xA590..0xA600
 * (vram 0x80109590..0x80109600).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x801095B4 is referenced by func_8018AA60 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018A9D0.  FILL -- the 8 bytes at 0x8018A9C8 are the SN object record "@streamb",
  carved as the asm subsegment main1f. Same record family as the
  "_imp_??_" that closes code_80188F90 just below.
 *
 * UPPER SEAM 0x8018B310.  FILL -- one word 0x5C8B0200 at 0x8018B30C. Opcode 0x17 is BGTZL, which
  requires rt == 0, and this has rt = 11, so the word is not an
  instruction; spimdisasm agrees and emits it as a .word carrying its own
  "invalid instruction" comment. check_boundaries.py: FILL, proof.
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

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

/* One entry of the registry this object owns. The links are at +0x34/+0x38
 * rather than at the head of the record, which is why the sentinel below has
 * to be the whole Node and not a two-word stub: the list code dereferences
 * (Node *)&list, so &list must be 0x34 bytes BELOW the head pointer. That is
 * exactly the "-0x3C" in func_8018A9D0 and func_8018A9F8. */
typedef struct Node {
    /* 0x00 */ u8 unk00[0x18];
    /* 0x18 */ Vec3 dir;
    /* 0x24 */ u8 unk24[0xC];
    /* 0x30 */ s32 id;
    /* 0x34 */ struct Node *prev;
    /* 0x38 */ struct Node *next;
} Node;

/* Circular doubly-linked registry with an embedded sentinel, the same shape
 * code_80188F90 next door recovered byte-exact -- sentinel->next is the head
 * and sentinel->prev is the tail, so (Node *)&list is itself a usable node.
 *
 * count has to be a member rather than a free-standing global for the same
 * reason it does in code_80188F90: as a member its address is a related value
 * of the sentinel's, which is what lets cse form the sentinel pointer as
 * "&count - 0x3C" -- the negative addiu at 0x8018A9DC and 0x8018AA20. A bare
 * scalar gives a two-instruction lui/sw with no register to relate to and the
 * sentinel address is then materialised separately. */
typedef struct List {
    /* 0x00 */ Node sentinel;
    /* 0x3C */ s32 count;
} List;

extern List D_80299210;

void func_80149568(Vec3 *v);

void func_8018A9D0(void) {
    D_80299210.count = 0;
    D_80299210.sentinel.next = &D_80299210.sentinel;
    D_80299210.sentinel.prev = &D_80299210.sentinel;
}

void func_8018A9F8(Node *n) {
    if (n->prev == NULL) {
        D_80299210.count++;
        n->next = &D_80299210.sentinel;
        n->prev = D_80299210.sentinel.prev;
        D_80299210.sentinel.prev->next = n;
        D_80299210.sentinel.prev = n;
        func_80149568(&n->dir);
    }
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 37, ROM 0xA590..0xA600,
 * declared as a ".rodata, code_8018A9D0" subsegment in glover.yaml.  So a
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
#pragma GLOBAL_ASM("asm/nonmatchings/code_8018A9D0/D_80109590.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018A9D0/D_801095B0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018A9D0/func_8018AA60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018A9D0/func_8018AE5C.s")

/* Walks the registry backwards from n->prev looking for a node whose id
 * matches. The "beql" at 0x8018B2E0 is forced rather than chosen: its delay
 * slot zeroes the return value, which on the fall-through path would clobber
 * the sentinel address that the very next instruction copies into $a0, so
 * reorg has to annul it. (Contrast func_8014308C, where the ROM's beql is NOT
 * reachable from C because the slot register is reset by a jal's own delay
 * slot and cc1 can prove annulling unnecessary.) */
Node *func_8018B2D4(Node *n, s32 id) {
    Node *p;

    for (p = n->prev; p != &D_80299210.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}
