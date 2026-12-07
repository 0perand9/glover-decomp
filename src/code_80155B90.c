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

#pragma GLOBAL_ASM("asm/nonmatchings/code_80155B90/func_80155D54.s")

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


#pragma GLOBAL_ASM("asm/nonmatchings/code_80155B90/func_80157708.s")

void func_80158D44(Vec3f *arg0, Vec3f *arg1) {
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_80155B90/func_80158F84.s")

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
