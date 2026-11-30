#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Object 0x80179810-0x8017F200, rodata run 31 (pair 0x80108780), 23
 * functions.  -O2, measured: no `addu $fp,$sp,$zero` in the object.
 *
 * Lower seam: FILL at 0x80179808, "24360000 00000000" after func_80179524's
 * jr $ra (0x80179800) and its delay slot.  tools/find_boundaries.py does NOT
 * propose this boundary: 0x24360000 decodes as `addiu $s6,$at,0`, so its
 * is_code() accepts the word and rule 2 discards the fill with it -- the same
 * bug notes/BOUNDARY_CANDIDATES.md records for 0x8019A990 in main1f.  What
 * condemns it as code: splat labels the pair func_80179808 and there is no
 * 0x03E00008 in it; it is the target of no j, jal or branch anywhere in the
 * ROM and no ROM word equals its address, so nothing can reach it; and $at is
 * the assembler's own temporary, never a source in compiled code.
 *
 * Upper seam: 0x8017F200, where code_8017F25C begins.  That seam emits no
 * fill at all and is proved by the optimisation level instead -- see
 * glover.yaml and notes/MAIN1D_CARVE.md.
 */

/* One playing (or playable) positional sound: src/code_801779C0.c owns the
 * type and its functions (func_801785E0 start, func_80178704 stop,
 * func_80178760 per-frame update), and this is its declaration. */
typedef struct SfxSlot {
    /* 0x00 */ s32   handle;
    /* 0x04 */ s32   unk04;
    /* 0x08 */ s32   vol;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ s16   unk12;
    /* 0x14 */ Vec3f *unk14;
    /* 0x18 */ f32   unk18;
} SfxSlot; /* 0x1C */

/* An axis-aligned box (min corner + extents), the shape func_80148F10 reads. */
typedef struct { Vec3f pos; Vec3f size; } Box;

/* A node of the collision registry rooted at the sentinel D_80299250: a
 * circular doubly-linked list (prev at +0x00, next at +0x04, same layout as the
 * registries in MAIN1D_CARVE.md) whose node carries a Box at +0x0C. */
typedef struct ColNode {
    /* 0x00 */ struct ColNode *prev;
    /* 0x04 */ struct ColNode *next;
    /* 0x08 */ u8 pad08[0x4];
    /* 0x0C */ Box box;
} ColNode;

/* The per-axis "driver" hung off Obj+0x30: two corner vectors, a frame count
 * and a signed phase counter.  The corners are Vec3f because func_8017D21C
 * copies Obj+0x13C into the first as one aggregate; func_8017A38C walks all
 * three with an index. */
typedef struct Drv {
    /* 0x00 */ Vec3f a;
    /* 0x0C */ Vec3f b;
    /* 0x18 */ s16 count;
    /* 0x1A */ s16 cc;
    /* 0x1C */ s16 unk1C;
} Drv;

/* The timed fall hung off Obj+0x3C: a frame counter with two thresholds, a
 * weight, the place the object goes back to and the sound it makes. */
typedef struct Fall {
    /* 0x00 */ s16   unk00;
    /* 0x02 */ s16   unk02;
    /* 0x04 */ s16   unk04;
    /* 0x06 */ u8    pad06[2];
    /* 0x08 */ f32   unk08;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ SfxSlot slot;
} Fall;

/* The object's own rotation state (Obj+0x2C): a speed, per-axis "this axis
 * turns" flags, the angles this frame and last and the turn applied to each,
 * either a number of equal stops round the circle (unk0C of them, unk0D the
 * next) or an arc to swing through (unk14 either side of unk30), a countdown
 * that holds it at a stop (unk0E, reloaded from unk0A), and its sounds.
 * func_8017C17C adds the rest: per-axis "seek the angle in unk5C" flags
 * (unk68) with an acceleration (unk1C) and a speed limit (unk2C), a spring
 * back to zero (unk18), limits either side of unk30 (unk28, or fractions of
 * unk24, chosen by the bits of unk10) and a damping factor (unk6C). */
typedef struct Spin {
    /* 0x00 */ f32   unk00;
    /* 0x04 */ s8    unk04[3];
    /* 0x07 */ u8    pad07;
    /* 0x08 */ u8    unk08;
    /* 0x09 */ u8    pad09;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ u8    unk0C;
    /* 0x0D */ u8    unk0D;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u8    pad12[2];
    /* 0x14 */ f32   unk14;
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ s32   unk20;
    /* 0x24 */ f32   unk24;
    /* 0x28 */ f32   unk28;
    /* 0x2C */ f32   unk2C;
    /* 0x30 */ f32   unk30;
    /* 0x34 */ f32   unk34;
    /* 0x38 */ Vec3f unk38;
    /* 0x44 */ Vec3f unk44;
    /* 0x50 */ Vec3f unk50;
    /* 0x5C */ Vec3f unk5C;
    /* 0x68 */ s8    unk68[3];
    /* 0x6B */ u8    pad6B;
    /* 0x6C */ f32   unk6C;
    /* 0x70 */ u8    pad70[4];
    /* 0x74 */ SfxSlot slot;
    /* 0x90 */ u8    pad90[2];
    /* 0x92 */ s16   unk92;
    /* 0x94 */ s16   unk94;
    /* 0x96 */ s16   unk96;
} Spin; /* 0x98 */

/* One stop on an object's path. */
typedef struct Stop {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ u8    pad0E[4];
    /* 0x12 */ s16   unk12;
    /* 0x14 */ s16   unk14;
    /* 0x16 */ s16   unk16;
} Stop;

/* The path an object moves along (Obj+0x38): up to twenty stops, a
 * countdown, the direction of travel, how many stops there are, the one
 * being made for and the one last reached, and the speed. */
typedef struct Path {
    /* 0x00 */ Stop *stops[20];
    /* 0x50 */ s16   unk50;
    /* 0x52 */ u8    pad52[2];
    /* 0x54 */ s8    unk54;
    /* 0x55 */ u8    unk55;
    /* 0x56 */ u8    unk56;
    /* 0x57 */ u8    unk57;
    /* 0x58 */ f32   unk58;
} Path; /* 0x5C */

/* The circle an object is carried round (Obj+0x28), in the same terms as a
 * Spin: a speed, per-axis flags marking the axis the circle is about, a
 * countdown (unk0A, reloaded from unk08), stops round the circle or an arc
 * (unk10 either side of unk14), the centre, the present angle, and the
 * sounds. */
typedef struct Orbit {
    /* 0x00 */ f32   unk00;
    /* 0x04 */ s8    unk04[3];
    /* 0x07 */ u8    pad07;
    /* 0x08 */ s16   unk08;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ u8    unk0C;
    /* 0x0D */ u8    unk0D;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ f32   unk10;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ Vec3f unk18;
    /* 0x24 */ f32   unk24;
    /* 0x28 */ SfxSlot slot;
    /* 0x44 */ u8    pad44[2];
    /* 0x46 */ s16   unk46;
    /* 0x48 */ s16   unk48;
    /* 0x4A */ s16   unk4A;
} Orbit; /* 0x4C */

/* What hangs off Obj+0x34: three couplings to other objects, each a factor
 * and the id of the objects driven.  This object's turn times unk10 scales a
 * velocity (unk00 plus the driven object's own unk34) given to the objects
 * with id unk14; its turn times unk18 becomes the Spin speed of the objects
 * with id unk1C; and its movement along unk28 times unk20 the Spin speed of
 * those with id unk24. */
typedef struct Gear {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[4];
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
} Gear;

/* What hangs off Obj+0x58, handed to func_801BA700 with two points; one
 * float of it is read here.  (src/code_801B7B40.c's NodeQ / `Blur` is 0x578
 * bytes of node with a count or a float behind it.) */
typedef struct Trail {
    /* 0x000 */ u8  pad000[0x578];
    /* 0x578 */ f32 unk578;
} Trail;

/* What hangs off Obj+0x54: a scale the object eases towards, an armed flag,
 * a flag the rest of the game reads at +0x02 (func_8017A514 here,
 * src/code_80165340.c through D_8028FBD8.unk508) and a saved position. */
typedef struct Port {
    /* 0x00 */ u8    pad00[2];
    /* 0x02 */ s16   unk02;
    /* 0x04 */ Vec3f unk04;
    /* 0x10 */ u8    pad10[4];
    /* 0x14 */ s16   unk14;
    /* 0x16 */ u8    pad16[2];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
} Port;

/* What hangs off Obj+0x24: what an object leaves behind when it is
 * destroyed -- how many pieces, the model they use and a sound. */
typedef struct Burst {
    /* 0x00 */ s32   unk00;
    /* 0x04 */ struct ActSkel *unk04;
    /* 0x08 */ u8    pad08[2];
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
} Burst;

/* What func_801AA5BC hands out, as far as func_80179810 fills it in
 * (src/code_8011C7F0.c's NodeM, 0x184 bytes, has the position too). */
typedef struct Chunk {
    /* 0x000 */ u8    pad000[0x3C];
    /* 0x03C */ Vec3f unk3C;
    /* 0x048 */ u8    pad048[0x18];
    /* 0x060 */ Vec3f unk60;
    /* 0x06C */ u8    pad06C[0xAC];
    /* 0x118 */ s16   unk118;
    /* 0x11A */ s16   unk11A;
    /* 0x11C */ u8    pad11C[0x34];
    /* 0x150 */ s16   unk150;
    /* 0x152 */ s16   unk152;
} Chunk;

/* One collision triangle of an object's mesh in world space (Obj+0x160
 * points at an array of them): plane normal and distance, then the three
 * corners.  src/code_80155B90.c, which owns func_8015BA6C and func_8015BE58,
 * declares the same 0x78 bytes as `Poly` with scalar members. */
typedef struct Poly {
    /* 0x00 */ Vec3f n;
    /* 0x0C */ f32   d;
    /* 0x10 */ Vec3f v[3];
    /* 0x34 */ u8    pad34[0x44];
} Poly; /* 0x78 */

/* The mesh those triangles are built from, reached as Obj+0x148 -> +0xC ->
 * +0x14 (MeshA/MeshB/MeshC in src/code_80155B90.c; +0x148 is the actor's
 * unkC8, so MeshA is defined under include/structs.h's tag for it): a triangle count, the
 * model-space vertices and three vertex indices per triangle.
 *
 * The index triple is a struct and not `s16 (*)[3]`.  Both give the same
 * 6-byte stride, but an array-of-arrays row expands the row-base load ahead
 * of the column shift and an array-of-structs row the shift first, which is
 * what puts the shift in $v0 in func_8017D558 (147/152 with the array). */
typedef struct Tri {
    /* 0x00 */ s16 v[3];
} Tri; /* 0x6 */

typedef struct MeshC {
    /* 0x00 */ s16    count;
    /* 0x02 */ u8     pad02[2];
    /* 0x04 */ Vec3f *verts;
    /* 0x08 */ Tri   *tris;
} MeshC;

typedef struct MeshB {
    /* 0x00 */ u8     pad00[0x14];
    /* 0x14 */ MeshC *unk14;
} MeshB;

typedef struct ActSkel {
    /* 0x00 */ u8     pad00[0xC];
    /* 0x0C */ MeshB *unk0C;
} MeshA;

/* --- the game "Obj" (the a0 these per-object update helpers all take).  It
 * is the node of the circular list at D_802904D4 (prev at +0x00, next at
 * +0x04 as in src/code_801B7B40.c's NodeP; other files call offset 0 `next`):
 * func_80179F5C unlinks its argument with an open-coded func_80179F1C, and
 * func_80179810 reads the id at +0x6C off the nodes it walks.
 *
 * It CARRIES AN ACTOR at +0x80.  func_80179F5C hands &obj->act to
 * func_801627AC, which destroys an actor (src/code_8015C350.c); the Quat
 * func_8015C350 and func_801484F0 are given is the actor's unk9C, the
 * triangles are its unkE0 (0x78 bytes each, "Obj_Planes" in
 * src/code_80182090.c), and the sound slot at +0x164 starts on the byte the
 * actor ends.  So what other files call a Plat's unk0B4 is act.unk34, and so
 * on down the record.
 *
 * Fields are named by hex offset; only those a decompiled function below
 * touches are spelled out, the rest is explicit padding. --------------------- */
typedef struct Obj {
    /* 0x000 */ struct Obj *prev;
    /* 0x004 */ struct Obj *next;
    /* 0x008 */ Vec3f unk08;
    /* 0x014 */ u32   unk14;
    /* 0x018 */ s32   unk18;
    /* 0x01C */ f32   unk1C;
    /* 0x020 */ struct Obj *unk20;
    /* 0x024 */ Burst *unk24;
    /* 0x028 */ Orbit *unk28;
    /* 0x02C */ Spin *unk2C;
    /* 0x030 */ Drv  *drv;
    /* 0x034 */ Gear *unk34;
    /* 0x038 */ Path *unk38;
    /* 0x03C */ Fall *unk3C;
    /* 0x040 */ void *unk40;
    /* 0x044 */ Box  *unk44;
    /* 0x048 */ void *unk48;
    /* 0x04C */ void *unk4C;
    /* 0x050 */ void *unk50;
    /* 0x054 */ Port *unk54;
    /* 0x058 */ Trail *unk58;
    /* 0x05C */ u8    pad05C[0x10];
    /* 0x06C */ s16   id;
    /* 0x06E */ u16   unk6E;
    /* 0x070 */ u8    pad070[8];
    /* 0x078 */ u16   unk78;
    /* 0x07A */ u16   unk7A;
    /* 0x07C */ u16   unk7C;
    /* 0x07E */ u8    pad07E[2];
    /* 0x080 */ Actor act;
    /* 0x164 */ SfxSlot unk164;
} Obj; /* 0x180 */

/* What an actor is standing on, as far as this file reads it: four object
 * pointers at +0x178 of the 0x18C-byte "ActCol" block (include/structs.h has
 * the tag).  func_80179F5C clears whichever of them name a dying object. */
typedef struct ActCol {
    /* 0x000 */ u8   pad000[0x70];
    /* 0x070 */ f32  unk70;
    /* 0x074 */ f32  unk74;
    /* 0x078 */ u8   pad078[0x100];
    /* 0x178 */ Obj *unk178[4];
    /* 0x188 */ u8   pad188[4];
} Col; /* 0x18C */

/* The 0x58-byte "Act_Shad" block, of which func_8017E49C writes one float. */
typedef struct ActShad {
    /* 0x00 */ u8   pad00[8];
    /* 0x08 */ f32  unk08;
    /* 0x0C */ u8   pad0C[0x4C];
} Shad; /* 0x58 */

/* The 120 records at 0x802A2000, 0x120 bytes each, that open with an actor
 * and carry an in-use byte behind it (src/code_801425D0.c walks the same
 * array). */
typedef struct Rec120 {
    /* 0x000 */ Actor act;
    /* 0x0E4 */ u8    unkE4;
    /* 0x0E5 */ u8    padE5[0x3B];
} Rec120; /* 0x120 */

/* A node of the registry at 0x8029F170 that src/code_801A6820.c owns (its
 * NodeI, 0x90 bytes, count behind the sentinel): something that hangs off an
 * object by an offset, with the object at +0x0C. */
typedef struct NodeI {
    /* 0x00 */ struct NodeI *prev;
    /* 0x04 */ struct NodeI *next;
    /* 0x08 */ u8     pad08[4];
    /* 0x0C */ Obj   *unk0C;
    /* 0x10 */ Vec3f *unk10;
    /* 0x14 */ Vec3f  unk14;
    /* 0x20 */ Vec3f  unk20;
    /* 0x2C */ u8     pad2C[0x64];
} NodeI; /* 0x90 */

typedef struct ListI {
    /* 0x00 */ NodeI sentinel;
    /* 0x90 */ s32   count;
} ListI;

/* The registry's count sits BEFORE its sentinel, which is one of the
 * placements notes/MAIN1F_CARVE.md lists for this idiom.  It has to be a
 * member of the same object as the sentinel: that is what makes the
 * sentinel's address a related value of the count's, and so what produces
 * the ROM's single `addiu $v1,$v0,4` in func_80179EAC rather than a second
 * lui/addiu pair.  Nothing in the ROM references 0x802904DC..0x80290544, so
 * no other declaration competes for the sentinel's body. */
typedef struct ObjList {
    /* 0x00 */ s32 count;
    /* 0x04 */ Obj sentinel;
} ObjList;

extern ObjList D_802904D0;

/* The 0x5AC-byte object at 0x8028FBD8, whose base and extent
 * src/code_80165340.c derives (func_801758D0 zeroes exactly that).  Only the
 * member this file touches is named: the object the player is riding. */
typedef struct Unk5AC {
    /* 0x000 */ s16    unk00;
    /* 0x002 */ u8     unk002[0x1A];
    /* 0x01C */ s16    unk1C;
    /* 0x01E */ s16    unk1E;
    /* 0x020 */ u8     unk020[3];
    /* 0x023 */ u8     unk23;
    /* 0x024 */ u8     unk024[4];
    /* 0x028 */ s16    unk28;
    /* 0x02A */ u8     unk02A[0x4DE];
    /* 0x508 */ Obj   *unk508;
    /* 0x50C */ u8     unk50C[4];
    /* 0x510 */ s32    unk510;
    /* 0x514 */ u8     unk514[0x2C];
    /* 0x540 */ s16    unk540[3];
    /* 0x546 */ u8     unk546[0x12];
    /* 0x558 */ NodeI *unk558;
    /* 0x55C */ u8     unk55C[0x18];
    /* 0x574 */ SfxSlot unk574[2];
} Unk5AC; /* 0x5AC */
extern Unk5AC D_8028FBD8;

extern Actor D_802902D8;
extern Actor D_8029F978;
extern Vec3f D_801ED3C4;      /* the zero vector */
extern f32 D_801EFC84;        /* 1.0f, in main .data */
/* Ten runs of objects with consecutive ids whose rotations are coupled
 * (func_8017DC10); a zero stiffness ends the table.  The table stops on the
 * byte D_802904D0 starts.  src/code_80182090.c clears its records sixteen
 * bytes at a time through `u8 D_80290430[]`. */
typedef struct Chain {
    /* 0x00 */ s32 first;
    /* 0x04 */ s32 last;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ s32 unk0C;
} Chain; /* 0x10 */
extern Chain D_80290430[10];

/* The 100 bytes behind D_8028FBD8, [0x80290188, 0x802901EC): func_8011F9F4
 * (src/code_8011C7F0.c) zeroes exactly that. */
extern s32 D_80290188[25];

/* The object at 0x8028F9C8 that src/code_80165340.c derives (its `Eye`,
 * `Aud` at +0x38 in src/code_8011AB30.c): a float, an actor record at +4,
 * two pointers to the position and velocity it follows, and the members
 * func_8017E49C sets besides. */
typedef struct Eye {
    /* 0x000 */ f32    unk000;
    /* 0x004 */ Actor  unk004;
    /* 0x0E8 */ u8     unk0E8[0x18];
    /* 0x100 */ Vec3f *unk100;
    /* 0x104 */ u8     unk104[4];
    /* 0x108 */ Vec3f *unk108;
    /* 0x10C */ u8     unk10C[0x20];
    /* 0x12C */ s32    unk12C;
    /* 0x130 */ u8     unk130[0x44];
    /* 0x174 */ f32    unk174;
    /* 0x178 */ u8     unk178[4];
    /* 0x17C */ f32    unk17C;
    /* 0x180 */ u8     unk180[4];
    /* 0x184 */ f32    unk184;
    /* 0x188 */ u8     unk188[0x40];
    /* 0x1C8 */ s16    unk1C8;
} Eye;
extern Eye D_8028F9C8;

/* The object at 0x8029F468 (src/code_80165340.c's `Unk164`, where its base
 * and what is and is not shown about it are written up). */
typedef struct Unk164 {
    /* 0x000 */ s32   unk00;
    /* 0x004 */ u8    unk004[0x12];
    /* 0x016 */ s16   unk16;
    /* 0x018 */ s16   unk18;
    /* 0x01A */ u8    unk01A[4];
    /* 0x01E */ s8    unk1E;
    /* 0x01F */ u8    unk01F[0xE5];
    /* 0x104 */ s32   unk104;
    /* 0x108 */ u8    unk108[4];
    /* 0x10C */ s32   unk10C;
    /* 0x110 */ u8    unk110[0x54];
} Unk164; /* 0x164 */
extern Unk164 D_8029F468;

/* The 0x300-byte records at 0x802996E8, each opening with an actor
 * (`Rec` in src/code_80165340.c, `Unk300` in three other files). */
typedef struct Rec {
    /* 0x000 */ Actor act;
    /* 0x0E4 */ u8    unk0E4[0x19C];
    /* 0x280 */ s16   unk280;
    /* 0x282 */ u8    unk282[0x2E];
    /* 0x2B0 */ f32   unk2B0;
    /* 0x2B4 */ u8    unk2B4[8];
    /* 0x2BC */ Vec3f unk2BC;
    /* 0x2C8 */ SfxSlot sfx[2];
} Rec; /* 0x300 */
extern Rec D_802996E8[];

extern u32 D_80297BEC;
extern s32 D_801EFCF8;
extern f32 D_801EEC40;

extern ListI D_8029F170;
extern Actor D_8026A148;      /* sentinel of the list of all actors */
extern Rec120 D_802A2000[120];

extern ColNode D_80299250;    /* collision-registry sentinel */
f32 sqrtf(f32 x);
s32 func_80148F10(Box *b, Vec3f *p);
extern void func_801B4078(ColNode *n, Actor *a, s32 c);
void func_801484F0(Quat *q, f32 *m);
void func_80147094(Vec3f *dst, Vec3f *a, Vec3f *b);
void func_8015739C(s16 n, Poly *polys, s32 i);
void func_8015BA6C(Poly *arg0);
void func_8015BE58(Poly *arg0);
void func_8017D558(Obj *o, f32 arg1);
f32 sinf(f32 x);
f32 cosf(f32 x);
f32 func_80147460(f32 y, f32 x);
Obj *func_8017DBD8(Obj *n, s32 id);
void func_801246AC(Obj *o);
void func_8018AA60(Obj *o);
void func_8017A6B8(Obj *o, Vec3f *arg1);
void func_8017B178(Obj *o);
void func_8017B780(Obj *o);
void func_8017BDD0(Obj *o);
void func_8017C17C(Obj *o);
void func_8017D0FC(Obj *a0);
void func_8017D7B8(Obj *o);
void func_8017E324(Obj *o);
f32 func_8015B524(Vec3f *arg0, Poly **arg1, Obj **arg2, void *arg3);
void func_801489F0(Quat *dst, Quat *src);
void func_801BA700(Trail *t, Vec3f *a, Vec3f *b);
void func_8011BD60(void);
void func_801364D0(void);
void func_8015D020(Actor *a);
void func_80160EFC(void);
void func_80162B60(Actor *a);
void func_80162FF8(void);
void func_80167604(s32 arg0);
void func_80173CE8(s32 arg0);
void func_801758D0(s32 arg0);
void func_8018D39C(s32 arg0);
void func_80191794(Rec *o, f32 x, f32 y, f32 z, s32 arg4, f32 arg5, s32 arg6);
void func_801AE204(s16 arg0);
void func_801AE244(void);
void func_801AE510(void);
void func_801B101C(s32 arg0);
Chunk *func_801AA5BC(s32 arg0);
void func_801A96A8(Chunk *c, s32 arg1, s32 arg2);
void func_801A8E54(Chunk *c);
Actor *func_801B66D4(s32 arg0, Vec3f *pos, Vec3f *vel, s32 arg3, s32 arg4);
void func_801B70F8(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
void func_8017CF00(Obj *o);
void func_8017DC10(void);
void func_801BB5C4(Vec3f *pos, Vec3f *vel, f32 scale);
void func_801A6AEC(NodeI *n);
void func_801627AC(Actor *a);
void func_80179F5C(Obj *o, s32 arg1);
void func_801785E0(SfxSlot *s, s16 arg1, s16 arg2, Vec3f *arg3, s16 arg4);
void func_80178704(SfxSlot *s);
void func_80178760(SfxSlot *s);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* The head of this object's .rodata run (rcsid run 31, ROM 0x9780..0x9960):
 * the unreferenced "$Revision:" pair every source file in this ROM emits.
 * Nothing points at it, so splat cannot place it by migration; it has to lead
 * the file's rodata by hand or every later literal in the run is emitted 0x24
 * bytes early.  Behind it the run is nothing but floating constants, pooled
 * by the period assembler per function in first-use order, so the functions
 * below write theirs as plain literals. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80179810/D_80108780.s")

/* The objects' frame.  First every object marked dead (flag 2) is destroyed:
 * if it has a Burst it plays the burst's sound and throws that many pieces
 * (func_801B66D4), each from the object's position jittered within its
 * half extents and moving a fifth of that offset, with a second kind of
 * piece and a puff (func_801B70F8) unless flag 0x80000; object 0x74 on level
 * 0x23 also flashes the screen and scatters twenty chunks.  Then
 * func_8017CF00 for every object left, a shake about its rest position for
 * one whose Fall has started and is not yet falling, and the orientation
 * rebuilt from its Spin's angles.  func_8017DC10 last.
 *
 * WHY THIS SPELLING:
 * - func_80147000's argument at the three jitter calls (0x80179A48,
 *   0x80179AA0, 0x80179AF8) goes through the UNSIGNED float conversion: the
 *   compare against 2147483648.0f, a second trunc.w.s and the `or` with
 *   0x80000000.  include/functions.h declares the parameter s32 (a CHOICE,
 *   notes/reconcile/EXCEPTIONS.md), so the conversion is the explicit (u32)
 *   here, as in func_8018A050 (src/code_80188F90.c).  This is the second
 *   file that needs the unsigned one; without the cast the function is 387
 *   instructions for 423.  The other eighteen calls pass constants.
 * - The first walk is counted against the list's count and starts again
 *   from the head after each destruction, like the children walk in
 *   func_80179F5C.  Its successor goes through `next`: the ROM computes it
 *   into $a0 in both arms and moves it to $s1 in the loop branch's slot
 *   (419/423 assigning `o` directly).
 * - The second walk's pointer is a variable of its own: it is in $s0 where
 *   the first walk's is in $s1 (410/423 with `o` reused).
 * - sp18 is assigned the offset and then scaled in place, three statements
 *   each: the ROM stores each difference before it stores the fifth of it.
 *   Its y is then overwritten.
 * - The shake converts the integer to float before dividing by the double
 *   10.0 (cvt.s.w, cvt.d.s). */
void func_80179810(void) {
    Vec3f sp18;
    Vec3f sp28;
    Obj *o;
    Obj *next;
    Obj *p;
    Chunk *c;
    Actor *a;
    s32 i;
    s32 n;

    n = 0;
    for (o = D_802904D0.sentinel.prev; n < D_802904D0.count; o = next) {
        n++;
        if (o->unk14 & 2) {
            if (o->unk24 != NULL) {
                if (o->id == 0x74 && D_801E7530[0].unk01 == 0x23) {
                    func_8014D61C(0xDC, 0x64, 0x64, 0xFF, -0x1E);
                    for (i = 0; i < 20; i++) {
                        c = func_801AA5BC(4);
                        c->unk3C = o->act.unk34;
                        c->unk60.x = func_80147000(0x28) - 0x14;
                        c->unk60.y = func_80147000(0x28) - 0x14;
                        c->unk60.z = func_80147000(0x28) - 0x14;
                        func_801A96A8(c, 0, 0);
                        func_801A8E54(c);
                        c->unk118 = func_80147000(0x100) + 0xD4;
                        c->unk11A = func_80147000(0x38) + 0x100;
                        c->unk150 = func_80147000(0x100) + 0xD4;
                        c->unk152 = func_80147000(0x38) + 0x100;
                        func_801793DC(0x63, 0x64, 0x80, 0x80);
                    }
                }
                if (o->unk24->unk0E != 0) {
                    func_80178134(o->unk24->unk0E, &o->act.unk34, o->unk24->unk0A, o->unk24->unk0C);
                }
                for (i = 0; i < o->unk24->unk00; i++) {
                    sp28 = o->act.unk34;
                    sp28.x += func_80147000((u32)(o->unk08.x * 2)) - o->unk08.x;
                    sp28.y += func_80147000((u32)(o->unk08.y * 2)) - o->unk08.y;
                    sp28.z += func_80147000((u32)(o->unk08.z * 2)) - o->unk08.z;
                    sp18.x = sp28.x - o->act.unk34.x;
                    sp18.y = sp28.y - o->act.unk34.y;
                    sp18.z = sp28.z - o->act.unk34.z;
                    sp18.x *= 0.2;
                    sp18.y *= 0.2;
                    sp18.z *= 0.2;
                    sp18.y = func_80147000(0xA) + 5;
                    a = func_801B66D4(4, &sp28, &sp18, 0, 0);
                    if (a != NULL) {
                        a->unk28 |= 0x10000;
                        a->unkC8 = o->unk24->unk04;
                        a->unkBC.x *= (func_80147000(6) + 6) / 10.0f;
                        a->unkBC.y *= (func_80147000(6) + 6) / 10.0f;
                        a->unkBC.z *= (func_80147000(6) + 6) / 10.0f;
                        a->unk90[0] = func_80147000(0xA) / 5.0f;
                        a->unk90[1] = func_80147000(0xA) / 5.0f;
                    }
                    if (!(o->unk14 & 0x80000)) {
                        sp18.x = (func_80147000(0x65) - 0x32) / 10.0f;
                        sp18.z = (func_80147000(0x65) - 0x32) / 10.0f;
                        sp18.y = func_80147000(0x65) / 10.0f;
                        func_801B66D4(2, &sp28, &sp18, 0, 0);
                    }
                }
            }
            if (!(o->unk14 & 0x80000)) {
                func_801B70F8(&o->act.unk34, 5, 8.0f, 2.0f);
            }
            func_80179F5C(o, 1);
            next = D_802904D0.sentinel.prev;
            n = 0;
        } else {
            next = o->prev;
        }
    }
    for (p = D_802904D0.sentinel.prev; p != &D_802904D0.sentinel; p = p->prev) {
        func_8017CF00(p);
        if (p->unk3C != NULL && p->unk3C->unk00 != 0 && (p->unk3C->unk08 == 0.0f || p->unk3C->unk00 <= p->unk3C->unk04)) {
            p->act.unk34.x = p->unk3C->unk0C.x + (f32)(func_80147000(0x19) - 0xD) / 10.0;
            p->act.unk34.z = p->unk3C->unk0C.z + (f32)(func_80147000(0x19) - 0xD) / 10.0;
        }
        if (p->unk2C != NULL && !(p->act.unk28 & 0x4000)) {
            func_8015C350(&p->act.unk9C, &p->unk2C->unk38.x);
        }
    }
    func_8017DC10();
}

/* `prev = next = &sentinel` and not the other way round: the chain evaluates
 * `next` first, which is the ROM's store order (+0x08 before +0x04). */
void func_80179EAC(void) {
    D_802904D0.count = 0;
    D_802904D0.sentinel.prev = D_802904D0.sentinel.next = &D_802904D0.sentinel;
}

/* Insert at the head.  `&sentinel` is reached as `&count + 4` -- the single
 * `addiu $v1,$v1,4` after the count store -- which is the related-value
 * evidence that the count and the sentinel are one object. */
void func_80179ECC(Obj *n) {
    if (n->prev == NULL) {
        D_802904D0.count++;
        n->prev = &D_802904D0.sentinel;
        n->next = D_802904D0.sentinel.next;
        D_802904D0.sentinel.next->prev = n;
        D_802904D0.sentinel.next = n;
    }
}

/* The test reuses the loaded `n->prev` as the value stored one instruction
 * later, which is why the guard is on prev rather than on next.
 *
 * __inline, not static: func_80179F5C carries an open-coded copy, with the
 * count there as two symbolic macros where this body has `la` and two
 * `0($v1)` -- the difference notes/code_801779C0/README.md section 2
 * describes for func_801779C0. */
__inline void func_80179F1C(Obj *n) {
    if (n->prev != NULL) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        n->prev = NULL;
        D_802904D0.count--;
    }
}

/* Destroy an object: stop its four sounds, detach or delete what hangs off
 * it in the registry at 0x8029F170 (the one node D_8028FBD8.unk558 names is
 * kept, moved to where it is in the world), clear every actor's
 * standing-on pointers that name it, destroy its actor, and with arg1 set
 * destroy the objects attached to it first.  Then unlink it and free its
 * blocks and itself.
 *
 * - `o` has its address taken for the last free, so it lives in its home
 *   slot and is reloaded after every call.
 * - The children walk restarts from the head, with the counter back at 0,
 *   after each recursive call (the list has changed under it); the counter
 *   is zeroed where it is declared, at the very top of the ROM's body.
 * - In the loop over the 120 records the two guards index the array and the
 *   four tests go through `a`, the previous loop's variable: the ROM has the
 *   guards as symbol-plus-index and the tests as 0xD8 off a walking pointer.
 *   Indexing throughout makes the walking pointer &unkD8 itself (252/268).
 * - +0x44 is freed twice.  That is the ROM (0x8017A320 and 0x8017A32C). */
void func_80179F5C(Obj *o, s32 arg1) {
    NodeI *p;
    NodeI *next;
    Actor *a;
    Obj *q;
    s32 i;
    s32 n = 0;

    if (o->unk164.handle != 0) {
        func_80178704(&o->unk164);
    }
    if (o->unk2C != NULL && o->unk2C->slot.handle != 0) {
        func_80178704(&o->unk2C->slot);
    }
    if (o->unk28 != NULL && o->unk28->slot.handle != 0) {
        func_80178704(&o->unk28->slot);
    }
    if (o->unk3C != NULL && o->unk3C->slot.handle != 0) {
        func_80178704(&o->unk3C->slot);
    }
    for (p = D_8029F170.sentinel.prev; p != &D_8029F170.sentinel; p = next) {
        next = p->prev;
        if (p->unk0C == o) {
            if (p == D_8028FBD8.unk558) {
                func_801499A0(&p->unk14, &p->unk14, &p->unk0C->act.unk9C);
                p->unk14.x += p->unk0C->act.unk34.x;
                p->unk14.y += p->unk0C->act.unk34.y;
                p->unk14.z += p->unk0C->act.unk34.z;
                p->unk20 = *p->unk10;
                p->unk0C = NULL;
                p->unk10 = NULL;
            } else {
                func_801A6AEC(p);
            }
        }
    }
    for (a = D_8026A148.unk00; a != &D_8026A148; a = a->unk00) {
        if (a->unkD8 != NULL) {
            if (a->unkD8->unk178[0] == o) {
                a->unkD8->unk178[0] = NULL;
            }
            if (a->unkD8->unk178[1] == o) {
                a->unkD8->unk178[1] = NULL;
            }
            if (a->unkD8->unk178[2] == o) {
                a->unkD8->unk178[2] = NULL;
            }
            if (a->unkD8->unk178[3] == o) {
                a->unkD8->unk178[3] = NULL;
            }
        }
    }
    for (i = 0; i < 120; i++) {
        if (D_802A2000[i].unkE4 != 0 && D_802A2000[i].act.unkD8 != NULL) {
            a = &D_802A2000[i].act;
            if (a->unkD8->unk178[0] == o) {
                a->unkD8->unk178[0] = NULL;
            }
            if (a->unkD8->unk178[1] == o) {
                a->unkD8->unk178[1] = NULL;
            }
            if (a->unkD8->unk178[2] == o) {
                a->unkD8->unk178[2] = NULL;
            }
            if (a->unkD8->unk178[3] == o) {
                a->unkD8->unk178[3] = NULL;
            }
        }
    }
    func_801627AC(&o->act);
    if (arg1 != 0) {
        q = D_802904D0.sentinel.prev;
        while (n < D_802904D0.count) {
            n++;
            if (q->unk20 == o) {
                func_80179F5C(q, 1);
                q = D_802904D0.sentinel.prev;
                n = 0;
            } else {
                q = q->prev;
            }
        }
    }
    func_80179F1C(o);
    if (o->unk38 != NULL) {
        for (i = 0; i < 20; i++) {
            func_80141720(&o->unk38->stops[i]);
        }
        func_80141720(&o->unk38);
    }
    func_80141720(&o->drv);
    func_80141720(&o->unk48);
    func_80141720(&o->unk4C);
    func_80141720(&o->unk50);
    func_80141720(&o->unk54);
    func_80141720(&o->unk2C);
    func_80141720(&o->unk3C);
    func_80141720(&o->unk28);
    func_80141720(&o->unk34);
    func_80141720(&o->unk44);
    func_80141720(&o->unk44);
    func_80141720(&o->unk40);
    func_80141720(&o->act.unkE0);
    func_80141720(&o->unk24);
    func_80141720(&o->unk58);
    func_80141720(&o);
}

/* Advance the per-axis driver (Obj+0x30) one tick -- it moves the actor's
 * scale (act.unkBC) between its two corners -- and, when a channel lands on
 * a corner within 0.0001, snap it there.
 *
 * WHY THIS SPELLING:
 * - The 0.0001 is a double and loop-invariant, so loop.c hoists its one load
 *   into $f6/$f7 as the ROM does.
 * - The |x| test is the ternary `x > 0.0f ? x : -x` (the project's ABS idiom):
 *   with x a single-assignment local dead after the test, cc1 emits the in-place
 *   branch-likely `c.lt.s $f8,$x ; bc1fl ; neg.s` rather than the copy form.
 * - The interpolation step `(b[i]-a[i])/count` is written out IN BOTH the + and
 *   - arms: the ROM recomputes the divide in each arm (cross-jumped to a shared
 *   tail), which a single hoisted temp would not reproduce.
 * - `arg->drv->...` is respelled at each reference rather than cached in a
 *   local: the `if (cc==1)` branch splits the cse extended-basic-block, so the
 *   driver pointer is reloaded once per EBB (once for the step, once for the
 *   snap) exactly as the ROM does.
 * Scored 98/98 FULL MATCH. */
void func_8017A38C(Obj *arg) {
    s32 i;
    s32 nsnap;
    f32 vb;
    f32 va;

    if (arg->drv == NULL) {
        return;
    }
    if (arg->drv->count == 0) {
        return;
    }
    nsnap = 0;
    if (arg->drv->cc >= 2) {
        arg->drv->cc = arg->drv->cc - 1;
    } else if (arg->drv->cc < -1) {
        arg->drv->cc = arg->drv->cc + 1;
    } else if (arg->drv->cc != 0) {
        for (i = 0; i < 3; i++) {
            if (arg->drv->cc == 1) {
                (&arg->act.unkBC.x)[i] += ((&arg->drv->b.x)[i] - (&arg->drv->a.x)[i]) / (f32)arg->drv->count;
            } else {
                (&arg->act.unkBC.x)[i] -= ((&arg->drv->b.x)[i] - (&arg->drv->a.x)[i]) / (f32)arg->drv->count;
            }
            vb = (&arg->act.unkBC.x)[i] - (&arg->drv->b.x)[i];
            if ((f64)(vb > 0.0f ? vb : -vb) <= 0.0001) {
                nsnap++;
                (&arg->act.unkBC.x)[i] = (&arg->drv->b.x)[i];
            } else {
                va = (&arg->act.unkBC.x)[i] - (&arg->drv->a.x)[i];
                if ((f64)(va > 0.0f ? va : -va) <= 0.0001) {
                    nsnap++;
                    (&arg->act.unkBC.x)[i] = (&arg->drv->a.x)[i];
                }
            }
        }
    }
    if (nsnap == 3) {
        arg->drv->cc = -arg->drv->cc * (arg->drv->unk1C + 1);
    }
}

/* The timed fall (Obj+0x3C): counts frames once started, marks the object
 * as falling (flag 4) past the first threshold, pulls it down by gravity
 * times the weight past the second, and puts it back where it started 400
 * frames after the first or as soon as the object the player rides reports
 * its own first threshold clear.  The second half runs the fall's sound.
 *
 * `t` is only the pointer the guards read through; everything after the
 * reset arm reloads o->unk3C at each use, as the ROM does.  The count is
 * compared BEFORE it is incremented (`slt` against the value loaded for the
 * guards, the sum stored from a copy), which is the post-increment inside
 * the test. */
void func_8017A514(Obj *o) {
    Fall *t = o->unk3C;

    if (t == NULL) {
        return;
    }
    if (t->unk00 <= 0) {
        return;
    }
    if (t->unk02 + 0x190 < t->unk00 || D_8028FBD8.unk508->unk54->unk02 != 0) {
        o->act.unk34 = t->unk0C;
        o->act.unk26 = 0x64;
        o->act.unk58.x = o->act.unk58.y = o->act.unk58.z = 0.0f;
        o->unk14 &= ~4;
        o->unk3C->unk00 = 0;
        return;
    }
    if (t->unk00++ > o->unk3C->unk02) {
        o->act.unk26 = 0;
        o->unk14 |= 4;
        if (o->unk3C->slot.handle != 0) {
            func_80178704(&o->unk3C->slot);
        }
    }
    if (o->unk3C->unk00 > o->unk3C->unk04) {
        o->act.unk58.y -= D_801ED680 * o->unk3C->unk08;
    }
    if (o->unk3C->slot.unk12 == 0) {
        return;
    }
    if (o->unk3C->unk00 > o->unk3C->unk04) {
        o->unk3C->slot.unk04 -= 0x3C;
        if (o->unk3C->slot.unk04 <= 0) {
            func_80178704(&o->unk3C->slot);
            return;
        }
    } else if (o->unk3C->slot.handle == 0) {
        func_801785E0(&o->unk3C->slot, o->unk3C->slot.unk12, o->unk3C->slot.unk0C, &o->act.unk34, o->unk3C->slot.unk10);
    }
    func_80178760(&o->unk3C->slot);
}

/* Move an object along its path (Obj+0x38), or just damp its velocity and
 * measure its speed if it has none.  The countdown at +0x50 is what waits at
 * a stop: negative ranges hold the object while the player (-9..-4) or the
 * second actor (-15..-10) stands on it, a positive one counts down to the
 * next stop, and at zero the object makes for the stop in *arg1 -- snapping
 * to it once within one frame's travel, otherwise accelerating towards it
 * (or, flag 0x2000, along its own heading) and braking when the stopping
 * distance says so.  Speed is capped at Obj+0x1C.  Last, an object with a
 * Gear at +0x34 writes its movement along the gear's axis to every object
 * that carries the gear's id.
 *
 * WHY THIS SPELLING:
 * - The three countdowns are tested on the decremented value itself (`sh`,
 *   then sll/sra or sll of the same register): `if (--x == K)`.  A separate
 *   `x--; if (x == K)` reloads the member (446/469 with the item below).
 * - `act.unk74 = 0.0f;` is a statement of its own ahead of the chain that
 *   copies it into the velocity: the ROM stores `$zero` and loads the float
 *   back.  As the innermost link of the chain the zero is one register.
 * - `speed * sinf(angle)`: the path pointer is loaded before the call and
 *   its member after.  This cc1 treats sinf/cosf as built-ins, so
 *   preexpand_calls leaves them where they stand and the left operand is
 *   still an unloaded MEM when the call is emitted.
 * - The speed clamp is func_8017D0FC's, statement for statement. */
void func_8017A6B8(Obj *o, Vec3f *arg1) {
    Vec3f sp10;
    Vec3f sp20;
    Obj *q;
    s32 moving;
    f32 dsq;
    f32 stop;

    o->act.unk58.x *= o->act.unk70;
    o->act.unk58.y *= o->act.unk70;
    o->act.unk58.z *= o->act.unk70;
    moving = 1;
    if (o->unk38 != NULL && o->unk38->unk55 >= 2) {
        if (o->unk38->unk50 >= -9 && o->unk38->unk50 <= -4) {
            if (D_8029F978.unkD8->unk178[0] == o) {
                o->unk38->unk50 = -4;
            } else {
                if (--o->unk38->unk50 == -10) {
                    o->unk38->unk50 = 1;
                }
            }
        }
        if (o->unk38->unk50 >= -15 && o->unk38->unk50 <= -10) {
            if (D_802902D8.unkD8->unk178[0] == o) {
                o->unk38->unk50 = -10;
            } else {
                if (--o->unk38->unk50 == -16) {
                    o->unk38->unk50 = 1;
                }
            }
        }
        if (o->unk38->unk50 > 0) {
            if (--o->unk38->unk50 == 0) {
                o->unk38->unk56 = (o->unk38->unk56 + o->unk38->unk55 + o->unk38->unk54) % o->unk38->unk55;
            }
        } else if (o->unk38->unk50 == 0 && (!(o->unk14 & 0x1000) || o->unk2C->unk38.y == o->unk2C->unk5C.y || (o->unk14 & 0x2000))) {
            if (o->unk20 != NULL) {
                sp10.x = o->act.unk34.x - o->unk20->act.unk34.x;
                sp10.y = o->act.unk34.y - o->unk20->act.unk34.y;
                sp10.z = o->act.unk34.z - o->unk20->act.unk34.z;
            } else {
                sp10 = o->act.unk34;
            }
            sp20.x = arg1->x - sp10.x;
            sp20.y = arg1->y - sp10.y;
            sp20.z = arg1->z - sp10.z;
            dsq = sp20.x * sp20.x + sp20.y * sp20.y + sp20.z * sp20.z;
            if (dsq <= o->act.unk74 * o->act.unk74) {
                if (!(o->unk14 & 0x2000)) {
                    moving = 0;
                    if (o->unk20 != NULL) {
                        o->act.unk34.x = arg1->x + o->unk20->act.unk34.x;
                        o->act.unk34.y = arg1->y + o->unk20->act.unk34.y;
                        o->act.unk34.z = arg1->z + o->unk20->act.unk34.z;
                    } else {
                        o->act.unk34 = *arg1;
                    }
                    o->act.unk58 = D_801ED3C4;
                    o->act.unk74 = 0.0f;
                }
                o->unk38->unk50 = o->unk38->stops[o->unk38->unk56]->unk0C;
                o->unk38->unk57 = o->unk38->unk56;
                if (o->unk38->stops[o->unk38->unk57]->unk16 != 0) {
                    func_80178134(o->unk38->stops[o->unk38->unk57]->unk16, &o->act.unk34, o->unk38->stops[o->unk38->unk57]->unk12, o->unk38->stops[o->unk38->unk57]->unk14);
                }
                if (o->unk14 & 0x1000) {
                    o->unk2C->unk5C.y = func_801496C8(func_80147460(o->act.unk34.x - o->unk38->stops[(o->unk38->unk56 + o->unk38->unk55 + o->unk38->unk54) % o->unk38->unk55]->pos.x, o->act.unk34.z - o->unk38->stops[(o->unk38->unk56 + o->unk38->unk55 + o->unk38->unk54) % o->unk38->unk55]->pos.z));
                }
                if (o->unk14 & 0x20) {
                    if (o->unk38->unk57 == 0 || o->unk38->unk57 == o->unk38->unk55 - 1) {
                        o->unk38->unk54 = -o->unk38->unk54;
                    }
                }
                if ((o->unk78 & 2) || (o->unk38->unk57 == 0 && (o->unk78 & 1))) {
                    o->unk78 |= 0x800;
                }
            }
            if (moving) {
                if (o->unk78 & 0x800) {
                    o->act.unk74 = 0.0f;
                    o->act.unk58.x = o->act.unk58.y = o->act.unk58.z = o->act.unk74;
                } else {
                    if (o->unk14 & 0x2000) {
                        o->act.unk58.x -= o->unk38->unk58 * sinf(o->unk2C->unk38.y);
                        o->act.unk58.y += o->unk38->unk58 * sinf(o->unk2C->unk38.x);
                        o->act.unk58.z -= o->unk38->unk58 * cosf(o->unk2C->unk38.y);
                    } else {
                        stop = (o->unk38->unk58 + o->act.unk74) * o->act.unk74 / (o->unk38->unk58 + o->unk38->unk58);
                        func_80149568(&sp20);
                        if (dsq < stop * stop) {
                            if (o->unk38->unk58 < o->act.unk74) {
                                func_80148D0C(&o->act.unk58, &sp20, -o->unk38->unk58);
                            }
                        } else {
                            func_80148D0C(&o->act.unk58, &sp20, o->unk38->unk58);
                        }
                    }
                    o->act.unk74 = sqrtf(o->act.unk58.x * o->act.unk58.x + o->act.unk58.y * o->act.unk58.y + o->act.unk58.z * o->act.unk58.z);
                    if (o->unk1C < o->act.unk74) {
                        o->act.unk58.x = o->act.unk58.x * (o->unk1C / o->act.unk74);
                        o->act.unk58.y = o->act.unk58.y * (o->unk1C / o->act.unk74);
                        o->act.unk58.z = o->act.unk58.z * (o->unk1C / o->act.unk74);
                        o->act.unk74 = o->unk1C;
                    }
                }
            }
        } else if (o->unk38->unk50 == -100) {
            o->unk38->unk50--;
        }
    } else {
        o->act.unk74 = sqrtf(o->act.unk58.x * o->act.unk58.x + o->act.unk58.y * o->act.unk58.y + o->act.unk58.z * o->act.unk58.z);
    }
    if (o->unk34 != NULL && o->unk34->unk20 != 0.0f) {
        for (q = func_8017DBD8(&D_802904D0.sentinel, o->unk34->unk24); q != NULL; q = func_8017DBD8(q, o->unk34->unk24)) {
            q->unk2C->unk00 = (o->act.unk58.x * o->unk34->unk28.x + o->act.unk58.y * o->unk34->unk28.y + o->act.unk58.z * o->unk34->unk28.z) * o->unk34->unk20;
        }
    }
}

/* Carry an object along with the object it is attached to (Obj+0x20, a
 * chain): add each ancestor's movement this frame to its position, remember
 * the position and the angles for next frame, and, if the parent turned,
 * turn the velocity, the offset from the parent and (with flag 0x40) the
 * object's own angles by the same amount.  *arg1 gets the path stop being
 * made for, turned likewise; func_8017A6B8 steers by it.
 *
 * `par = o->unk20` after the walk is a statement of its own.  The ROM's
 * entry test branches past that reload (it would be redundant there), which
 * is reorg threading the branch over an insn it can prove does nothing on
 * that path, not a second copy of the loop in the source. */
void func_8017AE0C(Obj *o, Vec3f *arg1) {
    Vec3f sp10;
    Obj *par;
    s32 i;
    s32 axis;

    o->act.unk4C = o->act.unk34;
    for (par = o->unk20; par != NULL; par = par->unk20) {
        for (i = 0; i < 3; i++) {
            (&o->act.unk34.x)[i] += (&par->act.unk34.x)[i] - (&par->act.unk40.x)[i];
        }
    }
    par = o->unk20;
    o->act.unk40 = o->act.unk34;
    if (o->unk2C != NULL) {
        o->unk2C->unk44 = o->unk2C->unk38;
    }
    if (o->unk38 != NULL && o->unk38->unk55 >= 2) {
        *arg1 = o->unk38->stops[o->unk38->unk56]->pos;
    }
    if (par == NULL) {
        return;
    }
    if (par->unk2C == NULL) {
        return;
    }
    if (par->unk2C->unk38.y - par->unk2C->unk44.y != 0.0f) {
        func_801490AC(&o->act.unk58, &o->act.unk58, par->unk2C->unk38.y - par->unk2C->unk44.y);
    } else if (par->unk2C->unk38.x - par->unk2C->unk44.x != 0.0f) {
        func_8014915C(&o->act.unk58, &o->act.unk58, par->unk2C->unk38.x - par->unk2C->unk44.x, 0);
    } else if (par->unk2C->unk38.z - par->unk2C->unk44.z != 0.0f) {
        func_8014915C(&o->act.unk58, &o->act.unk58, par->unk2C->unk38.z - par->unk2C->unk44.z, 2);
    }
    axis = 10;
    for (i = 0; i < 3; i++) {
        if ((o->unk14 & 0x40) && par->unk2C != NULL && (&par->unk2C->unk38.x)[i] != (&par->unk2C->unk44.x)[i]) {
            (&o->unk2C->unk38.x)[i] = func_801496C8((&o->unk2C->unk38.x)[i] + (&par->unk2C->unk38.x)[i] - (&par->unk2C->unk44.x)[i]);
            (&o->unk2C->unk5C.x)[i] = func_801496C8((&o->unk2C->unk38.x)[i] + (&par->unk2C->unk38.x)[i] - (&par->unk2C->unk44.x)[i]);
        }
        if (par->unk2C->unk04[i] != 0) {
            axis = i;
        }
    }
    if (axis == 10) {
        return;
    }
    sp10.x = o->act.unk34.x - par->act.unk34.x;
    sp10.y = o->act.unk34.y - par->act.unk34.y;
    sp10.z = o->act.unk34.z - par->act.unk34.z;
    func_8014915C(&sp10, &sp10, (&par->unk2C->unk38.x)[axis] - (&par->unk2C->unk44.x)[axis], axis);
    o->act.unk34.x = par->act.unk34.x + sp10.x;
    o->act.unk34.y = par->act.unk34.y + sp10.y;
    o->act.unk34.z = par->act.unk34.z + sp10.z;
    if (o->unk38 != NULL && o->unk38->unk55 >= 2) {
        func_8014915C(arg1, &o->unk38->stops[o->unk38->unk56]->pos, (&par->unk2C->unk38.x)[axis], axis);
    }
}

/* The object's rotation.  Two housekeeping blocks first: with 0x4000 in
 * act.unk28 the per-frame turn held as an axis and angle in act.unkAC is
 * applied to the orientation and its angle decays by the Spin's unk6C; with
 * flag 0x10000 the orientation is eased back towards the identity (snapped
 * to D_801ED3D0 once w passes 0.99995).  Then, for each axis the Spin turns
 * about, the stop logic: with unk0C stops round the circle the object halts
 * when it comes within one step of the next one (from below or from above,
 * by the sign of the speed), and with an arc it reverses at either end.  A
 * halt reloads the countdown, zeroes the turn and plays the stop sound;
 * flags 2 and 1 in Obj+0x7A make it final.  While the countdown is zero, or
 * running up from -9, the turn applied is the speed; below -9 it waits for
 * the object's path to reach stop number -unk0E / 10.
 *
 * WHY THIS SPELLING:
 * - `unk0C == 1 && unk0E == 0` is the ROM's one word load masked with
 *   0xFF00FFFF: fold merges the tests of the adjacent byte and halfword.
 * - `x < ABS(speed)` is the distributed form the ROM has (the compare in
 *   both arms of the sign test), the same macro as func_8017D21C.
 * - The two stop angles are written out in full in both arms of the sign
 *   test; the ROM shares only the `+ unk30` tail, which is cross-jumping.
 * - The turn is stored in two places (after the `++`, and for a zero
 *   countdown): the zero arm stores through the Spin pointer the test
 *   loaded, the other reloads it past the `sh`. */
void func_8017B178(Obj *o) {
    Quat sp10;
    Quat sp20;
    Quat sp30;
    s32 i;
    f32 a;
    f32 b;
    f32 d;

    if (o->act.unk28 & 0x4000) {
        func_80148C3C(&sp10, &o->act.unkAC);
        func_801488C0(&o->act.unk9C, &sp10, &o->act.unk9C);
        o->act.unkAC.w *= o->unk2C->unk6C;
    }
    if (o->unk14 & 0x10000) {
        func_801489F0(&sp20, &o->act.unk9C);
        if (o->act.unk9C.w > 0.99995) {
            o->act.unk9C = D_801ED3D0;
            o->act.unkAC.w = 0.0f;
        } else {
            if (sp20.w > o->unk2C->unk28) {
                o->act.unkAC.w = 0.0f;
            }
            sp20.w = -(o->unk2C->unk1C * sp20.w) / o->unk2C->unk28;
            func_80148C3C(&sp30, &sp20);
            func_801488C0(&o->act.unk9C, &sp30, &o->act.unk9C);
            func_801489F0(&sp20, &o->act.unk9C);
        }
    }
    if (o->unk2C != NULL && o->unk2C->unk00 != 0.0f) {
        for (i = 0; i < 3; i++) {
            if (o->unk2C->unk04[i] != 0) {
                if (o->unk2C->unk0E > 0) {
                    o->unk2C->unk0E--;
                    if (o->unk2C->unk0C == 1 && o->unk2C->unk0E == 0) {
                        o->unk2C->unk0E = -2;
                    }
                } else if (o->unk2C->unk0E == 0) {
                    if (o->unk2C->unk0C != 0) {
                        a = func_801496C8((&o->unk2C->unk38.x)[i]);
                        if (o->unk2C->unk00 < 0.0f) {
                            b = func_801496C8(6.283185308 - o->unk2C->unk0D * 6.283185308 / o->unk2C->unk0C + o->unk2C->unk30);
                        } else {
                            b = func_801496C8(o->unk2C->unk0D * 6.283185308 / o->unk2C->unk0C + o->unk2C->unk30);
                        }
                        d = func_8014944C(a, b);
                        if (d < ABS(o->unk2C->unk00)) {
                            o->unk2C->unk0E = o->unk2C->unk0A;
                            (&o->unk2C->unk50.x)[i] = 0.0f;
                            if (d < 0.0001) {
                                (&o->unk2C->unk38.x)[i] = b;
                            }
                            if ((o->unk7A & 2) || (o->unk2C->unk0D == 0 && (o->unk7A & 1))) {
                                o->unk2C->unk00 = 0.0f;
                                (&o->unk2C->unk38.x)[i] = b;
                            }
                            o->unk2C->unk0D = (o->unk2C->unk0D + 1) % o->unk2C->unk0C;
                            if (o->unk2C->slot.unk12 == 0 && o->unk2C->unk96 != 0) {
                                func_80178134(o->unk2C->unk96, &o->act.unk34, o->unk2C->unk92, o->unk2C->unk94);
                            }
                        }
                    } else if (o->unk2C->unk14 != 0.0f) {
                        if (o->unk2C->unk00 < 0.0f) {
                            a = func_801496C8((&o->unk2C->unk38.x)[i] - o->unk2C->unk30);
                        } else {
                            a = func_801496C8(o->unk2C->unk30 - (&o->unk2C->unk38.x)[i]);
                        }
                        if (func_8014944C(a, o->unk2C->unk14) < ABS(o->unk2C->unk00) || func_8014944C(6.283185308 - o->unk2C->unk14, a) < ABS(o->unk2C->unk00)) {
                            o->unk2C->unk0E = o->unk2C->unk0A;
                            o->unk2C->unk00 = -o->unk2C->unk00;
                            (&o->unk2C->unk50.x)[i] = 0.0f;
                            if ((o->unk7A & 2) || (o->unk2C->unk0D == 1 && (o->unk7A & 1))) {
                                o->unk2C->unk00 = 0.0f;
                            }
                            func_80178704(&o->unk2C->slot);
                            if (o->unk2C->unk96 != 0) {
                                func_80178134(o->unk2C->unk96, &o->act.unk34, o->unk2C->unk92, o->unk2C->unk94);
                            }
                        }
                    }
                }
                if (o->unk2C->unk0E <= 0) {
                    if (o->unk2C->unk0E < 0) {
                        if (o->unk2C->unk0E >= -9) {
                            o->unk2C->unk0E++;
                            (&o->unk2C->unk50.x)[i] = o->unk2C->unk00;
                        } else if (o->unk38 != NULL && o->unk38->unk57 == -o->unk2C->unk0E / 10 && o->unk38->unk56 == o->unk38->unk57) {
                            o->unk2C->unk0E = 1;
                        }
                    } else {
                        (&o->unk2C->unk50.x)[i] = o->unk2C->unk00;
                    }
                }
            }
        }
    }
}

/* Carry the object round its circle (Obj+0x28).  The sound first: the
 * moving sound while the countdown is zero, fading out and followed by the
 * stop sound while it is not.  Then the two coordinates that are not the
 * circle's axis, relative to the centre (and to the parent), give the
 * radius -- and on the game's first frame the starting angle.  The stop
 * logic is func_8017B178's, on the angle swept from unk14: equal stops or an
 * arc, the countdown reloaded and the velocity zeroed at each, flags 2 and
 * 1 in Obj+0x7C making it final.  Last the angle advances by the speed
 * (backwards about the y axis) and the velocity is set to what takes the
 * object to its new place on the circle.
 *
 * WHY THIS SPELLING:
 * - sp18 is two floats, not three: the frame has 0x18 bytes of locals with
 *   it and 0x20 with a three-float array or a Vec3f.
 * - The first loop tests `== 0` with the axis in the else arm (the ROM's
 *   `bnel` takes `axis = i` in its slot); the other way round costs a jump.
 * - The angle difference is a call in each of the four arms.  The ROM keeps
 *   two copies of `ang - unk14` and one of `unk14 - ang`, which is what
 *   cross-jumping leaves of four.
 * - With no parent the velocity is stored and then added to (two `swc1`
 *   to the same word in the ROM); with one it is a single expression. */
void func_8017B780(Obj *o) {
    f32 sp18[2];
    Obj *par = o->unk20;
    s32 i;
    s32 j;
    s32 axis;
    f32 r;
    f32 ang;
    f32 a;

    if (o->unk28 == NULL) {
        return;
    }
    if (o->unk28->unk0A != 0) {
        if (o->unk28->slot.handle != 0) {
            func_80178760(&o->unk28->slot);
            o->unk28->slot.unk04 -= 0x3C;
            if (o->unk28->slot.unk04 <= 0) {
                func_80178704(&o->unk28->slot);
                if (o->unk28->unk4A != 0) {
                    func_80178134(o->unk28->unk4A, &o->act.unk34, o->unk28->unk46, o->unk28->unk48);
                }
            }
        }
    } else if (o->unk28->slot.unk12 != 0) {
        if (o->unk28->slot.handle == 0) {
            func_801785E0(&o->unk28->slot, o->unk28->slot.unk12, o->unk28->slot.unk0C, &o->act.unk34, o->unk28->slot.unk10);
        } else {
            func_80178760(&o->unk28->slot);
        }
    }
    axis = 10;
    if (o->unk28->unk00 == 0.0f) {
        return;
    }
    j = 0;
    for (i = 0; i < 3; i++) {
        if (o->unk28->unk04[i] == 0) {
            sp18[j] = (&o->act.unk34.x)[i] - (&o->unk28->unk18.x)[i];
            if (par != NULL) {
                sp18[j] -= (&par->act.unk34.x)[i];
            }
            j++;
        } else {
            axis = i;
        }
    }
    r = sqrtf(sp18[0] * sp18[0] + sp18[1] * sp18[1]);
    if (D_802004E0 == 0) {
        ang = func_80147460(sp18[1], sp18[0]);
        o->unk28->unk14 = o->unk28->unk24 = ang;
    } else {
        ang = o->unk28->unk24;
    }
    if (o->unk28->unk0A > 0) {
        o->unk28->unk0A--;
        if (o->unk28->unk0C == 1 && o->unk28->unk0A == 0) {
            o->unk28->unk0A = -2;
        }
    } else if (o->unk28->unk0A == 0) {
        if (o->unk28->unk04[1] != 0) {
            if (o->unk28->unk00 < 0.0f) {
                a = func_801496C8(ang - o->unk28->unk14);
            } else {
                a = func_801496C8(o->unk28->unk14 - ang);
            }
        } else {
            if (o->unk28->unk00 > 0.0f) {
                a = func_801496C8(ang - o->unk28->unk14);
            } else {
                a = func_801496C8(o->unk28->unk14 - ang);
            }
        }
        if (o->unk28->unk0C != 0) {
            if (func_8014944C(a, o->unk28->unk0D * 6.283185308 / o->unk28->unk0C) < ABS(o->unk28->unk00)) {
                o->unk28->unk0A = o->unk28->unk08;
                o->act.unk58 = D_801ED3C4;
                o->unk28->unk0D = (o->unk28->unk0D + 1) % o->unk28->unk0C;
                if ((o->unk7C & 2) || (o->unk28->unk0D == 1 && (o->unk7C & 1))) {
                    o->unk28->unk00 = 0.0f;
                }
            }
        } else if (o->unk28->unk10 != 0.0f) {
            if (func_8014944C(a, o->unk28->unk10) < ABS(o->unk28->unk00) || func_8014944C(6.283185308 - o->unk28->unk10, a) < ABS(o->unk28->unk00)) {
                o->unk28->unk0A = o->unk28->unk08;
                o->unk28->unk00 = -o->unk28->unk00;
                o->act.unk58 = D_801ED3C4;
                if ((o->unk7C & 2) || (o->unk28->unk0D == 1 && (o->unk7C & 1))) {
                    o->unk28->unk00 = 0.0f;
                }
            }
        }
    }
    if (o->unk28->unk0A > 0) {
        return;
    }
    if (o->unk28->unk0A < 0) {
        o->unk28->unk0A++;
    }
    if (axis == 1) {
        o->unk28->unk24 -= o->unk28->unk00;
    } else {
        o->unk28->unk24 += o->unk28->unk00;
    }
    o->unk28->unk24 = func_801496C8(o->unk28->unk24);
    sp18[0] = r * cosf(o->unk28->unk24);
    sp18[1] = r * sinf(o->unk28->unk24);
    if (par != NULL) {
        j = 0;
        for (i = 0; i < 3; i++) {
            if (o->unk28->unk04[i] == 0) {
                (&o->act.unk58.x)[i] = sp18[j] + (&o->unk28->unk18.x)[i] - (&o->act.unk40.x)[i] + (&par->act.unk34.x)[i];
                j++;
            }
        }
    } else {
        j = 0;
        for (i = 0; i < 3; i++) {
            if (o->unk28->unk04[i] == 0) {
                (&o->act.unk58.x)[i] = (&o->unk28->unk18.x)[i] - (&o->act.unk40.x)[i];
                (&o->act.unk58.x)[i] += sp18[j];
                j++;
            }
        }
    }
}

/* Move the object by its velocity.  An object with flag 1 in act.unk28
 * first probes the ground (func_8015B524) under the four corners of its
 * footprint, each pulled in by 0.1: if every probe is further down than its
 * half height plus D_801EFC84 (or finds nothing, -1) it is in the air and
 * falls at 1.5 times gravity; otherwise it bounces, the vertical speed
 * reversed and scaled by 0.7.  After the move the position, taken relative
 * to the parent if there is one, is kept inside the box at Obj+0x44 on each
 * axis whose extent is not negative, and the velocity on a clamped axis is
 * zeroed.
 *
 * WHY THIS SPELLING:
 * - The corner probes change one coordinate at a time, so sp10 carries the
 *   other from the previous probe; each test is `a || b` on two float
 *   compares, which fold turns into the ROM's two flags and an `or`.
 * - `lim` is computed first and sp10.y is assigned ahead of sp10.x (the ROM
 *   loads the half height before its first store to sp10).  Twelve orders
 *   of the five opening statements were built; this is the only one that is
 *   the ROM's (the next best, y / lim / x / z, is 225/235), and it is also
 *   what puts `par` in $s2 and &sp20 in $s3.
 * - In the clamp loop `-=` and `+=` on the value just stored are what keep
 *   it in one register across the `par` test.  The second parent access is
 *   indexed (`addu $v0,$a1,$s2`) where the first walks a pointer; that is
 *   loop.c's own choice between two givs, with the source the same. */
void func_8017BDD0(Obj *o) {
    Vec3f sp10;
    Poly *sp20;
    Obj *sp24;
    Obj *par = o->unk20;
    s32 i;
    s32 hit;
    f32 lim;
    f32 h;

    if (o->act.unk28 & 1) {
        lim = o->unk08.y + D_801EFC84;
        sp10.y = o->act.unk34.y;
        sp10.x = o->act.unk34.x + o->unk08.x - 0.1;
        sp10.z = o->act.unk34.z + o->unk08.z - 0.1;
        hit = 0;
        h = func_8015B524(&sp10, &sp20, &sp24, NULL);
        if (h > lim || h == -1.0f) {
            sp10.x = o->act.unk34.x - o->unk08.x + 0.1;
            h = func_8015B524(&sp10, &sp20, &sp24, NULL);
            if (h > lim || h == -1.0f) {
                sp10.z = o->act.unk34.z - o->unk08.z + 0.1;
                h = func_8015B524(&sp10, &sp20, &sp24, NULL);
                if (h > lim || h == -1.0f) {
                    sp10.x = o->act.unk34.x + o->unk08.x - 0.1;
                    h = func_8015B524(&sp10, &sp20, &sp24, NULL);
                    if (h > lim || h == -1.0f) {
                        o->act.unk58.y -= D_801ED680 * 1.5;
                        hit = 1;
                    }
                }
            }
        }
        if (!hit) {
            o->act.unk58.y = -o->act.unk58.y * 0.7;
        }
    }
    for (i = 0; i < 3; i++) {
        (&o->act.unk34.x)[i] += (&o->act.unk58.x)[i];
    }
    if (o->unk44 != NULL) {
        for (i = 0; i < 3; i++) {
            if ((&o->unk44->size.x)[i] >= 0.0f) {
                (&sp10.x)[i] = (&o->act.unk34.x)[i];
                if (par != NULL) {
                    (&sp10.x)[i] -= (&par->act.unk34.x)[i];
                }
                if ((&sp10.x)[i] < (&o->unk44->pos.x)[i]) {
                    (&sp10.x)[i] = (&o->unk44->pos.x)[i];
                    (&o->act.unk58.x)[i] = 0.0f;
                } else if ((&sp10.x)[i] > (&o->unk44->pos.x)[i] + (&o->unk44->size.x)[i]) {
                    (&sp10.x)[i] = (&o->unk44->pos.x)[i] + (&o->unk44->size.x)[i];
                    (&o->act.unk58.x)[i] = 0.0f;
                }
                (&o->act.unk34.x)[i] = (&sp10.x)[i];
                if (par != NULL) {
                    (&o->act.unk34.x)[i] += (&par->act.unk34.x)[i];
                }
            }
        }
    }
}

/* An object's rotation, axis by axis: everything that changes the turn a
 * Spin applies (unk50) and then applies it to the angles (unk38).
 *
 * Flags 0x800 / 0x400 make the object face the second actor / the player
 * (the y angle sought).  Then for each axis: the turn is limited to
 * +-unk2C under flag 0x10; an axis that seeks (unk68 == 1) first snaps its
 * goal to the nearest of unk08 equal positions, then accelerates towards it
 * the short way round by at most `acc` a frame, and stops on it when it is
 * within 0.01 or slower than `acc`; past unk24 from the goal the turn grows
 * by 1.3 and the acceleration is switched off.  A spring (unk18) pulls the
 * angle back to zero, drawing a Trail segment if the object has one.  The
 * angle is advanced and wrapped, and held within the limits either side of
 * unk30 -- reaching a limit that is the full unk28 ends the seeking and
 * plays the stop sound.  The turn is damped by unk6C and zeroed below
 * 0.0005.  Last, the Gear couplings pass the turn on to other objects.
 * After the three axes an object flying along its path (flag 0x2000) sets
 * its goals to head for the next stop and bank into the turn, and the
 * moving sound runs while any axis turned.
 *
 * WHY THIS SPELLING:
 * - `tgt` is cleared ahead of the guard: the ROM has the zero in the guard
 *   branch's delay slot (863 LCS and a word long with it after the guard).
 *   As an initialiser or as a statement there is byte-identical.
 * - The acceleration is `+= MIN(d, acc)` / `-= MIN(d, acc)`: one load of
 *   the turn ahead of the compare and the add or subtract in each arm,
 *   which is fold distributing the operator over the conditional.
 * - The wrap is two conditional expressions, not two `if`s: the second
 *   builds its result in $f0 and copies it to d ($f20) at the join, which
 *   is what a conditional whose target appears in its own arms expands to
 *   (848/865 with both as `if`, 854 with only the first).
 * - `a`, the snap's intermediate angle, is not `d`: it never leaves $f0.
 * - `n`: the path's stop index is read once and kept ($v1) across the three
 *   stores to sp18, which a byte member re-read through the pointer is not
 *   (854 LCS and four words long).  s32 and u8 are byte-identical.
 * - The two limit blocks are written out twice; the ROM has both copies.
 * - The 2.0f handed to func_80148D0C twice sits in $f20 across the first
 *   call; that is cse keeping one constant, d being dead there. */
void func_8017C17C(Obj *o) {
    Vec3f sp18;
    Vec3f sp28;
    Vec3f sp38;
    Actor *tgt = NULL;
    Obj *q;
    s32 i;
    s32 n;
    f32 moving;
    f32 a;
    f32 d;
    f32 acc;
    f32 lim;

    if (o->unk2C == NULL) {
        return;
    }
    moving = 0.0f;
    if (o->unk14 & 0x800) {
        tgt = &D_8029F978;
    } else if (o->unk14 & 0x400) {
        tgt = &D_802902D8;
    }
    if (tgt != NULL) {
        o->unk2C->unk5C.y = func_801496C8(func_80147460(tgt->unk34.x - o->act.unk34.x, tgt->unk34.z - o->act.unk34.z));
    }
    for (i = 0; i < 3; i++) {
        if ((&o->unk2C->unk50.x)[i] != 0.0f) {
            moving = (&o->unk2C->unk50.x)[i];
        }
        if (o->unk14 & 0x10) {
            if ((&o->unk2C->unk50.x)[i] > o->unk2C->unk2C) {
                (&o->unk2C->unk50.x)[i] = o->unk2C->unk2C;
            }
            if ((&o->unk2C->unk50.x)[i] < -o->unk2C->unk2C) {
                (&o->unk2C->unk50.x)[i] = -o->unk2C->unk2C;
            }
        }
        if (o->unk2C->unk68[i] == 1) {
            if (o->unk2C->unk08 >= 2) {
                a = func_801496C8((&o->unk2C->unk38.x)[i] - o->unk2C->unk30 + 3.141592654 / o->unk2C->unk08);
                (&o->unk2C->unk5C.x)[i] = func_801496C8((s32)(o->unk2C->unk08 * a / 6.283185308) * 3.141592654 * 2.0 / o->unk2C->unk08 + o->unk2C->unk30);
            }
            d = func_8014944C((&o->unk2C->unk38.x)[i], (&o->unk2C->unk5C.x)[i]);
            if (i == 2 && (o->unk14 & 0x2000)) {
                acc = o->unk2C->unk34 * 0.002;
            } else {
                acc = o->unk2C->unk1C;
            }
            if (acc != 0.0f) {
                if (ABS(d) <= 0.01) {
                    (&o->unk2C->unk38.x)[i] = (&o->unk2C->unk5C.x)[i];
                    (&o->unk2C->unk50.x)[i] *= 0.8;
                } else if ((&o->unk2C->unk38.x)[i] < (&o->unk2C->unk5C.x)[i] - acc) {
                    if ((&o->unk2C->unk5C.x)[i] - (&o->unk2C->unk38.x)[i] > 3.141592654 - acc) {
                        (&o->unk2C->unk50.x)[i] -= MIN(d, acc);
                    } else {
                        (&o->unk2C->unk50.x)[i] += MIN(d, acc);
                    }
                } else if ((&o->unk2C->unk38.x)[i] > (&o->unk2C->unk5C.x)[i] + acc) {
                    if ((&o->unk2C->unk38.x)[i] - (&o->unk2C->unk5C.x)[i] > acc + 3.141592654) {
                        (&o->unk2C->unk50.x)[i] += MIN(d, acc);
                    } else {
                        (&o->unk2C->unk50.x)[i] -= MIN(d, acc);
                    }
                } else if (!(o->unk14 & 0x10)) {
                    if (o->unk2C->unk6C == 1.0f || ABS((&o->unk2C->unk50.x)[i]) <= acc) {
                        (&o->unk2C->unk38.x)[i] = (&o->unk2C->unk5C.x)[i];
                        (&o->unk2C->unk50.x)[i] = 0.0f;
                    }
                }
            }
            if (o->unk2C->unk24 != 0.0f && d > o->unk2C->unk24) {
                (&o->unk2C->unk50.x)[i] *= 1.3;
                o->unk2C->unk1C = 0.0f;
            }
        }
        o->unk2C->unk20++;
        if (o->unk2C->unk18 != 0.0f && o->unk2C->unk04[i] != 0) {
            if (o->unk58 != NULL) {
                sp18.x = 0.0f;
                sp18.y = -o->unk08.y;
                sp18.z = 0.0f;
                func_8014915C(&sp18, &sp18, (&o->unk2C->unk38.x)[i], i);
                sp28 = sp18;
                sp28.x *= o->unk58->unk578;
                sp28.y *= o->unk58->unk578;
                sp28.z *= o->unk58->unk578;
                sp18.x += o->act.unk34.x;
                sp18.y += o->act.unk34.y;
                sp18.z += o->act.unk34.z;
                sp28.x += o->act.unk34.x;
                sp28.y += o->act.unk34.y;
                sp28.z += o->act.unk34.z;
                sp38.x = sp18.x - D_8028F8E0.unk34.x;
                sp38.y = sp18.y - D_8028F8E0.unk34.y;
                sp38.z = sp18.z - D_8028F8E0.unk34.z;
                func_80149568(&sp38);
                func_80148D0C(&sp18, &sp38, 2.0f);
                func_80148D0C(&sp28, &sp38, 2.0f);
                func_801BA700(o->unk58, &sp18, &sp28);
            }
            (&o->unk2C->unk50.x)[i] -= func_801494CC((&o->unk2C->unk38.x)[i], 0.0f) / o->unk2C->unk18;
        }
        (&o->unk2C->unk38.x)[i] += (&o->unk2C->unk50.x)[i];
        (&o->unk2C->unk38.x)[i] = func_801496C8((&o->unk2C->unk38.x)[i]);
        if (o->unk2C->unk28 > 0.0f && o->unk2C->unk04[i] == 1) {
            d = ((&o->unk2C->unk38.x)[i] > 3.141592654) ? (&o->unk2C->unk38.x)[i] - 6.283185308 : (&o->unk2C->unk38.x)[i];
            d = (d < -3.141592654) ? d + 6.283185308 : d;
            if (o->unk2C->unk10 & 1) {
                lim = o->unk2C->unk28;
            } else {
                lim = o->unk2C->unk24 * 4.0f / 5.0f;
            }
            if (d > o->unk2C->unk30 + lim) {
                (&o->unk2C->unk38.x)[i] = o->unk2C->unk30 + lim;
                (&o->unk2C->unk50.x)[i] = 0.0f;
                if (o->unk2C->unk24 != 0.0f && lim == o->unk2C->unk28) {
                    o->unk14 &= ~0x10;
                    o->unk2C->unk68[i] = 0;
                    if (o->unk2C->slot.unk12 == 0 && o->unk2C->unk96 != 0) {
                        func_80178134(o->unk2C->unk96, &o->act.unk34, o->unk2C->unk92, o->unk2C->unk94);
                    }
                }
            }
            if (o->unk2C->unk10 & 2) {
                lim = o->unk2C->unk28;
            } else {
                lim = o->unk2C->unk24 * 3.0f / 5.0f;
            }
            if (d < o->unk2C->unk30 - lim - 0.0001) {
                (&o->unk2C->unk38.x)[i] = o->unk2C->unk30 - lim;
                (&o->unk2C->unk50.x)[i] = 0.0f;
                if (o->unk2C->unk24 != 0.0f && lim == o->unk2C->unk28) {
                    o->unk14 &= ~0x10;
                    o->unk2C->unk68[i] = 0;
                    if (o->unk2C->slot.unk12 == 0 && o->unk2C->unk96 != 0) {
                        func_80178134(o->unk2C->unk96, &o->act.unk34, o->unk2C->unk92, o->unk2C->unk94);
                    }
                }
            }
        }
        if (i == 2 && (o->unk14 & 0x2000)) {
            (&o->unk2C->unk50.x)[i] = 0.0f;
        } else {
            (&o->unk2C->unk50.x)[i] *= o->unk2C->unk6C;
        }
        if (ABS((&o->unk2C->unk50.x)[i]) <= 0.0005) {
            (&o->unk2C->unk50.x)[i] = 0.0f;
        }
        if (o->unk34 != NULL) {
            if (o->unk34->unk10 != 0.0f) {
                for (q = func_8017DBD8(&D_802904D0.sentinel, o->unk34->unk14); q != NULL; q = func_8017DBD8(q, o->unk34->unk14)) {
                    q->act.unk58 = o->unk34->unk00;
                    q->act.unk58.x += q->unk34->unk34.x;
                    q->act.unk58.y += q->unk34->unk34.y;
                    q->act.unk58.z += q->unk34->unk34.z;
                    q->act.unk58.x *= (&o->unk2C->unk50.x)[i] * o->unk34->unk10;
                    q->act.unk58.y *= (&o->unk2C->unk50.x)[i] * o->unk34->unk10;
                    q->act.unk58.z *= (&o->unk2C->unk50.x)[i] * o->unk34->unk10;
                }
            }
            if (o->unk34->unk18 != 0.0f) {
                for (q = func_8017DBD8(&D_802904D0.sentinel, o->unk34->unk1C); q != NULL; q = func_8017DBD8(q, o->unk34->unk1C)) {
                    q->unk2C->unk00 = (&o->unk2C->unk50.x)[i] * o->unk34->unk18;
                }
            }
        }
    }
    if (o->unk14 & 0x2000) {
        n = o->unk38->unk56;
        if (n != o->unk38->unk57 && o->unk1C != 0.0f) {
            sp18.x = o->act.unk34.x - o->unk38->stops[n]->pos.x;
            sp18.y = o->act.unk34.y - o->unk38->stops[n]->pos.y;
            sp18.z = o->act.unk34.z - o->unk38->stops[n]->pos.z;
            o->unk2C->unk5C.y = func_801496C8(func_80147460(sp18.x, sp18.z));
            o->unk2C->unk5C.x = func_801496C8(func_80147460(-sp18.y, sqrtf(sp18.x * sp18.x + sp18.z * sp18.z)));
            d = func_801494CC(o->unk2C->unk38.y, o->unk2C->unk44.y);
            if (ABS(d) >= 0.018) {
                o->unk2C->unk5C.z = func_801496C8(d * o->unk2C->unk34);
            } else {
                o->unk2C->unk5C.z = 0.0f;
            }
        } else {
            o->unk2C->unk5C.y = o->unk2C->unk38.y;
            o->unk2C->unk5C.z = 0.0f;
        }
    }
    if (moving == 0.0f) {
        if (o->unk2C->slot.handle != 0) {
            func_80178760(&o->unk2C->slot);
            o->unk2C->slot.unk04 -= 0x3C;
            if (o->unk2C->slot.unk04 <= 0) {
                func_80178704(&o->unk2C->slot);
                if (o->unk2C->unk96 != 0) {
                    func_80178134(o->unk2C->unk96, &o->act.unk34, o->unk2C->unk92, o->unk2C->unk94);
                }
            }
        }
    } else if (o->unk2C->slot.unk12 != 0) {
        if (o->unk2C->slot.handle == 0) {
            func_801785E0(&o->unk2C->slot, o->unk2C->slot.unk12, o->unk2C->slot.unk0C, &o->act.unk34, o->unk2C->slot.unk10);
        } else {
            func_80178760(&o->unk2C->slot);
        }
    }
}

/* One object's frame.  First its own sound (the slot at +0x164): it plays
 * while the object is moving -- more than half a unit this frame, or at all
 * if nothing hangs at +0x40 -- and a timed fall, if there is one, is under
 * way; otherwise it fades by 0x3C a frame and stops.  Then the collision
 * triangles if they are stale, and every per-object update in turn.
 *
 * sp28 is written and never read: the ROM stores the three differences at
 * $sp+0x28 before squaring them.  The two vectors are BLK locals and take
 * their slots in declaration order, which puts the stop position (sp18,
 * handed to func_8017AE0C and func_8017A6B8) first. */
void func_8017CF00(Obj *o) {
    Vec3f sp18;
    Vec3f sp28;
    f32 dsq;

    if (o->unk164.unk12 != 0) {
        sp28.x = o->act.unk34.x - o->act.unk40.x;
        sp28.y = o->act.unk34.y - o->act.unk40.y;
        sp28.z = o->act.unk34.z - o->act.unk40.z;
        dsq = sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z;
        if ((o->unk3C == NULL || o->unk3C->unk00 > o->unk3C->unk04) && (dsq > 0.25 || (dsq > 0.0f && o->unk40 == NULL))) {
            if (o->unk164.handle == 0) {
                if (o->act.unk26 != 0) {
                    func_801785E0(&o->unk164, o->unk164.unk12, o->unk164.unk0C, &o->act.unk34, o->unk164.unk10);
                }
            } else {
                o->unk164.unk04 = o->unk164.unk0C;
                func_80178760(&o->unk164);
            }
        } else if (o->unk164.handle != 0) {
            o->unk164.unk04 -= 0x3C;
            if (o->unk164.unk04 <= 0) {
                func_80178704(&o->unk164);
            } else {
                func_80178760(&o->unk164);
            }
        }
    }
    if (o->act.unk23 != 0 && o->unk6E < D_802004E0) {
        func_8017D7B8(o);
    }
    if (o->unk18 != 0) {
        func_801246AC(o);
    }
    if (o->act.unk28 & 0x200000) {
        func_8017D0FC(o);
    }
    func_8018AA60(o);
    func_8017A514(o);
    func_8017A38C(o);
    func_8017AE0C(o, &sp18);
    func_8017A6B8(o, &sp18);
    func_8017B178(o);
    func_8017B780(o);
    func_8017BDD0(o);
    func_8017C17C(o);
    func_8017E324(o);
}

/* Walk the collision registry (D_80299250); for every node whose box contains
 * the object's position (func_80148F10), pull the object down, hand its actor
 * to func_801B4078 and clamp its velocity (act.unk58) to the maximum speed at
 * Obj+0x1C; act.unk74 keeps the speed.
 *
 * WHY THIS SPELLING:
 * - D_801ED680 is 1.2f in main .data, referenced extern.
 * - sqrtf is a cc1 builtin: the call expands to an inline `sqrt.s` plus a
 *   NaN-path `jal sqrtf` (aliased to 0x801C4030 in hardcoded_syms.txt).
 * - The clamp stores len into unkF4 unconditionally, then inside the clamp
 *   divides unk1C by unkF4 three times (once reusing the live `len` register,
 *   twice reloaded): cc1-sn0001 at -O2 does not CSE the float divide, so the
 *   three `unk1C / unkF4` expressions each emit their own `div.s`, matching the
 *   ROM. */
void func_8017D0FC(Obj *a0) {
    ColNode *p;
    f32 len;

    for (p = D_80299250.prev; p != &D_80299250; p = p->prev) {
        if (func_80148F10(&p->box, &a0->act.unk34)) {
            a0->act.unk58.y -= D_801ED680;
            func_801B4078(p, &a0->act, 0);
            len = sqrtf(a0->act.unk58.x * a0->act.unk58.x + a0->act.unk58.y * a0->act.unk58.y + a0->act.unk58.z * a0->act.unk58.z);
            a0->act.unk74 = len;
            if (a0->unk1C < len) {
                a0->act.unk58.x = a0->act.unk58.x * (a0->unk1C / a0->act.unk74);
                a0->act.unk58.y = a0->act.unk58.y * (a0->unk1C / a0->act.unk74);
                a0->act.unk58.z = a0->act.unk58.z * (a0->unk1C / a0->act.unk74);
                a0->act.unk74 = a0->unk1C;
            }
        }
    }
}

/* Set the object's triangles up (func_8017D558), record its scale in the
 * driver's first corner, and grow its bounding radius (+0xB0) and half
 * extents (+0x08) to cover every scaled mesh vertex; then func_8015739C once
 * per triangle.
 *
 * - The scratch triangle is a whole Poly of which only the corners are
 *   written: the ROM walks it from `$sp+0x10` with the corners at 0x10 off
 *   that, and the 0x78 bytes are what the frame has room for.
 * - Each ABS is evaluated twice, once for the test and once for the store
 *   (the ROM reloads the component and repeats the compare in between).
 * - arg1 is only handed on.  The call needs func_8017D558's prototype in
 *   scope for more than the argument's width: with the float in $a1 that
 *   register is set twice in the function, which is what stops sched1
 *   promoting the last loop's `lw $a1` over the `sll` beside it. */
void func_8017D21C(Obj *o, f32 arg1) {
    Poly tri;
    MeshC *mesh;
    s32 i;
    s32 j;
    f32 len;

    if (o->unk14 & 0x84) {
        return;
    }
    func_8017D558(o, arg1);
    mesh = o->act.unkC8->unk0C->unk14;
    if (o->drv != NULL) {
        o->drv->a = o->act.unkBC;
    }
    for (i = 0; i < mesh->count; i++) {
        for (j = 0; j < 3; j++) {
            tri.v[j].x = mesh->verts[mesh->tris[i].v[j]].x;
            tri.v[j].y = mesh->verts[mesh->tris[i].v[j]].y;
            tri.v[j].z = mesh->verts[mesh->tris[i].v[j]].z;
            tri.v[j].x *= o->act.unkBC.x;
            tri.v[j].y *= o->act.unkBC.y;
            tri.v[j].z *= o->act.unkBC.z;
            len = sqrtf(tri.v[j].x * tri.v[j].x + tri.v[j].y * tri.v[j].y + tri.v[j].z * tri.v[j].z);
            if (o->act.unk30 < len) {
                o->act.unk30 = len;
            }
            if (o->unk08.x < ABS(tri.v[j].x)) {
                o->unk08.x = ABS(tri.v[j].x);
            }
            if (o->unk08.y < ABS(tri.v[j].y)) {
                o->unk08.y = ABS(tri.v[j].y);
            }
            if (o->unk08.z < ABS(tri.v[j].z)) {
                o->unk08.z = ABS(tri.v[j].z);
            }
        }
    }
    for (i = 0; i < mesh->count; i++) {
        func_8015739C(mesh->count, o->act.unkE0, i);
    }
}

/* Rebuild the object's collision triangles (act.unkE0) in world space:
 * each mesh vertex is scaled by Obj+0x13C, lifted by arg1, turned by the
 * orientation at +0x11C (func_801484F0 makes the matrix) and, once the
 * triangle's normal has been taken from its two edges, moved to the object's
 * position.  func_8015BA6C then finishes the triangle.  Skipped for objects
 * with flag 0x80 or 4; the frame it was last done is kept at +0x6E.
 *
 * The vertex is indexed afresh for each component -- cse merges the three --
 * rather than through a pointer: `verts[k].x` adds base to the scaled index
 * (`addu $v0,$v0,$a0`), a pointer temp the other way round. */
void func_8017D558(Obj *o, f32 arg1) {
    Vec3f sp10;
    Vec3f sp20;
    f32 m[16];
    MeshC *mesh;
    Poly *p;
    s32 i;
    s32 j;
    f32 x;
    f32 y;
    f32 z;

    mesh = o->act.unkC8->unk0C->unk14;
    if (o->unk14 & 0x84) {
        return;
    }
    o->unk6E = D_802004E0;
    func_801484F0(&o->act.unk9C, m);
    for (i = 0; i < mesh->count; i++) {
        p = &((Poly *)o->act.unkE0)[i];
        for (j = 0; j < 3; j++) {
            x = o->act.unkBC.x * mesh->verts[mesh->tris[i].v[j]].x;
            y = o->act.unkBC.y * mesh->verts[mesh->tris[i].v[j]].y + arg1;
            z = o->act.unkBC.z * mesh->verts[mesh->tris[i].v[j]].z;
            p->v[j].x = m[0] * x + m[4] * y + m[8] * z;
            p->v[j].y = m[1] * x + m[5] * y + m[9] * z;
            p->v[j].z = m[2] * x + m[6] * y + m[10] * z;
        }
        sp10.x = p->v[1].x - p->v[0].x;
        sp10.y = p->v[1].y - p->v[0].y;
        sp10.z = p->v[1].z - p->v[0].z;
        sp20.x = p->v[2].x - p->v[0].x;
        sp20.y = p->v[2].y - p->v[0].y;
        sp20.z = p->v[2].z - p->v[0].z;
        func_80147094(&p->n, &sp10, &sp20);
        func_80149568(&p->n);
        for (j = 0; j < 3; j++) {
            p->v[j].x += o->act.unk34.x;
            p->v[j].y += o->act.unk34.y;
            p->v[j].z += o->act.unk34.z;
        }
        func_8015BA6C(p);
    }
}

/* Bring the object's collision triangles up to date for this frame
 * (func_8017CF00 calls it when +0x6E is stale; not for flags 0x20000, 0x80
 * or 4).  An object that has no Spin and whose orientation is the identity
 * (w == 1) only needs its vertices scaled and moved and each plane's
 * distance recomputed from the normal it already has; anything else is
 * func_8017D558's rebuild through the rotation matrix, without the lift and
 * with func_8015BE58 finishing the triangle instead of func_8015BA6C.
 *
 * The first arm writes each corner three times (copy, scale, move) through
 * memory, as func_8017D21C does with its scratch triangle; the second
 * computes in registers.  Both are what the ROM does. */
void func_8017D7B8(Obj *o) {
    Vec3f sp10;
    Vec3f sp20;
    f32 m[16];
    MeshC *mesh;
    Poly *p;
    s32 i;
    s32 j;
    f32 x;
    f32 y;
    f32 z;

    mesh = o->act.unkC8->unk0C->unk14;
    if (o->unk14 & 0x20084) {
        return;
    }
    o->unk6E = D_802004E0;
    if (o->unk2C == NULL && o->act.unk9C.w == 1.0f) {
        for (i = 0; i < mesh->count; i++) {
            p = &((Poly *)o->act.unkE0)[i];
            for (j = 0; j < 3; j++) {
                p->v[j].x = mesh->verts[mesh->tris[i].v[j]].x;
                p->v[j].y = mesh->verts[mesh->tris[i].v[j]].y;
                p->v[j].z = mesh->verts[mesh->tris[i].v[j]].z;
                p->v[j].x *= o->act.unkBC.x;
                p->v[j].y *= o->act.unkBC.y;
                p->v[j].z *= o->act.unkBC.z;
                p->v[j].x += o->act.unk34.x;
                p->v[j].y += o->act.unk34.y;
                p->v[j].z += o->act.unk34.z;
            }
            p->d = -(p->v[0].x * p->n.x + p->v[0].y * p->n.y + p->v[0].z * p->n.z);
        }
    } else {
        func_801484F0(&o->act.unk9C, m);
        for (i = 0; i < mesh->count; i++) {
            p = &((Poly *)o->act.unkE0)[i];
            for (j = 0; j < 3; j++) {
                x = o->act.unkBC.x * mesh->verts[mesh->tris[i].v[j]].x;
                y = o->act.unkBC.y * mesh->verts[mesh->tris[i].v[j]].y;
                z = o->act.unkBC.z * mesh->verts[mesh->tris[i].v[j]].z;
                p->v[j].x = m[0] * x + m[4] * y + m[8] * z;
                p->v[j].y = m[1] * x + m[5] * y + m[9] * z;
                p->v[j].z = m[2] * x + m[6] * y + m[10] * z;
            }
            sp10.x = p->v[1].x - p->v[0].x;
            sp10.y = p->v[1].y - p->v[0].y;
            sp10.z = p->v[1].z - p->v[0].z;
            sp20.x = p->v[2].x - p->v[0].x;
            sp20.y = p->v[2].y - p->v[0].y;
            sp20.z = p->v[2].z - p->v[0].z;
            func_80147094(&p->n, &sp10, &sp20);
            func_80149568(&p->n);
            for (j = 0; j < 3; j++) {
                p->v[j].x += o->act.unk34.x;
                p->v[j].y += o->act.unk34.y;
                p->v[j].z += o->act.unk34.z;
            }
            func_8015BE58(p);
        }
    }
}

/* Find the object with this id.  __inline, not static: func_8017DC10 below
 * carries five open-coded copies, and other files call it.
 *
 * The key is s32 while the field is s16.  That is required, not cosmetic: an
 * s16 key would need narrowing, and the resulting sll/sra pair lands in the
 * loop-guard branch's delay slot, which stops reorg annulling the guard into
 * the ROM's `beql`.  The same mechanism is recorded in
 * notes/MAIN1F_CARVE.md. */
__inline Obj *func_8017DBA0(s32 id) {
    Obj *p;

    for (p = D_802904D0.sentinel.prev; p != &D_802904D0.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* The same search, resumed from a caller-supplied node instead of from the
 * sentinel; it still terminates on the sentinel, so both walk one list. */
Obj *func_8017DBD8(Obj *n, s32 id) {
    Obj *p;

    for (p = n->prev; p != &D_802904D0.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* Couple the rotations of the objects in each Chain (a run of consecutive
 * ids): every object pulls its neighbours on either side towards its own
 * angles, by the chain's stiffness times the angle difference
 * (func_801494CC) on each axis, and the pulls are then added to the turns
 * the Spins apply this frame -- the two ends always (scaled by 0.075 in a
 * chain of kind 1), the ones between only if their Spin's unk20 is 2 or
 * more.  The table ends at the first chain with no stiffness.
 *
 * WHY THIS SPELLING:
 * - Every search by id is func_8017DBA0, open-coded: that function is
 *   __inline (it also exists out of line, for other files).
 * - A pull's component is `(&sp10[n])->x`, not `sp10[n].x`.  The ROM adds
 *   the scaled index and the array's address as index-then-base
 *   (`addu $v0,$v0,$s7`, nine such sites); a member of an indexed element
 *   expands base-then-index (444/453) and a pointer variable holding the
 *   array is worse (406 LCS).  Pointer arithmetic on the array is what gives
 *   it, and `(sp10 + n)->x` is the same tree.  The repeated index, reloaded
 *   for each of x, y and z, reads like a three-statement vector macro taking
 *   a pointer; the ROM cannot show the macro.
 * - The neighbour's slot is `id - 1 - first` and `id + 1 - first`; fold
 *   moves the constant onto `first` (the ROM's `first + 1`, then the
 *   subtraction).  Written `id - (first + 1)` it is 441/453.
 * - The outer counter lives on the stack (0x4D4($sp)) for want of a
 *   register; nothing in the source asks for that. */
void func_8017DC10(void) {
    Vec3f sp10[100];
    Vec3f sp4C0;
    Obj *a;
    Obj *b;
    s32 i;
    s32 id;
    s32 k;

    for (i = 0; i < 10; i++) {
        if (D_80290430[i].unk08 == 0.0f) {
            break;
        }
        for (id = D_80290430[i].first; id <= D_80290430[i].last; id++) {
            sp10[id - D_80290430[i].first] = D_801ED3C4;
        }
        for (id = D_80290430[i].first; id <= D_80290430[i].last; id++) {
            a = func_8017DBA0(id);
            if (id > D_80290430[i].first) {
                b = func_8017DBA0(id - 1);
                for (k = 0; k < 3; k++) {
                    (&sp4C0.x)[k] = func_801494CC((&a->unk2C->unk38.x)[k], (&b->unk2C->unk38.x)[k]);
                }
                func_80148CC8(&sp10[id - 1 - D_80290430[i].first], &sp10[id - 1 - D_80290430[i].first], &sp4C0, D_80290430[i].unk08);
            }
            if (id < D_80290430[i].last) {
                b = func_8017DBA0(id + 1);
                for (k = 0; k < 3; k++) {
                    (&sp4C0.x)[k] = func_801494CC((&a->unk2C->unk38.x)[k], (&b->unk2C->unk38.x)[k]);
                }
                func_80148CC8(&sp10[id + 1 - D_80290430[i].first], &sp10[id + 1 - D_80290430[i].first], &sp4C0, D_80290430[i].unk08);
            }
        }
        if (D_80290430[i].unk0C == 1) {
            sp10[0].x *= 0.075;
            sp10[0].y *= 0.075;
            sp10[0].z *= 0.075;
        }
        a = func_8017DBA0(D_80290430[i].first);
        a->unk2C->unk50.x += sp10[0].x;
        a->unk2C->unk50.y += sp10[0].y;
        a->unk2C->unk50.z += sp10[0].z;
        if (D_80290430[i].unk0C == 1) {
            (&sp10[D_80290430[i].last - D_80290430[i].first])->x *= 0.075;
            (&sp10[D_80290430[i].last - D_80290430[i].first])->y *= 0.075;
            (&sp10[D_80290430[i].last - D_80290430[i].first])->z *= 0.075;
        }
        a = func_8017DBA0(D_80290430[i].last);
        a->unk2C->unk50.x += (&sp10[D_80290430[i].last - D_80290430[i].first])->x;
        a->unk2C->unk50.y += (&sp10[D_80290430[i].last - D_80290430[i].first])->y;
        a->unk2C->unk50.z += (&sp10[D_80290430[i].last - D_80290430[i].first])->z;
        for (id = D_80290430[i].first + 1; id <= D_80290430[i].last - 1; id++) {
            a = func_8017DBA0(id);
            if (a->unk2C->unk20 >= 2) {
                a->unk2C->unk50.x += (&sp10[id - D_80290430[i].first])->x;
                a->unk2C->unk50.y += (&sp10[id - D_80290430[i].first])->y;
                a->unk2C->unk50.z += (&sp10[id - D_80290430[i].first])->z;
            }
        }
    }
}

/* An object with a Port (Obj+0x54): ease its scale an eighth of the way to
 * the port's target each frame, and while it is armed watch for the second
 * actor (D_8029F978) coming within the object's radius at or below its
 * height.  When it does: six puffs flung outwards a radian apart
 * (func_801BB5C4), the port is disarmed and its target scale zeroed, the
 * object becomes D_8028FBD8.unk508, the camera actor's position is saved and
 * sound 0x118 plays.
 *
 * The counter is a u8: the ROM masks it with 0xFF for the `sltiu 6`.  The
 * 8.0f of the divide and of sp10.x is one pool entry, loaded once into
 * $f20. */
void func_8017E324(Obj *o) {
    Vec3f sp10;
    Port *t = o->unk54;
    u8 i;

    if (t == NULL) {
        return;
    }
    o->act.unkBC.x = o->act.unkBC.y = o->act.unkBC.z = o->act.unkBC.x - (o->act.unkBC.x - t->unk18) / 8.0f;
    if (t->unk14 == 0) {
        return;
    }
    if (func_80148DB0(&D_8029F978.unk34, &o->act.unk34) < o->act.unk30 && D_8029F978.unk34.y <= o->act.unk34.y && o->act.unk34.y < D_8029F978.unk40.y) {
        sp10.x = 8.0f;
        sp10.y = 0.0f;
        sp10.z = 0.0f;
        func_801490AC(&sp10, &sp10, o->unk2C->unk38.y);
        for (i = 0; i < 6; i++) {
            func_801490AC(&sp10, &sp10, 1.0f);
            func_801BB5C4(&o->act.unk34, &sp10, 2.0f);
        }
        t->unk14 = 0;
        t->unk18 = 0.0f;
        D_8028FBD8.unk508 = o;
        t->unk04 = D_8028F8E0.unk34;
        func_80178134(0x118, &D_8029F978.unk34, 0x64, 0x80);
    }
}

/* The Port sequence: what happens once func_8017E324 has made an object
 * D_8028FBD8.unk508.  The port's countdown (Port+0x02) is started elsewhere
 * at 0x41.  On that first frame the level is put into the state the
 * sequence runs in -- sounds stopped, timers and flags cleared, the camera
 * (the `Eye` at 0x8028F9C8) pointed at the object, the player (D_802902D8)
 * put under it and shrunk to nothing, the second actor (D_8029F978) parked
 * if there is one, and the scene stepped twenty frames (thirty, and nothing
 * else, on level 0x28).  Every frame after that the object throws six
 * puffs; at 0x23 the player is thrown out of it and the camera follows the
 * player again, at 0xA the second actor likewise; below 0x24 the player
 * grows back; and at zero the port is disarmed and everything is put back.
 * Not on game mode 1.
 *
 * All of the state here is members of objects other files own; each is
 * declared above with where its base comes from.
 *
 * WHY THIS SPELLING:
 * - `d`.  At 0x8017ED44 the ROM converts the pooled DOUBLE 0.05 to float at
 *   run time (`cvt.s.d $f0,$f0`, the register the division beside it has
 *   just loaded) to fill sp20, and the pool has no float 0.05 there
 *   (0x801088EC 1.257f, 0x801088F0 the double, 0x801088F8 9.0f).  A literal
 *   assigned to a float is folded to a float constant by the front end
 *   (0.05, 0.05f and (f32)0.05 were built): that is a `li.s`, one pool word
 *   more and 856/857 LCS.  So the value assigned was a double the compiler could not
 *   fold when it parsed the statement, which is a variable: a local holding
 *   0.05, read here four times.  It is at function scope (declared in the
 *   block it is 850 LCS).  Whether the three divisions read it or repeat the
 *   literal the ROM cannot say; both are byte-identical.  The evidence, with
 *   every spelling built, is in notes/code_80179810_NOTES.md section 6.
 * - `k` is one variable: the puffs' speed, then the 9.0f of the second
 *   actor's steering range.  Both are in $f20.
 * - The seven level tests are one `&&` chain; fold pairs them off into the
 *   ROM's three `and`s and a lone compare.
 * - Chained assignments store right to left, which is the order of every
 *   group of stores here (unk74 before unk70, unk84 before unk78, z before
 *   x) but one: on level 0x28 the scale is stored x, y, z (0x8017E7AC), so
 *   those are three statements.  As an `x = y = z` chain the scorer still
 *   reads 857/857, because it masks the three addresses; the linked build
 *   is 17 bytes off.  (`z = y = x = 0.5f` is the other spelling that gives
 *   the ROM's order.)
 * - `--t->unk02 == 0` tests the decremented value in its register.
 * - sp20 = (d, d, d) is copied into the player's scale as an aggregate and
 *   scaled there, where the last block assigns 0.05f to the three members
 *   directly: the ROM has the stack copy in one and not in the other. */
void func_8017E49C(void) {
    Vec3f sp20;
    Port *t;
    s32 i;
    f32 k;
    f64 d;

    if (D_801E7530[0].unk00 == 1) {
        return;
    }
    if (D_8028FBD8.unk508 == NULL) {
        return;
    }
    t = D_8028FBD8.unk508->unk54;
    if (t->unk02 == 0x41) {
        if (D_801E7530[0].unk03 != 0 && D_801E7530[0].unk01 != 0x2A) {
            D_80290188[21] = 0x46;
        }
        D_80297BEC &= ~0x20;
        func_8011BD60();
        if (D_8028FBD8.unk574[0].handle != 0) {
            func_80178704(&D_8028FBD8.unk574[0]);
        }
        func_80167604(0);
        D_802902D8.unkD8->unk70 = D_802902D8.unkD8->unk74 = 13.0f;
        D_8028F9C8.unk100 = &D_8028FBD8.unk508->act.unk34;
        D_8028F9C8.unk004.unk34 = *D_8028F9C8.unk100;
        D_8028F9C8.unk108 = &D_802902D8.unk58;
        D_8028F9C8.unk12C = 0;
        if (D_801EC740 == 0) {
            func_801364D0();
        }
        D_8029F468.unk10C = 0;
        D_8029F468.unk00 = 0;
        D_8028FBD8.unk1E = 0;
        D_802902D8.unk2C = NULL;
        if (D_801E7530[0].unk01 != 0x1C && D_801E7530[0].unk01 != 0x21 && D_801E7530[0].unk01 != 0x26 && D_801E7530[0].unk01 != 0x28 && D_801E7530[0].unk01 != 0xD && D_801E7530[0].unk01 != 0x17 && D_801E7530[0].unk01 != 0x12) {
            for (i = 0; i < D_801F0198; i++) {
                func_80191794(&D_802996E8[i], D_802996E8[i].unk2BC.x, D_802996E8[i].unk2BC.y, D_802996E8[i].unk2BC.z, D_802996E8[i].unk280, D_802996E8[i].unk2B0, D_802996E8[i].act.unk20);
            }
        }
        D_80290188[23] = D_80290188[24] = 0xF;
        D_8028F9C8.unk1C8 = 0;
        if (D_801E7530[0].unk01 == 0x28) {
            D_802902D8.unk34 = D_8028FBD8.unk508->act.unk34;
            t->unk02 = 0;
            D_802902D8.unk78[1] = D_802902D8.unk84.y = func_801496C8(D_8028FBD8.unk508->unk54->unk1C + 3.141592654);
            D_802902D8.unkBC.x = 0.5f;
            D_802902D8.unkBC.y = 0.5f;
            D_802902D8.unkBC.z = 0.5f;
            D_8028FBD8.unk508->act.unk26 = 0;
            for (i = 0; i < 0x1E; i++) {
                func_8015D020(&D_8028F8E0);
                func_80160EFC();
                func_80162FF8();
            }
            return;
        }
        func_801AE244();
        for (i = 0; i < 3; i++) {
            if (D_8028FBD8.unk540[i] != 0) {
                func_801AE204(i);
                D_8028FBD8.unk540[i] = 0;
            }
        }
        if (D_801EFCF8 != 0) {
            func_801B101C(0xA);
            D_8029F468.unk00 = 0;
        }
        D_8028FBD8.unk510 = 0;
        if (D_8029F468.unk104 != 0) {
            D_8029F468.unk104 = 1;
        }
        D_802902D8.unk28 &= ~0x4000;
        if (D_801EFCF8 != 0) {
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z = 0.0f;
        }
        D_8029F468.unk1E = 0;
        D_802902D8.unkBC.x = D_802902D8.unkBC.y = D_802902D8.unkBC.z = 0.0f;
        if (D_801EFCF8 != 0) {
            D_8029F978.unkD8->unk70 = D_8029F978.unkD8->unk74 = 0.0f;
            D_8029F978.unk30 = 0.0f;
            D_8029F978.unk34 = D_8028FBD8.unk508->act.unk34;
            D_8029F978.unk34.y += 100.0f;
            D_8028FBD8.unk1C = 0x4B;
        } else {
            D_8028FBD8.unk1C = 0x2D;
        }
        D_802902D8.unk34 = D_8028FBD8.unk508->act.unk34;
        D_802902D8.unk34.y -= D_801EEC40 * 12.0 / 0.05;
        D_8029F468.unk16 = 0;
        D_8028FBD8.unk23 = 0;
        func_80173CE8(0x41);
        D_8028F8E0.unk34 = t->unk04;
        D_8028F9C8.unk004.unk34 = D_802902D8.unk34;
        D_8028F9C8.unk004.unk34.y += D_8028F9C8.unk000 / 11.0f;
        D_8028F8E0.unk58.x = D_8028F8E0.unk58.y = D_8028F8E0.unk58.z = 0.0f;
        D_8028F9C8.unk17C = D_8028F9C8.unk184 = 0.0f;
        t->unk18 = D_801EEC40 / 0.05 * 0.8;
        D_802902D8.unk78[1] = D_802902D8.unk84.y = t->unk1C;
        for (i = 0; i < 0x14; i++) {
            func_8015D020(&D_8028F8E0);
            func_80160EFC();
            func_80162FF8();
        }
        D_8029F468.unk18 = 0;
        D_8028FBD8.unk28 = 0;
        func_801758D0(0);
    } else if (D_801E7530[0].unk01 == 0x28) {
        return;
    }
    if (t->unk02 <= 0) {
        return;
    }
    D_8029F468.unk16 = 0;
    D_8028FBD8.unk23 = 0;
    sp20.x = 8.0f;
    sp20.y = 0.0f;
    sp20.z = 0.0f;
    func_801490AC(&sp20, &sp20, D_8028FBD8.unk508->unk2C->unk38.y);
    if (t->unk02 == 0x23 || (t->unk02 == 0xA && D_801EFCF8 != 0)) {
        k = 2.0f;
    } else if (t->unk02 == 0x24 || (t->unk02 == 0xB && D_801EFCF8 != 0)) {
        k = 1.0f;
    } else {
        k = 0.5f;
    }
    if (k >= 1.0f || (D_802004E0 & 1)) {
        for (i = 0; i < 6; i++) {
            func_801490AC(&sp20, &sp20, 1.0f);
            func_801BB5C4(&D_8028FBD8.unk508->act.unk34, &sp20, k);
        }
    }
    if (t->unk02 == 0x23) {
        if (D_801EFCF8 == 0 && (D_801E7530[0].unk12 == 0 || D_801E7530[0].unk01 == 0xE)) {
            D_8028F9C8.unk100 = &D_802902D8.unk34;
            D_8028F9C8.unk108 = &D_802902D8.unk58;
            D_8028F9C8.unk174 = 5.0f;
        }
        func_80167604(2);
        D_802902D8.unk58.y = D_801ED680 * 5.0f + 3.0f;
        D_802902D8.unk90[2] = 1.257f;
        D_802902D8.unk78[2] = D_802902D8.unk84.z = 0.0f;
    }
    if (t->unk02 < 0x24) {
        for (i = 0; i < 0xF; i++) {
            func_8018D39C(i);
        }
        d = 0.05;
        sp20.x = sp20.y = sp20.z = d;
        D_802902D8.unkBC = sp20;
        D_802902D8.unkBC.x *= D_801EEC40 / d;
        D_802902D8.unkBC.y *= D_801EEC40 / d;
        D_802902D8.unkBC.z *= D_801EEC40 / d;
        k = 9.0f;
        if (D_801EFCF8 != 0) {
            if (t->unk02 == 0xA) {
                func_801AE510();
                D_8029F978.unk34 = D_8028FBD8.unk508->act.unk34;
                func_80162B60(&D_8029F978);
                D_8029F978.unk58.y = D_801ED680 * 6.0f + 2.0f;
                D_8029F978.unkAC.w = 1.2f;
                func_80178134(0x5D, &D_8029F978.unk34, 0x64, 0x64);
                if (D_801E7530[0].unk12 == 0) {
                    D_8028F9C8.unk100 = &D_8029F978.unk34;
                    D_8028F9C8.unk108 = &D_8029F978.unk58;
                    D_8028F9C8.unk174 = 5.0f;
                }
            }
            if (t->unk02 < 0xB) {
                D_8029F978.unkD8->unk70 = D_8029F978.unkD8->unk74 = k * D_801EEC40 / 0.05;
            } else {
                D_8029F978.unk34 = D_8028FBD8.unk508->act.unk34;
                D_8029F978.unk34.y += 100.0f;
                D_8029F978.unk34.x += 100.0f;
                D_8029F978.unk58 = D_801ED3C4;
                D_8029F978.unkAC.w = 0.0f;
            }
        }
    } else {
        D_8028FBD8.unk00 = 2;
        if (D_801EFCF8 != 0) {
            D_8029F978.unkD8->unk70 = D_8029F978.unkD8->unk74 = 0.0f;
            D_8029F978.unk34 = D_8028FBD8.unk508->act.unk34;
            D_8029F978.unk34.y += 100.0f;
            D_8029F978.unk34.x += 100.0f;
            D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
        }
        D_802902D8.unkBC.x = D_802902D8.unkBC.y = D_802902D8.unkBC.z = 0.0f;
        D_802902D8.unk34.y = D_8028FBD8.unk508->act.unk34.y - D_801EEC40 * 12.0 / 0.05;
        D_802902D8.unk58 = D_801ED3C4;
    }
    if (--t->unk02 == 0) {
        if (D_801E7530[0].unk12 == 0) {
            D_8028F9C8.unk100 = &D_802902D8.unk34;
        }
        if (D_801EFCF8 != 0) {
            D_8029F978.unkD8->unk70 = D_8029F978.unkD8->unk74 = D_801EEC40 * 9.0 / 0.05;
        }
        t->unk18 = 0.0f;
        t->unk14 = 0;
        D_802902D8.unkBC.x = D_802902D8.unkBC.y = D_802902D8.unkBC.z = 0.05f;
        D_802902D8.unkBC.x *= D_801EEC40 / 0.05;
        D_802902D8.unkBC.y *= D_801EEC40 / 0.05;
        D_802902D8.unkBC.z *= D_801EEC40 / 0.05;
        D_802902D8.unkD8->unk70 = D_802902D8.unkD8->unk74 = 13.0f;
        D_802902D8.unkCC->unk08 = D_802902D8.unkD8->unk70 * 0.6;
        func_801758D0(0);
    }
    if (t->unk02 == 0xA) {
        t->unk18 = 0.0f;
    }
}
