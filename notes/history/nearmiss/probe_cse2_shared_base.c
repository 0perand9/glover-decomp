/* Does a base pseudo shared across DIFFERENT offsets of one global survive
 * cse2 under cc1-sn0001?  NO.  Run:
 *
 *     for cc in tools/sn272/cc1-sn0001 tools/sn272/cc1-sn0006; do
 *       cpp -nostdinc -Iinclude -I. notes/history/nearmiss/probe_cse2_shared_base.c \
 *           -o /tmp/p.i && $cc /tmp/p.i -o /tmp/p.s -O2 -G0 -quiet
 *       echo "== $cc"; grep -E '^\t(la|lw|sw|sh|lui|addiu)\t' /tmp/p.s
 *     done
 *
 * cc1-sn0001                          cc1-sn0006
 *   pA: la $3,D_8029014C+4              (shares one base for every member)
 *       lw $2,0($3)  sw $2,0($3)
 *       sh $5,D_8029014C+16
 *   pB: la $4,D_8029014C                lui $2,%hi ; addiu $2,$2,%lo
 *       sw $16,D_8029014C+4             sw $4,4($2)
 *       sh $17,D_8029014C+16            sh $5,16($2)
 *   pC: identical to pB                 identical to pB
 *
 * READ-OFF.  Under sn0001 a global reached at a constant offset and referenced
 * by exactly ONE mem always comes out as the symbolic macro, and that holds
 * whether it is a struct member or an array element (tested both), whether the
 * object's base address is already live in a register (pB), whether the source
 * routes every access through a local pointer (pC), and whether a call and a
 * branch sit in between.  The ONLY shape that keeps a register is a single
 * address with two mems on it -- a read-modify-write -- and even then the base
 * is SYM+off with offset 0, never SYM with offset off.
 *
 * This refines MATCHING_GUIDE.md's member-vs-scalar table rather than
 * contradicting it: that table counts refs to ONE address, and its
 * "two or more refs" row is pA.  A base shared across several offsets is a
 * different thing, cse1 does build it (see the .cse dump quoted in
 * func_8011AB30_1024of1027.c), and cse2 takes it apart again.
 *
 * WHY THIS MATTERS AND WHY IT IS NOT A COMPILER-VERSION PROBLEM.  The ROM
 * carries BOTH forms, 0x60 bytes apart in one translation unit:
 *
 *   0x8011B058  sw $v1,0x4($s0) / sh $v0,0x10($s0)   -- shared base,
 *               two singly-written members of the record at 0x8029014C.
 *               UNREACHABLE under sn0001; sn0006 emits it exactly.
 *   0x8011BCD8  three lui/swc1 %lo macros for Scene.unk0BC.x/.y/.z          
 *               -- three singly-written members, NOT shared.  That is
 *               sn0001's form, it is two words longer than sn0006's, and
 *               func_8011BCB8 is byte-exact in the shipped ROM: 42/42 under
 *               sn0001, 40 insns and a length mismatch under sn0006.
 *
 * So swapping cc1 cannot resolve it -- any candidate compiler has to produce
 * BOTH shapes, which is a far sharper acceptance test than "scores better".
 *
 * THAT TEST HAS NOW BEEN RUN AGAINST EVERY SN 2.7.2 BUILD THAT CAN BE FOUND,
 * AND IT CLOSES THE QUESTION.  decomp.me's compiler manifest
 * (decompme/compilers, platforms/n64) carries a build this project did not
 * have: gcc2.7.2sn0004, "cygnus-2.7.2-970404 SN32.3.7.0004", a distinct binary
 * (md5 5a796ea998c228057e6b46990cde114c).  It is fetched from
 * https://github.com/Mr-Wiseguy/pcsx-redux/releases/download/n64/cc1n64.exe
 * and is installed here as tools/sn272/n64_sn272_0004 (gitignored, like the
 * other compilers).  PE timestamps place the three builds:
 *
 *     Build 0001   1997-02-10   2.7.2.SN32.3.7 Build 0001
 *     Build 0004   1997-08-22   cygnus-2.7.2-970404 SN32.3.7.0004
 *     Build 0006   1997-11-26   cygnus-2.7.2-970404 SN32.3.7.0006
 *
 * The line REBASES onto the cygnus 2.7.2-970404 snapshot somewhere between
 * February and August 1997, and that rebase is exactly where this behaviour
 * changes.  0001 (pre-rebase) folds.  0004 and 0006 (post-rebase) share the
 * base, and so do gcc281pm and the decompals SN64-gcc 2.7.2-970404 recreation.
 *
 * CORRECTION, because the first version of this note refuted 0004 on one
 * function and one declaration choice, which was too weak.  sn0004 DOES
 * distinguish declarations where sn0001 cannot: three separate extern scalars
 * come out as three lui/sw %lo macros under both compilers, while three
 * members of one struct share a base under 0004 and do not under 0001.  So
 * "func_8011BCB8 is two words short under 0004" was partly a statement about
 * how this project declares 0x80290394, not about the ROM.
 *
 * The refutation that does hold is the whole object measured at once.  All
 * five byte-exact functions in src/code_8011AB30.c were scored under both:
 *
 *     function        sn0001            sn0004
 *     func_8011BCB8   42/42  MATCH      40 insn  (-2)
 *     func_8011BD60   32/32  MATCH      31 insn  (-1)
 *     func_8011BB3C   37/37  MATCH      34 insn  (-3)
 *     func_8011BBD0   58/58  MATCH      62 insn  (+4)
 *     func_8011C36C   237/237 MATCH    221 insn (-16)
 *
 * Five independently byte-exact functions break under 0004, in BOTH
 * directions and by up to sixteen words.  No set of declaration choices
 * produces that pattern, and 0001 matches all five as written.
 *
 * Builds 0002 and 0003 are not published anywhere findable, and they cannot
 * help either way: a build that passes func_8011BCB8 must fold, and a build
 * that folds cannot emit func_8011AB30's sound block.  The two requirements
 * are mutually exclusive across the whole observed SN line, so the residual is
 * a SOURCE-MODELLING problem.  Either there is a difference between the two
 * sites that has not been found, or the record at 0x8029014C is not the
 * aggregate it is modelled as.  Start there, not at the toolchain.
 */
typedef signed int s32; typedef signed short s16; typedef unsigned char u8;
typedef struct Snd { s32 unk00; s32 unk04; u8 pad08[8]; s16 unk10; } Snd;
extern Snd D_8029014C;
void call(void *a);
/* A: member read+write pair, then a singly-written sibling */
void pA(s32 v, s32 p) {
    D_8029014C.unk04 = D_8029014C.unk04 - 5;
    D_8029014C.unk10 = p;
}
/* B: address taken first, then two singly-written members */
void pB(s32 v, s32 p) {
    call(&D_8029014C);
    D_8029014C.unk04 = v;
    D_8029014C.unk10 = p;
}
/* C: same, via a local pointer */
void pC(s32 v, s32 p) {
    Snd *s = &D_8029014C;
    call(s);
    s->unk04 = v;
    s->unk10 = p;
}
