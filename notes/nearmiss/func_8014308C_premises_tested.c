/* func_8014308C (src/code_801425D0.c, 0x8014308C, 72 instructions): for every
 * actor of kind 0x3C in the D_8026A148 list, (re)allocate its "statMtx" and
 * bake translate * rotate * scale into it; for every other actor clear the
 * pointer.
 *
 * STATE: not landed. The earlier 71/72 candidate was never saved; this file
 * records the two bodies rebuilt this session and what the dumps showed,
 * because the old verdict ("beql unreachable from C") does not survive them.
 *
 * WHAT THE OLD VERDICT SAID.  HANDOFF "Closed questions": the ROM has `beql`
 * at 0x801430D0 where cc1 emits `beqz`, "proven unreachable from C ... the
 * slot register is reset by the jal's own delay slot, so cc1 proves annulling
 * unnecessary".
 *
 * WHAT WAS TESTED, AND THE RESULT.
 *
 * 1. `beql` IS reachable from C, with this compiler. Body B below (the kind
 *    test written `if (p->unk20 != 0x3C) { p->unk1C = 0; continue; }` ahead of
 *    the work) compiles the second test to exactly the ROM's
 *        beql  $v0,$zero,L / li $a0,0x40 / jal func_80141720 / addiu $a0,$s0,0x1C / li $a0,0x40 / L:
 *    Body A (if/else, work first) gives `beqz` there. The only difference
 *    between the two at reorg time is what stands in front of the block that
 *    holds the test: in B the block is entered over `j <continue>` + BARRIER,
 *    in A it is the fall-through of the kind test. reorg.c's
 *    mark_target_live_regs starts from find_basic_block(), which walks back
 *    to the previous BARRIER; with none it starts at the function's first
 *    insn and finds $a0 dead, with one directly in front it does not, and
 *    `li $a0,0x40` must then be annulled. So the premise "what is live at
 *    that branch is fixed by the jal's delay slot" is wrong: it depends on
 *    whether a BARRIER precedes the block, i.e. on how the source reaches it.
 *
 * 2. Body B does not yet give the ROM's FIRST branch. The ROM has
 *        bnel $v0,$s3,<continue> / sw $zero,0x1C($s0)
 *    and B has `beq $v0,$s4,body / nop / j <continue> / sw $zero,0x1C($s0)`
 *    (75 instructions). relax_delay_slots would fold that pair into the
 *    ROM's bnel, but only when mostly_true_jump() predicts the branch taken,
 *    and an EQ test predicts not-taken (reorg.c:1405). Read against
 *    mostly_true_jump the three ways out are a NOTE_INSN_LOOP_BEG directly in
 *    front of the body's label, a fall-through that runs into a return, or a
 *    test that is not EQ. None was found in a natural shape (switch with the
 *    default first, else-first if/else, `continue` and an inline helper with
 *    an early return all give B's layout).
 *
 * 3. loop.c says the ROM's loop was BIGGER at loop time than either body.
 *    The ROM re-materialises &D_8026A148 at the loop bottom (0x8014317C)
 *    while 0x3C and the two matrix addresses sit in $s3/$s2/$s1. Both bodies
 *    hoist the address too (an extra callee-saved register, 73 insns).
 *    x.i.loop: "Loop from 13 to 158: 52 real insns", and the address is
 *    "(life 1), move-insn savings 1  moved". The rule is
 *    threshold * savings * lifetime >= insn_count with threshold = 61 for a
 *    loop with calls (measured: padding the body with calls, a life-1
 *    movable moves at 61 insns and not at 62). So in the original the loop
 *    had at least 62 RTL insns at loop time -- ten more than this body
 *    produces -- and its 0x3C had savings * lifetime >= 2 (it is hoisted, the
 *    address is not), or was never a loop.c movable (a local assigned before
 *    the loop). Nothing in the final code shows those insns, so they are
 *    insns later passes delete (copies, dead computations) or combine.
 *
 * 4. One more word differs in both bodies and it is a lead, not noise. The
 *    ROM stores the allocation result BEFORE loading guTranslateF's three
 *    arguments (`sw $v0,0x1C($s0)` at 0x801430F4, then `lw $a1/$a2/$a3`, with
 *    `addu $a0,$s2,$zero` in the jal's slot). Both bodies leave the store
 *    last, in the slot. x.i.sched: the store and `a0 = &m2` are ready
 *    together at T-26 and "insn 46 has a greater potential hazard", so the
 *    store is taken first, i.e. emitted last; it would be emitted first only
 *    if the three loads DEPENDED on it, and sched.c drops that dependence
 *    exactly when store and loads are (same base register + different
 *    constants). So in the original the store did not go through the
 *    pseudo the loads use. Tried and excluded: an inline helper for the
 *    free-and-allocate pair (cse1 carries the parameter's equivalence across
 *    the skipped call block, the store comes out through `p` again), and
 *    Vec3f-by-value prototypes for the two gu calls (identical code).
 *
 * So the function is four source facts short, not one compiler bit: the
 * shape that puts a BARRIER in front of the work block, the shape that still
 * lets the kind test come out `bnel`, whatever made the loop ten insns
 * longer, and the second pointer the result is stored through. Next attempt: start from the loop size (item 3), which is the one
 * with a number attached.
 *
 * Scores (bash tools/try_match.sh <file> func_8014308C '-O2 -G0'; each body
 * alone in the file): A 73 insns, 61/72 LCS; B 75 insns, 62/72 LCS.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* ---- body A: if/else, work first: `bnel` first, `beqz` second ---- */
extern void func_801C61A0(f32 *m, f32 x, f32 y, f32 z);
extern void func_801C5F20(f32 *m, f32 x, f32 y, f32 z);
extern void func_801484F0(Quat *q, f32 *m);
extern void func_80149940(void);
extern void guMtxF2L(f32 *mf, void *m);
extern f32 D_80284D74[];

void func_8014308C(void) {
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    ActorList *l;
    Actor *p;

    l = &D_8026A148;
    for (p = l->sentinel.unk00; p != &D_8026A148.sentinel; p = p->unk00) {
        if (p->unk20 == 0x3C) {
            if (p->unkC8 != NULL) {
                func_80141720(&p->unk1C);
            }
            p->unk1C = func_8013FCDC(0x40, 1, "statMtx");
            func_801C61A0(m2, p->unk34.x, p->unk34.y, p->unk34.z);
            func_80149834(m2);
            func_801484F0(&p->unk9C, m0);
            func_80149834(m0);
            func_801C5F20(m1, p->unkBC.x, p->unkBC.y, p->unkBC.z);
            func_80149834(m1);
            func_80149940();
            guMtxF2L(D_80284D74, p->unk1C);
            func_801498CC();
            func_801498CC();
            func_801498CC();
        } else {
            p->unk1C = 0;
        }
    }
}

/* ---- body B: clear-and-continue first: `beq`/`j` first, `beql` second.
 * Rename to func_8014308C (and drop body A) to score it. ---- */
void func_8014308C_B(void) {
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    ActorList *l;
    Actor *p;

    l = &D_8026A148;
    for (p = l->sentinel.unk00; p != &D_8026A148.sentinel; p = p->unk00) {
        if (p->unk20 != 0x3C) {
            p->unk1C = 0;
            continue;
        }
        if (p->unkC8 != NULL) {
            func_80141720(&p->unk1C);
        }
        p->unk1C = func_8013FCDC(0x40, 1, "statMtx");
        func_801C61A0(m2, p->unk34.x, p->unk34.y, p->unk34.z);
        func_80149834(m2);
        func_801484F0(&p->unk9C, m0);
        func_80149834(m0);
        func_801C5F20(m1, p->unkBC.x, p->unkBC.y, p->unkBC.z);
        func_80149834(m1);
        func_80149940();
        guMtxF2L(D_80284D74, p->unk1C);
        func_801498CC();
        func_801498CC();
        func_801498CC();
    }
}
