/*
 * code_8018E660 -- vram 0x8018E660-0x80191120, 15 functions, 10944 bytes.
 *
 * Object 4 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 40, ROM 0xA810..0xAA50
 * (vram 0x80109810..0x80109A50).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x80109834 is referenced by func_8018E738 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018E660.  FILL -- "@QAEAAV1" at 0x8018E658.
 *
 * UPPER SEAM 0x80191120.  FILL -- "ackfail@stdi" at 0x80191114, 12 bytes.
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
 * Everything but func_8018E9AC and func_8018FF50 is decompiled.  The point of
 * the carve was that it could be: a function in an uncarved blob cannot be
 * worked at all, because its object's rodata ownership and its neighbours are
 * unknown.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Generic list links: these four take the list as a parameter rather than
 * naming a global, so the same pair of link functions serves two different
 * owning types -- ListF, whose count is at +0x10, and ListG, whose count is at
 * +0x28. The list's own first two words are the sentinel's links. */
typedef struct NodeF {
    /* 0x00 */ struct NodeF *prev;
    /* 0x04 */ struct NodeF *next;
} NodeF;

typedef struct ListF {
    /* 0x00 */ NodeF sentinel;
    /* 0x08 */ u8 unk08[8];
    /* 0x10 */ s32 count;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
} ListF;

typedef struct ListG {
    /* 0x00 */ NodeF sentinel;
    /* 0x08 */ u8 unk08[0x20];
    /* 0x28 */ s32 count;
    /* 0x2C */ s32 unk2C;
} ListG;

/* What a ListG holds, as far as func_8018E888 and func_8018E914 read it: a
 * countdown at +0x08, reloaded from +0x0A (plus a random 0..5 step when flag
 * 0x200 is set) and fired through func_8018E9AC when it reaches zero; -1 is
 * idle. */
typedef struct NodeG {
    /* 0x00 */ NodeF links;
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ u8 unk0C[0x14];
    /* 0x20 */ s32 unk20;
} NodeG;

/* A third registry, a file-scope one this time: node 0x50 bytes, count at
 * +0x50, plus the 100-entry table func_8018E6F8 clears alongside it.  Each
 * node is func_8018E738's "Puzzle" allocation and embeds one list of each
 * kind, initialised there exactly as func_8018E6D0 and func_8018E6E8 do. */
typedef struct NodeH {
    /* 0x00 */ struct NodeH *prev;
    /* 0x04 */ struct NodeH *next;
    /* 0x08 */ ListF unk08;
    /* 0x20 */ ListG unk20;
} NodeH;

typedef struct ListH {
    /* 0x00 */ NodeH sentinel;
    /* 0x50 */ s32 count;
} ListH;

extern ListH D_802994B0;
extern s32 D_80299508[100];
extern u8 D_801EEBAC;

void func_8018E7A4(NodeH *n);
void func_8018E888(ListG *l);
void func_8018E914(ListG *l);
void func_8018E9AC(NodeG *n);
s32 func_8018FE98(ListF *l);
s32 func_8018FF50(NodeF *n);

/* Inserts at the head of the caller's list. */
void func_8018E660(NodeF *n, ListF *l) {
    if (n->next == NULL) {
        l->count++;
        n->prev = &l->sentinel;
        n->next = l->sentinel.next;
        l->sentinel.next->prev = n;
        l->sentinel.next = n;
    }
}

/* The mirror of func_8018E660: appends at the tail, and on a list whose count
 * is at +0x28 rather than +0x10. */
void func_8018E698(NodeF *n, ListG *l) {
    if (n->next == NULL) {
        l->count++;
        n->next = &l->sentinel;
        n->prev = l->sentinel.prev;
        l->sentinel.prev->next = n;
        l->sentinel.prev = n;
    }
}

void func_8018E6D0(ListF *l) {
    l->count = 0;
    l->sentinel.prev = &l->sentinel;
    l->sentinel.next = &l->sentinel;
    l->unk16 = -1;
}

void func_8018E6E8(ListG *l) {
    l->count = 0;
    l->sentinel.prev = &l->sentinel;
    l->sentinel.next = &l->sentinel;
}

/* Two things the ROM forces here, both established by exclusion rather than
 * chosen for score:
 *
 *  - the clearing loop must be a do/while with the index decremented INSIDE
 *    the subscript. The ROM carries two induction variables, the counter in
 *    $v1 and a pointer in $v0 stepping down by 4 in the branch's delay slot.
 *    "for (i = 99; i >= 0; i--) a[i] = 0;", the same as a while loop, the same
 *    with a separate pointer, and "do a[i] = 0; while (--i >= 0);" all give
 *    the indexed form "lui $at / addu $at,$at,$v0 / sw $zero,0($at)" with no
 *    giv at all: 2/9 each on the equivalent func_80191260.
 *  - the sentinel initialisation must be the chained assignment. The store to
 *    the member at offset 0 is addressed off the count's base (-0x50($v0))
 *    while the store to offset 4 is a separate lui/%lo macro, which gas at -O1
 *    will not split and so cannot move into the jr's delay slot -- hence the
 *    empty slot. Every plain two-statement order folds the second store into
 *    -0x4C($v0) and then into the slot. Same mechanism as func_8018B3D8. */
void func_8018E6F8(void) {
    s32 i = 99;

    do {
        D_80299508[i--] = 0;
    } while (i >= 0);
    D_802994B0.count = 0;
    D_802994B0.sentinel.next = D_802994B0.sentinel.prev = &D_802994B0.sentinel;
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 40, ROM 0xA810..0xAA50,
 * declared as a ".rodata, code_8018E660" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The two `#ident` lines below are the unreferenced 0x24-byte "$Revision:"
 * pair at the head of the run, the one every source file in this ROM emits.
 * cc1 puts them at the head of .rdata, unlabelled and unaligned
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe),
 * so they have to stay ahead of everything in this file that emits rodata.
 * Until this was done the pair was a GLOBAL_ASM pragma for D_80109810.  The
 * function pragmas that remain carry their own literals, and inside an owned
 * block the order of the units in this .c is the order of the bytes. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

NodeH *func_8018E738(void) {
    NodeH *n = func_8013FCDC(0x50, 1, "Puzzle");

    func_8018E7A4(n);
    n->unk08.count = 0;
    n->unk08.sentinel.prev = &n->unk08.sentinel;
    n->unk08.sentinel.next = &n->unk08.sentinel;
    n->unk08.unk16 = -1;
    n->unk20.count = 0;
    n->unk20.sentinel.prev = &n->unk20.sentinel;
    n->unk20.sentinel.next = &n->unk20.sentinel;
    return n;
}

/* Inserts at the head of the file-scope registry func_8018E6F8 initialises. */
void func_8018E7A4(NodeH *n) {
    if (n->next == NULL) {
        D_802994B0.count++;
        n->prev = &D_802994B0.sentinel;
        n->next = D_802994B0.sentinel.next;
        D_802994B0.sentinel.next->prev = n;
        D_802994B0.sentinel.next = n;
    }
}

void func_8018E7F4(void) {
    NodeH *n;

    D_801EEBAC = 0;
    for (n = D_802994B0.sentinel.next; n != &D_802994B0.sentinel; n = n->next) {
        if (n->unk08.unk16 != 0 && func_8018FE98(&n->unk08)) {
            n->unk08.unk16--;
            func_8018E914(&n->unk20);
        }
        if (n->unk20.unk2C) {
            func_8018E888(&n->unk20);
        }
    }
}

void func_8018E888(ListG *l) {
    NodeG *n;
    s32 done = 0;

    for (n = (NodeG *)l->sentinel.next; n != (NodeG *)&l->sentinel; n = (NodeG *)n->links.next) {
        if (n->unk08 != -1) {
            if (n->unk08 == 0) {
                func_8018E9AC(n);
            }
            n->unk08--;
        } else {
            done++;
        }
    }
    if (done == l->count) {
        l->unk2C = 0;
    }
}

void func_8018E914(ListG *l) {
    NodeG *n;

    l->unk2C = 1;
    for (n = (NodeG *)l->sentinel.next; n != (NodeG *)&l->sentinel; n = (NodeG *)n->links.next) {
        if (n->unk08 == -1) {
            if (n->unk20 & 0x200) {
                n->unk08 = n->unk0A + func_80147000(6) * 5;
            } else {
                n->unk08 = n->unk0A;
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E9AC.s")

s32 func_8018FE98(ListF *l) {
    NodeF *n;
    s32 i;

    if (l->unk14 == 0) {
        for (n = l->sentinel.next; n != &l->sentinel; n = n->next) {
            if (!func_8018FF50(n)) {
                return 0;
            }
        }
        return 1;
    }
    i = 0;
    for (n = l->sentinel.next; n != &l->sentinel; n = n->next) {
        if (func_8018FF50(n) == 1) {
            i++;
            if (i == l->unk14) {
                return 1;
            }
        }
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018FF50.s")

s32 func_80191024(s16 a) {
    s32 r = 0;

    if (a == 25 || a == 26 || a == 27 || a == 28 || a == 29 || a == 30 ||
        a == 31 || a == 32 || a == 41 || a == 39 || a == 40) {
        r = 1;
    }
    return r;
}

s32 func_801910AC(s16 a) {
    s32 r = 0;

    if (a == 25 || a == 26 || a == 27 || a == 28 || a == 29 || a == 30 ||
        a == 31 || a == 32) {
        r = 1;
    }
    return r;
}
