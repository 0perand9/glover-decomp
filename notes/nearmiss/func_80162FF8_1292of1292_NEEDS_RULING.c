/* func_80162FF8 -- src/code_80162BE0.c, the camera's per-frame update.
 * 1292 of 1292, BYTE-EXACT THROUGH THE LINK (`make verify` reports the ROM
 * byte-for-byte with func_80162FF8_1292of1292_NEEDS_RULING.patch applied to
 * src/code_80162BE0.c; measured 2026-12-07 on feat/allc-mid2, -O2 as the
 * Makefile has it; the function is also 1292/1292 standalone at -O3).
 * HELD AS A PRAGMA: it needs one initialiser whose value nothing reads.
 *
 *     Plane *p = NULL;
 *
 * WHAT NEEDS THE RULING.  The initial NULL is a dead store: `p` is assigned
 * the ground plane before its only reads, flow deletes the `p = 0` insn and
 * no instruction of the ROM comes from it.  It is the same case as
 * func_801BA84C's `i += nv;` (HANDOFF.md, "A dead store the ROM requires in
 * kind but not in letter"): the ROM shows THAT the variable was assigned
 * earlier, by exclusion, and cannot show WHICH assignment did it.
 *
 * WHAT THE ROM SHOWS.  The twelve words the 1280 body got wrong were three
 * register names: the ROM has the ground plane in $s0 (loaded straight into
 * it for the NULL test at 0x801633C0), &D_8028F8E0.unk34 in $s1 and &sp30 in
 * $s2.  The two addresses are quantities of the one basic block
 * 0x801633DC..0x80163488, so local-alloc gives them the lowest free
 * call-saved registers before global-alloc sees anything; for the plane to
 * have $s0 it must be a quantity of that block as well, which the value
 * tested two blocks earlier is not.  So the ROM's plane is a SECOND pseudo,
 * copied from the tested one inside the block (the earlier agent's reading,
 * confirmed: .lreg below).
 *
 * cse replaces such a copy's uses by the older register and the copy dies.
 * The rule is cse.c make_regs_eqv, gcc 2.7.2.3 lines 826-878: NEW becomes
 * the canonical register (and so survives) only if
 *
 *     (uid_cuid[regno_last_uid[new]] > cse_basic_block_end
 *      || uid_cuid[regno_first_uid[new]] < cse_basic_block_start)
 *     && uid_cuid[regno_last_uid[new]] > uid_cuid[regno_last_uid[firstr]]
 *
 * That is three ways for the copy to live, and they are all the ways:
 *   (a) a label reached by more than one jump between the copy and its uses
 *       (the uses are then in another path).  Seven families of source,
 *       tabled below: every one either leaves an instruction the ROM does
 *       not have or is folded before cse1.
 *   (b) the variable's LAST use lies beyond the path.  The copy survives but
 *       the variable is then live in two blocks, global-alloc's and not
 *       local-alloc's: $s2, 1257 of 1292 (the earlier round, "a Vec3f *
 *       shared with a later use").
 *   (c) the variable's FIRST reference lies before the path: it was already
 *       assigned earlier in the function.  The earlier notes quote the rule
 *       without this clause, which is why it was not tried.  For local-alloc
 *       to take the variable as a quantity of the block that earlier
 *       assignment has to be gone by flow, so nothing may read it: a dead
 *       store.  A live earlier use puts it back in case (b)'s position.
 * (c) with a dead store is the only one left, and an initialised declaration
 * is the plainest source for it (the declaration next to it is
 * `Actor *who = &D_802902D8;`).
 *
 * MEASURED (tools/try_match.sh, cc1-sn0001, fixup_asm, as -O1; -O2 -G0 and
 * -O3 -G0 give the same numbers in every row):
 *   Plane *p;                                              1280/1292
 *   Plane *p = NULL;                                       1292/1292, linked
 *   Plane *p = D_802902D8.unkCC->unk04;  (a dead load)     1292/1292
 *   Plane *p; and `p = NULL;` as the first statement       1292/1292
 *   ... directly ahead of the `who` selection              1292/1292
 *   ... directly ahead of `if (unk130 == 0 && ...)`        1280/1292
 *   ... directly ahead of `if (unk168 != 0 && ...)`        1280/1292
 *   ... directly ahead of `if (unk000[0] != NULL && ...)`  1280/1292
 * The last three are inside the path cse scans (cse_basic_block_start is at
 * or before the unk130 test), so the first reference is not "before the
 * start" and the copy is merged: the placement rows are the rule above,
 * read off the build.
 *
 * THE DUMPS (cc1 -da, this file):
 *   .rtl   insn 12: (set (reg/v:SI 73) (const_int 0)), the initialiser
 *   .cse   insn 530: (set (reg/v:SI 73) (reg:SI 238)) is kept, and the three
 *          reads stay (mem/s:SF (reg/v:SI 73)); without the initialiser
 *          register 73 does not exist after cse
 *   .lreg  "Register 73 used 4 times across 11 insns in block 31; crosses 1
 *          call" and ";; Register 73 in 16.", 255 (&D_8028F8E0.unk34) in 17,
 *          254 (&sp30) in 18: $s0, $s1, $s2.  Insn 12 is gone.
 *
 * THE TYPE.  `Plane *` and not the 1280 file's `Vec3f *n`: Actor.unkCC->unk04
 * is `struct ObjPlane *` in include/structs.h now, and the plane opens with
 * its normal (p->unk00).  Same RTL.
 *
 * ONE MORE CHANGE AGAINST THE 1280 BODY, byte-neutral: its
 * `else { if (unk12C != 0) { goto skip; } ... } ...; skip:` is
 * `else if (unk12C == 0) { ... }` here. The second test of unk12C behind the
 * block is threaded past by jump.c either way (1292/1292 with the goto, as
 * `else if`, and as `else { if (unk12C == 0) { ... } }`), so the goto was
 * never needed and is gone.
 *
 * TO LAND: apply the .patch beside this file (it replaces the pragma with
 * the function and its comment, and adds six externs, ABS and a forward
 * declaration).  Nothing else changes; no other file is touched.
 *
 * ---------------------------------------------------------------------------
 * THE RECORD OF THE EARLIER ROUNDS, as written against the 1280 body (its
 * `n` is `p` here; "this file" below is that body).  Kept because (a) above
 * rests on it.
 *
 * WHY, read off the -da dumps and then checked by experiment:
 *  - Here the two addresses are quantities of one basic block (.lreg:
 *    "Register 252 in 17", "Register 253 in 16") and local-alloc hands them
 *    $s0/$s1 before global-alloc ever sees `n`, which is ONE pseudo from its
 *    NULL test at 0x801633C4 to its last read ("Register 236 used 5 times
 *    across 33 insns; crosses 1 call") and so takes $s2.
 *  - The ROM's assignment is what local-alloc gives when the pointer is a
 *    quantity of that block too: a second pseudo, copied from the tested
 *    value behind the `unk044 >= 2` branch.  It outranks both addresses and
 *    takes $s0, they take $s1 and $s2, and the tested value follows it into
 *    $s0 by copy preference, which is why the ROM loads straight into $s0.
 *    `who` lands in $s3 either way.  Every other reading was excluded: with
 *    all three global the order comes out n, who, &sp30, &eye (built).
 *  - cse merges such a copy into the older pseudo (cse.c make_regs_eqv keeps
 *    the older register canonical unless the newer one's last use lies
 *    beyond the end of the path being scanned).  So every plain spelling of
 *    the assignment gives the code below: in the `&&`, as the first
 *    statement of the inner block, with nested ifs, with `A && B && C`,
 *    with the two addresses in pointer locals -- sixteen variants, 1280 or
 *    worse.  A `Vec3f *` shared with a later use survives as a copy but is
 *    global, and takes $s2 (1257).
 *  - THE EXPERIMENT THAT REPRODUCES THE ROM'S REGISTERS: a join label that
 *    more than one jump reaches, standing between `n = ...` and the first
 *    vector statement through both cse passes and gone by flow.  Built with
 *    a throw-away conditional that cse2 folds
 *    (`do { the first sum } while (0); if (sp40.y != 1.0f && sp40.x != 0.0f)
 *    {...}`): .lreg then has "Register 73 used 4 times across 24 insns in
 *    block 31; crosses 1 call" and "Register 73 in 16", 262 in 17, 261 in
 *    18 -- the ROM's $s0/$s1/$s2/$s3 exactly, all twelve rows.  (That probe
 *    puts its label behind the first sum, which costs it the shared 0.0f;
 *    the ROM shares it from the sp40 stores to the compare at 0x8016347C, so
 *    the original's label stood directly behind the assignment.)
 *  So the original had, between the assignment of the normal and
 *  `sp40 = (0, 1, 0)`, a statement that left a multiply-reached label for
 *  cse and no instruction in the ROM.  WHAT statement is not recovered, and
 *  a conditional invented to stand there would be a dead branch.  This is
 *  where to start: something that compiles to nothing at that spot.
 *
 * SIX FAMILIES OF ORDINARY SOURCE TRIED AT THAT SPOT (2026-11-29, a bounded
 * round; none closes it and there is no needs-ruling candidate).  X is
 * `who->unkCC->unk04`, C is `who->unkD8->unk044 >= 2`, "body" is everything
 * from the sp40 stores to the clamp.  "local" = .lreg makes the normal a
 * quantity of the block and gives it $s0, which is the signal.  Where the
 * build is 1280 it is byte-identical to this file: the shared 0.0f survives
 * and nothing is left over, but nothing changed either.
 *
 *   form                                             built  in place  local
 *   1 a loop that runs once
 *     for (i = 0; i < 1; i++) { n = X; body }         1315     --      YES
 *     #define NPLANE 1 / for (i = 0; i < NPLANE; ...)  1315     --      YES
 *     for (i = 1; i < 2; i++) { n = ((Vec3f **)..)[i]  1318     --      YES
 *         all three: the loop STAYS -- counter, slti and back edge, and
 *         loop.c hoists the two addresses and the constants out of it into
 *         $s3/$s4/$f28.  An index register the ROM does not have: ruled out.
 *     n = X; for (i = 0; i < 1; i++) { body }         1314     --      no
 *     do { n = X; body } while (0)                    1292    1280     no
 *     n = X; do { body } while (0)                    1292    1280     no
 *     while (1) { n = X; body; break; }  (and n first) 1292    1280     no
 *     do { } while (0) round the whole guarded if/else 1292    1280     no
 *         the last four: jump1 deletes the label before cse1 sees it
 *   2 the assignment in both arms
 *     if (who == &D_802902D8) n = X; else n = X;      1300     --      no
 *         8 words left: the address compare and a second load
 *     if (who == &D_802902D8) n = D_802902D8.X; else n = D_8029F978.X;
 *                                                     1304     --      no
 *     n = (who == &D_802902D8) ? X : X                1292    1280     no
 *     if (X != NULL) n = X; else n = X;               1292    1280     no
 *   3 a redundant re-test
 *     n = X; if (n != NULL) { body }                  1292    1280     no
 *     n = X; if (C) { body }                          1292    1280     no
 *     n = X; if (n == NULL) return; body              1292    1280     no
 *     NRM(s) ((s) != NULL ? (s)->unk04 : NULL), in the test and the body
 *                                                     1294     --      no
 *     PLANE(c, i) ((c) != NULL ? (c)->unk000[i] : NULL) in the test
 *                                                     1294     --      no
 *         both: the macro's own beqz on the record pointer is left
 *     n = X; if (n != NULL && who != NULL) { body }   1296     --      no
 *   4 a switch
 *     switch (unk044) { case 0: case 1: break; default: n = X; body }
 *                                                     1295     --      no
 *     n = X; switch (1) { case 1: body }              1292    1280     no
 *     n = X; switch (who == &D_802902D8) { case 0: case 1: body }
 *                                                     1301     --      no
 *   5 an || in the guard
 *     if (C || C) { n = X; body }                     1293     --      no
 *     if (C) { n = X; if (C || n != NULL) { body } }  1292    1280     no
 *     if (C || unk044 > 2) { n = X; body }            1296     --      no
 *     A && (X != NULL || X != NULL)                   1292    1280     no
 *   6 a compiled-out statement with control flow
 *     n = X; if (n == NULL) { PRINT(); }              1292    1280     no
 *     n = X; if (n == NULL || who == NULL) { PRINT(); } 1292  1280     no
 *     n = X; if (unk044 < 2 && n == NULL) { PRINT(); } 1292   1280     no
 *
 * What the round shows: a re-test or an empty conditional is folded or
 * deleted before cse1 ever scans the block, so its label never does the
 * work; a conditional that is not folded leaves its compare in the ROM; and
 * a real loop does make the normal block-local, exactly as predicted, but
 * stays a loop.  The construct wanted is one whose jumps survive cse1 and
 * are folded by cse2, which none of these is.  (unk04 is the second word of
 * Actor.unkCC and its first is a float, compared with -1.0f at 0x80164218,
 * so the normal is not an element of a pointer array to be looped over.)
 *
 * A SEVENTH FAMILY, 2026-12-07: THE COMPILER'S OWN INLINING.  src/
 * code_80147000.c turned out to be built -O3 (-finline-functions), and this
 * file is byte-identical under -O3 as it stands (notes/ALLC_MID_NOTES.md
 * section 7), so a `static` helper defined above this function would be
 * expanded here and leave no copy of itself.  An expansion gives each
 * parameter a pseudo of its own, copied where the call stands: exactly "a
 * second pseudo, copied from the tested value behind the unk044 >= 2
 * branch".  Three shapes were built under -O3 (this body carried into the
 * current tree first: 1292 built, 1280 in place, the same twelve rows):
 *   static void slope(Actor *who, Vec3f *n) { the body, its own sp30/sp40/d }
 *                                                     1290     --
 *       the expansion substitutes the constant &eye.unk34 into both calls
 *       (two `lui $a1` pairs, no $s1), which the ROM does not have: the body
 *       is NOT an expanded function.
 *   static Vec3f *ground(Actor *who) { A && N ? unk04 : NULL }, n = ground(who)
 *                                                     1294     --
 *   static s32 grounded(...) { return unk044 >= 2; } for C, in five spellings
 *       (if/return 1/return 0, the reverse, the comparison returned, ?:, and
 *       taking the Col *), at the first site and at both
 *                                                     1293 / 1294  --
 *       jump1 turns the two returns into a store-flag, so there is no label
 *       and the flag is materialised (slti / xori / beqz).
 * Not tried: a helper that takes n and does nothing the ROM shows (a
 * compiled-out check), which is the one shape left that both copies the
 * parameter at that spot and leaves a multiply-reached return label there.
 * The cse rule to beat is unchanged: the copy must not be merged back.
 *
 * WHAT THE ROM DECIDED, measured on the way here:
 *  - THE VECTOR MACRO.  The eye's position is read `0($s0)` for x and
 *    absolutely for y and z at 0x801635F0, 0x80163680, 0x80163768/94 and
 *    0x801637D8, and wholly absolutely at 0x80163B90, where it is used once.
 *    Direct members give 0x4/0x8($s0) and a build 11 words short.  What
 *    gives the ROM's is every operand taken as a pointer:
 *        #define VSUB(d, a, b) { (d)->x = (a)->x - (b)->x; ... }
 *        VSUB(&sp10, &D_8028F8E0.unk34, &D_8028F9C8.unk004.unk34);
 *    `(&obj.member)->x` is not `obj.member.x` to this compiler: the address
 *    is a pseudo, cse shares it within the extended block, and combine folds
 *    it back to an absolute access wherever it has one use -- which is why
 *    the camera's own position, the player's and unk134 are absolute and
 *    only the eye's, used at five sites, keeps a register.  Scored as the
 *    source of the pointer:
 *        VSUB as above, plain block                         1280
 *        VSUB with `Vec3f *a_ = (a), *b_ = (b);` inside     1280
 *        a block-local `Vec3f *e = &D_8028F8E0.unk34`       1280
 *        VSUB with a pointer for the destination as well    1278
 *        `static __inline void VSUB(Vec3f *, ...)`          1267, 3 words long
 *        VSUB as `do { ... } while (0)`                     1215, 5 short
 *    The first three are byte-identical here; the macro is the one that
 *    also explains src/code_8014A5C0.c (see below), and the same macro and
 *    a VADD for the sums are byte-neutral at every other vector statement
 *    of this function, in func_80165230 and in func_801648E0 (built).
 *  - 0x8016325C: the turn is `sp20.z = func_801494CC(...)` and
 *    `ABS(sp20.z)`, with no local.  Through the function-wide `a` the test
 *    and the negate use the copy in $f4 (2 rows): cse makes the ABS
 *    temporary canonical only when the value it copies is not used again
 *    later in the function.  A local of its own gives the ROM's too.
 *  - 0x8016384C: the turn back to unk150 is a variable of its own (`b`),
 *    in $f6 where the function-wide angle is in $f4 (6 rows), and
 *    `cam.unk158 = cam.unk150` is not the last of the four statements ahead
 *    of the call (6 rows; five of the 24 orders give the ROM, CHOICE of the
 *    one below).  The product `b * 3.0f` is inside the MIN, not assigned.
 *  - The two clamps of unk000 are `MIN(difference, lim)` with the
 *    difference written in place; the first distance `d` is a variable of
 *    its own; in the last arm the negated angle is `-a` in place.
 *  - 0x8028FB94 (unk1CC) is a member of the camera object: as a global of
 *    its own its store at 0x80163088 leaves its place between the three
 *    loads and the member stores.
 *
 * A LINE OF notes/func_8016A058/addrscan.py's OUTPUT THAT IS WRONG:
 *   "801642FC lwc1 -0x68($v1)  base 8028FB24 -> 8028FABC" (and the two
 *   stores at 0x80164314 / 0x8016434C).  $v1 is &D_8028FB90 at 0x801642FC:
 *   the `addiu $v1,$v1,-0x6C` at 0x80164258 is in the delay slot of a branch
 *   on the OTHER arm (the bc1f at 0x80164220 has already left).  The access
 *   is 0x8028FB28 (unk160).  Nothing in this function touches 0x8028FABC.
 *
 * The frame's eight bytes at 0x50..0x57($sp), which no instruction touches,
 * come out of this file without a declaration (cc1 reports vars= 72).
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The two actor sub-objects this file writes to (tags from include/structs.h;
 * only the members this file touches are named). */

/* A surface an actor touches; it opens with the plane's normal (src/
 * code_80165340.c has the rest of it). */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f unk00;
} Plane;

typedef struct ActCol {                        /* Actor.unkD8 */
    /* 0x000 */ Plane *unk000[4];
    /* 0x010 */ u8  pad010[0x34];
    /* 0x044 */ s32 unk044;         /* lw 0x44($v1) at 0x801633CC (func_80162FF8) */
    /* 0x048 */ u8  pad048[0x28];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ f32 unk074;
    /* 0x078 */ u8  pad078[0x113];
    /* 0x18B */ u8  unk18B;
} Col;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

extern s32    D_801EEB70;
extern s32    D_801EEB74;
extern s16    D_801EEB78;
extern f32    D_801EEB7C[];
/* Two u8 globals, not `u8 D_801EEBC8[2]`: func_801648E0 reads, decrements and
 * writes each back by absolute address (0x801649A0/D4, 0x80164A00/18); as an
 * array the first becomes `la $a0` and two 0($a0) (520/536). */
extern u8     D_801EEBC8;
extern u8     D_801EEBC9;

f32  sqrtf(f32);
f32  sinf(f32);
f32  cosf(f32);
f32  func_80147460(f32 y, f32 x);
/* Defined in src/code_80155B90.c as (Vec3f *, Poly **, Plat **, Ctx *). The
 * fourth argument here is the eye's Actor.unkD8, so that file's `Ctx` is the
 * collision record under another tag; the two out-parameters are not read. */
f32  func_8015B524(Vec3f *arg0, void **arg1, void **arg2, struct ActCol *arg3);
void func_80162D18(void);

extern u8  D_801EEBAC;
extern f32 D_801EEBB4;
extern f32 D_801EEBB8;
extern f32 D_801EEBBC;
extern f32 D_801EEBC0;
extern f32 D_801EEBC4;
extern f32 D_801EEC40;
extern s32 D_80290188[25];
void func_8016049C(Actor *arg0, f32 arg1, f32 arg2);
s32 func_80164428(void);
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define cam D_8028F9C8
#define eye D_8028F8E0

void func_80162FF8(void) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;
    Vec3f sp40;
    Actor *who = &D_802902D8;
    Plane *p = NULL;        /* THE CONSTRUCT THAT NEEDS THE RULING: never read */
    f32 a;
    f32 b;
    f32 d;
    f32 lim;
    f32 dist;
    f32 spd;

    if (D_801E7530[0].unk01 >= 0x2E) {
        return;
    }
    if (D_8028F9C8.unk1A4 != 1) {
        return;
    }
    if (D_8028F9C8.unk12C != 0) {
        D_8028F9C8.unk12C--;
        if (D_8028F9C8.unk12C == 0) {
            D_8028F9C8.unk1CC = 0;
            D_8028F9C8.unk100 = D_8028F9C8.unk104;
            D_8028F9C8.unk108 = D_8028F9C8.unk10C;
            D_8028F9C8.unk130 = D_8028F9C8.unk11C;
            D_8028F8E0.unk34 = D_8028F9C8.unk140;
            D_8028F9C8.unk004.unk34 = D_8028F9C8.unk110;
            D_8028F9C8.unk004.unk34.y = D_8028F9C8.unk0F0;
            if (D_8028F9C8.unk130 == 1) {
                D_8028F9C8.unk134 = D_8028F9C8.unk120;
            }
            if (D_8028F9C8.unk100 == &D_8029F978.unk34) {
                if (D_8029F978.unk2C != who) {
                    D_8028F9C8.unk100 = &who->unk34;
                    D_8028F9C8.unk108 = &who->unk58;
                }
            }
        }
    }
    if (D_801FAA90[D_80202218].unk036[13] != 0) {
        if (D_801EEBAC == 0) {
            D_801EEB78++;
            func_801793DC(0xDB, 100, 0x80, 100);
            if (D_801EEB78 >= 3) {
                D_801EEB78 = 0;
            }
        } else {
            func_801793DC(0x6F, 100, 0x80, 100);
        }
    }
    if (D_8028F9C8.unk16C != 0) {
        D_8028F9C8.unk16C--;
        sp20.x = sp20.y = sp20.z = 0.0f;
        sp20.z = func_801494CC(D_8028F9C8.unk170, D_8028F8E0.unk78.y);
        if (ABS(sp20.z) < 0.05) {
            D_8028F9C8.unk16C = 0;
        }
        sp20.z *= 5.0;
        func_801490AC(&sp20, &sp20, func_801496C8(D_8028F8E0.unk78.y - 1.570796327));
        D_8028F8E0.unk58.x += sp20.x;
        D_8028F8E0.unk58.y += sp20.y;
        D_8028F8E0.unk58.z += sp20.z;
    }
    if (D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 5 || D_802902D8.unkD4->unk04 == 0x14) {
        who = &D_8029F978;
    }
    if (D_8028F9C8.unk130 == 0 && D_8028F9C8.unk12C == 0 && D_8028F9C8.unk1A8 == 0) {
        if (D_8028F9C8.unk168 != 0 && D_80290188[8] == 0) {
            if (who->unkD8->unk000[0] != NULL && who->unkCC->unk04 != NULL) {
                if (who->unkD8->unk044 >= 2) {
                    p = who->unkCC->unk04;
                    sp40.x = sp40.z = 0.0f;
                    sp40.y = 1.0f;
                    sp30.x = who->unk34.x + sp40.x;
                    sp30.y = who->unk34.y + sp40.y;
                    sp30.z = who->unk34.z + sp40.z;
                    d = func_80148E48(&sp30, &D_8028F8E0.unk34);
                    sp30.x = p->unk00.x + who->unk34.x;
                    sp30.y = p->unk00.y + who->unk34.y;
                    sp30.z = p->unk00.z + who->unk34.z;
                    D_801EEBC4 = (func_80148E48(&sp30, &D_8028F8E0.unk34) - d) * 15.0f;
                    if (D_801EEBC4 >= 0.0f) {
                        D_801EEBC4 = MIN(9.0f, D_801EEBC4);
                    } else {
                        D_801EEBC4 = MAX(D_801EEBC4, -6.0f);
                    }
                }
            } else if (who->unkD8->unk044 >= 2) {
                D_801EEBC4 = 0.0f;
            }
        } else {
            D_801EEBC4 = 0.0f;
        }
        D_8028F9C8.unk0F8 = (D_801EEBC4 + 3.0f) * 10.0f * D_801EEC40 / 0.05;
        D_8028F9C8.unk0F8 += D_8028F9C8.unk160;
        lim = 5.0f;
        if (D_801E7530[0].unk01 == 0x28) {
            lim = 50.0f;
        }
        if (D_8028F9C8.unk000 > D_8028F9C8.unk15C + 1.0f) {
            D_8028F9C8.unk000 -= MIN(D_8028F9C8.unk000 - D_8028F9C8.unk15C, lim);
        } else if (D_8028F9C8.unk000 < D_8028F9C8.unk15C - 1.0f) {
            D_8028F9C8.unk000 += MIN(D_8028F9C8.unk15C - D_8028F9C8.unk000, lim);
        }
    }
    VSUB(&sp10, &D_8028F8E0.unk34, &D_8028F9C8.unk004.unk34);
    a = func_80147460(sp10.x, sp10.z);
    D_8028F9C8.unk1C0 = D_8028F8E0.unk78.y;
    D_8028F8E0.unk78.y = func_801496C8(a + 3.141592654);
    if (D_8028F9C8.unk130 == 1) {
        VSUB(&sp10, &D_8028F8E0.unk34, &D_8028F9C8.unk134);
        D_8028F9C8.unk0F8 = 0.0f;
        sp10.x *= 0.25;
        sp10.y *= 0.25;
        sp10.z *= 0.25;
        sp10.y += sp10.y;
        if (sp10.x * sp10.x + sp10.y * sp10.y + sp10.z * sp10.z > 400.0f) {
            func_80149568(&sp10);
            sp10.x *= 20.0f;
            sp10.y *= 20.0f;
            sp10.z *= 20.0f;
        }
        VSUB(&D_8028F8E0.unk34, &D_8028F8E0.unk34, &sp10);
    } else if (D_8028F9C8.unk12C == 0) {
        if (D_8028F9C8.unk14C == 1) {
            D_8028F9C8.unk158 = D_8028F9C8.unk150;
            VSUB(&sp20, &D_802902D8.unk34, &D_8028F8E0.unk34);
            b = func_801494CC(func_801496C8(func_80147460(sp20.x, sp20.z)), D_8028F9C8.unk150);
            if (b > 0.01) {
                sp20.x = sp20.y = sp20.z = 0.0f;
                sp20.z = MIN(D_8028F9C8.unk154, b * 3.0f) * 10.0f;
                func_801490AC(&sp20, &sp20, func_801496C8(D_8028F8E0.unk78.y + 1.570796327));
                D_8028F8E0.unk58.x += sp20.x;
                D_8028F8E0.unk58.y += sp20.y;
                D_8028F8E0.unk58.z += sp20.z;
            } else if (b < -0.01) {
                sp20.x = sp20.y = sp20.z = 0.0f;
                sp20.z = MIN(D_8028F9C8.unk154, -b * 3.0f) * 10.0f;
                func_801490AC(&sp20, &sp20, func_801496C8(D_8028F8E0.unk78.y - 1.570796327));
                D_8028F8E0.unk58.x += sp20.x;
                D_8028F8E0.unk58.y += sp20.y;
                D_8028F8E0.unk58.z += sp20.z;
            }
        }
        dist = sqrtf(sp10.x * sp10.x + sp10.z * sp10.z);
        spd = 10.0f;
        if (D_801E7530[0].unk01 == 0x28 && D_801E7530[0].unk12 == 0) {
            spd = 100.0f;
        }
        D_8028F8E0.unkD0->unk08 = spd * 2.0f;
        if (dist > D_8028F9C8.unk000 + D_801EEC40 * 10.0f / 0.05) {
            func_8016049C(&D_8028F8E0, MIN((dist - (D_8028F9C8.unk000 + D_801EEC40 * 10.0f / 0.05)) / 2.0, spd), D_8028F8E0.unkD0->unk08);
        }
        if (dist < D_8028F9C8.unk000 - D_801EEC40 * 10.0f / 0.05) {
            func_8016049C(&D_8028F8E0, -MIN((D_8028F9C8.unk000 - D_801EEC40 * 10.0f / 0.05 - dist) / 2.0, spd), D_8028F8E0.unkD0->unk08);
        }
        D_8028F9C8.unk1A8 = func_80164428();
        if (D_8028F9C8.unk1AC == 0) {
            sp20.x = D_8028F9C8.unk100->x - D_8028F8E0.unk34.x;
            sp20.y = D_8028F9C8.unk100->y - D_8028F8E0.unk34.y;
            sp20.z = D_8028F9C8.unk100->z - D_8028F8E0.unk34.z;
            D_8028F9C8.unk158 = func_801496C8(func_80147460(sp20.x, sp20.z));
            if (D_8028F9C8.unk14C == 0) {
                if (D_8028F9C8.unk1A8 == 0 && D_801EC7D2 == 0 &&
                    sqrtf(D_802902D8.unk58.x * D_802902D8.unk58.x + D_802902D8.unk58.z * D_802902D8.unk58.z) > D_801EEBB4 &&
                    D_802902D8.unkD4->unk04 != 0x1D) {
                    a = func_801494CC(D_8028F8E0.unk78.y, func_801496C8(D_802902D8.unk78.y));
                    if (ABS(a) > D_801EEBBC && ABS(a) < 3.141592654 - D_801EEBBC) {
                        if (ABS(a) < 1.570796327) {
                            D_801EEBC0 = ABS(a / 1.570796327);
                        }
                        if (ABS(a) > 1.570796327) {
                            D_801EEBC0 = (3.141592654 - ABS(a)) / 1.570796327;
                        }
                        D_801EEBC0 = ABS(D_801EEBC0);
                        D_801EEBC0 = D_801EEBC0 * D_801EEB7C[D_801EEB78];
                        if (a > 0.0f) {
                            sp20.x = sp20.y = sp20.z = 0.0f;
                            sp20.z = D_801EEBB8 * sqrtf(D_802902D8.unk58.x * D_802902D8.unk58.x + D_802902D8.unk58.z * D_802902D8.unk58.z) * D_801EEBC0;
                            func_801490AC(&sp20, &sp20, func_801496C8(D_8028F8E0.unk78.y + 1.570796327));
                            D_8028F8E0.unk58.x += sp20.x;
                            D_8028F8E0.unk58.y += sp20.y;
                            D_8028F8E0.unk58.z += sp20.z;
                        } else {
                            sp20.x = sp20.y = sp20.z = 0.0f;
                            sp20.z = D_801EEBB8 * sqrtf(D_802902D8.unk58.x * D_802902D8.unk58.x + D_802902D8.unk58.z * D_802902D8.unk58.z) * D_801EEBC0;
                            func_801490AC(&sp20, &sp20, func_801496C8(D_8028F8E0.unk78.y - 1.570796327));
                            D_8028F8E0.unk58.x += sp20.x;
                            D_8028F8E0.unk58.y += sp20.y;
                            D_8028F8E0.unk58.z += sp20.z;
                        }
                    }
                }
                if (D_8028F9C8.unk14C == 0 && D_8028F9C8.unk164 != 0 && D_8028F9C8.unk1A8 == 0 &&
                    D_801FAA90[D_80202218].unk004 == 0.0f) {
                    a = func_801494CC(D_8028F8E0.unk78.y, func_801496C8(D_802902D8.unk78.y));
                    if (a > 0.0f) {
                        sp20.x = sp20.y = sp20.z = 0.0f;
                        if (a > 0.2) {
                            sp20.z = 2.0f;
                        } else {
                            sp20.z = a * 10.0;
                        }
                        func_801490AC(&sp20, &sp20, func_801496C8(D_8028F8E0.unk78.y + 1.570796327));
                        D_8028F8E0.unk58.x += sp20.x;
                        D_8028F8E0.unk58.y += sp20.y;
                        D_8028F8E0.unk58.z += sp20.z;
                    } else {
                        sp20.x = sp20.y = sp20.z = 0.0f;
                        if (-a > 0.2) {
                            sp20.z = 2.0f;
                        } else {
                            sp20.z = -a * 10.0;
                        }
                        func_801490AC(&sp20, &sp20, func_801496C8(D_8028F8E0.unk78.y - 1.570796327));
                        D_8028F8E0.unk58.x += sp20.x;
                        D_8028F8E0.unk58.y += sp20.y;
                        D_8028F8E0.unk58.z += sp20.z;
                    }
                }
            }
        }
    }
    if (D_8028F9C8.unk12C == 0 && D_8028F9C8.unk1A8 == 0 && D_8028F9C8.unk130 == 0) {
        sp10.y -= D_8028F9C8.unk000 / 3.0f + D_8028F9C8.unk0F8;
        D_8028F8E0.unk58.y -= sp10.y / 8.0f;
    }
    if (D_8028F9C8.unk1C8 != 0) {
        if (D_802902D8.unkCC->unk00 == -1.0f) {
            D_8028F9C8.unk15C = MAX(10.0, D_8028F9C8.unk15C / 2.0);
            if (D_8028F9C8.unk160 < 100.0f) {
                D_8028F9C8.unk160 = 100.0f;
            } else {
                D_8028F9C8.unk160 = MIN(D_8028F9C8.unk160 * 1.3, 500.0);
            }
            if (D_8028F8E0.unk58.y < 0.0f) {
                D_8028F8E0.unk58.y = 0.0f;
            }
        } else {
            if (D_8028F9C8.unk160 < 10.0f) {
                D_8028F9C8.unk160 = 10.0f;
            } else {
                D_8028F9C8.unk160 = MIN(D_8028F9C8.unk160 * 1.05, 500.0);
            }
        }
        D_8028F9C8.unk1C8++;
    } else {
        D_8028F9C8.unk160 = (f32)D_801EEB70;
        D_8028F9C8.unk15C = (f32)D_801EEB74 * D_801EEB7C[D_801EEB78];
    }
    if (D_8028F9C8.unk16C == 0) {
        D_8028F9C8.unk1B0 = D_8028F9C8.unk1AC;
        D_8028F9C8.unk1AC = 0;
        D_8028F9C8.unk14C = 0;
        D_8028F9C8.unk130 = 0;
        D_8028F9C8.unk168 = 1;
    }
    D_8028F9C8.unk168 = 1;
}
