/* func_801A02A0 -- code_8019A990.c, 101/105 LCS (89/105 flat, exact length).
 *
 * Measured with:
 *   SEGSCORE=1 bash tools/try_match.sh \
 *       notes/nearmiss/func_801A02A0_101of105_LCS.c func_801A02A0 '-O2 -G0'
 *
 * The instruction MULTISET is right and the length is exact.  The whole
 * residual is the schedule of ONE basic block, 0x801A0350..0x801A038C: the
 * ROM emits
 *
 *     swc1 $f0,0x18($s1)        ; store of unk18 + a
 *     lui/lb  D_801E7531
 *     bne  $v1,$v0,.L801A0390
 *      addiu $v0,0x96           ; delay slot
 *     <double load, cvt.d.s, c.lt.d>
 *     bc1fl .L801A0394
 *      sb   $v0,0x2F($s1)       ; ANNULLED copy of the merge block's store
 *
 * while this candidate puts the "swc1 0x18" in the bne delay slot, leaves the
 * bc1f un-annulled, and schedules the "addiu $v0,0x96" last in the block
 * instead of first.  Both are the same logical structure -- the unk2F store
 * runs on every path either way -- and both are 105 instructions.  What
 * decides it is whether sched1 puts the 0x96 materialisation at the head of
 * the post-branch block, because that is what leaves reorg the store to annul.
 *
 * EXCLUDED, all 105 or 106 instructions and none better than 89:
 *   - "D_801E7531 == 0xD && p->unk18 < K" collapsed into one && (89/105)
 *   - a temp for the sum, with the compare reading the temp (89/105)
 *   - "p->unk2F = 0x96" moved above the add (106 insn, 43/105)
 *   - "p->unk2F = 0x96" moved between the add and the if (106 insn, 43/105)
 *
 * NEXT STEP: read .sched for this block and compare the ready-list order
 * against the ROM, rather than trying more statement placements -- four have
 * been tried and the block is immune to all of them.
 *
 * WHAT IS ALREADY SETTLED, and is the valuable part of this file:
 *
 *   p->unk8A = p->unk2F / (f32)n;
 *
 * The ROM's `c.le.s` against 2147483648.0f, `trunc.w.s`, and
 * `or $v1,$v1,0x80000000` are NOT a source comparison and a flag OR -- they
 * are gcc's fixuns_truncsfsi2 expansion, i.e. a float-to-UNSIGNED conversion.
 * Reading them literally would invent a comparison against 2^31 and a bit set
 * that the original never wrote.  The field being unsigned is the whole
 * content of those five instructions.
 *
 * n/2 is a signed divide (srl 31 / addu / sra 1), so n is signed.
 */
#include "common.h"

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

typedef struct Unk90 {
    /* 0x00 */ u8   pad00[0x18];
    /* 0x18 */ f32  unk18;
    /* 0x1C */ u8   pad1C[0x4];
    /* 0x20 */ Vec3 unk20;
    /* 0x2C */ u8   pad2C[0x3];
    /* 0x2F */ u8   unk2F;
    /* 0x30 */ u8   unk30;
    /* 0x31 */ u8   pad31[0x3];
    /* 0x34 */ f32  unk34;
    /* 0x38 */ s32  unk38;
    /* 0x3C */ u8   pad3C[0x4E];
    /* 0x8A */ u8   unk8A;
    /* 0x8B */ u8   pad8B[0x5];
} Unk90;

typedef struct Unk300 {
    /* 0x000 */ u8 pad000[0x300];
} Unk300;

extern char D_8010AC20[];
extern f64  D_8010AC2C;
extern f32  D_8010AC34;
extern s8   D_801E7531;
extern void *D_80297910;
extern Vec3 D_801ED3E0;

extern void *func_8013FCDC(s32 size, s32 arg1, void *name);
extern s32   func_801A6844(Unk90 *p, Unk300 *o, s32 arg2, f32 arg3, f32 arg4,
                           void *arg5, s32 arg6, s32 arg7);
extern void  func_801A69F8(Unk90 *p);

void func_801A02A0(Unk300 *o, s32 n, f32 a, f32 b) {
    Unk90 *p;

    p = func_8013FCDC(sizeof(Unk90), 1, D_8010AC20);
    if (func_801A6844(p, o, 0, n / 2 + 1, n, D_80297910, 6, 0x800) != 0) {
        p->unk18 = p->unk18 + a;
        if (D_801E7531 == 0xD) {
            if (p->unk18 < D_8010AC2C) {
                p->unk18 = D_8010AC34;
            }
        }
        p->unk2F = 0x96;
        p->unk38 = 0;
        p->unk30 = 0;
        p->unk8A = p->unk2F / (f32)n;
        p->unk20 = D_801ED3E0;
        p->unk34 = b;
        func_801A69F8(p);
    }
}
