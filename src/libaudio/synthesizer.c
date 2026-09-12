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

/* The audio ABI's command packet. func_801CB5DC builds one of these by hand
 * -- the segment command, opcode 0x07 with a zero base -- and hands the rest
 * of the list to the output filter to fill. */
typedef struct Acmd {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Acmd;

/* libaudio's filter header; see src/save.c for how the fields were
 * recovered. In this file only the output filter is reached, through both of
 * its entry points: `setParam` to hand it the destination buffer and
 * `handler` to make it emit its commands. */
typedef struct ALFilter {
    /* 0x00 */ struct ALFilter *source;
    /* 0x04 */ Acmd *(*handler)(void *, s16 *, s32, s32, Acmd *);
    /* 0x08 */ s32 (*setParam)(void *, s32, void *);
} ALFilter;

/* A client of the synthesis driver -- a sequence or sound player. Partial:
 * only what func_801CB5DC reaches is placed. `handler` returns the time until
 * the client next wants servicing, which func_801CB864 converts to samples
 * and accumulates into `samplesLeft`. */
typedef struct ALPlayer {
    /* 0x00 */ struct ALPlayer *next;
    /* 0x04 */ u8   unk04[4];
    /* 0x08 */ s32 (*handler)(void *);
    /* 0x0C */ u8   unk0C[4];
    /* 0x10 */ s32  samplesLeft;
} ALPlayer;

/* The driver record. Partial: only the fields this file's matched functions
 * reach are named. func_801CB310 (still a pragma) initialises +0x00, +0x1C,
 * +0x20, +0x24, +0x34, +0x38, +0x3C, +0x40, +0x44 and +0x48 as well, so the
 * object is at least 0x4C bytes; naming the rest needs func_801CB310 decoded
 * first.
 *
 * The two ALLink heads are a pool: func_801CB824 moves a node onto the
 * allocated list, and func_801CB7D0 drains the allocated list back onto the
 * free list one node at a time. */
typedef struct ALSynth {
    /* 0x00 */ ALPlayer *head;          /* client list */
    /* 0x04 */ ALLink    pFreeList;
    /* 0x0C */ u8        unk0C[8];
    /* 0x14 */ ALLink    pAllocList;
    /* 0x1C */ s32       curSamples;    /* masked to a multiple of 16 */
    /* 0x20 */ s32       paramSamples;
    /* 0x24 */ u8        unk24[0x2C - 0x24];
    /* 0x2C */ ALLink   *paramList;
    /* 0x30 */ u8        unk30[8];
    /* 0x38 */ ALFilter *outputFilter;
    /* 0x3C */ u8        unk3C[0x48 - 0x3C];
    /* 0x48 */ s32       maxOutSamples; /* longest run the filter chain takes */
} ALSynth;

/* The single global the whole library reaches the driver through:
 * func_801CB190 stores into it, func_801CB1BC clears it, and seven objects
 * read it. */
extern ALSynth *D_801F46D0;

/* alLink / alUnlink, in the object at 0x801CB190. */
extern void func_801CB1EC(ALLink *node, ALLink *after);
extern void func_801CB20C(ALLink *node);

/* Defined below. */
void func_801CB7D0(ALSynth *drvr);

/* Both still pragmas below. func_801CB8F8 returns the time of the next client
 * event and writes the owning client through its out-parameter -- it is the
 * function whose assert names this file. func_801CB864 converts a time delta
 * to a sample count. */
extern s32 func_801CB8F8(ALSynth *drvr, ALPlayer **client);
extern s32 func_801CB864(ALSynth *drvr, s32 time);

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/func_801CB310.s")

/* Build one audio frame's command list. Services every client whose next
 * event falls inside the frame, then walks the output filter over the frame
 * in runs of at most maxOutSamples, prefixing each run with a segment
 * command. Returns the end of the command list and writes its length, in
 * commands, through cmdLen.
 *
 * `ptr` and `out` are cursors over the two buffers the caller owns; `ptr`'s
 * original is still needed at the end for the command count, and both are
 * advanced together by the loop. Keeping `out` rather than advancing the
 * parameter is load-bearing: sched2's tie-break among the equal-priority
 * argument copies is a stable sort on generation order, so the ROM's
 * `addu $s5, $a2, $zero` landing *after* `addu $s4, $s7, $zero` can only come
 * from a copy of the third argument generated after the body's first
 * statements, which combine then folds back into the entry copy. Advancing
 * outBuf itself puts the copy in ABI order and moves six prologue words. */
Acmd *func_801CB5DC(Acmd *cmdList, s32 *cmdLen, s16 *outBuf, s32 outLen) {
    ALSynth *drvr = D_801F46D0;
    Acmd *ptr = cmdList;
    s16 *out = outBuf;
    ALPlayer *client;
    s16 dmemOut = 0;
    s32 count;
    ALFilter *f;

    if (drvr->head == NULL) {
        *cmdLen = 0;
        return ptr;
    }

    drvr->curSamples = func_801CB8F8(drvr, &client);
    while (drvr->curSamples - drvr->paramSamples < outLen) {
        drvr->curSamples &= ~0xF;
        client->samplesLeft += func_801CB864(drvr, (*client->handler)(client));
        drvr->curSamples = func_801CB8F8(drvr, &client);
    }
    drvr->curSamples &= ~0xF;

    while (outLen > 0) {
        count = drvr->maxOutSamples;
        if (outLen < count) {
            count = outLen;
        }
        ptr->w0 = 0x07000000;
        ptr->w1 = 0;
        f = drvr->outputFilter;
        (*f->setParam)(f, 6, out);
        ptr = (*f->handler)(f, &dmemOut, count, drvr->paramSamples, ptr + 1);
        outLen -= count;
        out += count * 2;
        drvr->paramSamples += count;
    }

    *cmdLen = ptr - cmdList;
    func_801CB7D0(drvr);
    return ptr;
}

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

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/func_801CB864.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/func_801CB8AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/synthesizer/func_801CB8F8.s")

/* Empty a list in place. */
void func_801CB9A0(ALLink *head) {
    head->next = NULL;
}
