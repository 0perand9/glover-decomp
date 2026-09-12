/* func_8018B3D8 (src/code_8018E660.c's neighbour, src/code_8018B310.c)
 *
 * BYTE-EXACT AT 9/9 AND REJECTED. Kept only so the judgement can be reviewed;
 * the version that landed is in src/code_8018B310.c and is also 9/9.
 *
 * What it does that the landed version does not: it declares the registry's
 * `next` pointer at 0x802993A4 as a FREE-STANDING global while the `prev`
 * pointer at 0x802993A0 and the count at 0x80299478 stay members of one
 * struct. That is two declarations of one object inside one translation unit,
 * and it is the move that got func_8014D3AC's and func_80186420's byte-exact
 * candidates thrown out.
 *
 * Why it is wrong rather than merely ugly: func_8018B3FC, in the same TU, is
 * byte-exact at 20/20 with 0x802993A4 spelled as `D_802993A0.sentinel.next` —
 * the member. A spelling contradicted by already-matching code is wrong
 * regardless of its score.
 *
 * The landed version reaches the same 9/9 with ONE declaration, by the chained
 * assignment `sentinel.next = sentinel.prev = &sentinel`. The mechanism is
 * that the outer assignment consumes the inner one's result, so the address of
 * the outer target is materialised outside the sequence cse relates to the
 * count's base register; it therefore comes out as a two-instruction lui/%lo
 * macro, which gas at -O1 will not split into the jr's delay slot. That is
 * exactly the ROM's shape: nine words with an empty delay slot. All three
 * plain two-statement orders were measured and every one folds the second
 * store into -0xD4($v0), one instruction, which then fills the slot and leaves
 * the function seven words long: count/prev/next 5/9, count/next/prev 4/9,
 * prev/next/count 5/9.
 */
#include "common.h"

typedef struct NodeC {
    /* 0x00 */ struct NodeC *prev;
    /* 0x04 */ struct NodeC *next;
    /* 0x08 */ u8 unk08[0xD0];
} NodeC;

typedef struct ListC {
    /* 0x00 */ NodeC sentinel;
    /* 0xD8 */ s32 count;
} ListC;

extern ListC D_802993A0;
extern NodeC *D_802993A4;   /* <-- the inadmissible second declaration */

void func_8018B3D8(void) {
    D_802993A0.count = 0;
    D_802993A0.sentinel.prev = &D_802993A0.sentinel;
    D_802993A4 = &D_802993A0.sentinel;
}
