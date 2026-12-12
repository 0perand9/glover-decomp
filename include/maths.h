#ifndef MATHS_H
#define MATHS_H

/*
 * src/game/maths.c (core): vectors, quaternions, matrix stack, angle and
 * table lookups (acosTable, atanTable)
 */

#include "types.h"

/* ---- basic value types -------------------------------------------------- */

/* Three floats. The vector type of the maths functions in maths.c
 * (vec3DistSq distance, vecXZAdd add, vec3RotateQuat rotate, ...) and
 * of every position, velocity and scale in the game's objects.
 * CHOICE of name: 12 files called it Vec3f and 10 Vec3 (one V3), all with
 * members x, y, z; Vec3f is the maths file's own. */
struct Vec3f {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
}; /* 0xC */

/* vec3RotateAxis's axis, also the index of the component it keeps
 * (`((f32 *)&t)[axis]`): its switch rotates (y, z) for 0, (z, x) for 1 and
 * (x, y) for 2, i.e. about x, y and z. */
enum Axis {
    AXIS_X, /* 0 */
    AXIS_Y, /* 1 */
    AXIS_Z  /* 2 */
};

/* Vector arithmetic written out per component, with EVERY OPERAND AN
 * ADDRESS. These are macros because the ROM says so: `(&obj.member)->x` and
 * `obj.member.x` are the same C and different code under this cc1. A member
 * address that reaches expand through a pointer dereference is a value cse
 * knows, and is folded to a constant address; a direct member access is a
 * register plus an offset and is not (notes/history/func_8016A058/HANDOFF.md, "The
 * vector-access mechanism"; notes/history/objects/camera.md, section 1). At
 * the sites below the ROM has the folded form, which direct members do not
 * give, and which a function taking pointers could not give either (no call).
 *
 * VSUB: camUpdate (camera.c), backdropPlaceAll (screen.c: the
 * ROM's three absolute loads in a loop with a call; direct members are a
 * word longer), actorUpdateRadius (actor.c: `&spheres[i].pos` puts the
 * scaled index first in the address add, addu $v0,$s1,$v0, where a direct
 * member puts the base first).
 * What is ours: the name, and whether the original had one macro or several
 * with this body. */
#define VSUB(d, a, b) { (d)->x = (a)->x - (b)->x; (d)->y = (a)->y - (b)->y; (d)->z = (a)->z - (b)->z; }

/* Three more of the same kind. No file in the tree uses them yet: they are
 * what playerStateUpdate's four pointer temporaries (its oddity 5: cases 34, 35,
 * 44 and the VSUB42 macro of case 42) become, measured byte-identical in a
 * scratch copy of player.c, which another agent holds. The patch is
 * notes/reconcile/func_8016A058_vector_macros.patch. VSCALE is written as
 * measured; `(v)->x *= (s)` should be the same and was not tried. */
#define VADD(d, a, b) { (d)->x = (a)->x + (b)->x; (d)->y = (a)->y + (b)->y; (d)->z = (a)->z + (b)->z; }
#define VDOT(a, b) ((a)->x * (b)->x + (a)->y * (b)->y + (a)->z * (b)->z)
#define VSCALE(v, s) { (v)->x = (f32)((v)->x * (s)); (v)->y = (f32)((v)->y * (s)); (v)->z = (f32)((v)->z * (s)); }

/* The same idea for a length and a scale. From input.c, whose
 * comment this is ("this file" is that file): */
/* Vector operations over a `Vec3f *`.
 *
 * WHERE THE ROM REQUIRES THEM: actorCapSpeedXZ, three uses. At each of the
 * twelve component accesses they make to the velocity of the actor it is
 * handed, the ROM reloads the pointer and forms a + 0x58 in a register
 * (`lw` / `addiu 0x58`, at the addresses below), then loads or stores
 * 0x0 / 0x8 off it:
 *   VEC_LEN_XZ    0x80139AE8, 0x80139AF0 (x * x), 0x80139B04, 0x80139B0C
 *                 (z * z)
 *   VEC_SCALE_XZ  0x80139B64, 0x80139B6C (x: for the store, for the load)
 *                 and 0x80139B8C, 0x80139B94 (z) in one arm; 0x80139BBC,
 *                 0x80139BC4 and 0x80139BEC, 0x80139BF4 in the other
 * `a->unk58.x` does not do that (the offset folds into the load: 78
 * instructions for the ROM's 90, measured); a pointer expression does, and
 * at -O0 an inline function would be a call, so the pointer came from a
 * macro. What the ROM fixes is the order inside each: x * x before z * z,
 * each factor loaded through an address of its own; x scaled before z, the
 * factor evaluated again for z, the product taken vector first.
 * What it does not fix: whether the scale was `*=` or written out (both
 * re-form the address at -O0 and are byte-identical, measured), and whether
 * the macro was the operation or only the `&a->unk58` inside it.
 *
 * WHERE THEY ARE A CHOICE: playerControls, thirteen sites (nine VEC_LEN_XZ,
 * three VEC_LEN, one VEC_SCALE_XZ). Every vector there is a global's member
 * or a local, whose address is a constant or folds away, so the macro and
 * the plain members `v.x * v.x + v.z * v.z` are byte-identical (measured
 * both ways, 3209/3209). They use the macro so the file has one spelling:
 * actorCapSpeedXZ shows it existed in this source file. VEC_LEN is the same
 * expression with the y term between; no site in the ROM requires it.
 * notes/history/objects/input.md has the table of every vector operation in
 * the object. */
#define VEC_LEN_XZ(v) sqrtf((v)->x * (v)->x + (v)->z * (v)->z)
#define VEC_LEN(v) sqrtf((v)->x * (v)->x + (v)->y * (v)->y + (v)->z * (v)->z)
#define VEC_SCALE_XZ(v, s) { (v)->x *= (s); (v)->z *= (s); }

/* An axis-aligned box: a corner and the extent from it. boxContains
 * (maths.c) tests a point against one, per axis `p >= pos &&
 * p <= pos + size` (lwc1 0x0/0xC, 0x4/0x10, 0x8/0x14 off it from 0x80148F10);
 * nmePickWanderPoint (nme.c) copies one whole, 24 bytes, out of an
 * enemy's instruction, and uses it as a base point and a per-axis random
 * range. Five files had it under this name with these members;
 * levelcode.c called the members min and max (it hands the box to
 * boxContains, which adds the second to the first, so it is an extent),
 * and nme.c called the type Spread (base, range). */
struct Box {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f size;
}; /* 0x18 */

/* A quaternion, xyz the vector part and w the scalar part: what
 * quatMul multiplies, vec3RotateQuat rotates a Vec3f by and
 * eulerToQuat / quatToMtx turn into a matrix. axisAngleToQuat also reads
 * an axis-angle through it (axis in xyz, angle in w). Every actor record has
 * two, at +0x9C and +0xAC.
 * CHOICE of name: nine files called it Quat and five Vec4f; Quat is the maths
 * file's.
 *
 * THE VECTOR PART IS A Vec3f OF ITS OWN (it was four floats x, y, z, w until
 * notes/reconcile/RENAMES.md). What the ROM shows: the first three words are
 * moved as one aggregate (ballEndGrowth copies gUpAxisAngle's into an actor's
 * unkAC, three lw/sw, and stores w separately; nmeSpawnRing copies them into
 * a Footprint), and the vector part alone is handed to functions and macros that
 * take a Vec3f (vec3Normalize normalises an actor's unkAC axis in two files;
 * actorSquash is given gUpAxisAngle's; outroUpdate runs VSUB, VEC_LEN,
 * VSCALE and VADD over a local one and then sets its w). On four floats that
 * took six casts in five files, a Quat * passed where a Vec3f * was wanted
 * in a sixth, and a private { Vec3f xyz; f32 w; } in ball.c. With
 * this shape none of it is needed, and every object in the tree is
 * byte-identical (72 component accesses respelled, 33 of them in the maths
 * file).
 * What is ours: that the original had this shape and not the casts (both
 * give the same code), and the member's name, which is the one
 * ball.c used. */
struct Quat {
    /* 0x0 */ Vec3f xyz;
    /* 0xC */ f32   w;
}; /* 0x10 */

/* A 4x4 float matrix as an assignable struct. The matrix stack in
 * maths.c copies whole matrices with `=` (gcc's movstrsi 16-byte
 * lw/sw loop in the ROM), which an array type cannot do; .m is the
 * f32[4][4] the SDK's guMtxCatF takes.
 * CHOICE of name: MtxF in draw.c, Mtx4 in maths.c;
 * screen.c has a bare array typedef also called Mtx4, so that name
 * was not free. */
struct MtxF {
    /* 0x00 */ f32 m[4][4];
}; /* 0x40 */

/* Which of a spinning platform's three axes turn: a byte each, and the
 * word they make, which landload.c copies whole from a parent's
 * (lw/sw). The name is landload.c's. */
union Axes4 {
    s8  b[4];
    s32 w;
};

/* MtxStack: one definition for 2 files (801425D0, 80147000). The text is src/game/maths.c's. */
typedef struct {
    /* 0x000 */ MtxF stack[20];
    /* 0x500 */ s16 top;
    /* 0x502 */ u8 pad502[2];
    /* 0x504 */ MtxF cur;
} MtxStack; /* 0x544 */

s32 randInt(s32 n);
void randReset(void);
void vec3Cross(Vec3f *dst, Vec3f *a, Vec3f *b);
void vecXZPerp(Vec3f *dst, Vec3f *src);
f32 acosTable(f32 x);
void atanTableInit(void);
void quatMul(Quat *dst, Quat *a, Quat *b);
void axisAngleToQuat(Quat *dst, Quat *src);
void vec3AddScaled(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s);
void vec3AccScaled(Vec3f *a, Vec3f *b, f32 s);
void vecXZAccScaled(Vec3f *a, Vec3f *b, f32 s);
void vecXZAddScaled(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s);
f32 vecXZDist(Vec3f *a, Vec3f *b);
f32 vec3Dist(Vec3f *a, Vec3f *b);
f32 vec3DistSq(Vec3f *a, Vec3f *b);
s32 boxContains(Box *b, Vec3f *p);
s32 boxContainsRaised(Box *b, Vec3f *p, f32 extra);
s32 boxContainsXZ(Box *b, Vec3f *p);
void vec3RotateY(Vec3f *dst, Vec3f *src, f32 angle);
void vec3RotateAxis(Vec3f *dst, Vec3f *src, f32 angle, s8 axis);
void vec3Negate(Vec3f *v);
void vecXZNegate(Vec3f *v);
void vecXZCopy(Vec3f *dst, Vec3f *src);
void vecXZAddTo(Vec3f *a, Vec3f *b);
void vecXZSubFrom(Vec3f *a, Vec3f *b);
void vecXZAdd(Vec3f *dst, Vec3f *a, Vec3f *b);
void vec3Combine(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb);
void vecXZCombine(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb);
void vecXZSub(Vec3f *dst, Vec3f *a, Vec3f *b);
f32 angleDist(f32 a, f32 b);
f32 angleDiff(f32 a, f32 b);
void vec3Normalize(Vec3f *v);
void vecXZNormalize(Vec3f *v);
f32 angleWrap(f32 a);
f32 sineWave(f32 period, f32 offset, s32 t);
void mtxStackInit(void);
void mtxStackPush(MtxF *m);
void mtxStackPop(void);
void vec3RotateQuat(Vec3f *dst, Vec3f *src, Quat *q);
f32 atan2Table(f32 y, f32 x);
void quatToAxisAngle(Quat *dst, Quat *src);
void vec3RotateAxisAngle(Vec3f *dst, Vec3f *src, Quat *q);
void screenObjInit(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 attr);
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 attr);

/* The zero vector (.data, all zeros): passed as the velocity of a particle
 * that starts at rest, and copied whole. Its members are floats:
 * func_8011C870 copies it into D_802978E8's leading vector and then writes
 * that vector's .y with swc1. Seventeen files. */
extern Vec3f gVec3Zero;

extern Quat gQuatIdentity;

/* An axis and an angle: its vector part is copied whole and passed on its own
 * (see Quat in include/maths.h). Five files. */
extern Quat gUpAxisAngle;

/* The matrix stack (see MtxStack above), and the shared debug-print buffer
 * screen.c / debug.c also declare as u8 gDebugBuf[]. (maths.c) */
extern MtxStack gMtxStack;

#endif /* MATHS_H */
