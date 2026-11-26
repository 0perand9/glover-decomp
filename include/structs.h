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

#endif /* STRUCTS_H */
