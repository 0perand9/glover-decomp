#include "common.h"

/* Object 0x801779C0-0x80179810, rodata run 30 (pair 0x80108570), 17
 * functions.  -O2, measured: no `addu $fp,$sp,$zero` in the object.
 *
 * Lower seam: FILL, the single NON-ZERO word 0x00000300 at 0x801779BC.
 * func_8017797C's jr $ra is at 0x801779B4 and its delay slot is the zero word
 * at 0x801779B8, so the slot is already spent; cc1's nop is always
 * 0x00000000, so a non-zero word above a spent delay slot is linker fill.
 * Upper seam: FILL, "24360000 00000000" at 0x80179808 -- a boundary
 * find_boundaries.py cannot see, because 0x24360000 decodes as
 * `addiu $s6,$at,0` and its is_code() therefore discards the fill.
 * notes/MAIN1D_CARVE.md has both derivations.
 */

/* Circular doubly-linked registry with an embedded sentinel -- the idiom
 * notes/MAIN1F_CARVE.md documents, of which this is another instance.  The
 * node layout is NOT guessed: the already-matching src/code_801B7B40.c
 * declares this very sentinel as `extern NodeP D_802903C0;` with prev at
 * +0x00, next at +0x04 and sizeof 0x4C, and notes there that it is "a fourth
 * sentinel of the same node type, this one not adjacent to a count that any
 * function here touches".  This object is the one that touches the count, and
 * the count sits at 0x8029040C = 0x802903C0 + 0x4C, i.e. exactly one node
 * past the sentinel. */
typedef struct NodeP {
    /* 0x00 */ struct NodeP *prev;
    /* 0x04 */ struct NodeP *next;
    /* 0x08 */ u8  unk08[0x42];
    /* 0x4A */ s16 id;
} NodeP;

/* The count MUST be a member of the same object as the sentinel, and here the
 * ROM proves it rather than merely permitting it.  func_801779C0 references
 * the count twice in one basic block and the ROM forms its address as
 * `lui`/`addiu` into $v1 and then uses `0($v1)` twice -- the `la` + offset
 * shape that cc1 emits for a struct member referenced two or more times in an
 * extended basic block.  A bare `extern s32 D_8029040C;` is excluded: it
 * gives `lw $2,SYM` / `addiu` / `sw $2,SYM`, which is the same FIVE words but
 * a different five instructions (two lui/%lo macro pairs instead of one
 * address computation).  The measured cc1 rule is tabulated in
 * notes/TU_MAP.md under code_8014A5C0. */
typedef struct ListR {
    /* 0x00 */ NodeP sentinel;
    /* 0x4C */ s32   count;
} ListR;

extern ListR D_802903C0;

void func_801779C0(NodeP *n) {
    n->next->prev = n->prev;
    n->prev->next = n->next;
    D_802903C0.count--;
}

/* The chained sentinel assignment, and the ROM fixes its direction.  Writing
 * `prev = next = &sentinel` evaluates `next` first, so the store to +0x04
 * precedes the store to +0x00 -- which is the ROM's order.  Spelling it the
 * other way round (`next = prev = ...`) reverses the two stores.
 *
 * The empty jr $ra delay slot is not a puzzle here and needs no device: the
 * last instruction is the second half of the `sw $zero, D_8029040C` macro,
 * whose cc1 length is 2, and MIPS's define_delay requires length == 1.  A
 * two-word absolute store can never be pulled into a delay slot. */
void func_801779F0(void) {
    D_802903C0.sentinel.prev = D_802903C0.sentinel.next = &D_802903C0.sentinel;
    D_802903C0.count = 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80177A14.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178134.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_801783A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_801785E0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178704.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178760.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178A48.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178A58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178B6C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178E04.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178E98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_801793DC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80179468.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80179480.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80179524.s")
