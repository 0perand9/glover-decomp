#include "common.h"

typedef struct ALLink {
    struct ALLink *next;
    struct ALLink *prev;
} ALLink;

typedef struct Acmd {
    u32 w0;
    u32 w1;
} Acmd;

typedef struct ALFilter {
    struct ALFilter *source;
    Acmd *(*handler)(void *, s16 *, s32, s32, Acmd *);
    s32 (*setParam)(void *, s32, void *);
} ALFilter;

typedef struct ALPlayer {
    /* 0x00 */ struct ALPlayer *next;
    /* 0x04 */ void *clientData;
    /* 0x08 */ s32 (*handler)(void *);
    /* 0x0C */ u8   unk0C[4];
    /* 0x10 */ s32  samplesLeft;
} ALPlayer;

typedef struct ALSynth {
    /* 0x00 */ ALPlayer *head;
    /* 0x04 */ ALLink    pFreeList;
    /* 0x0C */ u8        unk0C[8];
    /* 0x14 */ ALLink    pAllocList;
    /* 0x1C */ s32       curSamples;
    /* 0x20 */ s32       paramSamples;
    /* 0x24 */ u8        unk24[0x2C - 0x24];
    /* 0x2C */ ALLink   *paramList;
    /* 0x30 */ u8        unk30[8];
    /* 0x38 */ ALFilter *outputFilter;
    /* 0x3C */ u8        unk3C[0x48 - 0x3C];
    /* 0x48 */ s32       maxOutSamples;
} ALSynth;

extern ALSynth *D_801F46D0;
extern s32 func_801CB8F8(ALSynth *drvr, ALPlayer **client);
extern s32 func_801CB864(ALSynth *drvr, s32 time);
extern void func_801CB7D0(ALSynth *drvr);

Acmd *func_801CB5DC(Acmd *cmdList, s32 *cmdLen, s16 *outBuf, s32 outLen) {
    ALSynth *drvr = D_801F46D0;
    Acmd *ptr = cmdList;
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
        (*f->setParam)(f, 6, outBuf);
        ptr = (*f->handler)(f, &dmemOut, count, drvr->paramSamples, ptr + 1);
        outLen -= count;
        outBuf += count * 2;
        drvr->paramSamples += count;
    }

    *cmdLen = ptr - cmdList;
    func_801CB7D0(drvr);
    return ptr;
}

/* ---------------------------------------------------------------------------
 * NEAR MISS -- synthesizer.c's audio-frame driver, 102 of 108 words.
 *
 * The whole function is decoded: same length, same stack frame (0x48, with
 * the 5th outgoing argument at 0x10, the ALPlayer out-parameter at 0x18 and
 * the s16 DMEM address at 0x1C), same nine callee-saved registers including
 * $fp used as an ordinary one, both loops, both indirect calls, the annulled
 * `bnel` that clamps count to outLen, and the `subu`/`sra 3` that turns the
 * pointer difference into a command count.
 *
 * The six differing words are ALL in the prologue, and they are a permutation
 * of each other -- same opcodes, same registers, same stack offsets:
 *
 *   ROM   5FC sw   $s3, 0x2C($sp)      here  5FC sw   $s5, 0x34($sp)
 *         600 addu $s3, $a3, $zero           600 addu $s5, $a2, $zero
 *         60C sw   $s5, 0x34($sp)            60C sw   $s4, 0x30($sp)
 *         610 sw   $s4, 0x30($sp)            610 sw   $s3, 0x2C($sp)
 *         620 addu $s4, $s7, $zero           620 addu $s3, $a3, $zero
 *         624 addu $s5, $a2, $zero           624 addu $s4, $s7, $zero
 *
 * Both builds pair "save the callee-saved register, then immediately copy the
 * argument into it" for the first three parameters and defer the rest. The
 * ROM's third pair is $s3/$a3 (outLen); this candidate's is $s5/$a2 (outBuf),
 * i.e. plain declaration order. All three copies have no successor inside the
 * entry block, so sched1 gives them equal priority and the order comes from
 * `rank_for_schedule`'s tie-break -- the same class of intractable difference
 * as func_80142A10 and func_801857D4. Statement and declaration order in the
 * source cannot reach it: swapping `Acmd *ptr = cmdList;` and
 * `ALSynth *drvr = D_801F46D0;` changes nothing, and the parameter order is
 * fixed by the o32 ABI (a2 must be the pointer, a3 the sample count).
 *
 * The one source fact that DID matter, worth 6 -> 102 words: the output
 * filter must be cached in a local inside the second loop
 * (`f = drvr->outputFilter;`) rather than spelled `drvr->outputFilter` at
 * each of its three uses. Without the local the whole register assignment
 * shifts and the score is 3/108.
 *
 * Structure recovered, for whoever finishes this TU:
 *   ALSynth  +0x00 client list head, +0x1C current sample time (masked with
 *            ~0xF after every update), +0x20 accumulated sample count,
 *            +0x38 output filter, +0x48 max samples per pass.
 *   ALPlayer +0x08 event handler taking the player and returning a time
 *            delta, +0x10 an accumulator advanced by func_801CB864's
 *            time-to-samples conversion of that delta.
 *   func_801CB8F8(drvr, &client) returns the next event time and writes the
 *   owning player through its out-parameter -- that is the function whose
 *   assert names the file.
 *   The emitted command word 0x07000000 is the audio ABI's segment command.
 * ------------------------------------------------------------------------- */
