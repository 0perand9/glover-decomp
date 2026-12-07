/* HISTORICAL. func_80143AFC LANDED 1023/1023 (src/code_801425D0.c). This is
 * the body that landed, with one structural change: the matrix-load command
 * and the two counters behind it are written at the end of BOTH arms of the
 * if/else in front of them (jump2's cross-jumping merges the two copies), not
 * once after it. That is the whole "closed cse deficit" of segments 14/15
 * and the sx/pz swap with it; see the entry in notes/nearmiss/README.md.
 * Everything below is as it was written at 693/1023.
 */

/* SESSION 4 BASE -- func_80143AFC, 693/1023 whole-function, 925/1023
 * segment-aligned (session 3 left 611 / 786).  Per-site block-scoped `Gfx *`
 * locals, i.e. the session-3 "blockscoped" shape, which is the length-correct
 * one; its header note follows below.  Read the SEGMENT table, not the
 * whole-function count: the remaining 13-instruction deficit (segments 14 and
 * 15, the closed cse negative result) shifts every later word, so the
 * aggregate understates everything after segment 13.
 *
 *   nix-shell shell.nix --run "SEGSCORE=1 bash tools/try_match.sh \
 *     notes/nearmiss/func_80143AFC_693of1023.c func_80143AFC '-O2 -G0'"
 *
 * ====================================================================
 * SESSION 4 FINDING 1 -- `abs()`, and why it is worth 63 words.
 * ====================================================================
 * The three interpolation blocks are
 *
 *     dt = m->pos[i0].t - m->pos[i1].t;
 *     frac = (f32)abs(dt);
 *     frac = (t - (f32)m->pos[i1].t) / frac;
 *
 * -- which is *character for character* what the byte-exact sibling
 * func_80145298 already has (src/code_801425D0.c, and that TU already declares
 * `extern int abs(int x);`).  Session 3 spelled it `if (dt < 0) dt = -dt;`
 * and then spent two sessions on the resulting schedule.  Both spellings
 * assemble to `bltzl`/`negu`, which is why the byte pattern looked right and
 * the diff looked like a scheduling problem.  They are not the same thing:
 *
 *   - `if (dt < 0) dt = -dt;` is a REAL jump_insn plus a negsi2 in the RTL.
 *     It TERMINATES THE BASIC BLOCK.  The `bltzl` is reorg afterwards filling
 *     an annulled delay slot from the target.
 *   - `abs(dt)` is gcc's BUILT_IN_ABS -> `abs:SI` -> mips.md's `abssi2`, which
 *     is ONE insn of type "multi" whose template is literally
 *         %(bltzl\t%1,1f\n\tsubu\t%0,%z2,%0\n1:%)
 *     (mips.md line 1526, the dest==src arm, taken because mips_isa >= 2).
 *     No block boundary.
 *
 * Everything session 3 recorded about that region was really this.  With the
 * block split, `t - (f32)m->pos[i1].t` cannot be in the same block as the
 * subtraction, so sched1 could never produce the ROM's
 * `mtc1; cvt; sub.s; subu; bltzl; negu`; hoisting the numerator into the
 * block only moved the split.  With abssi2 the whole body is one block and
 * sched1 reproduces the ROM's order and its interleaving of the two index
 * chains, which also fixes the $a0/$a1 assignment of `(s16)i1` and `m->pos`
 * for free -- with one block there is no longer a local-vs-global split
 * between them.  Segment 0 went 383/457 -> 433/457.
 *
 * The third statement matters separately, and for a reason worth keeping:
 * `frac = (f32)abs(dt);` then `frac = num / frac;` puts the converted
 * denominator in FRAC'S OWN register, which is the ROM's
 *     mtc1 $v0,$f8 ; cvt.s.w $f8,$f8 ; div.s $f8,$f0,$f8
 * (one FP temp, not two).  Folding it into one expression -- `frac = (t -
 * (f32)m->pos[i1].t) / (f32)abs(...)` -- needs a second FP temp and costs 6
 * words per site, 18 in total.  Segment 0: 433/457 -> 451/457.
 *
 * GENERAL LESSON, and the one to carry to other functions: a construct that
 * assembles to a branch is not necessarily a branch in the RTL.  When a
 * schedule diff will not move no matter how the statements are arranged, check
 * whether the ROM's instruction sequence is a single mips.md "multi" template
 * rather than separate insns.  And check the byte-exact siblings in the same
 * TU for the same computation before inventing a spelling: func_80145298 had
 * the answer the whole time.
 *
 * ====================================================================
 * SESSION 4 FINDING 2 -- the Sub[] loop, +52 words.
 * ====================================================================
 *  1. The alpha clamp is a conditional EXPRESSION:
 *         m->sub[k].unk04->unk20 = (sa < 0x100) ? sa : 0xFF;
 *     `expand_assignment` expands the lvalue before the rhs, so the
 *     `lw $a1,0x4($v0)` that computes `part` lands in the block BEFORE the
 *     clamp branch.  That is what lets reorg fill the *next* branch's delay
 *     slot with `sb $v1,0x20($a1)` (ROM 80144838/8014483C) -- the +1
 *     instruction session 3 localised but did not explain.  The if/else
 *     spelling leaves the address in the merge block and gcc emits a `nop`.
 *     Polarity is counter-intuitive: `(sa < 0x100) ? sa : 0xFF` is right;
 *     `(sa >= 0x100) ? 0xFF : sa` is 3 words worse and +2 long; two separate
 *     stores in two arms is +6 long (cross-jumping does not merge them).
 *  2. The following flag test has the arms swapped:
 *         if (sa >= 0xFF) { ... &= 0xFE; } else { ... |= 1; }
 *     gcc emits jumpifnot(cond) -> else_label, so the ROM's
 *     `slti $v0,$a0,0xFF; bnez $v0, <the |=1 arm>` is the `>=` spelling with
 *     `&= 0xFE` as the fallthrough.  Makes segment 17 exact.
 *  3. The Sub[] alpha is its own variable (`sa`).  The ROM has the
 *     display-list alpha in $a2 and the Sub[] alpha in $a0; one variable is
 *     one pseudo and therefore one hard register, so they cannot be the same.
 *     Sharing costs 3 words in segment 10.  The clamp value is likewise a
 *     compiler temp ($v1 in the ROM), not `dt`.
 *
 * ====================================================================
 * SESSION 4 FINDING 3 -- sx/sy/sz are three statements, not a chain.
 * ====================================================================
 *     sx = 1.0f;  sy = 1.0f;  sz = 1.0f;
 * not `sx = sy = sz = 1.0f;`.  Worth 10 words across segments 0/8/16/20.
 * Pseudo number = declaration order (81=sx, 82=sy, 83=sz, 78=px, 79=py,
 * 80=pz) and global.c's `allocno_compare` priority
 *     floor_log2(refs) * refs / live_length
 * reproduces the allocation order exactly.  The chained spelling gives
 *     83 sz 8/506 -> 474 | 81 sx 7/505 -> 277 | 82 sy 7/505 -> 277
 *     80 pz 4/303 -> 264 | 78 px 3/296 -> 101 | 79 py 3/301 ->  99
 * and find_reg hands out the lowest free callee-saved FP register in that
 * order ($f22,$f24,$f26,$f28,$f30, then $s1 when the FP regs run out), i.e.
 * sz,sx,sy,pz,px,py.  Three statements give
 *     82 sy 9/507 -> 532 | 81 sx 7/506 -> 276 | 80 pz 4/303 -> 264
 *     83 sz 6/503 -> 238 | 78 px 3/296 -> 101 | 79 py 3/301 ->  99
 * i.e. sy,sx,pz,sz,px,py -> sy=$f22, sx=$f24, pz=$f26, sz=$f28, px=$f30,
 * py=$s1.  The ROM is sy=$f22, pz=$f24, sx=$f26, sz=$f28, px=$f30, py=$s1,
 * so four of the six are now right and ONLY sx and pz are still swapped.
 *
 * ====================================================================
 * WHAT IS LEFT: the sx/pz swap, and why it is probably NOT independently
 * fixable while the function is 14 instructions short.
 * ====================================================================
 * 10 words: 6 in segment 0, 1 each in segments 6, 8, 16, 20.  Nothing else
 * outside the closed segment-14/15 deficit differs.
 *
 * Current stats for this file (from .lreg):
 *     sy 9 refs / 509 insns -> 3*9/509 *10000 = 530
 *     sx 7 / 508            -> 2*7/508        = 275
 *     pz 4 / 303            -> 2*4/303        = 264
 *     sz 6 / 505            -> 2*6/505        = 237
 *     px 3 / 296 = 101      py 3 / 301 = 99
 * allocation order sy, sx, pz, sz, px, py -> $f22,$f24,$f26,$f28,$f30,$s1.
 * The ROM needs sy, pz, sx, sz, px, py.  So the requirement is exactly
 *     P(pz) >= P(sx)  <=>  8/Lpz >= 14/Lsx  <=>  Lsx >= 531
 * (>= because a tie goes to the lower allocno and pz is 80, sx is 81).
 * Lsx is 508, so it is 23 short.
 *
 * VERIFIED by direct experiment, not inferred: padding the display-list
 * region between the `D_801EC870 + 1` and `if (m->unk18 != NULL)` with
 * throwaway statements moves Lsx and leaves Lpz at 303 (that region is inside
 * sx's live range and outside pz's).  At Lsx = 526 the order is still
 * sy, sx, pz, sz; at Lsx = 534 it becomes sy, pz, sx, sz and the dispositions
 * become `80 in 56` ($f24 = pz) and `81 in 58` ($f26 = sx) -- the ROM's
 * assignment, exactly as the formula predicts.  The padding itself is of
 * course inadmissible and is NOT in this file; it was a measurement only.
 *
 * The consequence: the CLOSED 14-instruction deficit of segments 14 and 15
 * sits entirely inside sx/sy/sz's live range (0x80144598-0x80144754, while sx
 * is live 0x80143B78-0x80144A28) and entirely outside pz's (which dies at the
 * func_801C61A0 call at 0x80144320).  Recovering those 14 instructions would
 * take Lsx to roughly 522 on its own -- most of the 23-insn gap -- so the
 * sx/pz swap is coupled to the deficit and should not be attacked as an
 * independent problem.  Anyone reopening this should close the deficit first
 * and re-measure, not hunt for a spelling that lengthens sx by 23 insns.
 *
 * Measured negative results on the ref-count route (refs(pz) = 5 would also
 * do it, giving 2*5/303 = 330 > 275): the shape of the pos.x/px assignment
 * does not change refs(pz).  All of
 *     pos.x = E; px = pos.x;              (interleaved per component)
 *     pos.x = E; pos.y = E; pos.z = E; then the three reads in any order
 *     px = pos.x = E;
 * give pz 4 refs / 303 insns identically; `pos.x = px = E;` is catastrophic
 * (26/1023) because it makes px/py/pz the stored values and loses $s1.
 * All six orderings of the three `s? = 1.0f;` statements were also measured:
 * sx,sy,sz and sy,sx,sz both give 693/925 and none of the other four is
 * better.  Note px's 3 refs and pz's 4 differ only because pos.z's store
 * reuses pz's register while pos.x's and pos.y's stores use scratch.
 *
 * Cross-check that the ref counts are already right: counting callee-saved FP
 * register occurrences in the two .s files gives the ROM
 *     $f22 8, $f24 4, $f26 6, $f28 6, $f30 3
 * and this file
 *     $f22 8, $f24 6, $f26 4, $f28 6, $f30 3
 * -- the same multiset, with only $f24 and $f26 exchanged.  There is no
 * missing or extra reference anywhere in the six quantities.
 *
 * ====================================================================
 * SESSION 4 FINDING 4 -- func_8017DBA0 takes an argument.
 * ====================================================================
 * Segments 2, 4 and 18 are now EXACT.  Their 10 words were the guide's
 * "lone $v1-for-$a0 diff means a call argument was lost" pattern, in its
 * purest form: at all three sites the ROM has the tested flag in $a0 and then
 * `jal func_8017DBA0` with a `nop` delay slot -- no argument setup, because
 * the value is already in the argument register.  The prototype was recovered
 * as `void` by two previous sessions; the real one is already written down in
 * ALREADY-MATCHING code, src/code_80181A40.c:303,
 *     extern Plat *func_8017DBA0(s16 arg0);
 * and called with an argument at two sites there.  The calls here are
 *     func_801488C0(func_8017DBA0(m->unk3C->unk21) + 0x11C, ...)   (x2)
 *     part = (Part *)func_8017DBA0(m->unk3C->unk20);
 * i.e. each site passes the very field it just tested, which reads like a
 * platform lookup by id.  Once the argument exists, the copy preference puts
 * the flag pseudo in $a0 and the pointer follows.
 * Worth doing before any register grinding: grep the whole tree for every
 * callee's prototype, not just the current TU.
 *
 * Also still differing:
 *   seg 10 is now EXACT (86/86).  Its 4 words were the same pattern as the
 *     interpolation: the display-list alpha is two statements,
 *         frac = (f32)D_801EC87A / 100.0f;
 *         frac = frac * (f32)m->unk0D;
 *     not one expression.  Written as one, the divide lands in a scratch FP
 *     register and the multiply moves the result into frac; written as two,
 *     both target frac, which is the ROM's `div.s $f8,$f0,$f2` followed by
 *     `mul.s $f8,$f8,$f0`.  Same lesson as `frac = (f32)abs(dt);` above: when
 *     the ROM accumulates into the destination register, the original had a
 *     statement boundary there.
 *   seg 13, 3 words: not real.  One is the `lui $v1,0x104` that the ROM has in
 *     a delay slot where we emit `nop` -- it is the high half of the
 *     0x01040040 display-list word whose store is inside the CLOSED cse
 *     region -- and the other two are branch displacements that differ only
 *     because the segment-14 deficit moves their targets.
 *   seg 14 (-8) and seg 15 (-6): the CLOSED cse negative result.  Do not
 *     reopen; see notes/nearmiss/func_80143AFC_612of1023.c.
 *
 * Original session-3 header follows.
 * ----------------------------------------------------------------------
 */

/* func_80143AFC -- 125/1023. NOT close on words; what this file is worth is
 * the decode. All 1023 instructions have been read, every global and callee
 * has a type, and the overall control-flow shape below is confirmed against
 * the disassembly (the mnemonic sequence lines up end to end apart from the
 * four regions listed under "what is left" -- run the harness and compare
 * opcode sequences, not words, to see that).
 *
 * What the function is: the scene-graph node renderer. For one Mdl node it
 * samples three keyframe tracks at `t` (position at nPos/pos, scale at
 * nScale/scale, rotation at nRot/rot), builds translate * rotate * scale and
 * pushes it, emits the display-list commands (alpha, matrix load, geometry
 * mode, the mesh or the node's own Gfx), rewrites the node's Sub[] parts, and
 * recurses into unk34 (child, with the scale pushed onto the D_80269EC0
 * stack) and unk38 (sibling).
 *
 * Facts established, all of them cheap to re-lose:
 *
 *  * The frame is exactly accounted for: args 0x20 (the 7-argument
 *    func_801C565C call), then BLK locals in declaration order --
 *    Vec4f q @0x20, f32 m0[16] @0x30, m1 @0x70, m2 @0xB0, Vec3f pos @0xF0 --
 *    which is 0x100 of vars, then 8 GPR saves @0x120 and 12 FPR saves @0x140.
 *    0x20 + 0x100 + 0x20 + 0x30 = 0x170. Getting any of those wrong moves
 *    every stack reference in the function.
 *
 *  * `pos` is a Vec3f, not f32[3]. It is the out-parameter of both
 *    func_801C565C calls (&pos.x, &pos.y, &pos.z at 0x10/0x14/0x18($sp)) and
 *    it is then *assigned as a struct* to Sub.unk04->unk0C, to
 *    unk3C->cur and to func_8017DBA0()+0xB4. The ROM does those three as
 *    3 x lw + 3 x sw, which is gcc's 12-byte block move; three f32 stores
 *    give interleaved lwc1/swc1 instead. Same for
 *    `m->unk3C->unk0C = m->unk3C->cur`.
 *
 *  * The three track lookups are written out longhand, not called. Each one
 *    pools its own 1.0f (D_801060A0/A4/A8), and a fourth copy (D_8010609C) is
 *    loaded into $f22 at the top for `sx = sy = sz = 1.0f`. Those four
 *    undeduplicated 1.0f entries plus 100.0f and 255.0f are the .late_rodata
 *    this function owns, so the C has to write the literals, not externs.
 *
 *  * Each lookup is a binary search followed by a linear scan, unlike its
 *    sibling func_80145298 which only scans. The binary search's `mid` and
 *    the scan's counter are the same variable -- both live in $s0 -- so one
 *    `k` covers both; two variables put `mid` in $v1.
 *
 *  * lo/hi are s16 (sll/sra 16 at every use) and `mid` is int: the ROM has no
 *    sign extension after `sra $s0,$v1,1`, so `(lo + hi) >> 1` lands in an
 *    int. It is `>> 1`, not `/ 2`: a signed divide would add the
 *    round-toward-zero correction.
 *
 *  * Every `if (n < 2)` is written `if (n >= 2) { interpolate } else { key 0 }`.
 *    The ROM puts the one-key path out of line after the interpolating path,
 *    which is the `>=` spelling; the `<` spelling inlines the small arm and
 *    shifts the whole body. Same for D_801EC7E4, which is tested `== 0` with
 *    the display-list arm in the else.
 *
 *  * `m` lives in $s2 and the recursion's two s16 arguments in $s5/$s6, so
 *    params 3 and 4 are s16 (the tail re-extends both with sll/sra 16 before
 *    each recursive jal).
 *
 *  * func_801C5300 takes two arguments at both call sites. The second call
 *    only sets $a0 because $a1 still holds D_80263ABC from the preceding
 *    `beqz`; Ghidra renders it as a one-argument call and that is wrong.
 *
 *  * The `& 0x40` path overwrites the incoming `t` with
 *    (f32)(D_802004E0 % 40 + 1) -- the modulo is the 0x66666667 multiply.
 *    The Sub[] alpha is `m->unk0D * D_80269F38->unk26 / 100`, the 0x51EB851F
 *    multiply.
 *
 *  * The Sub[] loop reads its translation from `m->sub->unk08/0A/0C` with no
 *    index -- $s1 (the 0x18-stride giv) is not added at 0x80144870. That
 *    looks like a bug in the original; reproduce it, do not "fix" it.
 *
 *  * `if (m->nSub > 0) for (k = 0; k < m->nSub; k++)` -- the ROM's two
 *    consecutive `blez` are the redundant-guard idiom from the guide.
 *
 * What is left, in descending order of value:
 *
 *  1. The block at 0x801445F8-0x80144658 (matrix-load Gfx + D_801EC86C). The
 *     ROM is 25 instructions, this C compiles to 14: the ROM reloads
 *     D_8025D0C0, D_801EC86C and D_801EC870 where this spelling CSEs them
 *     against the func_801C5300 argument computed just above. The ROM reads
 *     D_801EC86C once into $a0 and uses that one value for both `* 0x40` and
 *     `+ 1`, so there is a temp there; the surrounding loads are separate.
 *     This region is essentially the whole 11-instruction length deficit.
 *
 *  2. `m` in $s3 instead of $s2, and sz in $f24 instead of $f28. Global
 *     allocation order; with 1000 instructions and 20 live values this needs
 *     the .greg dump read rather than guessed, exactly as the birth-order
 *     entry in the guide says.
 *
 *  3. 0x8014443C-0x80144480 (the alpha clamp) and 0x80144788-0x801447D4 (the
 *     Sub[] scale multiplies): the same instructions, scheduled differently.
 *
 *  4. The two `m->flags.h.h32` reads in the geometry-mode block: the ROM
 *     loads the halfword once into $v1 and does `andi 1` and `andi 8` off it;
 *     this C reloads it, so the two tests need to share one value.
 *
 * Reproduce with:
 *   nix-shell shell.nix --run \
 *     "bash tools/try_match.sh notes/nearmiss/func_80143AFC_decode.c \
 *      func_80143AFC '-O2 -G0'"
 */

#include "common.h"

extern int abs(int x);

typedef struct Vec4f { f32 x, y, z, w; } Vec4f;
typedef struct Gfx { u32 w0; u32 w1; } Gfx;
typedef struct Vec3f { f32 x; f32 y; f32 z; } Vec3f;
typedef struct Tri { s16 v[3]; } Tri;
typedef struct Wave { u16 a; u16 b; } Wave;

typedef struct Mesh {
    /* 0x00 */ s16    count;
    /* 0x02 */ u8     pad02[0x2];
    /* 0x04 */ Vec3f *verts;
    /* 0x08 */ Tri   *tris;
    /* 0x0C */ u8     pad0C[0x4];
    /* 0x10 */ Wave  *wave;
    /* 0x14 */ Wave  *base;
} Mesh;

typedef struct Key { f32 v[4]; s32 t; } Key;

typedef struct Vec3fG { f32 unk00; f32 unk04; f32 unk08; } Vec3fG;

typedef struct Part {
    /* 0x00 */ Vec3f cur;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ s16  unk18;
    /* 0x1A */ s16  unk1A;
    /* 0x1C */ u8   pad1C[0x4];
    /* 0x20 */ u8   unk20;
    /* 0x21 */ u8   unk21;
    /* 0x22 */ u8   pad22[0x92];
    /* 0xB4 */ Vec3f unkB4;
} Part;

typedef struct Sub {
    /* 0x00 */ u8    pad00[0x4];
    /* 0x04 */ Part *unk04;
    /* 0x08 */ s16   unk08;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ u8    pad12[0x6];
} Sub;

typedef struct Mdl {
    /* 0x00 */ u8    pad00[0xD];
    /* 0x0D */ u8    unk0D;
    /* 0x0E */ s16   nScale;
    /* 0x10 */ s16   nPos;
    /* 0x12 */ s16   nRot;
    /* 0x14 */ Mesh *unk14;
    /* 0x18 */ Gfx  *unk18;
    /* 0x1C */ Key  *scale;
    /* 0x20 */ Key  *pos;
    /* 0x24 */ Key  *rot;
    /* 0x28 */ s32   nSub;
    /* 0x2C */ Sub  *sub;
    /* 0x30 */ union { u32 w; struct { u16 h30; u16 h32; } h; } flags;
    /* 0x34 */ struct Mdl *unk34;
    /* 0x38 */ struct Mdl *unk38;
    /* 0x3C */ Part *unk3C;
} Mdl;

typedef struct Mtx { u32 m[16]; } Mtx;

typedef struct Actor {
    /* 0x00 */ u8   pad00[0x26];
    /* 0x26 */ s16  unk26;
    /* 0x28 */ u8   pad28[0x74];
    /* 0x9C */ u8   unk9C[0x80];
} Actor;

extern u8      D_801EC87C;
extern u8      D_8026A144;
extern u8      D_801EC7E2;
extern u8      D_801EC7E3;
extern u8      D_801EC7E4;
extern u8      D_801EC8E4;
extern s16     D_801EC878;
extern s16     D_801EC87A;
extern s32     D_802004E0;
extern s32     D_801EC868;
extern s32     D_801EC86C;
extern s32     D_801EC870;
extern Vec3fG  D_80263AB0;
extern Vec3fG  D_80269EC0[];
extern Mtx    *D_80263ABC;
extern Gfx    *D_80202240;
extern u8     *D_8025D0C0;
extern u8      D_80284D74[];
extern Actor  *D_80269F38;

extern void  func_801C61A0(f32 *m, f32 x, f32 y, f32 z);
extern void  func_80149834(f32 *m);
extern void  func_801C5F20(f32 *m, f32 x, f32 y, f32 z);
extern void  func_801484F0(Vec4f *q, f32 *m);
extern void  func_801498CC(void);
extern void  func_80149940(void);
extern void  func_80147704(Key *a, Key *b, f32 t, Vec4f *out);
extern void  func_801C5300(u8 *a, void *b);
extern void  func_801C565C(u8 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);
extern void  func_801488C0(u8 *a, u8 *b, Vec4f *q);
extern u8   *func_8017DBA0(s16 id);
extern void  func_8013A874(void);
extern void  func_80153588(Mdl *m);
extern void  func_801528E0(Mdl *m);

void func_80143AFC(Mdl *m, f32 t, s16 c, s16 d) {
    Vec4f q;
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    Vec3f pos;
    f32 px, py, pz;
    f32 sx, sy, sz;
    f32 frac;
    s32 dt;
    s32 alpha;
    s32 sa;
    s32 k;
    s16 i0, i1;
    s16 lo, hi;
    Part *part;

    i0 = -1;
    sx = 1.0f;
    sy = 1.0f;
    sz = 1.0f;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        i1 = -1;
        if (m->nPos >= 2) {
            lo = 0;
            hi = m->nPos - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->pos[k].t == t) {
                    break;
                }
                if (t < (f32)m->pos[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nPos; k++) {
                if (t < (f32)m->pos[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->pos[i0].t - m->pos[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->pos[i1].t) / frac;
            } else {
                i0 = m->nPos - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->pos[i1].v[0] + (m->pos[i0].v[0] - m->pos[i1].v[0]) * frac;
            pos.y = m->pos[i1].v[1] + (m->pos[i0].v[1] - m->pos[i1].v[1]) * frac;
            pos.z = m->pos[i1].v[2] + (m->pos[i0].v[2] - m->pos[i1].v[2]) * frac;
            px = pos.x;
            py = pos.y;
            pz = pos.z;
        } else {
            px = m->pos[0].v[0];
            py = m->pos[0].v[1];
            pz = m->pos[0].v[2];
        }

        i0 = -1;
        if (m->nScale >= 2) {
            i1 = -1;
            lo = 0;
            hi = m->nScale - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->scale[k].t == t) {
                    break;
                }
                if (t < (f32)m->scale[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nScale; k++) {
                if (t < (f32)m->scale[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->scale[i0].t - m->scale[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->scale[i1].t) / frac;
            } else {
                i0 = m->nScale - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->scale[i1].v[0] + (m->scale[i0].v[0] - m->scale[i1].v[0]) * frac;
            pos.y = m->scale[i1].v[1] + (m->scale[i0].v[1] - m->scale[i1].v[1]) * frac;
            pos.z = m->scale[i1].v[2] + (m->scale[i0].v[2] - m->scale[i1].v[2]) * frac;
            sx = pos.x;
            sy = pos.y;
            sz = pos.z;
        } else {
            sx = m->scale[0].v[0];
            sy = m->scale[0].v[1];
            sz = m->scale[0].v[2];
        }

        if (m->nRot >= 2) {
            if (m->flags.h.h32 & 0x40) {
                t = (f32)(D_802004E0 % 40 + 1);
            }
            i0 = -1;
            i1 = -1;
            lo = 0;
            hi = m->nRot - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->rot[k].t == t) {
                    break;
                }
                if (t < (f32)m->rot[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nRot; k++) {
                if (t < (f32)m->rot[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->rot[i0].t - m->rot[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->rot[i1].t) / frac;
            } else {
                i0 = m->nRot - 1;
                i1 = i0;
                frac = 1.0f;
            }
            func_80147704(&m->rot[i1], &m->rot[i0], frac, &q);
            func_801484F0(&q, m0);
            if (m->unk3C != NULL && m->unk3C->unk21 != 0) {
                func_801488C0(func_8017DBA0(m->unk3C->unk21) + 0x11C, (u8 *)D_80269F38 + 0x9C, &q);
            }
        } else {
            func_801484F0((Vec4f *)m->rot, m0);
            if (m->unk3C != NULL && m->unk3C->unk21 != 0) {
                func_801488C0(func_8017DBA0(m->unk3C->unk21) + 0x11C, (u8 *)D_80269F38 + 0x9C, (Vec4f *)m->rot);
            }
        }

        func_801C61A0(m2, px * D_80263AB0.unk00 * D_80269EC0[D_801EC868].unk00,
                          py * D_80263AB0.unk04 * D_80269EC0[D_801EC868].unk04,
                          pz * D_80263AB0.unk08 * D_80269EC0[D_801EC868].unk08);
        m0[12] = m2[12];
        m0[13] = m2[13];
        m0[14] = m2[14];
        m0[15] = m2[15];
        func_80149834(m0);
        func_801C5F20(m1, sx * D_80263AB0.unk00, sy * D_80263AB0.unk04, sz * D_80263AB0.unk08);
        func_80149834(m1);
    }

    D_801EC8E4 = 0;
    if (D_801EC7E4 == 0) {
        if (m->flags.h.h32 & 4) {
            if (D_801EC7E2 == 0) {
                D_801EC7E2 = 1;
                D_801EC8E4 = 1;
            }
        } else {
            if (D_801EC7E2 == 1) {
                D_801EC7E2 = 0;
                D_801EC8E4 = 1;
            }
        }
        if (m->flags.h.h32 & 2) {
            if (D_801EC7E3 == 0) {
                D_801EC7E3 = 1;
                D_801EC8E4 = 1;
            }
            if (m->unk18 == NULL) {
                D_801EC7E3 = 1;
            }
            frac = (f32)D_801EC87A / 100.0f;
            frac = frac * (f32)m->unk0D;
            if (255.0f < frac) {
                frac = 255.0f;
            }
            alpha = (s32)frac;
            if (alpha != D_801EC878) {
                D_801EC8E4 = 1;
            }
            D_801EC878 = alpha;
        } else {
            if (D_801EC7E3 == 1) {
                D_801EC7E3 = 0;
                D_801EC8E4 = 1;
            }
        }
        if (D_801EC8E4 != 0) {
            func_8013A874();
        }
    } else {
        {
            Gfx *g = D_80202240++;
            g->w0 = 0xFA000000;
            g->w1 = m->unk0D | 0xFFFFFF00;
        }
    }

    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_80149940();
        func_801C5300(D_80284D74, D_8025D0C0 + (D_801EC86C * 0x40 + 0x80));
        if (D_801EC87C == 1 && D_80263ABC != NULL) {
            func_801C5300(D_80284D74, D_80263ABC);
        }
    } else {
        *(Mtx *)(D_8025D0C0 + (D_801EC86C * 0x40 + 0x80)) = *D_80263ABC;
    }

    {
        Gfx *g = D_80202240++;
        g->w0 = 0x01040040;
        g->w1 = (u32)(D_8025D0C0 + (D_801EC86C * 0x40 + 0x80)) - 0x80000000;
    }
    D_801EC86C = D_801EC86C + 1;
    D_801EC870 = D_801EC870 + 1;

    if (m->unk18 != NULL) {
        {
            Gfx *g = D_80202240;
            g->w0 = 0x06000000;
            D_80202240 = g + 1;
            g->w1 = (u32)m->unk18;
        }
    } else if (m->unk14->count != 0) {
        if (m->flags.h.h32 & 1) {
            if (m->flags.h.h32 & 8) {
                Gfx *g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 0x00020000;
            } else {
                Gfx *g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 0x00020000;
            }
            func_80153588(m);
        } else {
            if (m->flags.h.h32 & 8) {
                Gfx *g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 0x00020000;
            } else {
                Gfx *g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 0x00020000;
            }
            func_801528E0(m);
        }
    }

    if (m->nSub > 0) {
        for (k = 0; k < m->nSub; k++) {
            part = m->sub[k].unk04;
            if (part != NULL) {
                part->unk18 = (s32)((f32)m->sub[k].unk0E * D_80263AB0.unk00 * sx);
                m->sub[k].unk04->unk1A = (s32)((f32)m->sub[k].unk10 * D_80263AB0.unk04 * sy);
                sa = m->unk0D * D_80269F38->unk26 / 100;
                m->sub[k].unk04->unk20 = (sa < 0x100) ? sa : 0xFF;
                if (sa >= 0xFF) {
                    m->sub[k].unk04->unk21 = m->sub[k].unk04->unk21 & 0xFE;
                } else {
                    m->sub[k].unk04->unk21 = m->sub[k].unk04->unk21 | 1;
                }
                func_801C565C(D_80284D74, (f32)m->sub->unk08, (f32)m->sub->unk0A,
                              (f32)m->sub->unk0C, &pos.x, &pos.y, &pos.z);
                part->unk0C = pos;
            }
        }
    }

    if (m->unk3C != NULL) {
        func_801C565C(D_80284D74, 0.0f, 0.0f, 0.0f, &pos.x, &pos.y, &pos.z);
        m->unk3C->unk0C = m->unk3C->cur;
        m->unk3C->cur = pos;
        if (m->unk3C->unk20 != 0) {
            part = (Part *)func_8017DBA0(m->unk3C->unk20);
            part->unkB4 = pos;
        }
    }

    {
        Gfx *g = D_80202240++;
        g->w0 = 0xBD000000;
        g->w1 = 0;
    }
    D_801EC870 = D_801EC870 - 1;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_801498CC();
        if (m->unk34 != NULL) {
            D_801EC868 = D_801EC868 + 1;
            D_80269EC0[D_801EC868].unk00 = sx;
            D_80269EC0[D_801EC868].unk04 = sy;
            D_80269EC0[D_801EC868].unk08 = sz;
            func_80143AFC(m->unk34, t, c, d);
            D_801EC868 = D_801EC868 - 1;
        }
        func_801498CC();
        if (m->unk38 != NULL) {
            func_80143AFC(m->unk38, t, c, d);
        }
    }
}
