#ifndef STRUCTS_H
#define STRUCTS_H

/* The game's shared types, each defined once.
 *
 * LAYOUT OF include/ (the SDK's own headers are PR/ and the libc ones):
 *
 *   common.h     the scalar typedefs; the SDK sources include it too
 *   structs.h    types more than one game file uses        (this file)
 *   functions.h  prototypes of the game's functions
 *   variables.h  the game's globals
 *
 * Three files because a prototype and a global both need the types and
 * nothing else needs anything: structs.h is at the bottom and the other two
 * include it. It is the layout the other N64 decompilations use, so the next
 * reader knows where to look. The game files include all three after
 * common.h; the SDK directories include none of them (the SDK has types named
 * Gfx, Vtx, Mtx and Sprite of its own, and so do several game files).
 *
 * WHAT MAY BE HERE. A type is here only when every file that used to define
 * it has been compared field by field (notes/reconcile/inventory_structs.md)
 * and each file's object is byte-identical with the shared definition (make
 * objcheck). A member that code reads or writes is named; a member no matched
 * function touches is padding and says so. Where two files disagreed and the
 * ROM decided, the comment at the member cites the instruction; where it did
 * not, the comment says CHOICE.
 *
 * WHAT MAY NOT. No object base or extent that the ROM does not show. Where a
 * base is "A or B, the ROM does not say", that is what the comment says.
 *
 * A name here cannot be redefined by a .c (this cc1 rejects even an identical
 * second typedef), so types private to one file keep living in that file,
 * under names that do not collide with these.
 */

#include "common.h"

/* ---- basic value types -------------------------------------------------- */

/* Three floats. The vector type of the maths functions in code_80147000.c
 * (func_80148EBC distance, func_80149374 add, func_801499A0 rotate, ...) and
 * of every position, velocity and scale in the game's objects.
 * CHOICE of name: 12 files called it Vec3f and 10 Vec3 (one V3), all with
 * members x, y, z; Vec3f is the maths file's own. */
typedef struct Vec3f {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
} Vec3f; /* 0xC */

/* A quaternion, (x, y, z) the vector part and w the scalar part: what
 * func_801488C0 multiplies, func_801499A0 rotates a Vec3f by and
 * func_8015C350 / func_801484F0 turn into a matrix. func_80148C3C also reads
 * an axis-angle through it (axis in x/y/z, angle in w). Every actor record
 * has two, at +0x9C and +0xAC.
 * CHOICE of name: nine files called it Quat and five Vec4f; Quat is the maths
 * file's. Four of the nine named the members unk00..unk0C; x/y/z/w are the
 * maths file's, whose code is the only code that tells them apart. */
typedef struct Quat {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
    /* 0xC */ f32 w;
} Quat; /* 0x10 */

/* ---- the actor record ---------------------------------------------------- */

/* The sub-objects func_80142700 (code_801425D0.c) hangs off an actor, one per
 * flag bit. The ROM names them in the strings it passes to the allocator and
 * gives their sizes in the same calls:
 *
 *   +0xD0  "ActBeh%d"   0x50 bytes      +0xCC  "Act_Shad"   0x58 bytes
 *   +0xD8  "ActCol%d"   0x18C bytes     +0xD4  "Act_Stats"  0x34 bytes
 *   +0xDC  "Act_Anim"   0x50 bytes
 *
 * +0xC8 is the model handle; nothing in the ROM names it.
 *
 * NOT RECONCILED YET. Each is declared here by tag only. Every file that
 * looks inside one defines the members it needs itself, under that tag
 * (`typedef struct ActStats { ... } Mode;`), so the files agree on WHICH
 * object hangs at which offset and not yet on its layout; the definitions,
 * side by side, are in notes/reconcile/inventory_classes.md. Moving one of
 * them here is a step of its own. */
struct ActSkel;
struct ActShad;
struct ActBeh;
struct ActStats;
struct ActCol;
struct ActAnim;

/* +0xE0: the actor's collision planes, an array. The ROM names it too:
 * func_80182F64 (code_80182090.c) allocates `numPolys * 0x78` bytes for it
 * under the tag "Obj_Planes", so one element is 0x78 bytes. Declared by tag
 * like the six above, and for the same reason. */
struct ObjPlane;

/* One actor: the player, the ball, the camera's and the scene's own records,
 * every enemy and prop. 0xE4 bytes: func_80142A10 (code_801425D0.c) steps
 * through D_80297940[] and D_8029F5D8[] with `addiu $s0,$s0,0xE4` at
 * 0x80142F38. The ROM calls it "Actor" (the strings at 0x80108E08).
 *
 * The files called it Actor (seven), Scene, World, Ent, Cam, Unk300's first
 * 0xE4 bytes and more; notes/reconcile/inventory_classes.md has the list and
 * how each was linked. A member is named here when some file's matched code
 * reads or writes it, and the files after each member are the ones that do.
 * Bytes no matched function touches are padding.
 *
 * WHERE THE FILES DISAGREED:
 *  - unk00 and unk28 are full words: func_80142A10 clears one with
 *    `sw $zero` and ORs 4 into the other with lw/ori/sw.
 *  - unk18 is an f32 here (the culling test reads a float). func_801431AC
 *    in code_801425D0.c walks the same records through a second view, its
 *    local `Obj` (0x120 bytes), in which +0x18 is STORED as an s32 by the
 *    render pass. Both are matched code. Not reconciled: that view is still
 *    local to that file, and whether the original had a union there, a cast
 *    or two structs is open.
 *  - unk22 was u8 in code_801425D0.c and code_80191120.c, which only store
 *    to it; s8 is from `lb 0x22($v0)` in func_8016A058.
 *  - unk28 was s32 in five files and u32 in five. u32: CHOICE, no matched
 *    function does anything to it that tells the two apart.
 *  - unk34, unk58 and unkBC were three separate f32 in the files that only
 *    touch one axis at a time and a vector in the files that pass them to
 *    the vector functions; the vector is the wider claim and the proven one.
 *  - unk78 is an array because func_8015C350 takes it as `f32 *` and
 *    code_8015C350.c indexes it with a variable. unk84 is a Vec3f because
 *    func_8016A058 copies it as one aggregate (three lw/sw, case 36).
 *    CHOICE, and the ROM does not make it: func_80160228 (code_8015C350.c)
 *    indexes unk84 with a variable too, beside unk78, and is byte-identical
 *    as `unk84[i]` on an array and as `(&p->unk84.x)[i]` on this Vec3f
 *    (measured). One of the two files has an awkward line whichever it is.
 *
 *  - unkAC is a Quat because code_8015C350.c reads .x/.y/.z/.w and hands
 *    it to func_80148C3C. CHOICE, with a known cost: it is used as an axis
 *    and an angle, not as a quaternion, and two matched files each need a
 *    cast to treat its first three floats as a vector (code_8015C350.c
 *    `(Vec3f *)&arg0->unkAC` to normalise it; code_801AE510.c, where the ROM
 *    copies those three floats as one aggregate and stores the fourth
 *    separately). The same is true of the global at 0x801ED3E0 it is copied
 *    from. A type shaped { Vec3f; f32 } would need neither cast. Whether
 *    that would be a second type or Quat itself is open: func_8016A058 uses
 *    one 16-byte local (0x48 on its frame) as a quaternion in one case and
 *    fills it as an axis and an angle for func_80148C3C in another, which
 *    one type explains and two block-scoped locals sharing a slot would
 *    explain as well. Either way it is a rename of member accesses across
 *    the tree for the sake of two casts, and is not done.
 *
 * NOT ON THIS DEFINITION YET: the 0x300-byte record that opens with an actor
 * (`Unk300`, `Rec`, `Stage`) and some per-function views in
 * code_80182090.c. notes/reconcile/STATUS.md lists every file and
 * where it stands. */
typedef struct Actor {
    /* 0x00 */ struct Actor *unk00;      /* 8015C350: two list memberships, */
    /* 0x04 */ struct Actor *unk04;      /* unlinked pairwise by func_8015CB44; */
    /* 0x08 */ struct Actor *unk08;      /* 801425D0 clears unk00 */
    /* 0x0C */ struct Actor *unk0C;
    /* 0x10 */ struct Actor *unk10;      /* 8015C350 */
    /* 0x14 */ struct Actor *unk14;      /* 8015C350 */
    /* 0x18 */ f32   unk18;              /* 801425D0, 8015C350 */
    /* 0x1C */ s32   unk1C;              /* 801425D0; a pointer in 8015C350 */
    /* 0x20 */ s16   unk20;              /* 8015C350, 80165340, 80182090, 80191120 */
    /* 0x22 */ s8    unk22;              /* 801425D0, 80165340, 80191120, 8019A990, 801B7B40 */
    /* 0x23 */ u8    pad23;
    /* 0x24 */ s16   unk24;              /* 80165340 */
    /* 0x26 */ s16   unk26;              /* 8010E0D0, 8011AB30, 8011C7F0, 801425D0, 8015C350 */
    /* 0x28 */ u32   unk28;              /* flags. ten files */
    /* 0x2C */ struct Actor *unk2C;      /* 8011AB30, 8015C350, 80165340, 801B7B40 */
    /* 0x30 */ f32   unk30;              /* nine files */
    /* 0x34 */ Vec3f unk34;              /* position. fourteen files */
    /* 0x40 */ Vec3f unk40;              /* 8015C350, 80165340, 80180A80, 8019A990 */
    /* 0x4C */ u8    pad4C[0xC];
    /* 0x58 */ Vec3f unk58;              /* velocity. nine files */
    /* 0x64 */ f32   unk64;              /* 8019A990 */
    /* 0x68 */ f32   unk68;              /* 80165340, 8019A990 */
    /* 0x6C */ f32   unk6C;              /* 8019A990 */
    /* 0x70 */ f32   unk70;              /* 8015C350, 80165340, 8019A990 */
    /* 0x74 */ f32   unk74;              /* 8015C350, 80165340 */
    /* 0x78 */ f32   unk78[3];           /* 8010E0D0, 8011C7F0, 8014A5C0, 8015C350, 80165340, 80191120 */
    /* 0x84 */ Vec3f unk84;              /* 80165340, 8019A990, 801B7B40; 8015C350 as f32[3] */
    /* 0x90 */ f32   unk90[3];           /* 8015C350 */
    /* 0x9C */ Quat  unk9C;              /* nine files */
    /* 0xAC */ Quat  unkAC;              /* 8015C350, 8019A990, 801AE510 */
    /* 0xBC */ Vec3f unkBC;              /* scale. eight files */
    /* 0xC8 */ struct ActSkel  *unkC8;
    /* 0xCC */ struct ActShad  *unkCC;
    /* 0xD0 */ struct ActBeh   *unkD0;
    /* 0xD4 */ struct ActStats *unkD4;
    /* 0xD8 */ struct ActCol   *unkD8;
    /* 0xDC */ struct ActAnim  *unkDC;
    /* 0xE0 */ struct ObjPlane *unkE0;   /* 80155B90, 8015C350, 80182090 */
} Actor; /* 0xE4 */

/* A list of actors: a sentinel actor and the number of actors linked to it.
 * There are three, each chained through a different pair of the link members
 * above: 0x8026A148 through unk00/unk04, 0x8026A058 through unk08/unk0C and
 * 0x80269F70 through unk10/unk14 (kept sorted by unk18).
 *
 * THAT THE COUNT AND THE SENTINEL ARE ONE 0xE8 OBJECT is the ROM's: every
 * function that touches both forms the sentinel's address by subtracting
 * 0xE4 from the count's, off one register (cse's use_related_value can only
 * relate two addresses that share a symbol base):
 *   func_8015C758  0x8015C760 addiu $v1,$v0,-0xE4   &0x8026A22C -> 0x8026A148
 *                  0x8015C780 addiu $v0,$v0,-0xE4   &0x8026A13C -> 0x8026A058
 *                  0x8015C7A0 addiu $v0,$v0,-0xE4   &0x8026A054 -> 0x80269F70
 *   func_8015C7C4  0x8015C7D4 addiu $a1,$v1,-0xE4   &0x8026A054 -> 0x80269F70
 *   func_801431AC  0x80143204 addiu $v0,$v0,-0xE4   &0x8026A054 -> 0x80269F70
 * (notes/func_8016A058/addrscan.py 0x80269F70 0x8026A240 lists them.)
 *
 * What the ROM does NOT show is that the first 0xE4 bytes are a whole Actor.
 * Only the link members and unk18 of a sentinel are ever touched; it is
 * compared with and assigned to actor pointers, which is why it is one here.
 * The two files that own these lists used a single 0xE8 type, `Ent`, for
 * both the actors and the sentinels. An actor is 0xE4 (the array stride in
 * func_80142A10), so that type was a sentinel's, and Actor is not grown to
 * hold the count. */
typedef struct ActorList {
    /* 0x00 */ Actor head;
    /* 0xE4 */ s32   count;
} ActorList; /* 0xE8 */

/* ---- the game-state record at 0x801E7530 ------------------------------ */

/* 0x60 bytes of global game state, declared as an array because five files
 * write it `D_801E7530[0].member`; nothing matched indexes past element 0, so
 * the element count and whether it was an array at all are NOT established.
 * The name is the address: nothing in the ROM names it.
 *
 * Five files had this struct (as `Sub`, and `Sub7530` in code_80165340.c);
 * eight more reach its bytes as globals of their own (D_801E7530 as a scalar,
 * D_801E7531, D_801E753C/3E, D_801E7541/42, D_801E7584/86/8C).
 *
 * THAT THESE ARE MEMBERS OF ONE OBJECT is shown three times over:
 *  - func_8012801C (code_8011C7F0.c) reloads the level byte and redoes the
 *    index arithmetic after every store into D_801E6790[]; a bare `s8`
 *    survives those stores and is cse'd (167/168 and the wrong addressing),
 *    a member is not (sched.c's true_dependence exempts only loads that are
 *    !MEM_IN_STRUCT_P).
 *  - func_8016A058 (code_80165340.c): the ROM holds &D_801E7530[0].unk01 in
 *    $t1 and reads +2, +6, +7, +8 and +9 off it.
 *  - func_801B7C0C (code_801B7B40.c) reads unk01 and unk56 off one hoisted
 *    register.
 *
 * THE ALIGNMENT IS 4, and that is load-bearing: func_8014AD0C
 * (code_8014A5C0.c) tests `unk00 == 4 && unk01 == 0x2C`, fold_truthop merges
 * the two into one adjacent-field compare and get_best_mode widens the access
 * to the struct's alignment. At alignment 2 that is an `lhu` against 0x42C;
 * at 4 it is the ROM's `lw` + `and 0xFFFF0000` against 0x042C0000. The s32
 * padding is what gives it; no member the code reaches is 4 bytes wide.
 *
 * unk05 starts at 0x801E7535, not 0x801E7534: func_8011FB8C reduces it to a
 * giv starting at 0x801E7536 with the counter at 1 and the bound `slti 0x7`.
 * It is s8 because func_8016A058 reads elements 2..5 with `lb`;
 * code_8011C7F0.c, which only stores to it, had it u8.
 * unk0C/unk0E and unk5C/unk5E are two (current, target) pairs that step
 * toward each other (func_8014D60C tests the first pair for zero by reading
 * both halfwords as one word, the same alignment-4 widening as above); two
 * files declared each pair as a struct of its own
 * (`Fade D_801E753C`, `Fade D_801E758C`). Whether the original had a
 * two-member type inside this record is not something the ROM shows; they
 * are plain members here, which is the smaller claim. That each pair is two
 * members of something, and not a lone s16, IS shown: func_80122F9C
 * (code_8011C7F0.c) materialises 0x801E753C once and reaches +0 three times
 * and +2 twice through the register, which a bare scalar cannot produce
 * (18/67). That function is byte-identical with the pair as unk0C/unk0E of
 * this record. */
typedef struct Unk801E7530 {
    /* 0x00 */ s8  unk00;       /* game mode. 8010E0D0, 8011C7F0, 8014A5C0 */
    /* 0x01 */ s8  unk01;       /* level. all five */
    /* 0x02 */ s8  unk02;       /* 8011C7F0 */
    /* 0x03 */ s8  unk03;       /* 8011C7F0, 80165340 */
    /* 0x04 */ s8  unk04;       /* 8011C7F0 (stores), 80182090 (reads it with lb) */
    /* 0x05 */ s8  unk05[7];    /* 8011C7F0, 80165340 */
    /* 0x0C */ s16 unk0C;       /* 8014A5C0, 801B7B40; `Fade.cur` in 8010E0D0, 8011C7F0 */
    /* 0x0E */ s16 unk0E;       /* 8014A5C0; `Fade.target` */
    /* 0x10 */ u8  unk10;       /* 8014A5C0 */
    /* 0x11 */ u8  unk11;       /* 8011C7F0 */
    /* 0x12 */ s16 unk12;       /* 801B7B40 */
    /* 0x14 */ s32 pad14[0x10];
    /* 0x54 */ u8  unk54;       /* 8011C7F0 */
    /* 0x55 */ u8  pad55;
    /* 0x56 */ s16 unk56;       /* language. 801B7B40 */
    /* 0x58 */ u8  pad58[4];
    /* 0x5C */ s16 unk5C;       /* 8014A5C0 */
    /* 0x5E */ s16 unk5E;       /* 8014A5C0 */
} Unk801E7530; /* 0x60 */

#endif /* STRUCTS_H */
