#include "common.h"

typedef struct ALFilter {
    /* 0x00 */ struct ALFilter *source;
    /* 0x04 */ void *(*handler)(void *, s16 *, s32, s32, void *);
    /* 0x08 */ s32 (*setParam)(void *, s32, void *);
} ALFilter;

typedef struct ALParam {
    /* 0x00 */ struct ALParam *next;
} ALParam;

typedef struct ALEnvMixer {
    /* 0x00 */ ALFilter filter;
    /* 0x0C */ u8       unk0C[0x1A - 0x0C];
    /* 0x1A */ s16      unk1A;
    /* 0x1C */ u8       unk1C[0x38 - 0x1C];
    /* 0x38 */ s32      unk38;
    /* 0x3C */ ALParam *first;
    /* 0x40 */ ALParam *last;
    /* 0x44 */ u8       unk44[4];
    /* 0x48 */ s32      unk48;
} ALEnvMixer;

s32 func_801C984C(void *filter, s32 paramID, void *param) {
    ALEnvMixer *e = filter;

    switch (paramID) {
        case 1:
            e->filter.source = param;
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
            if (e->filter.source != NULL) {
                (*e->filter.source->setParam)(e->filter.source, paramID, param);
            }
            break;
        case 9:
            e->unk48 = 1;
            if (e->filter.source != NULL) {
                (*e->filter.source->setParam)(e->filter.source, paramID, param);
            }
            break;
        default:
            if (e->filter.source != NULL) {
                (*e->filter.source->setParam)(e->filter.source, paramID, param);
            }
            break;
    }
    return 0;
}

/* ---------------------------------------------------------------------------
 * NEAR MISS -- env.c's param handler, 52 instructions built against 53 in the
 * ROM. Every instruction matches in opcode, register and order except for one
 * extra instruction the ROM has and this candidate does not:
 *
 *     801C9850  sw    $ra, 0x10($sp)      <- ROM has this BEFORE the branch
 *     801C9854  addiu $v0, $zero, 3
 *     801C9858  beq   $a1, $v0, .L9898
 *     801C985C  addu  $v1, $a0, $zero     <- ROM keeps a second copy of `e`
 *
 * and the ROM's case-3 tail then stores through that copy:
 *
 *     801C98AC  sw    $a2, 0x40($v1)      (this candidate: 0x40($a0))
 *
 * This candidate instead fills the branch's delay slot with the $ra spill and
 * keeps `e` only in $a0, so it is exactly one instruction short. Everything
 * else -- the switch dispatch tree (test 3, then a range test against 4, then
 * 1, then 4, then 9), the annulled `beql` in case 1 and in case 3's
 * list-append, the hoisted `lw` of the source filter above the field stores in
 * cases 4 and 9, the `addu $a0, $v1, $zero` before each call, the literal 4
 * and 9 propagated into the paramID argument, and the cross-jumped shared
 * `jalr` at 0x801C9908 -- is byte-identical.
 *
 * What was tried:
 *  - `e->last == NULL` first (gives `bnel`, wrong polarity) vs `!= NULL`
 *    (gives the ROM's `beql`). `!= NULL` is used here and is correct.
 *  - duplicating `e->last = param` into both arms of case 3 so gcc
 *    cross-jumps them: same 52 instructions.
 *  - `void *filter` parameter plus `ALEnvMixer *e = filter;`: the cast copy
 *    is coalesced away, still 52.
 *  - a function-scope `ALFilter *source;` local assigned in cases 4, 9 and
 *    default: this DOES produce the ROM's `addu $v1, $a0, $zero` copy, but it
 *    flips the allocation -- `source` wins $a0 and `e` is demoted to $v1, so
 *    cases 4 and 9 become `lw $a0, 0x0($v1)` with no `addu`, losing two
 *    instructions instead of gaining one (51/53, 22 words agreeing).
 *  - cc1 -O2, -O2 -G0 and -O3; as -O1 and -O2. No difference.
 *
 * Diagnosis: the ROM's `e` is live in $a0 for every field access AND has a
 * second hard register holding the same value used by exactly one store. That
 * is a live-range split, so the remaining question is which spelling gives
 * gcc 2.7 two pseudos for the mixer pointer whose priorities come out so that
 * the parameter keeps $a0 and the copy takes $v1 -- the opposite of what the
 * `source` local produces. Reading the .greg dump for the two variants and
 * comparing the priority figures is the next step; blind spelling search has
 * been exhausted.
 * ------------------------------------------------------------------------- */
