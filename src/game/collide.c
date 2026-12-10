#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "landload.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "records.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "water.h"
#include "wind.h"

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801ED680,
 * 0x801ED8E4), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). OWNER BY POSITION: the block lies between two runs of linker
 * fill ("@D@@MBEDD@Z." at 0x801ED674, "ABV1@@Z\0?equ" at 0x801ED8E4), so it
 * is one object's whole .data; it is the next object with data after
 * objbank.c (whose word is behind the first fill) in text order, and
 * this object references most of it and its last four words alone. The
 * three bytes at 0x801ED685 are cc1's `.align 2`.
 *
 * include/collide.h declares gGravity, gCollideRecordOnly, gSphereOffset,
 * gSpherePos and gSurfTypes; src/game/player.c declares gContactCount
 * itself. The other three are this file's alone and static. */
f32 gGravity = 1.2f;
u8 gCollideRecordOnly = 0;
static f32 gSweepSteps = 10.0f;
/* Two tables of eight vectors (0x60 bytes each, the distance to the next).
 * src/game/collect.c reaches [3] of the second at 0x801ED710. */
Vec3f gSphereOffset[8] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
};
Vec3f gSpherePos[8] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
};
/* The surface kinds, indexed by a plane's material byte (stride 0x1C, as the
 * ROM indexes it). Fourteen: 0x188 bytes, to this object's own words. */
SurfType gSurfTypes[14] = {
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 10.0f, 1.0f },
    { 0.5f, 1.0f, 1.0f, 0.25f, 1.0f, 14.0f, 1.0f },
    { 6.0f, 1.0f, 6.0f, 36.0f, 1.0f, 10.0f, 3.0f },
    { 0.3f, 0.6f, 1.0f, 0.09f, 1.0f, 17.0f, 1.0f },
    { 1.0f, 0.7f, 1.0f, 1.0f, 1.0f, 14.0f, 1.0f },
    { 0.6f, 0.8f, 1.0f, 0.36f, 1.0f, 12.0f, 1.0f },
    { 1.0f, 0.5f, 1.0f, 1.0f, 1.0f, 17.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 0.2f, 10.0f, 1.0f },
    { 3.0f, 1.0f, 3.0f, 9.0f, 1.0f, 10.0f, 1.5f },
    { 0.5f, 0.7f, 1.0f, 1.0f, 1.0f, 15.0f, 1.0f },
    { 0.9f, 0.9f, 0.9f, 0.81f, 1.0f, 15.0f, 1.0f },
    { 7.0f, 1.0f, 7.0f, 49.0f, 1.0f, 10.0f, 4.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 10.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 10.0f, 1.0f },
};
/* The contact state actorCollideWorld clears and actorCollidePoly fills (see the
 * note there):
 * gContactCount the planes touched, gBounceCount those stood on, gEdgeSphere the
 * sphere that hit an edge, gImpactCount touched in all. src/game/player.c
 * reads the first as an s32. */
u32 gContactCount = 0;
static u32 gBounceCount = 0;
static u32 gEdgeSphere = 0;
static s32 gImpactCount = 0;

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
 * 1. FILL. startDrawing's jr $ra is at 0x80155B78 and its delay slot at
 *    0x80155B7C; the twelve bytes "14000000 03000000 0A000000" at 0x80155B84
 *    are the SN object record padding that object up to 0x80155B90. Non-zero,
 *    three words, above an already-spent delay slot -- so neither a delay
 *    slot nor a one-word pad. check_boundaries.py: FILL, proof.
 *
 * 2. OPTIMISATION LEVEL, measured for BOTH objects and not inherited from a
 *    neighbour. `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame-pointer
 *    setup) occurs 15 times in [0x80150110, 0x80155B90) -- once at the head
 *    of every one of that object's fifteen functions -- and NOT ONCE in
 *    [0x80155B90, 0x8015C350). actorConfineToSphere instead saves $f20-$f25 and
 *    $s0/$s1 across calls with no frame pointer at all, which SN cc1 never
 *    does at -O0. A different optimisation level cannot be the same
 *    translation unit. Same mechanism that fixed sched.c's head.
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
 * 12-byte asm segment splits them and splat names actorConfineToSphere by itself.
 *
 * OPT LEVEL: -O2, measured as above. The assembler stays at -O1 as it does
 * for every game TU: at gas's default -O2 a store-to-global macro's second
 * half is pulled into the preceding jr $ra delay slot and the function comes
 * out four bytes short.
 *
 * RODATA: run 26, ROM 0x7EA0..0x81B4 (vram 0x80106EA0..0x801071B4), owned:
 * a ".rodata, collide.c" subsegment in glover.yaml, which has the
 * derivation. So a function here writes its floating constants as ordinary C
 * literals -- 1.0f, 0.95 -- and fixup_asm appends them to the function's pool
 * in first-use order with no alignment, as the period assembler did: the
 * doubles at 4 mod 8 (findFloor's 0.95 at 0x80107164) and the four
 * separate 1000000.0f of that function are the trace of it. Never as an
 * extern, which is how this file named them while the run was unclaimed.
 * Within the run the order of the units in this file IS the order of the
 * bytes.
 */



typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;
    /* 0x0C */ f32 d;
    /* 0x10 */ f32 v[21];
    /* 0x64 */ f32 e1u;
    /* 0x68 */ f32 e2u;
    /* 0x6C */ f32 e1v;
    /* 0x70 */ f32 e2v;
    /* 0x74 */ u8  surf;
    /* 0x75 */ u8  axisU;
    /* 0x76 */ u8  axisV;
    /* 0x77 */ u8  pad77;
} Poly;

typedef struct Ctx {
    /* 0x000 */ Poly  *unk000;
    /* 0x004 */ u8     pad004[0x10];
    /* 0x014 */ f32    unk014;
    /* 0x018 */ u8     pad018[0x160];
    /* 0x178 */ Plat *unk178;
} Ctx;

typedef struct Holder {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ Actor *unk0C;
} Holder;









#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern f32 sqrtf(f32);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
f32 findFloor(Vec3f *arg0, Poly **arg1, Plat **arg2, Ctx *arg3);
static f32 polyFloorDist(Vec3f *arg0, Poly *arg1, f32 *arg2, f32 arg3);
void vec3Reflect(Vec3f *arg0, Vec3f *arg1);
static f32 polyEdgeDist(Vec3f *arg0, Poly *arg1, f32 arg2, Vec3f *arg3);

extern void quatToMtx(Quat *q, f32 *m);


/* The head of this object's .rodata run (rcsid run 26): the unreferenced
 * "$Revision:" pair every source file in this ROM emits, written as the two
 * `#ident` lines it came from. cc1 puts them at the head of .rdata, unlabelled
 * and unaligned: 0x24 bytes, the ROM's (src/game/input.c has the
 * measurement, notes/STITCH_FREE.md the recipe). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void actorConfineToSphere(Actor *obj, Vec3f *arg1, f32 arg2) {
    Vec3f d;
    f32 dist;
    f32 s;
    f32 dot;

    d.x = arg1->x - obj->pos.x;
    d.y = arg1->y - obj->pos.y;
    d.z = arg1->z - obj->pos.z;
    dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (dist == 0.0f) {
        return;
    }
    s = 1.0f / dist;
    d.x *= s;
    d.y *= s;
    d.z *= s;
    if (arg2 - obj->radius < dist) {
        if (obj->pos.y < arg1->y) {
            obj->col->unk188 = 1;
        }
        vec3AccScaled(&obj->pos, &d, dist + obj->radius - arg2);
        dot = obj->vel.x * d.x + obj->vel.y * d.y + obj->vel.z * d.z;
        if (dot < 0.0f) {
            vec3AccScaled(&obj->vel, &d, -dot);
        }
        vec3AccScaled(&obj->vel, &d, dist + obj->radius - arg2);
    }
}

void bulletMissileEnd(Actor *b);

/* Collides actor a with every actor of the gActors list, sphere against
 * sphere, and resolves each contact.
 *
 * A candidate o has flag 8, a mass (unkD0->unk00), a kind (unk20) and is not
 * a; the pair is dropped if either holds the other (unk2C), and a candidate
 * with a trigger (unkD4->unk0C) is not collided at all -- only Glover and
 * the ball touching sets gPlayer.unk532.  After the bounding test, every
 * sphere i of a (world position and offset from actorPlaceSpheres's tables)
 * meets every sphere j of o, placed the way actorPlaceSpheres places one.  On
 * contact: damage, the touched bits, the fuses of 0x80-flagged actors; in
 * Glover's state 0x12 the enemy he hit (or the one holding the ball) is
 * flagged and may die; unless either sphere is soft (flag 8), the hits Glover
 * takes or deals (playerDamage) and what a kind-2 actor does to the other;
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
void actorCollideActors(Actor *a) {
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

    if (a->beh->mass == 0.0f) {
        return;
    }
    for (o = gActors.sentinel.next; o != &gActors.sentinel; o = o->next) {
        ok = 0;
        if ((o->flags & ACTOR_FLAG_HIT_ACTORS) && o->beh->mass != 0.0f && o->kind != 0 && o != a) {
            ok = 1;
            if (o->stats != NULL && o->stats->warp != NULL) {
                if ((a == &gPlayerActor && o == &gBall) || (a == &gBall && o == &gPlayerActor)) {
                    if (vec3Dist(&gPlayerActor.pos, &gBall.pos) <=
                        gPlayerActor.radius + gBall.col->spheres[0].unk18) {
                        gPlayer.unk532 = 1;
                    }
                }
                continue;
            }
            if (o->owner == a || o == a->owner) {
                continue;
            }
        }
        if (ok) {
            d.x = a->pos.x - o->pos.x;
            d.y = a->pos.y - o->pos.y;
            d.z = a->pos.z - o->pos.z;
            if (d.x * d.x + d.y * d.y + d.z * d.z > (a->radius + o->radius) * (a->radius + o->radius)) {
                continue;
            }
            for (i = 0; i < a->col->unk18B; i++) {
                if (o == &gBall && (a->col->spheres[i].flags & 2)) {
                    continue;
                }
                if (o == &gPlayerActor && (a->col->spheres[i].flags & 1)) {
                    continue;
                }
                pA = gSpherePos[i];
                pB = gSphereOffset[i];
                for (j = 0; j < o->col->unk18B; j++) {
                    soft = 0;
                    if (a == &gBall && (o->col->spheres[j].flags & 2)) {
                        continue;
                    }
                    if (a == &gPlayerActor && (o->col->spheres[j].flags & 1)) {
                        continue;
                    }
                    if (a->col->spheres[i].flags & 8) {
                        soft = 1;
                    }
                    if (o->col->spheres[j].flags & 8) {
                        soft = 1;
                    }
                    if (o->col->spheres[j].flags & 0x10) {
                        q = o->col->spheres[j].unk00;
                        v.x = q.x - o->pos.x;
                        v.y = q.y - o->pos.y;
                        v.z = q.z - o->pos.z;
                    } else if (o->col->spheres[j].flags & 0x20) {
                        v.x = v.y = v.z = 0.0f;
                        q = o->pos;
                    } else {
                        vec3RotateQuat(&v, &o->col->spheres[j].unk00, &o->orient);
                        q.x = o->pos.x + v.x;
                        q.y = o->pos.y + v.y;
                        q.z = o->pos.z + v.z;
                    }
                    rsum = a->col->spheres[i].unk18;
                    rsum += o->col->spheres[j].unk18;
                    d.x = pA.x - q.x;
                    d.y = pA.y - q.y;
                    d.z = pA.z - q.z;
                    dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
                    if (dist <= rsum) {
                        if (rsum / 2.0f <= a->speed + o->speed) {
                            vec3AddScaled(&a->pos, &a->prevPos, &a->vel, 0.5f);
                            pA.x = a->pos.x + pB.x;
                            pA.y = a->pos.y + pB.y;
                            pA.z = a->pos.z + pB.z;
                            d.x = pA.x - q.x;
                            d.y = pA.y - q.y;
                            d.z = pA.z - q.z;
                            dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
                        }
                        o->stats->health -= a->stats->damage;
                        a->col->unk18A |= 8;
                        o->col->unk18A |= 8;
                        if (a->flags & ACTOR_FLAG_ONE_HIT) {
                            a->timer = 1;
                        }
                        if (o->flags & ACTOR_FLAG_ONE_HIT) {
                            o->timer = 1;
                        }
                        if (gPlayerActor.stats->state == PLAYER_STATE_POUND) {
                            n = -1;
                            if (a == &gPlayerActor) {
                                if (o->stats->enemyIndex != -1) {
                                    n = o->stats->enemyIndex;
                                } else if (o == &gBall) {
                                    gBallState.unk10C |= 8;
                                    if (gBallState.holder != NULL && gBallState.holder->actor.stats != NULL &&
                                        gBallState.holder->actor.stats->enemyIndex != -1) {
                                        gNmes[gBallState.holder->actor.stats->enemyIndex].ai.flags |= 8;
                                    }
                                }
                            } else if (o == &gPlayerActor) {
                                if (a->stats->enemyIndex != -1) {
                                    n = a->stats->enemyIndex;
                                } else if (a == &gBall) {
                                    gBallState.unk10C |= 8;
                                    if (gBallState.holder != NULL && gBallState.holder->actor.stats != NULL &&
                                        gBallState.holder->actor.stats->enemyIndex != -1) {
                                        gNmes[gBallState.holder->actor.stats->enemyIndex].ai.flags |= 8;
                                    }
                                }
                            }
                            if (n != -1 && gNmes[n].actor.unk22 != 2) {
                                gNmes[n].ai.flags |= 8;
                                if (!(gNmes[n].ai.flags & 0x20)) {
                                    nmeHit(&gNmes[n]);
                                }
                                if ((gNmes[n].ai.flags & 1) || gNmes[n].ai.effectTime[2] != 0) {
                                    nmeKill(&gNmes[n]);
                                    return;
                                }
                            }
                        }
                        if (!soft) {
                            if (a == &gPlayerActor && (o->flags & ACTOR_FLAG_KILLS_PLAYER) &&
                                (o->stats == NULL || o->stats->enemyIndex == -1 ||
                                 (!(gNmes[o->stats->enemyIndex].ai.flags & 0x400) &&
                                  gNmes[o->stats->enemyIndex].ai.effectTime[0] == 0))) {
                                if ((o->flags & ACTOR_FLAG_CRUSHES) && gPlayerActor.col->unk188 != 0 &&
                                    o->vel.y < -gGravity) {
                                    playerDamage(3, -1);
                                } else {
                                    playerDamage(0, -1);
                                }
                                return;
                            }
                            if (o == &gPlayerActor && (a->flags & ACTOR_FLAG_KILLS_PLAYER) &&
                                (a->stats == NULL || a->stats->enemyIndex == -1 ||
                                 (!(gNmes[a->stats->enemyIndex].ai.flags & 0x400) &&
                                  gNmes[a->stats->enemyIndex].ai.effectTime[0] == 0))) {
                                if ((a->flags & ACTOR_FLAG_CRUSHES) && gPlayerActor.col->unk188 != 0 &&
                                    a->vel.y < -gGravity) {
                                    playerDamage(3, -1);
                                } else {
                                    playerDamage(0, -1);
                                }
                                return;
                            }
                            if (gPlayerActor.stats->state != PLAYER_STATE_POUND &&
                                !(gPlayerActor.stats->prevState == PLAYER_STATE_POUND && gPlayer.stateFrames < 6)) {
                                if (a == &gPlayerActor && (o->flags & ACTOR_FLAG_HURTS_PLAYER) &&
                                    (o->stats == NULL || o->stats->enemyIndex == -1 ||
                                     (!(gNmes[o->stats->enemyIndex].ai.flags & 0x400) &&
                                      gNmes[o->stats->enemyIndex].ai.effectTime[0] == 0))) {
                                    playerDamage(0, 1);
                                    return;
                                }
                                if (o == &gPlayerActor && (a->flags & ACTOR_FLAG_HURTS_PLAYER) &&
                                    (a->stats == NULL || a->stats->enemyIndex == -1 ||
                                     (!(gNmes[a->stats->enemyIndex].ai.flags & 0x400) &&
                                      gNmes[a->stats->enemyIndex].ai.effectTime[0] == 0))) {
                                    playerDamage(0, 1);
                                    return;
                                }
                            }
                        }
                        if (a->kind == ACTOR_KIND_BALL) {
                            o->flags |= ACTOR_FLAG_TOUCHED_BALL;
                            if (!soft) {
                                if (gGameState[0].level == 0x28 && o->stats->health == 1) {
                                    a->timer = 1;
                                    bulletMissileEnd(a);
                                }
                                if (o->stats == NULL || o->stats->enemyIndex == -1 ||
                                    gNmes[o->stats->enemyIndex].ai.effectTime[0] == 0) {
                                    if (o->flags & ACTOR_FLAG_BURSTS_BALL) {
                                        ballDestroy();
                                        return;
                                    }
                                    if (o->flags & ACTOR_FLAG_HITS_BALL) {
                                        ballHit();
                                    }
                                    if (o->flags & (ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_HURTS_PLAYER | 0x8000000)) {
                                        if (func_8015C4C8() != 0) {
                                            if (o->flags & ACTOR_FLAG_KILLS_PLAYER) {
                                                playerDamage(0, -1);
                                            } else if (o->flags & ACTOR_FLAG_HURTS_PLAYER) {
                                                playerDamage(0, 1);
                                            } else {
                                                playerSetState(9);
                                            }
                                        }
                                        if (o->kind == 8 && o->speed > 6.0f) {
                                            gNmes[o->stats->enemyIndex].ai.effectTime[0] = 50;
                                        }
                                    }
                                }
                            }
                        } else if (o->kind == ACTOR_KIND_BALL) {
                            a->flags |= ACTOR_FLAG_TOUCHED_BALL;
                            if (!soft) {
                                if (gGameState[0].level == 0x28 && a->stats->health == 1) {
                                    o->timer = 1;
                                    bulletMissileEnd(o);
                                }
                                if (a->stats == NULL || a->stats->enemyIndex == -1 ||
                                    gNmes[a->stats->enemyIndex].ai.effectTime[0] == 0) {
                                    if (a->flags & ACTOR_FLAG_BURSTS_BALL) {
                                        ballDestroy();
                                        return;
                                    }
                                    if (a->flags & ACTOR_FLAG_HITS_BALL) {
                                        ballHit();
                                    }
                                    if (a->flags & (ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_HURTS_PLAYER | 0x8000000)) {
                                        if (func_8015C4C8() != 0) {
                                            if (a->flags & ACTOR_FLAG_KILLS_PLAYER) {
                                                playerDamage(0, -1);
                                            } else if (a->flags & ACTOR_FLAG_HURTS_PLAYER) {
                                                playerDamage(0, 1);
                                            } else {
                                                playerSetState(9);
                                            }
                                        }
                                        if (a->kind == 8 && a->speed > 6.0f) {
                                            gNmes[a->stats->enemyIndex].ai.effectTime[0] = 50;
                                        }
                                    }
                                }
                            }
                        }
                        if (a == &gPlayerActor) {
                            o->flags |= ACTOR_FLAG_TOUCHED_PLAYER;
                        } else if (o == &gPlayerActor) {
                            a->flags |= ACTOR_FLAG_TOUCHED_PLAYER;
                        }
                        if (push) {
                            if (o->kind == 0x1D && (a == &gBall || a == &gPlayerActor)) {
                                if (o->vel.y < -gGravity * 1.5) {
                                    a->vel.x = a->vel.y = a->vel.z = 0.0f;
                                    a->vel.x = a->pos.x - o->pos.x;
                                    a->vel.y = a->pos.y - o->pos.y;
                                    a->vel.z = a->pos.z - o->pos.z;
                                    a->vel.x *= 5.0f;
                                    a->vel.y *= 5.0f;
                                    a->vel.z *= 5.0f;
                                    a->vel.y = -o->vel.y * 2.0f;
                                }
                            }
                            if ((a == &gBall && o == &gPlayerActor) || (a == &gPlayerActor && o == &gBall)) {
                                gPlayer.unk532 = 1;
                            }
                            e = a->beh->mass + o->beh->mass;
                            if (dist < 0.1) {
                                dist = 0.1f;
                            }
                            d.x *= 1.0f / dist;
                            d.y *= 1.0f / dist;
                            d.z *= 1.0f / dist;
                            rv.x = a->vel.x - o->vel.x;
                            rv.y = a->vel.y - o->vel.y;
                            rv.z = a->vel.z - o->vel.z;
                            n2 = d;
                            if (a->beh->squashMax != 0.0f) {
                                actorSquash(a, &d,
                                              sqrtf(rv.x * rv.x + rv.y * rv.y + rv.z * rv.z) * o->beh->mass / 250.0f,
                                              a->beh->squashMax);
                            }
                            if (o->beh->squashMax != 0.0f) {
                                nd.x = -d.x;
                                nd.y = -d.y;
                                nd.z = -d.z;
                                actorSquash(o, &nd,
                                              sqrtf(rv.x * rv.x + rv.y * rv.y + rv.z * rv.z) * a->beh->mass / 250.0f,
                                              o->beh->squashMax);
                            }
                            s = a->beh->mass * 2.0f * (n2.x * rv.x + n2.y * rv.y + n2.z * rv.z) / e;
                            n2.x *= s;
                            n2.y *= s;
                            n2.z *= s;
                            vec3AddScaled(&r, &rv, &n2, -o->beh->mass / a->beh->mass);
                            if (o->kind == ACTOR_KIND_PROJECTILE) {
                                r.x *= 2.0f;
                                r.y *= 2.0f;
                                r.z *= 2.0f;
                                if (o->flags & ACTOR_FLAG_ONE_HIT) {
                                    o->owner = a;
                                }
                            }
                            if (a->kind == ACTOR_KIND_PROJECTILE) {
                                n2.x *= 2.0f;
                                n2.y *= 2.0f;
                                n2.z *= 2.0f;
                                if (a->flags & ACTOR_FLAG_ONE_HIT) {
                                    a->owner = o;
                                }
                            }
                            a->vel.x = r.x + o->vel.x;
                            a->vel.y = r.y + o->vel.y;
                            a->vel.z = r.z + o->vel.z;
                            o->vel.x = n2.x + o->vel.x;
                            o->vel.y = n2.y + o->vel.y;
                            o->vel.z = n2.z + o->vel.z;
                            if (a->col->unk188 != 0 && a->vel.y < 0.0f) {
                                a->vel.y *= 0.25;
                            }
                            if (o->col->unk188 != 0 && o->vel.y < 0.0f) {
                                o->vel.y *= 0.25;
                            }
                            if (!(a->flags & ACTOR_FLAG_ONE_HIT) && !(o->flags & ACTOR_FLAG_ONE_HIT)) {
                                if (a->beh->mass != 999999.0f) {
                                    t = (rsum - dist) * o->beh->mass / e;
                                    if (t > 0.0f) {
                                        t += 0.5;
                                    } else {
                                        t -= 0.5;
                                    }
                                    vec3AccScaled(&a->pos, &d, t);
                                }
                                if (o->beh->mass != 999999.0f) {
                                    t = (dist - rsum) * a->beh->mass / e;
                                    if (t > 0.0f) {
                                        t += 0.5;
                                    } else {
                                        t -= 0.5;
                                    }
                                    vec3AccScaled(&o->pos, &d, t);
                                }
                            }
                        }
                        if (o->stats->health < 0) {
                            o->flags |= ACTOR_FLAG_NO_HEALTH;
                        }
                    }
                }
            }
        }
    }
}


/* Mesh triangles into polys: scale, rotate by rot's matrix, and return the
 * largest corner distance. With arg5 set, also take each normal, move it to pos
 * and finish it, as platform.c's platBuildPlanes does for a platform. */
f32 polysFromMesh(MdlMesh *mesh, Vec3f *pos, Poly *polys, Vec3f *scale, Quat *rot, s32 arg5) {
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

    quatToMtx(rot, m);
    max = 0.0f;
    for (i = 0; i < mesh->count; i++) {
        p = &polys[i];
        for (j = 0; j < 3; j++) {
            x = scale->x * mesh->verts[mesh->tris[i].v[j]].x;
            y = scale->y * mesh->verts[mesh->tris[i].v[j]].y;
            z = scale->z * mesh->verts[mesh->tris[i].v[j]].z;
            *(p->v + j * 3) = m[0] * x + m[4] * y + m[8] * z;
            *(p->v + j * 3 + 1) = m[1] * x + m[5] * y + m[9] * z;
            *(p->v + j * 3 + 2) = m[2] * x + m[6] * y + m[10] * z;
            len = sqrtf(*(p->v + j * 3) * *(p->v + j * 3) +
                        *(p->v + j * 3 + 1) * *(p->v + j * 3 + 1) +
                        *(p->v + j * 3 + 2) * *(p->v + j * 3 + 2));
            if (max < len) {
                max = len;
            }
        }
        if (arg5 != 0) {
            sp10.x = *(p->v + 3) - *(p->v + 0);
            sp10.y = *(p->v + 4) - *(p->v + 1);
            sp10.z = *(p->v + 5) - *(p->v + 2);
            sp20.x = *(p->v + 6) - *(p->v + 0);
            sp20.y = *(p->v + 7) - *(p->v + 1);
            sp20.z = *(p->v + 8) - *(p->v + 2);
            vec3Cross((Vec3f *)&p->n.x, &sp10, &sp20);
            vec3Normalize((Vec3f *)&p->n.x);
            for (j = 0; j < 3; j++) {
                *(p->v + j * 3) += pos->x;
                *(p->v + j * 3 + 1) += pos->y;
                *(p->v + j * 3 + 2) += pos->z;
            }
            polyInit(p);
        }
    }
    if (arg5 != 0) {
        for (i = 0; i < mesh->count; i++) {
            polyDropSharedEdges(mesh->count, polys, i);
        }
    }
    return max;
}

/* Marks the edges of polys[i] that need no test of their own. An edge's
 * length is unk10[18 + edge]; -1.0f there is what polyEdgeDist skips.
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
void polyDropSharedEdges(s32 n, Poly *polys, s32 i) {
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
    if (vec3Dist((Vec3f *)(p->v + 0), (Vec3f *)(p->v + 3)) < 0.001 ||
        vec3Dist((Vec3f *)(p->v + 0), (Vec3f *)(p->v + 6)) < 0.001 ||
        vec3Dist((Vec3f *)(p->v + 6), (Vec3f *)(p->v + 3)) < 0.001) {
        *(p->v + 18) = *(p->v + 19) = *(p->v + 20) = -1.0f;
        return;
    }
    for (j = i + 1; j < n; j++) {
        far = 0;
        for (k = 0; k < 3; k++) {
            d = *(polys[j].v + k * 3) * p->n.x + *(polys[j].v + k * 3 + 1) * p->n.y +
                *(polys[j].v + k * 3 + 2) * p->n.z + p->d;
            if (ABS(d) > 0.01) {
                far = 1;
            }
        }
        if (far == 1) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            for (l = 0; l < 3; l++) {
                if (vec3Dist((Vec3f *)(p->v + k * 3), (Vec3f *)(polys[j].v + l * 3)) < 0.01) {
                    next = (k + 1) % 3;
                    for (m = 0; m < 3; m++) {
                        if (vec3Dist((Vec3f *)(p->v + next * 3), (Vec3f *)(polys[j].v + m * 3)) < 0.01) {
                            *(p->v + k + 18) = -1.0f;
                            *(polys[j].v + edge[l + m - 1] + 18) = -1.0f;
                        }
                    }
                }
            }
        }
    }
}


/* The contact state actorCollideWorld clears and actorCollidePoly fills, one actor
 * at a time: how many planes are stood on (gContactCount), bounced off
 * (gBounceCount) and touched in all (gImpactCount), the sphere that hit an edge
 * (gEdgeSphere), the planes of the frame before (gPrevContacts), the edge hit
 * (point gEdgeHit, plane gEdgePoly, distance gEdgeDist), the lowest
 * plane stood on (D_8028F89C), the position and speed at entry (gEntryPos,
 * gEntrySpeedXZ), the sum of the bounces (gBounceSum) and the platforms' push
 * (gPlatPush).  gCollideRecordOnly is set for the camera's two actors, which only
 * record. */
/* THIS OBJECT'S UNINITIALISED VARIABLES: its .bss, vram [0x8028F880,
 * 0x8028F8D4), defined here in address order (their first declarations;
 * COMM_IN_ORDER keeps it; no header declares them). Every gap is the
 * global ladder's (notes/DATA_HIGH_EXTENTS.md). All are this file's alone
 * and static except gBounceSum: a static's alignment is the largest power of
 * two dividing its size, at most 4 (notes/BSS_ALIGNMENT.md), which would put
 * it at 0x8028F8AC; it is at 0x8028F8B0, on the global ladder's 8. */
static Poly *gPrevContacts[4];
static Vec3f gEdgeHit;
static Poly *D_8028F89C;
static Vec3f gEntryPos;
Vec3f gBounceSum;
static Poly *gEdgePoly;
static f32 gEdgeDist;
static f32 gEntrySpeedXZ;
static Vec3f gPlatPush;
static s32 actorCollidePoly(Actor *a, Poly *p, Plat *plat);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define IMPACT(a, k) \
    (ABS((a)->vel.x * (a)->col->planes[k]->n.x + (a)->vel.y * (a)->col->planes[k]->n.y + \
         (a)->vel.z * (a)->col->planes[k]->n.z) * 15.0f)

/* The actor-against-the-world pass: calls actorCollidePoly for every triangle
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
 *  - inside `if (a == &gBall)` the ball is `a`: a->unk58.y and
 *    VSUB(&c, &c, &a->unk34).  cse knows a's value there and folds the three
 *    addresses to constants, which is the ROM's three absolute loads.
 *    Spelled gBall.pos the x load becomes 0x34($s3) -- cse relates the
 *    constant to the register that already holds a + 0x34 for the struct
 *    copy just above -- and the block is scheduled differently (1367 of
 *    1423, LCS).
 *  - `hit = a->unk34;` in the last block is a store nothing reads; the ROM
 *    has it (0x80158548).
 *  - the vector statements are the VADD/VSUB/VSCALE/VDOT macros of
 *    include/maths.h where the ROM has their code (x through a register,
 *    y and z folded).
 *  - gSpherePos[...] in the last loop is reached through its address,
 *    `(&gSpherePos[n])->x`: the ROM forms the table's address once
 *    (0x80158B88) and indexes it; plain element access folds the symbol
 *    into each load.
 *  - `goto done` twice: a result with bit 2 set leaves BOTH list walks, from
 *    inside their inner loops, to the code behind the gCollideRecordOnly test.  The
 *    ROM branches there directly (0x80157928, 0x80157A78 to 0x80157ACC).
 *    Measured without it -- a flag set with `break`, tested behind each
 *    inner loop, in the second walk's condition and in the gCollideRecordOnly test:
 *    1433 instructions for 1423 and a register for the flag.  It is the one
 *    construct here that needs the owner's eye: the goto is what the control
 *    flow is (C has no two-level break) and not a codegen device, but the
 *    contract names gotos.  Revisited 2026-12-09: the exits skip the
 *    gCollideRecordOnly test as well as both loops, so the goto-free C of the same
 *    control flow is the flag above, which the ROM excludes; and the
 *    contract's forbidden list does not in fact name gotos (menu.c
 *    and jalloc.c have landed ones, each forced by the ROM).
 *    Demonstrated, for a ruling (notes/BLANKET_REVISIT.md). */
void actorCollideWorld(Actor *a) {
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

    vy = a->vel.y;
    gContactCount = gBounceCount = gImpactCount = 0;
    D_8028F89C = NULL;
    gBounceSum.x = gBounceSum.y = gBounceSum.z = gPlatPush.x = gPlatPush.y = gPlatPush.z = gEdgeDist = 0.0f;
    gEntryPos = a->pos;
    gEntrySpeedXZ = sqrtf(a->vel.x * a->vel.x + a->vel.z * a->vel.z);
    for (j = 0; j < 4; j++) {
        gPrevContacts[j] = a->col->planes[j];
        a->col->planes[j] = NULL;
    }
    if (a == &gCamEye || a == &gPlayer.probe) {
        gCollideRecordOnly = 1;
    } else {
        gCollideRecordOnly = 0;
    }
    for (o = gPlaneActorList.sentinel.planeNext; o != &gPlaneActorList.sentinel; o = o->planeNext) {
        if (o == a) {
            continue;
        }
        r = a->radius + o->radius;
        r = r * r;
        if (a == &gCamEye && (o->flags & ACTOR_FLAG_CAMERA_PASSES)) {
            continue;
        }
        if (vec3DistSq(&a->pos, &o->pos) > r) {
            continue;
        }
        for (i = 0; i < o->model->root->mesh->count; i++) {
            res = actorCollidePoly(a, &o->planes[i], NULL);
            if (res & 1) {
                return;
            }
            if (res & 2) {
                goto done;
            }
            if (res & 4) {
                o->alpha = 0xD2;
            }
        }
    }
    for (p = gPlatList.sentinel.unk00; p != &gPlatList.sentinel; p = p->unk00) {
        if (p->flags & 0x84) {
            continue;
        }
        if (a == &gCamEye && (p->act.flags & ACTOR_FLAG_CAMERA_PASSES)) {
            continue;
        }
        tmp.x = a->pos.x - p->act.pos.x;
        tmp.y = a->pos.y - p->act.pos.y;
        tmp.z = a->pos.z - p->act.pos.z;
        if (tmp.x * tmp.x + tmp.y * tmp.y + tmp.z * tmp.z >
            (a->radius + p->act.radius) * (a->radius + p->act.radius)) {
            continue;
        }
        if (p->planesFrame < gModeFrames) {
            platUpdatePlanes(p);
        }
        for (i = 0; i < p->act.model->root->mesh->count; i++) {
            res = actorCollidePoly(a, &p->act.planes[i], p);
            if (res & 1) {
                return;
            }
            if (res & 2) {
                goto done;
            }
            if (res & 4) {
                p->act.alpha = 0xD2;
            }
        }
    }
    if (gCollideRecordOnly != 0) {
        return;
    }
done:
    if (a->kind == ACTOR_KIND_BALL || gGameState[0].level == 0x13) {
        if (gImpactCount != 0 || (a->col->planes[0] != NULL && gPrevContacts[0] == NULL)) {
            vol = 0.0f;
            for (j = 0; j < gContactCount; j++) {
                if (vol < MIN(IMPACT(a, j), 100.0f)) {
                    vol = MIN(IMPACT(a, j), 100.0f);
                }
            }
            if (a == &gBall) {
                if (gBallState.growth != 0.0f) {
                    sfxPlayAt(0x88, &a->pos, vol, randInt(0x38) + 100);
                } else {
                    switch (gBallState.kind) {
                    case 0:
                        sfxPlayAt(0x83, &gBall.pos, vol, randInt(0x38) + 100);
                        break;
                    case 1:
                        sfxPlayAt(0x84, &gBall.pos, vol, randInt(0x28) + 20);
                        break;
                    case 2:
                        sfxPlayAt(0x85, &gBall.pos, vol, randInt(0x38) + 100);
                        break;
                    case 3:
                        sfxPlayAt(0x86, &gBall.pos, vol, randInt(0x24) + 110);
                        break;
                    case 4:
                        sfxPlayAt(0x87, &gBall.pos, vol, randInt(0x38) + 100);
                        break;
                    case 6:
                        sfxPlayAt(0x89, &gBall.pos, vol, randInt(0x24) + 110);
                        break;
                    }
                }
            } else {
                sfxPlayAt(0x83, &a->pos, vol, 0x80);
            }
        }
    }
    if (gBounceCount != 0) {
        if (a->vel.y < -3.0) {
            a->damping = a->beh->damping;
        }
        gBounceSum.x *= a->speed * a->beh->bounce / gBounceCount;
        gBounceSum.y *= a->speed * a->beh->bounce / gBounceCount;
        gBounceSum.z *= a->speed * a->beh->bounce / gBounceCount;
        a->vel = gBounceSum;
    } else {
        if (a->flags & ACTOR_FLAG_GRAVITY) {
            VSUB(&a->vel, &a->pos, &a->prevPos);
        } else {
            vecXZSub(&a->vel, &a->pos, &a->prevPos);
        }
        if (gPhysicsOn != 0 && (a->flags & ACTOR_FLAG_GRAVITY) && ABS(a->vel.y) < 0.1) {
            a->vel.y = a->vel.y - gGravity / 7.0f;
        }
        len = sqrtf(a->vel.x * a->vel.x + a->vel.z * a->vel.z);
        if (len != 0.0f && gEntrySpeedXZ < len) {
            a->vel.x *= gEntrySpeedXZ / len;
            a->vel.z *= gEntrySpeedXZ / len;
        }
        if (a->stats != NULL && a->stats->unk08 != 0) {
            vec3Normalize(&a->vel);
            a->vel.x *= a->speed;
            a->vel.y *= a->speed;
            a->vel.z *= a->speed;
        }
    }
    mv.x = a->pos.x - a->prevPos.x;
    mv.y = a->pos.y - a->prevPos.y;
    mv.z = a->pos.z - a->prevPos.z;
    if (sqrtf(mv.x * mv.x + mv.z * mv.z) < a->beh->minSpeed) {
        a->vel.x = a->vel.z = 0.0f;
    }
    velAddPush(&a->vel.x, &gPlatPush.x);
    if (gEdgeDist != 0.0f) {
        skip = 0;
        if (D_8028F89C != NULL) {
            skip = 1;
            if ((gContactCount == 0 || a->col->unk188 == 0) && a->vel.y < -3.75 &&
                (gContactCount == 0 || (gContactCount == 1 && a->col->planes[0] == D_8028F89C))) {
                for (i = 0; i <= gSweepSteps; i++) {
                    vec3Combine(&tmp, &a->pos, i / gSweepSteps, &a->prevPos, 1.0 - i / gSweepSteps);
                    VADD(&tmp, &tmp, &gSphereOffset[gEdgeSphere]);
                    if (polyEdgeDist(&tmp, D_8028F89C, a->col->spheres[gEdgeSphere].unk18, &hit) != 0.0f) {
                        skip = 0;
                        gEdgeHit = hit;
                        a->pos = tmp;
                        break;
                    }
                }
            }
        }
        for (j = 0; j < 4; j++) {
            if (a->col->planes[j] != NULL && gEdgePoly != a->col->planes[j]) {
                if (gEdgePoly->n.x * a->col->planes[j]->n.x + gEdgePoly->n.y * a->col->planes[j]->n.y +
                    gEdgePoly->n.z * a->col->planes[j]->n.z > 0.95) {
                    if (ABS(gEdgePoly->d - a->col->planes[j]->d) <= 0.5) {
                        skip = 1;
                    }
                }
            }
        }
        if (!skip) {
            hit = a->pos;
            mv2.x = a->pos.x - gEdgeHit.x;
            mv2.y = a->pos.y - gEdgeHit.y;
            mv2.z = a->pos.z - gEdgeHit.z;
            if (a == &gBall) {
                if (gContactCount == 0 && mv2.y < 0.0f && a->vel.y < 0.0f) {
                    c = *(Vec3f *)&gEdgePoly->v[0];
                    VADD(&c, &c, (Vec3f *)&gEdgePoly->v[3]);
                    VADD(&c, &c, (Vec3f *)&gEdgePoly->v[6]);
                    VSCALE(&c, 1.0 / 3.0);
                    VSUB(&c, &c, &a->pos);
                    if (VDOT(&mv2, &c) > 0.0f && VDOT(&a->vel, &c) > 0.0f) {
                        debugPrint(sprintf(gDebugBuf, "COLLISION PROB FOUND!!!!!!!!!!!!!!!!!!!!\n"));
                        vec3Negate(&mv2);
                    }
                }
            }
            if ((gContactCount == 0 || a->col->unk188 == 0) && a->vel.y < -3.75) {
                a->prevPos = a->pos;
            }
            VADD(&mv2, &mv2, &gSphereOffset[gEdgeSphere]);
            vec3Normalize(&mv2);
            vec3AddScaled(&a->pos, &gEdgeHit, &mv2, a->col->spheres[gEdgeSphere].unk18);
            VSUB(&a->pos, &a->pos, &gSphereOffset[gEdgeSphere]);
            if (D_8028F89C != NULL) {
                a->vel.x = tmp.x - gEdgeHit.x;
                a->vel.y = tmp.y - gEdgeHit.y;
                a->vel.z = tmp.z - gEdgeHit.z;
                vec3Normalize(&a->vel);
                a->vel.x *= a->speed * a->beh->bounce;
                a->vel.y *= a->speed * a->beh->bounce;
                a->vel.z *= a->speed * a->beh->bounce;
            } else {
                VSUB(&a->vel, &a->pos, &a->prevPos);
                if ((gContactCount == 0 || a->col->unk188 == 0) && vy < -3.75) {
                    vec3Normalize(&a->vel);
                    a->vel.x *= a->speed * a->beh->bounce;
                    a->vel.y *= a->speed * a->beh->bounce;
                    a->vel.z *= a->speed * a->beh->bounce;
                }
                len = sqrtf(a->vel.x * a->vel.x + a->vel.z * a->vel.z);
                if (len != 0.0f && gEntrySpeedXZ < len) {
                    a->vel.x *= gEntrySpeedXZ / len;
                    a->vel.z *= gEntrySpeedXZ / len;
                }
            }
        }
    }
    if (gContactCount == 0) {
        if (gPrevContacts[0] != NULL) {
            a->col->unk044[0] = 0;
        } else {
            a->col->unk044[0]++;
        }
    }
    for (i = 0; i < gContactCount; i++) {
        for (j = 0; j < 4; j++) {
            if (a->col->planes[i] == gPrevContacts[j] && a->col->planes[i] != NULL) {
                a->col->unk044[i]++;
                break;
            }
        }
        if (j == 4) {
            a->col->unk044[i] = 0;
        }
    }
    if (gContactCount < 2) {
        return;
    }
    skip = 1;
    for (i = 0; i < gContactCount; i++) {
        len = (&gSpherePos[a->col->unk040[i]])->x * a->col->planes[i]->n.x +
              (&gSpherePos[a->col->unk040[i]])->y * a->col->planes[i]->n.y +
              (&gSpherePos[a->col->unk040[i]])->z * a->col->planes[i]->n.z + a->col->planes[i]->d;
        if (len < a->col->spheres[a->col->unk040[i]].unk18 - 0.1) {
            len = a->col->spheres[a->col->unk040[i]].unk18 - len - 0.1 + 1.0;
            skip = 0;
            break;
        }
    }
    if (skip) {
        return;
    }
    tmp.x = tmp.y = tmp.z = 0.0f;
    for (i = 0; i < gContactCount; i++) {
        tmp.x += a->col->planes[i]->n.x;
        tmp.y += a->col->planes[i]->n.y;
        tmp.z += a->col->planes[i]->n.z;
    }
    vec3Normalize(&tmp);
    vec3AccScaled(&a->pos, &tmp, len);
    vec3AccScaled(&a->vel, &tmp, len / 2.5);
}

/* Reflects the unit vector arg0 in the plane whose normal is arg1.
 * Non-static __inline because actorCollidePoly has this body open-coded
 * (0x80159860..0x801598CC) while the ROM also has the function out of line,
 * here.  Same construct as bulletLink in src/game/bullet.c. */
__inline void vec3Reflect(Vec3f *arg0, Vec3f *arg1) {
    f32 d;

    vec3Normalize(arg0);
    d = -(arg0->x * arg1->x + arg0->y * arg1->y + arg0->z * arg1->z);
    vec3AccScaled(arg0, arg1, d + d);
    vec3Normalize(arg0);
}

static f32 polyEdgeDist(Vec3f *arg0, Poly *arg1, f32 arg2, Vec3f *arg3) {
    Vec3f d;
    f32 t;
    f32 dist;
    s16 i;

    for (i = 0; i < 3; i++) {
        if (*(arg1->v + i + 18) == -1.0f) {
            continue;
        }
        t = *(arg1->v + i * 3 + 9) * arg0->x + *(arg1->v + i * 3 + 10) * arg0->y + *(arg1->v + i * 3 + 11) * arg0->z -
            (*(arg1->v + i * 3) * *(arg1->v + i * 3 + 9) + *(arg1->v + i * 3 + 1) * *(arg1->v + i * 3 + 10) +
             *(arg1->v + i * 3 + 2) * *(arg1->v + i * 3 + 11));
        if (t < 0.0f || t > *(arg1->v + i + 18)) {
            continue;
        }
        vec3AddScaled(arg3, (Vec3f *)&arg1->v[i * 3], (Vec3f *)&arg1->v[i * 3 + 9], t);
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

void waterSplash(f32 y, Actor *a, Vec3f *dir, s16 flag);
void waterRipples(f32 x, f32 y, f32 z, f32 arg3, s32 count, Vec3f *dir, Texture *arg6, s16 arg7);
/* Defined in actor.c, which takes the platform through a view of its own
 * (`Surf`), so no header declares it. */
s32 actorTouchWarp(Actor *actor, Plat *plat);
void quatToAxisAngle(Quat *dst, Quat *src);
f32 atan2Table(f32 y, f32 x);

/* A vector against a plane's normal. */
#define PDOT(v, p) ((v)->x * (p)->n.x + (v)->y * (p)->n.y + (v)->z * (p)->n.z)

/* One actor against one triangle (p; plat is the platform it belongs to, or
 * NULL for the level's own).  Returns bit 0: stop testing this actor; bit 1:
 * four planes found, stop; bit 2: the triangle made a splash.
 *
 * For each of the actor's spheres, last to first: the sphere's centre is
 * taken from actorPlaceSpheres's table; if it is behind the plane while the
 * actor's position a frame ago was in front, it is walked back towards that
 * position (twenty steps at most).  The centre is projected on the plane and
 * tested against the triangle as polyFloorDist does.
 *  - Off the triangle: the edges (polyEdgeDist).  A hit is recorded in the
 *    edge globals; actorCollideWorld resolves it.
 *  - On it: the plane is added to the actor's contacts (unkD8: plane,
 *    point, sphere, floor flag), the actor is put back on the surface, and
 *    its velocity is reflected (vec3Reflect, inlined) into refl[].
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
 *    playerStateUpdate: fa is $f20 (the approach angle's cosine, the ball's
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
 *  - `res |= 4` stands BEHIND each waterRipples call.  The ROM has it
 *    ahead of the jal (0x80159D88): res crosses calls anyway, so sched1 is
 *    free to move the insn up past the call, and does.  Ahead of the call in
 *    the source it is emitted before the arguments, a block earlier.
 *  - the first waterRipples call's speed is the whole product written in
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
 *  - inside `if (a == &gBall ...)` the ball is named: the ROM's loads
 *    are absolute.  (In actorCollideWorld the same shape is `a->`; there cse
 *    folds a's value into the addresses, here it does not reach.)
 *  - `hit` is reused for the vector from the platform's centre, and the two
 *    statements behind the normalise of spD8 compute a vector nothing reads
 *    (0x8015B110..0x8015B170); the ROM has them.
 *  - the loop counters: k for the loop with calls in it ($s0), j for the
 *    three without ($v1, $a0).  One counter for all four is one register.
 *  - bounced is cleared and res set in that order at the top, and in the
 *    spin axis loop the zero test comes first (the ROM's `bnel` takes the
 *    non-zero arm). */
static s32 actorCollidePoly(Actor *a, Poly *p, Plat *plat) {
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
    if ((p->e1v == 0.0f && p->e2v == 0.0f) || (p->e1u == 0.0f && p->e2u == 0.0f)) {
        return 0;
    }
    n = (Vec3f *)p;
    for (i = a->col->unk18B - 1; i >= 0; i--) {
        if (a->col->spheres[i].flags & 4) {
            continue;
        }
        if (res & 2) {
            return res;
        }
        if (bounced) {
            a->vel = sp118;
        }
        pos = gSpherePos[i];
        d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->d);
        r = a->col->spheres[i].unk18;
        if (d > 0.0f) {
            if (!(-(a->prevPos.x * n->x + a->prevPos.y * n->y + a->prevPos.z * n->z + p->d) <= 0.0f)) {
                continue;
            }
            axis = 0;
            while (d > 0.0f) {
                vec3Combine(&pos, &pos, 0.9f, &a->prevPos, 0.1f);
                d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->d);
                if (++axis == 20) {
                    pos = a->prevPos;
                    d = -(pos.x * n->x + pos.y * n->y + pos.z * n->z + p->d);
                    break;
                }
            }
        }
        if (r < -d) {
            continue;
        }
        vec3AddScaled(&proj, &pos, n, d);
        u = (&proj.x)[p->axisU] - p->v[p->axisU];
        v = (&proj.x)[p->axisV] - p->v[p->axisV];
        t = -1.0f;
        if (p->e1u == 0.0f) {
            s = u / p->e2u;
            if (s >= -0.001 && s <= 1.001) {
                t = (v - s * p->e2v) / p->e1v;
            }
        } else {
            s = (v * p->e1u - u * p->e1v) / (p->e2v * p->e1u - p->e2u * p->e1v);
            if (s >= -0.001 && s <= 1.001) {
                t = (u - s * p->e2u) / p->e1u;
            }
        }
        if (t < -0.001 || t + s > 1.001) {
            dist = polyEdgeDist(&pos, p, r, &hit);
            if (dist == 0.0f) {
                continue;
            }
            if (n->y > 0.2 && a->vel.y < 0.0f) {
                a->col->unk18A |= 2;
            } else {
                a->col->unk18A |= 4;
            }
            gEdgeHit = hit;
            gEdgeDist = dist;
            gEdgePoly = p;
            D_8028F89C = NULL;
            gEdgeSphere = i;
            if (plat != NULL && plat->path != NULL && plat->path->wait == -3 && a->kind == ACTOR_KIND_BALL) {
                if (gGameState[0].level == 0x13) {
                    sfxPlayAt(0x6E, &a->pos, 100, 0x80);
                } else if (gGameState[0].level == 0x28) {
                    bulletMissileEnd(a);
                    a->timer = 1;
                }
                if (a != &gBall) {
                    a->kind = ACTOR_KIND_PROJECTILE;
                }
                plat->path->wait = 1;
                plat->pathStop = 2;
            }
            if (a->flags & ACTOR_FLAG_ONE_HIT) {
                a->timer = 1;
                res |= 1;
            }
            bounced = 0;
        } else {
            dist = polyEdgeDist(&gEntryPos, p, r, &hit);
            if (dist != 0.0f) {
                gEdgeHit = hit;
                gEdgeDist = dist;
                gEdgePoly = p;
                gEdgeSphere = i;
                if (D_8028F89C == NULL || D_8028F89C->n.y > p->n.y) {
                    D_8028F89C = p;
                }
            }
            a->col->planes[gContactCount] = p;
            a->col->unk18A |= 1;
            a->col->unk010[gContactCount] = proj;
            a->col->unk040[gContactCount] = i;
            if (n->y > 0.0f) {
                a->col->unk054[gContactCount] = 1;
            }
            gContactCount++;
            if (gContactCount == 4) {
                res |= 2;
            }
            if (gCollideRecordOnly != 0) {
                if (a == &gCamEye) {
                    gCamera.wallDepth[gContactCount - 1] = -d;
                }
                return res;
            }
            vec3AddScaled(&a->pos, &proj, n, r);
            VSUB(&a->pos, &a->pos, &gSphereOffset[i]);
            if (a->flags & ACTOR_FLAG_ONE_HIT) {
                a->timer = 1;
                bounced = 0;
                res |= 1;
            } else {
                refl[gBounceCount] = a->vel;
                if (plat != NULL) {
                    VSUB(&refl[gBounceCount], &refl[gBounceCount], &plat->act.vel);
                }
                vec3Reflect(&refl[gBounceCount], n);
                if (gEdgeDist == 0.0f && ABS(a->vel.y) < 2.0 && a->vel.y < 0.0f) {
                    refl[gBounceCount].y = 0.0f;
                }
                bounced = 1;
                if ((a->flags & ACTOR_FLAG_GRAVITY) && ABS(a->vel.y) < gGravity && a->speed < gGravity * 2) {
                    bounced = 0;
                } else {
                    if (gPrevContacts[0] != NULL) {
                        for (axis = 0; axis < 4; axis++) {
                            if (gPrevContacts[axis] == p) {
                                if (a->col->unk044[axis] > 0) {
                                    bounced = 0;
                                }
                            }
                        }
                    }
                    spD8 = a->vel;
                    vec3Normalize(&spD8);
                    fa = spD8.x * n->x + spD8.y * n->y + spD8.z * n->z;
                    if (fa > -0.3 || (fa > -0.8 && (a->beh->bounce <= 0.0f || a->col->unk188 != 0))) {
                        bounced = 0;
                    }
                }
                if (bounced == 1) {
                    if (p->surf == SURF_WATER) {
                        waterSplash(pos.y + d + 2.0f, a, (Vec3f *)p, 1);
                    }
                    if (p->surf == SURF_RIPPLE) {
                        waterRipples(proj.x + p->n.x, proj.y + p->n.y, proj.z + p->n.z,
                                      MIN(MAX(ABS(PDOT(&a->vel, p)) / 4.0f, 1.0f), 5.0f), 2, (Vec3f *)p,
                                      gTexBlastRing, 0x800);
                        res |= 4;
                    }
                    if (a->beh->squashMax != 0.0f && !(a->flags & ACTOR_FLAG_NO_BOUNCE_SQUASH)) {
                        actorSquash(a, n, -(a->vel.x * n->x + a->vel.y * n->y + a->vel.z * n->z) / 25.0f,
                                      a->beh->squashMax);
                    }
                    if (plat != NULL) {
                        if (plat->flags & 0x200) {
                            platVelocityAt(&gPlatPush, plat, &a->pos, 0);
                        }
                        for (k = 0; k < 3; k++) {
                            if (plat->unk74[k] != 0) {
                                Vec3f *rv;

                                sfxPlayAt(0x12, &a->pos, 100, randInt(0x32) + 100);
                                rv = &refl[gBounceCount];
                                (&rv->x)[k] *= plat->unk70;
                            }
                        }
                    }
                    if (a->beh->bounce >= 0.0f) {
                        sp118 = refl[gBounceCount];
                        sp118.x *= a->speed * gSurfTypes[p->surf].bounce;
                        sp118.y *= a->speed * gSurfTypes[p->surf].bounce;
                        sp118.z *= a->speed * gSurfTypes[p->surf].bounce;
                        a->col->unk054[gContactCount - 1] = 0;
                        vec3AccScaled(&gBounceSum, &refl[gBounceCount], gSurfTypes[p->surf].bounce);
                        gBounceCount++;
                        gImpactCount++;
                    } else {
                        bounced = 0;
                        gImpactCount++;
                    }
                }
                if (bounced == 0 || a->beh->bounce <= 0.0f) {
                    if (p->surf == SURF_WATER) {
                        waterWake(&pos, &a->vel, plat, pos.y + d + 2.0f, gEntrySpeedXZ, (Quat *)p);
                    }
                    if (p->surf == SURF_RIPPLE) {
                        vn = PDOT(&a->vel, p);
                        if (vn < -0.5) {
                            waterRipples(proj.x + p->n.x, proj.y + p->n.y, proj.z + p->n.z,
                                          MIN(MAX(ABS(vn) / 4.0f, 1.0f), 5.0f), 1, (Vec3f *)p, gTexBlastRing, 0x800);
                            res |= 4;
                        }
                    }
                    if (p->n.y > 0.3 || (a->flags & ACTOR_FLAG_CAP_3D)) {
                        a->col->plats[0] = plat;
                    }
                }
            }
        }
        if (a == &gBall && gBallState.kind == 6 && gPlayerActor.anim->seg != 0x41 && gWarpTimer == 0) {
            VSUB(&sp128, &gBall.pos, &gBall.prevPos);
            fa = ABS(PDOT(&sp128, p));
            fa = MAX(fa, ABS(PDOT(&gBall.vel, p)));
            if (gSurfTypes[p->surf].breakSpeed < fa ||
                (gSurfTypes[p->surf].breakSpeed < gBall.speed && gSurfTypes[p->surf].breakSpeed / 1.5 < fa)) {
                ballShatter();
                res |= 1;
                break;
            }
        }
        actorPlaceSpheres(a);
        if (p->surf == SURF_DEADLY) {
            if (a->flags & ACTOR_FLAG_DIES_ON_DEADLY) {
                a->timer = 1;
                if (a == &gBall) {
                    ballDestroy();
                    res |= 1;
                    break;
                }
                if (a == &gPlayerActor) {
                    playerDamage(0, -1);
                    break;
                }
                if (a->stats->enemyIndex != -1) {
                    nmeKill(&gNmes[a->stats->enemyIndex]);
                    break;
                }
                goto plat_part;
            }
        }
        if (p->surf == SURF_HURT) {
            if (a == &gPlayerActor ||
                (a == &gBall && gBall.owner == &gPlayerActor && gPlayer.unk23 == 0)) {
                playerDamage(0, 1);
                break;
            }
        }
    plat_part:
        if (plat == NULL) {
            continue;
        }
        if ((plat->flags & 0x100) && (a->flags & 0x200)) {
            if (a->speed > 1.0f || (a->kind == 0x10 && i != 0)) {
                plat->flags |= 2;
            }
        }
        if ((plat->flags & 0x40000) && a == &gBall && gBallState.kind == 1 && a->speed > 6.0f) {
            if (a->owner == NULL || (a->owner == &gPlayerActor && gPlayer.unk23 != 0)) {
                plat->flags |= 2;
            }
        }
        if ((a->flags & 0x400) && (plat->act.flags & 0x400)) {
            a->col->plats[0] = plat;
        }
        a->col->plats[2] = plat;
        if (plat->flags & 8) {
            a->stats->unk0B = 1;
        }
        if (plat->flags & 0x4000) {
            if (a == &gPlayerActor) {
                playerDamage(1, 1);
                res |= 1;
                break;
            }
            if (a == &gBall) {
                ballDestroy();
                res |= 1;
                break;
            }
        }
        if (actorTouchWarp(a, plat) != 0) {
            bounced = 0;
            res |= 1;
            break;
        }
        if (plat->crumb != NULL && plat->crumb->breakAt > 0 && plat->crumb->timer == 0 &&
            !(a->flags & ACTOR_FLAG_TOUCHED_PLAYER)) {
            plat->crumb->timer = 1;
        }
        if (plat != NULL && plat->path != NULL && plat->path->wait == -3 && a->kind == ACTOR_KIND_BALL) {
            if (gGameState[0].level == 0x13) {
                sfxPlayAt(0x6E, &a->pos, 100, 0x80);
            } else if (gGameState[0].level == 0x28) {
                bulletMissileEnd(a);
                a->timer = 1;
            }
            if (a != &gBall) {
                a->kind = ACTOR_KIND_PROJECTILE;
            }
            plat->path->wait = 1;
            plat->pathStop = 2;
        }
        if (plat->spin != NULL) {
            spE8 = plat->spin->turn;
            axis = 0;
            m = 0;
            for (j = 0; j < 3; j++) {
                if (plat->spin->axes.b[j] == 0) {
                    others[m++] = j;
                } else {
                    axis = j;
                }
            }
        }
        if (a->beh->mass != 0.0f) {
            if (plat->push == NULL || plat->push->unk04 == 0.0f || (a->flags & ACTOR_FLAG_TOUCHED_PLAYER) ||
                (a == &gPlayerActor &&
                 (gPlayerActor.stats->state == PLAYER_STATE_BALL || gPlayerActor.stats->state == 5 || gPlayerActor.stats->state == 0xB))) {
            } else {
                VSUB(&spF8, &a->vel, &plat->act.vel);
                onTop = 0;
                if (a->col->plats[0] == plat || a->col->plats[1] == plat) {
                    onTop = 1;
                    if (plat->act.vel.y <= 0.0f) {
                        spF8.y = -gGravity;
                    } else {
                        spF8.y = -plat->act.vel.y - gGravity;
                    }
                    if ((plat->act.flags & 0x200000) && (a->flags & 0x200000)) {
                        onTop = 0;
                        if (a->stats->unk09 != 0) {
                            spF8.y = spF8.y / 2.0f;
                        } else {
                            plat->act.vel.y *= 0.9;
                            spF8.y /= 1.2;
                        }
                    }
                }
                spF8.x *= a->beh->mass / plat->push->unk04;
                spF8.y *= a->beh->mass / plat->push->unk04;
                spF8.z *= a->beh->mass / plat->push->unk04;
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
                        if (plat->push->axes[j] == 0) {
                            (&sp50.x)[j] = 0.0f;
                        }
                    }
                    VADD(&plat->act.vel, &plat->act.vel, &sp50);
                    plat->act.speed = sqrtf(plat->act.vel.x * plat->act.vel.x + plat->act.vel.y * plat->act.vel.y +
                                            plat->act.vel.z * plat->act.vel.z);
                    if (plat->maxSpeed < plat->act.speed) {
                        plat->act.vel.x *= plat->maxSpeed / plat->act.speed;
                        plat->act.vel.y *= plat->maxSpeed / plat->act.speed;
                        plat->act.vel.z *= plat->maxSpeed / plat->act.speed;
                        plat->act.speed = plat->maxSpeed;
                    }
                }
            }
            if (plat->flags & 0x10000) {
                vecXZSub(&sp108, &a->pos, &plat->act.pos);
                fa = sqrtf(sp108.x * sp108.x + sp108.z * sp108.z);
                if (fa != 0.0f) {
                    sp148.xyz.z = sp108.x / fa;
                    sp148.xyz.x = -sp108.z / fa;
                    sp148.xyz.y = 0.0f;
                    sp148.w = a->beh->mass * a->vel.y * fa / plat->spin->unk70;
                    axisAngleToQuat(&sp168, &sp148);
                    axisAngleToQuat(&sp158, &plat->act.spin);
                    quatMul(&sp148, &sp158, &sp168);
                    quatToAxisAngle(&plat->act.spin, &sp148);
                }
            }
            if ((plat->flags & 0x10) && !(a->flags & ACTOR_FLAG_TOUCHED_PLAYER)) {
                VSUB(&sp50, &a->vel, &plat->act.vel);
                if (a->flags & ACTOR_FLAG_GRAVITY) {
                    sp50.y -= gGravity;
                }
                fa = sqrtf((&sp50.x)[others[0]] * (&sp50.x)[others[0]] + (&sp50.x)[others[1]] * (&sp50.x)[others[1]]);
                if (fa != 0.0f) {
                    (&sp50.x)[others[0]] /= fa;
                    (&sp50.x)[others[1]] /= fa;
                }
                fb = (&sp50.x)[others[0]] * (&p->n.x)[others[0]] + (&sp50.x)[others[1]] * (&p->n.x)[others[1]];
                if (!(fb >= 0.0f)) {
                    VSUB(&spD8, &proj, &plat->act.pos);
                    if (plat->spin->angle.y != 0.0f) {
                        vec3RotateY(&spD8, &spD8, -plat->spin->angle.y);
                    }
                    fc = sqrtf((&spD8.x)[others[0]] * (&spD8.x)[others[0]] +
                               (&spD8.x)[others[1]] * (&spD8.x)[others[1]]) * (-fb * fa);
                    fb = (&sp50.x)[others[0]] * (&spD8.x)[others[1]] - (&sp50.x)[others[1]] * (&spD8.x)[others[0]];
                    if (!(ABS(fb) < 0.25)) {
                        fc *= fb;
                        plat->spin->unk20 = 0;
                        fc *= a->beh->mass;
                        fc /= plat->spin->unk70 * 100000.0f;
                        if (axis == 1) {
                            plat->spin->turn.y += fc;
                        } else {
                            (&plat->spin->turn.x)[axis] -= fc;
                        }
                    }
                }
            }
        }
        if (plat->spin == NULL || (plat->flags & 0x10000)) {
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
        if (a->col->plats[3] == plat) {
            continue;
        }
        VSUB(&hit, &proj, &plat->act.pos);
        (&hit.x)[axis] = 0.0f;
        fc = sqrtf(hit.x * hit.x + hit.y * hit.y + hit.z * hit.z);
        fa = atan2Table((&hit.x)[others[1]], (&hit.x)[others[0]]);
        if (axis == 1) {
            fa += spE8.y;
        } else {
            fa -= (&spE8.x)[axis];
        }
        (&spD8.x)[others[0]] = (&hit.x)[others[0]] - fc * cosf(fa);
        (&spD8.x)[others[1]] = (&hit.x)[others[1]] - fc * sinf(fa);
        (&spD8.x)[axis] = 0.0f;
        vec3Normalize(&spD8);
        VSUB(&hit, &a->pos, &proj);
        VADD(&hit, &hit, &gSphereOffset[i]);
        if ((&spE8.x)[axis] != 0.0f && (plat->flags & 0x10)) {
            for (j = 0; a->col->planes[j] != NULL; j++) {
                if (p != a->col->planes[j]) {
                    if (VDOT(&spD8, (Vec3f *)a->col->planes[j]) < -0.5) {
                        (&plat->spin->turn.x)[axis] = -(&plat->spin->turn.x)[axis] * a->beh->bounce;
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
        VADD(&a->vel, &a->vel, &spD8);
        VSUB(&a->prevPos, &a->prevPos, &spD8);
        if (gBounceCount != 0) {
            VADD(&sp118, &sp118, &spD8);
            VSUB(&gBounceSum, &gBounceSum, &refl[gBounceCount - 1]);
            vec3AccScaled(&spD8, &refl[gBounceCount - 1], a->speed);
            vec3Normalize(&spD8);
            VADD(&gBounceSum, &gBounceSum, &spD8);
        }
        a->speed = sqrtf(a->vel.x * a->vel.x + a->vel.y * a->vel.y + a->vel.z * a->vel.z);
    }
    if (bounced) {
        a->vel = sp118;
    }
    return res;
}


/* The five functions below were byte-exact in src/code_8015B524.c before the
 * re-head. Their constants were externs there; they are literals now that
 * the object owns its run. */
f32 findFloor(Vec3f *arg0, Poly **arg1, Plat **arg2, Ctx *arg3) {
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
        if (poly != NULL && poly->n.y >= 0.95 && arg0->y >= arg3->unk014) {
            *arg1 = poly;
            *arg2 = arg3->unk178;
            return arg0->y - arg3->unk014;
        }
    }

    for (ent = gPlaneActorList.sentinel.planeNext; ent != &gPlaneActorList.sentinel; ent = ent->planeNext) {
        vecXZSub(&sp10, arg0, &ent->pos);
        if (sp10.x * sp10.x + sp10.z * sp10.z > ent->radius * ent->radius) {
            continue;
        }
        if (arg0->y - ent->pos.y - ent->radius > best) {
            continue;
        }
        for (i = 0; i < ent->model->root->mesh->count; i++) {
            dist = polyFloorDist(arg0, &ent->planes[i], (f32 *)&sp20, best);
            if (dist != 1000000.0f) {
                best = dist;
                *arg1 = &ent->planes[i];
            }
        }
    }

    for (actor = gPlatList.sentinel.unk00; actor != &gPlatList.sentinel; actor = actor->unk00) {
        if (actor->flags & 0x84) {
            continue;
        }
        if (arg0->y - actor->act.pos.y - actor->act.radius > best) {
            continue;
        }
        vecXZSub(&sp10, arg0, &actor->act.pos);
        if (sp10.x * sp10.x + sp10.z * sp10.z > actor->act.radius * actor->act.radius) {
            continue;
        }
        if (actor->planesFrame < gModeFrames) {
            platUpdatePlanes(actor);
        }
        for (i = 0; i < actor->act.model->root->mesh->count; i++) {
            dist = polyFloorDist(arg0, &actor->act.planes[i], (f32 *)&sp20, best);
            if (dist != 1000000.0f) {
                best = dist;
                *arg1 = &actor->act.planes[i];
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

static f32 polyFloorDist(Vec3f *arg0, Poly *arg1, f32 *arg2, f32 arg3) {
    f32 t;
    f32 u;
    f32 v;
    f32 dx;
    f32 dy;

    if (arg1->n.y <= 0.0f) {
        return 1000000.0f;
    }
    {
        t = arg0->x * arg1->n.x + arg0->y * arg1->n.y + arg0->z * arg1->n.z + arg1->d;
        t = t / arg1->n.y;
        if (t > 0.0f && t < arg3) {
            arg2[1] = arg0->y - t;
            dx = arg2[arg1->axisU] - arg1->v[arg1->axisU];
            dy = arg2[arg1->axisV] - arg1->v[arg1->axisV];
            v = -1.0f;
            if (arg1->e1u == 0.0f) {
                u = dx / arg1->e2u;
                if (u >= -0.001 && u <= 1.001) {
                    v = (dy - u * arg1->e2v) / arg1->e1v;
                }
            } else {
                u = (dy * arg1->e1u - dx * arg1->e1v) / (arg1->e2v * arg1->e1u - arg1->e2u * arg1->e1v);
                if (u >= -0.001 && u <= 1.001) {
                    v = (dx - u * arg1->e2u) / arg1->e1u;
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

void polyInit(Poly *arg0) {
    u32 i;
    f32 m;

    arg0->d = -(*(arg0->v + 0) * arg0->n.x + *(arg0->v + 1) * arg0->n.y + *(arg0->v + 2) * arg0->n.z);

    m = MAX(ABS(arg0->n.x), MAX(ABS(arg0->n.y), ABS(arg0->n.z)));
    if (m == ABS(arg0->n.x)) {
        arg0->axisU = 1;
        arg0->axisV = 2;
    } else if (m == ABS(arg0->n.y)) {
        arg0->axisU = 2;
        arg0->axisV = 0;
    } else {
        arg0->axisU = 0;
        arg0->axisV = 1;
    }

    arg0->e1u = *(arg0->v + 3 + arg0->axisU) - *(arg0->v + arg0->axisU);
    arg0->e2u = *(arg0->v + 6 + arg0->axisU) - *(arg0->v + arg0->axisU);
    arg0->e1v = *(arg0->v + 3 + arg0->axisV) - *(arg0->v + arg0->axisV);
    arg0->e2v = *(arg0->v + 6 + arg0->axisV) - *(arg0->v + arg0->axisV);

    for (i = 0; i < 3; i++) {
        *(arg0->v + i * 3 + 9) = *(arg0->v + (i + 1) % 3 * 3) - *(arg0->v + i * 3);
        *(arg0->v + i * 3 + 10) = *(arg0->v + (i + 1) % 3 * 3 + 1) - *(arg0->v + i * 3 + 1);
        *(arg0->v + i * 3 + 11) = *(arg0->v + (i + 1) % 3 * 3 + 2) - *(arg0->v + i * 3 + 2);
        *(arg0->v + i + 18) = sqrtf(*(arg0->v + i * 3 + 9) * *(arg0->v + i * 3 + 9) +
                                    *(arg0->v + i * 3 + 10) * *(arg0->v + i * 3 + 10) +
                                    *(arg0->v + i * 3 + 11) * *(arg0->v + i * 3 + 11));
        if (*(arg0->v + i + 18) != 0.0f) {
            *(arg0->v + i * 3 + 9) = *(arg0->v + i * 3 + 9) / *(arg0->v + i + 18);
            *(arg0->v + i * 3 + 10) = *(arg0->v + i * 3 + 10) / *(arg0->v + i + 18);
            *(arg0->v + i * 3 + 11) = *(arg0->v + i * 3 + 11) / *(arg0->v + i + 18);
        }
    }
}

void polyUpdate(Poly *arg0) {
    u32 i;
    f32 m;

    arg0->d = -(*(arg0->v + 0) * arg0->n.x + *(arg0->v + 1) * arg0->n.y + *(arg0->v + 2) * arg0->n.z);

    m = MAX(ABS(arg0->n.x), MAX(ABS(arg0->n.y), ABS(arg0->n.z)));

    if (m == ABS(arg0->n.x)) {
        arg0->axisU = 1;
        arg0->axisV = 2;
    } else if (m == ABS(arg0->n.y)) {
        arg0->axisU = 2;
        arg0->axisV = 0;
    } else {
        arg0->axisU = 0;
        arg0->axisV = 1;
    }

    arg0->e1u = *(arg0->v + 3 + arg0->axisU) - *(arg0->v + arg0->axisU);
    arg0->e2u = *(arg0->v + 6 + arg0->axisU) - *(arg0->v + arg0->axisU);
    arg0->e1v = *(arg0->v + 3 + arg0->axisV) - *(arg0->v + arg0->axisV);
    arg0->e2v = *(arg0->v + 6 + arg0->axisV) - *(arg0->v + arg0->axisV);

    for (i = 0; i < 3; i++) {
        *(arg0->v + i * 3 + 9) = *(arg0->v + (i + 1) % 3 * 3) - *(arg0->v + i * 3);
        *(arg0->v + i * 3 + 10) = *(arg0->v + (i + 1) % 3 * 3 + 1) - *(arg0->v + i * 3 + 1);
        *(arg0->v + i * 3 + 11) = *(arg0->v + (i + 1) % 3 * 3 + 2) - *(arg0->v + i * 3 + 2);
        if (*(arg0->v + i + 18) != 0.0f) {
            *(arg0->v + i * 3 + 9) = *(arg0->v + i * 3 + 9) / *(arg0->v + i + 18);
            *(arg0->v + i * 3 + 10) = *(arg0->v + i * 3 + 10) / *(arg0->v + i + 18);
            *(arg0->v + i * 3 + 11) = *(arg0->v + i * 3 + 11) / *(arg0->v + i + 18);
        }
    }
}

void actorPlaceSpheres(Actor *obj) {
    Vec3f *pA;
    Vec3f *pB;
    u32 i;

    pA = gSpherePos;
    pB = gSphereOffset;
    for (i = 0; i < obj->col->unk18B; i++) {
        if (obj->col->spheres[i].flags & 0x20) {
            pA[i] = obj->pos;
            pB[i].x = pB[i].y = pB[i].z = 0.0f;
        } else if (obj->col->spheres[i].flags & 0x10) {
            pA[i] = obj->col->spheres[i].unk00;
            pB[i].x = pA[i].x - obj->pos.x;
            pB[i].y = pA[i].y - obj->pos.y;
            pB[i].z = pA[i].z - obj->pos.z;
        } else {
            vec3RotateQuat(&pB[i], &obj->col->spheres[i].unk00, &obj->orient);
            pA[i].x = pB[i].x + obj->pos.x;
            pA[i].y = pB[i].y + obj->pos.y;
            pA[i].z = pB[i].z + obj->pos.z;
        }
    }
}
