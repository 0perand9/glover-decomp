#include "common.h"

/* Two registries of the same shape, each a circular doubly-linked list whose
 * sentinel is the List header's own first two words: the head pointer sits at
 * offset 0 and the tail pointer at offset 4, so (Node *)&list is a valid node
 * whose "next" is list.head and whose "prev" is list.tail.
 *
 * count has to be a member of the same struct rather than a free-standing
 * global: gcc 2.7's alias rule (MEM_IN_STRUCT_P) lets a plain scalar global
 * load move above a store through a struct pointer, which reorders the
 * "n->id = count" load in func_80188FD8 and func_80189098. As a struct member
 * it conflicts and stays where the ROM has it.
 */
typedef struct Node {
    /* 0x00 */ struct Node *next;
    /* 0x04 */ struct Node *prev;
    /* 0x08 */ u8 id;
} Node;

typedef struct List {
    /* 0x00 */ Node *head;
    /* 0x04 */ Node *tail;
    /* 0x08 */ u8 unk08[0x50];
    /* 0x58 */ s16 count;
} List;

typedef struct Colour {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 a;
} Colour;

typedef struct Tint {
    /* 0x00 */ Colour cur;
    /* 0x04 */ Colour base;
    /* 0x08 */ Colour tgt;
} Tint;

extern List D_802988C8;
extern List D_802991A8;

extern u8 D_802988B8;
extern u8 D_802988B9;
extern u8 D_802988BA;

void func_80141720(Node **n);

/* The head of this object's .rodata run: the unreferenced rcsid pair every
 * source file in this ROM emits. Nothing points at it, so splat cannot place
 * it by migration and drops it wherever its own ordering happens to fall; it
 * has to lead the file by hand or every later literal in the run is emitted
 * 0x24 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/D_801094F0.s")

void func_80188F90(void) {
    Node *sentinel = (Node *)&D_802991A8;

    D_802991A8.tail = sentinel;
    sentinel->next = sentinel;
    D_802991A8.count = 0;
}

void func_80188FB4(void) {
    Node *sentinel = (Node *)&D_802988C8;

    D_802988C8.tail = sentinel;
    sentinel->next = sentinel;
    D_802988C8.count = 0;
}

void func_80188FD8(Node *n) {
    Node *head = D_802991A8.head;

    if (D_802991A8.count < 7 && n->next == NULL) {
        n->next = head;
        n->prev = head->prev;
        head->prev->next = n;
        head->prev = n;
        n->id = D_802991A8.count;
        D_802991A8.count = D_802991A8.count + 1;
    }
}

void func_80189040(Node *n) {
    if (n->next != NULL) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
        D_802991A8.count = D_802991A8.count - 1;
        n->next = NULL;
    }
    func_80141720(&n);
}

void func_80189098(Node *n) {
    Node *head = D_802988C8.head;

    if (n->next == NULL) {
        n->next = head;
        n->prev = head->prev;
        head->prev->next = n;
        head->prev = n;
        n->id = D_802988C8.count;
        D_802988C8.count = D_802988C8.count + 1;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_801890EC.s")

void func_801891A4(Tint *t, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2) {
    t->cur.r = r;
    t->cur.g = g;
    t->cur.b = b;
    t->cur.a = 0;
    t->base.r = r;
    t->base.g = g;
    t->base.b = b;
    t->base.a = 0;
    t->tgt.a = 0;
    t->tgt.r = r2;
    t->tgt.g = g2;
    t->tgt.b = b2;
}

void func_801891E4(Tint *t, u8 r, u8 g, u8 b) {
    t->cur.r = r;
    t->cur.g = g;
    t->cur.b = b;
    t->cur.a = 0;
    t->base.r = r;
    t->base.g = g;
    t->base.b = b;
    t->base.a = 0;
    D_802988B8 = r;
    D_802988B9 = g;
    D_802988BA = b;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189224.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_8018978C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189908.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189A58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189B50.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189BE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189C9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189E78.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_8018A050.s")
