/* func_80162FF8 -- src/code_80162BE0.c, the camera's per-frame update.
 * 1280 of 1292 words in place; the build is the ROM's length (1292) and its
 * pool is byte-identical to the ROM's 0x801074FC..0x80107678.
 *
 * Measured standalone with notes/code_8010E0D0/cc.sh (cc1-sn0001 -O2 -G0,
 * fixup_asm, as -O1) and a comparison that resolves relocations as
 * notes/code_8010E0D0/rcmp.py does and compares branch offsets in full.  NOT
 * linked: the function is a pragma in the tree.
 *
 * THE 12 ROWS THAT DIFFER are one fact, three register names at
 * 0x801633C0..0x8016345C.  Left the ROM, right this file:
 *
 *   801633C0 lw          $s0, 0x4($v0)                | lw          $s2, 0x4($v0)
 *   801633C4 beqz        $s0, . + 4 + (0x44 << 2)     | beqz        $s2, . + 4 + (0x44 << 2)
 *   801633D8 addiu       $s2, $sp, 0x30               | addiu       $s1, $sp, 0x30
 *   80163414 addu        $a0, $s2, $zero              | addu        $a0, $s1, $zero
 *   80163418 lui         $s1, 0x8029                  | lui         $s0, 0x8029
 *   8016341C addiu       $s1, $s1, -0x6EC             | addiu       $s0, $s0, -0x6EC
 *   80163420 addu        $a1, $s1, $zero              | addu        $a1, $s0, $zero
 *   8016342C lwc1        $f2, 0x0($s0)                | lwc1        $f2, 0x0($s2)
 *   8016343C lwc1        $f2, 0x4($s0)                | lwc1        $f2, 0x4($s2)
 *   8016344C lwc1        $f4, 0x8($s0)                | lwc1        $f4, 0x8($s2)
 *   80163458 addu        $a0, $s2, $zero              | addu        $a0, $s1, $zero
 *   8016345C addu        $a1, $s1, $zero              | addu        $a1, $s0, $zero
 *
 * The ROM has the ground normal `n` in $s0, &D_8028F8E0.unk34 in $s1 and
 * &sp30 in $s2 (and `who` in $s3); here they are $s2, $s0, $s1.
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

/* Declarations as in src/code_80162BE0.c at a42e402, plus what this function
 * alone needs (from "typedef struct ActShad" down; Pad190 gains unk043). */
typedef struct Camera {
    /* 0x000 */ f32   unk000;
    /* 0x004 */ Actor unk004;
    /* 0x0E8 */ f32   unk0E8;
    /* 0x0EC */ f32   unk0EC;
    /* 0x0F0 */ f32   unk0F0;
    /* 0x0F4 */ f32   unk0F4;
    /* 0x0F8 */ f32   unk0F8;
    /* 0x0FC */ s32   unk0FC;
    /* 0x100 */ Vec3f *unk100;
    /* 0x104 */ Vec3f *unk104;
    /* 0x108 */ Vec3f *unk108;
    /* 0x10C */ Vec3f *unk10C;
    /* 0x110 */ Vec3f unk110;
    /* 0x11C */ s32   unk11C;
    /* 0x120 */ Vec3f unk120;
    /* 0x12C */ s32   unk12C;
    /* 0x130 */ s32   unk130;
    /* 0x134 */ Vec3f unk134;
    /* 0x140 */ Vec3f unk140;
    /* 0x14C */ s32   unk14C;
    /* 0x150 */ f32   unk150;
    /* 0x154 */ f32   unk154;
    /* 0x158 */ f32   unk158;
    /* 0x15C */ f32   unk15C;
    /* 0x160 */ f32   unk160;
    /* 0x164 */ s32   unk164;
    /* 0x168 */ s32   unk168;
    /* 0x16C */ s16   unk16C;
    /* 0x170 */ f32   unk170;
    /* 0x174 */ f32   unk174;
    /* 0x178 */ u8    unk178[0x10];
    /* 0x188 */ f32   unk188[4];
    /* 0x198 */ f32   unk198;
    /* 0x19C */ f32   unk19C;
    /* 0x1A0 */ s32   unk1A0;
    /* 0x1A4 */ s32   unk1A4;
    /* 0x1A8 */ s32   unk1A8;
    /* 0x1AC */ s32   unk1AC;
    /* 0x1B0 */ s32   unk1B0;
    /* 0x1B4 */ s32   unk1B4;
    /* 0x1B8 */ s32   unk1B8;
    /* 0x1BC */ f32   unk1BC;
    /* 0x1C0 */ f32   unk1C0;
    /* 0x1C4 */ f32   unk1C4;
    /* 0x1C8 */ s16   unk1C8;
    /* 0x1CC */ s32   unk1CC;
} Camera;

/* The two actor sub-objects this file writes to (tags from include/structs.h;
 * only the members this file touches are named). */
typedef struct ActBeh {                        /* Actor.unkD0 */
    /* 0x00 */ u8  pad00[8];
    /* 0x08 */ f32 unk08;
    /* 0x0C */ u8  pad0C[0xC];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ u8  unk24;
    /* 0x25 */ u8  pad25[3];
    /* 0x28 */ f32 unk28;
} Beh;

/* A surface an actor touches; it opens with the plane's normal (src/
 * code_80165340.c has the rest of it). */
typedef struct Plane {
    /* 0x00 */ Vec3f unk00;
} Plane;

typedef struct ActCol {                        /* Actor.unkD8 */
    /* 0x000 */ Plane *unk000[4];
    /* 0x010 */ u8  pad010[0x34];
    /* 0x044 */ s32 unk044;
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

/* One controller's state: D_801FAA90[D_80202218], 0x190 bytes (func_801648E0
 * scales the index by 400 at 0x801649D8). Five other files have a type of
 * this name. Where they overlap this one they agree: unk004 is the f32 of
 * src/code_80165340.c's (it is what gives both the alignment of 4;
 * func_80162FF8 reads it, lwc1 at 0x80163FF4), and every other member named
 * here lies in that file's padding, as its named bytes lie in this one's.
 * src/code_8011AB30.c and src/code_801B7B40.c name two s16 at +0 and +2
 * (inside pad000 here); src/code_8010E0D0.c and src/code_8011C7F0.c declare
 * the same array from 0x801FAA92, two bytes up, with their members shifted
 * to match. unk024/unk025 are the two buttons func_801648E0 swings the eye
 * with; unk06A/unk06B are set to hold them off. */
typedef struct Pad190 {
    /* 0x000 */ u8  pad000[4];
    /* 0x004 */ f32 unk004;
    /* 0x008 */ u8  pad008[0x1C];
    /* 0x024 */ u8  unk024;     /* lbu D_801FAAB4 at 0x80164A88 */
    /* 0x025 */ u8  unk025;     /* lbu D_801FAAB5 at 0x80164A74 */
    /* 0x026 */ u8  pad026[0x1D];
    /* 0x043 */ u8  unk043;
    /* 0x044 */ u8  pad044[0x26];
    /* 0x06A */ u8  unk06A;     /* sb D_801FAAFA at 0x801649F8 */
    /* 0x06B */ u8  unk06B;     /* sb D_801FAAFB at 0x80164A3C */
    /* 0x06C */ u8  pad06C[0x124];
} Pad190;                                      /* 0x190 */

extern s32    D_801EEB70;
extern s32    D_801EEB74;
extern s16    D_801EEB78;
extern f32    D_801EEB7C[];
/* Two u8 globals, not `u8 D_801EEBC8[2]`: func_801648E0 reads, decrements and
 * writes each back by absolute address (0x801649A0/D4, 0x80164A00/18); as an
 * array the first becomes `la $a0` and two 0($a0) (520/536). */
extern u8     D_801EEBC8;
extern u8     D_801EEBC9;
extern Pad190 D_801FAA90[];
extern Camera D_8028F9C8;
extern Actor  D_802902D8;
extern Actor  D_8029F978;

f32  sqrtf(f32);
f32  sinf(f32);
f32  cosf(f32);
f32  func_80147460(f32 y, f32 x);
void func_801364D0(void);
void func_801492D4(Vec3f *v);
/* Defined in src/code_80155B90.c as (Vec3f *, Poly **, Plat **, Ctx *). The
 * fourth argument here is the eye's Actor.unkD8, so that file's `Ctx` is the
 * collision record under another tag; the two out-parameters are not read. */
f32  func_8015B524(Vec3f *arg0, void **arg1, void **arg2, struct ActCol *arg3);
void func_80162D18(void);
void func_80173CE8(s16 arg0);

typedef struct ActShad {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ Vec3f *unk04;
} Shad;
typedef struct ActStats {
    /* 0x00 */ u8  pad00[4];
    /* 0x04 */ s16 unk04;
} Stats;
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

#define VSUB(d, a, b) { (d)->x = (a)->x - (b)->x; (d)->y = (a)->y - (b)->y; (d)->z = (a)->z - (b)->z; }
void func_80162FF8(void) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;
    Vec3f sp40;
    Actor *who = &D_802902D8;
    Vec3f *n;
    f32 a;
    f32 b;
    f32 d;
    f32 lim;
    f32 dist;
    f32 spd;

    if (D_801E7530[0].unk01 >= 0x2E) {
        return;
    }
    if (cam.unk1A4 != 1) {
        return;
    }
    if (cam.unk12C != 0) {
        cam.unk12C--;
        if (cam.unk12C == 0) {
            cam.unk1CC = 0;
            cam.unk100 = cam.unk104;
            cam.unk108 = cam.unk10C;
            cam.unk130 = cam.unk11C;
            eye.unk34 = cam.unk140;
            cam.unk004.unk34 = cam.unk110;
            cam.unk004.unk34.y = cam.unk0F0;
            if (cam.unk130 == 1) {
                cam.unk134 = cam.unk120;
            }
            if (cam.unk100 == &D_8029F978.unk34) {
                if (D_8029F978.unk2C != who) {
                    cam.unk100 = &who->unk34;
                    cam.unk108 = &who->unk58;
                }
            }
        }
    }
    if (D_801FAA90[D_80202218].unk043 != 0) {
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
    if (cam.unk16C != 0) {
        cam.unk16C--;
        sp20.x = sp20.y = sp20.z = 0.0f;
        sp20.z = func_801494CC(cam.unk170, eye.unk78[1]);
        if (ABS(sp20.z) < 0.05) {
            cam.unk16C = 0;
        }
        sp20.z *= 5.0;
        func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] - 1.570796327));
        eye.unk58.x += sp20.x;
        eye.unk58.y += sp20.y;
        eye.unk58.z += sp20.z;
    }
    if (D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 5 || D_802902D8.unkD4->unk04 == 0x14) {
        who = &D_8029F978;
    }
    if (cam.unk130 == 0 && cam.unk12C == 0 && cam.unk1A8 == 0) {
        if (cam.unk168 != 0 && D_80290188[8] == 0) {
            if (who->unkD8->unk000[0] != NULL && who->unkCC->unk04 != NULL) {
                if (who->unkD8->unk044 >= 2) {
                    n = who->unkCC->unk04;
                    sp40.x = sp40.z = 0.0f;
                    sp40.y = 1.0f;
                    sp30.x = who->unk34.x + sp40.x;
                    sp30.y = who->unk34.y + sp40.y;
                    sp30.z = who->unk34.z + sp40.z;
                    d = func_80148E48(&sp30, &eye.unk34);
                    sp30.x = n->x + who->unk34.x;
                    sp30.y = n->y + who->unk34.y;
                    sp30.z = n->z + who->unk34.z;
                    D_801EEBC4 = (func_80148E48(&sp30, &eye.unk34) - d) * 15.0f;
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
        cam.unk0F8 = (D_801EEBC4 + 3.0f) * 10.0f * D_801EEC40 / 0.05;
        cam.unk0F8 += cam.unk160;
        lim = 5.0f;
        if (D_801E7530[0].unk01 == 0x28) {
            lim = 50.0f;
        }
        if (cam.unk000 > cam.unk15C + 1.0f) {
            cam.unk000 -= MIN(cam.unk000 - cam.unk15C, lim);
        } else if (cam.unk000 < cam.unk15C - 1.0f) {
            cam.unk000 += MIN(cam.unk15C - cam.unk000, lim);
        }
    }
    VSUB(&sp10, &eye.unk34, &cam.unk004.unk34);
    a = func_80147460(sp10.x, sp10.z);
    cam.unk1C0 = eye.unk78[1];
    eye.unk78[1] = func_801496C8(a + 3.141592654);
    if (cam.unk130 == 1) {
        VSUB(&sp10, &eye.unk34, &cam.unk134);
        cam.unk0F8 = 0.0f;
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
        VSUB(&eye.unk34, &eye.unk34, &sp10);
    } else {
        if (cam.unk12C != 0) {
            goto skip;
        }
        if (cam.unk14C == 1) {
            cam.unk158 = cam.unk150;
            VSUB(&sp20, &D_802902D8.unk34, &eye.unk34);
            b = func_801494CC(func_801496C8(func_80147460(sp20.x, sp20.z)), cam.unk150);
            if (b > 0.01) {
                sp20.x = sp20.y = sp20.z = 0.0f;
                sp20.z = MIN(cam.unk154, b * 3.0f) * 10.0f;
                func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] + 1.570796327));
                eye.unk58.x += sp20.x;
                eye.unk58.y += sp20.y;
                eye.unk58.z += sp20.z;
            } else if (b < -0.01) {
                sp20.x = sp20.y = sp20.z = 0.0f;
                sp20.z = MIN(cam.unk154, -b * 3.0f) * 10.0f;
                func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] - 1.570796327));
                eye.unk58.x += sp20.x;
                eye.unk58.y += sp20.y;
                eye.unk58.z += sp20.z;
            }
        }
        dist = sqrtf(sp10.x * sp10.x + sp10.z * sp10.z);
        spd = 10.0f;
        if (D_801E7530[0].unk01 == 0x28 && D_801E7530[0].unk12 == 0) {
            spd = 100.0f;
        }
        eye.unkD0->unk08 = spd * 2.0f;
        if (dist > cam.unk000 + D_801EEC40 * 10.0f / 0.05) {
            func_8016049C(&eye, MIN((dist - (cam.unk000 + D_801EEC40 * 10.0f / 0.05)) / 2.0, spd), eye.unkD0->unk08);
        }
        if (dist < cam.unk000 - D_801EEC40 * 10.0f / 0.05) {
            func_8016049C(&eye, -MIN((cam.unk000 - D_801EEC40 * 10.0f / 0.05 - dist) / 2.0, spd), eye.unkD0->unk08);
        }
        cam.unk1A8 = func_80164428();
        if (cam.unk1AC == 0) {
            sp20.x = cam.unk100->x - eye.unk34.x;
            sp20.y = cam.unk100->y - eye.unk34.y;
            sp20.z = cam.unk100->z - eye.unk34.z;
            cam.unk158 = func_801496C8(func_80147460(sp20.x, sp20.z));
            if (cam.unk14C == 0) {
                if (cam.unk1A8 == 0 && D_801EC7D2 == 0 &&
                    sqrtf(D_802902D8.unk58.x * D_802902D8.unk58.x + D_802902D8.unk58.z * D_802902D8.unk58.z) > D_801EEBB4 &&
                    D_802902D8.unkD4->unk04 != 0x1D) {
                    a = func_801494CC(eye.unk78[1], func_801496C8(D_802902D8.unk78[1]));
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
                            func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] + 1.570796327));
                            eye.unk58.x += sp20.x;
                            eye.unk58.y += sp20.y;
                            eye.unk58.z += sp20.z;
                        } else {
                            sp20.x = sp20.y = sp20.z = 0.0f;
                            sp20.z = D_801EEBB8 * sqrtf(D_802902D8.unk58.x * D_802902D8.unk58.x + D_802902D8.unk58.z * D_802902D8.unk58.z) * D_801EEBC0;
                            func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] - 1.570796327));
                            eye.unk58.x += sp20.x;
                            eye.unk58.y += sp20.y;
                            eye.unk58.z += sp20.z;
                        }
                    }
                }
                if (cam.unk14C == 0 && cam.unk164 != 0 && cam.unk1A8 == 0 &&
                    D_801FAA90[D_80202218].unk004 == 0.0f) {
                    a = func_801494CC(eye.unk78[1], func_801496C8(D_802902D8.unk78[1]));
                    if (a > 0.0f) {
                        sp20.x = sp20.y = sp20.z = 0.0f;
                        if (a > 0.2) {
                            sp20.z = 2.0f;
                        } else {
                            sp20.z = a * 10.0;
                        }
                        func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] + 1.570796327));
                        eye.unk58.x += sp20.x;
                        eye.unk58.y += sp20.y;
                        eye.unk58.z += sp20.z;
                    } else {
                        sp20.x = sp20.y = sp20.z = 0.0f;
                        if (-a > 0.2) {
                            sp20.z = 2.0f;
                        } else {
                            sp20.z = -a * 10.0;
                        }
                        func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] - 1.570796327));
                        eye.unk58.x += sp20.x;
                        eye.unk58.y += sp20.y;
                        eye.unk58.z += sp20.z;
                    }
                }
            }
        }
    }
    if (cam.unk12C == 0 && cam.unk1A8 == 0 && cam.unk130 == 0) {
        sp10.y -= cam.unk000 / 3.0f + cam.unk0F8;
        eye.unk58.y -= sp10.y / 8.0f;
    }
skip:
    if (cam.unk1C8 != 0) {
        if (D_802902D8.unkCC->unk00 == -1.0f) {
            cam.unk15C = MAX(10.0, cam.unk15C / 2.0);
            if (cam.unk160 < 100.0f) {
                cam.unk160 = 100.0f;
            } else {
                cam.unk160 = MIN(cam.unk160 * 1.3, 500.0);
            }
            if (eye.unk58.y < 0.0f) {
                eye.unk58.y = 0.0f;
            }
        } else {
            if (cam.unk160 < 10.0f) {
                cam.unk160 = 10.0f;
            } else {
                cam.unk160 = MIN(cam.unk160 * 1.05, 500.0);
            }
        }
        cam.unk1C8++;
    } else {
        cam.unk160 = (f32)D_801EEB70;
        cam.unk15C = (f32)D_801EEB74 * D_801EEB7C[D_801EEB78];
    }
    if (cam.unk16C == 0) {
        cam.unk1B0 = cam.unk1AC;
        cam.unk1AC = 0;
        cam.unk14C = 0;
        cam.unk130 = 0;
        cam.unk168 = 1;
    }
    cam.unk168 = 1;
}
