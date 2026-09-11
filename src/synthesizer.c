#include "common.h"

/* synthesizer.c -- the libaudio synthesis driver, vram 0x801CB310-0x801CB9A8.
 *
 * The object names itself: func_801CB8F8 hands the pair ("EX",
 * "synthesizer.c") and a line number to the assert handler at func_801CA030,
 * which is the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. The
 * $Revision rcsid stamps stop at ROM 0xCF40 and there is no SN object-record
 * seam anywhere in this 96 KB of text, so that string is the only thing that
 * names this file.
 *
 * Boundaries are the 12 bytes of .text alignment padding ending at 0x801CB310
 * and the 8 bytes at 0x801CB9A8; functions here are only 4-aligned, so a run
 * of nops padding up to a 16-byte boundary is a section start. See glover.yaml
 * for the reference-closure argument and for the two interior seams
 * (func_801CB7D0 and func_801CB9A0) that padding alone cannot decide.
 */

/* libaudio's intrusive doubly-linked list node. Both fields are used here:
 * func_801CB78C walks `next` to pop the head of a free list, and
 * func_801CB9A0 stores NULL into `next` to empty a list. `prev` is only
 * touched by the link/unlink helpers in the neighbouring object
 * (func_801CB1EC / func_801CB20C), which is why nothing in this file names
 * it. */
typedef struct ALLink {
    /* 0x00 */ struct ALLink *next;
    /* 0x04 */ struct ALLink *prev;
} ALLink;

/* The driver record. Partial: only the three fields this file's matched
 * functions reach are named. func_801CB310 (still a pragma) initialises
 * +0x00, +0x1C, +0x20, +0x24, +0x34, +0x38, +0x3C, +0x40, +0x44 and +0x48 as
 * well, so the object is at least 0x4C bytes; naming those needs
 * func_801CB310 decoded first.
 *
 * The two ALLink heads are a pool: func_801CB824 moves a node onto the
 * allocated list, and func_801CB7D0 drains the allocated list back onto the
 * free list one node at a time. */
typedef struct ALSynth {
    /* 0x00 */ u8     unk00[4];
    /* 0x04 */ ALLink pFreeList;
    /* 0x0C */ u8     unk0C[8];
    /* 0x14 */ ALLink pAllocList;
    /* 0x1C */ u8     unk1C[0x2C - 0x1C];
    /* 0x2C */ ALLink *paramList;
} ALSynth;

/* The single global the whole library reaches the driver through:
 * func_801CB190 stores into it, func_801CB1BC clears it, and seven objects
 * read it. */
extern ALSynth *D_801F46D0;

/* alLink / alUnlink, in the object at 0x801CB190. */
extern void func_801CB1EC(ALLink *node, ALLink *after);
extern void func_801CB20C(ALLink *node);

#pragma GLOBAL_ASM("asm/nonmatchings/synthesizer/func_801CB310.s")

#pragma GLOBAL_ASM("asm/nonmatchings/synthesizer/func_801CB5DC.s")

/* Pop the head off the driver's parameter-message free list, or NULL if it is
 * empty. The popped node's `next` is cleared so the caller cannot walk out of
 * its own node. */
ALLink *func_801CB78C(void) {
    ALSynth *drvr = D_801F46D0;
    ALLink *node = NULL;

    if (drvr->paramList != NULL) {
        node = drvr->paramList;
        drvr->paramList = node->next;
        node->next = NULL;
    }
    return node;
}

/* Push a node back onto that free list. */
void func_801CB7B8(ALLink *node) {
    ALSynth *drvr = D_801F46D0;

    node->next = drvr->paramList;
    drvr->paramList = node;
}

/* Move every node off the allocated list and onto the free list. */
void func_801CB7D0(ALSynth *drvr) {
    ALLink *node;

    while ((node = drvr->pAllocList.next) != NULL) {
        func_801CB20C(node);
        func_801CB1EC(node, &drvr->pFreeList);
    }
}

/* Move one node onto the allocated list, wherever it is now. */
void func_801CB824(ALSynth *drvr, ALLink *node) {
    func_801CB20C(node);
    func_801CB1EC(node, &drvr->pAllocList);
}

#pragma GLOBAL_ASM("asm/nonmatchings/synthesizer/func_801CB864.s")

#pragma GLOBAL_ASM("asm/nonmatchings/synthesizer/func_801CB8AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/synthesizer/func_801CB8F8.s")

/* Empty a list in place. */
void func_801CB9A0(ALLink *head) {
    head->next = NULL;
}
