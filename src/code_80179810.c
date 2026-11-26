#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Object 0x80179810-0x8017F200, rodata run 31 (pair 0x80108780), 23
 * functions.  -O2, measured: no `addu $fp,$sp,$zero` in the object.
 *
 * Lower seam: FILL at 0x80179808, "24360000 00000000" after func_80179524's
 * jr $ra (0x80179800) and its delay slot.  tools/find_boundaries.py does NOT
 * propose this boundary: 0x24360000 decodes as `addiu $s6,$at,0`, so its
 * is_code() accepts the word and rule 2 discards the fill with it -- the same
 * bug notes/BOUNDARY_CANDIDATES.md records for 0x8019A990 in main1f.  What
 * condemns it as code: splat labels the pair func_80179808 and there is no
 * 0x03E00008 in it; it is the target of no j, jal or branch anywhere in the
 * ROM and no ROM word equals its address, so nothing can reach it; and $at is
 * the assembler's own temporary, never a source in compiled code.
 *
 * Upper seam: 0x8017F200, where code_8017F25C begins.  That seam emits no
 * fill at all and is proved by the optimisation level instead -- see
 * glover.yaml and notes/MAIN1D_CARVE.md.
 */

/* A second circular doubly-linked registry with an embedded sentinel, with
 * prev at +0x00 and next at +0x04 as in src/code_801B7B40.c's NodeP.  This
 * list's node carries its id at +0x6C rather than +0x4A, so it is a distinct
 * node type. */
typedef struct NodeS {
    /* 0x00 */ struct NodeS *prev;
    /* 0x04 */ struct NodeS *next;
    /* 0x08 */ u8  unk08[0x64];
    /* 0x6C */ s16 id;
    /* 0x6E */ u8  unk6E[2];
} NodeS;

/* Here the count sits BEFORE the sentinel, which is one of the placements
 * notes/MAIN1F_CARVE.md lists for this idiom.  It has to be a member of the
 * same object as the sentinel: that is what makes the sentinel's address a
 * related value of the count's, and so what produces the ROM's single
 * `addiu $v1,$v0,4` in func_80179EAC rather than a second lui/addiu pair.
 * Nothing in the ROM references 0x802904DC..0x80290544, so no other
 * declaration competes for the sentinel's body. */
typedef struct ListS {
    /* 0x00 */ s32   count;
    /* 0x04 */ NodeS sentinel;
} ListS;

extern ListS D_802904D0;

/* --- the game "Obj" (the a0 these per-object update helpers all take) and the
 * types hung off it.  Fields are named by hex offset; only those an already
 * decompiled function below actually touches are spelled out, the rest is
 * explicit padding so the offsets are self-checking. ------------------------ */
typedef struct Vec3f { f32 x; f32 y; f32 z; } Vec3f;

/* An axis-aligned box (min corner + extents), the shape func_80148F10 reads. */
typedef struct { Vec3f pos; Vec3f size; } Box;

/* A node of the collision registry rooted at the sentinel D_80299250: a
 * circular doubly-linked list (prev at +0x00, next at +0x04, same layout as the
 * registries in MAIN1D_CARVE.md) whose node carries a Box at +0x0C. */
typedef struct ColNode {
    /* 0x00 */ struct ColNode *prev;
    /* 0x04 */ struct ColNode *next;
    /* 0x08 */ u8 pad08[0x4];
    /* 0x0C */ Box box;
} ColNode;

/* The per-axis "driver" hung off Obj+0x30: two f32[3] corner vectors, a frame
 * count and a signed phase counter. */
typedef struct Drv {
    /* 0x00 */ f32 a[3];
    /* 0x0C */ f32 b[3];
    /* 0x18 */ s16 count;
    /* 0x1A */ s16 cc;
    /* 0x1C */ s16 unk1C;
} Drv;

typedef struct Obj {
    /* 0x000 */ u8    pad000[0x1C];
    /* 0x01C */ f32   unk1C;
    /* 0x020 */ u8    pad020[0x10];
    /* 0x030 */ Drv  *drv;
    /* 0x034 */ u8    pad034[0x4C];
    /* 0x080 */ Vec3f unk80;
    /* 0x08C */ u8    pad08C[0x28];
    /* 0x0B4 */ Vec3f unkB4;
    /* 0x0C0 */ u8    pad0C0[0x18];
    /* 0x0D8 */ f32   unkD8;
    /* 0x0DC */ f32   unkDC;
    /* 0x0E0 */ f32   unkE0;
    /* 0x0E4 */ u8    pad0E4[0x10];
    /* 0x0F4 */ f32   unkF4;
    /* 0x0F8 */ u8    pad0F8[0x44];
    /* 0x13C */ f32   vals[3];
} Obj;

extern ColNode D_80299250;    /* collision-registry sentinel */
extern f32 D_801ED680;        /* 1.2f, in main .data */
extern f64 D_801087C0;        /* 0.0001 double, this TU's rodata pool (run 31) */
f32 sqrtf(f32 x);
s32 func_80148F10(Box *b, Vec3f *p);
extern void func_801B4078(ColNode *n, Vec3f *v, s32 c);

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_80179810.s")

/* `prev = next = &sentinel` and not the other way round: the chain evaluates
 * `next` first, which is the ROM's store order (+0x08 before +0x04). */
void func_80179EAC(void) {
    D_802904D0.count = 0;
    D_802904D0.sentinel.prev = D_802904D0.sentinel.next = &D_802904D0.sentinel;
}

/* Insert at the head.  `&sentinel` is reached as `&count + 4` -- the single
 * `addiu $v1,$v1,4` after the count store -- which is the related-value
 * evidence that the count and the sentinel are one object. */
void func_80179ECC(NodeS *n) {
    if (n->prev == NULL) {
        D_802904D0.count++;
        n->prev = &D_802904D0.sentinel;
        n->next = D_802904D0.sentinel.next;
        D_802904D0.sentinel.next->prev = n;
        D_802904D0.sentinel.next = n;
    }
}

/* The test reuses the loaded `n->prev` as the value stored one instruction
 * later, which is why the guard is on prev rather than on next. */
void func_80179F1C(NodeS *n) {
    if (n->prev != NULL) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        n->prev = NULL;
        D_802904D0.count--;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_80179F5C.s")

/* Advance the per-axis driver (Obj+0x30) one tick and, when a channel lands on
 * one of its two corner values within 0.0001, snap it there.
 *
 * WHY THIS SPELLING:
 * - D_801087C0 (the 0.0001 double) is this TU's own cc1 rodata-pool constant; it
 *   is referenced as an extern here because run 31's .rodata is not carved as
 *   C-owned, so writing the literal would pool a duplicate and shift the ROM.
 *   It is loop-invariant, so loop.c hoists its one load into $f6/$f7 as the ROM
 *   does.
 * - The |x| test is the ternary `x > 0.0f ? x : -x` (the project's ABS idiom):
 *   with x a single-assignment local dead after the test, cc1 emits the in-place
 *   branch-likely `c.lt.s $f8,$x ; bc1fl ; neg.s` rather than the copy form.
 * - The interpolation step `(b[i]-a[i])/count` is written out IN BOTH the + and
 *   - arms: the ROM recomputes the divide in each arm (cross-jumped to a shared
 *   tail), which a single hoisted temp would not reproduce.
 * - `arg->unk30->...` is respelled at each reference rather than cached in a
 *   local: the `if (cc==1)` branch splits the cse extended-basic-block, so the
 *   driver pointer is reloaded once per EBB (once for the step, once for the
 *   snap) exactly as the ROM does.
 * Scored 98/98 FULL MATCH. */
void func_8017A38C(Obj *arg) {
    s32 i;
    s32 nsnap;
    f32 vb;
    f32 va;

    if (arg->drv == NULL) {
        return;
    }
    if (arg->drv->count == 0) {
        return;
    }
    nsnap = 0;
    if (arg->drv->cc >= 2) {
        arg->drv->cc = arg->drv->cc - 1;
    } else if (arg->drv->cc < -1) {
        arg->drv->cc = arg->drv->cc + 1;
    } else if (arg->drv->cc != 0) {
        for (i = 0; i < 3; i++) {
            if (arg->drv->cc == 1) {
                arg->vals[i] += (arg->drv->b[i] - arg->drv->a[i]) / (f32)arg->drv->count;
            } else {
                arg->vals[i] -= (arg->drv->b[i] - arg->drv->a[i]) / (f32)arg->drv->count;
            }
            vb = arg->vals[i] - arg->drv->b[i];
            if ((f64)(vb > 0.0f ? vb : -vb) <= D_801087C0) {
                nsnap++;
                arg->vals[i] = arg->drv->b[i];
            } else {
                va = arg->vals[i] - arg->drv->a[i];
                if ((f64)(va > 0.0f ? va : -va) <= D_801087C0) {
                    nsnap++;
                    arg->vals[i] = arg->drv->a[i];
                }
            }
        }
    }
    if (nsnap == 3) {
        arg->drv->cc = -arg->drv->cc * (arg->drv->unk1C + 1);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017A514.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017A6B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017AE0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017B178.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017B780.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017BDD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017C17C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017CF00.s")

/* Walk the collision registry (D_80299250); for every node whose box contains
 * the object's test point (func_80148F10), nudge the object out and clamp its
 * velocity vector (Obj+0xD8..0xE0) to the maximum speed at Obj+0x1C.
 *
 * WHY THIS SPELLING:
 * - D_801ED680 is 1.2f in main .data, referenced extern.
 * - sqrtf is a cc1 builtin: the call expands to an inline `sqrt.s` plus a
 *   NaN-path `jal sqrtf` (aliased to 0x801C4030 in hardcoded_syms.txt).
 * - The clamp stores len into unkF4 unconditionally, then inside the clamp
 *   divides unk1C by unkF4 three times (once reusing the live `len` register,
 *   twice reloaded): cc1-sn0001 at -O2 does not CSE the float divide, so the
 *   three `unk1C / unkF4` expressions each emit their own `div.s`, matching the
 *   ROM. */
void func_8017D0FC(Obj *a0) {
    ColNode *p;
    f32 len;

    for (p = D_80299250.prev; p != &D_80299250; p = p->prev) {
        if (func_80148F10(&p->box, &a0->unkB4)) {
            a0->unkDC -= D_801ED680;
            func_801B4078(p, &a0->unk80, 0);
            len = sqrtf(a0->unkD8 * a0->unkD8 + a0->unkDC * a0->unkDC + a0->unkE0 * a0->unkE0);
            a0->unkF4 = len;
            if (a0->unk1C < len) {
                a0->unkD8 = a0->unkD8 * (a0->unk1C / a0->unkF4);
                a0->unkDC = a0->unkDC * (a0->unk1C / a0->unkF4);
                a0->unkE0 = a0->unkE0 * (a0->unk1C / a0->unkF4);
                a0->unkF4 = a0->unk1C;
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017D21C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017D558.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017D7B8.s")

/* The key is s32 while the field is s16.  That is required, not cosmetic: an
 * s16 key would need narrowing, and the resulting sll/sra pair lands in the
 * loop-guard branch's delay slot, which stops reorg annulling the guard into
 * the ROM's `beql`.  The same mechanism is recorded in
 * notes/MAIN1F_CARVE.md. */
NodeS *func_8017DBA0(s32 id) {
    NodeS *p;

    for (p = D_802904D0.sentinel.prev; p != &D_802904D0.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* The same search, resumed from a caller-supplied node instead of from the
 * sentinel; it still terminates on the sentinel, so both walk one list. */
NodeS *func_8017DBD8(NodeS *n, s32 id) {
    NodeS *p;

    for (p = n->prev; p != &D_802904D0.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017DC10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017E324.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/func_8017E49C.s")
