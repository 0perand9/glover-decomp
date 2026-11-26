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
 *  - unk22 was u8 in code_801425D0.c and code_80191120.c, which only store
 *    to it; s8 is from `lb 0x22($v0)` in func_8016A058.
 *  - unk28 was s32 in five files and u32 in five. u32: CHOICE, no matched
 *    function does anything to it that tells the two apart.
 *  - unk34, unk58 and unkBC were three separate f32 in the files that only
 *    touch one axis at a time and a vector in the files that pass them to
 *    the vector functions; the vector is the wider claim and the proven one.
 *  - unk78 is an array because func_8015C350 takes it as `f32 *` and
 *    code_8015C350.c indexes it with a variable. unk84 is a Vec3f because
 *    func_8016A058 copies it as one aggregate (three lw/sw, case 36);
 *    code_8015C350.c indexes unk84 and unk90 as arrays as well, and that
 *    file is not on this definition yet (see below), so unk84's spelling is
 *    a CHOICE until it is.
 *
 * NOT ON THIS DEFINITION YET: code_8015C350.c and code_80155B90.c (`Ent`,
 * 0xE8 bytes: the two list sentinels at 0x8026A058 and 0x8026A148 carry a
 * count at +0xE4 and those files use one type for sentinel and actor), and
 * the 0x300-byte record that opens with an actor (`Unk300`, `Rec`, `Stage`).
 * notes/reconcile/STATUS.md lists every file and where it stands. */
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
    /* 0x23 */ u8    unk23;              /* 80179810: `lbu 0xA3($s0)` at 0x8017D034, the actor at Obj+0x80 */
    /* 0x24 */ s16   unk24;              /* 80165340 */
    /* 0x26 */ s16   unk26;              /* 8010E0D0, 8011AB30, 8011C7F0, 801425D0, 8015C350 */
    /* 0x28 */ u32   unk28;              /* flags. ten files */
    /* 0x2C */ struct Actor *unk2C;      /* 8011AB30, 8015C350, 80165340, 801B7B40 */
    /* 0x30 */ f32   unk30;              /* nine files */
    /* 0x34 */ Vec3f unk34;              /* position. fourteen files */
    /* 0x40 */ Vec3f unk40;              /* 8015C350, 80165340, 80180A80, 8019A990 */
    /* 0x4C */ Vec3f unk4C;              /* 80179810: func_8017AE0C copies unk34 here whole (lw/sw x3, 0x8017AE34) */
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
    /* 0xE0 */ void *unkE0;              /* 80155B90, 8015C350, 80182090 */
} Actor; /* 0xE4 */

#endif /* STRUCTS_H */
