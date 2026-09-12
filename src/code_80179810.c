#include "common.h"

/* Object 0x80179810-0x8017F200, rodata run 31 (pair 0x80108780), 23
 * functions.  -O2, measured: no `addu $fp,$sp,$zero` in the object.
 *
 * Lower seam: FILL at 0x80179808, "24360000 00000000" after func_80179524's
 * jr $ra (0x80179800) and its delay slot.  tools/find_boundaries.py does NOT
 * propose this boundary: 0x24360000 decodes as `addiu $s6,$at,0`, so its
 * is_code() accepts the word and rule 2 discards the fill with it -- the same
 * bug notes/BOUNDARY_CANDIDATES.md records for 0x8019A990 in main1f.  What
 * condemns it as code: splat labels the pair func_80179808 and there is no
 * 0x03E00008 in it; it is the target of no j, jal or branch anywhere in the
 * ROM and no ROM word equals its address, so nothing can reach it; and $at is
 * the assembler's own temporary, never a source in compiled code.
 *
 * Upper seam: 0x8017F200, where code_8017F25C begins.  That seam emits no
 * fill at all and is proved by the optimisation level instead -- see
 * glover.yaml and notes/MAIN1D_CARVE.md.
 */

/* A second circular doubly-linked registry with an embedded sentinel, with
 * prev at +0x00 and next at +0x04 as in src/code_801B7B40.c's NodeP.  This
 * list's node carries its id at +0x6C rather than +0x4A, so it is a distinct
 * node type. */
typedef struct NodeS {
    /* 0x00 */ struct NodeS *prev;
    /* 0x04 */ struct NodeS *next;
    /* 0x08 */ u8  unk08[0x64];
    /* 0x6C */ s16 id;
    /* 0x6E */ u8  unk6E[2];
} NodeS;

/* Here the count sits BEFORE the sentinel, which is one of the placements
 * notes/MAIN1F_CARVE.md lists for this idiom.  It has to be a member of the
 * same object as the sentinel: that is what makes the sentinel's address a
 * related value of the count's, and so what produces the ROM's single
 * `addiu $v1,$v0,4` in func_80179EAC rather than a second lui/addiu pair.
 * Nothing in the ROM references 0x802904DC..0x80290544, so no other
 * declaration competes for the sentinel's body. */
typedef struct ListS {
    /* 0x00 */ s32   count;
    /* 0x04 */ NodeS sentinel;
} ListS;

extern ListS D_802904D0;

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_80179810.s")

/* `prev = next = &sentinel` and not the other way round: the chain evaluates
 * `next` first, which is the ROM's store order (+0x08 before +0x04). */
void func_80179EAC(void) {
    D_802904D0.count = 0;
    D_802904D0.sentinel.prev = D_802904D0.sentinel.next = &D_802904D0.sentinel;
}

/* Insert at the head.  `&sentinel` is reached as `&count + 4` -- the single
 * `addiu $v1,$v1,4` after the count store -- which is the related-value
 * evidence that the count and the sentinel are one object. */
void func_80179ECC(NodeS *n) {
    if (n->prev == NULL) {
        D_802904D0.count++;
        n->prev = &D_802904D0.sentinel;
        n->next = D_802904D0.sentinel.next;
        D_802904D0.sentinel.next->prev = n;
        D_802904D0.sentinel.next = n;
    }
}

/* The test reuses the loaded `n->prev` as the value stored one instruction
 * later, which is why the guard is on prev rather than on next. */
void func_80179F1C(NodeS *n) {
    if (n->prev != NULL) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        n->prev = NULL;
        D_802904D0.count--;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_80179F5C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017A38C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017A514.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017A6B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017AE0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017B178.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017B780.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017BDD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017C17C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017CF00.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017D0FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017D21C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017D558.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017D7B8.s")

/* The key is s32 while the field is s16.  That is required, not cosmetic: an
 * s16 key would need narrowing, and the resulting sll/sra pair lands in the
 * loop-guard branch's delay slot, which stops reorg annulling the guard into
 * the ROM's `beql`.  The same mechanism is recorded in
 * notes/MAIN1F_CARVE.md. */
NodeS *func_8017DBA0(s32 id) {
    NodeS *p;

    for (p = D_802904D0.sentinel.prev; p != &D_802904D0.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* The same search, resumed from a caller-supplied node instead of from the
 * sentinel; it still terminates on the sentinel, so both walk one list. */
NodeS *func_8017DBD8(NodeS *n, s32 id) {
    NodeS *p;

    for (p = n->prev; p != &D_802904D0.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017DC10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017E324.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017E49C.s")
