#include "common.h"

/* env.c -- libaudio's envelope-mixer filter, vram 0x801C9300-0x801C9D00, four
 * functions. The object names itself: func_801C9300 and func_801C9920 both
 * hand the pair ("EX", "env.c") and a line number to the assert handler at
 * func_801CA030, which is the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. See
 * glover.yaml for the boundary argument and for the .rodata run.
 */

/* libaudio's filter header; see src/save.c for how the fields were
 * recovered. */
typedef struct ALFilter {
    /* 0x00 */ struct ALFilter *source;
    /* 0x04 */ void *(*handler)(void *, s16 *, s32, s32, void *);
    /* 0x08 */ s32 (*setParam)(void *, s32, void *);
} ALFilter;

/* A queued parameter update. Only the list link is reached from this file. */
typedef struct ALParam {
    /* 0x00 */ struct ALParam *next;
} ALParam;

/* The envelope mixer. Partial: only the fields func_801C984C reaches are
 * placed, and the three flags it writes are still unnamed -- naming them
 * needs func_801C9920, which is the puller that consumes them. */
typedef struct ALEnvMixer {
    /* 0x00 */ ALFilter filter;
    /* 0x0C */ u8       unk0C[0x1A - 0x0C];
    /* 0x1A */ s16      unk1A;
    /* 0x1C */ u8       unk1C[0x38 - 0x1C];
    /* 0x38 */ s32      unk38;
    /* 0x3C */ ALParam *first;   /* head of the pending-update list */
    /* 0x40 */ ALParam *last;    /* its tail, so appends are O(1) */
    /* 0x44 */ u8       unk44[4];
    /* 0x48 */ s32      unk48;
} ALEnvMixer;

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/env/func_801C9300.s")

/* Param handler. Case 1 rebinds the upstream filter; case 3 appends a
 * parameter update to the pending list; cases 4 and 9 latch state and then
 * also pass the request upstream, as does every unrecognised paramID.
 *
 * The two views of the same pointer are load-bearing, not cosmetic: `filter`
 * reaches this object both as an ALFilter -- the generic header every filter
 * in the graph shares -- and as the concrete ALEnvMixer. cse canonicalises
 * every reference along the dispatch path onto `f`, so `e` keeps its own
 * pseudo at exactly one site: the `e->last = param` after the if/else merge
 * label, which cse's path from the entry block cannot reach. `f` coalesces
 * with the incoming $a0 and `e` lands in $v1, and its entry copy is what
 * reorg drops into the first dispatch branch's delay slot -- the ROM's
 * `addu $v1, $a0, $zero` plus `sw $a2, 0x40($v1)`. Written with one view the
 * function is exactly one instruction shorter. */
s32 func_801C984C(void *filter, s32 paramID, void *param) {
    ALEnvMixer *e = filter;
    ALFilter *f = filter;

    switch (paramID) {
        case 1:
            f->source = param;
            break;
        case 3:
            if (e->last != NULL) {
                e->last->next = param;
            } else {
                e->first = param;
            }
            e->last = param;
            break;
        case 4:
            e->unk38 = 1;
            e->unk48 = 0;
            e->unk1A = 1;
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
        case 9:
            e->unk48 = 1;
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
        default:
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/env/func_801C9920.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/env/func_801C9C20.s")
