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
 * common.h; the SDK directories include none of them (PR/gu.h has an MtxF of
 * its own).
 *
 * SDK TYPES THE GAME USES come the other way: this file includes the SDK's
 * PUBLIC header that defines them, one small header per need, and no game
 * file keeps a copy. Today: PR/os_cont.h (OSContStatus, OSContPad),
 * PR/os_thread.h (OSPri, OSId), PR/os_message.h (OSMesg, OSMesgQueue,
 * OSEvent), PR/os_time.h (OSTime, OSTimer) and PR/sp.h (Sprite, Bitmap, and
 * the sprite library's prototypes; it brings PR/gbi.h: Gfx, Vtx, Mtx, Light,
 * Ambient). The SDK's
 * private headers (src/libultra/os/osint.h and the ones beside the sources)
 * are not included from here: they carry the library's internals.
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
#include "PR/os_cont.h"
#include "PR/os_thread.h"
#include "PR/os_message.h"
#include "PR/os_time.h"
#include "PR/os_vi.h"
#include "PR/sp.h"

/* ---- basic value types -------------------------------------------------- */

/* Three floats. The vector type of the maths functions in code_80147000.c
 * (vec3DistSq distance, vecXZAdd add, vec3RotateQuat rotate, ...) and
 * of every position, velocity and scale in the game's objects.
 * CHOICE of name: 12 files called it Vec3f and 10 Vec3 (one V3), all with
 * members x, y, z; Vec3f is the maths file's own. */
typedef struct Vec3f {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
} Vec3f; /* 0xC */

/* Vector arithmetic written out per component, with EVERY OPERAND AN
 * ADDRESS. These are macros because the ROM says so: `(&obj.member)->x` and
 * `obj.member.x` are the same C and different code under this cc1. A member
 * address that reaches expand through a pointer dereference is a value cse
 * knows, and is folded to a constant address; a direct member access is a
 * register plus an offset and is not (notes/playerStateUpdate/HANDOFF.md, "The
 * vector-access mechanism"; notes/code_80162BE0/README.md, section 1). At
 * the sites below the ROM has the folded form, which direct members do not
 * give, and which a function taking pointers could not give either (no call).
 *
 * VSUB: camUpdate (code_80162BE0.c), backdropPlaceAll (code_8014A5C0.c: the
 * ROM's three absolute loads in a loop with a call; direct members are a
 * word longer), actorUpdateRadius (code_8015C350.c: `&spheres[i].pos` puts the
 * scaled index first in the address add, addu $v0,$s1,$v0, where a direct
 * member puts the base first).
 * What is ours: the name, and whether the original had one macro or several
 * with this body. */
#define VSUB(d, a, b) { (d)->x = (a)->x - (b)->x; (d)->y = (a)->y - (b)->y; (d)->z = (a)->z - (b)->z; }

/* Three more of the same kind. No file in the tree uses them yet: they are
 * what playerStateUpdate's four pointer temporaries (its oddity 5: cases 34, 35,
 * 44 and the VSUB42 macro of case 42) become, measured byte-identical in a
 * scratch copy of code_80165340.c, which another agent holds. The patch is
 * notes/reconcile/func_8016A058_vector_macros.patch. VSCALE is written as
 * measured; `(v)->x *= (s)` should be the same and was not tried. */
#define VADD(d, a, b) { (d)->x = (a)->x + (b)->x; (d)->y = (a)->y + (b)->y; (d)->z = (a)->z + (b)->z; }
#define VDOT(a, b) ((a)->x * (b)->x + (a)->y * (b)->y + (a)->z * (b)->z)
#define VSCALE(v, s) { (v)->x = (f32)((v)->x * (s)); (v)->y = (f32)((v)->y * (s)); (v)->z = (f32)((v)->z * (s)); }

/* The same idea for a length and a scale. From code_80133E60.c, whose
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
 * notes/code_80133E60_NOTES.md has the table of every vector operation in
 * the object. */
#define VEC_LEN_XZ(v) sqrtf((v)->x * (v)->x + (v)->z * (v)->z)
#define VEC_LEN(v) sqrtf((v)->x * (v)->x + (v)->y * (v)->y + (v)->z * (v)->z)
#define VEC_SCALE_XZ(v, s) { (v)->x *= (s); (v)->z *= (s); }

/* An axis-aligned box: a corner and the extent from it. boxContains
 * (code_80147000.c) tests a point against one, per axis `p >= pos &&
 * p <= pos + size` (lwc1 0x0/0xC, 0x4/0x10, 0x8/0x14 off it from 0x80148F10);
 * nmePickWanderPoint (code_80191120.c) copies one whole, 24 bytes, out of an
 * enemy's instruction, and uses it as a base point and a per-axis random
 * range. Five files had it under this name with these members;
 * code_8012C5E0.c called the members min and max (it hands the box to
 * boxContains, which adds the second to the first, so it is an extent),
 * and code_80191120.c called the type Spread (base, range). */
typedef struct Box {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f size;
} Box; /* 0x18 */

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
 * moved as one aggregate (ballEndGrowth copies D_801ED3E0's into an actor's
 * unkAC, three lw/sw, and stores w separately; nmeSpawnRing copies them into
 * a Footprint), and the vector part alone is handed to functions and macros that
 * take a Vec3f (vec3Normalize normalises an actor's unkAC axis in two files;
 * actorSquash is given D_801ED3E0's; outroUpdate runs VSUB, VEC_LEN,
 * VSCALE and VADD over a local one and then sets its w). On four floats that
 * took six casts in five files, a Quat * passed where a Vec3f * was wanted
 * in a sixth, and a private { Vec3f xyz; f32 w; } in code_801AE510.c. With
 * this shape none of it is needed, and every object in the tree is
 * byte-identical (72 component accesses respelled, 33 of them in the maths
 * file).
 * What is ours: that the original had this shape and not the casts (both
 * give the same code), and the member's name, which is the one
 * code_801AE510.c used. */
typedef struct Quat {
    /* 0x0 */ Vec3f xyz;
    /* 0xC */ f32   w;
} Quat; /* 0x10 */

/* A 4x4 float matrix as an assignable struct. The matrix stack in
 * code_80147000.c copies whole matrices with `=` (gcc's movstrsi 16-byte
 * lw/sw loop in the ROM), which an array type cannot do; .m is the
 * f32[4][4] the SDK's guMtxCatF takes.
 * CHOICE of name: MtxF in code_801425D0.c, Mtx4 in code_80147000.c;
 * code_8014A5C0.c has a bare array typedef also called Mtx4, so that name
 * was not free. */
typedef struct MtxF {
    /* 0x00 */ f32 m[4][4];
} MtxF; /* 0x40 */

/* ---- the actor record ---------------------------------------------------- */

/* The sub-objects actorAllocParts (code_801425D0.c) hangs off an actor, one per
 * flag bit. The ROM names them in the strings it passes to the allocator and
 * gives their sizes in the same calls:
 *
 *   +0xD0  "ActBeh%d"   0x50 bytes      +0xCC  "Act_Shad"   0x58 bytes
 *   +0xD8  "ActCol%d"   0x18C bytes     +0xD4  "Act_Stats"  0x34 bytes
 *   +0xDC  "Act_Anim"   0x50 bytes
 *
 * +0xC8 is the model handle; nothing in the ROM names it.
 *
 * The four below are merged from every file's own definition: a member is
 * named when some file's matched code reaches it, the files are listed
 * after it, and the size is the allocator's. No two files disagreed about a
 * member of these four except where noted. ActSkel and ActCol are completed
 * further down (with the model tree and the spheres they point to). */
struct ActSkel;
struct ActCol;

/* Types the four structs below point to that only one file describes. By tag
 * only, completed in that file; the tag names are ours. */
struct StatsTrig;       /* ActStats.unk0C, code_8015C350.c's `Trig` */

/* A shadow's quad: four vertices, as the bytes of its template gShadQuad
 * are (integer positions, texture coordinates and colours, not floats) and
 * as code_801A6820.c draws it (the address handed on as the vertices).
 * Owner ruling 2026-12-09: retyped from MtxF.
 * Each vertex is the SDK's Vtx, whose union with `long long` makes it
 * 8-aligned: code_801425D0.c copies the whole quad (actorAllocParts,
 * `actor->unkCC->unk10 = gShadQuad`) with four-word lw/sw steps, which
 * cc1's block move emits only for an object aligned to 4 or more; with a
 * bare 2-aligned Vtx_t the object changes (measured, objcheck). The
 * union's `Vtx_tn n` member is the SDK's; nothing here shows it. A
 * struct because the copy is an assignment. */
typedef struct ShadQuad {
    Vtx v[4];
} ShadQuad; /* 0x40 */

/* Actor.shadow, "Act_Shad". 0x58 bytes by the allocator call; code_80179810.c
 * arrives at the same size independently. */
typedef struct ActShad {
    /* 0x00 */ f32  groundDist;          /* 80165340, 80133E60 (lwc1 0x0($v1) at 0x80138418), 80191120, 801B4010:
                                     * a height, findFloor's result */
    /* 0x04 */ struct ObjPlane *ground; /* 80191120: nmePlace passes its ADDRESS as findFloor's
                                     * second argument, the `plane **` that function returns the
                                     * surface it found through (so no load or store of it here) */
    /* 0x08 */ f32  size;          /* 80179810 (swc1 $f0,0x8($v0) at 0x8017F1C4, platRestSequence),
                                     * 80191120 (lwc1/swc1 0x8($v0) at 0x8019675C/6C, nmeShrinkRibbons) */
    /* 0x0C */ u8   alpha;          /* 801425D0 */
    /* 0x0D */ u8   alphaTo;          /* 801425D0, 801AE510 */
    /* 0x0E */ u8   alphaStep;          /* 801425D0, 801AE510 */
    /* 0x0F */ u8   pad0F;
    /* 0x10 */ ShadQuad quad;      /* 801425D0 */
    /* 0x50 */ u8   sphere;          /* 80191120 (nmeLoadType: sb $zero,0x50($v0) at 0x80191BA0,
                                     * and 1 or 2 by type at 0x801926FC, 0x80192AB0, 0x80192B1C) */
    /* 0x51 */ u8   pad51[0x7];
} ActShad; /* 0x58 */

/* Actor.beh, "ActBeh%d". 0x50 bytes by the allocator call, and again by
 * nmeChangeType (code_80191120.c), which points Actor.beh at &gActBeh[i] with
 * the index scaled i*5*16. */
typedef struct ActBeh {
    /* 0x00 */ f32 mass;            /* 80165340, 801B7B40, 80133E60 (lwc1 at 0x80137DCC), 801B4010 */
    /* 0x04 */ f32 accel;           /* 80165340, 80180A80, 80133E60 (lwc1 at 0x80137DB4), 80191120, 80197360 */
    /* 0x08 */ f32 maxSpeed;        /* 80165340, 80162BE0, 80197360, 80133E60 (passed as a float
                                     * argument, lw $a1,0x8($v0) at 0x80139798) */
    /* 0x0C */ f32 moveSpeed;       /* 80165340, 80191120, 80197360, 80133E60 (lwc1 at 0x80138368) */
    /* 0x10 */ f32 minSpeed;        /* 80165340: playerInit sets it to 0.1, swc1 0x10($v0) at 0x80175B64 */
    /* 0x14 */ f32 slopeLimit;      /* 80165340: ... and this to 0.5, swc1 0x14($v0) at 0x80175B78 */
    /* 0x18 */ f32 damping;         /* 8015C350, 80133E60, 80162BE0, 80197360 */
    /* 0x1C */ f32 spinDamping;     /* 8015C350, 80133E60, 80162BE0 */
    /* 0x20 */ f32 bounce;          /* 80162BE0 (swc1 $f0,0x20($v0) at 0x80162DB0, camReset).
                                     * 80133E60 names it too; no instruction of its own */
    /* 0x24 */ s8  steer[3];        /* 8015C350 indexes it with a variable. 80133E60 and 80162BE0 named
                                     * [0] and [1] as members of their own (unk24 and unk25): [1] is read
                                     * with `lb 0x25($v0)` at 0x80136950 and stored at 0x80136474 */
    /* 0x27 */ u8  pad27;
    /* 0x28 */ f32 turnSpeed;       /* 8015C350, 80165340, 80162BE0, 80133E60 (swc1 at 0x80136A88) */
    /* 0x2C */ f32 unk2C;           /* 801425D0, 801B4010 */
    /* 0x30 */ f32 squashMax;       /* 80197360: passed on as a float argument,
                                     * lw $a3,0x30($v0) at 0x80199A38 (nmeUpdateDennis) */
    /* 0x34 */ f32 squashScale;     /* 801AE510: lwc1 0x34($v0) at 0x801B10F8 (actorSquash) */
    /* 0x38 */ f32 squashStop;      /* 801A8E30: swc1 0x38($v0) at 0x801A9FA8 (bulletSetup);
                                     * 8015C350: lwc1 0x38($v0) at 0x8015D2FC (actorUpdate) */
    /* 0x3C */ f32 squashFreq;      /* 801AE510: lwc1 0x3C($v0) at 0x801B2284 (actorSquash) */
    /* 0x40 */ f32 squashDecay;     /* 801A8E30: swc1 0x40($v0) at 0x801A9FC8 (bulletSetup);
                                     * 8015C350: lwc1 0x40($v0) at 0x8015D2C4 (actorUpdate) */
    /* 0x44 */ u32 flags;           /* 801AE510; s32 in 80191120 */
    /* 0x48 */ f32 sphereRadius;    /* 8019A990, through its private view (lwc1 0x48($v0) at 0x801A4130,
                                     * nmeUpdateKloset). 80191120 names it too; no instruction of its own */
    /* 0x4C */ f32 sphereRate;      /* 80165340, 80133E60 */
} ActBeh; /* 0x50 */

/* Actor.stats, "Act_Stats".
 * squash (+0x18) is written as an integer zero by actorAllocParts and read as a float
 * by actorDraw (both code_801425D0.c), so it is spelled as both: an f32
 * member would make the store go through a float register, an s32 member
 * would make the compare an integer one. */
typedef struct ActStats {
    /* 0x00 */ s8  health;          /* SIGNED: code_8012C5E0.c reads it with `lb` -- prehistBossUpdate at
                                     * 0x80130A74, 0x80130C70, 0x80130EFC, 0x80131000, 0x80131054 and
                                     * 0x80131124, and carnivalBossUpdate at eleven more sites,
                                     * 0x8012D4F4 the first. It was u8 from 80191120, whose only use is
                                     * `unk00--` (lbu/sb 0x0($v1) at 0x801961E4/EC, nmeKill): that is
                                     * lbu / addiu -1 / sb under either type, as is the same decrement in
                                     * prehistBossUpdate (0x80130C54) */
    /* 0x01 */ u8  damage;          /* 80155B90: lbu 0x1($v0) at 0x801562A0 (actorCollideActors) */
    /* 0x02 */ s8  enemyIndex;      /* 801425D0, 80165340, 80191120 */
    /* 0x03 */ s8  warpTimer;       /* 8015C350 */
    /* 0x04 */ s16 state;           /* the actor's state. 8011AB30, 8015C350, 80165340, 80180A80, 8019A990,
                                     * 801B7B40, 80191120, 801B4010, 80133E60 (lh 0x4($v0) at 0x80136424) */
    /* 0x06 */ s16 prevState;       /* 80165340 */
    /* 0x08 */ u8  unk08;           /* 80191120 (lbu $v0,0x8($v0) at 0x80193CA8, nmePickWanderPoint; again at
                                     * 0x80194C60). 80133E60 names it too; no instruction of its own */
    /* 0x09 */ u8  unk09;           /* 8011AB30, 80165340, 801779C0, 80197360, 80133E60 (lbu 0x9($v0) at
                                     * 0x801368C0), 801B4010: where the actor is against the surface, 1..4 */
    /* 0x0A */ u8  unk0A;           /* named by 801B4010 ("it has been under one"). 80165340 clears the
                                     * ball's: `sb $zero,0xA($v0)` at 0x80168950 and `sb $zero,0xA($t0)` at
                                     * 0x80169488 (playerSetState) */
    /* 0x0B */ u8  unk0B;           /* 80155B90: sb 0xB($v1) at 0x8015A6D8 (actorCollidePoly);
                                     * 8015C350: sb $zero,0xB($v0) at 0x8015E164 (actorCollideAndFall) */
    /* 0x0C */ struct StatsTrig *warp; /* 8015C350 */
    /* 0x10 */ f32 stretchXZ;       /* 801425D0 */
    /* 0x14 */ f32 stretchY;        /* 801425D0 */
    /* 0x18 */ union { s32 i; f32 f; } squash; /* 801425D0; 80191120 reads the float */
    /* 0x1C */ s16 squashFrame;     /* 801AE510: lh 0x1C($v1) at 0x801B1110, sh at 0x801B22C4 (actorSquash) */
    /* 0x1E */ u8  pad1E[0x2];
    /* 0x20 */ Quat squashRot;      /* 801425D0 */
    /* 0x30 */ s16 unk30;           /* 80191120 (lh/sh 0x30($a0) at 0x80195754/64, nmeUpdate;
                                     * sh at 0x801961FC, nmeKill) */
    /* 0x32 */ u8  pad32[0x2];
} ActStats; /* 0x34 */

/* Actor.anim, "Act_Anim".
 * unk48 was an s32 in code_801425D0.c, which only tests it against zero, and
 * is a pointer because playerStateUpdate indexes it (`unk48[8].unk00`). */
typedef struct ActAnim {
    /* 0x00 */ s16 lastSeg;           /* named by 80197360, NO INSTRUCTION FOUND: its matched code reaches
                                     * seg, unk04 and loop, not this */
    /* 0x02 */ s16 seg;           /* 80165340, 80191120, 80197360 */
    /* 0x04 */ s32 ended;           /* 80165340, 80197360 */
    /* 0x08 */ s32 loop;           /* 80165340, 80191120, 80197360 */
    /* 0x0C */ f32 speed;           /* 80165340, 80197360 */
    /* 0x10 */ s16 qSeg[5];        /* the queue, five entries: segments (80133900 writes all five
                                     * out, `sh` at 0x80133954..0x80133974, and shifts them down in
                                     * animStep; 80165340 reads [0]), */
    /* 0x1A */ u8  pad1A[0x2];
    /* 0x1C */ s32 qLoop[5];        /* their loop flags (80133900: sw at 0x80133B70), */
    /* 0x30 */ f32 qSpeed[5];        /* and speeds (80133900: swc1 at 0x80133B78, and the -1.0f
                                     * stored to [4] at 0x80133DA0; 80165340: playerLetGoRide stores
                                     * a segment's unk04 to [0], `swc1 $f0,0x30($a0)` at
                                     * 0x801765B0) */
    /* 0x44 */ s16 qLen;           /* entries queued. 8019A990: `lh $v0,0x44($v0)` at 0x801A22D8
                                     * (nmeUpdateBabySpk) */
    /* 0x46 */ u8  pad46[0x2];
    /* 0x48 */ struct AnimSeg *segs; /* 801425D0, 80165340, 80197360 (its `AnimClip`) */
    /* 0x4C */ f32 frame;           /* 801425D0, 80165340, 80191120, 80197360 */
} ActAnim; /* 0x50 */

/* One segment of the table an ActAnim plays from (ActAnim.unk48): 12 bytes,
 * the stride every indexed access uses. Five files had it, all of this
 * layout (code_80165340.c as `Seg`); none reaches +0x08. */
typedef struct AnimSeg {
    /* 0x00 */ s16 first;            /* first frame */
    /* 0x02 */ s16 last;            /* last frame */
    /* 0x04 */ f32 speed;            /* default speed. A float: nmeUpdateSamtex doubles entry
                                      * [unk02]'s into ActAnim.unk0C; nmeUpdateSwish reads entry
                                      * 15's (lwc1 0xB8 off the table) */
    /* 0x08 */ u8  pad08[4];
} AnimSeg; /* 0x0C */

/* +0xE0: the actor's collision planes, an array. The ROM names it too:
 * platAddPathPoint (code_80182090.c) allocates `numPolys * 0x78` bytes for it
 * under the tag "Obj_Planes", so one element is 0x78 bytes. Declared by tag
 * like the six above, and for the same reason.
 *
 * ONE RECORD, ONE TAG: it is also what ActShad.unk04 and Player.unk4E4 point
 * at and what ActCol names in its first four words (the planes an actor
 * touches). Until notes/reconcile/RENAMES.md four files completed a second
 * tag, `struct Plane`, for those uses; playerUpdate (code_80165340.c)
 * assigns ActShad.unk04 to one, compares it with the ActCol pointers
 * (0x80172EB0) and passes it to playerCheckSlide, and code_8019A990.c and
 * code_80191120.c had the same ActCol member under the two tags. */
struct ObjPlane;

/* One actor: the player, the ball, the camera's and the scene's own records,
 * every enemy and prop. 0xE4 bytes: loadCommonModels (code_801425D0.c) steps
 * through D_80297940[] and gBallHitMarks[] with `addiu $s0,$s0,0xE4` at
 * 0x80142F38. The ROM calls it "Actor" (the strings at 0x80108E08).
 *
 * The files called it Actor (seven), Scene, World, Ent, Cam, Nme's first
 * 0xE4 bytes and more; notes/reconcile/inventory_classes.md has the list and
 * how each was linked. A member is named here when some file's matched code
 * reads or writes it, and the files after each member are the ones that do.
 * Bytes no matched function touches are padding. The member names and their
 * evidence are notes/names/physics.tsv's; the offset names they replaced
 * are the offsets each member's comment starts with.
 *
 * WHERE THE FILES DISAGREED:
 *  - next and flags are full words: loadCommonModels clears one with
 *    `sw $zero` and ORs 4 into the other with lw/ori/sw.
 *  - eyeDistSq is an f32 here (the culling test reads a float). drawScene
 *    in code_801425D0.c walks the same records through a second view, its
 *    local `Obj` (0x120 bytes), in which +0x18 is STORED as an s32 by the
 *    render pass. Both are matched code. Not reconciled: that view is still
 *    local to that file, and whether the original had a union there, a cast
 *    or two structs is open.
 *  - unk22 was u8 in code_801425D0.c and code_80191120.c, which only store
 *    to it; s8 is from `lb 0x22($v0)` in playerStateUpdate.
 *  - flags was s32 in five files and u32 in five. u32: CHOICE, no matched
 *    function does anything to it that tells the two apart.
 *  - pos, vel and scale were three separate f32 in the files that only
 *    touch one axis at a time and a vector in the files that pass them to
 *    the vector functions; the vector is the wider claim and the proven one.
 *  - rot and targetRot (the three angles, current and target) are Vec3f
 *    structs THAT SOME CODE INDEXES. Each is copied whole somewhere, which
 *    only a struct can do: rot by nmeGrab (three words at
 *    0x80194EF8) and nmeUpdate in code_80191120.c, targetRot by
 *    playerStateUpdate (three lw/sw, case 36). Each is also indexed with a
 *    variable in code_8015C350.c (actorSteerAngle; actorMove's loop over
 *    the three axes), and that code is byte-identical written
 *    `(&p->rot.x)[i]` on the struct. So the struct spelling serves every
 *    file and the array spelling cannot serve two of them. rot was
 *    `f32 unk78[3]` here until that was measured (notes/reconcile/
 *    RENAMES.md): with it a Vec3f and all fifteen files respelled, every
 *    object links to the same bytes, including fadeCreate
 *    (code_8011C7F0.c), whose comment had the array as required against
 *    three SEPARATE scalars; a member of a nested struct does what the
 *    array element did there. eulerToQuat takes the angles as `f32 *`
 *    and indexes them through a table; its callers pass `&v.x`.
 *  - rotVel (what actorMove adds to rot each frame, per axis) is an
 *    array because the one file that reaches it indexes it and nothing
 *    copies it whole. By analogy with its neighbours it may be a Vec3f too;
 *    the ROM does not show it.
 *
 *  - spin is a Quat because code_8015C350.c reads .x/.y/.z/.w and hands
 *    it to axisAngleToQuat. CHOICE, with a known cost: it is used as an axis
 *    and an angle, not as a quaternion, and two matched files each need a
 *    cast to treat its first three floats as a vector (code_8015C350.c
 *    `(Vec3f *)&arg0->spin` to normalise it; code_801AE510.c, where the ROM
 *    copies those three floats as one aggregate and stores the fourth
 *    separately). The same is true of the global at 0x801ED3E0 it is copied
 *    from. A type shaped { Vec3f; f32 } would need neither cast. Whether
 *    that would be a second type or Quat itself is open: playerStateUpdate uses
 *    one 16-byte local (0x48 on its frame) as a quaternion in one case and
 *    fills it as an axis and an angle for axisAngleToQuat in another, which
 *    one type explains and two block-scoped locals sharing a slot would
 *    explain as well. Either way it is a rename of member accesses across
 *    the tree for the sake of two casts, and is not done.
 *
 * NOT ON THIS DEFINITION YET: the 0x300-byte record that opens with an actor
 * (`Nme`, `Rec`, `Stage`) and some per-function views in
 * code_80182090.c. notes/reconcile/STATUS.md lists every file and
 * where it stands. */
typedef struct Actor {
    /* 0x00 */ struct Actor *next;      /* gActors's links (actorLink, actorUnlink); */
    /* 0x04 */ struct Actor *prev;      /* 801425D0 clears next */
    /* 0x08 */ struct Actor *planeNext; /* gPlaneActorList's links: actors whose planes */
    /* 0x0C */ struct Actor *planePrev; /* are collided with (not flag 4) */
    /* 0x10 */ struct Actor *sortNext;  /* D_80269F70's links, kept sorted by eyeDistSq */
    /* 0x14 */ struct Actor *sortPrev;  /* (actorSortInsert) */
    /* 0x18 */ f32   eyeDistSq;         /* squared distance to the eye, set by the render pass.
                                         * 801425D0, 8015C350, 801A6820 */
    /* 0x1C */ s32   statMtx;           /* 801425D0: jalloc(0x40, 1, "statMtx"); a pointer in 8015C350 */
    /* 0x20 */ s16   kind;              /* 1 Glover, 2 the ball, 4 carried; an enemy's ActBeh index.
                                         * 8015C350, 80165340, 80182090, 80191120 */
    /* 0x22 */ s8    unk22;             /* 2: actorUpdate unlinks it. 801425D0, 80165340, 80191120,
                                         * 8019A990, 801B7B40 */
    /* 0x23 */ u8    unk23;             /* 80179810: `lbu 0xA3($s0)` at 0x8017D034, the actor at Obj+0x80.
                                         * 801B4010: `lbu $v1,0x23($s1)` at 0x801B4E18, a period in frames
                                         * (waterUpdate divides gModeFrames by it) */
    /* 0x24 */ s16   timer;             /* a countdown its owner steps (bullets', particles' life) */
    /* 0x26 */ s16   alpha;             /* opacity, 0 not drawn; 8010E0D0, 8011AB30, 8011C7F0, 801425D0 */
    /* 0x28 */ u32   flags;             /* ten files; notes/subsystems/physics.md lists the bits */
    /* 0x2C */ struct Actor *owner;     /* the holder / shooter; never collided with.
                                         * 8011AB30, 8015C350, 80165340, 801B7B40 */
    /* 0x30 */ f32   radius;            /* bounding radius (actorUpdateRadius). nine files */
    /* 0x34 */ Vec3f pos;               /* fourteen files */
    /* 0x40 */ Vec3f prevPos;           /* pos before actorMove's step. 8015C350, 80165340, 80180A80, 8019A990 */
    /* 0x4C */ Vec3f unk4C;             /* 80179810: platFollowParent copies pos here whole (lw/sw x3, 0x8017AE34);
                                         * platCarry's second argument */
    /* 0x58 */ Vec3f vel;               /* nine files */
    /* 0x64 */ Vec3f prevVel;           /* vel at the top of actorUpdate. A Vec3f: playerSetState copies it
                                         * whole into vel (lw/sw x3, 0x80167D5C..0x80167D74), and
                                         * code_80139D70.c assigns the player's whole (it had it as a
                                         * Vec3f global of its own, D_8029F9DC). It was three floats,
                                         * unk64/unk68/unk6C, from 8019A990 and 80165340, which read them
                                         * one at a time */
    /* 0x70 */ f32   damping;           /* vel's factor per frame (from ActBeh.damping). 8015C350, 80165340,
                                         * 8019A990 */
    /* 0x74 */ f32   speed;             /* |vel|. 8015C350, 80165340 */
    /* 0x78 */ Vec3f rot;               /* Euler angles. fifteen files; copied whole at 0x80194EF8 */
    /* 0x84 */ Vec3f targetRot;         /* what actorSteerAngle turns rot toward. 8015C350, 80165340,
                                         * 8019A990, 801B7B40 */
    /* OPEN, not closed: rot and targetRot are INDEXED WITH A VARIABLE by
     * actorSteerAngle (the axis is its second argument: lwc1/swc1 0x78($s1) and
     * 0x84($s1) with $s1 = actor + axis * 4, 0x80160288..0x801602CC) and
     * rot by actorMove's loop over the three axes (0x78($s0) and
     * 0x90($s0) with $s0 stepping by 4, 0x8015F014..0x8015F04C). On a Vec3f
     * that is written `(&p->rot.x)[i]`, which matches and which nobody
     * would write by choice. The original may have had a union, or an array
     * of three with a struct view for the whole copies; the ROM shows a
     * struct copy and a variable index and nothing about how the source
     * spelled a member that allows both. THE SAME FOR pos, the position:
     * copied whole all over the tree, and code_80182090.c indexes a
     * platform's (Plat.act.pos) with a variable at five places in two
     * functions, written `(&plat->act.pos.x)[i]` (that file had it as f32[3]). */
    /* 0x90 */ f32   rotVel[3];         /* added to rot per frame (actorMove). 8015C350 */
    /* 0x9C */ Quat  orient;            /* the orientation, from rot (eulerToQuat) or turned by spin. nine files */
    /* 0xAC */ Quat  spin;              /* an axis and an angle, under flag 0x4000. 8015C350, 8019A990, 801AE510 */
    /* 0xBC */ Vec3f scale;             /* eight files */
    /* 0xC8 */ struct ActSkel  *model;
    /* 0xCC */ struct ActShad  *shadow; /* "Act_Shad" */
    /* 0xD0 */ struct ActBeh   *beh;    /* "ActBeh%d", or an entry of gActBeh */
    /* 0xD4 */ struct ActStats *stats;  /* "Act_Stats" */
    /* 0xD8 */ struct ActCol   *col;    /* "ActCol%d" */
    /* 0xDC */ struct ActAnim  *anim;   /* "Act_Anim" */
    /* 0xE0 */ struct ObjPlane *planes; /* "Obj_Planes" / "Plat_Plane". 80155B90, 8015C350, 80182090 */
} Actor; /* 0xE4 */

/* A list of actors: a sentinel actor and the number of actors linked to it.
 * There are three, each chained through a different pair of the link members
 * above: 0x8026A148 through next/prev, 0x8026A058 (gPlaneActorList) through
 * planeNext/planePrev and 0x80269F70 through sortNext/sortPrev (kept sorted by
 * eyeDistSq).
 *
 * THAT THE COUNT AND THE SENTINEL ARE ONE 0xE8 OBJECT is the ROM's: every
 * function that touches both forms the sentinel's address by subtracting
 * 0xE4 from the count's, off one register (cse's use_related_value can only
 * relate two addresses that share a symbol base):
 *   actorListsInit  0x8015C760 addiu $v1,$v0,-0xE4   &0x8026A22C -> 0x8026A148
 *                  0x8015C780 addiu $v0,$v0,-0xE4   &0x8026A13C -> 0x8026A058
 *                  0x8015C7A0 addiu $v0,$v0,-0xE4   &0x8026A054 -> 0x80269F70
 *   actorSortInsert  0x8015C7D4 addiu $a1,$v1,-0xE4   &0x8026A054 -> 0x80269F70
 *   drawScene  0x80143204 addiu $v0,$v0,-0xE4   &0x8026A054 -> 0x80269F70
 * (notes/playerStateUpdate/addrscan.py 0x80269F70 0x8026A240 lists them.)
 *
 * What the ROM does NOT show is that the first 0xE4 bytes are a whole Actor.
 * Only the link members and eyeDistSq of a sentinel are ever touched; it is
 * compared with and assigned to actor pointers, which is why it is one here.
 * The two files that own these lists used a single 0xE8 type, `Ent`, for
 * both the actors and the sentinels. An actor is 0xE4 (the array stride in
 * loadCommonModels), so that type was a sentinel's, and Actor is not grown to
 * hold the count. */
typedef struct ActorList {
    /* 0x00 */ Actor sentinel;   /* `head` until notes/reconcile/RENAMES.md: `sentinel` is what the
                                  * tree calls this member of its other lists (21 declarations
                                  * in 13 files against 9 of `head`); the ROM names neither */
    /* 0xE4 */ s32   count;
} ActorList; /* 0xE8 */

/* ---- the camera object --------------------------------------------------- */

/* THE CAMERA OBJECT, 0x8028F9C8..0x8028FB98 at least. Established by
 * code_80162BE0.c, whose functions own it; "this file" below is that file.
 *
 * Two objects lie in 0x8028F8E0..0x8028FB98, and this file's code separates
 * them:
 *
 *   - `Actor gCamEye` (include/variables.h), the scene's eye: 0xE4 bytes,
 *     0x8028F8E0..0x8028F9C4. camInit zeroes exactly that with
 *     memZero (0x80162BE8..0x80162BF8) and hands it to actorAllocParts;
 *     camSwing forms &gCamEye.unk34 as "addiu $a0,$a0,-0x24" off a
 *     register holding &gCamEye.unk58 (0x80165088).
 *   - the object below, which camInit reaches by a second lui/addiu
 *     (0x80162C1C) in the same straight-line block. That the two are not
 *     one symbol is MEASURED, not inferred: declared as members of one
 *     aggregate based at 0x8028F8E0, camInit is 21/78 (cse derives the
 *     second address from the first), camFixedShot 10/83, camPushOffWalls
 *     86/302 and camSwing 504/536.
 *
 * What ties the camera object together (cse's use_related_value only
 * relates addresses that share a symbol):
 *   - camUpdate holds &D_8028FAC0 in $a0 (la at 0x80163558) and reads
 *     0x8028F9C8 as "lwc1 -0xF8($a0)" (0x80163588), then forms its address
 *     as "addiu $v0,$a0,-0xF8" (0x80163598).
 *   - camUpdate holds &D_8028FB90 in $v1 (la at 0x801641F4) and reads
 *     0x8028FB24 as "lwc1 -0x6C($v1)" (0x80164228) and 0x8028FB28 as
 *     "lwc1 -0x68($v1)" (0x801642FC; $v1 is still &D_8028FB90 there, the
 *     addiu at 0x80164258 being on the other arm).
 *   - camPushOffWalls forms 0x8028FB50 as "addiu $a3,$v0,-0x10" off
 *     &D_8028FB60 (0x801644BC) and walks four floats from it.
 *   - camInit zeroes 0xE4 bytes at 0x8028F9CC (0x80162C1C..0x80162C28)
 *     and hands them to actorAllocParts: an actor record at +4. Its position
 *     is 0x8028FA00, which src/code_8011AB30.c took for the object's start;
 *     that file and src/code_8015C350.c relate 0x8028FA00 to 0x8028FAB0,
 *     0x8028FAF8, 0x8028FB3C, 0x8028FB6C, 0x8028FB7C and 0x8028FB80
 *     (0x8011BB84, 0x8011BC04, 0x80161A00, 0x80161D00, 0x80162148,
 *     0x8016220C), so the actor and everything up to +0x1B8 are one symbol.
 *   - 0x8028FB94 (+0x1CC) is related by no instruction. It is a member
 *     because camUpdate's store to it at 0x80163088 stays between the
 *     three loads and the three member stores around it; declared as a
 *     global of its own the store leaves that place (measured on the
 *     near-miss, where those rows match). The six functions landed here are
 *     byte-identical with it either way.
 *
 * THE BASE: 0x8028F9C8 OR 0x8028F9C4, AND THE ROM DOES NOT DECIDE. 0x8028F9C8
 * is the lowest address any instruction relates to the rest. The four bytes
 * at 0x8028F9C4, between the eye's record and this, are touched by nothing
 * in .text; an object starting there with an unused first word compiles to
 * the same code. It is declared at 0x8028F9C8 because that is the smaller
 * claim. THE END is likewise the last member shown, +0x1CC; 0x8028FB98 on is
 * not related to it by anything found.
 * (code_80165340.c adds: the highest address an instruction RELATES to the
 * rest is 0x8028FB90, +0x1C8, by camUpdate's "lwc1 -0x6C($v1)" off it at
 * 0x80164228.)
 *
 * A member is named when a function of this file reads or writes it; the
 * instruction is given where the function is camUpdate, which is not
 * landed (notes/nearmiss/). Members other files reach are named with the
 * file. The rest is padding.
 *
 * HOW THE FILES SAW IT before this was shared (code_80162BE0.c's notes):
 *   `Aud D_8028FA00` in src/code_8011AB30.c and src/code_801B7B40.c is this
 *   object from +0x38: its pos is unk004.unk34 and every other member is
 *   0x38 higher here. `Eye gCamera` in src/code_80165340.c is this
 *   object and agrees member for member. D_8028F9CC (two files) is
 *   &unk004; D_8028FA00/04/08, D_8028FA0C, D_8028FAC8, D_8028FAD0,
 *   D_8028FAF4, D_8028FB24, D_8028FB68, D_8028FB6C, D_8028FB84, D_8028FB88
 *   and D_8028FB94, each a global of its own in one file or another, are
 *   members; `Hud D_8028FAC8` (two files) is an aggregate declared inside
 *   it, from +0x100. */
typedef struct Camera {
    /* 0x000 */ f32   dist;       /* how far the eye keeps from its target */
    /* 0x004 */ Actor lookAt;       /* the camera's own actor; .unk34 is what the eye looks at */
    /* 0x0E8 */ f32   unk0E8;       /* how far above the followed position it looks: lwc1 at 0x80161CD0
                                     * (physicsLateUpdate) and at 0x8012B954 (cameoRunInst, 8012ACC0) */
    /* 0x0EC */ f32   unk0EC;
    /* 0x0F0 */ f32   unk0F0;       /* unk0EC as it was before camFixedShot's shot */
    /* 0x0F4 */ u8    pad0F4[4];
    /* 0x0F8 */ f32   height;       /* swc1 0x0($a0) at 0x80163560 */
    /* 0x0FC */ u8    pad0FC[4];
    /* 0x100 */ Vec3f *follow;      /* the position followed */
    /* 0x104 */ Vec3f *savedFollow;      /* ... saved by camFixedShot */
    /* 0x108 */ Vec3f *lead;      /* the velocity it is led by */
    /* 0x10C */ Vec3f *savedLead;      /* ... saved */
    /* 0x110 */ Vec3f savedLookAt;       /* unk004.unk34, saved */
    /* 0x11C */ s32   savedMode;       /* mode, saved */
    /* 0x120 */ Vec3f savedGlideTo;       /* copied to unk134 at 0x80163114..0x80163138 */
    /* 0x12C */ s32   shotTimer;       /* frames left of a fixed shot */
    /* 0x130 */ s32   mode;
    /* 0x134 */ Vec3f glideTo;
    /* 0x140 */ Vec3f savedEye;       /* the eye's position, saved */
    /* 0x14C */ s32   unk14C;
    /* 0x150 */ f32   unk150;       /* lwc1 at 0x80163808 */
    /* 0x154 */ f32   unk154;       /* lwc1 at 0x80163874 */
    /* 0x158 */ f32   unk158;
    /* 0x15C */ f32   wantDist;
    /* 0x160 */ f32   baseHeight;
    /* 0x164 */ s32   unk164;       /* lw at 0x80163FB4 */
    /* 0x168 */ s32   unk168;       /* lw at 0x80163390, sw at 0x801643F4 */
    /* 0x16C */ s16   turnTimer;       /* lh at 0x8016321C */
    /* 0x170 */ f32   turnTo;       /* lwc1 at 0x8016322C */
    /* 0x174 */ f32   unk174;       /* swc1 at 0x8016DC70 (playerStateUpdate) */
    /* 0x178 */ s16   unk178;       /* 80165340, 8011AB30: sh at 0x8011AE0C, 0x8011BEDC, 0x80167E9C,
                                     * 0x8016DC68; lh/sh at 0x8016215C/70 */
    /* 0x17A */ u8    pad17A[2];
    /* 0x17C */ f32   unk17C;       /* 80179810 (swc1 at 0x8017EA94); lwc1 at 0x80162030 and 0x801620D8,
                                     * swc1 at 0x801620FC. 80133E60 had it s32 from `sw $zero` at
                                     * 0x80136684, which is how this cc1 stores a float zero */
    /* 0x180 */ f32   unk180;       /* the sideways lead unk17C eases toward: swc1 at 0x80161FE0 */
    /* 0x184 */ f32   unk184;       /* 80179810 (swc1 at 0x8017EA8C); swc1 at 0x80159760 */
    /* 0x188 */ f32   wallDepth[4];    /* depth in each of the eye's four contact planes */
    /* 0x198 */ f32   unk198;
    /* 0x19C */ f32   unk19C;
    /* 0x1A0 */ s32   unk1A0;       /* 80139D70 (it was `s32 D_8028FB68` there) */
    /* 0x1A4 */ s32   unk1A4;
    /* 0x1A8 */ s32   wallStop;       /* camPushOffWalls's result, sw 0x0($s0) at 0x80163B80 */
    /* 0x1AC */ s32   unk1AC;
    /* 0x1B0 */ s32   unk1B0;       /* sw at 0x801643E8 */
    /* 0x1B4 */ s32   unk1B4;
    /* 0x1B8 */ s32   unk1B8;
    /* 0x1BC */ f32   prevPitch;       /* the eye's pitch and yaw before camFaceLookAt */
    /* 0x1C0 */ f32   prevYaw;
    /* 0x1C4 */ u8    pad1C4[4];
    /* 0x1C8 */ s16   unk1C8;
    /* 0x1CC */ s32   unk1CC;
} Camera;                                      /* 0x1D0 shown */

/* ---- controller state ---------------------------------------------------- */

/* From code_80133E60.c, the file that fills the record in every frame;
 * "this object" below is that file. notes/code_80133E60_NOTES.md, "Pad:
 * the evidence table", has every member with offset, width and instruction
 * address, and which other files' scalars are elements of these arrays. */
/* One controller's state, 0x190 bytes: the stride is the ROM's own index
 * expansion, ((i * 3) << 3 + i) << 4. Four other files have a private view of
 * this record (src/code_80165340.c the fullest). The offsets agree with
 * theirs; the SPELLING does not, because this object, which fills the record
 * in, shows what they could not: the per-button members are arrays of
 * fourteen, one element per entry of the mask table gPadButtonMasks.
 *
 * Each array is shown by a site that forms its base in a register and adds a
 * variable index (padRead; padReadDemo has the same loop):
 *   unk01A  u8   la D_801FAAAA at 0x801342E4, + i at 0x801342F4
 *   unk028  u8   la D_801FAAB8 at 0x801342B4, + i at 0x801342C4
 *   unk036  u8   la D_801FAAC6 at 0x8013434C, + i at 0x8013435C
 *   unk060  u8   la D_801FAAF0 at 0x801344A8, + i at 0x801344B8
 *   unk070  s32  la D_801FAB00 at 0x80134C64, + (i << 2) at 0x80134C70
 *   unk0A8  s32  la D_801FAB38 at 0x80134D24, + (i << 2) at 0x80134D30
 *   unk0E0  s32  la D_801FAB70 at 0x80134E14, + (i << 2) at 0x80134E20; also
 *                padInit, 0x80133F6C
 * The loop bound is 14 everywhere (slti 0xE), and fourteen elements is the
 * distance from each array to the next: 0x1A, 0x28, 0x36; 0x60 to 0x6E; 0x70,
 * 0xA8, 0xE0, 0x118. Nothing in this object touches 0x44..0x5F.
 *
 * So src/code_80165340.c's unk036/unk037/unk038/unk039/unk03A/unk03B are
 * unk036[0..5], its unk01A/unk01B/unk01C are unk01A[0..2], unk01F is
 * unk01A[5], unk029 is unk028[1], unk060/unk061 are unk060[0..1], unk069 is
 * unk060[9] and its `s32 unk0E8` is unk0E0[2]; src/code_8011C7F0.c's
 * unk34..unk37 off D_801FAA92 are unk036[0..3]. A constant index assembles
 * to the same symbol+offset as a member of its own, so no other file's code
 * can tell. Its `f32 unk004` is the same member here. stickX/stickY are
 * src/code_8011AB30.c's names. *
 * Readers elsewhere: camSwing (code_80162BE0.c) swings the eye with
 * unk01A[10] and unk01A[11] and sets unk060[10]/[11] to hold them off, and
 * scales the port index by 400 at 0x801649D8; camUpdate reads unk004
 * (lwc1 at 0x80163FF4). code_8014A5C0.c indexes unk01A[] and unk0E0[]
 * together and its comment took them for a per-player progress record (a
 * "found" flag per pickup type and the level it first appears on). That
 * reading and this one cannot both be right; the layout is the same and the
 * file that fills the record in says buttons. */
typedef struct Pad {
    /* 0x000 */ s16 stickX;       /* sh 0x80134218; lh 0x801370F8; lhu, negu, sh 0x801377C4 */
    /* 0x002 */ s16 stickY;       /* sh 0x80134240; lh 0x80137158 */
    /* 0x004 */ f32 stickMag;       /* the stick's length. swc1 0x801351E0; lwc1 0x8013772C */
    /* 0x008 */ f32 stickAngle;       /* its angle. swc1 0x801352B4, 0x80137878 */
    /* 0x00C */ f32 stickAngle1;       /* the three angles before it, newest first: */
    /* 0x010 */ f32 stickAngle2;       /* lwc1/swc1 0x80134884..0x80134930 */
    /* 0x014 */ f32 stickAngle3;
    /* 0x018 */ u8  pad018[2];
    /* 0x01A */ u8  down[14];   /* button is down */
    /* 0x028 */ u8  downPrev[14];   /* was down the frame before */
    /* 0x036 */ u8  pressed[14];   /* went down this frame */
    /* 0x044 */ u8  pad044[0x1C];
    /* 0x060 */ u8  ignore[14];   /* ignore it until it is let go */
    /* 0x06E */ u8  pad06E[2];
    /* 0x070 */ s32 stateFrames[14];   /* frames in its present state */
    /* 0x0A8 */ s32 prevStateFrames[14];   /* how long the state before lasted */
    /* 0x0E0 */ s32 sincePressed[14];   /* frames since it last went down */
    /* 0x118 */ s32 present;       /* a controller is plugged in. sw 0x80134008 */
    /* 0x11C */ u8  pad11C[0x6C];
    /* 0x188 */ f32 stickMag1;       /* stickMag a frame ago. lwc1 0x801340D4; swc1 0x80134130 */
    /* 0x18C */ f32 stickMag2;       /* and two frames ago. swc1 0x801340E0; lwc1 0x801379F0 */
} Pad; /* 0x190 */

/* The index of a button in Pad's per-button arrays: the order of the masks in
 * gPadButtonMasks (CONT_A, CONT_B, Z, START, L, R, the d-pad left, right, up,
 * down, the C buttons left, right, up, down). */
#define PAD_A        0
#define PAD_B        1
#define PAD_Z        2
#define PAD_START    3
#define PAD_L        4
#define PAD_R        5
#define PAD_DLEFT    6
#define PAD_DRIGHT   7
#define PAD_DUP      8
#define PAD_DDOWN    9
#define PAD_CLEFT    10
#define PAD_CRIGHT   11
#define PAD_CUP      12
#define PAD_CDOWN    13
#define PAD_BUTTONS  14

/* ---- sound -------------------------------------------------------------- */

/* One playing (or playable) positional sound, 0x1C bytes. code_801779C0.c,
 * the sound layer, owns it (sfxSlotStart starts one, sfxSlotStop and
 * sfxSlotUpdate stop and update it) and its functions name every member:
 * the handle the player returned, the level the slot is asking for (unk04)
 * and the level last handed to the player (vol), the sound id, the position
 * the sound is attenuated from, and a per-slot range. Four more files had it
 * with the same names at the same offsets and the rest as padding.
 * NOT RECONCILED: code_801A8E30.c's `Sub`, which sfxSlotStart also takes,
 * has an s32 at +0x14 that it multiplies by 3 where this has a pointer;
 * that file keeps its own type. */
typedef struct SfxSlot {
    /* 0x00 */ s32    handle;       /* 8011AB30, 8011C7F0, 80165340, 801779C0, 801B7B40 */
    /* 0x04 */ s32    level;        /* 8011AB30, 80165340, 801779C0, 801B7B40 */
    /* 0x08 */ s32    vol;          /* 8011C7F0, 801779C0 */
    /* 0x0C */ s32    baseLevel;        /* 801779C0 */
    /* 0x10 */ s16    pitch;        /* 8011AB30, 80165340, 801779C0, 801B7B40 */
    /* 0x12 */ s16    sound;        /* 801779C0, 801B7B40 */
    /* 0x14 */ Vec3f *pos;        /* 801779C0 */
    /* 0x18 */ f32    radius;        /* 801779C0 */
} SfxSlot; /* 0x1C */

/* ---- the platform record --------------------------------------------------- */

/* A platform: the level's moving, standing-on things. 0x180 bytes, and the
 * name and the size are the ROM's: it is allocated as
 * jalloc(0x180, 1, "Platform") (0x80182684, 0x80182808) and
 * jalloc(0x180, 1, "Plat") (0x8011C0DC). A node of the list at
 * 0x802904D0 (PlatList below), what an actor's ActCol names in unk178[] as
 * the things it stands on, and what Player.unk4B8/unk4CC/unk4D0/unk508
 * point to.
 *
 * Thirteen files had a view of it (as `Obj` in six, `Plat` in six, `NodeS`
 * in one, and three more per-function views in code_80182090.c); code_80179810.c had the
 * whole record and the evidence that AN ACTOR SITS AT +0x80: platDestroy
 * hands &plat->act to actorFree, which destroys an actor; the Quat
 * eulerToQuat and quatToMtx are given is that actor's unk9C; the
 * triangles are its unkE0 ("Plat_Plane", stored at +0x160: 0x801827A8); and
 * the sound slot at +0x164 starts on the byte the actor ends. So what some
 * files called a platform's unkB4 is act.unk34, and so on down the record.
 *
 * THE BLOCKS THAT HANG OFF IT are named as the ROM names them: each tag
 * below is the allocation name landOpPlatAttach and its neighbours pass to
 * jalloc, without the underscore, with the size they ask for and the
 * store of the result. The blocks themselves are still defined per file
 * (under these tags), each file with the members it reaches.
 *
 * THE LINKS. platAdd inserts a node n as n[0] = &sentinel,
 * n[4] = sentinel[4], sentinel[4][0] = n, sentinel[4] = n (0x80179EF0..
 * 0x80179F10), so +4 runs newest to oldest from the sentinel and +0 oldest
 * to newest; most walks in matched code go through +0. Three files called
 * +0 `prev` and +4 `next`, three called +0 `next`, three `unk00`: the ROM
 * names neither, so they are unk00 and unk04 here, as the Actor's links are.
 * (The other names are by offset except where one name had most of the tree's
 * uses: `act` and `id`.)
 */
struct PlatDest;        /* +0x24  "Plat_Dest"  0x10  sw at 0x80188BEC. code_80179810.c: Burst */
struct PlatOrbit;       /* +0x28  "Plat_Orbit" 0x4C  sw at 0x8018622C, 0x80187530 */
struct PlatSpin;        /* +0x2C  "Plat_Spin"  0x98  sw at 0x801855F8 and thirteen more */
struct PlatStr;         /* +0x30  "Plat_Str"   0x28  sw at 0x80188F00. code_80179810.c: Drv */
struct PlatMvSpn;       /* +0x34  "Plat_MvSpn" 0x40  sw at 0x80185348 and four more. Gear, Rec40 */
struct PlatPath;        /* +0x38  "Plat_Path"  0x5C  sw at 0x80182FBC, 0x80188A18 */
struct PlatCrumb;       /* +0x3C  "Plat_Crumb" 0x34  sw at 0x80187144. Fall, Wave */
struct PlatPush;        /* +0x40  "Plat_Push"  8     sw at 0x8011C0B8, 0x80187308 */
struct PlatConf;        /* +0x44  "Plat_Conf"  0x18  sw at 0x801873E0. code_80179810.c: Box */
struct PlatFan;         /* +0x48  "Plat_Fan" and "Plat_Magnet", 0x20 each: sw at 0x80186CB8, 0x80186D80 */
struct PlatTele;        /* +0x4C  "Plat_Tele"  0x18  allocated at 0x80186BEC; sw at 0x80186C68 */
struct PlatCat;         /* +0x50  "Plat_Cat"   0x24  sw at 0x80186A2C */
struct PlatRest;        /* +0x54  "Plat_Rest"  0x20  sw at 0x80186E64. code_80179810.c: Port */
struct Blur;            /* +0x58  the motion-blur trail, "Blur" to its allocator
                         * (code_801B7B40.c); Trail in code_80179810.c. sw at 0x801883F8 */

typedef struct Plat {
    /* 0x000 */ struct Plat *unk00;  /* the links: see above. lw at 0x80179ECC, sw at 0x80179EF0 */
    /* 0x004 */ struct Plat *unk04;  /* sw at 0x80179EFC; lw at 0x80179F28 (platUnlink) */
    /* 0x008 */ Vec3f halfExt;         /* 80179810, 8012C5E0, 8019A990; read a float at a time (lwc1
                                      * at 0x80179A14); no whole copy found. 80182090 and
                                      * 80180A80 had an f32 at +0xC, its y */
    /* 0x014 */ u32   flags;         /* flag bits. CHOICE of sign (EXCEPTIONS.md): u32 in six
                                      * files, s32 in four; only masked. lw at 0x80179888;
                                      * playerCanEnterState tests 0x200 at 0x801666B8 */
    /* 0x018 */ s32   unk18;         /* 80179810 (lw at 0x8017D060), 80182090, 80165340, 8011C7F0 */
    /* 0x01C */ f32   maxSpeed;         /* lwc1 at 0x8017AC90; swc1 at 0x8011C0C8 */
    /* 0x020 */ struct Plat *parent;  /* another platform (four files). sw at 0x8017A094, lw at
                                      * 0x8015FC2C */
    /* 0x024 */ struct PlatDest  *dest;  /* lw at 0x80179898 */
    /* 0x028 */ struct PlatOrbit *orbit;  /* lw at 0x80179BB4, 0x8012A954 */
    /* 0x02C */ struct PlatSpin  *spin;  /* lw at 0x80179E28, 0x8015CE78 */
    /* 0x030 */ struct PlatStr   *str;  /* lw at 0x8017A38C. `drv` in 80179810; an s32 in 80182090's
                                           * main view of the record */
    /* 0x034 */ struct PlatMvSpn *mvSpn;  /* lw at 0x8017AD50, 0x80174910 */
    /* 0x038 */ struct PlatPath  *path;  /* lw at 0x8017A700, 0x8012DE58 */
    /* 0x03C */ struct PlatCrumb *crumb;  /* lw at 0x80179D84 */
    /* 0x040 */ struct PlatPush  *push;  /* lw at 0x8017CFB0, 0x8011C2D8 */
    /* 0x044 */ struct PlatConf  *conf;  /* lw at 0x8017C074 */
    /* 0x048 */ struct PlatFan   *fan;  /* lw at 0x80186CD8 */
    /* 0x04C */ struct PlatTele  *tele;  /* sw at 0x8017AED8 */
    /* 0x050 */ struct PlatCat   *cat;  /* lw at 0x80186A90; an s32 in 8015C350 (lw at 0x8015FCA4),
                                           * which only tests it */
    /* 0x054 */ struct PlatRest  *rest;  /* lw at 0x8017A558, 0x8016A35C. 80165340 typed the pointee
                                           * ActAnim from an s16 at +2 of it; it is this block */
    /* 0x058 */ struct Blur      *blur;  /* lw at 0x8017C648, 0x80188404 */
    /* 0x05C */ Vec3f unk5C;         /* A Vec3f: platVelocityAt copies it whole (lw at 0x8015CE98,
                                      * 9C, A0). 80182090 had f32[3] and only takes its address;
                                      * 801B4010 reads x and z (lwc1 at 0x801B4D30, 0x801B4D2C) */
    /* 0x068 */ f32   unk68;         /* 8015C350 (lwc1 at 0x8015CE5C), 801B4010, 80182090 */
    /* 0x06C */ s16   id;            /* the number a platform is found by (platFind and
                                      * platFindNext compare it: lh at 0x8017DBB8, 0x8017DBF0).
                                      * CHOICE of name: `id` in 80179810 and 8012C5E0, which
                                      * have nearly every use; unk06C in 8011AB30 */
    /* 0x06E */ u16   planesFrame;         /* lhu at 0x8017D040, 0x8015B778 */
    /* 0x070 */ f32   unk70;         /* swc1 at 0x80187D84; lwc1 at 0x80176C50 */
    /* 0x074 */ u8    unk74[3];      /* one byte per axis: actorCollidePoly (80155B90) indexes it with
                                      * a variable, base first (addu $v0,$s5,$s0 at 0x80159E3C);
                                      * 80182090 stores [0], [1], [2] (sb at 0x80182EDC,
                                      * 0x80187264, 0x80187278) */
    /* 0x077 */ u8    pad77;
    /* 0x078 */ u16   pathStop;         /* lhu at 0x8017AAF8, 0x80174A18 */
    /* 0x07A */ u16   spinStop;         /* lhu at 0x8017B480 */
    /* 0x07C */ u16   orbitStop;         /* lhu at 0x8017BC00 */
    /* 0x07E */ u8    pad7E[2];
    /* 0x080 */ Actor act;           /* see above. CHOICE of name: `act` in four of the five files
                                      * that had it as an Actor */
    /* 0x164 */ SfxSlot sfx;      /* lw at 0x80179F78, 0x8012A8D8 */
} Plat; /* 0x180 */

/* The list of platforms at 0x802904D0: the number linked, then a sentinel.
 *
 * THAT THE COUNT AND THE SENTINEL ARE ONE OBJECT is the ROM's: platListInit
 * forms the sentinel's address from the count's with one `addiu $v1,$v0,4`
 * (0x80179EB4), and platAdd the same way (0x80179EEC); cse can only
 * relate two addresses that share a symbol.
 *
 * What the ROM does NOT show is that the sentinel is a whole platform. Only
 * its two links are touched (0x802904D4 and 0x802904D8); it is compared with
 * and assigned to platform pointers, which is why it is one here, as with
 * ActorList. The split has no symbol from 0x802904DC up to 0x80292C10 (no
 * instruction forms an address there), so no other declaration competes for
 * the body. */
typedef struct PlatList {
    /* 0x000 */ s32  count;
    /* 0x004 */ Plat sentinel;
} PlatList; /* 0x184 */

/* What hangs off Plat+0x24, "Plat_Dest" to its allocator (0x10 bytes): what
 * a platform leaves behind when it is destroyed -- how many pieces, the
 * model they use and a sound (its three sfxPlayAt arguments).
 * code_80179810.c's Burst and the loader's Unk24 (code_80182090.c). +0x08 is
 * a word: the loader stores an s16 into it with `sw`, code_80179810.c passes
 * it to sfxPlayAt's s16 parameter, narrowed to `lh 0xA`, as Stop's +0x10.
 * The loader's u16 halves are stores. */
typedef struct PlatDest {
    /* 0x00 */ s32   pieces;
    /* 0x04 */ struct ActSkel *model;
    /* 0x08 */ s32   unk08;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   burstSfx;
} PlatDest; /* 0x10 */

/* What hangs off Plat+0x28, "Plat_Orbit" (0x4C bytes): a platform swinging
 * round a centre. code_80179810.c's Orbit names it whole; the loader
 * (code_80182090.c) flattens the sound and indexes the centre as f32[3]
 * (here `(&v.x)[i]`, byte-identical); code_8011C7F0.c and code_8018E660.c
 * name a few members. In code_80179810.c's terms, those of a PlatSpin: a
 * speed, per-axis flags marking the axis the circle is about, a countdown
 * (unk0A, reloaded from unk08), stops round the circle or an arc (unk10
 * either side of unk14), the centre, the present angle, and the sounds.
 * +0x44 is a word, as PlatDest's +0x08 (code_80179810.c reads `lh 0x46`). */
typedef struct PlatOrbit {
    /* 0x00 */ f32   speed;
    /* 0x04 */ s8    axes[3];
    /* 0x07 */ u8    pad07;
    /* 0x08 */ s16   pause;
    /* 0x0A */ s16   wait;
    /* 0x0C */ u8    numStops;
    /* 0x0D */ u8    nextStop;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ f32   flip;
    /* 0x14 */ f32   startAngle;
    /* 0x18 */ Vec3f centre;
    /* 0x24 */ f32   angle;
    /* 0x28 */ SfxSlot sfx;
    /* 0x44 */ s32   unk44;
    /* 0x48 */ s16   unk48;
    /* 0x4A */ s16   stopSfx;
} PlatOrbit; /* 0x4C */

/* What hangs off Plat+0x30, "Plat_Str" (0x28 bytes): two vectors and two
 * counters (code_80179810.c's Drv, whose names these are): two corner
 * vectors, a frame count and a signed phase counter. The corners are Vec3f
 * because platSetupPlanes copies Plat+0x13C into the first as one aggregate;
 * platStrUpdate walks all three with an index. The loader
 * (code_80182090.c's Unk30) memcpy's into +0x0C, +0x18, +0x1C and sets
 * +0x1A; code_8015C350.c and code_80180A80.c read the float at +0x04. */
typedef struct PlatStr {
    /* 0x00 */ Vec3f a;
    /* 0x0C */ Vec3f b;
    /* 0x18 */ s16   count;
    /* 0x1A */ s16   cc;
    /* 0x1C */ s16   unk1C;
    /* 0x1E */ u8    pad1E[0xA];
} PlatStr; /* 0x28 */

/* What hangs off Plat+0x34, "Plat_MvSpn" (0x40 bytes): three couplings to
 * other objects, each a factor and the id of the objects driven. This
 * object's turn times unk10 scales a velocity (unk00 plus the driven object's
 * own unk34) given to the objects with id unk14; its turn times unk18 becomes
 * the PlatSpin speed of the objects with id unk1C; and its movement along
 * unk28 times unk20 the PlatSpin speed of those with id unk24.
 * code_80179810.c's Gear (whose description that is), code_80182090.c's Rec40 (the loader, which indexes the two vectors
 * as f32[3]; `(&v.x)[i]` here, byte-identical) and code_80165340.c's
 * ObjGear. +0x0C is an array: code_80165340.c tests its address against
 * NULL (0x80174918) and reads [0] as an id; the loader memcpy's two bytes to
 * it. CHOICE of its length: two, all the room there is before the f32 at
 * +0x10 (code_80165340.c had four, running over it). */
typedef struct PlatMvSpn {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ s16   unk0C[2];
    /* 0x10 */ f32   unk10;
    /* 0x14 */ s16   unk14;
    /* 0x16 */ u8    pad16[2];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ s16   unk1C;
    /* 0x1E */ u8    pad1E[2];
    /* 0x20 */ f32   unk20;
    /* 0x24 */ s16   unk24;
    /* 0x26 */ u8    pad26[2];
    /* 0x28 */ Vec3f unk28;
    /* 0x34 */ Vec3f unk34;
} PlatMvSpn; /* 0x40 */

/* What hangs off Plat+0x40, "Plat_Push" (8 bytes): per-axis flags and a
 * float. The flags are signed: as u8, actorCollidePoly (code_80155B90.c)
 * changes; the
 * loader (code_80182090.c's Push) only sets them. code_8011AB30.c (its
 * Node) uses the float only. */
typedef struct PlatPush {
    /* 0x00 */ s8  axes[3];
    /* 0x03 */ u8  pad03;
    /* 0x04 */ f32 unk04;
} PlatPush; /* 0x08 */

/* What hangs off Plat+0x44, "Plat_Conf" (0x18 bytes): a box a platform is
 * confined to, three lower bounds and three extents, which platMove
 * (code_80179810.c) walks an axis at a time. One array:
 * code_8018E660.c indexes all six with one variable (`[c->unk0A]` up to 5 and
 * `[c->unk0A - 3]`); code_80179810.c and the loader had two f32[3] and read
 * the extents as `[3 + i]` here, byte-identical. Nothing shows it to be a
 * Box (RENAMES.md). */
typedef struct PlatConf {
    /* 0x00 */ f32 bounds[6];
} PlatConf; /* 0x18 */

/* What hangs off Plat+0x50, "Plat_Cat" (0x24 bytes): a catapult's arm.
 * Read off playerCatapultUpdate (code_80165340.c), the only function that looks
 * inside one: where the thing thrown is drawn to (relative to the platform),
 * the push and the upward speed it leaves with, an armed flag, two
 * countdowns and the arm's swing. Four views (ObjCat, the loader's Cat, two
 * bare completions); code_80165340.c's is the text. +0x20 is a word: as an
 * s16, playerCatapultUpdate changes; the loader memcpy's two bytes to its address,
 * which compiles the same either way. */
typedef struct PlatCat {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ f32   unk0C;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ s16   unk14;
    /* 0x16 */ s16   unk16;
    /* 0x18 */ s16   unk18;
    /* 0x1A */ s16   unk1A;
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ s32   unk20;
} PlatCat; /* 0x24 */

/* Which of a spinning platform's three axes turn: a byte each, and the
 * word they make, which code_80182090.c copies whole from a parent's
 * (lw/sw). The name is code_80182090.c's. */
typedef union Axes4 {
    s8  b[4];
    s32 w;
} Axes4;

/* What hangs off Plat+0x2C, "Plat_Spin" to its allocator (0x98 bytes,
 * jalloc in thirteen places in code_80182090.c's loader): the
 * platform's own rotation state. A speed, per-axis "this axis turns" flags,
 * the angles this frame and last and the turn applied to each, either a
 * number of equal stops round the circle (unk0C of them, unk0D the next) or
 * an arc to swing through (unk14 either side of unk30), a countdown that
 * holds it at a stop (unk0E, reloaded from unk0A), and its sounds.
 * platTurn adds the rest: per-axis "seek the angle in unk5C" flags
 * (unk68) with an acceleration (unk1C) and a speed limit (unk2C), a spring
 * back to zero (unk18), limits either side of unk30 (unk28, or fractions of
 * unk24, chosen by the bits of unk10) and a damping factor (unk6C).
 * (code_80179810.c's description.)
 * Twelve views in twelve files (Spin, Orbit98, View, PlatView, ObjSpin,
 * PlatSpin, two bare completions of the tag). What decided them:
 *  - +0x38..+0x5C are Vec3f: code_80179810.c copies unk38 into unk44 whole;
 *    the files that had f32[3] index them, `(&v.x)[i]` here;
 *  - +0x04 is a union: code_80182090.c copies it as one word, the others
 *    index its bytes;
 *  - +0x90 is a word: the loader stores an s16 into it with `sw`;
 *    code_80179810.c passes it to sfxPlayAt's s16 parameter, which cc1
 *    narrows to `lh 0x92`, as Stop's +0x10;
 *  - +0x20 is an s32 counter (code_80179810.c increments it and compares
 *    it, code_80155B90.c clears it);
 *  - the loader's +0x78..+0x86 are the SfxSlot's members, stores only; its
 *    other u16 views (+0x0A, +0x94, +0x96) are stores of what the other
 *    files read signed.
 * CHOICE of names: the typedef after the allocation and the tag, as
 * PlatCrumb; `sfx` as there. */
typedef struct PlatSpin {
    /* 0x00 */ f32   speed;
    /* 0x04 */ Axes4 axes;
    /* 0x08 */ u8    snaps;          /* a byte: platTurn tests it >= 2 and divides pi by
                                      * it (lbu); the loader memcpy's two bytes to its address */
    /* 0x09 */ u8    pad09;
    /* 0x0A */ s16   pause;
    /* 0x0C */ u8    numStops;
    /* 0x0D */ u8    nextStop;
    /* 0x0E */ s16   wait;
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u8    pad12[2];
    /* 0x14 */ f32   flip;
    /* 0x18 */ f32   spring;
    /* 0x1C */ f32   accel;
    /* 0x20 */ s32   unk20;
    /* 0x24 */ f32   unk24;
    /* 0x28 */ f32   limit;
    /* 0x2C */ f32   maxTurn;
    /* 0x30 */ f32   unk30;
    /* 0x34 */ f32   bank;
    /* 0x38 */ Vec3f angle;
    /* 0x44 */ Vec3f prevAngle;
    /* 0x50 */ Vec3f turn;
    /* 0x5C */ Vec3f goal;
    /* 0x68 */ s8    seek[3];
    /* 0x6B */ u8    pad6B;
    /* 0x6C */ f32   damping;          /* its damping; nmeUpdateEvilRobot sets 1.0f (swc1 at 0x801A51F4) */
    /* 0x70 */ f32   unk70;
    /* 0x74 */ SfxSlot sfx;
    /* 0x90 */ s32   unk90;
    /* 0x94 */ s16   unk94;
    /* 0x96 */ s16   stopSfx;
} PlatSpin; /* 0x98 */

/* What hangs off Plat+0x3C, "Plat_Crumb" to its allocator (0x34 bytes,
 * jalloc at 0x80187144's call): a platform that crumbles. A frame
 * counter and its two bounds, a float, a vector and the sound it plays.
 * Three views: code_80179810.c's Fall (the counter and bounds, read), the
 * script loader's Crumb (code_80182090.c, which only stores, the sound's
 * members flattened), code_8011C7F0.c's Wave (the sound only). The bounds
 * are s16 as code_80179810.c compares them; the loader's u16 stores are the
 * same `sh`.
 * CHOICE of names: the typedef after the allocation and the tag, as
 * PlatFan; `sfx` as code_8011C7F0.c and BuzzerNode. */
typedef struct PlatCrumb {
    /* 0x00 */ s16   timer;
    /* 0x02 */ s16   breakAt;
    /* 0x04 */ s16   fallAt;
    /* 0x06 */ u8    pad06[2];
    /* 0x08 */ f32   weight;
    /* 0x0C */ Vec3f home;
    /* 0x18 */ SfxSlot sfx;
} PlatCrumb; /* 0x34 */

/* ---- the footprint record -------------------------------------------------- */

/* 0x90 bytes, and the size is the ROM's: it is allocated as
 * jalloc(0x90, 1, "Footprint") (0x801A73F4, 0x801A8A78, 0x801AD808,
 * 0x801B5348, 0x801B6214) and (0x90, 1, "Footprnt") (0x80176CAC,
 * 0x801A02D8). footprintInit fills one in and footprintLink links it into
 * the list at 0x8029F170 (FootprintList below); Player.unk558 points at one.
 *
 * Named after what the ROM calls the allocation (notes/names/render.tsv has
 * the name it had before: three of the five files that had a view of it,
 * code_80165340.c, code_8019A990.c, code_801B4010.c, shared it; `NodeI` in
 * the two that only walk the list, code_80179810.c, code_801A6820.c).
 *
 * Something that hangs off a platform by an offset: the platform is at +0xC.
 * code_8019A990.c reads it as a ground particle (where it is, how long it has
 * left and how big); the position at +0x14 is from playerMakeFootprint, which
 * copies it out as one aggregate and adjusts its y.
 * footprintLink compares the word at +8 and reads +0x31 and +0x42;
 * footprintInit writes +0x08, +0x31, +0x40, +0x42 and +0x88.
 * footprintRetire (code_801A6820.c) takes one: footprintLink walks this
 * list and calls it with the node it picked (the node goes to $a0
 * at 0x801A6AC4, the call is at 0x801A6AD4). That file had the argument as a
 * type of its own, `ObjL`. */
typedef struct Footprint {
    /* 0x00 */ struct Footprint *prev;    /* 80179810, 801A6820 (8011C7F0 walks the list through +0 and
                                      * calls it `next`). lw at 0x8017A008; sw at 0x801A6830 */
    /* 0x04 */ struct Footprint *next;    /* named by 80179810 and 801A6820; the store at 0x801A682C
                                      * is to the sentinel's, by absolute address */
    /* 0x08 */ struct Texture *tex;         /* 801A6820: the particle's picture -- one of the three
                                      * Texture pointers texFind loads (gTexShadow, gTexBlastRing, gTexGlovePrint); handed to
                                      * texLoad (Texture *) and read through as a Texture (->unk18,
                                      * 0x801A6820's func at line 420); sw at 0x801A688C, compared for
                                      * equality between nodes at 0x801A6A1C */
    /* 0x0C */ struct Plat *plat;   /* 80165340, 80179810: lw at 0x8017A018, 0x8016F528. An s32
                                      * in 801B4010, which only stores zero (0x801B535C,
                                      * 0x801B6234) */
    /* 0x10 */ Vec3f *normalRef;         /* 80179810: lw at 0x8017A080, sw at 0x8017A0A8 */
    /* 0x14 */ Vec3f  pos;         /* copied whole by playerMakeFootprint (lw at 0x80176E0C, 10, 14) */
    /* 0x20 */ Vec3f  normal;         /* 80179810, 8019A990 (assigned whole, nmeSpawnRing:
                                      * sw at 0x801A0400) */
    /* 0x2C */ u8     r;         /* sb at 0x80176DEC, 0x801B6314. Stored only, as are g, */
    /* 0x2D */ u8     g;         /* b, unk30 and unk8A below: their sign is the files' */
    /* 0x2E */ u8     b;         /* spelling (three agree) */
    /* 0x2F */ u8     alpha;         /* lbu at 0x801A0088, 0x80176D60 */
    /* 0x30 */ u8     alphaTo;         /* sb at 0x80176D88, 0x801A03C0, 0x801B53D4 */
    /* 0x31 */ u8     flags;         /* flag bits: 801A6820 tests 0x2, 0x4 and 0x10 (lbu/andi at
                                      * 0x801A6908, 0x801A6928, 0x801A6AA0); sb at 0x801A68D8.
                                      * Only masked: the sign is CHOICE (EXCEPTIONS.md) */
    /* 0x32 */ u8     pad32[2];
    /* 0x34 */ f32    sizeRate;         /* 8019A990: lwc1 at 0x8019B224 */
    /* 0x38 */ f32    size;         /* lwc1 at 0x801A0128, 0x80174990; swc1 at 0x801B62F8 */
    /* 0x3C */ f32    sizeTo;         /* 80165340: lwc1 at 0x80176F80 (playerFootprintUpdate) */
    /* 0x40 */ s16    life;         /* 801A6820: sh at 0x801A68FC of a bare trunc.w.s of an f32;
                                      * signed by the ROM (as u16 footprintInit is 41/109) */
    /* 0x42 */ s16    age;         /* signed by the ROM: lh at 0x801A6AB0, slt against an s32 */
    /* 0x44 */ u8     pad44[4];
    /* 0x48 */ Vtx_t   vtx[4];     /* 801A6820: the quad it is drawn with. footprintDraw fills the
                                      * four in (sh 0x48..0x82, sb 0x54..0x87 off the record) and
                                      * hands their address to the RSP (addiu 0x48 at 0x801A72C8).
                                      * Vtx_t and not the Vtx union: nothing shows the record
                                      * 8-aligned */
    /* 0x88 */ s16    texExtent;         /* 801A6820: sh at 0x801A6888 from an int argument. Stored
                                      * only: the sign is CHOICE (EXCEPTIONS.md) */
    /* 0x8A */ u8     alphaStep;         /* sb at 0x80176DE8, 0x801A03D0, 0x801B53F4 */
    /* 0x8B */ u8     freeDelay;         /* 801A6820: sb at 0x801A6FCC (footprintRetire). Stored only */
    /* 0x8C */ u8     pad8C[4];
} Footprint; /* 0x90 */

/* The list of them at 0x8029F170: a sentinel, then the number linked.
 *
 * THAT THE SENTINEL AND THE COUNT ARE ONE OBJECT is the ROM's: footprintLink
 * holds &count (0x8029F200) in $a1 and forms the sentinel's address as
 * `addiu $v0,$a1,-0x90` (0x801A6A90), reading its first word as
 * `lw $v1,-0x90($a1)` (0x801A6A94). As with the other lists, only the
 * sentinel's two links are ever touched (0x8029F170 and 0x8029F174). */
typedef struct FootprintList {
    /* 0x00 */ Footprint sentinel;
    /* 0x90 */ s32  count;
} FootprintList; /* 0x94 */

/* ---- an actor's collision spheres ------------------------------------------ */

/* One of the 0x24-byte records in an actor's collision block, at +0x58 of it
 * (struct ActCol, still a tag): a position, two radii and flags. The base,
 * the stride and the Vec3f at +0 are the ROM's: case 40 of playerStateUpdate
 * indexes them with a variable (0x8016FCB4: n * 0x24, then three words
 * copied from +0x58 off the sum). Eight of them end exactly on the next
 * named member of the block, +0x178; that count is the fit, not something
 * the ROM states. Four files had it, with the same members.
 *
 * `flags` IS SIGNED, and the ROM decides it: nmeLoadType (code_80191120.c)
 * clears bit 0x20 in thirteen places, and the cases that do it more than
 * once keep the mask in a register (`addiu $a0,$zero,-0x21` at 0x80191C10,
 * then `and` at 0x80191C14 and 0x80191C34): a short's `&= ~0x20`, widened
 * with the constant -33, which cse shares. As a u16 the tree is already
 * `& 0xFFDF` and every site is an `andi` (1376 words for the ROM's 1380).
 * Three files had it u16; all three are byte-identical with s16 (their
 * loads are `lhu` either way: the value is stored straight back).
 *
 * The camera's collision spheres are the same record: jalloc(10 *
 * 0x24, 1, "CamColSph") (code_80182090.c) for D_801E76B0, D_801F95C8 and
 * D_801F95F0, and what a model node's unk3C points to. Two files had them as
 * Joint (Vec3f at +0x0C, an s32 at +0x18 the loader only zeroes, an s16 at
 * +0x22); every object is byte-identical on Hit. */
typedef struct Hit {
    /* 0x00 */ Vec3f unk00;          /* swc1 at 0x80191BB4; lwc1 at 0x8019B3F4 ([1]: 0x8019BACC) */
    /* 0x0C */ Vec3f unk0C;          /* a second point: code_801A6820.c passes an actor sphere's;
                                      * code_8011C7F0.c subtracts the camera spheres' unk00 from it;
                                      * code_801425D0.c copies unk00 into a model node's */
    /* 0x18 */ f32   unk18;          /* lwc1 at 0x8019AC4C, 0x80166328 */
    /* 0x1C */ f32   unk1C;          /* lwc1 at 0x80167EB8; swc1 at 0x80191A78 */
    /* 0x20 */ u8    unk20;          /* sb at 0x801A5138; [1]: sb at 0x80192C30. Stored only, as is */
    /* 0x21 */ u8    unk21;          /* this one (sb at 0x801A5134): the sign is the files' */
    /* 0x22 */ s16   flags;          /* sh at 0x80191C18; lhu/sh at 0x8016981C, 0x80130F2C.
                                      * `unk22` in 80165340 */
} Hit; /* 0x24 */

/* ---- the enemy record ------------------------------------------------------ */

/* One instruction of an enemy's program, 0x48 bytes, allocated under the
 * name "Instruct" and filled from the level stream by NMEInitInstruction, which
 * is what gives the extents of the members (it reads +0x04 as 4 or 12 bytes
 * by opcode, +0x10 as 12, +0x1C, +0x28, +0x30 and +0x3C as 4 and +0x2C as
 * 2). An enemy's current one sits at +0xE4 of its record: nmeFollowPlayer and
 * its three siblings hold o + 0xE4 in a register (`addiu $s2,$s1,0xE4`) and
 * read +4/+8/+0xC, +0x1C and +0x28 off it.
 * code_80197360.c interprets them and has the evidence for the two unions:
 *  - +0x04 is a vector for the opcodes that move (nmeExecInstruction hands its
 *    address to the Vec3f functions, e.g. vec3AddScaled at 0x80197AE0, and
 *    nmeUpdateLionfish reads +0x08 and +0x0C as floats), one integer for others
 *    (lw 0x4, tested, added to, taken modulo; lbu 0x7 for its low byte), and
 *    for one kind a whole Box, +0x04..+0x1B: nmePickWanderPoint (code_80191120.c)
 *    copies those 24 bytes out as one aggregate and uses them as a base
 *    point and a per-axis random range;
 *  - +0x1C goes to nmeMoveTo and nmeMoveToXZ as their float argument
 *    (lw into $a2, and both callees open with mtc1 $a2) and is an integer in
 *    opcodes 7, 10, 16 and 23 (compared with an s16, andi 0x4000, lbu 0x1F).
 * Four files had it. Two of them had a `Vec3f unk10` behind a 12-byte union
 * at +4; it is unk04.box.size here (one use, NMEInitInstruction reading twelve
 * bytes of the stream into it: addiu 0x10 at 0x80197434). */
typedef struct Instr {
    /* 0x00 */ s16 op;            /* the opcode. lh at 0x801977B0, 0x8019B0AC */
    /* 0x02 */ s16 duration;            /* its first operand. sh at 0x801973B4, lh at 0x80197BF4 */
    /* 0x04 */ union {
                   s32   i;          /* lw at 0x801982F0, 0x801939FC */
                   Vec3f v;
                   Box   box;
               } unk04;
    /* 0x1C */ union {
                   s32 i;            /* lw at 0x80193B60 */
                   f32 f;            /* lwc1 at 0x80193C74; lw into $a2 at 0x80197B24 */
               } unk1C;
    /* 0x20 */ u8  pad20[0x8];
    /* 0x28 */ u32 flags;            /* flag bits. CHOICE of sign (EXCEPTIONS.md): u32 in 80197360
                                      * and 8019A990, s32 in 80191120; only masked. lw at
                                      * 0x80197910, 0x8019317C */
    /* 0x2C */ s16 cond;            /* a condition (nmeConditionsMet's switch: lh at 0x801985A8) */
    /* 0x2E */ u8  pad2E[0x2];
    /* 0x30 */ f32 condMin;            /* 80197360: lwc1 at 0x801985EC */
    /* 0x34 */ u8  pad34[0x8];
    /* 0x3C */ f32 condMax;            /* 80197360: lwc1 at 0x80198600 */
    /* 0x40 */ u8  pad40[0x8];
} Instr; /* 0x48 */

/* An enemy's own state: the 0x1E4 bytes behind the actor in each 0x300-byte
 * enemy record. That it is a struct of its own at +0xE4 is the ROM's, three
 * ways:
 *  - nmeUpdateOpec keeps o + 0xE4 in a register ($s2) and stores unk194
 *    through it (sh 0x194($s2)); nmeUpdateLionfish and nmeCheckConditionals read one
 *    member both ways (0x25C($s0) and 0x178($s1)); nmeCharge holds
 *    o + 0xE4 in $s3 and reads +0x178, +0x17C and +0x188 off it;
 *  - nmeUpdateBabySpk forms &gNmes[i].ai.normal as (gNmes + i*0x300)
 *    + 0x130 (addu / addiu at 0x801A23BC): fold leaves the two constants of
 *    a doubly nested member apart, where a direct member of the record
 *    gives (sym + 0x130) + i*0x300 (443/445);
 *  - the stream's NMEADDNORMAL / NMEADDCONDITIONAL / NMEADDATTACK handlers
 *    base everything on &record.ai (offsets 0x4C..0x16A off 0x802994CC), and
 *    freeLevel2 forms &gNmes[0].ai and reaches the three tables off
 *    it (0x8011D148..0x8011D150).
 * Those three words are in the ROM, and are where the three tables' names
 * come from. Each member's offset in the whole record is in brackets, since
 * that is what a `0x25C($s0)` in the ROM shows.
 *
 * `instr` is the current instruction, copied by value out of the running
 * program (nmeSetStep). Three programs follow as tables of pointers to
 * allocated instructions, with their fill counts as three adjacent s16;
 * `program` points at whichever table is running, `step` is the live step in
 * it, `stepTime` a per-step frame counter. Five files had a view (NmeAi in four,
 * NmeCfg in code_80197360.c). */
typedef struct NmeAi {
    /* 0x000 [0x0E4] */ Instr  instr;        /* addiu 0xE4 at 0x8019E258, 0x801941C0 */
    /* 0x048 [0x12C] */ s32    inConditional;        /* sw at 0x8019194C; lw at 0x801981B4 */
    /* 0x04C [0x130] */ Instr *normal[0x1E]; /* lw at 0x8019C300; addiu 0x130 at 0x8019193C */
    /* 0x0C4 [0x1A8] */ Instr *conditional[0xA]; /* addiu 0xC4 at 0x80197680; lw at 0x80198AA4 */
    /* 0x0EC [0x1D0] */ Instr *attack[0x1E]; /* addiu 0xEC at 0x80197724; addiu 0x1D0 at 0x80193278 */
    /* 0x164 [0x248] */ s16    cooldown;       /* sh at 0x8019AFD0, 0x80176564; lh at 0x8019647C */
    /* 0x166 [0x24A] */ s16    numNormal;    /* lh at 0x80198C30; sh at 0x8019173C */
    /* 0x168 [0x24C] */ s16    numConditional; /* lh at 0x80198A74; sh at 0x80191740 */
    /* 0x16A [0x24E] */ s16    numAttack;    /* lh at 0x8019771C, 0x80193224 */
    /* 0x16C [0x250] */ Instr **program;      /* the running program. sw at 0x8019E7B4, 0x80191944 */
    /* 0x170 [0x254] */ u8     step;       /* its live step. lbu at 0x8019BEE8, 0x8019326C */
    /* 0x171 [0x255] */ u8     returnStep;       /* lbu at 0x801982F4; sb at 0x80193274 */
    /* 0x172 [0x256] */ u8     pad172;
    /* 0x173 [0x257] */ u8     loopCount;       /* a loop count: opcode 21 sets it, opcode 20 counts it
                                              * down. lbu at 0x801980C8 */
    /* 0x174 [0x258] */ s32    attackTime;       /* lw at 0x8019AE98, 0x80193258 */
    /* 0x178 [0x25C] */ s32    stepTime;       /* per-step timer, cleared on advance. lw at 0x8019B09C */
    /* 0x17C [0x260] */ Vec3f  target;       /* assigned whole (sw x3 from 0x801918DC); lwc1 at
                                              * 0x8019C334 */
    /* 0x188 [0x26C] */ s32    unk188;       /* a countdown. sw at 0x8019B20C; lw at 0x8019B214 */
    /* 0x18C [0x270] */ f32    unk18C;       /* swc1 at 0x801A0D4C, 0x8019494C */
    /* 0x190 [0x274] */ f32    unk190;       /* 80191120: swc1 at 0x80194940 */
    /* 0x194 [0x278] */ s16    pause;       /* a pause: counts down; negative waits for the
                                              * animation. sh at 0x8019AFCC; lh at 0x80192F9C */
    /* 0x196 [0x27A] */ s16    stepLeft;       /* a mirror of the current instruction's operand.
                                              * sh at 0x8019785C, 0x8019E6DC */
    /* 0x198 [0x27C] */ s32    flags;       /* flag bits. CHOICE of sign: s32 in 80191120, 8019A990
                                              * and 80182090, u32 in 80165340; only masked.
                                              * lw at 0x8019B428, 0x80191820 */
    /* 0x19C [0x280] */ s16    unk19C;       /* 80191120: sh at 0x801918EC */
    /* 0x19E [0x282] */ s16    bobPeriod;       /* bobbing: the period (lh, then to float, into
                                              * sineWave: 0x8019C290), and */
    /* 0x1A0 [0x284] */ f32    bobAmp;       /* the amplitude. lwc1 at 0x8019C2B8 */
    /* 0x1A4 [0x288] */ u8     shotMode;       /* sb at 0x801A5B80, 0x80191A2C. Stored only, as is */
    /* 0x1A5 [0x289] */ u8     shotIndex;       /* this one (sb at 0x801A5828): the sign is the files' */
    /* 0x1A6 [0x28A] */ u8     pad1A6[0x2];
    /* 0x1A8 [0x28C] */ f32    unk1A8;       /* 80191120: swc1 at 0x80191A34 */
    /* 0x1AC [0x290] */ Box    bounds;       /* handed to the box tests (addiu 0x290 at 0x8019DC44,
                                              * 0x801942A8); 80182090 fills it from the stream as
                                              * six floats */
    /* 0x1C4 [0x2A8] */ f32    unk1C4;       /* 80191120: swc1 at 0x80191B2C */
    /* 0x1C8 [0x2AC] */ f32    unk1C8;       /* 80191120: swc1 at 0x80191B00 */
    /* 0x1CC [0x2B0] */ f32    heading;       /* lwc1 at 0x8019C4A8; swc1 at 0x801918F4 */
    /* 0x1D0 [0x2B4] */ s16    effectTime[3];    /* indexed with a variable in three files (80191120,
                                              * 8019A990, 8012C5E0), so no fixed displacement to cite */
    /* 0x1D6 [0x2BA] */ u8     pad1D6[0x2];
    /* 0x1D8 [0x2BC] */ Vec3f  home;       /* 80191120: swc1 at 0x801918B8 */
} NmeAi; /* 0x1E4 */

/* One enemy: an actor, the enemy's own state and two sound slots, 0x300
 * bytes (0x2C8 + 2 * 0x1C exactly); the records of the array at 0x802996E8,
 * which the ROM forms as `lui 0x802A / addiu -0x6918` and reaches the Vec3f
 * at +0x34 off (0x8016F7FC, 0x801700C0). A record's address is compared with
 * an actor pointer (0x801700EC), and the array is indexed with an actor's
 * unkD4->unk02. Eight files had a view.
 *
 * THE SOUND SLOTS ARE NOT INSIDE `ai`: nmeUpdateAll (code_80191120.c)
 * anchors its addresses on &gNmes[0].unk2C8 itself (lui/addiu
 * 0x802999B0); as members of the struct at +0xE4 the anchor is +0xE4 and
 * seven words differ. code_80197360.c had them inside its NmeCfg.
 *
 * CHOICE of name: Nme in seven of the eight files (Rec in the other);
 * the ROM's word for the thing is "enemy" ("Found duplicate enemy %s", and
 * the NME of its stream keywords). The members' names are the ones most
 * files used. */
typedef struct Nme {
    /* 0x000 */ Actor   actor;
    /* 0x0E4 */ NmeAi   ai;
    /* 0x2C8 */ SfxSlot sfx[2];   /* `sfx` in two files */
} Nme; /* 0x300 */

/* ---- sprites ---------------------------------------------------------------- */

/* The picture a sprite draws: what crcString(name) finds and
 * texFind binds. Width and height at +0xC and +0xE (screenSprBuild:
 * lhu at 0x8014A5DC, 0x8014A630; playerThoughtBubble halves them to centre a
 * sprite). The extent is the last member shown.
 * A texture of a texture bank ("TexBank", src/code_8014F400.c); texLoad
 * (src/code_80150110.c) loads one into TMEM. Before notes/names/render.tsv
 * four of the seven files that had a view shared one name (Img in two,
 * PropSrc in one). */
typedef struct Texture {
    /* 0x00 */ s32 id;            /* its key in the bank: texFind (code_8014F400.c)
                                      * compares it with the one asked for */
    /* 0x04 */ u8  pad04[8];
    /* 0x0C */ u16 width;            /* lhu at 0x8014A5DC, 0x8011CA74 */
    /* 0x0E */ u16 height;            /* lhu at 0x8014A630, 0x8011CA78 */
    /* 0x10 */ u16 masks;            /* unsigned: texLoad (code_80150110.c) zero-extends
                                      * both into its G_SETTILE words (andi 0xffff) */
    /* 0x12 */ u16 maskt;
    /* 0x14 */ s32 size;            /* its size in the bank: texFind steps to the next
                                      * record by it */
    /* 0x18 */ s16 fmt;            /* signed: backdropDraw passes it to a callee with no
                                      * prototype, so the member's own sign picks `lh`
                                      * (0x8014B4E0); lh at 0x801214D4 */
    /* 0x1A */ s16 siz;            /* lh at 0x8014B4EC, 0x801214C8 */
    /* 0x1C */ s32 pixels;            /* lw at 0x8014A8E4. `void *` in 8011C7F0, which hands it on */
    /* 0x20 */ s32 palette;            /* lw at 0x8014B504, 0x801AEB90 */
} Texture; /* 0x24 shown */

/* A list of frames: unk00[0 .. unk04-1] are pictures. Pointers to Texture because
 * screenSprDraw stores a frame straight into a sprite's unk08 and reads
 * ->unk1C through it. */
typedef struct WidgetSub {
    /* 0x00 */ Texture **frames;          /* lw at 0x8014AD5C */
    /* 0x04 */ s16   count;          /* lh at 0x8014B1FC, 0x8014B8AC */
    /* 0x06 */ u8    pad06[2];
} WidgetSub; /* 0x08 */

/* What a sprite animates from, 0x10 bytes: the elements of gGaribSprites[] (the
 * stride is `sll 4` in code_80182090.c's indexed arm), and what
 * sprAnimStart copies WHOLE into a sprite at +0x24 (`self->unk24 = *desc`).
 * unk08 and unk0A are unsigned: code_801B7B40.c and code_8011C7F0.c convert
 * them to float (`lhu`, then cvt.s.w). code_80165340.c had them s16; its
 * one read of them is a 16-bit sum stored back, `lhu` either way
 * (0x80170430). */
typedef struct WidgetDesc {
    /* 0x00 */ WidgetSub *frames;     /* lw at 0x8014ADC4 */
    /* 0x04 */ u8  frameDelay;            /* sb at 0x8019C7D4, 0x801B4F3C (a Pcl's sprite) */
    /* 0x05 */ u8  mode;            /* lbu at 0x8014B854; sb at 0x8014ACC4 */
    /* 0x06 */ u8  alphaStart;            /* lbu at 0x8019C7B0 */
    /* 0x07 */ u8  alphaEnd;            /* sb at 0x8019C7D0, 0x801299D0 */
    /* 0x08 */ u16 scaleStart;            /* lhu at 0x8019C7A4, 0x801962A4 */
    /* 0x0A */ u16 scaleEnd;            /* lhu at 0x8019C7AC, 0x801962E0 */
    /* 0x0C */ u16 flags;            /* 8014A5C0 (sprAnimStart); named by it, the search found
                                      * no instruction of its own */
    /* 0x0E */ u16 life;            /* unsigned: lhu at 0x8014B8FC and 0x8014B954 (sprAnimStep
                                      * tests it and divides by it). sh at 0x8019C808, 0x801962CC */
} WidgetDesc; /* 0x10 */

/* A sprite's animation state, the last 0x14 bytes of a Spr: the WidgetDesc it
 * was started from, copied whole, and three counters behind it. One object
 * and not four members of Spr, because sprAnimStep addresses the counters
 * off the SAME base register as the copy (`lhu $v1,0x10($a1)`,
 * `lbu 0x12($a1)`, `lb 0x13($a1)` with $a1 = sprite + 0x24). */
typedef struct WidgetAnim {
    /* 0x00 */ WidgetDesc desc;      /* a whole struct: sprAnimStart assigns it from *desc */
    /* 0x10 */ u16   life;          /* Spr+0x34. unsigned: sprAnimStep counts it down and
                                      * tests the stored value with `andi 0xFFFF` (0x8014B918),
                                      * and multiplies by it off `lhu` (0x8014B960). sh at
                                      * 0x8014B8A4, 0x8019C804 */
    /* 0x12 */ u8    frame;          /* Spr+0x36. the frame index. sb at 0x8014B874 */
    /* 0x13 */ s8    delay;          /* Spr+0x37. a timer, signed: sprAnimStep reads it with
                                      * `lb` and tests it > 0. sb at 0x8014B838 */
} WidgetAnim; /* 0x14 */

/* A sprite: 0x38 bytes, and the size is the ROM's. It is allocated as
 * jalloc(0x38, 1, "Spr") (playerThoughtBubble) and (0x38, 1, "Obj_Sprite")
 * (code_8015C350.c), and the name here is the first of those. A node of the
 * list at 0x802892D8 (SprList below; sprLink links one in,
 * sprUnlink takes it out), a picture, a world position, on-screen
 * half-extents, four colour bytes, a signed pixel offset, and a copy of the
 * WidgetDesc it animates from.
 * Eight definitions in six files under four names (ObjA, Widget, Spr, Prop);
 * code_8014A5C0.c, which owns the list, had two, one for each half. It is
 * also the last 0x38 bytes of a Pcl, and four more files reached into it
 * there by flattened offsets. */
typedef struct Spr {
    /* 0x00 */ struct Spr *next;     /* three files; `prev` in 8012C5E0. sw at 0x8014A9E8, lw at
                                      * 0x8014AA20, 0x8011C828 */
    /* 0x04 */ struct Spr *prev;     /* lw at 0x8014AA80 */
    /* 0x08 */ Texture  *pic;          /* the current frame. lw at 0x8014A5D8; sprAnimStart sets it */
    /* 0x0C */ Vec3f pos;          /* world position: copied whole (lw/sw from 0x8014A6EC;
                                      * 0x80131BF4; sw at 0x8015C600) */
    /* 0x18 */ s16   scaleX;          /* sprDraw sizes the picture by unk18 * 33 / distance. lh at
                                       * 0x80170418; sh at 0x8014B860 */
    /* 0x1A */ s16   scaleY;          /* sh at 0x8014B85C, 0x80170448 */
    /* 0x1C */ u8    unk1C;          /* lbu at 0x8014ACD8; sb at 0x8014ACA8 */
    /* 0x1D */ u8    r;          /* this and the next three are the prim colour. lbu at
                                      * 0x8014C560; sb at 0x801774A8, 0x8015C680 */
    /* 0x1E */ u8    g;          /* lbu at 0x8014C564 */
    /* 0x1F */ u8    b;          /* lbu at 0x8014C57C */
    /* 0x20 */ u8    a;          /* lbu at 0x8014B2B8; sb at 0x8014A6D4 */
    /* 0x21 */ u8    flags;          /* lbu at 0x8014AC48 */
    /* 0x22 */ s8    offsetX;          /* signed: lb at 0x8014C330. playerThoughtBubble stores -width/2 */
    /* 0x23 */ s8    offsetY;          /* lb at 0x8014C3C0 */
    /* 0x24 */ WidgetAnim anim;     /* the WidgetDesc copy and its counters (above) */
} Spr; /* 0x38 */

/* One key of a model node's animation track: a value (a vector, or a
 * quaternion for the rotation track; code_80165340.c's playerRideUpdate
 * samples [1] of the scale and position tracks and the quaternion of the
 * rotation one) and its time. Two files, identical (Key, MdlKey). */
typedef struct MdlKey {
    /* 0x00 */ f32 v[4];
    /* 0x10 */ s32 t;
} MdlKey; /* 0x14 */

/* One sprite entry of a model node: a node's +0x2C points at its entries and
 * +0x28 counts them. 0x18 bytes; code_80191120.c allocates a copy of one as
 * "UniqSpr" (D_80109D0C), beside the node copy's "UniqAct". The picture
 * (+0x00: the level data's handle until texFind binds it, in
 * code_80150110.c), the sprite (+0x04, which sprAnimStart is given), an
 * offset from the node (+0x08.., transformed by guMtxXFMF in
 * code_801425D0.c) and a size (+0x0E, +0x10). Word-aligned, as
 * code_80191120.c's whole copy needs (lw/sw, not lwl/lwr).
 * Five views: Sub (code_801425D0.c), Elem (code_80155B90.c,
 * code_8015C350.c), S2 (code_8014F400.c, code_80150110.c), and
 * code_80191120.c's Prim. */
typedef struct MdlSpr {
    /* 0x00 */ Texture  *unk00;
    /* 0x04 */ Spr  *unk04;
    /* 0x08 */ s16   unk08;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ u8    pad12[4];
    /* 0x16 */ u16   unk16;
} MdlSpr; /* 0x18 */

/* The list of sprites at 0x802892D8. That the count sits in the same object
 * as the head is the ROM's (code_8014A5C0.c: its three lists each have their
 * counter at head + sizeof(element), and screenSprDrawOver computes
 * `addiu $a0,$a1,-0x74` back from one of them; as a plain scalar the counter
 * is a non-struct reference, which lets it float above the neighbouring link
 * stores, and the ROM does not have that). As with the other lists, only the
 * sentinel's links are touched.
 * Three files had it as ListA with the member `head`; a fourth declared the
 * sentinel alone. */
typedef struct SprList {
    /* 0x00 */ Spr  sentinel;
    /* 0x38 */ s32  count;
    /* 0x3C */ s32  unk3C;           /* 8014A5C0: sw at 0x8014B23C, lw at 0x8014B31C */
    /* 0x40 */ Texture *lastPic;           /* named by 8014A5C0, NO INSTRUCTION FOUND by the search */
} SprList; /* 0x44 */

/* A screen sprite, 0x74 bytes: two links, the picture, a screen position,
 * a depth, the two draw scales, four colour bytes, the bitmap array and the
 * SDK Sprite (PR/sp.h) it is drawn through, and an optional frame list.
 * code_8014A5C0.c owns its lists (gScreenSprs and the two beside it hold the
 * count at head + 0x74; screenSprDrawOver computes `addiu $a0,$a1,-0x74` back
 * from one) and draws it (screenSprDraw); screenObjInit / screenObjAdd
 * (code_80147000.c) make one. code_801B7B40.c's hint panel is three of them.
 * Ten files had their own copy, all of code_8014A5C0.c's layout; the text is
 * that file's. */
typedef struct ScreenSpr {
    /* 0x00 */ struct ScreenSpr *next;
    /* 0x04 */ struct ScreenSpr *prev;
    /* 0x08 */ Texture *pic;           /* the picture: texFind binds it (screenObjInit);
                                      * screenSprDraw stores a frame of unk70 here */
    /* 0x0C */ f32 x;            /* screen x / y (hudDrawStatus writes both) */
    /* 0x10 */ f32 y;
    /* 0x14 */ s16 depth;            /* the depth the lists are sorted by (sh at 0x8014A4D8) */
    /* 0x16 */ s16 frame;            /* current frame of unk70 (lh/lhu+sh in screenSprDraw,
                                      * wrapped at unk70->unk04) */
    /* 0x18 */ s32 scaleX;            /* the two draw scales, 0x400 = 1.0 */
    /* 0x1C */ s32 scaleY;
    /* 0x20 */ u8  r;            /* the colour spColor is given (screenSprDraw) */
    /* 0x21 */ u8  g;
    /* 0x22 */ u8  b;
    /* 0x23 */ u8  a;
    /* 0x24 */ Bitmap *tiles;        /* the tiles screenSprTile lays out; unk28.bitmap is
                                      * pointed at them */
    /* 0x28 */ Sprite sprite;         /* struct-assigned from the template gTextSprite
                                      * (screenSprBuild); its attr is screenObjInit's last
                                      * argument (sh at 0x8014A4E4) */
    /* 0x6C */ s32 belowText;
    /* 0x70 */ WidgetSub *frames;     /* frame list, or NULL for a still sprite: the same
                                      * {Texture **, s16 count} record a Spr animates from
                                      * (sw $zero at 0x8014A4C4) */
} ScreenSpr; /* 0x74 */

/* The list of screen sprites at 0x8028D9C0 (code_8014A5C0.c), with its count
 * at head + 0x74 (a member, not a scalar: see that file's header comment) and
 * the display-list cursor behind it.
 * unk78 is the cursor the sprite draws advance (splat's D_8028DA38). It is a
 * member, not a scalar: screenSprDraw reaches it both as bare %hi/%lo (one
 * use per block) and as an `la` held in $s1 across three calls (two uses in
 * one block), which is exactly what one member reference compiles to; the
 * object also provably extends past it (D_8028DA40 = head + 0x80 is
 * referenced). See notes/nearmiss/README_func_8014B110.md.
 * Four files had a ListB; code_8018B310.c's was another list (CollectList).
 * CHOICE: `sentinel`, as the other lists here (three files said `head`). */
typedef struct ListB {
    /* 0x00 */ ScreenSpr sentinel;
    /* 0x74 */ s32  count;
    /* 0x78 */ Gfx *unk78;
} ListB; /* 0x7C */

/* The 40-entry sprite/HUD slot table of code_8014A5C0.c, gDebris (the
 * debris sprites debrisSpawn hands out). Three files; code_8014A5C0.c's
 * text, named ScreenDebris because two other records are called Slot.
 * D_8028DD58 and D_8028DD5A are not separate arrays -- they are unk88/unk8A
 * of this struct, which splat named after the nearest label.
 *
 * The first 0x74 bytes are an ScreenSpr: debrisSpawn hands a ScreenDebris * to
 * screenSprBuild and to the inlined screenSprLink through an (ScreenSpr *) cast, so
 * a slot is simultaneously a draw-list node and the 0x1C bytes of debris state
 * at unk74..unk8F. */
typedef struct ScreenDebris {
    /* 0x00 */ struct ScreenDebris *next;
    /* 0x04 */ struct ScreenDebris *prev;
    /* 0x08 */ Texture *pic;
    /* 0x0C */ f32 x;      /* screen x / y */
    /* 0x10 */ f32 y;
    /* 0x14 */ s16 depth;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 scaleX;
    /* 0x1C */ s32 scaleY;
    /* 0x20 */ u8  unk20[3];
    /* 0x23 */ u8  a;
    /* 0x24 */ u8  unk24[0x48];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8  pad70[4];
    /* 0x74 */ f32 velX;      /* per-frame x / y velocity */
    /* 0x78 */ f32 velY;
    /* 0x7C */ u8  pad7C[4];
    /* 0x80 */ s16 alpha;
    /* 0x82 */ s16 alphaTarget;
    /* 0x84 */ s16 scale;
    /* 0x86 */ s16 scaleTarget;
    /* 0x88 */ s16 inUse;      /* in use */
    /* 0x8A */ s16 life;      /* frames to live */
    /* 0x8C */ u8  age;
    /* 0x8D */ u8  flags;      /* behaviour flags */
    /* 0x8E */ u8  fadeDelay;
    /* 0x8F */ u8  phase;
} ScreenDebris; /* 0x90 */

/* A particle, what pclSpawn returns: an actor, four bytes and a sprite,
 * 0x120 bytes. The pool of them is gPcls[120] (two files declare the
 * count). code_801425D0.c's drawScene walks the pool by that stride and
 * draws each record whose byte at +0xE4 is set; code_801B4010.c reads +0xE5.
 * The actor is shown by func_80175560, which copies the ball's 0x50-byte
 * ActBeh into the one at +0xD0, sets flags at +0x28 and an owner at +0x2C and
 * writes ActCol members through +0xD8; the sprite by func_80177888, which
 * passes +0xE8 to the sprite list's functions.
 * Ten views in nine files: Pcl in six, Rec120 in two, Obj120 and Obj. Five of
 * them had the actor's or the sprite's members flattened to their offsets in
 * the record.
 * CHOICE of name: Pcl, six files; `act` is what three of the five files that
 * had the actor as an Actor called it. */
typedef struct Pcl {
    /* 0x000 */ Actor act;
    /* 0x0E4 */ u8    inUse;         /* in use. 801425D0 (the pool walk), 80179810, 801B4010 */
    /* 0x0E5 */ u8    kind;         /* lbu at 0x801B50D0 */
    /* 0x0E6 */ s16   life;         /* 80191120: sh at 0x801962C4 */
    /* 0x0E8 */ Spr   spr;         /* 80165340 had it whole; the others by offset: +0xF8 is
                                      * its unk0C.y (lwc1 at 0x801298D4), +0x100 its unk18 (lh
                                      * at 0x8019C7BC), +0x114 its unk24.unk08, and so on */
} Pcl; /* 0x120 */

/* A bullet: 0x184 bytes, and both the size and the name are the ROM's.
 * bulletNew (code_801A8E30.c) makes one with
 * jalloc(0x184, 1, "Bullet") (`addiu $a0,$zero,0x184` at 0x801AA61C,
 * the string at 0x8010B364) and hands the address 8 bytes in to
 * actorAllocParts, which sets up an Actor (`addiu $a0,$s0,0x8` at 0x801AA634).
 * So: two links, an actor, and behind the actor two sprites, which
 * bulletFree walks as an array (`addiu $s1,$s1,0x38` off +0xEC, a count
 * per kind) and takes out of the sprite list with sprUnlink; the two end
 * at +0x15C, where the next member begins.
 * The links belong to the list at 0x8029F210 (BulletList below);
 * bulletLink puts a bullet in and bulletFree takes it out.
 * Views before this: Obj and Body (the record 8 bytes in) in code_801A8E30.c,
 * NodeM in three files, Chunk in two, Effect, Wrap, Unk8029020C.
 * CHOICE of names: `prev` at +0 and `next` at +4 are four files'. The ROM
 * does not say which way is forward: bulletLink puts a new bullet beside
 * the sentinel's +0 neighbour, and code_801425D0.c walks the list through +0.
 * `act` as in Plat and Pcl (one file each had act, actor and body); `sub` is
 * three files'. */
typedef struct Bullet {
    /* 0x000 */ struct Bullet *prev; /* lw at 0x801A8E58 (the sentinel's), 0x801A8E60; sw at 0x801A8E64 */
    /* 0x004 */ struct Bullet *next; /* sw at 0x801A8E5C, 0x801A8E6C */
    /* 0x008 */ Actor act;           /* actorAllocParts's argument, 0x801AA634 */
    /* 0x0EC */ Spr   sub[2];        /* addiu 0xEC at 0x80169F94; [0].unk18 is lh 0x104 at
                                      * 0x801A43C4, [1].unk18 lh 0x13C at 0x801A43E4 */
    /* 0x15C */ s16   age;        /* sh at 0x801AA694; lh at 0x801AB0F0 */
    /* 0x15E */ s16   unk15E;        /* lh at 0x801ADABC (bulletHit) */
    /* 0x160 */ u8    homing;        /* sb at 0x801AA6C4; lbu at 0x801AC7F4 */
    /* 0x161 */ u8    kind;          /* bulletNew's argument: sb at 0x801AA698. lbu at
                                      * 0x801A8E88; it indexes the 0xC0-byte records at 0x801F0330 */
    /* 0x162 */ s8    effect;        /* SIGNED, by the ROM: lb at 0x801AD1F8 (bulletUpdateAll, still
                                      * assembly). The three files that name it only store */
    /* 0x163 */ s8    unk163;        /* lb at 0x801A9530 (bulletFire, still assembly) */
    /* 0x164 */ Actor *target;       /* whose it is: 8019A990 compares it with the enemy and sets
                                      * it to the player. lw at 0x801AAFD8, 0x8019C884 */
    /* 0x168 */ SfxSlot sfx;         /* 8011C7F0; bulletFree passes its address to
                                      * sfxSlotStop (addiu 0x168 at 0x801A9018) */
} Bullet; /* 0x184 */

/* The list of bullets at 0x8029F210. The count is a member, and that is
 * codegen, not analogy (code_801A8E30.c): bulletLink increments it, and as
 * a member it matches where a free-standing `extern s32 D_8029F394` does not
 * (33 of 41 instructions: a non-struct scalar's load floats above the four
 * link stores made through the node pointer). */
typedef struct BulletList {
    /* 0x000 */ Bullet sentinel;
    /* 0x184 */ s32    count;
} BulletList; /* 0x188 */

/* A queued line of text (code_80145680.c): what textPrint queues and
 * returns, a node of the circular list headed at gTextQueue (the first two
 * members are the links), the text, a position, two scales, a colour, a
 * state (textQueueDraw draws entries in state 1 once and promotes them to 2,
 * and skips those in 2). Four files had it, identically, as Entry; the name
 * is five other records' too. */
typedef struct TextEntry {
    /* 0x00 */ struct TextEntry *next;
    /* 0x04 */ struct TextEntry *prev;
    /* 0x08 */ u8  text[0x40];
    /* 0x48 */ s32 x;
    /* 0x4C */ s32 y;
    /* 0x50 */ f32 scaleX;
    /* 0x54 */ f32 scaleY;
    /* 0x58 */ u8  r;
    /* 0x59 */ u8  g;
    /* 0x5A */ u8  b;
    /* 0x5B */ u8  a;
    /* 0x5C */ s32 state;
    /* 0x60 */ s32 font;
} TextEntry; /* 0x64 */

/* One animated HUD readout (hudDrawStatus, code_8014A5C0.c): a displayed
 * value (unk00) that eases halfway toward its target (unk04) every frame, a
 * second such pair (unk08/unk0C) that doubles as the alpha of the queued
 * text entry it drives (unk14). gHudMeters is nine of them; [3].unk14 is the
 * lives text, which is why 0x80284DC0 + 3*0x18 + 0x14 = 0x80284E1C shows up
 * as the hoisted slot address in that function. Four files, identical. */
typedef struct Meter {
    /* 0x00 */ s32 value;
    /* 0x04 */ s32 target;
    /* 0x08 */ s32 alpha;
    /* 0x0C */ s32 alphaTarget;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ TextEntry *text;
} Meter; /* 0x18 */

/* ---- the two large state objects at 0x8028FBD8 and 0x8029F468 ------------ */

/* Both were established by code_80165340.c from playerStateUpdate ("this
 * function", "here" and "this file" in the two comments below are that
 * function and that file) and moved here with its evidence. Members other
 * files reach are added with the file and the instruction. Pointees only one
 * file describes are tags that file completes. */

/* The 0x5AC-byte object at 0x8028FBD8.  Base and size are the ROM's own:
 *
 *   - playerInit holds &D_80290140 in $s0, forms 0x8028FBD8 as
 *     "addiu $a0,$s0,-0x568" (0x80175BC0) and passes it to memZero with
 *     0x5AC in $a1.  memZero zeroes n bytes (matched, in
 *     src/code_8013FBC0.c), so the object is [0x8028FBD8, 0x80290184).  cse's
 *     use_related_value can only derive one address from another when both
 *     share a symbol, so 0x80290140 is inside the same symbol, and nothing
 *     lower is: 0x8028FBD8 is the address the whole is cleared from.
 *   - The same function forms 0x8028FC08 as "addiu $s1,$s0,-0x538"
 *     (0x80175BD0) and 0x8028FCEC as "addiu $s0,$s0,-0x454" (0x80175BF4),
 *     zeroes 0xE4 bytes at each and hands each to actorAllocParts, which
 *     allocates an actor record's sub-objects (src/code_801425D0.c): two
 *     embedded Scenes, at +0x30 and +0x114.
 *     playerSetState forms 0x8028FCEC as "addiu $a0,$a0,0x114" off
 *     &gPlayer itself (0x801680B8).
 *   - physicsLateUpdate forms 0x802900CC as "addiu $a1,$s0,0x4DE" off
 *     &D_8028FBEE (0x8016161C, twice more below) and 0x802900AC as
 *     "addiu $a1,$s0,0x470" off &D_8028FC3C (0x80161068).
 *   - playerUpdate reads 0x8028FBF6 as "lh -0x556($s0)" off &D_8029014C
 *     (0x80171C20), reads 0x8029014C as "lw 0x54C($a0)" off &D_8028FC00
 *     (0x801723B8) and forms 0x80290118 as "addiu $s0,$v1,0x522" off
 *     &D_8028FBF6 (0x80172474).  freeLevel2 forms 0x8029014C as
 *     "addiu $s0,$s0,0x558" off &D_8028FBF4 (0x8011CDC8).
 *
 * So the counters at 0x8028FBD8.., the pointers and vectors around
 * 0x80290094 and the two sound slots at 0x8029014C, which end exactly at
 * +0x5AC, are members of one object.  notes/playerStateUpdate/addrscan.py lists
 * every such relation in the ROM for an address range; bzscan.py lists the
 * memZero calls.
 *
 * It began with only the members playerStateUpdate touches; other functions and
 * files have named more since, each with its instruction.  Between +0x1F8
 * and +0x4A4 the ROM takes addresses at 0xE4 spacing (0x8028FDD0,
 * 0x8028FEB4, 0x8028FF98, each related to its own +0xC8 in powerUpStart or
 * powerUpEnd): three more actor records, five in all from +0x30, which
 * playerCompanionsUpdate confirms.  Other matched files still declare several of these addresses
 * as their own externs (gPlayer as an s16 in src/code_801AE510.c,
 * D_8028FBF4 in src/code_8011AB30.c, D_8029014C in two); those files touch
 * them once per block, where the two spellings assemble identically. */
typedef struct Player {
    /* 0x000 */ s16    stateLock;
    /* 0x002 */ s16    unk02;
    /* 0x004 */ s16    unk04;      /* the head's decrement: la $a0 + lh/sh 0($a0),
                                    * where a plain scalar folds both */
    /* 0x006 */ u8     unk06[2];
    /* 0x008 */ void  *unk08;
    /* 0x00C */ s32    unk0C;
    /* 0x010 */ s16    lastState;
    /* 0x012 */ s16    stateFrames;
    /* 0x014 */ s8     gait;      /* la + lb 0x0($s1), 0x8016CD18 */
    /* 0x015 */ s8     gaitPrev;      /* signed: lb at 0x80165D28 (playerCanEnterState, `== 2`); its one
                                    * store copies the s8 unk14 (playerUpdate) */
    /* 0x016 */ s16    unk16;
    /* 0x018 */ s32    contactPrev;
    /* 0x01C */ s16    inputLock;      /* 80133E60 (lh at 0x801367B8), 80179810, 8011C7F0; playerLockInput:
                                    * la + lh/sh 0($a1), 0x80173D00. 8011AB30 had it as a global
                                    * of its own, D_8028FBF4 */
    /* 0x01E */ s16    deathTimer;
    /* 0x020 */ s16    idleFrames;      /* case 0 opens by putting &it in $s1
                                    * (0x8016ACBC) and works off that base */
    /* 0x022 */ u8     unk22;      /* case 39: la + lbu/sb 0($s2) */
    /* 0x023 */ u8     unk23;      /* lbu/sb 0($a1) across 0x8016A7D0..0x8016A820 */
    /* 0x024 */ s16    unk24;      /* 80165340 (playerSetState): la + lh / sh 0($a0) at
                                    * 0x80167CD0..0x80167D18 (`slti 4`, then `addiu 1`),
                                    * `sh $zero` at 0x80168A64 */
    /* 0x026 */ s16    unk26;
    /* 0x028 */ s16    fallFrames;      /* 80179810; lh at 0x80166210, 0x80171B18, sh at 0x8017218C */
    /* 0x02A */ u8     pad02A[2];
    /* 0x02C */ s32    airJumpUsed;
    /* 0x030 */ Actor  unk030;
    /* 0x114 */ Actor  probe;
    /* 0x1F8 */ Actor  unk1F8;     /* three more actor records: playerCompanionsUpdate works on each by */
    /* 0x2DC */ Actor  unk2DC;     /* its members (their unkC8, unk78, unk9C, unkBC ...) off one */
    /* 0x3C0 */ Actor  unk3C0;     /* base register each */
    /* 0x4A4 */ f32    unk4A4;
    /* 0x4A8 */ Vec3f   unk4A8;
    /* 0x4B4 */ s16    unk4B4;     /* 80165340 (playerCanEnterState): lhu / addiu 1 / sh 0($a1) at
                                    * 0x80167138..0x80167150, the old value sign-extended and
                                    * compared (`slti 3`); `sh $zero` at 0x801671D0 */
    /* 0x4B6 */ u8     unk4B6[2];
    /* 0x4B8 */ struct Plat *catapult; /* the catapult at work (playerCatapultUpdate) */
    /* 0x4BC */ void  *unk4BC;     /* loaded twice for args 9/10 of platCarry
                                    * (0x8016D124..30): a member is reloaded
                                    * after the outgoing-argument store, a
                                    * scalar global is not */
    /* 0x4C0 */ Vec3f  unk4C0;     /* playerDamage passes its address to the vector functions,
                                    * formed as &unk4CC - 0xC (0x80174698) */
    /* 0x4CC */ struct Plat *unk4CC; /* its actor's position is taken, `addiu $a2,$a2,0xB4` at
                                    * 0x801746B0 */
    /* 0x4D0 */ struct Plat *unk4D0; /* a platform: fearBossUpdate (code_8012C5E0.c) tests its flags word,
                                    * `lw $v0,0x14($v0)` / `andi $v0,$v0,0x4000` at 0x8012FA24, the bit that
                                    * function sets on a platform it found by id (0x8012FBCC..E0). It was
                                    * void * from code_80165340.c, which only passes it on, twice, as the
                                    * last two arguments of platCarry (`Plat *` in that function's
                                    * definition) */
    /* 0x4D4 */ struct ObjPlane *unk4D4[4]; /* Glover's four contact planes, copied one word at a time
                                    * (physicsLateUpdate, sw 0x0($a1) at 0x80161084) */
    /* 0x4E4 */ struct ObjPlane *unk4E4; /* 80133E60: lw at 0x801367E8, lwc1 0x4 off it at 0x801367FC,
                                    * passed on as a plane at 0x80138698 */
    /* 0x4E8 */ s32    unk4E8;     /* 80165340 (playerUpdate): lw / addiu 1 / sw at 0x80172C60,
                                    * `sw $zero` at 0x80172C7C; frames the plane in unk4E4 has
                                    * stayed the same */
    /* 0x4EC */ s32    unk4EC;     /* 80165340 (playerUpdate): lw at 0x80172C84 (compared with 6),
                                    * lw / addiu 1 / sw at 0x80173314 */
    /* 0x4F0 */ Actor *ridden;     /* case 40 reloads it at 0x8016FBCC, 0x8016FD50,
                                    * 0x8016FEA0, ... after each pointer store */
    /* 0x4F4 */ Vec3f   rideOffset;
    /* 0x500 */ s16    rideSphere;
    /* 0x502 */ s16    unk502;     /* 80191120, 8019A990, 80165340 (func_80173F6C); sh at 0x8012BAE4,
                                    * 0x8017401C, 0x80194F5C */
    /* 0x504 */ s16    unk504;     /* head: la $s0 + lh/sh 0($s0), 0x8016A708 */
    /* 0x506 */ u8     unk506[2];
    /* 0x508 */ struct Plat *unk508;
    /* 0x50C */ f32    unk50C;     /* la + lwc1 0($reg) at 0x8016DF74, 0x8016E048 */
    /* 0x510 */ s32    unk510;     /* 80179810; lw at 0x80172024, sw at 0x80172044 */
    /* 0x514 */ s32    unk514;     /* 80165340 (playerUpdate): lw at 0x80172034, tested for zero */
    /* 0x518 */ Pcl   *unk518;     /* func_80175560 stores pclSpawn's result here; 801B4010
                                    * reads it as an actor, which a Pcl opens with */
    /* 0x51C */ s16    unk51C;
    /* 0x51E */ u8     unk51E[2];
    /* 0x520 */ Vec3f  unk520;     /* 80139D70 (levelUpdate) copies the player actor's unk78
                                    * into it whole; 801AE510 (func_801B2A1C) reads .x and .y.
                                    * Both files had it as a global of their own, D_802900F8 */
    /* 0x52C */ s32    contactFrames;     /* 80165340 (playerUpdate): lw at 0x80172F68 (`slti 3`),
                                    * lw / addiu 1 / sw at 0x80173284, `sw $zero` at 0x801732A0 */
    /* 0x530 */ s16    unk530;
    /* 0x532 */ s16    unk532;     /* 80165340 (playerCanEnterState): lh at 0x80165A58, tested for zero.
                                    * 80139D70 has it as a global of its own, D_8029010A */
    /* 0x534 */ u8     unk534[0xC];
    /* 0x540 */ s16    unk540[3];  /* AN ARRAY OF THREE, and that is the ROM's: two loops run a
                                    * variable index over it with the bound `slti 3`
                                    * (playerUpdate: base formed at 0x80172474, index scaled
                                    * `sll 1` and added at 0x80172480/84, slti at 0x801724C0;
                                    * platRestSequence: 0x8017E808, slti at 0x8017E82C), and
                                    * gloverAddEffectTime (801A8E30, which had it as a u16 global of its own,
                                    * D_80290118) indexes it by its argument (0x801ADFD8..E8).
                                    * The third element is +0x544, which code_80165340.c had
                                    * as a scalar `unk544` (playerGloveChangeUpdate: lh at 0x80176780,
                                    * sh at 0x8017691C) and code_8011AB30.c as a global of its
                                    * own; a constant index gives the same instructions. Not
                                    * four: both loops stop at 3, and unk546 is its own member */
    /* 0x546 */ s16    otherGlove;     /* 8011AB30, 801A8E30, 8011C7F0 */
    /* 0x548 */ Vec3f  footprintPos;     /* playerMakeFootprint copies a particle's position here, three
                                    * words off &unk548 (0x80176E04..20) */
    /* 0x554 */ s16    footprintFrames;     /* playerMakeFootprint: sh at 0x80176E6C */
    /* 0x556 */ s16    unk556;
    /* 0x558 */ Footprint  *footprint;     /* playerMakeFootprint: sw at 0x80176E00; lw at 0x80176EE8,
                                    * 0x8017A030. 80179810 compares it with the nodes of the
                                    * list at 0x8029F170 as it walks them */
    /* 0x55C */ s32    unk55C;
    /* 0x560 */ s32    unk560;     /* 80165340 (playerUpdate): lw / addiu -1 / sw 0($v1) at
                                    * 0x80171E54..0x80171E60 */
    /* 0x564 */ s32    unk564;
    /* 0x568 */ Spr   *thought[2]; /* the two sprites of the thought bubble (playerThoughtBubble) */
    /* 0x570 */ s16    unk570;     /* 80133E60 (lh at 0x80137F4C); playerCheckSlide: sh at 0x80175870 */
    /* 0x572 */ s16    unk572;     /* 80165340 (playerUpdate): sh at 0x80171DA8; lh / sh 0($a0) at
                                    * 0x80171DBC..0x80171DCC */
    /* 0x574 */ SfxSlot sfx[2];
} Player;                                  /* 0x5AC */

/* The player's states: gPlayerActor.unkD4->unk04, set by playerSetState,
 * run by playerStateUpdate, chained by gPlayerStateTable and
 * playerCanEnterState (notes/subsystems/player.md has the evidence for each).
 * Only the states whose bodies show what they are have a name; the others
 * stay numbers. */
#define PLAYER_STATE_IDLE        0x00 /* stick still, on the ground, slow; idle animations past 400 frames */
#define PLAYER_STATE_WALK        0x01 /* stick > 5 on the ground; gait and footsteps by speed */
#define PLAYER_STATE_AIR         0x02 /* entered (playerSetState) it is the jump, A on the ground; stored directly it is the fall */
#define PLAYER_STATE_BALL        0x03 /* the ball is the player's (ball.unk2C), the stick pushes the ball */
#define PLAYER_STATE_SKID        0x07 /* the stick reversed at speed, or a slippery surface; dust */
#define PLAYER_STATE_CROUCH      0x08 /* Z held on the ground: contact size 4 */
#define PLAYER_STATE_CROUCH_END  0x0A /* Z let go: size 13 again */
#define PLAYER_STATE_LAND        0x11 /* touching ground after the air states */
#define PLAYER_STATE_POUND       0x12 /* Z in the air: held still, then falling at -14 */
#define PLAYER_STATE_POUND_LAND  0x13 /* its landing: dust, sound, the footprint blast */
#define PLAYER_STATE_ON_BALL     0x14 /* L with the ball: standing on it (contact forced), the stick rolls it */
#define PLAYER_STATE_CRAWL       0x15 /* the stick while crouched */
#define PLAYER_STATE_EDGE_CLIMB  0x17 /* back up from EDGE_HANG */
#define PLAYER_STATE_EDGE_HANG   0x18 /* walked slowly over an edge with a drop of 30 beyond: turned round and held at the edge */
#define PLAYER_STATE_LEDGE_GRAB  0x19 /* in the air, the probe 18 ahead finds a floor within 12: held at its edge */
#define PLAYER_STATE_LEDGE_CLIMB 0x1A /* up from LEDGE_GRAB, 16 above the probe */
#define PLAYER_STATE_LEDGE_DROP  0x1B /* Z, or the stick one way, from EDGE_HANG / LEDGE_GRAB: pushed off */
#define PLAYER_STATE_HURT        0x1C /* playerDamage and playerDie */
#define PLAYER_STATE_PUSH        0x1D /* walking into a wall for more than three frames */
#define PLAYER_STATE_CAST        0x20 /* R with a potion (gPlayerStats[22]): the potion's projectiles and lights */
#define PLAYER_STATE_TAKE_BALL   0x22 /* B with the ball within 40 (playerCanTakeBall): moved onto it, then BALL */
#define PLAYER_STATE_SLIDE       0x23 /* landed on a slope steeper than its surface allows (playerCheckSlide) */
#define PLAYER_STATE_RIDE        0x24 /* on the back of gPlayerActor.unk2C (playerRideUpdate); Z lets go */
#define PLAYER_STATE_LOCATE      0x2A /* B held with no ball to take: the thought bubble points to the ball (or the nearest garib) */

/* Indices of gPlayerStats (s32[25]) that the code shows. */
#define PSTAT_LIVES       2  /* playerLoseLife decrements it; the HUD prints it "%2d"; code_8018B310 adds one */
#define PSTAT_HEALTH      3  /* playerDamage subtracts from it, playerDie at 0; refilled to 3 */
#define PSTAT_HURT_FRAMES 21 /* 0x3C after a hit: playerDamage ignores hits and playerUpdate flickers the player while it counts down */
#define PSTAT_POTION      22 /* the potion R casts: PLAYER_STATE_CAST's test copies it to [23] and [24] */
#define PSTAT_CAST        23 /* the potion being cast: PLAYER_STATE_CAST's entry and body switch on it */

/* The object at 0x8029F468.  Three results put it together:
 *
 *   - 0x8029F46C..0x8029F487 is one object by src/code_801AE510.c's result
 *     (its `Party`): ballRelease's stores to +0x1A, +0x00, a 12-byte copy
 *     at +0x04 and +0x12 keep their order only as members of one object.
 *   - 0x8029F487 on is the same symbol by address arithmetic.  powerUpStart
 *     forms 0x8029F488 as "addiu $s3,$s2,0x1" and 0x8029F550 as
 *     "addiu $a0,$s2,0xC9" off &gBallKind (0x8018CF70, 0x8018CF90);
 *     ballHit forms 0x8029F5A8 as "addiu $a0,$s1,0x121" off
 *     &gBallKind (0x801AEDD8); ballUpdate reads 0x8029F5A8 as
 *     "lw -0x22($s2)" off &D_8029F5CA (0x801AF1D4) and 0x8029F487 as
 *     "lb -0x13D($a3)" off &D_8029F5C4 (0x801AF9AC).  So the two words at
 *     0x8029F5C4 / 0x8029F5C8 are in it too, and the last address the ROM
 *     relates is 0x8029F5CA.
 *   - 0x8029F468 is a member of an aggregate: this function's tail has
 *     `la $t0` + lw/sw 0($t0) for it (0x80171568, 0x801715F4), playerDie
 *     and ballUpdate read and write it through a register the same way
 *     (0x80174368, 0x801B0AC8, 0x801B0D7C), and spelled as a scalar here 36
 *     instructions differ (measured).
 *
 * ODDITY: what is NOT shown is that 0x8029F468 is this object's first member
 * rather than a one-word aggregate of its own.  No instruction relates it to
 * 0x8029F46C; the function matches with it at offset 0, at a non-zero offset
 * of a lower symbol, and in a struct by itself (all measured).  It is placed
 * here because it is a member of something, it is the word directly below an
 * object that must start on a 4-byte boundary at or below 0x8029F484, and
 * the alternative is an aggregate of one s32.  The end is likewise the last
 * related address rounded up, 0x8029F5CC, not a size the ROM states.
 *
 * +0x20..+0x103 is an actor record (unk020): powerUpLoadModel (code_8018B310.c)
 * tests its unkC8 (0x8029F550) and writes its unk78.y (0x8029F504) exactly as
 * it does the player's second actor gPlayer.unk1F8, and ballUpdate
 * takes an actor's member offsets off it (+0x34, +0x78, +0x7C, +0x9C from
 * 0x8029F504) and its +0xC8 from 0x8029F487. 0xE4 bytes, sizeof(Actor).
 * unk15C is read as a float here (0x8016A994 lwc1); src/code_801AE510.c,
 * which had it and unk160 as a `Timers` of its own, only stores zero to it. */
typedef struct BallState {
    /* 0x000 */ s32     lostTimer;  /* frames until playerLoseLife once the ball is gone */
    /* 0x004 */ Nme *holder;     /* the enemy holding the ball. `Nme *` in src/code_80191120.c;
                                     * case 42 reads the s16 at +0x20 of what it points at */
    /* 0x008 */ Vec3f   holdOffset; /* where on the holder */
    /* 0x014 */ s16     holdSphere; /* the holder's sphere, -1 none. 80191120; lh at 0x8016120C, sh at
                                     * 0x80194EB4 */
    /* 0x016 */ s16     ownerTimer; /* gBall.owner is cleared when it runs out */
    /* 0x018 */ s16     unk18;
    /* 0x01A */ s16     unk1A;
    /* 0x01C */ s8      unk1C;
    /* 0x01D */ u8      unk1D;
    /* 0x01E */ s8      state;      /* 0 free, 1 held, 2 destroyed, 5 inside its holder */
    /* 0x01F */ s8      kind;       /* 0..6, the look (gBallTextures) */
    /* 0x020 */ Actor   unk020;     /* see above */
    /* 0x104 */ s32     unk104;
    /* 0x108 */ f32     unk108;     /* 801AE510: lwc1 at 0x801AFFA0 and 0x801AFFE8 (as +4 off a
                                     * register holding &unk104), swc1 at 0x801AFFD8; ballUpdate
                                     * eases it between 0 and 1 while unk104 counts down */
    /* 0x10C */ s32     unk10C;     /* 80179810, 8019A990; lw/sw at 0x8013F924/34, sw at 0x8017E5F0 */
    /* 0x110 */ Vec3f   holderRot;  /* 80191120: the holder's rot copied here whole (0x80194EF8) */
    /* 0x11C */ s32     lookFrames; /* 801AE510: a frame count; lwc1 / cvt.s.w at 0x801AF6CC, lw /
                                     * addiu 1 / sw at 0x801AF70C..20 */
    /* 0x120 */ s32     prevKind;   /* 801AE510: lw into $a1 for ballBlendPalette at 0x801AF6F4 */
    /* 0x124 */ SfxSlot sfx[2];     /* [0] rolling, [1] hit. 8011C7F0 (it was D_8029F58C there): addiu
                                     * at 0x8011CDC4, lw at 0x8011CDF4 and 0x8012AB8C; handles tested,
                                     * slots passed to sfxSlotStop */
    /* 0x15C */ f32     growth;     /* non-zero while the ball is grown */
    /* 0x160 */ s8      unk160;     /* its load at 0x8016AAA0 does not move above the
                                     * `unk0D8->... = ` store at 0x8016AA98, as a
                                     * scalar global's would */
    /* 0x161 */ u8      hits;       /* 8011C7F0; sb at 0x8011CE84, lbu at 0x801431D8 (801425D0 has
                                     * it as a global of its own, D_8029F5C9), 0x801AECF0 */
    /* 0x162 */ u8      hitGrace;   /* 8019A990: `lbu $v0,%lo(D_8029F5CA)` at 0x8019CD0C (nmeUpdateRobes) */
    /* 0x163 */ u8      maxHits;    /* 801AE510: `lbu %lo(D_8029F5CB)` at 0x801AECF8, compared with
                                     * hits (ballHit) */
} BallState;

/* ---- the game-state record at 0x801E7530 ------------------------------ */

/* 0x60 bytes of global game state, declared as an array because five files
 * write it `gGameState[0].member`; nothing matched indexes past element 0, so
 * the element count and whether it was an array at all are NOT established.
 * The name is the address: nothing in the ROM names it.
 *
 * Five files had this struct (as `Sub`, and `Sub7530` in code_80165340.c);
 * eight more reach its bytes as globals of their own (gGameState as a scalar,
 * D_801E7531, D_801E753C/3E, D_801E7541/42, D_801E7584/86/8C).
 *
 * THAT THESE ARE MEMBERS OF ONE OBJECT is shown three times over:
 *  - levelEndSave (code_8011C7F0.c) reloads the level byte and redoes the
 *    index arithmetic after every store into gBestTimes[]; a bare `s8`
 *    survives those stores and is cse'd (167/168 and the wrong addressing),
 *    a member is not (sched.c's true_dependence exempts only loads that are
 *    !MEM_IN_STRUCT_P).
 *  - playerStateUpdate (code_80165340.c): the ROM holds &gGameState[0].unk01 in
 *    $t1 and reads +2, +6, +7, +8 and +9 off it.
 *  - tipsUpdate (code_801B7B40.c) reads unk01 and unk56 off one hoisted
 *    register.
 *
 * THE ALIGNMENT IS 4, and that is load-bearing: hudDraw
 * (code_8014A5C0.c) tests `unk00 == 4 && unk01 == 0x2C`, fold_truthop merges
 * the two into one adjacent-field compare and get_best_mode widens the access
 * to the struct's alignment. At alignment 2 that is an `lhu` against 0x42C;
 * at 4 it is the ROM's `lw` + `and 0xFFFF0000` against 0x042C0000. The s32
 * padding is what gives it; no member the code reaches is 4 bytes wide.
 *
 * worldDone (unk05) starts at 0x801E7535, not 0x801E7534: gameInitFromSlot reduces it to a
 * giv starting at 0x801E7536 with the counter at 1 and the bound `slti 0x7`.
 * It is s8 because playerStateUpdate reads elements 2..5 with `lb`;
 * code_8011C7F0.c, which only stores to it, had it u8.
 * fade/fadeTarget (unk0C/unk0E) and starFade/starFadeTarget (unk5C/unk5E) are two (current, target) pairs that step
 * toward each other (screenFadeIsIn tests the first pair for zero by reading
 * both halfwords as one word, the same alignment-4 widening as above); two
 * files declared each pair as a struct of its own
 * (`Fade D_801E753C`, `Fade D_801E758C`). Whether the original had a
 * two-member type inside this record is not something the ROM shows; they
 * are plain members here, which is the smaller claim. That each pair is two
 * members of something, and not a lone s16, IS shown: screenFadeUpdate
 * (code_8011C7F0.c) materialises 0x801E753C once and reaches +0 three times
 * and +2 twice through the register, which a bare scalar cannot produce
 * (18/67). That function is byte-identical with the pair as fade/fadeTarget of
 * this record. */
typedef struct GameState {
    /* 0x00 */ s8  mode;            /* game mode (gameLoop's dispatch). 8010E0D0, 8011C7F0, 8014A5C0 */
    /* 0x01 */ s8  level;           /* index into gLevels. all five */
    /* 0x02 */ s8  prevLevel;       /* the level the last exit left. 8011C7F0 */
    /* 0x03 */ s8  world;           /* levelGetWorld(level): 0 the hub, 1..6 the worlds. 8011C7F0, 80165340 */
    /* 0x04 */ s8  prevWorld;       /* the world the last exit left. 8011C7F0 (stores), 80182090 (reads it with lb) */
    /* 0x05 */ s8  worldDone[7];    /* [world] set when its boss is beaten (exit reason 3). 8011C7F0, 80165340 */
    /* 0x0C */ s16 fade;            /* the fade plane's alpha (screenFadeUpdate). 8014A5C0, 801B7B40, 8010E0D0, 8011C7F0 */
    /* 0x0E */ s16 fadeTarget;      /* what `fade` steps toward. 8014A5C0 */
    /* 0x10 */ u8  unk10;           /* 8014A5C0 */
    /* 0x11 */ s8  exitReason;      /* levelExitRequest's reason, levelTransition's switch. 8011C7F0.
                                     * SIGNED: levelTransition reads it with `lb` four times
                                     * (0x80123588, 0x801237F4, 0x80123B48, 0x801244C8) and its switch
                                     * on it sign-extends from eight bits (lbu, addiu -1, sll 24, sra 24
                                     * at 0x80123A80). It was u8 from the functions that only store
                                     * to it (levelExitRequest, levelExitObjUpdate; nmeUpdateRobot in 8019A990):
                                     * `sb` under either type */
    /* 0x12 */ s16 cameoActive;     /* set by cameoUpdateAll while a cameo runs. 801B7B40 and seven more */
    /* 0x14 */ char errorText[0x40]; /* errorScn's message: 80150110 sprintf's into it */
    /* 0x54 */ u8  exitFlags;       /* bit 0 an exit is pending, bit 1 it counts (levelExitRequest). 8011C7F0 */
    /* 0x55 */ u8  caveStep;        /* caveUpdate's step counter, `la $v1` + `lbu`/`sb 0($v1)` at 0x80125C14 */
    /* 0x56 */ s16 language;        /* 0 English, 1 French, 2 German (selLang). 801B7B40 and the front end */
    /* 0x58 */ void *exitObj;       /* 8011C7F0: levelExitObjUpdate stores the object it was called for,
                                     * `sw $s2,%lo(gGameState + 0x58)` at 0x80124A94 and 0x80124D54.
                                     * 8019A990: `sw $s3,%lo(D_801E7588)($at)` at 0x801A0684
                                     * (nmeUpdateRobot), the object platFind(3) returned */
    /* 0x5C */ s16 starFade;        /* the fade star's z (backdropDrawAll). 8014A5C0 */
    /* 0x5E */ s16 starFadeTarget;  /* what `starFade` steps toward. 8014A5C0 */
} GameState; /* 0x60 */

/* gMusicBank, the audio bank audioInit (code_801326F0.c) loads from ROM
 * and code_801779C0.c hands to sndPlaySongBank. One member, because the ROM
 * builds `la $s2, 0x80290418` and reaches 0($s2) for a store and two loads
 * (audioInit), the shape cc1 gives only to a member of an aggregate; as a
 * bare pointer that function is 16/100. Its .bss slot is 8 bytes; what the
 * other word is, nothing matched shows. */
typedef struct PtrBank {
    /* 0x00 */ void *bank;      /* 801326F0, 801779C0 */
} PtrBank;

/* The list at 0x801F9628 and its count. Compared field by field: code_8012ACC0.c
 * (Seq/CameoInst, which links, arms and runs it), code_8011C7F0.c and
 * code_8019A990.c (NodeK: frees it; reads the first node's steps) and
 * code_8011AB30.c / code_8012C5E0.c (`Cut *`: the first node's unk08).
 * A node is armed through unk08 and holds unk0C steps from +0x10.
 *
 * ONE RECORD, HEAD AND COUNT (owner ruling 2026-12-01). The count is the word
 * 0x60 behind the head in .bss, the shape of code_8011C7F0.c's LinkJ. The ROM
 * shows it is a member: cameoLink keeps the count's lw/addiu/sw behind
 * the `seq->next->prev = seq` store, which sched1 moves above it for a
 * fixed-address scalar (12/19) and not for a member of the object the node
 * store may alias (19/19). Nothing matched touches +0x14..+0x5F. */
typedef struct CameoInst {
    /* 0x00 */ s16 op;
    /* 0x02 */ s16 frame;       /* 8012ACC0, 8019A990 */
    /* 0x04 */ s16 length;       /* 8012ACC0 */
    /* 0x06 */ s16 trigger;       /* 8012ACC0 */
    /* 0x08 */ s16 done;       /* 8012ACC0, 8019A990 */
    /* 0x0A */ s16 target;       /* 8012ACC0 (cameoRunInst): who the step acts on. lh at 0x8012B0D0 */
    /* 0x0C */ union {          /* the step's operand, by opcode (cameoRunInst): */
                   struct {
                       s16 unk00;   /* lh at 0x8012B124, 0x8012B9F4 */
                       s16 unk02;   /* lh at 0x8012B098, 0x8012BB28 */
                   } s;
                   f32   f;     /* lwc1 at 0x8012B2C0, 0x8012B368 */
                   Vec3f v;     /* copied whole at 0x8012B8B4; its address taken at 0x8012B18C */
               } arg;
    /* 0x18 */ f32 speed;       /* lwc1 at 0x8012B12C, 0x8012B830 */
} CameoInst;

typedef struct Seq {
    /* 0x00 */ struct Seq *next;
    /* 0x04 */ struct Seq *prev;    /* 8012ACC0 */
    /* 0x08 */ s32 frame;           /* 8012ACC0, 8011AB30, 8012C5E0 */
    /* 0x0C */ s32 count;           /* 8012ACC0, 8011C7F0 */
    /* 0x10 */ CameoInst *insts[1];   /* unk0C of them. 8012ACC0, 8011C7F0, 8019A990 */
} Seq;

typedef struct CameoList {
    /* 0x00 */ Seq head;
    /* 0x14 */ u8  pad14[0x4C];
    /* 0x60 */ s32 count;           /* 8012ACC0, 80139D70 */
} CameoList;

/* What a front-end state handler is handed as its first argument (State's
 * funcs[], src/code_8010E0D0.c): the tick's input code -- 0/1 stick down/up,
 * 2/3 next/previous, 4 select, 5 back, 6 nothing -- as the first member of a
 * record, not as a bare `s32 *`.
 *
 * The ROM shows it at one site, slotSelUpdate (src/code_80110520.c) at
 * 0x80111CF8: `arg0->code = 6; gSlotPicking = 0; arg1->cur = gSlotAction;`
 * reads gSlotAction AHEAD of the store through arg0. sched1 lifts a fixed
 * scalar's load over a varying store only when that store is a member store
 * (true_dependence's MEM_IN_STRUCT_P exemption). Through `s32 *arg0` the
 * .sched dump has the load depending on the store, and all six orders of the
 * three statements leave it behind (1893 of 1896 words at best); through the
 * member the dependence is gone and the source order above is exact. The one
 * other spelling that reaches the ROM's order is the forbidden one, reading
 * gSlotAction into a single-use local first.
 * Nothing contradicts it: with the record every handler of the five screen
 * objects, menuNavigate and the two callers that own the word
 * (doMenu's `input`, func_801282BC's `mode`) are byte-identical
 * (make objcheck, 170 of 170 objects; recordsUpdate's two store pairs
 * included), and so are the two complete bodies held in notes/nearmiss
 * (optionsUpdate, titleUpdate).
 * Only the first word is shown: no handler reads past it. */
typedef struct MenuInput {
    /* 0x00 */ s32 code;
} MenuInput;

/* SaveSlot: one definition for 12 files (8010E0D0, 80110520, 80112830, 80118B70, 8011C7F0, 8012C5E0, 80132940, 80133E60, 80165340, 80182090, 8018B310, 801AE510). The text is src/code_8011C7F0.c's. */
typedef struct SaveSlot {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03[1];
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  unk11;
    /* 0x12 */ u8  unk12;
    /* 0x13 */ u8  unk13;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot; /* 0x1C */

/* Fog: one definition for 9 files (8010E0D0, 8011C7F0, 801425D0, 8014A5C0, 80182090, 80188F90, 8018E660, 801A6820, 801B4010). The text is src/code_8010E0D0.c's. */
typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

/* Quake: one definition for 5 files (8012C5E0, 80165340, 80197360, 8019A990, 801B7B40). The text is src/code_801B7B40.c's. */
typedef struct Quake {
    /* 0x00 */ s32 timer;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 phase;
    /* 0x0C */ f32 rate;
    /* 0x10 */ s32 flags;
} Quake;

/* SurfType: one definition for 5 files (80133E60, 80155B90, 8015C350, 80165340, 801AE510). The text is src/code_8015C350.c's. */
typedef struct SurfType {
    /* 0x00 */ f32 slip;
    /* 0x04 */ f32 bounce;
    /* 0x08 */ f32 minSpeedDiv;
    /* 0x0C */ f32 slopeDiv;
    /* 0x10 */ f32 grip;
    /* 0x14 */ f32 breakSpeed;
    /* 0x18 */ f32 unk18;
} SurfType;

/* LevelBest: one definition for 4 files (80114740, 80118B70, 8011C7F0, 8012C5E0). The text is src/code_80114740.c's. */
typedef struct LevelBest {
    /* 0x00 */ s16  score;
    /* 0x02 */ char name[4];
} LevelBest; /* 0x06 */

/* Water: one definition for 4 files (8012C5E0, 8018E660, 801A8E30, 801B4010). The text is src/code_801B4010.c's. */
typedef struct Water {
    /* 0x00 */ struct Water *prev;
    /* 0x04 */ struct Water *next;
    /* 0x08 */ Actor *actor;    /* moved with the surface (waterUpdate) */
    /* 0x0C */ Box box;         /* waterTestActor hands it to boxContainsRaised */
    /* 0x24 */ Vec3f current;     /* its current, added to what floats in it */
    /* 0x30 */ f32 level;       /* the height of the surface inside the box */
    /* 0x34 */ f32 levelTo;       /* the height it is moving to */
    /* 0x38 */ s16 id;
    /* 0x3A */ s16 unk3A;
} Water;

/* Stop: one point of a platform's path ("Path_Point", 0x18 bytes, allocated by
 * code_80182090.c's loader, which called it PathPoint). Five files; the text
 * is src/code_80179810.c's.
 * +0x10 is a word: landOpPlatPath (code_80182090.c) stores an s16 into it
 * with `sw`; platPathUpdate (code_80179810.c) passes it to sfxPlayAt's
 * s16 parameter, which cc1 narrows to `lh` of the low half (+0x12, at
 * 0x8017AA20). Both
 * objects are byte-identical so; the s16 at +0x12 they had before cannot
 * give the loader's store. */
typedef struct Stop {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ s16   wait;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ s32   unk10;
    /* 0x14 */ s16   unk14;
    /* 0x16 */ s16   arriveSfx;
} Stop;

/* What hangs off Plat+0x38, "Plat_Path" to its allocator (0x5C bytes,
 * platAddPathPoint in code_80182090.c): up to twenty stops, a countdown, the
 * direction of travel, how many stops there are, the stop being made for and
 * the one last reached, and the speed (the loader sets it: swc1 at
 * 0x80185F7C).
 * Nine views in nine files (Path in four, Anim, ObjPath, PlatPath, two bare
 * completions of the tag); they agree at every offset any of them reaches.
 * unk54 is signed: code_80179810.c adds it into a modulus; the loader's u8
 * is a store of 1.
 * CHOICE of names: `stops`, four files' (`points` in the loader, which
 * allocates them; code_8011AB30.c named the first two); `numPoints`, the
 * loader's, which counts them up to 20 (`unk55` in four files). */
typedef struct PlatPath {
    /* 0x00 */ Stop *stops[20];
    /* 0x50 */ s16   wait;          /* the countdown; nmeUpdateEvilRobot: lh at 0x801A4EF4, sh at
                                      * 0x801A4EC4; levelExitObjUpdate sets it (0x80124A58) */
    /* 0x52 */ u8    pad52[2];
    /* 0x54 */ s8    dir;
    /* 0x55 */ u8    numPoints;
    /* 0x56 */ u8    target;
    /* 0x57 */ u8    reached;
    /* 0x58 */ f32   accel;
} PlatPath; /* 0x5C */

/* Unk80150EA4Obj: one definition for 4 files (8010E0D0, 8011C7F0, 8014F400, 80150110). The text is src/code_80150110.c's. */
typedef struct {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    s32 unk30;
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    s32 unk40;
    s32 unk44;
    s32 unk48;
} Unk80150EA4Obj;

/* NmeType: one definition for 3 files (8018E660, 80191120, 8019A990). The text is src/code_80191120.c's. */
typedef struct NmeType {
    /* 0x00 */ s32 aiFlags;
    /* 0x04 */ f32 scale;
    /* 0x08 */ s32 points;
} NmeType;

/* VentNode: one definition for 3 files (8011C7F0, 8018E660, 801B7B40). The text is src/code_801B7B40.c's. */
typedef struct VentNode {
    /* 0x00 */ struct VentNode *prev;
    /* 0x04 */ struct VentNode *next;
    /* 0x08 */ s16 type;
    /* 0x0A */ s16 id;
    /* 0x0C */ u8 bulletKind;
    /* 0x0D */ u8 on;
    /* 0x0E */ u8 firing;
    /* 0x0F */ u8 numSpans;
    /* 0x10 */ u16 offTimes[6];
    /* 0x1C */ u16 onTimes[6];
    /* 0x28 */ s16 timer;
    /* 0x2A */ s16 span;
    /* 0x2C */ Vec3f dir;
    /* 0x38 */ Vec3f pos;
    /* 0x44 */ Plat *plat;
    /* 0x48 */ SfxSlot sfx;
    /* 0x64 */ Vec3f sfxPos;
} VentNode; /* 0x70 */

/* BuzzerNode: one definition for 3 files (8011C7F0, 8018E660, 801B7B40). The text is src/code_801B7B40.c's. */
typedef struct BuzzerNode {
    /* 0x00 */ struct BuzzerNode *prev;
    /* 0x04 */ struct BuzzerNode *next;
    /* 0x08 */ Vec3f p0;
    /* 0x14 */ Vec3f p1;
    /* 0x20 */ Plat *plat0;
    /* 0x24 */ Plat *plat1;
    /* 0x28 */ s16 flags;
    /* 0x2A */ s16 id;
    /* 0x2C */ u8 r;
    /* 0x2D */ u8 g;
    /* 0x2E */ u8 b;
    /* 0x2F */ u8 jitter;
    /* 0x30 */ u8 on;
    /* 0x31 */ u8 lit;
    /* 0x32 */ s16 numSpans;
    /* 0x34 */ u16 offTimes[6];
    /* 0x40 */ u16 onTimes[6];
    /* 0x4C */ s16 timer;
    /* 0x4E */ s16 span;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ f32 unk54;
    /* 0x58 */ SfxSlot sfx;
    /* 0x74 */ Vec3f mid;
} BuzzerNode; /* 0x80 */

/* AmbSnd: one definition for 3 files (801779C0, 8018E660, 801B7B40). The text is src/code_801779C0.c's. */
typedef struct AmbSnd {
    /* 0x00 */ struct AmbSnd *prev;
    /* 0x04 */ struct AmbSnd *next;
    /* 0x08 */ SfxSlot slot;
    /* 0x24 */ Vec3f offset;
    /* 0x30 */ Vec3f pos;
    /* 0x3C */ Plat *plat;
    /* 0x40 */ s16  delay;
    /* 0x42 */ s16  delayRand;
    /* 0x44 */ s16  timer;
    /* 0x46 */ s16  period;
    /* 0x48 */ s16  level;
    /* 0x4A */ s16  unk4A;
} AmbSnd; /* 0x4C */

/* One line of a hint's text and what follows it (0 another line, 1 a new
 * page, 2 the end). The hints are three tables of these, one per language,
 * defined in code_801EAB30.c (D_801EB538, D_801EBB30, D_801EC130);
 * tipListInit (code_801B7B40.c) picks one into gTipLines.
 * Both files called it Cue, which is code_801779C0.c's name for a different
 * record (a music cue, 0x10 bytes); this one is named after the hint-giver
 * it is read for. */
typedef struct TipLine {
    /* 0x00 */ u8 *text;
    /* 0x04 */ s32 end;            /* lw at 0x801B821C (tipPanelUpdate) */
} TipLine; /* 0x08 */

/* A hint-giver, "tip" to its allocator (jalloc(sizeof(Tip), 1, "tip")
 * in code_80182090.c), a node of the registry at 0x802AA918 (TipList): a
 * position, the plane under it and its height above that plane
 * (code_80182090.c fills both from findFloor, whose out-parameter +0x24
 * is; code_801A6820.c draws its shadow from them), and the sprite it is
 * drawn as at +0x78.
 * Four views in four files: Tip in three, Decal in code_80182090.c (+0x24 as
 * a Vec3f there, which `&dc->unk24` passed as the plane ** contradicts), and
 * code_8011C7F0.c walked the list through a bare link. code_801B7B40.c had the
 * sprite flattened (unk80, unk84, unk90, unk92, unk98: its unk08, unk0C,
 * unk18, unk1A, unk20).
 * It is not a AmbSnd, which the carve of code_801B7B40.c had borrowed for it:
 * +0x4A is not an id here.
 * CHOICE of link names: code_801B7B40.c's and code_801A6820.c's, as BuzzerNode's;
 * the other two called +0 `next`. */
typedef struct Tip {
    /* 0x00 */ struct Tip *prev;
    /* 0x04 */ struct Tip *next;
    /* 0x08 */ Vec3f pos;
    /* 0x14 */ u8    state;
    /* 0x15 */ u8    heard;
    /* 0x16 */ s16   timer;
    /* 0x18 */ s16   hint;
    /* 0x1A */ u8    pad1A[6];
    /* 0x20 */ f32   height;
    /* 0x24 */ struct ObjPlane *plane;
    /* 0x28 */ u8    pad28[4];
    /* 0x2C */ u8    unk2C;          /* the shadow's opacity: lbu at 0x801A84D8 */
    /* 0x2D */ u8    unk2D;
    /* 0x2E */ u8    pad2E[0x4A];
    /* 0x78 */ Spr   spr;
    /* 0xB0 */ s16   unkB0;
    /* 0xB2 */ u8    padB2[6];
} Tip; /* 0xB8 */

/* Rgb: one definition for 3 files (8011C7F0, 8014A5C0, 801A8E30). The text is src/code_801A8E30.c's. */
typedef struct Rgb {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ u8 r2;
    /* 0x05 */ u8 g2;
    /* 0x06 */ u8 b2;
    /* 0x07 */ u8 pad07;
} Rgb; /* 0x08 */

/* Unk801F1B24: one definition for 3 files (8010E0D0, 80117020, 8011C7F0). The text is src/code_8010E0D0.c's. */
typedef struct Unk801F1B24 {
    /* 0x00 */ void *unk00;
    /* 0x04 */ u8    pad04[0xC];
} Unk801F1B24; /* 0x10 */

/* Difficulty: one definition for 2 files (8011C7F0, 8018B310). The text is src/code_8018B310.c's. */
typedef struct Difficulty {
    /* 0x00 */ u8  lives;
    /* 0x01 */ u8  garibsPerLife;
    /* 0x02 */ s16 scorePerLife;
} Difficulty; /* 0x04 */

/* DmaWord: one definition for 2 files (8014F400, 80150110). The text is src/code_80150110.c's. */
typedef union { u32 v; u64 align; } DmaWord;

/* HiScore: one definition for 2 files (80114740, 8011C7F0). The text is src/code_80114740.c's. */
typedef struct HiScore {
    /* 0x00 */ s32  score;
    /* 0x04 */ char name[4];
} HiScore; /* 0x08 */

/* MtxStack: one definition for 2 files (801425D0, 80147000). The text is src/code_80147000.c's. */
typedef struct {
    /* 0x000 */ MtxF stack[20];
    /* 0x500 */ s16 top;
    /* 0x502 */ u8 pad502[2];
    /* 0x504 */ MtxF cur;
} MtxStack; /* 0x544 */

/* Obj_8014FE88: one definition for 2 files (8014F400, 80150110). The text is src/code_8014F400.c's. */
typedef struct {
    /* 0x00 */ s32  id;
    /* 0x04 */ u8   palFirst;
    /* 0x05 */ u8   palLast;
    /* 0x06 */ u8   unk6[2];
    /* 0x08 */ s16  palSpeed;
    /* 0x0A */ s16  palPhase;
    /* 0x0C */ u8   unkC[0x14];
    /* 0x20 */ u16 *palette;
} Obj_8014FE88;

/* CheatNote: one definition for 2 files (8019A990, 801BB710). The text is src/code_8019A990.c's. */
typedef struct CheatNote {
    /* 0x00 */ s16 sfx;
    /* 0x02 */ s16 pan;
} CheatNote;

/* The 0x18-byte record func_801C6270 (still assembly) fills in, two of
 * which an Backdrop holds at +0x18 and +0x30. Its 0x14-byte payload is written
 * by that callee (sw 0x0, sw 0x4, sh 0x8/0xA/0xC, sb 0xE/0xF, sh
 * 0x10/0x12); code_8014A5C0.c only passes its address. Not a model node's
 * sprite entry (MdlSpr), which code_80191120.c had called Prim: the byte
 * stores at +0x0E/+0x0F are not that record's s16. */
typedef struct Prim {
    /* 0x00 */ u8    pad00[0x18];
} Prim; /* 0x18 */

/* A screen primitive, 0x70 bytes: two links, a parent it may be placed
 * relative to, a position, two Prim records and a picture (a backdrop
 * layer, to code_8010E0D0.c and code_80182090.c).
 * code_8014A5C0.c owns its list (ListC, 0x8028F350) and draws it; six files
 * had a copy of that file's layout, which is the text. code_8011C7F0.c and
 * code_8018E660.c had +0x48 as their `Asset`, which agrees with Texture on
 * everything they reach through it (+0x0E, u16; the picture texFind
 * binds). The loader (code_80182090.c) had s16 at +0x5C and +0x5E: it only
 * hands their addresses to landRead, a two-byte reader; code_8014A5C0.c
 * reads +0x5D and +0x5F as bytes. */
typedef struct Backdrop {
    /* 0x00 */ struct Backdrop *next;
    /* 0x04 */ struct Backdrop *prev;
    /* 0x08 */ struct Backdrop *unk08; /* parent, when this node is placed relative
                                    * to another */
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8  pad14[4];
    /* 0x18 */ Prim unk18;
    /* 0x30 */ Prim unk30;
    /* 0x48 */ Texture *tex;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 unk50; /* a whole word: backdropPlaceAll reads it with lwc1 for
                           * cvt.s.w and writes it with sw. backdropDraw wants
                           * only its low halfword and spells that (u16)unk50,
                           * which gcc narrows to the big-endian lhu at +2 --
                           * the same idiom it already uses for (u16)unk4C. */
    /* 0x54 */ s32 depth;
    /* 0x58 */ s16 unk58;
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ u8  unk5C;
    /* 0x5D */ u8  unk5D;
    /* 0x5E */ u8  unk5E;
    /* 0x5F */ u8  unk5F;
    /* 0x60 */ s16 unk60;
    /* 0x62 */ s16 unk62;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ s32 unk68;
    /* 0x6C */ u8  unk6C;
    /* 0x6D */ u8  unk6D;
    /* 0x6E */ u8  unk6E;
    /* 0x6F */ u8  alpha;
} Backdrop; /* 0x70 */

/* The list of Backdrop at 0x8028F350, its count at head + 0x70 (a member: see
 * code_8014A5C0.c's header comment). Five files had it; code_8018B310.c's
 * ListC was another list (NodeCList there).
 * CHOICE: `sentinel`, as the other lists (the files said `head`). */
typedef struct ListC {
    /* 0x00 */ Backdrop sentinel;
    /* 0x70 */ s32  count;
} ListC; /* 0x74 */

/* RGBA: one definition for 2 files (8014F400, 80150110). The text is src/code_80150110.c's. */
typedef struct { u8 r, g, b, a; } RGBA;

/* S1: one definition for 2 files (8014F400, 80150110). The text is src/code_80150110.c's. */
typedef struct S1 {
    s16 unk00;
    s16 unk02;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 *unk20;
} S1;

/* S3: one definition for 2 files (8014F400, 80150110). The text is src/code_80150110.c's. */
typedef struct S3 {
    s8  pad00[0x1C];
    s32 unk1C;
    s32 unk20;
} S3;

/* Song: one definition for 2 files (801779C0, 801B4010). The text is src/code_801779C0.c's. */
typedef struct Song {
    /* 0x00 */ u8 *data;
    /* 0x04 */ s32 handle;
} Song;

/* Unk80151EC0: one definition for 2 files (8014F400, 80150110). The text is src/code_80150110.c's. */
typedef struct {
    s16 unk00;
    s16 nVerts;
    Vec3f *verts;
} Unk80151EC0;

/* Unk80152220: one definition for 2 files (8014F400, 80150110). The text is src/code_80150110.c's. */
typedef struct Unk80152220 {
    s32 unk00;
    s8 pad04[0x30];
    struct Unk80152220 *child;
    struct Unk80152220 *next;
} Unk80152220;

/* CreditLine: one definition for 2 files (80114740, 8012C5E0). The text is src/code_80114740.c's. */
typedef struct CreditLine {
    /* 0x00 */ u8 *name;
    /* 0x04 */ u8 *heading;
} CreditLine;

/* TexBank: one definition for 2 files (8014F400, 80150110). The text is src/code_8014F400.c's. */
typedef struct {
    /* 0x0 */ u8 *first;   /* texFind uses this member as a pointer */
    /* 0x4 */ s32 data;
    /* 0x8 */ s32 count;
} TexBank;

/* Unk8028F7DC: one definition for 2 files (8010E0D0, 8011C7F0). The text is src/code_8010E0D0.c's. */
typedef struct Unk8028F7DC {
    /* 0x00 */ void *unk00;
    /* 0x04 */ u8    pad04[8];
} Unk8028F7DC; /* 0xC */

/* One triangle of a mesh: three vertex indices (6 bytes). Five files: three
 * had it as `s16 v[3]`, code_8014F400.c and code_80150110.c as three named
 * s16 (which their EMIT macros name through an argument, now `v[0]`..`v[2]`;
 * byte-identical). A struct and not a flat s16 array: in code_801425D0.c's
 * deform loop the outer giv advances by 6 bytes, and the struct is what
 * orders the two halves of the element address as the ROM has them; and in
 * code_80179810.c's platBuildPlanes an array-of-arrays row expands the row-base
 * load ahead of the column shift where the ROM has the shift first (147/152
 * with `s16 (*)[3]`). */
typedef struct Tri {
    /* 0x00 */ s16 v[3];
} Tri; /* 0x6 */

/* Uv: one definition for 2 files (8014F400, 80150110). The text is src/code_80150110.c's. */
/* A struct and not a flat u16 array: code_801425D0.c's meshScrollUv walks
 * the table (its `wave` pairs, MdlMesh.unk10) with a single giv whose two
 * accesses differ only by the +2 displacement, which is what the struct
 * spelling gives (that file had it as Wave { u16 a, b; }). */
typedef struct { u16 u, v; } Uv;

/* A model node's mesh (node +0x14): the triangle count, a second count, the
 * vertices, the triangles, a colour per vertex, a texture coordinate per
 * triangle corner and a saved copy of them (code_80150110.c copies count * 12
 * bytes from one to the other; code_801425D0.c animates the first from the
 * second, its `wave` and `base`), a second colour set (func_80153588 draws
 * with it where meshDraw uses +0x0C) and a picture per triangle (+0x20:
 * code_80150110.c binds each with texFind, code_8011C7F0.c stores
 * pictures into it).
 * Views: Mesh (code_801425D0.c, code_8015C350.c, code_801B4010.c), MeshC
 * (code_8012C5E0.c, code_80155B90.c, code_80179810.c), GfxC (structs.h,
 * four files), MeshInfo (code_80182090.c), Model and Model_80153588
 * (code_8014F400.c, code_80150110.c, which also relocate it through an
 * all-s32 view, S1, not merged here). Two files write the colours a byte at
 * a time through a u8 or s8 pointer, stepping 4. */
typedef struct MdlMesh {
    /* 0x00 */ s16    count;
    /* 0x02 */ s16    numVerts;
    /* 0x04 */ Vec3f *verts;
    /* 0x08 */ Tri   *tris;
    /* 0x0C */ RGBA  *unk0C;
    /* 0x10 */ Uv    *uvs;
    /* 0x14 */ Uv    *uvsSaved;
    /* 0x18 */ RGBA  *colours2;
    /* 0x1C */ u8     pad1C[4];
    /* 0x20 */ Texture  **textures;
} MdlMesh; /* 0x24 shown */

/* A node of a model's tree, 0x40 bytes (code_80191120.c allocates and
 * copies 0x40 for one, "UniqAct"): a name of at most nine bytes, an alpha,
 * the key counts and key tracks of its animation (scale, position,
 * rotation), its mesh, its own display list, its sprite entries, flags, its
 * first child and next sibling, and a collision sphere that rides it.
 * Fourteen views in thirteen files under nine names: Mdl (code_801425D0.c,
 * whose names these are; code_80165340.c; code_801B4010.c), Mesh
 * (code_80182090.c), MeshB (three files), GfxB (structs.h, four files),
 * SceneObj (two files), PathNode (code_80180A80.c), MeshNode
 * (code_80191120.c). code_8014F400.c's and code_80150110.c's Obj is the same
 * node as the relocation code sees it (all s32) and is not merged here.
 * The name is nine bytes: code_801425D0.c reads the alpha at +0x0D and the
 * key counts from +0x0E (two files had a 0x10-byte name, used only as a
 * string).
 * The flags word is tested both as a full word (& 0x82) and as its halves
 * (& 8, & 0x80, |= 0x20): the ROM uses lw for one and lhu for the others,
 * which is what the union spells (code_801425D0.c). */
typedef struct MdlNode {
    /* 0x00 */ s32      unk00;       /* the frame meshAnimateAll last deformed it on */
    /* 0x04 */ char     name[9];
    /* 0x0D */ u8       alpha;       /* alpha */
    /* 0x0E */ s16      nScale;      /* key counts of the three tracks */
    /* 0x10 */ s16      nPos;
    /* 0x12 */ s16      nRot;
    /* 0x14 */ MdlMesh *mesh;
    /* 0x18 */ Gfx     *dl;       /* the node's own display list, if it has one */
    /* 0x1C */ MdlKey  *scale;
    /* 0x20 */ MdlKey  *pos;
    /* 0x24 */ MdlKey  *rot;
    /* 0x28 */ s32      nSub;
    /* 0x2C */ MdlSpr  *sub;
    /* 0x30 */ union { u32 w; struct { u16 h30; u16 h32; } h; } flags;
    /* 0x34 */ struct MdlNode *child;  /* first child */
    /* 0x38 */ struct MdlNode *next;  /* next sibling */
    /* 0x3C */ struct Hit *hit;      /* a point that rides the node; unk20/unk21 platform
                                        * numbers platFind looks up */
} MdlNode; /* 0x40 */

/* An actor's model (Actor.model): its node tree at +0x0C and its own
 * animation record at +0x18. 17 files completed the tag, under eight names
 * (GfxA, Skel, MeshA, Holder, UnkC8, ActSkel and three bare); all agree.
 * +0x18 is an ActAnim * by code_80133900.c, which plays it; code_801425D0.c
 * only tests it against zero. objFind loads one; actorThrowPieces hands
 * one to each particle it throws; nmeUpdateHubChicken (code_8019A990.c) hands
 * +0x0C to mdlFindNode to look a bone up by name. Only what the code
 * reaches is shown. */
typedef struct ActSkel {
    /* 0x00 */ u8       pad00[0xC];
    /* 0x0C */ MdlNode *root;
    /* 0x10 */ u8       pad10[8];
    /* 0x18 */ ActAnim *anim;       /* the model's own animation record */
} ActSkel; /* 0x1C shown */

/* An actor's collision state (Actor.col), 0x18C bytes: jalloc(0x18C,
 * 1, ...) in code_801425D0.c. The planes it touches, a point per plane, a
 * counter per plane, its eight collision spheres (Hit), the platforms it is
 * on or against, and four bytes, the last a count. 25 files completed the
 * tag under seven names (Col, Ctl, CamTarget, UnkD8, Spawn, ActCol, bare);
 * every member any of them reaches is here at its offset. Several had the
 * first sphere's or the second's members flattened (+0x70, +0x74, +0x7A,
 * +0x7C, +0x94, +0x9E: unk058[0].unk18/.unk1C/.flags,
 * unk058[1].unk00/.unk18/.flags).
 * Allocated per actor as "ActCol%d" (code_8019A990.c's note). +0x178 are the
 * objects the actor stands on or touches: platDestroy clears whichever of
 * them names a dying platform. shadowsProbe indexes the spheres 1-based
 * (0x34 + i * 0x24 off the record); bulletFire indexes them with a
 * variable (0x801A9354).
 * Word-aligned, and that is the ROM's: nmeUpdateDennis and nmeUpdateMike
 * (code_80197360.c) test unk188 == 1 && unk189 == 0 as one masked word
 * compare (lw 0x188 / and 0xFFFF0000 / == 0x01000000), which fold makes only
 * in a mode the struct's alignment allows. */
typedef struct ActCol {
    /* 0x000 */ struct ObjPlane *planes[4];
    /* 0x010 */ Vec3f  unk010[4];
    /* 0x040 */ u8     unk040[4];
    /* 0x044 */ s32    unk044[4];
    /* 0x054 */ u8     unk054[4];
    /* 0x058 */ Hit    spheres[8];
    /* 0x178 */ Plat  *plats[4];
    /* 0x188 */ u8     unk188;
    /* 0x189 */ u8     unk189;
    /* 0x18A */ u8     unk18A;
    /* 0x18B */ u8     unk18B;
} ActCol; /* 0x18C */

/* Ribbon: code_80188F90.c's. One slot of the 50-entry request table at
 * 0x802989D0; here because include/variables.h declares that table (the
 * .bss rule: the defining file's globals all or none). */
typedef struct Ribbon {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f dir;
    /* 0x18 */ u8 r;
    /* 0x19 */ u8 g;
    /* 0x1A */ u8 b;
    /* 0x1B */ u8 segs;
    /* 0x1C */ s16 life;
    /* 0x1E */ s16 flags;
    /* 0x20 */ f32 jitter;
    /* 0x24 */ f32 width;
} Ribbon;

/* Chain: code_80179810.c's, and code_80182090.c's rope records (it was
 * that file's PlatRec, the same four members). Ten runs of objects with consecutive ids whose rotations are coupled
 * (platChainsUpdate); a zero stiffness ends the table.  The table stops on the
 * byte gPlatList starts.  code_80182090.c fills one per rope
 * (opcode 0x8D: the ids of its first and last plank, the float the script
 * gives it) and clears ten. */
typedef struct Chain {
    /* 0x00 */ s32 first;
    /* 0x04 */ s32 last;
    /* 0x08 */ f32 stiffness;
    /* 0x0C */ s32 unk0C;
} Chain; /* 0x10 */

/* Cam: the title-screen camera at 0x802978E8 (code_80180A80.c defines it): a
 * position and a second vector. code_80180A80.c (debugControls) and
 * code_80197360.c step and clamp the second one's x, y and z as a vector
 * (they named it D_802978F4); code_8011C7F0.c sets its three components to
 * 50. It was code_8011C7F0.c's Cam with three f32 at +0xC; the same bytes. */
typedef struct Cam {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ Vec3f unk0C;
} Cam; /* 0x18 */

/* Weather: one definition for 2 files (8012ACC0, 801B7B40). The text is src/code_801B7B40.c's. */
typedef struct Weather {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u8 unk0C;
    /* 0x0D */ u8 unk0D;
    /* 0x0E */ u8 unk0E;
    /* 0x0F */ u8 unk0F;
    /* 0x10 */ s8 unk10;
    /* 0x11 */ s8 unk11;
    /* 0x12 */ u8 unk12;
} Weather;

/* Blur: one definition for 2 files (80182090, 80179810). The text is src/code_80182090.c's. */
typedef struct Blur {
    /* 0x000 */ u8  unk000[0x577];
    /* 0x577 */ u8  unk577;
    /* 0x578 */ f32 unk578;
    /* 0x57C */ u8  unk57C[4];
} Blur;

/* The object banks, five records at 0x8028F828 (gObjBanks[5]). Each is a
 * bank objBankLoad loads into one allocation ("ObjBank"), whose start is a
 * zero-terminated table of (key, object) pairs; objFind looks an
 * object up by key. The records start at 0x8028F828, not 0x8028F82C:
 * objFind (unoptimized) loads +0x00 of each 16-byte record. Two
 * files had the table as Bank at 0x8028F828, four as Unk8028F82C four bytes
 * in; both spellings are byte-identical. */
typedef struct ObjBankEntry {
    /* 0x00 */ s32      id;      /* the key */
    /* 0x04 */ ActSkel *obj;
} ObjBankEntry;

typedef struct ObjBank {
    /* 0x00 */ s32           unk00;
    /* 0x04 */ s32           data; /* the allocation, 0 when the slot is free */
    /* 0x08 */ s32           count; /* the number of objects */
    /* 0x0C */ ObjBankEntry *entries; /* the table at the start of the allocation */
} ObjBank;

/* The per-kind bullet record, 0xC0 bytes, at 0x801F0330: bulletNew
 * indexes it from that base (sll 1 / addu / sll 6, addiu %lo(gBulletKinds)) and
 * reads members up to +0xB0, and code_801425D0.c's loadCommonModels walks the
 * same thirty records from the same base, loading the model named at +0x00
 * into +0x10 while the s16 at +0x14 is 0.  bulletFree reads that s16 as the bullet's sprite
 * count, and bulletMissileUpdate and bulletBubble1Update the f32 at +0x88.
 * bulletFire reads the two tables of four vectors (stride 0xC from +0x28
 * and +0x58, 0x801A91D8..E0), how many of them count (lbu +0x92) and a
 * second flag word at +0xB4. */
/* One of a kind's sprites: what it animates from and its colour. */
typedef struct KindSpr {
    /* 0x00 */ WidgetDesc *desc;
    /* 0x04 */ u8 r;
    /* 0x05 */ u8 g;
    /* 0x06 */ u8 b;
    /* 0x07 */ u8 pad07;
} KindSpr; /* 0x08 */

typedef struct BulletKind {
    /* 0x00 */ u8  modelName[0x10];
    /* 0x10 */ struct ActSkel *model;
    /* 0x14 */ s16 count;
    /* 0x16 */ u8  pad16[2];
    /* 0x18 */ KindSpr spr[2];
    /* 0x28 */ Vec3f vel[4];
    /* 0x58 */ Vec3f offset[4];
    /* 0x88 */ f32 accel;
    /* 0x8C */ f32 turnRate;
    /* 0x90 */ u8  trailPtcl;
    /* 0x91 */ u8  endPtcl;
    /* 0x92 */ u8  shots;
    /* 0x93 */ u8  pad93;
    /* 0x94 */ f32 unk94;
    /* 0x98 */ f32 unk98;      /* 10.0 or 6.0 in five records of the table, 0 in the
                                * rest; no instruction in the ROM reads it */
    /* 0x9C */ u16 life;
    /* 0x9E */ s16 minHitAge;
    /* 0xA0 */ u8  homing;
    /* 0xA1 */ u8  padA1[3];
    /* 0xA4 */ u32 flags;
    /* 0xA8 */ f32 unkA8;
    /* 0xAC */ f32 unkAC;
    /* 0xB0 */ f32 radius;
    /* 0xB4 */ u32 fireFlags;
    /* 0xB8 */ void (*onEnd)(Actor *);
    /* 0xBC */ s32 (*onUpdate)(Bullet *);
} BulletKind;

/* The block whose base address bulletSnowballEnd keeps in one register.  Its
 * extent, 0x80290300..0x802903B3, is established in src/code_801AE510.c:
 * bulletSnowballEnd reaches +0xC and +0x30 off 0x80290300 and func_801B13CC
 * reaches the same two addresses as -0xA4 and -0x80 off 0x802903B0.  +0xC is
 * a Vec3f: bulletCannonEnd hands it to vec3DistSq. Two files had it
 * (code_801A8E30.c, code_801AE510.c); the second also names +0xA4 and +0xAC,
 * and is where struct Mode is completed. */
typedef struct Blk {
    /* 0x000 */ u32 flags;
    /* 0x004 */ u8 unk004[8];
    /* 0x00C */ Vec3f unk00C;
    /* 0x018 */ u8 unk018[0x18];
    /* 0x030 */ u8 unk030[0x18];
    /* 0x048 */ f32 unk048;
    /* 0x04C */ u8 unk04C[4];
    /* 0x050 */ f32 unk050;
    /* 0x054 */ f32 unk054;
    /* 0x058 */ u8 unk058[0x4C];
    /* 0x0A4 */ ActShad *unk0A4;
    /* 0x0A8 */ u8 unk0A8[4];
    /* 0x0AC */ struct Mode *unk0AC;
    /* 0x0B0 */ u8 *unk0B0;
} Blk;

/* VentList: one definition for 3 files (8011C7F0, 8018E660, 801B7B40). The text is src/code_801B7B40.c's. */
typedef struct VentList {
    /* 0x00 */ VentNode sentinel;
    /* 0x70 */ s32 count;
} VentList;

/* BuzzerList: one definition for 3 files (8011C7F0, 8018E660, 801B7B40). The text is src/code_801B7B40.c's. */
typedef struct BuzzerList {
    /* 0x00 */ BuzzerNode sentinel;
    /* 0x80 */ s32 count;
} BuzzerList;

/* ListJ: one definition for 2 files (801A8E30, 801B4010). The text is src/code_801B4010.c's. */
typedef struct ListJ {
    /* 0x00 */ Water sentinel;
    /* 0x3C */ s32 count;
} ListJ;

/* AmbSndList: one definition for 2 files (801779C0, 8018E660). The text is src/code_801779C0.c's. */
typedef struct AmbSndList {
    /* 0x00 */ AmbSnd sentinel;
    /* 0x4C */ s32   count;
} AmbSndList;

/* A garib, the collectible: jalloc(0xB0, 1, "Garib") in
 * code_80182090.c's loader. A node of its group's inner list, its fall
 * speed, a sprite (+0x18; so +0x20 is its picture and +0x24 its world
 * position, which two views named directly), the plane under it and a
 * squared distance from the camera (+0xA8, swc1 at 0x8018B744).
 * Ten views in nine files: Garib (three), Node2 (two), NodeCSub, INode,
 * GrpNode, CNode, SubG. The inner list's functions are code_8018B310.c's
 * (garibGpAdd, garibRingInit, garibGpAddGarib). */
typedef struct Garib {
    /* 0x00 */ struct Garib *prev;
    /* 0x04 */ struct Garib *next;
    /* 0x08 */ f32   fallSpeed;          /* fall speed: lwc1/swc1 0x8 throughout garibsUpdate */
    /* 0x0C */ u8    unk0C;
    /* 0x0D */ s8    state;          /* stored from u8, re-read with lb */
    /* 0x0E */ u8    kind;          /* lbu at 0x801BBEC0 */
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ f32   size;
    /* 0x14 */ f32   sizeTarget;
    /* 0x18 */ Spr   spr;          /* passed to sprAnimStart/AC1C */
    /* 0x50 */ f32   height;
    /* 0x54 */ struct ObjPlane *plane;
    /* 0x58 */ u8    pad58[4];
    /* 0x5C */ u8    unk5C;
    /* 0x5D */ u8    unk5D;
    /* 0x5E */ u8    pad5E[0x4A];
    /* 0xA8 */ f32   camDistSq;
    /* 0xAC */ u8    padAC[4];
} Garib; /* 0xB0 */

/* A group of garibs: jalloc(0xD8, 1, "GaribGp%d") in the level
 * loader, (0xD8, 1, "GaribGroup") for the one an enemy leaves behind
 * (code_80191120.c's nmeKill). Its garibs, a list whose sentinel is a
 * Garib at +0x08 (so &g->list.sentinel is a usable node) with the count
 * behind it at +0xB8, a centre and a radius. A node of the group list at
 * 0x802993A0 (GaribList). Nine views in eight files: GaribGp (two), Group
 * (three), ONode, NodeC, NodeG, CGroup, GaribGroup; code_8018B310.c's list
 * functions had the inner list as a type of its own (Owner, ListD, NodeD:
 * garibGpAddGarib needs &o->list in a register before its test), which is
 * GaribRing; the others spelled it flat (unk08, unk0C, unkB8). */
typedef struct GaribRing {
    /* 0x00 */ Garib sentinel;       /* .prev the last garib, .next the first */
    /* 0xB0 */ s32   count;
} GaribRing;

typedef struct GaribGp {
    /* 0x00 */ struct GaribGp *prev;
    /* 0x04 */ struct GaribGp *next;
    /* 0x08 */ GaribRing list;
    /* 0xBC */ u8    padBC[4];
    /* 0xC0 */ Vec3f centre;          /* centre */
    /* 0xCC */ f32   radius;          /* radius */
    /* 0xD0 */ u8    held;
    /* 0xD1 */ u8    unkD1;
    /* 0xD2 */ s16   id;
    /* 0xD4 */ u8    padD4[4];
} GaribGp; /* 0xD8 */

/* The garib groups' list at 0x802993A0, the count behind the sentinel. */
typedef struct GaribList {
    /* 0x00 */ GaribGp sentinel;
    /* 0xD8 */ s32      count;
} GaribList;

/* A pickup, "Collect" to its allocator (jalloc(0x100, 1, "Collect"),
 * code_8018B310.c, which owns the registry at 0x80299290, CollectList): a
 * respawn timer and an actor at +0x14. Four views: code_8018B310.c's (the
 * text), code_8018E660.c's Pickup, code_80182090.c's Shadow (which had the
 * actor flattened: its +0x48 is act.unk34, and its +0xE0, a "PolyInfo *"
 * whose +0x00 and +0x04 it hands to findFloor as the height and the
 * plane **, is act.unkCC, the ActShad that has exactly those), and
 * code_8011C7F0.c's bare link. The count is a member: the ROM reaches the
 * sentinel by subtracting from the count's address (-0x100 at 0x8018B33C). */
typedef struct Collect {
    /* 0x000 */ struct Collect *prev;
    /* 0x004 */ struct Collect *next;
    /* 0x008 */ f32 radiusSq;
    /* 0x00C */ u8  kind;          /* index into gPowerUpModels */
    /* 0x00D */ u8  active;
    /* 0x00E */ s16 time;
    /* 0x010 */ s16 timer;          /* collect/respawn timer, collectsUpdate */
    /* 0x012 */ s16 respawn;
    /* 0x014 */ Actor act;          /* actorFree is its destructor */
    /* 0x0F8 */ f32 size;
    /* 0x0FC */ s16 unkFC;
    /* 0x0FE */ s16 tag;          /* code_8018E660.c */
} Collect; /* 0x100: the jalloc size, collectNew */

typedef struct CollectList {
    /* 0x000 */ Collect sentinel;
    /* 0x100 */ s32 count;
} CollectList;

/* A spike: jalloc(0xC, 1, "spike") in code_80182090.c's loader
 * (opcode 0x82), which hands it the platform it makes dangerous, and a node
 * of code_8018E380.c's registry at 0x80299488 (SpikeList). Three views:
 * code_8018E380.c's NodeE (the text), code_80182090.c's Unk82, and
 * code_8011C7F0.c's bare link at 0x8029948C. */
typedef struct Spike {
    /* 0x00 */ struct Spike *prev;
    /* 0x04 */ struct Spike *next;
    /* 0x08 */ Plat *plat;
} Spike; /* 0xC */

/* The spikes' registry. The count comes FIRST, ahead of the sentinel, which
 * is why spikeListInit reaches the sentinel with "+4" where the other
 * registries use a negative offset off the count's own address. */
typedef struct SpikeList {
    /* 0x00 */ s32   count;
    /* 0x04 */ Spike sentinel;
} SpikeList;

/* ---- puzzles (code_8018E660.c's registry at 0x802994B0) ------------------ */

/* Generic list links. code_8018E660.c's four link functions take the list as
 * a parameter rather than naming a global, so the same pair serves two
 * different owning types (CondList, its count at +0x10; ActionList, at
 * +0x28); a list's own first two words are its sentinel's links, and the
 * nodes are walked through casts to their own types, as that file does. */
typedef struct DLink {
    /* 0x00 */ struct DLink *prev;
    /* 0x04 */ struct DLink *next;
} DLink;

/* One condition of a puzzle, "Condition" (0x10) to the loader: the kind of
 * test, what it is about (a platform id, a variable, a group, a power-up),
 * the value expected, and for the volume kinds a shape at +0x0C ("CamCond",
 * 0x24; code_80182090.c completes the tag, code_8018E660.c reads it as a box
 * or a cylinder). conditionTest evaluates one. Views: Cond (code_80182090.c,
 * code_8018E660.c), SubB (code_8011C7F0.c). */
typedef struct Condition {
    /* 0x00 */ DLink links;
    /* 0x08 */ u8    kind;
    /* 0x09 */ u8    subject;
    /* 0x0A */ s16   value;
    /* 0x0C */ struct CamCond *volume;
} Condition; /* 0x10 */

/* What an action carries, "CamAction" (0x18): a position or a single value
 * in its first word (kind 40's is a picture's key) and a fourth float. +0x0C
 * is an f32: code_8018E660.c tests it < 0 and negates it into a float; the
 * loader, which had s32, only memcpy's to its address. */
typedef struct CamAction {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ f32   unk0C;
    /* 0x10 */ u8    pad10[8];
} CamAction; /* 0x18 */

/* One action of a puzzle, "Action" (0x28): a countdown at +0x08, reloaded
 * from +0x0A (plus a random 0..5 step when flag 0x200 is set) and fired
 * through actionDo when it reaches zero; -1 is idle. The twelve bytes at
 * +0x14 are read both ways by actionDo -- as up to six halfwords (lh at
 * 0x8018ECB0..0x8018ECD4, lhu at 0x8018EC08) and as a vector (copied whole at
 * 0x8018F114, lwc1 at 0x8018FDC4) -- and the loader fills them either way by
 * kind, so they are a union. Views: NodeG (code_8018E660.c, the text),
 * Action (code_80182090.c), SubA (code_8011C7F0.c). */
typedef struct Action {
    /* 0x00 */ DLink links;
    /* 0x08 */ s16   timer;
    /* 0x0A */ s16   delay;
    /* 0x0C */ s16   kind;
    /* 0x0E */ s16   target;
    /* 0x10 */ f32   value;
    /* 0x14 */ union {
        Vec3f vec;
        s16   w[6];
    } args;
    /* 0x20 */ s32   flags;
    /* 0x24 */ CamAction *cam;
} Action; /* 0x28 */

typedef struct CondList {
    /* 0x00 */ DLink sentinel;
    /* 0x08 */ u8    unk08[8];
    /* 0x10 */ s32   count;
    /* 0x14 */ s16   needed;
    /* 0x16 */ s16   repeats;
} CondList; /* 0x18 */

typedef struct ActionList {
    /* 0x00 */ DLink sentinel;
    /* 0x08 */ u8    unk08[0x20];
    /* 0x28 */ s32   count;
    /* 0x2C */ s32   running;
} ActionList; /* 0x30 */

/* A puzzle, "Puzzle" (0x50, puzzleNew): its conditions and its actions.
 * Views: NodeH (code_8018E660.c, code_8011C7F0.c), Puzzle
 * (code_80182090.c). */
typedef struct Puzzle {
    /* 0x00 */ struct Puzzle *prev;
    /* 0x04 */ struct Puzzle *next;
    /* 0x08 */ CondList   conds;
    /* 0x20 */ ActionList actions;
} Puzzle; /* 0x50 */

/* The puzzles' registry at 0x802994B0, count behind the sentinel (and the
 * 100-entry table puzzleListInit clears alongside it). */
typedef struct PuzzleList {
    /* 0x00 */ Puzzle sentinel;
    /* 0x50 */ s32    count;
} PuzzleList;

/* A light, "Light" to its allocator (jalloc(0x58, 1, "Light") in
 * code_80165340.c and code_80182090.c), a node of code_80188F90.c's two
 * light registries (0x802991A8 and 0x802988C8). Named LightNode because the
 * SDK's lighting type is Light, which code_80188F90.c also uses. Seven views:
 * code_80188F90.c's Node (the text), code_8010E0D0.c's and code_8011C7F0.c's
 * Node, code_80165340.c's and code_80182090.c's Light, code_801B4010.c's
 * and code_8011C7F0.c's NodeU. Two of those call it a scrolling texture: it
 * also carries a uv offset, its per-frame step at +0x44 and its resting value
 * at +0x4C. */
typedef struct LightNode {
    /* 0x00 */ struct LightNode *next;
    /* 0x04 */ struct LightNode *prev;
    /* 0x08 */ u8 id;
    /* 0x09 */ u8 unk09;
    /* 0x0A */ s16 life;
    /* 0x0C */ Vec3f dir;
    /* 0x18 */ f32 spinX;
    /* 0x1C */ f32 spinY;
    /* 0x20 */ Vec3f cur;
    /* 0x2C */ Vec3f tgt;
    /* 0x38 */ f32 rate;
    /* 0x3C */ f32 angle[2];
    /* 0x44 */ f32 angleTo[2];
    /* 0x4C */ f32 angleRest[2];
    /* 0x54 */ f32 turnStep;
} LightNode; /* 0x58 */

/* A light registry (code_80188F90.c): a LightNode sentinel (so (LightNode *)
 * &list is a usable node) and the count. The count is a member: gcc 2.7's
 * alias rule (MEM_IN_STRUCT_P) lets a non-struct scalar load move above
 * stores made through a struct pointer, which reorders the "n->id = count"
 * load in lightAdd and func_80189098; as a member it stays where the ROM
 * has it. */
typedef struct LightList {
    /* 0x00 */ LightNode sentinel;
    /* 0x58 */ s16 count;
    /* 0x5A */ s16 unk5A;
} LightList;

/* A lighting set: the ambient light the RSP is handed (lightsEmit passes
 * &gLights as the frame's last gSPLight) and the registry of lights behind
 * it. There are two, at 0x802991A0 and 0x802988C0. One object: code_8011C7F0.c
 * reaches the list as `lw 0x8($v1)` off the register holding &gLights
 * (0x8012A1A0). Views: Lights (code_8011C7F0.c, code_80182090.c), Group
 * (code_80188F90.c, code_80180A80.c), Ambient (three files), and the list
 * declared on its own at 0x802991A8 / 0x802988C8. */
typedef struct Lights {
    /* 0x00 */ Ambient   a;
    /* 0x08 */ LightList list;
} Lights;

/* A wind volume, "Wind" to its allocator (jalloc(0x3C, 1, "Wind") in
 * code_80182090.c's loader), and a node of code_8018A9D0.c's registry at
 * 0x80299210 (WindList). The links are at +0x34/+0x38 rather than at the
 * head, which is why the list's sentinel has to be the whole record: the
 * list code dereferences (Wind *)&list, 0x34 bytes below the head pointer
 * (the "-0x3C" in windListInit and windAdd). Four views: code_8018A9D0.c's
 * Node (the text), code_8018E660.c's Node, code_80182090.c's Wind (the
 * loader; it only takes members' addresses, so its f32 at +0x24 and +0x30
 * do not decide them: code_8018A9D0.c compares +0x24 with 1 as an integer),
 * code_8011C7F0.c's NodeF (which walks +0x34; `prev` here). */
typedef struct Wind {
    /* 0x00 */ f32   corner[3];
    /* 0x0C */ f32   size[3];
    /* 0x18 */ Vec3f dir;
    /* 0x24 */ s32   on;
    /* 0x28 */ f32   strength;
    /* 0x2C */ f32   falloff;
    /* 0x30 */ s32   id;
    /* 0x34 */ struct Wind *prev;
    /* 0x38 */ struct Wind *next;
} Wind; /* 0x3C */

/* The wind registry at 0x80299210; the count is a member: as a member its
 * address is a related value of the sentinel's, which is what lets cse form
 * the sentinel pointer as "&count - 0x3C" (the negative addiu at 0x8018A9DC
 * and 0x8018AA20). */
typedef struct WindList {
    /* 0x00 */ Wind sentinel;
    /* 0x3C */ s32  count;
} WindList;

/* The hint-givers' registry, 0x802AA918 (code_801B7B40.c). The count is a
 * member: tipAdd is byte-exact only so (the measurement is there). */
typedef struct TipList {
    /* 0x00 */ Tip sentinel;
    /* 0xB8 */ s32 count;
} TipList;

/* One cross-section of a motion-blur trail (BlurTrail): its two ends and their
 * two alphas. code_801B7B40.c called it Seg, a name five other files use for
 * records of their own. */
typedef struct BlurSeg {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ u8    unk18;
    /* 0x19 */ u8    unk19;
} BlurSeg; /* 0x1C */

/* The motion-blur trail, "Blur" to its allocator, and a node of the list at
 * 0x802AA9E0 (BlurList): a ring of fifteen cross-sections and two buffers of the
 * thirty vertices they are drawn from. The two buffers are one [2][30] array:
 * blurDraw picks one with unk570 * 0x1E0, and blurClear fills both
 * the same way spelled either way. The first vertex array sits at 0x1B0, four
 * bytes past the end of the cross-sections, by the Vtx union's alignment.
 * code_801B7B40.c draws them; code_80165340.c allocates two for the player
 * (jalloc(0x578, 1, "Blur")) and names only the links.
 * NOT RECONCILED with Blur below: code_80182090.c allocates a platform's as
 * 0x580 bytes and writes an f32 at 0x578, while the list head's count is at
 * +0x578 (0x802AAF58), so the node type stops where the head's does. */
typedef struct BlurTrail {
    /* 0x000 */ struct BlurTrail *prev;
    /* 0x004 */ struct BlurTrail *next;
    /* 0x008 */ BlurSeg unk008[15];
    /* 0x1B0 */ Vtx unk1B0[2][30];
    /* 0x570 */ u8 unk570;
    /* 0x571 */ u8 unk571;
    /* 0x572 */ u8 unk572;
    /* 0x573 */ u8 unk573;
    /* 0x574 */ u8 unk574;
    /* 0x575 */ u8 unk575;
    /* 0x576 */ u8 unk576;
    /* 0x577 */ u8 unk577;
} BlurTrail; /* 0x578 */

/* The trails' registry, 0x802AA9E0 (code_801B7B40.c). */
typedef struct BlurList {
    /* 0x000 */ BlurTrail sentinel;
    /* 0x578 */ s32 count;
} BlurList;

/* Level: one definition for 3 files (80118B70, 8011C7F0, 8012C5E0). Merged by notes/reconcile/unify.py from the members each file's code reaches; each member names the first file that does. */
typedef struct Level {
    /* 0x00 */ char name[0x28]; /* 8011C7F0 */
    /* 0x28 */ s32 objBank; /* 8011C7F0 */
    /* 0x2C */ s32 progressIndex; /* 80118B70 */
    /* 0x30 */ s32 sfxRange; /* 8011C7F0 */
    /* 0x34 */ u8 pad34[0x1];
    /* 0x35 */ u8 song; /* 8011C7F0 */
    /* 0x36 */ u16 timeLimit; /* 8012C5E0 */
} Level; /* 0x38 */

/* PlatFan: one definition for 3 files (8018A9D0, 80182090, 8018E660). The text is src/code_8018A9D0.c's. */
typedef struct PlatFan {
    /* 0x00 */ Vec3f dir;
    /* 0x0C */ s16   on;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ f32   strength;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
} PlatFan; /* 0x20 */

/* Tele: one definition for 2 files (80182090, 8018E660). The text is src/code_80182090.c's. */
typedef struct PlatTele {
    /* 0x00 */ f32   unk00[3];
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   on;
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u16   unk12;
    /* 0x14 */ Plat *target;
} Tele;

/* ObjRest: one definition for 7 files (80165340, 8011C7F0, 80179810, 80182090, 8018E660, 801A6820, 801AE510). Merged by notes/reconcile/unify.py from the members each file's code reaches; each member names the first file that does. */
typedef struct PlatRest {
    /* 0x00 */ u8 pad00[0x2];
    /* 0x02 */ s16 countdown; /* 80165340 */
    /* 0x04 */ Vec3f camPos; /* 8011C7F0 */
    /* 0x10 */ f32 unk10; /* 801A6820 */
    /* 0x14 */ s16 armed; /* 8011C7F0 */
    /* 0x16 */ u8 pad16[0x1];
    /* 0x17 */ u8 unk17; /* 80182090 */
    /* 0x18 */ f32 sizeTarget; /* 80179810 */
    /* 0x1C */ f32 facing; /* 80179810 */
} ObjRest; /* 0x20 */

/* MenuItem: one definition for 6 files (8010E0D0, 80110520, 80112830, 80114740, 80117020, 80118B70). The text is src/code_80112830.c's. */
typedef struct MenuItem {
    /* 0x00 */ s32 kind;
    /* 0x04 */ u32 x;
    /* 0x08 */ s32 y;
    /* 0x0C */ void (*onLeave)(void);
    /* 0x10 */ s32 next;
} MenuItem; /* 0x14 */

/* State: one definition for 6 files (8010E0D0, 80110520, 80112830, 80114740, 80117020, 80118B70). The text is src/code_8010E0D0.c's. */
typedef struct State {
    /* 0x00 */ s32 (*funcs[7])(MenuInput *, struct State *);
    /* 0x1C */ s32 cur;              /* signed in the four screens (bgtz/blez/slti at 0x80111114,
                                      * 0x80111138, 0x80111B4C, 0x80111D4C and more), unsigned in
                                      * menuNavigate's two bound tests (sltu at 0x8011027C,
                                      * 0x80110328), which cast: EXCEPTIONS.md */
    /* 0x20 */ s32 count;
    /* 0x24 */ MenuItem items[10];
} State; /* 0xEC */

/* MemRegion: one entry of the host-access memory map, src/code_801E5840.c's
 * table, which src/code_8010C920.c's snMemTransfer walks until `end` reaches
 * the requested address. flags is the access allowed (snMemTransfer tests it
 * against the request's mode, 1 or 2, and bit 2). */
typedef struct MemRegion {
    /* 0x0 */ u32 end;
    /* 0x4 */ u32 flags;
} MemRegion;

#endif /* STRUCTS_H */
