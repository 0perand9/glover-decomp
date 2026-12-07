#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* RUN 26'S OBJECT, WHOLE: vram [0x80155B90, 0x8015C34C), 13 functions.
 *
 * This file replaces src/code_8015B524.c, which was a PARTIAL carve of this
 * same object: its declared head 0x8015B524 is 4 mod 16 and was one of the
 * two UNALIGNED object starts notes/TU_MAP.md condemns. Object starts in this
 * ROM are 16-byte aligned without exception -- 16 for 16 across every
 * record-confirmed seam -- so 0x8015B524 could not have been one. The eight
 * functions below it were asm/main1c (22944 bytes) and are now this object's
 * own GLOBAL_ASM pragmas.
 *
 * THE HEAD IS 0x80155B90, AND THREE INDEPENDENT MECHANISMS PROVE IT:
 *
 * 1. FILL. func_80155AE4's jr $ra is at 0x80155B78 and its delay slot at
 *    0x80155B7C; the twelve bytes "14000000 03000000 0A000000" at 0x80155B84
 *    are the SN object record padding that object up to 0x80155B90. Non-zero,
 *    three words, above an already-spent delay slot -- so neither a delay
 *    slot nor a one-word pad. check_boundaries.py: FILL, proof.
 *
 * 2. OPTIMISATION LEVEL, measured for BOTH objects and not inherited from a
 *    neighbour. `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame-pointer
 *    setup) occurs 15 times in [0x80150110, 0x80155B90) -- once at the head
 *    of every one of that object's fifteen functions -- and NOT ONCE in
 *    [0x80155B90, 0x8015C350). func_80155B90 instead saves $f20-$f25 and
 *    $s0/$s1 across calls with no frame pointer at all, which SN cc1 never
 *    does at -O0. A different optimisation level cannot be the same
 *    translation unit. Same mechanism that fixed code_8017F25C's head.
 *
 * 3. THE RCSID PARTITION. Every %hi/%lo pair in .text 0x8014F400-0x8015C350,
 *    parsed from the ROM rather than from asm/*.s, maps back to exactly one
 *    rcsid run: run 24 (referencing instructions 0x8014F550..0x8014FE4C),
 *    run 25 (0x80150A64..0x80155B14), run 26 (0x80155C3C..0x8015BA60). No
 *    function references two runs and the ranges are strictly monotonic and
 *    non-overlapping. The 25/26 seam therefore lies in
 *    (0x80155B14, 0x80155C3C], and 0x80155B90 is the only function start in
 *    that window.
 *
 * A FOURTH THING THE OLD DECLARATION GOT WRONG: splat had been swallowing
 * this object's first instruction. With main1c starting at 0x80155B84 it
 * emitted a 16-byte data label D_80155B84 and opened the first function at
 * 0x80155B94, so `func_80155B94` -- a symbol that existed in every previous
 * split -- was never a function start at all. 0x80155B90 is
 * `addiu $sp,$sp,-0x48`, an ordinary prologue. Giving the record its own
 * 12-byte asm segment splits them and splat names func_80155B90 by itself.
 *
 * OPT LEVEL: -O2, measured as above. The assembler stays at -O1 as it does
 * for every game TU: at gas's default -O2 a store-to-global macro's second
 * half is pulled into the preceding jr $ra delay slot and the function comes
 * out four bytes short.
 *
 * RODATA: run 26, ROM 0x7EA0..0x81B4 (vram 0x80106EA0..0x801071B4), owned:
 * a ".rodata, code_80155B90" subsegment in glover.yaml, which has the
 * derivation. So a function here writes its floating constants as ordinary C
 * literals -- 1.0f, 0.95 -- and fixup_asm appends them to the function's pool
 * in first-use order with no alignment, as the period assembler did: the
 * doubles at 4 mod 8 (func_8015B524's 0.95 at 0x80107164) and the four
 * separate 1000000.0f of that function are the trace of it. Never as an
 * extern, which is how this file named them while the run was unclaimed.
 * Within the run the order of the units in this file IS the order of the
 * bytes.
 */



typedef struct ObjPlane {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10[21];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ f32 unk6C;
    /* 0x70 */ f32 unk70;
    /* 0x74 */ u8  unk74;
    /* 0x75 */ u8  unk75;
    /* 0x76 */ u8  unk76;
    /* 0x77 */ u8  unk77;
} Poly;

typedef struct Tri {
    /* 0x00 */ s16 v[3];
} Tri; /* 0x6 */

typedef struct MeshC {
    /* 0x00 */ s16    unk00;
    /* 0x02 */ u8     pad02[2];
    /* 0x04 */ Vec3f *unk04;
    /* 0x08 */ Tri   *unk08;
} MeshC;

typedef struct MeshB {
    /* 0x00 */ u8     pad00[0x14];
    /* 0x14 */ MeshC *unk14;
} MeshB;

typedef struct ActSkel {
    /* 0x00 */ u8     pad00[0xC];
    /* 0x0C */ MeshB *unk0C;
} MeshA;

typedef struct Ctx {
    /* 0x000 */ Poly  *unk000;
    /* 0x004 */ u8     pad004[0x10];
    /* 0x014 */ f32    unk014;
    /* 0x018 */ u8     pad018[0x160];
    /* 0x178 */ Plat *unk178;
} Ctx;

typedef struct {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0x16];
    /* 0x22 */ u16   unk22;
} Unk58;

typedef struct {
    /* 0x000 */ u8    pad000[0x58];
    /* 0x058 */ Unk58 unk58[8];
    /* 0x178 */ u8    pad178[0x10];
    /* 0x188 */ u8    unk188;
    /* 0x189 */ u8    pad189[2];
    /* 0x18B */ u8    unk18B;
} UnkD8;

typedef struct {
    /* 0x00 */ u8     pad00[0x30];
    /* 0x30 */ f32    unk30;
    /* 0x34 */ Vec3f  unk34;
    /* 0x40 */ u8     pad40[0x18];
    /* 0x58 */ Vec3f  unk58;
    /* 0x64 */ u8     pad64[0x38];
    /* 0x9C */ f32    unk9C[15];
    /* 0xD8 */ UnkD8 *unkD8;
} Obj;


typedef struct Elem {
    /* 0x00 */ Src *unk00;
    /* 0x04 */ Spr *unk04;
    /* 0x08 */ u8   pad08[6];
    /* 0x0E */ s16  unk0E;
    /* 0x10 */ s16  unk10;
    /* 0x12 */ u8   pad12[4];
    /* 0x16 */ u16  unk16;
} Elem;


typedef struct Holder {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ Obj *unk0C;
} Holder;




extern Vec3f D_801ED68C[];
extern Vec3f D_801ED6EC[];




typedef struct SceneObj {
    /* 0x00 */ u8   pad00[0xD];
    /* 0x0D */ u8   unk0D;
    /* 0x0E */ u8   pad0E[0x1A];
    /* 0x28 */ s32  unk28;
    /* 0x2C */ Elem *unk2C;
    /* 0x30 */ u16  unk30;
    /* 0x32 */ u16  unk32;
    /* 0x34 */ struct SceneObj *unk34;
    /* 0x38 */ struct SceneObj *unk38;
} SceneObj;


#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern f32 sqrtf(f32);



/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
f32 func_8015B524(Vec3f *arg0, Poly **arg1, Plat **arg2, Ctx *arg3);
f32 func_8015B878(Vec3f *arg0, Poly *arg1, f32 *arg2, f32 arg3);
void func_8015BA6C(Poly *arg0);
void func_8015BE58(Poly *arg0);
void func_8015C1D4(Obj *obj);
void func_80155B90(Obj *obj, Vec3f *arg1, f32 arg2);
void func_80158D44(Vec3f *arg0, Vec3f *arg1);
f32 func_80158DC4(Vec3f *arg0, Poly *arg1, f32 arg2, Vec3f *arg3);

extern void func_801484F0(Quat *q, f32 *m);
void func_8015739C(s32 n, Poly *polys, s32 i);


/* The head of this object's .rodata run (rcsid run 26): the unreferenced
 * "$Revision:" pair every source file in this ROM emits, written as the two
 * `#ident` lines it came from. cc1 puts them at the head of .rdata, unlabelled
 * and unaligned: 0x24 bytes, the ROM's (src/code_80133E60.c has the
 * measurement, notes/STITCH_FREE.md the recipe). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void func_80155B90(Obj *obj, Vec3f *arg1, f32 arg2) {
    Vec3f d;
    f32 dist;
    f32 s;
    f32 dot;

    d.x = arg1->x - obj->unk34.x;
    d.y = arg1->y - obj->unk34.y;
    d.z = arg1->z - obj->unk34.z;
    dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (dist == 0.0f) {
        return;
    }
    s = 1.0f / dist;
    d.x *= s;
    d.y *= s;
    d.z *= s;
    if (arg2 - obj->unk30 < dist) {
        if (obj->unk34.y < arg1->y) {
            obj->unkD8->unk188 = 1;
        }
        func_80148D0C(&obj->unk34, &d, dist + obj->unk30 - arg2);
        dot = obj->unk58.x * d.x + obj->unk58.y * d.y + obj->unk58.z * d.z;
        if (dot < 0.0f) {
            func_80148D0C(&obj->unk58, &d, -dot);
        }
        func_80148D0C(&obj->unk58, &d, dist + obj->unk30 - arg2);
    }
}

/* An actor's collision block as func_80155D54 reads it: the eight spheres
 * (Hit, include/structs.h), the resting flag, the per-frame bits it sets and
 * the sphere count.  func_80155B90 and func_8015C1D4 below still use this
 * file's older view of the same record (UnkD8). */
struct ActCol {
    /* 0x000 */ struct ObjPlane *unk000[4];
    /* 0x010 */ Vec3f unk010[4];
    /* 0x040 */ u8  unk040[4];
    /* 0x044 */ s32 unk044[4];
    /* 0x054 */ u8  unk054[4];
    /* 0x058 */ Hit unk058[8];
    /* 0x178 */ Plat *unk178;
    /* 0x17C */ Plat *unk17C;
    /* 0x180 */ Plat *unk180;
    /* 0x184 */ Plat *unk184;
    /* 0x188 */ u8  unk188;
    /* 0x189 */ u8  unk189;
    /* 0x18A */ u8  unk18A;
    /* 0x18B */ u8  unk18B;
};

void func_801AA8D4(Actor *b);
void func_801AEC14(void);
void func_801B0DDC(void);
void func_801B10B8(Actor *a, Vec3f *dir, f32 arg2, f32 arg3);

/* Collides actor a with every actor of the D_8026A148 list, sphere against
 * sphere, and resolves each contact.
 *
 * A candidate o has flag 8, a mass (unkD0->unk00), a kind (unk20) and is not
 * a; the pair is dropped if either holds the other (unk2C), and a candidate
 * with a trigger (unkD4->unk0C) is not collided at all -- only Glover and
 * the ball touching sets D_8028FBD8.unk532.  After the bounding test, every
 * sphere i of a (world position and offset from func_8015C1D4's tables)
 * meets every sphere j of o, placed the way func_8015C1D4 places one.  On
 * contact: damage, the touched bits, the fuses of 0x80-flagged actors; in
 * Glover's state 0x12 the enemy he hit (or the one holding the ball) is
 * flagged and may die; unless either sphere is soft (flag 8), the hits Glover
 * takes or deals (func_801743A8) and what a kind-2 actor does to the other;
 * then, with `push` set, the exchange of velocity along the contact normal,
 * weighted by the two masses, and the separation of the two.
 *
 * What the ROM decided:
 *  - `ok` is a variable: the ROM clears $a0, sets it inside the test and
 *    tests it behind (0x80155DF0, 0x80155E2C, 0x80155ED4), and the two
 *    rejections inside jump straight to the next actor, which is `continue`
 *    (with `ok = 0` there, each branch carries the clear in its delay slot
 *    and the function is longer).
 *  - `push` is a variable holding 1: the ROM tests a register it has just
 *    loaded with 1 (0x801569E8/0x80156A00).  Nothing assigns it again, so
 *    the test cannot fail; cse does not see that across the loops, and the
 *    unallocated pseudo is reloaded as its constant.  A flag someone left
 *    switched on.
 *  - `rsum` is assigned, then added to (lwc1 straight into $f24 at
 *    0x80156198, add.s $f24,$f24,$f0): one expression loads both radii into
 *    temporaries (1184 against 1204 of 1238, LCS; it also takes $f26 and
 *    leaves the 0.0f in $f24).  And it is computed ahead of the difference
 *    vector: behind it, the three stores of d are scheduled ahead of the
 *    radius loads and the temporaries take other registers.
 *  - the separation is rounded away from zero with an if/else on t, each arm
 *    in double: `t = t > 0 ? t + 0.5 : t - 0.5` leaves the conversion back
 *    in both arms (1234/1238), and passed straight as the argument it is
 *    computed behind the first argument.
 *  - the normal is scaled by `1.0f / dist` written three times (one
 *    division, cse); with the quotient in `s`, which the impulse uses
 *    further down, the two share a register the ROM does not share.
 *  - the mirrored blocks (a/o exchanged) are written out twice; the ROM has
 *    both, and jump2 merges their identical ends (0x801565DC, 0x801566EC,
 *    0x801568EC, 0x801569AC). */
void func_80155D54(Actor *a) {
    Vec3f d;
    Vec3f nd;
    Vec3f rv;
    Vec3f r;
    Vec3f n2;
    Vec3f pA;
    Vec3f q;
    Vec3f pB;
    Vec3f v;
    Actor *o;
    u32 i;
    u32 j;
    s32 ok;
    s32 soft;
    s32 n;
    s32 push = 1;
    f32 dist;
    f32 rsum;
    f32 e;
    f32 s;
    f32 t;

    if (a->unkD0->unk00 == 0.0f) {
        return;
    }
    for (o = D_8026A148.sentinel.unk00; o != &D_8026A148.sentinel; o = o->unk00) {
        ok = 0;
        if ((o->unk28 & 8) && o->unkD0->unk00 != 0.0f && o->unk20 != 0 && o != a) {
            ok = 1;
            if (o->unkD4 != NULL && o->unkD4->unk0C != NULL) {
                if ((a == &D_802902D8 && o == &D_8029F978) || (a == &D_8029F978 && o == &D_802902D8)) {
                    if (func_80148E48(&D_802902D8.unk34, &D_8029F978.unk34) <=
                        D_802902D8.unk30 + D_8029F978.unkD8->unk058[0].unk18) {
                        D_8028FBD8.unk532 = 1;
                    }
                }
                continue;
            }
            if (o->unk2C == a || o == a->unk2C) {
                continue;
            }
        }
        if (ok) {
            d.x = a->unk34.x - o->unk34.x;
            d.y = a->unk34.y - o->unk34.y;
            d.z = a->unk34.z - o->unk34.z;
            if (d.x * d.x + d.y * d.y + d.z * d.z > (a->unk30 + o->unk30) * (a->unk30 + o->unk30)) {
                continue;
            }
            for (i = 0; i < a->unkD8->unk18B; i++) {
                if (o == &D_8029F978 && (a->unkD8->unk058[i].flags & 2)) {
                    continue;
                }
                if (o == &D_802902D8 && (a->unkD8->unk058[i].flags & 1)) {
                    continue;
                }
                pA = D_801ED6EC[i];
                pB = D_801ED68C[i];
                for (j = 0; j < o->unkD8->unk18B; j++) {
                    soft = 0;
                    if (a == &D_8029F978 && (o->unkD8->unk058[j].flags & 2)) {
                        continue;
                    }
                    if (a == &D_802902D8 && (o->unkD8->unk058[j].flags & 1)) {
                        continue;
                    }
                    if (a->unkD8->unk058[i].flags & 8) {
                        soft = 1;
                    }
                    if (o->unkD8->unk058[j].flags & 8) {
                        soft = 1;
                    }
                    if (o->unkD8->unk058[j].flags & 0x10) {
                        q = o->unkD8->unk058[j].unk00;
                        v.x = q.x - o->unk34.x;
                        v.y = q.y - o->unk34.y;
                        v.z = q.z - o->unk34.z;
                    } else if (o->unkD8->unk058[j].flags & 0x20) {
                        v.x = v.y = v.z = 0.0f;
                        q = o->unk34;
                    } else {
                        func_801499A0(&v, &o->unkD8->unk058[j].unk00, &o->unk9C);
                        q.x = o->unk34.x + v.x;
                        q.y = o->unk34.y + v.y;
                        q.z = o->unk34.z + v.z;
                    }
                    rsum = a->unkD8->unk058[i].unk18;
                    rsum += o->unkD8->unk058[j].unk18;
                    d.x = pA.x - q.x;
                    d.y = pA.y - q.y;
                    d.z = pA.z - q.z;
                    dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
                    if (dist <= rsum) {
                        if (rsum / 2.0f <= a->unk74 + o->unk74) {
                            func_80148CC8(&a->unk34, &a->unk40, &a->unk58, 0.5f);
                            pA.x = a->unk34.x + pB.x;
                            pA.y = a->unk34.y + pB.y;
                            pA.z = a->unk34.z + pB.z;
                            d.x = pA.x - q.x;
                            d.y = pA.y - q.y;
                            d.z = pA.z - q.z;
                            dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
                        }
                        o->unkD4->unk00 -= a->unkD4->unk01;
                        a->unkD8->unk18A |= 8;
                        o->unkD8->unk18A |= 8;
                        if (a->unk28 & 0x80) {
                            a->unk24 = 1;
                        }
                        if (o->unk28 & 0x80) {
                            o->unk24 = 1;
                        }
                        if (D_802902D8.unkD4->unk04 == 0x12) {
                            n = -1;
                            if (a == &D_802902D8) {
                                if (o->unkD4->unk02 != -1) {
                                    n = o->unkD4->unk02;
                                } else if (o == &D_8029F978) {
                                    D_8029F468.unk10C |= 8;
                                    if (D_8029F468.unk04 != NULL && D_8029F468.unk04->actor.unkD4 != NULL &&
                                        D_8029F468.unk04->actor.unkD4->unk02 != -1) {
                                        D_802996E8[D_8029F468.unk04->actor.unkD4->unk02].ai.unk198 |= 8;
                                    }
                                }
                            } else if (o == &D_802902D8) {
                                if (a->unkD4->unk02 != -1) {
                                    n = a->unkD4->unk02;
                                } else if (a == &D_8029F978) {
                                    D_8029F468.unk10C |= 8;
                                    if (D_8029F468.unk04 != NULL && D_8029F468.unk04->actor.unkD4 != NULL &&
                                        D_8029F468.unk04->actor.unkD4->unk02 != -1) {
                                        D_802996E8[D_8029F468.unk04->actor.unkD4->unk02].ai.unk198 |= 8;
                                    }
                                }
                            }
                            if (n != -1 && D_802996E8[n].actor.unk22 != 2) {
                                D_802996E8[n].ai.unk198 |= 8;
                                if (!(D_802996E8[n].ai.unk198 & 0x20)) {
                                    func_80196610(&D_802996E8[n]);
                                }
                                if ((D_802996E8[n].ai.unk198 & 1) || D_802996E8[n].ai.unk1D0[2] != 0) {
                                    func_80195D50(&D_802996E8[n]);
                                    return;
                                }
                            }
                        }
                        if (!soft) {
                            if (a == &D_802902D8 && (o->unk28 & 0x80000) &&
                                (o->unkD4 == NULL || o->unkD4->unk02 == -1 ||
                                 (!(D_802996E8[o->unkD4->unk02].ai.unk198 & 0x400) &&
                                  D_802996E8[o->unkD4->unk02].ai.unk1D0[0] == 0))) {
                                if ((o->unk28 & 0x80000000) && D_802902D8.unkD8->unk188 != 0 &&
                                    o->unk58.y < -D_801ED680) {
                                    func_801743A8(3, -1);
                                } else {
                                    func_801743A8(0, -1);
                                }
                                return;
                            }
                            if (o == &D_802902D8 && (a->unk28 & 0x80000) &&
                                (a->unkD4 == NULL || a->unkD4->unk02 == -1 ||
                                 (!(D_802996E8[a->unkD4->unk02].ai.unk198 & 0x400) &&
                                  D_802996E8[a->unkD4->unk02].ai.unk1D0[0] == 0))) {
                                if ((a->unk28 & 0x80000000) && D_802902D8.unkD8->unk188 != 0 &&
                                    a->unk58.y < -D_801ED680) {
                                    func_801743A8(3, -1);
                                } else {
                                    func_801743A8(0, -1);
                                }
                                return;
                            }
                            if (D_802902D8.unkD4->unk04 != 0x12 &&
                                !(D_802902D8.unkD4->unk06 == 0x12 && D_8028FBD8.unk12 < 6)) {
                                if (a == &D_802902D8 && (o->unk28 & 0x20000) &&
                                    (o->unkD4 == NULL || o->unkD4->unk02 == -1 ||
                                     (!(D_802996E8[o->unkD4->unk02].ai.unk198 & 0x400) &&
                                      D_802996E8[o->unkD4->unk02].ai.unk1D0[0] == 0))) {
                                    func_801743A8(0, 1);
                                    return;
                                }
                                if (o == &D_802902D8 && (a->unk28 & 0x20000) &&
                                    (a->unkD4 == NULL || a->unkD4->unk02 == -1 ||
                                     (!(D_802996E8[a->unkD4->unk02].ai.unk198 & 0x400) &&
                                      D_802996E8[a->unkD4->unk02].ai.unk1D0[0] == 0))) {
                                    func_801743A8(0, 1);
                                    return;
                                }
                            }
                        }
                        if (a->unk20 == 2) {
                            o->unk28 |= 0x4000000;
                            if (!soft) {
                                if (D_801E7530[0].unk01 == 0x28 && o->unkD4->unk00 == 1) {
                                    a->unk24 = 1;
                                    func_801AA8D4(a);
                                }
                                if (o->unkD4 == NULL || o->unkD4->unk02 == -1 ||
                                    D_802996E8[o->unkD4->unk02].ai.unk1D0[0] == 0) {
                                    if (o->unk28 & 0x100000) {
                                        func_801B0DDC();
                                        return;
                                    }
                                    if (o->unk28 & 0x40000) {
                                        func_801AEC14();
                                    }
                                    if (o->unk28 & 0x80A0000) {
                                        if (func_8015C4C8() != 0) {
                                            if (o->unk28 & 0x80000) {
                                                func_801743A8(0, -1);
                                            } else if (o->unk28 & 0x20000) {
                                                func_801743A8(0, 1);
                                            } else {
                                                func_80167604(9);
                                            }
                                        }
                                        if (o->unk20 == 8 && o->unk74 > 6.0f) {
                                            D_802996E8[o->unkD4->unk02].ai.unk1D0[0] = 50;
                                        }
                                    }
                                }
                            }
                        } else if (o->unk20 == 2) {
                            a->unk28 |= 0x4000000;
                            if (!soft) {
                                if (D_801E7530[0].unk01 == 0x28 && a->unkD4->unk00 == 1) {
                                    o->unk24 = 1;
                                    func_801AA8D4(o);
                                }
                                if (a->unkD4 == NULL || a->unkD4->unk02 == -1 ||
                                    D_802996E8[a->unkD4->unk02].ai.unk1D0[0] == 0) {
                                    if (a->unk28 & 0x100000) {
                                        func_801B0DDC();
                                        return;
                                    }
                                    if (a->unk28 & 0x40000) {
                                        func_801AEC14();
                                    }
                                    if (a->unk28 & 0x80A0000) {
                                        if (func_8015C4C8() != 0) {
                                            if (a->unk28 & 0x80000) {
                                                func_801743A8(0, -1);
                                            } else if (a->unk28 & 0x20000) {
                                                func_801743A8(0, 1);
                                            } else {
                                                func_80167604(9);
                                            }
                                        }
                                        if (a->unk20 == 8 && a->unk74 > 6.0f) {
                                            D_802996E8[a->unkD4->unk02].ai.unk1D0[0] = 50;
                                        }
                                    }
                                }
                            }
                        }
                        if (a == &D_802902D8) {
                            o->unk28 |= 0x40000000;
                        } else if (o == &D_802902D8) {
                            a->unk28 |= 0x40000000;
                        }
                        if (push) {
                            if (o->unk20 == 0x1D && (a == &D_8029F978 || a == &D_802902D8)) {
                                if (o->unk58.y < -D_801ED680 * 1.5) {
                                    a->unk58.x = a->unk58.y = a->unk58.z = 0.0f;
                                    a->unk58.x = a->unk34.x - o->unk34.x;
                                    a->unk58.y = a->unk34.y - o->unk34.y;
                                    a->unk58.z = a->unk34.z - o->unk34.z;
                                    a->unk58.x *= 5.0f;
                                    a->unk58.y *= 5.0f;
                                    a->unk58.z *= 5.0f;
                                    a->unk58.y = -o->unk58.y * 2.0f;
                                }
                            }
                            if ((a == &D_8029F978 && o == &D_802902D8) || (a == &D_802902D8 && o == &D_8029F978)) {
                                D_8028FBD8.unk532 = 1;
                            }
                            e = a->unkD0->unk00 + o->unkD0->unk00;
                            if (dist < 0.1) {
                                dist = 0.1f;
                            }
                            d.x *= 1.0f / dist;
                            d.y *= 1.0f / dist;
                            d.z *= 1.0f / dist;
                            rv.x = a->unk58.x - o->unk58.x;
                            rv.y = a->unk58.y - o->unk58.y;
                            rv.z = a->unk58.z - o->unk58.z;
                            n2 = d;
                            if (a->unkD0->unk30 != 0.0f) {
                                func_801B10B8(a, &d,
                                              sqrtf(rv.x * rv.x + rv.y * rv.y + rv.z * rv.z) * o->unkD0->unk00 / 250.0f,
                                              a->unkD0->unk30);
                            }
                            if (o->unkD0->unk30 != 0.0f) {
                                nd.x = -d.x;
                                nd.y = -d.y;
                                nd.z = -d.z;
                                func_801B10B8(o, &nd,
                                              sqrtf(rv.x * rv.x + rv.y * rv.y + rv.z * rv.z) * a->unkD0->unk00 / 250.0f,
                                              o->unkD0->unk30);
                            }
                            s = a->unkD0->unk00 * 2.0f * (n2.x * rv.x + n2.y * rv.y + n2.z * rv.z) / e;
                            n2.x *= s;
                            n2.y *= s;
                            n2.z *= s;
                            func_80148CC8(&r, &rv, &n2, -o->unkD0->unk00 / a->unkD0->unk00);
                            if (o->unk20 == 4) {
                                r.x *= 2.0f;
                                r.y *= 2.0f;
                                r.z *= 2.0f;
                                if (o->unk28 & 0x80) {
                                    o->unk2C = a;
                                }
                            }
                            if (a->unk20 == 4) {
                                n2.x *= 2.0f;
                                n2.y *= 2.0f;
                                n2.z *= 2.0f;
                                if (a->unk28 & 0x80) {
                                    a->unk2C = o;
                                }
                            }
                            a->unk58.x = r.x + o->unk58.x;
                            a->unk58.y = r.y + o->unk58.y;
                            a->unk58.z = r.z + o->unk58.z;
                            o->unk58.x = n2.x + o->unk58.x;
                            o->unk58.y = n2.y + o->unk58.y;
                            o->unk58.z = n2.z + o->unk58.z;
                            if (a->unkD8->unk188 != 0 && a->unk58.y < 0.0f) {
                                a->unk58.y *= 0.25;
                            }
                            if (o->unkD8->unk188 != 0 && o->unk58.y < 0.0f) {
                                o->unk58.y *= 0.25;
                            }
                            if (!(a->unk28 & 0x80) && !(o->unk28 & 0x80)) {
                                if (a->unkD0->unk00 != 999999.0f) {
                                    t = (rsum - dist) * o->unkD0->unk00 / e;
                                    if (t > 0.0f) {
                                        t += 0.5;
                                    } else {
                                        t -= 0.5;
                                    }
                                    func_80148D0C(&a->unk34, &d, t);
                                }
                                if (o->unkD0->unk00 != 999999.0f) {
                                    t = (dist - rsum) * a->unkD0->unk00 / e;
                                    if (t > 0.0f) {
                                        t += 0.5;
                                    } else {
                                        t -= 0.5;
                                    }
                                    func_80148D0C(&o->unk34, &d, t);
                                }
                            }
                        }
                        if (o->unkD4->unk00 < 0) {
                            o->unk28 |= 2;
                        }
                    }
                }
            }
        }
    }
}


/* Mesh triangles into polys: scale, rotate by rot's matrix, and return the
 * largest corner distance. With arg5 set, also take each normal, move it to pos
 * and finish it, as code_80179810.c's func_8017D558 does for a platform. */
f32 func_801570AC(MeshC *mesh, Vec3f *pos, Poly *polys, Vec3f *scale, Quat *rot, s32 arg5) {
    Vec3f sp10;
    Vec3f sp20;
    f32 m[16];
    Poly *p;
    s32 i;
    s32 j;
    f32 x;
    f32 y;
    f32 z;
    f32 len;
    f32 max;

    func_801484F0(rot, m);
    max = 0.0f;
    for (i = 0; i < mesh->unk00; i++) {
        p = &polys[i];
        for (j = 0; j < 3; j++) {
            x = scale->x * mesh->unk04[mesh->unk08[i].v[j]].x;
            y = scale->y * mesh->unk04[mesh->unk08[i].v[j]].y;
            z = scale->z * mesh->unk04[mesh->unk08[i].v[j]].z;
            *(p->unk10 + j * 3) = m[0] * x + m[4] * y + m[8] * z;
            *(p->unk10 + j * 3 + 1) = m[1] * x + m[5] * y + m[9] * z;
            *(p->unk10 + j * 3 + 2) = m[2] * x + m[6] * y + m[10] * z;
            len = sqrtf(*(p->unk10 + j * 3) * *(p->unk10 + j * 3) +
                        *(p->unk10 + j * 3 + 1) * *(p->unk10 + j * 3 + 1) +
                        *(p->unk10 + j * 3 + 2) * *(p->unk10 + j * 3 + 2));
            if (max < len) {
                max = len;
            }
        }
        if (arg5 != 0) {
            sp10.x = *(p->unk10 + 3) - *(p->unk10 + 0);
            sp10.y = *(p->unk10 + 4) - *(p->unk10 + 1);
            sp10.z = *(p->unk10 + 5) - *(p->unk10 + 2);
            sp20.x = *(p->unk10 + 6) - *(p->unk10 + 0);
            sp20.y = *(p->unk10 + 7) - *(p->unk10 + 1);
            sp20.z = *(p->unk10 + 8) - *(p->unk10 + 2);
            func_80147094((Vec3f *)&p->unk00, &sp10, &sp20);
            func_80149568((Vec3f *)&p->unk00);
            for (j = 0; j < 3; j++) {
                *(p->unk10 + j * 3) += pos->x;
                *(p->unk10 + j * 3 + 1) += pos->y;
                *(p->unk10 + j * 3 + 2) += pos->z;
            }
            func_8015BA6C(p);
        }
    }
    if (arg5 != 0) {
        for (i = 0; i < mesh->unk00; i++) {
            func_8015739C(mesh->unk00, polys, i);
        }
    }
    return max;
}

/* Marks the edges of polys[i] that need no test of their own. An edge's
 * length is unk10[18 + edge]; -1.0f there is what func_80158DC4 skips.
 *
 * A triangle with two corners within 0.001 of each other loses all three.
 * Otherwise, for every later triangle whose three corners lie within 0.01 of
 * this one's plane, an edge the two share -- corner k and the corner after it
 * each coinciding with a corner of the other -- is dropped from both. On the
 * other triangle the two corners are l and m, and edge[l + m - 1] is the edge
 * between them: 0+1 is edge 0, 0+2 edge 2, 1+2 edge 1.
 *
 * edge's initialiser is the four bytes at 0x80106F30 (three and cc1's pad),
 * ahead of this function's pool.
 *
 * `next` is a variable, assigned where the ROM computes it. With
 * `(k + 1) % 3` written in the m loop's call, loop.c moves the whole
 * division out of BOTH inner loops, as temporaries; it cannot move the set of
 * a user variable out of the conditional block it sits in (a variable used
 * in another block: scan_loop's REG_USERVAR_P test, loop.c:695), so the ROM's
 * split --
 * k + 1 and the multiply's high word ahead of the l loop, the shift and the
 * rest behind the test -- is the trace of the assignment: 101/219 without.
 *
 * n is an int here: the ROM homes $a0 as a word and compares with sltu, no
 * sign extension. The other triangle is polys[j] throughout, not a pointer:
 * loop.c then eliminates j and tests &polys[j] against &polys[n], rebuilt
 * from the two homed arguments on every pass, which is the ROM's loop end. */
void func_8015739C(s32 n, Poly *polys, s32 i) {
    u8 edge[3] = { 0, 2, 1 };
    Poly *p;
    u32 j;
    u32 k;
    u32 l;
    u32 m;
    u32 next;
    s32 far;
    f32 d;

    p = &polys[i];
    if (func_80148E48((Vec3f *)(p->unk10 + 0), (Vec3f *)(p->unk10 + 3)) < 0.001 ||
        func_80148E48((Vec3f *)(p->unk10 + 0), (Vec3f *)(p->unk10 + 6)) < 0.001 ||
        func_80148E48((Vec3f *)(p->unk10 + 6), (Vec3f *)(p->unk10 + 3)) < 0.001) {
        *(p->unk10 + 18) = *(p->unk10 + 19) = *(p->unk10 + 20) = -1.0f;
        return;
    }
    for (j = i + 1; j < n; j++) {
        far = 0;
        for (k = 0; k < 3; k++) {
            d = *(polys[j].unk10 + k * 3) * p->unk00 + *(polys[j].unk10 + k * 3 + 1) * p->unk04 +
                *(polys[j].unk10 + k * 3 + 2) * p->unk08 + p->unk0C;
            if (ABS(d) > 0.01) {
                far = 1;
            }
        }
        if (far == 1) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            for (l = 0; l < 3; l++) {
                if (func_80148E48((Vec3f *)(p->unk10 + k * 3), (Vec3f *)(polys[j].unk10 + l * 3)) < 0.01) {
                    next = (k + 1) % 3;
                    for (m = 0; m < 3; m++) {
                        if (func_80148E48((Vec3f *)(p->unk10 + next * 3), (Vec3f *)(polys[j].unk10 + m * 3)) < 0.01) {
                            *(p->unk10 + k + 18) = -1.0f;
                            *(polys[j].unk10 + edge[l + m - 1] + 18) = -1.0f;
                        }
                    }
                }
            }
        }
    }
}


/* The contact state func_80157708 clears and func_80158F84 fills, one actor
 * at a time: how many planes are stood on (D_801ED8D4), bounced off
 * (D_801ED8D8) and touched in all (D_801ED8E0), the sphere that hit an edge
 * (D_801ED8DC), the planes of the frame before (D_8028F880), the edge hit
 * (point D_8028F890, plane D_8028F8BC, distance D_8028F8C0), the lowest
 * plane stood on (D_8028F89C), the position and speed at entry (D_8028F8A0,
 * D_8028F8C4), the sum of the bounces (D_8028F8B0) and the platforms' push
 * (D_8028F8C8).  D_801ED684 is set for the camera's two actors, which only
 * record. */
extern u32 D_801ED8D4;
extern u32 D_801ED8D8;
extern u32 D_801ED8DC;
extern s32 D_801ED8E0;
extern u8 D_801ED684;
extern f32 D_801ED688;
extern Poly *D_8028F880[4];
extern Vec3f D_8028F890;
extern Poly *D_8028F89C;
extern Vec3f D_8028F8A0;
extern Vec3f D_8028F8B0;
extern Poly *D_8028F8BC;
extern f32 D_8028F8C0;
extern f32 D_8028F8C4;
extern Vec3f D_8028F8C8;
s32 func_80158F84(Actor *a, Poly *p, Plat *plat);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define IMPACT(a, n) \
    (ABS((a)->unk58.x * (a)->unkD8->unk000[n]->unk00 + (a)->unk58.y * (a)->unkD8->unk000[n]->unk04 + \
         (a)->unk58.z * (a)->unkD8->unk000[n]->unk08) * 15.0f)

/* The actor-against-the-world pass: calls func_80158F84 for every triangle
 * in reach and resolves what it recorded.
 *
 * ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0d (the pad
 * behind a multiply hoisted out of a `j`).  cc1 ends both arms of the louder
 * of two values in a jump to one label with the multiply in the slot:
 *
 *     cc1                              ROM
 *         bc1fl   $L280                80157CE8  bc1fl  0x80157CFC
 *          neg.s  $f0,$f0              80157CEC   neg.s $f0,$f0
 *         j       $L267                80157CF0  mul.s  $f20,$f0,$f8
 *          mul.s  $f20,$f0,$f8         80157CF4  j      0x80157D14
 *     $L280:                           80157CF8   nop          the emptied slot
 *         j       $L267                80157CFC  nop           <- $L280, the pad
 *          mul.s  $f20,$f0,$f8         80157D00  mul.s  $f20,$f0,$f8
 *                                      80157D04  j      0x80157D14
 *                                      80157D08   nop
 *
 * Without the rule the function is one word short (1422 for 1423).
 *
 * What the ROM decided (all measured):
 *  - the seven globals cleared at the top are one chain for the three
 *    counters and one for the seven floats, in the ROM's store order.
 *  - `r` is the sum, then its square, in two statements: add.s into $f20,
 *    mul.s $f20,$f20,$f20.
 *  - the loudness is `if (vol < MIN(IMPACT, 100.0f)) vol = MIN(IMPACT,
 *    100.0f)`: the ROM evaluates the clamped product twice (0x80157B58 and
 *    0x80157BBC), with the comparison `vol < x`.  MAX(MIN(), vol) compares
 *    the other way round and keeps one more value live (1241 of 1423, LCS,
 *    in the first draft).
 *  - inside `if (a == &D_8029F978)` the ball is `a`: a->unk58.y and
 *    VSUB(&c, &c, &a->unk34).  cse knows a's value there and folds the three
 *    addresses to constants, which is the ROM's three absolute loads.
 *    Spelled D_8029F978.unk34 the x load becomes 0x34($s3) -- cse relates the
 *    constant to the register that already holds a + 0x34 for the struct
 *    copy just above -- and the block is scheduled differently (1367 of
 *    1423, LCS).
 *  - `hit = a->unk34;` in the last block is a store nothing reads; the ROM
 *    has it (0x80158548).
 *  - the vector statements are the VADD/VSUB/VSCALE/VDOT macros of
 *    include/structs.h where the ROM has their code (x through a register,
 *    y and z folded).
 *  - D_801ED6EC[...] in the last loop is reached through its address,
 *    `(&D_801ED6EC[n])->x`: the ROM forms the table's address once
 *    (0x80158B88) and indexes it; plain element access folds the symbol
 *    into each load.
 *  - `goto done` twice: a result with bit 2 set leaves BOTH list walks, from
 *    inside their inner loops, to the code behind the D_801ED684 test.  The
 *    ROM branches there directly (0x80157928, 0x80157A78 to 0x80157ACC).
 *    Measured without it -- a flag set with `break`, tested behind each
 *    inner loop, in the second walk's condition and in the D_801ED684 test:
 *    1433 instructions for 1423 and a register for the flag.  It is the one
 *    construct here that needs the owner's eye: the goto is what the control
 *    flow is (C has no two-level break) and not a codegen device, but the
 *    contract names gotos. */
void func_80157708(Actor *a) {
    Vec3f hit;
    Vec3f mv;
    Vec3f mv2;
    Vec3f tmp;
    Vec3f c;
    Actor *o;
    Plat *p;
    u32 i;
    u32 j;
    s32 res;
    s32 skip;
    f32 vy;
    f32 r;
    f32 vol;
    f32 len;

    vy = a->unk58.y;
    D_801ED8D4 = D_801ED8D8 = D_801ED8E0 = 0;
    D_8028F89C = NULL;
    D_8028F8B0.x = D_8028F8B0.y = D_8028F8B0.z = D_8028F8C8.x = D_8028F8C8.y = D_8028F8C8.z = D_8028F8C0 = 0.0f;
    D_8028F8A0 = a->unk34;
    D_8028F8C4 = sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z);
    for (j = 0; j < 4; j++) {
        D_8028F880[j] = a->unkD8->unk000[j];
        a->unkD8->unk000[j] = NULL;
    }
    if (a == &D_8028F8E0 || a == &D_8028FBD8.unk114) {
        D_801ED684 = 1;
    } else {
        D_801ED684 = 0;
    }
    for (o = D_8026A058.sentinel.unk08; o != &D_8026A058.sentinel; o = o->unk08) {
        if (o == a) {
            continue;
        }
        r = a->unk30 + o->unk30;
        r = r * r;
        if (a == &D_8028F8E0 && (o->unk28 & 0x20000000)) {
            continue;
        }
        if (func_80148EBC(&a->unk34, &o->unk34) > r) {
            continue;
        }
        for (i = 0; i < o->unkC8->unk0C->unk14->unk00; i++) {
            res = func_80158F84(a, &o->unkE0[i], NULL);
            if (res & 1) {
                return;
            }
            if (res & 2) {
                goto done;
            }
            if (res & 4) {
                o->unk26 = 0xD2;
            }
        }
    }
    for (p = D_802904D0.sentinel.unk00; p != &D_802904D0.sentinel; p = p->unk00) {
        if (p->unk14 & 0x84) {
            continue;
        }
        if (a == &D_8028F8E0 && (p->act.unk28 & 0x20000000)) {
            continue;
        }
        tmp.x = a->unk34.x - p->act.unk34.x;
        tmp.y = a->unk34.y - p->act.unk34.y;
        tmp.z = a->unk34.z - p->act.unk34.z;
        if (tmp.x * tmp.x + tmp.y * tmp.y + tmp.z * tmp.z >
            (a->unk30 + p->act.unk30) * (a->unk30 + p->act.unk30)) {
            continue;
        }
        if (p->unk6E < D_802004E0) {
            func_8017D7B8(p);
        }
        for (i = 0; i < p->act.unkC8->unk0C->unk14->unk00; i++) {
            res = func_80158F84(a, &p->act.unkE0[i], p);
            if (res & 1) {
                return;
            }
            if (res & 2) {
                goto done;
            }
            if (res & 4) {
                p->act.unk26 = 0xD2;
            }
        }
    }
    if (D_801ED684 != 0) {
        return;
    }
done:
    if (a->unk20 == 2 || D_801E7530[0].unk01 == 0x13) {
        if (D_801ED8E0 != 0 || (a->unkD8->unk000[0] != NULL && D_8028F880[0] == NULL)) {
            vol = 0.0f;
            for (j = 0; j < D_801ED8D4; j++) {
                if (vol < MIN(IMPACT(a, j), 100.0f)) {
                    vol = MIN(IMPACT(a, j), 100.0f);
                }
            }
            if (a == &D_8029F978) {
                if (D_8029F468.unk15C != 0.0f) {
                    func_80178134(0x88, &a->unk34, vol, func_80147000(0x38) + 100);
                } else {
                    switch (D_8029F468.unk1F) {
                    case 0:
                        func_80178134(0x83, &D_8029F978.unk34, vol, func_80147000(0x38) + 100);
                        break;
                    case 1:
                        func_80178134(0x84, &D_8029F978.unk34, vol, func_80147000(0x28) + 20);
                        break;
                    case 2:
                        func_80178134(0x85, &D_8029F978.unk34, vol, func_80147000(0x38) + 100);
                        break;
                    case 3:
                        func_80178134(0x86, &D_8029F978.unk34, vol, func_80147000(0x24) + 110);
                        break;
                    case 4:
                        func_80178134(0x87, &D_8029F978.unk34, vol, func_80147000(0x38) + 100);
                        break;
                    case 6:
                        func_80178134(0x89, &D_8029F978.unk34, vol, func_80147000(0x24) + 110);
                        break;
                    }
                }
            } else {
                func_80178134(0x83, &a->unk34, vol, 0x80);
            }
        }
    }
    if (D_801ED8D8 != 0) {
        if (a->unk58.y < -3.0) {
            a->unk70 = a->unkD0->unk18;
        }
        D_8028F8B0.x *= a->unk74 * a->unkD0->unk20 / D_801ED8D8;
        D_8028F8B0.y *= a->unk74 * a->unkD0->unk20 / D_801ED8D8;
        D_8028F8B0.z *= a->unk74 * a->unkD0->unk20 / D_801ED8D8;
        a->unk58 = D_8028F8B0;
    } else {
        if (a->unk28 & 1) {
            VSUB(&a->unk58, &a->unk34, &a->unk40);
        } else {
            func_80149428(&a->unk58, &a->unk34, &a->unk40);
        }
        if (D_801EEB60 != 0 && (a->unk28 & 1) && ABS(a->unk58.y) < 0.1) {
            a->unk58.y = a->unk58.y - D_801ED680 / 7.0f;
        }
        len = sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z);
        if (len != 0.0f && D_8028F8C4 < len) {
            a->unk58.x *= D_8028F8C4 / len;
            a->unk58.z *= D_8028F8C4 / len;
        }
        if (a->unkD4 != NULL && a->unkD4->unk08 != 0) {
            func_80149568(&a->unk58);
            a->unk58.x *= a->unk74;
            a->unk58.y *= a->unk74;
            a->unk58.z *= a->unk74;
        }
    }
    mv.x = a->unk34.x - a->unk40.x;
    mv.y = a->unk34.y - a->unk40.y;
    mv.z = a->unk34.z - a->unk40.z;
    if (sqrtf(mv.x * mv.x + mv.z * mv.z) < a->unkD0->unk10) {
        a->unk58.x = a->unk58.z = 0.0f;
    }
    func_8015CC70(&a->unk58.x, &D_8028F8C8.x);
    if (D_8028F8C0 != 0.0f) {
        skip = 0;
        if (D_8028F89C != NULL) {
            skip = 1;
            if ((D_801ED8D4 == 0 || a->unkD8->unk188 == 0) && a->unk58.y < -3.75 &&
                (D_801ED8D4 == 0 || (D_801ED8D4 == 1 && a->unkD8->unk000[0] == D_8028F89C))) {
                for (i = 0; i <= D_801ED688; i++) {
                    func_80149398(&tmp, &a->unk34, i / D_801ED688, &a->unk40, 1.0 - i / D_801ED688);
                    VADD(&tmp, &tmp, &D_801ED68C[D_801ED8DC]);
                    if (func_80158DC4(&tmp, D_8028F89C, a->unkD8->unk058[D_801ED8DC].unk18, &hit) != 0.0f) {
                        skip = 0;
                        D_8028F890 = hit;
                        a->unk34 = tmp;
                        break;
                    }
                }
            }
        }
        for (j = 0; j < 4; j++) {
            if (a->unkD8->unk000[j] != NULL && D_8028F8BC != a->unkD8->unk000[j]) {
                if (D_8028F8BC->unk00 * a->unkD8->unk000[j]->unk00 + D_8028F8BC->unk04 * a->unkD8->unk000[j]->unk04 +
                    D_8028F8BC->unk08 * a->unkD8->unk000[j]->unk08 > 0.95) {
                    if (ABS(D_8028F8BC->unk0C - a->unkD8->unk000[j]->unk0C) <= 0.5) {
                        skip = 1;
                    }
                }
            }
        }
        if (!skip) {
            hit = a->unk34;
            mv2.x = a->unk34.x - D_8028F890.x;
            mv2.y = a->unk34.y - D_8028F890.y;
            mv2.z = a->unk34.z - D_8028F890.z;
            if (a == &D_8029F978) {
                if (D_801ED8D4 == 0 && mv2.y < 0.0f && a->unk58.y < 0.0f) {
                    c = *(Vec3f *)&D_8028F8BC->unk10[0];
                    VADD(&c, &c, (Vec3f *)&D_8028F8BC->unk10[3]);
                    VADD(&c, &c, (Vec3f *)&D_8028F8BC->unk10[6]);
                    VSCALE(&c, 1.0 / 3.0);
                    VSUB(&c, &c, &a->unk34);
                    if (VDOT(&mv2, &c) > 0.0f && VDOT(&a->unk58, &c) > 0.0f) {
                        func_80139D70(sprintf(D_8025D578, "COLLISION PROB FOUND!!!!!!!!!!!!!!!!!!!!\n"));
                        func_801492D4(&mv2);
                    }
                }
            }
            if ((D_801ED8D4 == 0 || a->unkD8->unk188 == 0) && a->unk58.y < -3.75) {
                a->unk40 = a->unk34;
            }
            VADD(&mv2, &mv2, &D_801ED68C[D_801ED8DC]);
            func_80149568(&mv2);
            func_80148CC8(&a->unk34, &D_8028F890, &mv2, a->unkD8->unk058[D_801ED8DC].unk18);
            VSUB(&a->unk34, &a->unk34, &D_801ED68C[D_801ED8DC]);
            if (D_8028F89C != NULL) {
                a->unk58.x = tmp.x - D_8028F890.x;
                a->unk58.y = tmp.y - D_8028F890.y;
                a->unk58.z = tmp.z - D_8028F890.z;
                func_80149568(&a->unk58);
                a->unk58.x *= a->unk74 * a->unkD0->unk20;
                a->unk58.y *= a->unk74 * a->unkD0->unk20;
                a->unk58.z *= a->unk74 * a->unkD0->unk20;
            } else {
                VSUB(&a->unk58, &a->unk34, &a->unk40);
                if ((D_801ED8D4 == 0 || a->unkD8->unk188 == 0) && vy < -3.75) {
                    func_80149568(&a->unk58);
                    a->unk58.x *= a->unk74 * a->unkD0->unk20;
                    a->unk58.y *= a->unk74 * a->unkD0->unk20;
                    a->unk58.z *= a->unk74 * a->unkD0->unk20;
                }
                len = sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z);
                if (len != 0.0f && D_8028F8C4 < len) {
                    a->unk58.x *= D_8028F8C4 / len;
                    a->unk58.z *= D_8028F8C4 / len;
                }
            }
        }
    }
    if (D_801ED8D4 == 0) {
        if (D_8028F880[0] != NULL) {
            a->unkD8->unk044[0] = 0;
        } else {
            a->unkD8->unk044[0]++;
        }
    }
    for (i = 0; i < D_801ED8D4; i++) {
        for (j = 0; j < 4; j++) {
            if (a->unkD8->unk000[i] == D_8028F880[j] && a->unkD8->unk000[i] != NULL) {
                a->unkD8->unk044[i]++;
                break;
            }
        }
        if (j == 4) {
            a->unkD8->unk044[i] = 0;
        }
    }
    if (D_801ED8D4 < 2) {
        return;
    }
    skip = 1;
    for (i = 0; i < D_801ED8D4; i++) {
        len = (&D_801ED6EC[a->unkD8->unk040[i]])->x * a->unkD8->unk000[i]->unk00 +
              (&D_801ED6EC[a->unkD8->unk040[i]])->y * a->unkD8->unk000[i]->unk04 +
              (&D_801ED6EC[a->unkD8->unk040[i]])->z * a->unkD8->unk000[i]->unk08 + a->unkD8->unk000[i]->unk0C;
        if (len < a->unkD8->unk058[a->unkD8->unk040[i]].unk18 - 0.1) {
            len = a->unkD8->unk058[a->unkD8->unk040[i]].unk18 - len - 0.1 + 1.0;
            skip = 0;
            break;
        }
    }
    if (skip) {
        return;
    }
    tmp.x = tmp.y = tmp.z = 0.0f;
    for (i = 0; i < D_801ED8D4; i++) {
        tmp.x += a->unkD8->unk000[i]->unk00;
        tmp.y += a->unkD8->unk000[i]->unk04;
        tmp.z += a->unkD8->unk000[i]->unk08;
    }
    func_80149568(&tmp);
    func_80148D0C(&a->unk34, &tmp, len);
    func_80148D0C(&a->unk58, &tmp, len / 2.5);
}

/* Reflects the unit vector arg0 in the plane whose normal is arg1.
 * Non-static __inline because func_80158F84 has this body open-coded
 * (0x80159860..0x801598CC) while the ROM also has the function out of line,
 * here.  Same construct as func_801A8E54 in src/code_801A8E30.c. */
__inline void func_80158D44(Vec3f *arg0, Vec3f *arg1) {
    f32 d;

    func_80149568(arg0);
    d = -(arg0->x * arg1->x + arg0->y * arg1->y + arg0->z * arg1->z);
    func_80148D0C(arg0, arg1, d + d);
    func_80149568(arg0);
}

f32 func_80158DC4(Vec3f *arg0, Poly *arg1, f32 arg2, Vec3f *arg3) {
    Vec3f d;
    f32 t;
    f32 dist;
    s16 i;

    for (i = 0; i < 3; i++) {
        if (*(arg1->unk10 + i + 18) == -1.0f) {
            continue;
        }
        t = *(arg1->unk10 + i * 3 + 9) * arg0->x + *(arg1->unk10 + i * 3 + 10) * arg0->y + *(arg1->unk10 + i * 3 + 11) * arg0->z -
            (*(arg1->unk10 + i * 3) * *(arg1->unk10 + i * 3 + 9) + *(arg1->unk10 + i * 3 + 1) * *(arg1->unk10 + i * 3 + 10) +
             *(arg1->unk10 + i * 3 + 2) * *(arg1->unk10 + i * 3 + 11));
        if (t < 0.0f || t > *(arg1->unk10 + i + 18)) {
            continue;
        }
        func_80148CC8(arg3, (Vec3f *)&arg1->unk10[i * 3], (Vec3f *)&arg1->unk10[i * 3 + 9], t);
        d.x = arg0->x - arg3->x;
        d.y = arg0->y - arg3->y;
        d.z = arg0->z - arg3->z;
        dist = d.x * d.x + d.y * d.y + d.z * d.z;
        if (dist < arg2 * arg2) {
            return sqrtf(dist);
        }
    }
    return 0.0f;
}

/* What func_80158F84 reads of four of a platform's blocks (tags in
 * include/structs.h, completed per file): the spin block's axis flags, its
 * angles and its inertia; the path block's state; the crumble block's two
 * counters; the push block's axis flags and mass. */
struct PlatSpin {
    /* 0x00 */ u8    pad00[4];
    /* 0x04 */ s8    unk04[3];
    /* 0x07 */ u8    pad07[0x19];
    /* 0x20 */ s32   unk20;
    /* 0x24 */ u8    pad24[0x18];
    /* 0x3C */ f32   unk3C;
    /* 0x40 */ u8    pad40[0x10];
    /* 0x50 */ Vec3f unk50;
    /* 0x5C */ u8    pad5C[0x14];
    /* 0x70 */ f32   unk70;
};

struct PlatPath {
    /* 0x00 */ u8  pad00[0x50];
    /* 0x50 */ s16 unk50;
};

struct PlatCrumb {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
};

struct PlatPush {
    /* 0x00 */ s8  unk00[3];
    /* 0x03 */ u8  pad03;
    /* 0x04 */ f32 unk04;
};

/* One row of the surface-material table at 0x801ED74C, stride 0x1C, as
 * code_8015C350.c has it. */
typedef struct SurfType {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
} SurfType;

extern SurfType D_801ED74C[];
extern s16 D_801E7620;
extern s32 D_80297910;

void func_801B48DC(f32 y, Actor *a, Vec3f *dir, s16 flag);
void func_801B52BC(f32 x, f32 y, f32 z, f32 arg3, s32 count, Vec3f *dir, s32 arg6, s16 arg7);
void func_801B3408(void);
s32 func_8016225C(Actor *arg0, Plat *arg1);
void func_8015CE38(Vec3f *arg0, Plat *arg1, Vec3f *arg2, s32 arg3);
void func_801489F0(Quat *dst, Quat *src);
f32 func_80147460(f32 y, f32 x);

/* A vector against a plane's normal. */
#define PDOT(v, p) ((v)->x * (p)->unk00 + (v)->y * (p)->unk04 + (v)->z * (p)->unk08)

/* One actor against one triangle (p; plat is the platform it belongs to, or
 * NULL for the level's own).  Returns bit 0: stop testing this actor; bit 1:
 * four planes found, stop; bit 2: the triangle made a splash.
 *
 * For each of the actor's spheres, last to first: the sphere's centre is
 * taken from func_8015C1D4's table; if it is behind the plane while the
 * actor's position a frame ago was in front, it is walked back towards that
 * position (twenty steps at most).  The centre is projected on the plane and
 * tested against the triangle as func_8015B878 does.
 *  - Off the triangle: the edges (func_80158DC4).  A hit is recorded in the
 *    edge globals; func_80157708 resolves it.
 *  - On it: the plane is added to the actor's contacts (unkD8: plane,
 *    point, sphere, floor flag), the actor is put back on the surface, and
 *    its velocity is reflected (func_80158D44, inlined) into refl[].
 *    `bounced` says the reflection is to be used: not for a slow actor at
 *    rest, not on a plane already stood on a frame ago, not at a grazing
 *    angle.  A bounce throws the surface's effects (kinds 5 and 0xC), kicks
 *    the actor's spin, applies the platform's own damping per axis and
 *    leaves the velocity for the next sphere in sp118; otherwise the actor
 *    lands, with the landing effects.
 * Then what the triangle's kind does to this actor (6 and 9 hurt), and what
 * the actor does to the platform: flags, the push (unk40: the platform takes
 * the actor's momentum along the normal, capped at unk1C), the tilt (flag
 * 0x10000, about the horizontal axis through the contact) and the spin
 * (unk2C: one axis turns, `axis`; the torque is the tangential velocity
 * times the lever arm).  A spinning platform then carries the actor round.
 *
 * What the ROM decided (measured against the ROM with the whole file
 * compiled around it; scores are words of 2408, LCS where the length
 * differs):
 *  - axis, bounced, res and i are declared in that order: all four live in
 *    the frame (0x17C, 0x184, 0x18C, 0x194; the function has more values
 *    than registers), and reload hands out slots in pseudo order, which is
 *    declaration order.
 *  - `axis` is one variable three times over: the walk-back's step count,
 *    the index into last frame's planes and the platform's spin axis all use
 *    the slot at 0x17C.
 *  - three float variables serve the whole function, as one does in
 *    func_8016A058: fa is $f20 (the approach angle's cosine, the ball's
 *    speed, two lengths, the angle round the axis), fb $f22 (the push depth,
 *    the tangential speed) and fc $f24 (the torque, the radius).  Variables
 *    of their own take other registers.  vn, the landing speed, is its own:
 *    $f4, a register a value that crossed a call could not have.
 *  - the first early return is one `||` of the two pairs: one 0.0f in $f2
 *    for all four compares.
 *  - `if (!(x <= 0.0f)) continue;`, `!(fb >= 0.0f)` and `!(ABS(fb) < 0.25)`
 *    are the compares the ROM makes (c.le, c.le, c.lt with the branch on
 *    false); cc1 does not invert a float compare, so the source had them
 *    this way round, most likely as early exits.  Likewise
 *    `D_8028F89C->unk04 > p->unk04` loads the global's operand first.
 *  - refl[] is reached three ways and the ROM tells them apart: through the
 *    vector macros and the struct copies as `(base + n*12)` with the frame
 *    offset in the displacement (0x40($v0), 0x80159830); by plain members
 *    and as a call argument off the address of refl itself, which loop.c
 *    hoists (`addiu $t0,$sp,0x60` at 0x801590A8, kept at 0x19C); and, for the
 *    one component picked by k, through a pointer to the element: rv.
 *    `(&refl[n].x)[k] *= s` and `((f32 *)&refl[n])[k] *= s` both give the
 *    first form there (2302), and without rv the address of refl is not
 *    hoisted at all and the frame is 8 bytes smaller.
 *  - `res |= 4` stands BEHIND each func_801B52BC call.  The ROM has it
 *    ahead of the jal (0x80159D88): res crosses calls anyway, so sched1 is
 *    free to move the insn up past the call, and does.  Ahead of the call in
 *    the source it is emitted before the arguments, a block earlier.
 *  - the first func_801B52BC call's speed is the whole product written in
 *    the argument, and the ROM evaluates it four times, once per arm of
 *    MIN(MAX(ABS())); the second has it in vn and evaluates it once.
 *  - the bounce test's four reasons are one condition (the ROM stores the 0
 *    in the slot of each branch); written as an if/else chain the last arm
 *    becomes a mask (`sltiu/negu/and`).
 *  - the push block is the else of an empty test: the ROM tests the three
 *    states with `==` and `||` and branches round the block when one holds.
 *    Negated, fold turns the test into three `!=` anded together.  Both
 *    plainer spellings were built and neither matches: `if (!(A || B ||
 *    ...)) { block }` and the De Morgan form (`!=` joined by `&&`) each give
 *    2404 of 2408 words, the same length, differing at 0x8015A8B4 and
 *    0x8015A8BC..0x8015A8C4 (the same four words in both).  So the empty
 *    then-arm stays.
 *  - inside `if (a == &D_8029F978 ...)` the ball is named: the ROM's loads
 *    are absolute.  (In func_80157708 the same shape is `a->`; there cse
 *    folds a's value into the addresses, here it does not reach.)
 *  - `hit` is reused for the vector from the platform's centre, and the two
 *    statements behind the normalise of spD8 compute a vector nothing reads
 *    (0x8015B110..0x8015B170); the ROM has them.
 *  - the loop counters: k for the loop with calls in it ($s0), j for the
 *    three without ($v1, $a0).  One counter for all four is one register.
 *  - bounced is cleared and res set in that order at the top, and in the
 *    spin axis loop the zero test comes first (the ROM's `bnel` takes the
 *    non-zero arm). */
s32 func_80158F84(Actor *a, Poly *p, Plat *plat) {
    Vec3f pos;
    Vec3f proj;
    Vec3f hit;
    Vec3f sp50;
    Vec3f refl[10];
    Vec3f spD8;
    Vec3f spE8;
    Vec3f spF8;
    Vec3f sp108;
    Vec3f sp118;
    Vec3f sp128;
    u32 others[3];
    Quat sp148;
    Quat sp158;
    Quat sp168;
    u32 axis;
    s32 bounced;
    s32 res;
    s32 i;
    Vec3f *n;
    s32 onTop;
    u32 k;
    u32 j;
    u32 m;
    f32 d;
    f32 r;
    f32 u;
    f32 v;
    f32 s;
    f32 t;
    f32 dist;
    f32 fa;
    f32 fb;
    f32 fc;
    f32 vn;

    bounced = 0;
    res = 0;
    if ((p->unk6C == 0.0f && p->unk70 == 0.0f) || (p->unk64 == 0.0f && p->unk68 == 0.0f)) {
        return 0;
    }
    n = (Vec3f *)p;
    for (i = a->unkD8->unk18B - 1; i >= 0; i--) {
        if (a->unkD8->unk058[i].flags & 4) {
            continue;
        }
        if (res & 2) {
            return res;
        }
        if (bounced) {
            a->unk58 = sp118;
        }
        pos = D_801ED6EC[i];
        d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->unk0C);
        r = a->unkD8->unk058[i].unk18;
        if (d > 0.0f) {
            if (!(-(a->unk40.x * n->x + a->unk40.y * n->y + a->unk40.z * n->z + p->unk0C) <= 0.0f)) {
                continue;
            }
            axis = 0;
            while (d > 0.0f) {
                func_80149398(&pos, &pos, 0.9f, &a->unk40, 0.1f);
                d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->unk0C);
                if (++axis == 20) {
                    pos = a->unk40;
                    d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->unk0C);
                    break;
                }
            }
        }
        if (r < -d) {
            continue;
        }
        func_80148CC8(&proj, &pos, n, d);
        u = (&proj.x)[p->unk75] - p->unk10[p->unk75];
        v = (&proj.x)[p->unk76] - p->unk10[p->unk76];
        t = -1.0f;
        if (p->unk64 == 0.0f) {
            s = u / p->unk68;
            if (s >= -0.001 && s <= 1.001) {
                t = (v - s * p->unk70) / p->unk6C;
            }
        } else {
            s = (v * p->unk64 - u * p->unk6C) / (p->unk70 * p->unk64 - p->unk68 * p->unk6C);
            if (s >= -0.001 && s <= 1.001) {
                t = (u - s * p->unk68) / p->unk64;
            }
        }
        if (t < -0.001 || t + s > 1.001) {
            dist = func_80158DC4(&pos, p, r, &hit);
            if (dist == 0.0f) {
                continue;
            }
            if (n->y > 0.2 && a->unk58.y < 0.0f) {
                a->unkD8->unk18A |= 2;
            } else {
                a->unkD8->unk18A |= 4;
            }
            D_8028F890 = hit;
            D_8028F8C0 = dist;
            D_8028F8BC = p;
            D_8028F89C = NULL;
            D_801ED8DC = i;
            if (plat != NULL && plat->unk38 != NULL && plat->unk38->unk50 == -3 && a->unk20 == 2) {
                if (D_801E7530[0].unk01 == 0x13) {
                    func_80178134(0x6E, &a->unk34, 100, 0x80);
                } else if (D_801E7530[0].unk01 == 0x28) {
                    func_801AA8D4(a);
                    a->unk24 = 1;
                }
                if (a != &D_8029F978) {
                    a->unk20 = 4;
                }
                plat->unk38->unk50 = 1;
                plat->unk78 = 2;
            }
            if (a->unk28 & 0x80) {
                a->unk24 = 1;
                res |= 1;
            }
            bounced = 0;
        } else {
            dist = func_80158DC4(&D_8028F8A0, p, r, &hit);
            if (dist != 0.0f) {
                D_8028F890 = hit;
                D_8028F8C0 = dist;
                D_8028F8BC = p;
                D_801ED8DC = i;
                if (D_8028F89C == NULL || D_8028F89C->unk04 > p->unk04) {
                    D_8028F89C = p;
                }
            }
            a->unkD8->unk000[D_801ED8D4] = p;
            a->unkD8->unk18A |= 1;
            a->unkD8->unk010[D_801ED8D4] = proj;
            a->unkD8->unk040[D_801ED8D4] = i;
            if (n->y > 0.0f) {
                a->unkD8->unk054[D_801ED8D4] = 1;
            }
            D_801ED8D4++;
            if (D_801ED8D4 == 4) {
                res |= 2;
            }
            if (D_801ED684 != 0) {
                if (a == &D_8028F8E0) {
                    D_8028F9C8.unk188[D_801ED8D4 - 1] = -d;
                }
                return res;
            }
            func_80148CC8(&a->unk34, &proj, n, r);
            VSUB(&a->unk34, &a->unk34, &D_801ED68C[i]);
            if (a->unk28 & 0x80) {
                a->unk24 = 1;
                bounced = 0;
                res |= 1;
            } else {
                refl[D_801ED8D8] = a->unk58;
                if (plat != NULL) {
                    VSUB(&refl[D_801ED8D8], &refl[D_801ED8D8], &plat->act.unk58);
                }
                func_80158D44(&refl[D_801ED8D8], n);
                if (D_8028F8C0 == 0.0f && ABS(a->unk58.y) < 2.0 && a->unk58.y < 0.0f) {
                    refl[D_801ED8D8].y = 0.0f;
                }
                bounced = 1;
                if ((a->unk28 & 1) && ABS(a->unk58.y) < D_801ED680 && a->unk74 < D_801ED680 * 2) {
                    bounced = 0;
                } else {
                    if (D_8028F880[0] != NULL) {
                        for (axis = 0; axis < 4; axis++) {
                            if (D_8028F880[axis] == p) {
                                if (a->unkD8->unk044[axis] > 0) {
                                    bounced = 0;
                                }
                            }
                        }
                    }
                    spD8 = a->unk58;
                    func_80149568(&spD8);
                    fa = spD8.x * n->x + spD8.y * n->y + spD8.z * n->z;
                    if (fa > -0.3 || (fa > -0.8 && (a->unkD0->unk20 <= 0.0f || a->unkD8->unk188 != 0))) {
                        bounced = 0;
                    }
                }
                if (bounced == 1) {
                    if (p->unk74 == 5) {
                        func_801B48DC(pos.y + d + 2.0f, a, (Vec3f *)p, 1);
                    }
                    if (p->unk74 == 0xC) {
                        func_801B52BC(proj.x + p->unk00, proj.y + p->unk04, proj.z + p->unk08,
                                      MIN(MAX(ABS(PDOT(&a->unk58, p)) / 4.0f, 1.0f), 5.0f), 2, (Vec3f *)p,
                                      D_80297910, 0x800);
                        res |= 4;
                    }
                    if (a->unkD0->unk30 != 0.0f && !(a->unk28 & 0x2000000)) {
                        func_801B10B8(a, n, -(a->unk58.x * n->x + a->unk58.y * n->y + a->unk58.z * n->z) / 25.0f,
                                      a->unkD0->unk30);
                    }
                    if (plat != NULL) {
                        if (plat->unk14 & 0x200) {
                            func_8015CE38(&D_8028F8C8, plat, &a->unk34, 0);
                        }
                        for (k = 0; k < 3; k++) {
                            if (plat->unk74[k] != 0) {
                                Vec3f *rv;

                                func_80178134(0x12, &a->unk34, 100, func_80147000(0x32) + 100);
                                rv = &refl[D_801ED8D8];
                                (&rv->x)[k] *= plat->unk70;
                            }
                        }
                    }
                    if (a->unkD0->unk20 >= 0.0f) {
                        sp118 = refl[D_801ED8D8];
                        sp118.x *= a->unk74 * D_801ED74C[p->unk74].unk04;
                        sp118.y *= a->unk74 * D_801ED74C[p->unk74].unk04;
                        sp118.z *= a->unk74 * D_801ED74C[p->unk74].unk04;
                        a->unkD8->unk054[D_801ED8D4 - 1] = 0;
                        func_80148D0C(&D_8028F8B0, &refl[D_801ED8D8], D_801ED74C[p->unk74].unk04);
                        D_801ED8D8++;
                        D_801ED8E0++;
                    } else {
                        bounced = 0;
                        D_801ED8E0++;
                    }
                }
                if (bounced == 0 || a->unkD0->unk20 <= 0.0f) {
                    if (p->unk74 == 5) {
                        func_801B614C(&pos, &a->unk58, plat, pos.y + d + 2.0f, D_8028F8C4, (Quat *)p);
                    }
                    if (p->unk74 == 0xC) {
                        vn = PDOT(&a->unk58, p);
                        if (vn < -0.5) {
                            func_801B52BC(proj.x + p->unk00, proj.y + p->unk04, proj.z + p->unk08,
                                          MIN(MAX(ABS(vn) / 4.0f, 1.0f), 5.0f), 1, (Vec3f *)p, D_80297910, 0x800);
                            res |= 4;
                        }
                    }
                    if (p->unk04 > 0.3 || (a->unk28 & 0x8000)) {
                        a->unkD8->unk178 = plat;
                    }
                }
            }
        }
        if (a == &D_8029F978 && D_8029F468.unk1F == 6 && D_802902D8.unkDC->unk02 != 0x41 && D_801E7620 == 0) {
            VSUB(&sp128, &D_8029F978.unk34, &D_8029F978.unk40);
            fa = ABS(PDOT(&sp128, p));
            fa = MAX(fa, ABS(PDOT(&D_8029F978.unk58, p)));
            if (D_801ED74C[p->unk74].unk14 < fa ||
                (D_801ED74C[p->unk74].unk14 < D_8029F978.unk74 && D_801ED74C[p->unk74].unk14 / 1.5 < fa)) {
                func_801B3408();
                res |= 1;
                break;
            }
        }
        func_8015C1D4((Obj *)a);
        if (p->unk74 == 6) {
            if (a->unk28 & 0x400000) {
                a->unk24 = 1;
                if (a == &D_8029F978) {
                    func_801B0DDC();
                    res |= 1;
                    break;
                }
                if (a == &D_802902D8) {
                    func_801743A8(0, -1);
                    break;
                }
                if (a->unkD4->unk02 != -1) {
                    func_80195D50(&D_802996E8[a->unkD4->unk02]);
                    break;
                }
                goto plat_part;
            }
        }
        if (p->unk74 == 9) {
            if (a == &D_802902D8 ||
                (a == &D_8029F978 && D_8029F978.unk2C == &D_802902D8 && D_8028FBD8.unk23 == 0)) {
                func_801743A8(0, 1);
                break;
            }
        }
    plat_part:
        if (plat == NULL) {
            continue;
        }
        if ((plat->unk14 & 0x100) && (a->unk28 & 0x200)) {
            if (a->unk74 > 1.0f || (a->unk20 == 0x10 && i != 0)) {
                plat->unk14 |= 2;
            }
        }
        if ((plat->unk14 & 0x40000) && a == &D_8029F978 && D_8029F468.unk1F == 1 && a->unk74 > 6.0f) {
            if (a->unk2C == NULL || (a->unk2C == &D_802902D8 && D_8028FBD8.unk23 != 0)) {
                plat->unk14 |= 2;
            }
        }
        if ((a->unk28 & 0x400) && (plat->act.unk28 & 0x400)) {
            a->unkD8->unk178 = plat;
        }
        a->unkD8->unk180 = plat;
        if (plat->unk14 & 8) {
            a->unkD4->unk0B = 1;
        }
        if (plat->unk14 & 0x4000) {
            if (a == &D_802902D8) {
                func_801743A8(1, 1);
                res |= 1;
                break;
            }
            if (a == &D_8029F978) {
                func_801B0DDC();
                res |= 1;
                break;
            }
        }
        if (func_8016225C(a, plat) != 0) {
            bounced = 0;
            res |= 1;
            break;
        }
        if (plat->unk3C != NULL && plat->unk3C->unk02 > 0 && plat->unk3C->unk00 == 0 &&
            !(a->unk28 & 0x40000000)) {
            plat->unk3C->unk00 = 1;
        }
        if (plat != NULL && plat->unk38 != NULL && plat->unk38->unk50 == -3 && a->unk20 == 2) {
            if (D_801E7530[0].unk01 == 0x13) {
                func_80178134(0x6E, &a->unk34, 100, 0x80);
            } else if (D_801E7530[0].unk01 == 0x28) {
                func_801AA8D4(a);
                a->unk24 = 1;
            }
            if (a != &D_8029F978) {
                a->unk20 = 4;
            }
            plat->unk38->unk50 = 1;
            plat->unk78 = 2;
        }
        if (plat->unk2C != NULL) {
            spE8 = plat->unk2C->unk50;
            axis = 0;
            m = 0;
            for (j = 0; j < 3; j++) {
                if (plat->unk2C->unk04[j] == 0) {
                    others[m++] = j;
                } else {
                    axis = j;
                }
            }
        }
        if (a->unkD0->unk00 != 0.0f) {
            if (plat->unk40 == NULL || plat->unk40->unk04 == 0.0f || (a->unk28 & 0x40000000) ||
                (a == &D_802902D8 &&
                 (D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 5 || D_802902D8.unkD4->unk04 == 0xB))) {
            } else {
                VSUB(&spF8, &a->unk58, &plat->act.unk58);
                onTop = 0;
                if (a->unkD8->unk178 == plat || a->unkD8->unk17C == plat) {
                    onTop = 1;
                    if (plat->act.unk58.y <= 0.0f) {
                        spF8.y = -D_801ED680;
                    } else {
                        spF8.y = -plat->act.unk58.y - D_801ED680;
                    }
                    if ((plat->act.unk28 & 0x200000) && (a->unk28 & 0x200000)) {
                        onTop = 0;
                        if (a->unkD4->unk09 != 0) {
                            spF8.y = spF8.y / 2.0f;
                        } else {
                            plat->act.unk58.y *= 0.9;
                            spF8.y /= 1.2;
                        }
                    }
                }
                spF8.x *= a->unkD0->unk00 / plat->unk40->unk04;
                spF8.y *= a->unkD0->unk00 / plat->unk40->unk04;
                spF8.z *= a->unkD0->unk00 / plat->unk40->unk04;
                if (!onTop) {
                    fb = -(n->x * spF8.x + n->y * spF8.y + n->z * spF8.z) - 0.2;
                } else {
                    fb = -spF8.y;
                }
                if (fb > 0.0f) {
                    sp50 = *n;
                    sp50.x *= -fb;
                    sp50.y *= -fb;
                    sp50.z *= -fb;
                    for (j = 0; j < 3; j++) {
                        if (plat->unk40->unk00[j] == 0) {
                            (&sp50.x)[j] = 0.0f;
                        }
                    }
                    VADD(&plat->act.unk58, &plat->act.unk58, &sp50);
                    plat->act.unk74 = sqrtf(plat->act.unk58.x * plat->act.unk58.x + plat->act.unk58.y * plat->act.unk58.y +
                                            plat->act.unk58.z * plat->act.unk58.z);
                    if (plat->unk1C < plat->act.unk74) {
                        plat->act.unk58.x *= plat->unk1C / plat->act.unk74;
                        plat->act.unk58.y *= plat->unk1C / plat->act.unk74;
                        plat->act.unk58.z *= plat->unk1C / plat->act.unk74;
                        plat->act.unk74 = plat->unk1C;
                    }
                }
            }
            if (plat->unk14 & 0x10000) {
                func_80149428(&sp108, &a->unk34, &plat->act.unk34);
                fa = sqrtf(sp108.x * sp108.x + sp108.z * sp108.z);
                if (fa != 0.0f) {
                    sp148.xyz.z = sp108.x / fa;
                    sp148.xyz.x = -sp108.z / fa;
                    sp148.xyz.y = 0.0f;
                    sp148.w = a->unkD0->unk00 * a->unk58.y * fa / plat->unk2C->unk70;
                    func_80148C3C(&sp168, &sp148);
                    func_80148C3C(&sp158, &plat->act.unkAC);
                    func_801488C0(&sp148, &sp158, &sp168);
                    func_801489F0(&plat->act.unkAC, &sp148);
                }
            }
            if ((plat->unk14 & 0x10) && !(a->unk28 & 0x40000000)) {
                VSUB(&sp50, &a->unk58, &plat->act.unk58);
                if (a->unk28 & 1) {
                    sp50.y -= D_801ED680;
                }
                fa = sqrtf((&sp50.x)[others[0]] * (&sp50.x)[others[0]] + (&sp50.x)[others[1]] * (&sp50.x)[others[1]]);
                if (fa != 0.0f) {
                    (&sp50.x)[others[0]] /= fa;
                    (&sp50.x)[others[1]] /= fa;
                }
                fb = (&sp50.x)[others[0]] * (&p->unk00)[others[0]] + (&sp50.x)[others[1]] * (&p->unk00)[others[1]];
                if (!(fb >= 0.0f)) {
                    VSUB(&spD8, &proj, &plat->act.unk34);
                    if (plat->unk2C->unk3C != 0.0f) {
                        func_801490AC(&spD8, &spD8, -plat->unk2C->unk3C);
                    }
                    fc = sqrtf((&spD8.x)[others[0]] * (&spD8.x)[others[0]] +
                               (&spD8.x)[others[1]] * (&spD8.x)[others[1]]) * (-fb * fa);
                    fb = (&sp50.x)[others[0]] * (&spD8.x)[others[1]] - (&sp50.x)[others[1]] * (&spD8.x)[others[0]];
                    if (!(ABS(fb) < 0.25)) {
                        fc *= fb;
                        plat->unk2C->unk20 = 0;
                        fc *= a->unkD0->unk00;
                        fc /= plat->unk2C->unk70 * 100000.0f;
                        if (axis == 1) {
                            plat->unk2C->unk50.y += fc;
                        } else {
                            (&plat->unk2C->unk50.x)[axis] -= fc;
                        }
                    }
                }
            }
        }
        if (plat->unk2C == NULL || (plat->unk14 & 0x10000)) {
            continue;
        }
        if (!(others[0] < 3 && others[1] < 3)) {
            if (res & 1) {
                break;
            }
            continue;
        }
        if ((&spE8.x)[axis] == 0.0f) {
            continue;
        }
        if (a->unkD8->unk184 == plat) {
            continue;
        }
        VSUB(&hit, &proj, &plat->act.unk34);
        (&hit.x)[axis] = 0.0f;
        fc = sqrtf(hit.x * hit.x + hit.y * hit.y + hit.z * hit.z);
        fa = func_80147460((&hit.x)[others[1]], (&hit.x)[others[0]]);
        if (axis == 1) {
            fa += spE8.y;
        } else {
            fa -= (&spE8.x)[axis];
        }
        (&spD8.x)[others[0]] = (&hit.x)[others[0]] - fc * cosf(fa);
        (&spD8.x)[others[1]] = (&hit.x)[others[1]] - fc * sinf(fa);
        (&spD8.x)[axis] = 0.0f;
        func_80149568(&spD8);
        VSUB(&hit, &a->unk34, &proj);
        VADD(&hit, &hit, &D_801ED68C[i]);
        if ((&spE8.x)[axis] != 0.0f && (plat->unk14 & 0x10)) {
            for (j = 0; a->unkD8->unk000[j] != NULL; j++) {
                if (p != a->unkD8->unk000[j]) {
                    if (VDOT(&spD8, (Vec3f *)a->unkD8->unk000[j]) < -0.5) {
                        (&plat->unk2C->unk50.x)[axis] = -(&plat->unk2C->unk50.x)[axis] * a->unkD0->unk20;
                    }
                }
            }
        }
        if (axis == 1) {
            continue;
        }
        spD8.x *= fc * ABS((&spE8.x)[axis]);
        spD8.y *= fc * ABS((&spE8.x)[axis]);
        spD8.z *= fc * ABS((&spE8.x)[axis]);
        VADD(&a->unk58, &a->unk58, &spD8);
        VSUB(&a->unk40, &a->unk40, &spD8);
        if (D_801ED8D8 != 0) {
            VADD(&sp118, &sp118, &spD8);
            VSUB(&D_8028F8B0, &D_8028F8B0, &refl[D_801ED8D8 - 1]);
            func_80148D0C(&spD8, &refl[D_801ED8D8 - 1], a->unk74);
            func_80149568(&spD8);
            VADD(&D_8028F8B0, &D_8028F8B0, &spD8);
        }
        a->unk74 = sqrtf(a->unk58.x * a->unk58.x + a->unk58.y * a->unk58.y + a->unk58.z * a->unk58.z);
    }
    if (bounced) {
        a->unk58 = sp118;
    }
    return res;
}


/* The five functions below were byte-exact in src/code_8015B524.c before the
 * re-head. Their constants were externs there; they are literals now that
 * the object owns its run. */
f32 func_8015B524(Vec3f *arg0, Poly **arg1, Plat **arg2, Ctx *arg3) {
    Vec3f sp10;
    Vec3f sp20;
    Actor *ent;
    Plat *actor;
    Poly *poly;
    f32 dist;
    f32 best;
    u32 i;

    best = 1000000.0f;
    sp20 = *arg0;
    *arg1 = NULL;
    *arg2 = NULL;
    if (arg3 != NULL) {
        poly = arg3->unk000;
        if (poly != NULL && poly->unk04 >= 0.95 && arg0->y >= arg3->unk014) {
            *arg1 = poly;
            *arg2 = arg3->unk178;
            return arg0->y - arg3->unk014;
        }
    }

    for (ent = D_8026A058.sentinel.unk08; ent != &D_8026A058.sentinel; ent = ent->unk08) {
        func_80149428(&sp10, arg0, &ent->unk34);
        if (sp10.x * sp10.x + sp10.z * sp10.z > ent->unk30 * ent->unk30) {
            continue;
        }
        if (arg0->y - ent->unk34.y - ent->unk30 > best) {
            continue;
        }
        for (i = 0; i < ent->unkC8->unk0C->unk14->unk00; i++) {
            dist = func_8015B878(arg0, &ent->unkE0[i], (f32 *)&sp20, best);
            if (dist != 1000000.0f) {
                best = dist;
                *arg1 = &ent->unkE0[i];
            }
        }
    }

    for (actor = D_802904D0.sentinel.unk00; actor != &D_802904D0.sentinel; actor = actor->unk00) {
        if (actor->unk14 & 0x84) {
            continue;
        }
        if (arg0->y - actor->act.unk34.y - actor->act.unk30 > best) {
            continue;
        }
        func_80149428(&sp10, arg0, &actor->act.unk34);
        if (sp10.x * sp10.x + sp10.z * sp10.z > actor->act.unk30 * actor->act.unk30) {
            continue;
        }
        if (actor->unk6E < D_802004E0) {
            func_8017D7B8(actor);
        }
        for (i = 0; i < actor->act.unkC8->unk0C->unk14->unk00; i++) {
            dist = func_8015B878(arg0, &actor->act.unkE0[i], (f32 *)&sp20, best);
            if (dist != 1000000.0f) {
                best = dist;
                *arg1 = &actor->act.unkE0[i];
                *arg2 = actor;
            }
        }
    }

    dist = -1.0f;
    if (best != 1000000.0f) {
        dist = best;
    }
    return dist;
}

f32 func_8015B878(Vec3f *arg0, Poly *arg1, f32 *arg2, f32 arg3) {
    f32 t;
    f32 u;
    f32 v;
    f32 dx;
    f32 dy;

    if (arg1->unk04 <= 0.0f) {
        return 1000000.0f;
    }
    {
        t = arg0->x * arg1->unk00 + arg0->y * arg1->unk04 + arg0->z * arg1->unk08 + arg1->unk0C;
        t = t / arg1->unk04;
        if (t > 0.0f && t < arg3) {
            arg2[1] = arg0->y - t;
            dx = arg2[arg1->unk75] - arg1->unk10[arg1->unk75];
            dy = arg2[arg1->unk76] - arg1->unk10[arg1->unk76];
            v = -1.0f;
            if (arg1->unk64 == 0.0f) {
                u = dx / arg1->unk68;
                if (u >= -0.001 && u <= 1.001) {
                    v = (dy - u * arg1->unk70) / arg1->unk6C;
                }
            } else {
                u = (dy * arg1->unk64 - dx * arg1->unk6C) / (arg1->unk70 * arg1->unk64 - arg1->unk68 * arg1->unk6C);
                if (u >= -0.001 && u <= 1.001) {
                    v = (dx - u * arg1->unk68) / arg1->unk64;
                }
            }
            if (v < -0.001) {
                return 1000000.0f;
            }
            if (v + u > 1.001) {
                return 1000000.0f;
            }
            return t;
        }
    }
    return 1000000.0f;
}

void func_8015BA6C(Poly *arg0) {
    u32 i;
    f32 m;

    arg0->unk0C = -(*(arg0->unk10 + 0) * arg0->unk00 + *(arg0->unk10 + 1) * arg0->unk04 + *(arg0->unk10 + 2) * arg0->unk08);

    m = MAX(ABS(arg0->unk00), MAX(ABS(arg0->unk04), ABS(arg0->unk08)));
    if (m == ABS(arg0->unk00)) {
        arg0->unk75 = 1;
        arg0->unk76 = 2;
    } else if (m == ABS(arg0->unk04)) {
        arg0->unk75 = 2;
        arg0->unk76 = 0;
    } else {
        arg0->unk75 = 0;
        arg0->unk76 = 1;
    }

    arg0->unk64 = *(arg0->unk10 + 3 + arg0->unk75) - *(arg0->unk10 + arg0->unk75);
    arg0->unk68 = *(arg0->unk10 + 6 + arg0->unk75) - *(arg0->unk10 + arg0->unk75);
    arg0->unk6C = *(arg0->unk10 + 3 + arg0->unk76) - *(arg0->unk10 + arg0->unk76);
    arg0->unk70 = *(arg0->unk10 + 6 + arg0->unk76) - *(arg0->unk10 + arg0->unk76);

    for (i = 0; i < 3; i++) {
        *(arg0->unk10 + i * 3 + 9) = *(arg0->unk10 + (i + 1) % 3 * 3) - *(arg0->unk10 + i * 3);
        *(arg0->unk10 + i * 3 + 10) = *(arg0->unk10 + (i + 1) % 3 * 3 + 1) - *(arg0->unk10 + i * 3 + 1);
        *(arg0->unk10 + i * 3 + 11) = *(arg0->unk10 + (i + 1) % 3 * 3 + 2) - *(arg0->unk10 + i * 3 + 2);
        *(arg0->unk10 + i + 18) = sqrtf(*(arg0->unk10 + i * 3 + 9) * *(arg0->unk10 + i * 3 + 9) +
                                    *(arg0->unk10 + i * 3 + 10) * *(arg0->unk10 + i * 3 + 10) +
                                    *(arg0->unk10 + i * 3 + 11) * *(arg0->unk10 + i * 3 + 11));
        if (*(arg0->unk10 + i + 18) != 0.0f) {
            *(arg0->unk10 + i * 3 + 9) = *(arg0->unk10 + i * 3 + 9) / *(arg0->unk10 + i + 18);
            *(arg0->unk10 + i * 3 + 10) = *(arg0->unk10 + i * 3 + 10) / *(arg0->unk10 + i + 18);
            *(arg0->unk10 + i * 3 + 11) = *(arg0->unk10 + i * 3 + 11) / *(arg0->unk10 + i + 18);
        }
    }
}

void func_8015BE58(Poly *arg0) {
    u32 i;
    f32 m;

    arg0->unk0C = -(*(arg0->unk10 + 0) * arg0->unk00 + *(arg0->unk10 + 1) * arg0->unk04 + *(arg0->unk10 + 2) * arg0->unk08);

    m = MAX(ABS(arg0->unk00), MAX(ABS(arg0->unk04), ABS(arg0->unk08)));

    if (m == ABS(arg0->unk00)) {
        arg0->unk75 = 1;
        arg0->unk76 = 2;
    } else if (m == ABS(arg0->unk04)) {
        arg0->unk75 = 2;
        arg0->unk76 = 0;
    } else {
        arg0->unk75 = 0;
        arg0->unk76 = 1;
    }

    arg0->unk64 = *(arg0->unk10 + 3 + arg0->unk75) - *(arg0->unk10 + arg0->unk75);
    arg0->unk68 = *(arg0->unk10 + 6 + arg0->unk75) - *(arg0->unk10 + arg0->unk75);
    arg0->unk6C = *(arg0->unk10 + 3 + arg0->unk76) - *(arg0->unk10 + arg0->unk76);
    arg0->unk70 = *(arg0->unk10 + 6 + arg0->unk76) - *(arg0->unk10 + arg0->unk76);

    for (i = 0; i < 3; i++) {
        *(arg0->unk10 + i * 3 + 9) = *(arg0->unk10 + (i + 1) % 3 * 3) - *(arg0->unk10 + i * 3);
        *(arg0->unk10 + i * 3 + 10) = *(arg0->unk10 + (i + 1) % 3 * 3 + 1) - *(arg0->unk10 + i * 3 + 1);
        *(arg0->unk10 + i * 3 + 11) = *(arg0->unk10 + (i + 1) % 3 * 3 + 2) - *(arg0->unk10 + i * 3 + 2);
        if (*(arg0->unk10 + i + 18) != 0.0f) {
            *(arg0->unk10 + i * 3 + 9) = *(arg0->unk10 + i * 3 + 9) / *(arg0->unk10 + i + 18);
            *(arg0->unk10 + i * 3 + 10) = *(arg0->unk10 + i * 3 + 10) / *(arg0->unk10 + i + 18);
            *(arg0->unk10 + i * 3 + 11) = *(arg0->unk10 + i * 3 + 11) / *(arg0->unk10 + i + 18);
        }
    }
}

void func_8015C1D4(Obj *obj) {
    Vec3f *pA;
    Vec3f *pB;
    u32 i;

    pA = D_801ED6EC;
    pB = D_801ED68C;
    for (i = 0; i < obj->unkD8->unk18B; i++) {
        if (obj->unkD8->unk58[i].unk22 & 0x20) {
            pA[i] = obj->unk34;
            pB[i].x = pB[i].y = pB[i].z = 0.0f;
        } else if (obj->unkD8->unk58[i].unk22 & 0x10) {
            pA[i] = obj->unkD8->unk58[i].unk00;
            pB[i].x = pA[i].x - obj->unk34.x;
            pB[i].y = pA[i].y - obj->unk34.y;
            pB[i].z = pA[i].z - obj->unk34.z;
        } else {
            func_801499A0(&pB[i], &obj->unkD8->unk58[i], obj->unk9C);
            pA[i].x = pB[i].x + obj->unk34.x;
            pA[i].y = pB[i].y + obj->unk34.y;
            pA[i].z = pB[i].z + obj->unk34.z;
        }
    }
}
