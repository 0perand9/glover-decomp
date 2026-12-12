/* func_80191284 (src/code_80191120.c) -- LANDED 134/134 (2026-12-10).
 *
 * RESOLUTION.  The source was func_80191120 reusing its parameter for the
 * copy: `MdlNode *src = node; node = func_8013FCDC(...); *node = *src; ...
 * return node;`, with func_80191284 the plain call below.  Out of line that
 * is byte-identical to the `dst` local all five rounds assumed.  Inlined,
 * the parameter's pseudo is SET again by the allocation, and that, not a
 * block boundary, is what keeps the chain.  From the -da dumps of the
 * landed build (pseudo numbers from that build):
 *     .rtl   84 = mem[unkC8+12]   the inline's argument copy
 *            85 = 84              the parameter `node` (user variable)
 *            87 = 85              `src = node`
 *            call; 85 = $v0       `node = func_8013FCDC(...)`
 *            90 = 87; 91 = 90+64  the block move's source and end
 *     .cse   cse swaps the first two (85 = mem; 84 = 85).  `85 = $v0`
 *            takes 85 out of the equivalence class (delete_reg_equiv), so
 *            the class's first falls back to 84; `90 = 87` becomes
 *            `90 = 84`, 84's last use; 90 outlives it and is made first,
 *            so `91 = 90 + 64` is left alone.  cse2 the same.
 *     .lreg  optimize_reg_copy_1 on `87 = 84` rewrites `90 = 84` to
 *            `90 = 87`: 85 = $s2, 84 = $v1, 87 = $s3, 90 = $a2.
 * That is the fifth round's `R1 = X; R2 = R1; A = R1; final = A + 64`
 * exactly, with R1 = 84 and R2 = 87; it needed a value leaving the class,
 * not a label.  (A), the order of the mesh load and the constant loads
 * ahead of the allocation, came right with it and was not analysed further.
 * Everything below is the record of the rounds that assumed the `dst` local.
 *
 * NOT LANDED (historical).  132 instructions built
 * against the ROM's 134; 124/134 on an opcode+register LCS (rcmp.py LCS=1),
 * 20/134 positionally because of the two missing words.  Never linked.
 *
 * WHAT IT DOES.  Called when an enemy of a type that is already on the level
 * is spawned (D_802996A8[idx] counts instances per type): it gives the new
 * enemy a private copy of the 0x1C-byte "ActSkel" record ("UniqObjC") and a
 * deep copy of the mesh tree hanging off its +0xC, reports "Found duplicate
 * enemy %s", and counts the instance.  The mesh copy is func_80191120's body,
 * open-coded: same allocation tags ("UniqAct", "UniqSpr"), same loop, and
 * the two recursive calls go to func_80191120 out of line.
 *
 * WHAT THIS BODY NEEDS AROUND IT (none of it is on the branch; the patch
 * against 758c40d is the diff of these four things plus the body):
 *   - `__inline` on func_80191120, without `static` (the ROM has it out of
 *     line and open-coded here, as func_80193B14 is in func_80193FC8);
 *   - func_80191120's two tags as literals "UniqAct" / "UniqSpr" instead of
 *     the externs D_80109D04 / D_80109D0C.  Until func_80191284 is C those
 *     strings come out of ITS migrated .s (function_owner entries in
 *     linker_scripts/symbol_addrs.txt), so the literals cannot land first;
 *   - ActSkel at its full 0x1C: `u8 pad10[8]; s32 unk18;` behind unk0C
 *     (src/code_801425D0.c's layout; the alloc size and the seven-word copy
 *     are the ROM's);
 *   - the `extern void func_80191284(...)` line under "Still assembly" goes.
 *
 * THE REMAINING DIFF, all of it in two places.
 *
 * (A) A BASIC-BLOCK BOUNDARY the ROM has and this body does not, between the
 * skeleton copy and the mesh copy.  ROM:
 *
 *     801912BC  addiu $a0,$zero,0x1C
 *     801912C0  lw    $s0,0xC8($s4)        `old`, AHEAD of the string address
 *     801912C4  lui/addiu $a2, "UniqObjC"
 *     801912CC  jal   func_8013FCDC
 *     801912D4  sw    $v0,0xC8($s4)
 *     801912D8  ... seven words copied through $v1,$a0,$a1,$a2 ...
 *     80191310  lw    $v0,0xC8($s4)
 *     80191314  addiu $a0,$zero,0x40       <- mid-block in the ROM
 *     80191318  lw    $s2,0xC($v0)
 *     8019131C  lui/addiu $a2, "UniqAct"
 *     80191324  jal   func_8013FCDC
 *
 * Built from this body, `addiu $a0,$zero,0x40` is the FIRST instruction after
 * the first jal's delay slot (sched1 sinks a unit-less constant load to the
 * head of its block), which takes $a0 away from the seven-word copy (it uses
 * $v1,$a1,$a2,$a3), and `lw $s0` comes after the string address.  With any
 * block boundary ahead of 0x80191310 all three come right; see the probe.
 *
 * (B) THE MESH POINTER GOES THROUGH THREE REGISTERS.  ROM, after the second
 * allocation:
 *
 *     80191318  lw    $s2,0xC($v0)         X: loaded before the jal
 *     8019132C  addu  $v1,$s2,$zero        T = X
 *     80191330  addu  $s3,$v1,$zero        S = T   (the copy's `src`)
 *     80191334  addu  $s2,$v0,$zero        the new node, in X's register
 *     80191338  addu  $a3,$s2,$zero
 *     8019133C  addu  $a2,$s3,$zero
 *     80191340  addiu $t0,$a2,0x40         out of line this is `$s3,0x40`
 *
 * This body loads straight into $s3 and has neither copy (the two missing
 * words).  What the three registers say, read against gcc 2.7.2.3:
 *   - X is not block-local (local-alloc would have tied it to T), T is
 *     (it gets a call-clobbered register and dies in the next instruction),
 *     S is the long-lived source pointer.
 *   - integrate.c's expand_inline_function makes exactly two copies of an
 *     argument: one into a fresh register when the formal is assigned in the
 *     callee or the argument overlaps the call's target, and one into the
 *     formal's own pseudo when the first is not a user variable.  So
 *     X -> T -> S is what `n = f(n)` LOOKS like at expand time.
 *   - cse nevertheless folds that chain in every spelling built (it rewrites
 *     `S = T` to `S = X` and T's set dies), and it also rewrites the block
 *     move's `final = src_reg + 0x40` to use S.  In the ROM neither happened:
 *     T survives and the end pointer is formed from $a2.  cse.c's
 *     make_regs_eqv only keeps a later register as the class's canonical one
 *     when it outlives the earlier one beyond the block, so in the ROM's RTL
 *     S was not referenced after the 0x40-byte copy loop began, or the copies
 *     sat in different cse blocks.  Neither is true of func_80191120's body
 *     as it is written in src/, which is byte-exact out of line (80/80).
 *
 * So the open question is what the original was that is func_80191120 out of
 * line and this here.  Not found.
 *
 * ALTERNATIVES BUILT (scratch names; all with the body below unless said,
 * func_80191120 still 80/80 except where noted).  LCS / built words:
 *   plain call, as below                                        124 / 132
 *   `n = o->unkC8->unk0C; ...->unk0C = func_80191120(n);`       124 / 132
 *   `n = ...; n = func_80191120(n); ...->unk0C = n;`            124 / 133
 *       (X in $s0 and one copy `$s3 = $s0`; cse folded T)
 *   `n = func_80191120(o->unkC8->unk0C); ...->unk0C = n;`       124 / 132
 *   `...->unk0C = n = func_80191120(n);`                        112 / 132
 *   static __inline body `copyMeshNode` + func_80191120 as a
 *     wrapper (the shape func_8019149C has), called here        124 / 132
 *   the same, with `n = copyMeshNode(n)`                        124 / 133
 *   body-local `MeshNode *s = src;` used for the copy and count 124 / 132
 *   `src = dst; return src;` in the callee     112 / 132, callee 63/80
 *   two-parameter helper `copyInto(dst, src)` taking the
 *     allocation as an argument, either parameter order,
 *     MEM or variable argument                          114..124 / 132-133
 *
 * SECOND ROUND (the inlined-helper idea), all measured the same way:
 *   No out-of-line copy of either half exists.  The only `jal func_8013FCDC`
 *   with 0x1C in $a0 in the game's .text is this function's; "UniqObjC" has
 *   one reference; the 0x40 / 0x18 allocations with these tags are this
 *   function's and func_80191120's.  So any helper below would be an
 *   invented function, and none reproduces the ROM anyway:
 *     static __inline void dupMesh(UnkC8 *s) { s->unk0C = f(s->unk0C); }   111 / 131
 *     static __inline MeshNode *dupMesh(MeshNode *n) { return f(n); }      124 / 132
 *     static __inline void dupMesh(MeshNode **pp) { *pp = f(*pp); }        110 / 132
 *     static __inline void dupSkel(Unk300 *o) { the three statements }     124 / 132
 *     the same helper holding the mesh call as well                        124 / 132
 *     static __inline UnkC8 *dupSkel(UnkC8 *old), `o->unkC8 = dupSkel()`   105 / 131
 *     the same, with the mesh call inside it                               109 / 133
 *   An inline expansion leaves no scheduling barrier: its body is bracketed
 *   by NOTE_INSN_BLOCK_BEG/END, which sched.c ignores.  What sched.c does
 *   treat as a barrier, besides a label, is NOTE_INSN_LOOP_BEG / LOOP_END
 *   (sched_analyze makes the next insn depend on everything), and
 *   local-alloc's optimize_reg_copy_1 stops at the same notes.  So (A) says
 *   a LOOP note or a label stood ahead of 0x80191310 when sched1 ran.
 *
 *   On (B): the chain as the ROM has it is what local-alloc's
 *   optimize_reg_copy_1 leaves when each of X, T and S is copied onward and
 *   then dies inside the block -- it rewrites the later uses of a copy's
 *   source to the destination and moves the death up, which is also what
 *   turns `final = S + 0x40` into `final = A + 0x40`.  In every spelling
 *   built, cse has already folded the chain to one copy before local-alloc
 *   sees it (the .cse dump shows `S = n`, `A = n`, `final = n + 64`), so the
 *   cascade has nothing to work on.  Whatever the original was, T was still
 *   referenced after cse.
 *
 * PROBE, NOT ADMISSIBLE SOURCE.  Wrapping the mesh-copy statement, or the
 * three skeleton statements, in `do { ... } while (0)` gives 130/134 (132
 * built): everything in (A) comes right and only (B) is left.  It is recorded
 * because it isolates the mechanism -- the loop notes end the cse block and,
 * with the label gone, sched1 still sees two blocks -- and for no other
 * reason.  A `do {} while (0)` with nothing to justify it is a construct that
 * steers the optimiser; it must not be landed.  Inside func_80191120 the same
 * wrapper breaks the out-of-line copy (72/80).  The probe was also combined
 * with each call spelling above (`n = f(n)` inside it, outside it, with the
 * load ahead of it): 130 every time but one (122), and never the three
 * registers.
 *
 * THIRD ROUND: the wrapper as a MACRO.  A multi-statement macro written
 * `do { ... } while (0)` is ordinary C and leaves exactly the loop notes the
 * probe does, so the question put was whether one of the two copies was such
 * a macro, and whether the three registers of (B) are its parameter.  Built
 * against the file as it stands at 9ef7941, func_80191120 `__inline` with its
 * literals; LCS / built words, and func_80191120 out of line where it is not
 * 80/80:
 *   the mesh half, the call inside the macro
 *     DUP_MESH(n)    do { (n) = f(n); } while (0)
 *       on o->unkC8->unk0C                                      130 / 132
 *       on a local loaded ahead of it and stored behind it      130 / 133
 *     DUP_MESH(n)    do { MeshNode *t_ = (n); (n) = f(t_); } while (0)
 *       on the member / on the local                130 / 132, 130 / 133
 *     DUP_MESH(n)    do { MeshNode *t_ = (n); t_ = f(t_); (n) = t_; } while (0)
 *       on the member / on the local                130 / 133, 130 / 133
 *     DUP_MESH(d, s) do { (d) = f(s); } while (0), s a local    130 / 132
 *     DUP_MESH(d, s) do { MeshNode *t_ = (s); (d) = f(t_); } while (0)
 *       s a local / s the member                    130 / 132, 130 / 132
 *   the skeleton half
 *     DUP_SKEL(p)    do { UnkC8 *old_ = (p); (p) = alloc; *(p) = *old_; } while (0)
 *       with the plain call                                     130 / 132
 *       with `n = ...; n = f(n); ... = n;`                      130 / 133
 *       with `n = ...; ... = f(n);`                             130 / 132
 *     DUP_SKEL(d, s) do { (d) = alloc; *(d) = *(s); } while (0) 129 / 132
 *     COPY(d, s)     do { *(d) = *(s); } while (0) on the
 *       seven-word copy alone                                   130 / 132
 *   both halves as macros (three pairings)              130 / 132 or 133
 *   the mesh copy ITSELF as a macro, func_80191120 not inline
 *     DUP_NODE(dst, src) do { the whole body, recursion by call } while (0),
 *       with or without a local for `src`, on the member or
 *       on a local                              117..130 / 132 or 133
 *     and func_80191120 written as that macro and a return:
 *       it is 72/80 out of line (75 LCS)
 *   COPY(d, s) inside func_80191120, on the node copy, the
 *     sprite copy or both (func_80191120 stays 80/80)
 *       node, or node and sprite                        112 / 132
 *       sprite                                          124 / 132
 *       with COPY on the skeleton as well               118 or 130 / 132
 * No macro form is byte-exact.  Every one that puts loop notes between the
 * seven-word copy and the mesh load settles (A) and stops at 130, as the bare
 * probe does; none produces the copy through $v1.  The forms that read the
 * pointer into a macro local leave ONE copy (133 words; in the build
 * that was read, the third DUP_MESH on a local, it is a load into $v0 and
 * `addu $s3,$v0,$zero` ahead of the call), where the ROM loads $s2 ahead of
 * the call and copies twice behind it.  So (B) is not the macro's parameter.
 * What it still says is in the second round's last paragraph: the copy T
 * was made behind the allocation call (it has a call-clobbered register)
 * and was still referenced after cse.
 *
 * (The body at the foot of this file was brought up to include/structs.h as
 * it now is -- Unk300 is the shared type, so `o->actor.unkC8` -- or it no
 * longer compiled; the code it builds is the same 132 words.  The 124 of
 * the file's name is the opcode-and-register LCS the first rounds used;
 * tools/try_match.sh's SEGSCORE, which compares whole words, says 117/134
 * for the same build.)
 *
 * FOURTH ROUND: -O3, and what cse must have seen.
 *   -O3 (-finline-functions) with the `__inline` keyword deleted builds the
 *   same 132 words as -O2 with it, for the plain call and for
 *   `n = ...; n = f(n); ... = n` (133), and func_80191120 stays 80/80 under
 *   -O3.  So the keyword is not needed if the object is an -O3 one, and -O3
 *   changes nothing about (A) or (B).
 *
 *   Two corrections to the second round, from the .rtl/.cse/.sched/.lreg
 *   dumps of the `n = f(n)` build:
 *   - "T was made behind the call" does not follow.  integrate.c emits the
 *     argument copies ahead of the body (insns 56/58 ahead of the allocation
 *     call) and sched1 moves a register copy across the call (58 sits behind
 *     it in .lreg), so the ROM's position of T and S says nothing about
 *     where they were written.
 *   - the ROM's `addiu $t0,$a2,0x40` is the RTL as mips.c's block_move_loop
 *     emits it (`final = src_reg + 64`); every build has it rewritten to the
 *     long-lived pointer by cse (canon_reg takes the class's first register)
 *     and local-alloc cannot have put it back: optimize_reg_copy_1 on
 *     `src_reg = S` only fires if S dies inside the block, and S is $s3,
 *     read again behind the copy loop (0x80191370, 0x801913DC).
 *   So at cse time the register the block move copied its source address
 *   from was in an equivalence class whose first register had its last
 *   textual reference ahead of the copy loop's `bne` (cse.c make_regs_eqv:
 *   src_reg only becomes the class's first if it outlives it), i.e. cse did
 *   not know, at that insn, that the block move's source and the pointer
 *   `->count` is read through were the same value -- although the ROM's
 *   `addu $a2,$s3` copies from that very pointer.  With (A) that is two
 *   signs of one thing: the mesh copy was not in the same cse block (and not
 *   in the same sched1 block) as what stands ahead of it, and something that
 *   was a label through sched1 is gone from the ROM -- which is what jump2
 *   does to a branch whose arm has emptied (delete_jump takes the test's
 *   computation with it).  No spelling of that has evidence in the ROM, so
 *   none was built into a candidate; the `do {} while (0)` probe remains the
 *   only form that shows the mechanism, and it stops at (B).
 *
 * FIFTH ROUND: what (B) needs from the pass order (gcc-2.7.2.2 source,
 * oldgcc/, toplev.c rest_of_compilation; cse.c make_regs_eqv; local-alloc.c
 * optimize_reg_copy_1).
 *   - (B) cannot come out of cse as `A = S; final = A + 64` with S the
 *     pointer `->count` is read through.  The block move's src_reg A dies in
 *     the copy loop; S is read after it, so S's regno_last_uid is later and
 *     make_regs_eqv keeps S first whatever the block boundaries are; canon_reg
 *     then gives `final = S + 64`.  The only RTL that reaches the ROM is
 *         R1 = X; R2 = R1; ...; A = R1; final = A + 64      (R1 dies at A = R1,
 *                                                         R2 is the count pointer)
 *     followed by local-alloc's optimize_reg_copy_1 on `R2 = R1`, which
 *     rewrites `A = R1` to `A = R2` and moves R1's death up: v1 = s2,
 *     s3 = v1, a2 = s3, t0 = a2 + 0x40.  cse leaves R1 first (so R2 = R1 and
 *     A = R1 survive) only if a block boundary lies between `R2 = R1` and
 *     `A = R1` in BOTH cse passes, and optimize_reg_copy_1 stops at any
 *     CODE_LABEL / jump / LOOP note, so that boundary must be gone before
 *     local-alloc.  After cse2 there is no delete_dead_from_cse, and the
 *     jump pass behind cse2 runs only when cse2 simplified a jump; nothing
 *     else removes a label before jump2.  So: a conditional jump between the
 *     count-pointer copy and the struct copy that cse2 folds and cse1 cannot
 *     (cse1 stops at NOTE_INSN_LOOP_END, cse2 does not).  In the out-of-line
 *     func_80191120 the same source must fold in cse1, which it would if
 *     what decides the test is inside the body -- consistent with the
 *     out-of-line `addiu $t0,$s3,0x40`.  No source shape for that was found;
 *     the body as written has nothing between the allocation and `*dst = *src`
 *     and makes one pseudo both the copy source and the count pointer.
 *   - Mechanism check (scratch, not a candidate): the mesh copy written out
 *     in the caller as `t = n; s = t; if (idx == K) D[0] = 1; else D[1] = 2;
 *     *dst = *t; ...count via s` gives `final = A + 64` (`addu $6,$3` /
 *     `addu $8,$6,64`), confirming the cse half; with the join label still
 *     there at local-alloc, A copies from t ($v1), not s -- the half the label
 *     has to be gone for.  A plain `if` without `else` does not split the cse
 *     block (cse-skip-blocks follows the jump round the arm).
 *   - Also built, all no better (this round's scorer counts opcode+register
 *     LCS slightly differently: the do/while(0) probe reads 129 here, 130 in
 *     the rounds above): `u8 c = D_802996A8[idx]` tested twice (skeleton in
 *     the first `if`, mesh in the second) is folded in cse1, 117, same code as
 *     the plain body; a two-parameter inline `H(dst, src)` with
 *     func_80191120 as `return H(func_8013FCDC(...), src);` (80/80 out of
 *     line), called here with the plain member, `n = H(...)`, a local
 *     argument, or through `MeshNode **pm`, each with no wrapper, the
 *     skeleton wrapped or the mesh wrapped: best 129 (= the probe), never the
 *     two copies.  `if (x) m = n; else m = n;` ahead of the call: the arms
 *     are gone before sched1, no change.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

typedef struct Prim {
    /* 0x00 */ u8   pad00[0x4];
    /* 0x04 */ void *unk04;
    /* 0x08 */ u8   pad08[0x10];
} Prim;

typedef struct MeshNode {
    /* 0x00 */ u8   pad00[0x28];
    /* 0x28 */ s32  count;
    /* 0x2C */ Prim *unk2C[2];
    /* 0x34 */ struct MeshNode *unk34;
    /* 0x38 */ struct MeshNode *unk38;
    /* 0x3C */ u8   pad3C[0x4];
} MeshNode;

typedef struct ActSkel {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ MeshNode *unk0C;
    /* 0x10 */ u8 pad10[0x8];
    /* 0x18 */ s32 unk18;
} UnkC8;

extern u8  D_802996A8[59];
extern u8 *D_801F00A8[];
extern s32 sprintf(void *buf, void *fmt, ...);

__inline MeshNode *func_80191120(MeshNode *src) {
    MeshNode *dst;
    Prim **pp;
    Prim *q;
    s32 i;

    dst = func_8013FCDC(sizeof(MeshNode), 1, "UniqAct");
    *dst = *src;
    if (src->count != 0) {
        for (i = 0; i < src->count; i++) {
            pp = dst->unk2C;
            pp += i;
            q = func_8013FCDC(sizeof(Prim), 1, "UniqSpr");
            *q = **pp;
            *pp = q;
        }
    }
    if (dst->unk34 != NULL) {
        dst->unk34 = func_80191120(dst->unk34);
    }
    if (dst->unk38 != NULL) {
        dst->unk38 = func_80191120(dst->unk38);
    }
    return dst;
}

void func_80191284(Unk300 *o, s32 idx) {
    UnkC8 *old;

    if (D_802996A8[idx] != 0) {
        old = o->actor.unkC8;
        o->actor.unkC8 = func_8013FCDC(sizeof(UnkC8), 1, "UniqObjC");
        *o->actor.unkC8 = *old;
        o->actor.unkC8->unk0C = func_80191120(o->actor.unkC8->unk0C);
        func_80139D70(sprintf(D_8025D578, "Found duplicate enemy %s\n", D_801F00A8[idx]));
    }
    D_802996A8[idx]++;
}
