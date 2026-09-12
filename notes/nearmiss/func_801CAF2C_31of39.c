#include "common.h"

typedef struct Acmd {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Acmd;

typedef struct ALFx {
    /* 0x00 */ s32   gain;
    /* 0x04 */ u8    unk04[4];
    /* 0x08 */ s16   unk08;
    /* 0x0A */ u8    unk0A[0x28 - 0x0A];
    /* 0x28 */ void *state;
    /* 0x2C */ s32   first;
} ALFx;

extern void *func_801C7D90(void *);

Acmd *func_801CAF2C(ALFx *r, s32 dmemIn, s32 count, Acmd *p) {
    Acmd *ptr = p;

    ptr->w0 = (0x08 << 24) | (dmemIn & 0xFFFF);
    ptr->w1 = ((dmemIn & 0xFFFF) << 16) | ((count * 2) & 0xFFFF);
    ptr++;
    ptr->w0 = (0x0B << 24) | 0x20;
    ptr->w1 = (u32)func_801C7D90(&r->unk08);
    ptr++;
    ptr->w0 = (0x0E << 24) | ((r->first & 0xFF) << 16) | (r->gain & 0xFFFF);
    ptr->w1 = (u32)func_801C7D90(r->state);
    ptr++;
    r->first = 0;
    return ptr;
}

/* ---------------------------------------------------------------------------
 * NEAR MISS -- reverb.c's three-command ABI emitter, 38 instructions built
 * against 39 in the ROM. Every one of the first 37 instructions matches in
 * opcode, register and order, including all the packing arithmetic and both
 * narrowed loads. The tail differs by one instruction:
 *
 *   ROM   801CAFA8  addiu $s0, $s0, 0x18     ptr += 3, written back to $s0
 *         801CAFAC  addu  $v0, $s0, $zero    then copied to the return reg
 *         801CAFB0  sw    $zero, 0x2C($s1)
 *
 *   here  801CAFA8  addiu $v0, $s0, 0x18     combine folded the add into the
 *         801CAFAC  sw    $zero, 0x2C($s1)   return-value move
 *
 * gcc 2.7's combine folds `ptr += 3; return ptr;` into one insn when the
 * pointer pseudo has exactly one use after the add. The ROM did not fold it,
 * so in the original that pseudo had more than one use -- most likely two
 * `return ptr;` statements that the jump optimiser cross-jumped into one
 * tail, which leaves two LOG_LINKS and blocks the fold. There is no branch
 * left in the ROM's version, so that has to be inferred rather than read off.
 *
 * Two field types are worth keeping regardless of the match: the ROM's
 * `lhu $v1, 0x2($s1)` and `lbu $v0, 0x2F($s1)` are NOT u16 and u8 fields.
 * They are gcc narrowing the loads of a 32-bit field at +0x00 masked with
 * 0xFFFF and a 32-bit field at +0x2C masked with 0xFF -- which is what the
 * audio ABI's field-packing macros do, and which is confirmed by
 * `sw $zero, 0x2C($s1)` writing all four bytes of the second one.
 *
 * What was tried: three `ptr++` vs `ptr += 3` vs `ptr[0..2]` indexing;
 * `r->first = 0` before and after the last increment; incrementing the
 * parameter directly instead of a local copy (3/39, much worse -- the ROM
 * definitely copies the parameter into a callee-saved register first);
 * `void *filter` plus a cast; cc1 -O1 (6/39, rules -O1 out), -O2, -O2 -G0.
 * ------------------------------------------------------------------------- */
