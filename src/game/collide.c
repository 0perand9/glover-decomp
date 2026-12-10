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
static f32 sSweepSteps = 10.0f;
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
 * gContactCount the planes touched, sBounceCount those stood on, sEdgeSphere the
 * sphere that hit an edge, sImpactCount touched in all. src/game/player.c
 * reads the first as an s32. */
u32 gContactCount = 0;
static u32 sBounceCount = 0;
static u32 sEdgeSphere = 0;
static s32 sImpactCount = 0;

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
f32 findFloor(Vec3f *pos, Poly **floor, Plat **floorPlat, Ctx *cache);
static f32 polyFloorDist(Vec3f *pos, Poly *poly, f32 *hit, f32 maxDist);
void vec3Reflect(Vec3f *v, Vec3f *normal);
static f32 polyEdgeDist(Vec3f *point, Poly *poly, f32 radius, Vec3f *hit);

extern void quatToMtx(Quat *q, f32 *m);


/* The head of this object's .rodata run (rcsid run 26): the unreferenced
 * "$Revision:" pair every source file in this ROM emits, written as the two
 * `#ident` lines it came from. cc1 puts them at the head of .rdata, unlabelled
 * and unaligned: 0x24 bytes, the ROM's (src/game/input.c has the
 * measurement, notes/STITCH_FREE.md the recipe). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void actorConfineToSphere(Actor *actor, Vec3f *centre, f32 radius) {
    Vec3f dir;
    f32 dist;
    f32 inv;
    f32 dot;

    dir.x = centre->x - actor->pos.x;
    dir.y = centre->y - actor->pos.y;
    dir.z = centre->z - actor->pos.z;
    dist = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (dist == 0.0f) {
        return;
    }
    inv = 1.0f / dist;
    dir.x *= inv;
    dir.y *= inv;
    dir.z *= inv;
    if (radius - actor->radius < dist) {
        if (actor->pos.y < centre->y) {
            actor->col->unk188 = 1;
        }
        vec3AccScaled(&actor->pos, &dir, dist + actor->radius - radius);
        dot = actor->vel.x * dir.x + actor->vel.y * dir.y + actor->vel.z * dir.z;
        if (dot < 0.0f) {
            vec3AccScaled(&actor->vel, &dir, -dot);
        }
        vec3AccScaled(&actor->vel, &dir, dist + actor->radius - radius);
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
 *  - `candidate` is a variable: the ROM clears $a0, sets it inside the test and
 *    tests it behind (0x80155DF0, 0x80155E2C, 0x80155ED4), and the two
 *    rejections inside jump straight to the next actor, which is `continue`
 *    (with `candidate = 0` there, each branch carries the clear in its delay slot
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
void actorCollideActors(Actor *actor) {
    Vec3f delta;
    Vec3f negDelta;
    Vec3f relVel;
    Vec3f velA;
    Vec3f impulse;
    Vec3f posA;
    Vec3f posB;
    Vec3f offsetA;
    Vec3f offsetB;
    Actor *other;
    u32 i;
    u32 j;
    s32 candidate;
    s32 soft;
    s32 enemy;
    s32 push = 1;
    f32 dist;
    f32 rsum;
    f32 massSum;
    f32 share;
    f32 sep;

    if (actor->beh->mass == 0.0f) {
        return;
    }
    for (other = gActors.sentinel.next; other != &gActors.sentinel; other = other->next) {
        candidate = 0;
        if ((other->flags & ACTOR_FLAG_HIT_ACTORS) && other->beh->mass != 0.0f && other->kind != 0 && other != actor) {
            candidate = 1;
            if (other->stats != NULL && other->stats->warp != NULL) {
                if ((actor == &gPlayerActor && other == &gBall) || (actor == &gBall && other == &gPlayerActor)) {
                    if (vec3Dist(&gPlayerActor.pos, &gBall.pos) <=
                        gPlayerActor.radius + gBall.col->spheres[0].unk18) {
                        gPlayer.unk532 = 1;
                    }
                }
                continue;
            }
            if (other->owner == actor || other == actor->owner) {
                continue;
            }
        }
        if (candidate) {
            delta.x = actor->pos.x - other->pos.x;
            delta.y = actor->pos.y - other->pos.y;
            delta.z = actor->pos.z - other->pos.z;
            if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z > (actor->radius + other->radius) * (actor->radius + other->radius)) {
                continue;
            }
            for (i = 0; i < actor->col->unk18B; i++) {
                if (other == &gBall && (actor->col->spheres[i].flags & 2)) {
                    continue;
                }
                if (other == &gPlayerActor && (actor->col->spheres[i].flags & 1)) {
                    continue;
                }
                posA = gSpherePos[i];
                offsetA = gSphereOffset[i];
                for (j = 0; j < other->col->unk18B; j++) {
                    soft = 0;
                    if (actor == &gBall && (other->col->spheres[j].flags & 2)) {
                        continue;
                    }
                    if (actor == &gPlayerActor && (other->col->spheres[j].flags & 1)) {
                        continue;
                    }
                    if (actor->col->spheres[i].flags & 8) {
                        soft = 1;
                    }
                    if (other->col->spheres[j].flags & 8) {
                        soft = 1;
                    }
                    if (other->col->spheres[j].flags & 0x10) {
                        posB = other->col->spheres[j].unk00;
                        offsetB.x = posB.x - other->pos.x;
                        offsetB.y = posB.y - other->pos.y;
                        offsetB.z = posB.z - other->pos.z;
                    } else if (other->col->spheres[j].flags & 0x20) {
                        offsetB.x = offsetB.y = offsetB.z = 0.0f;
                        posB = other->pos;
                    } else {
                        vec3RotateQuat(&offsetB, &other->col->spheres[j].unk00, &other->orient);
                        posB.x = other->pos.x + offsetB.x;
                        posB.y = other->pos.y + offsetB.y;
                        posB.z = other->pos.z + offsetB.z;
                    }
                    rsum = actor->col->spheres[i].unk18;
                    rsum += other->col->spheres[j].unk18;
                    delta.x = posA.x - posB.x;
                    delta.y = posA.y - posB.y;
                    delta.z = posA.z - posB.z;
                    dist = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
                    if (dist <= rsum) {
                        if (rsum / 2.0f <= actor->speed + other->speed) {
                            vec3AddScaled(&actor->pos, &actor->prevPos, &actor->vel, 0.5f);
                            posA.x = actor->pos.x + offsetA.x;
                            posA.y = actor->pos.y + offsetA.y;
                            posA.z = actor->pos.z + offsetA.z;
                            delta.x = posA.x - posB.x;
                            delta.y = posA.y - posB.y;
                            delta.z = posA.z - posB.z;
                            dist = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
                        }
                        other->stats->health -= actor->stats->damage;
                        actor->col->unk18A |= 8;
                        other->col->unk18A |= 8;
                        if (actor->flags & ACTOR_FLAG_ONE_HIT) {
                            actor->timer = 1;
                        }
                        if (other->flags & ACTOR_FLAG_ONE_HIT) {
                            other->timer = 1;
                        }
                        if (gPlayerActor.stats->state == PLAYER_STATE_POUND) {
                            enemy = -1;
                            if (actor == &gPlayerActor) {
                                if (other->stats->enemyIndex != -1) {
                                    enemy = other->stats->enemyIndex;
                                } else if (other == &gBall) {
                                    gBallState.unk10C |= 8;
                                    if (gBallState.holder != NULL && gBallState.holder->actor.stats != NULL &&
                                        gBallState.holder->actor.stats->enemyIndex != -1) {
                                        gNmes[gBallState.holder->actor.stats->enemyIndex].ai.flags |= 8;
                                    }
                                }
                            } else if (other == &gPlayerActor) {
                                if (actor->stats->enemyIndex != -1) {
                                    enemy = actor->stats->enemyIndex;
                                } else if (actor == &gBall) {
                                    gBallState.unk10C |= 8;
                                    if (gBallState.holder != NULL && gBallState.holder->actor.stats != NULL &&
                                        gBallState.holder->actor.stats->enemyIndex != -1) {
                                        gNmes[gBallState.holder->actor.stats->enemyIndex].ai.flags |= 8;
                                    }
                                }
                            }
                            if (enemy != -1 && gNmes[enemy].actor.unk22 != 2) {
                                gNmes[enemy].ai.flags |= 8;
                                if (!(gNmes[enemy].ai.flags & 0x20)) {
                                    nmeHit(&gNmes[enemy]);
                                }
                                if ((gNmes[enemy].ai.flags & 1) || gNmes[enemy].ai.effectTime[2] != 0) {
                                    nmeKill(&gNmes[enemy]);
                                    return;
                                }
                            }
                        }
                        if (!soft) {
                            if (actor == &gPlayerActor && (other->flags & ACTOR_FLAG_KILLS_PLAYER) &&
                                (other->stats == NULL || other->stats->enemyIndex == -1 ||
                                 (!(gNmes[other->stats->enemyIndex].ai.flags & 0x400) &&
                                  gNmes[other->stats->enemyIndex].ai.effectTime[0] == 0))) {
                                if ((other->flags & ACTOR_FLAG_CRUSHES) && gPlayerActor.col->unk188 != 0 &&
                                    other->vel.y < -gGravity) {
                                    playerDamage(3, -1);
                                } else {
                                    playerDamage(0, -1);
                                }
                                return;
                            }
                            if (other == &gPlayerActor && (actor->flags & ACTOR_FLAG_KILLS_PLAYER) &&
                                (actor->stats == NULL || actor->stats->enemyIndex == -1 ||
                                 (!(gNmes[actor->stats->enemyIndex].ai.flags & 0x400) &&
                                  gNmes[actor->stats->enemyIndex].ai.effectTime[0] == 0))) {
                                if ((actor->flags & ACTOR_FLAG_CRUSHES) && gPlayerActor.col->unk188 != 0 &&
                                    actor->vel.y < -gGravity) {
                                    playerDamage(3, -1);
                                } else {
                                    playerDamage(0, -1);
                                }
                                return;
                            }
                            if (gPlayerActor.stats->state != PLAYER_STATE_POUND &&
                                !(gPlayerActor.stats->prevState == PLAYER_STATE_POUND && gPlayer.stateFrames < 6)) {
                                if (actor == &gPlayerActor && (other->flags & ACTOR_FLAG_HURTS_PLAYER) &&
                                    (other->stats == NULL || other->stats->enemyIndex == -1 ||
                                     (!(gNmes[other->stats->enemyIndex].ai.flags & 0x400) &&
                                      gNmes[other->stats->enemyIndex].ai.effectTime[0] == 0))) {
                                    playerDamage(0, 1);
                                    return;
                                }
                                if (other == &gPlayerActor && (actor->flags & ACTOR_FLAG_HURTS_PLAYER) &&
                                    (actor->stats == NULL || actor->stats->enemyIndex == -1 ||
                                     (!(gNmes[actor->stats->enemyIndex].ai.flags & 0x400) &&
                                      gNmes[actor->stats->enemyIndex].ai.effectTime[0] == 0))) {
                                    playerDamage(0, 1);
                                    return;
                                }
                            }
                        }
                        if (actor->kind == ACTOR_KIND_BALL) {
                            other->flags |= ACTOR_FLAG_TOUCHED_BALL;
                            if (!soft) {
                                if (gGameState[0].level == 0x28 && other->stats->health == 1) {
                                    actor->timer = 1;
                                    bulletMissileEnd(actor);
                                }
                                if (other->stats == NULL || other->stats->enemyIndex == -1 ||
                                    gNmes[other->stats->enemyIndex].ai.effectTime[0] == 0) {
                                    if (other->flags & ACTOR_FLAG_BURSTS_BALL) {
                                        ballDestroy();
                                        return;
                                    }
                                    if (other->flags & ACTOR_FLAG_HITS_BALL) {
                                        ballHit();
                                    }
                                    if (other->flags & (ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_HURTS_PLAYER | 0x8000000)) {
                                        if (playerHoldsBall() != 0) {
                                            if (other->flags & ACTOR_FLAG_KILLS_PLAYER) {
                                                playerDamage(0, -1);
                                            } else if (other->flags & ACTOR_FLAG_HURTS_PLAYER) {
                                                playerDamage(0, 1);
                                            } else {
                                                playerSetState(9);
                                            }
                                        }
                                        if (other->kind == 8 && other->speed > 6.0f) {
                                            gNmes[other->stats->enemyIndex].ai.effectTime[0] = 50;
                                        }
                                    }
                                }
                            }
                        } else if (other->kind == ACTOR_KIND_BALL) {
                            actor->flags |= ACTOR_FLAG_TOUCHED_BALL;
                            if (!soft) {
                                if (gGameState[0].level == 0x28 && actor->stats->health == 1) {
                                    other->timer = 1;
                                    bulletMissileEnd(other);
                                }
                                if (actor->stats == NULL || actor->stats->enemyIndex == -1 ||
                                    gNmes[actor->stats->enemyIndex].ai.effectTime[0] == 0) {
                                    if (actor->flags & ACTOR_FLAG_BURSTS_BALL) {
                                        ballDestroy();
                                        return;
                                    }
                                    if (actor->flags & ACTOR_FLAG_HITS_BALL) {
                                        ballHit();
                                    }
                                    if (actor->flags & (ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_HURTS_PLAYER | 0x8000000)) {
                                        if (playerHoldsBall() != 0) {
                                            if (actor->flags & ACTOR_FLAG_KILLS_PLAYER) {
                                                playerDamage(0, -1);
                                            } else if (actor->flags & ACTOR_FLAG_HURTS_PLAYER) {
                                                playerDamage(0, 1);
                                            } else {
                                                playerSetState(9);
                                            }
                                        }
                                        if (actor->kind == 8 && actor->speed > 6.0f) {
                                            gNmes[actor->stats->enemyIndex].ai.effectTime[0] = 50;
                                        }
                                    }
                                }
                            }
                        }
                        if (actor == &gPlayerActor) {
                            other->flags |= ACTOR_FLAG_TOUCHED_PLAYER;
                        } else if (other == &gPlayerActor) {
                            actor->flags |= ACTOR_FLAG_TOUCHED_PLAYER;
                        }
                        if (push) {
                            if (other->kind == 0x1D && (actor == &gBall || actor == &gPlayerActor)) {
                                if (other->vel.y < -gGravity * 1.5) {
                                    actor->vel.x = actor->vel.y = actor->vel.z = 0.0f;
                                    actor->vel.x = actor->pos.x - other->pos.x;
                                    actor->vel.y = actor->pos.y - other->pos.y;
                                    actor->vel.z = actor->pos.z - other->pos.z;
                                    actor->vel.x *= 5.0f;
                                    actor->vel.y *= 5.0f;
                                    actor->vel.z *= 5.0f;
                                    actor->vel.y = -other->vel.y * 2.0f;
                                }
                            }
                            if ((actor == &gBall && other == &gPlayerActor) || (actor == &gPlayerActor && other == &gBall)) {
                                gPlayer.unk532 = 1;
                            }
                            massSum = actor->beh->mass + other->beh->mass;
                            if (dist < 0.1) {
                                dist = 0.1f;
                            }
                            delta.x *= 1.0f / dist;
                            delta.y *= 1.0f / dist;
                            delta.z *= 1.0f / dist;
                            relVel.x = actor->vel.x - other->vel.x;
                            relVel.y = actor->vel.y - other->vel.y;
                            relVel.z = actor->vel.z - other->vel.z;
                            impulse = delta;
                            if (actor->beh->squashMax != 0.0f) {
                                actorSquash(actor, &delta,
                                              sqrtf(relVel.x * relVel.x + relVel.y * relVel.y + relVel.z * relVel.z) * other->beh->mass / 250.0f,
                                              actor->beh->squashMax);
                            }
                            if (other->beh->squashMax != 0.0f) {
                                negDelta.x = -delta.x;
                                negDelta.y = -delta.y;
                                negDelta.z = -delta.z;
                                actorSquash(other, &negDelta,
                                              sqrtf(relVel.x * relVel.x + relVel.y * relVel.y + relVel.z * relVel.z) * actor->beh->mass / 250.0f,
                                              other->beh->squashMax);
                            }
                            share = actor->beh->mass * 2.0f * (impulse.x * relVel.x + impulse.y * relVel.y + impulse.z * relVel.z) / massSum;
                            impulse.x *= share;
                            impulse.y *= share;
                            impulse.z *= share;
                            vec3AddScaled(&velA, &relVel, &impulse, -other->beh->mass / actor->beh->mass);
                            if (other->kind == ACTOR_KIND_PROJECTILE) {
                                velA.x *= 2.0f;
                                velA.y *= 2.0f;
                                velA.z *= 2.0f;
                                if (other->flags & ACTOR_FLAG_ONE_HIT) {
                                    other->owner = actor;
                                }
                            }
                            if (actor->kind == ACTOR_KIND_PROJECTILE) {
                                impulse.x *= 2.0f;
                                impulse.y *= 2.0f;
                                impulse.z *= 2.0f;
                                if (actor->flags & ACTOR_FLAG_ONE_HIT) {
                                    actor->owner = other;
                                }
                            }
                            actor->vel.x = velA.x + other->vel.x;
                            actor->vel.y = velA.y + other->vel.y;
                            actor->vel.z = velA.z + other->vel.z;
                            other->vel.x = impulse.x + other->vel.x;
                            other->vel.y = impulse.y + other->vel.y;
                            other->vel.z = impulse.z + other->vel.z;
                            if (actor->col->unk188 != 0 && actor->vel.y < 0.0f) {
                                actor->vel.y *= 0.25;
                            }
                            if (other->col->unk188 != 0 && other->vel.y < 0.0f) {
                                other->vel.y *= 0.25;
                            }
                            if (!(actor->flags & ACTOR_FLAG_ONE_HIT) && !(other->flags & ACTOR_FLAG_ONE_HIT)) {
                                if (actor->beh->mass != 999999.0f) {
                                    sep = (rsum - dist) * other->beh->mass / massSum;
                                    if (sep > 0.0f) {
                                        sep += 0.5;
                                    } else {
                                        sep -= 0.5;
                                    }
                                    vec3AccScaled(&actor->pos, &delta, sep);
                                }
                                if (other->beh->mass != 999999.0f) {
                                    sep = (dist - rsum) * actor->beh->mass / massSum;
                                    if (sep > 0.0f) {
                                        sep += 0.5;
                                    } else {
                                        sep -= 0.5;
                                    }
                                    vec3AccScaled(&other->pos, &delta, sep);
                                }
                            }
                        }
                        if (other->stats->health < 0) {
                            other->flags |= ACTOR_FLAG_NO_HEALTH;
                        }
                    }
                }
            }
        }
    }
}


/* Mesh triangles into polys: scale, rotate by rot's matrix, and return the
 * largest corner distance. With finish set, also take each normal, move it to pos
 * and finish it, as platform.c's platBuildPlanes does for a platform. */
f32 polysFromMesh(MdlMesh *mesh, Vec3f *pos, Poly *polys, Vec3f *scale, Quat *rot, s32 finish) {
    Vec3f e1;
    Vec3f e2;
    f32 mtx[16];
    Poly *poly;
    s32 i;
    s32 j;
    f32 x;
    f32 y;
    f32 z;
    f32 len;
    f32 max;

    quatToMtx(rot, mtx);
    max = 0.0f;
    for (i = 0; i < mesh->count; i++) {
        poly = &polys[i];
        for (j = 0; j < 3; j++) {
            x = scale->x * mesh->verts[mesh->tris[i].v[j]].x;
            y = scale->y * mesh->verts[mesh->tris[i].v[j]].y;
            z = scale->z * mesh->verts[mesh->tris[i].v[j]].z;
            *(poly->v + j * 3) = mtx[0] * x + mtx[4] * y + mtx[8] * z;
            *(poly->v + j * 3 + 1) = mtx[1] * x + mtx[5] * y + mtx[9] * z;
            *(poly->v + j * 3 + 2) = mtx[2] * x + mtx[6] * y + mtx[10] * z;
            len = sqrtf(*(poly->v + j * 3) * *(poly->v + j * 3) +
                        *(poly->v + j * 3 + 1) * *(poly->v + j * 3 + 1) +
                        *(poly->v + j * 3 + 2) * *(poly->v + j * 3 + 2));
            if (max < len) {
                max = len;
            }
        }
        if (finish != 0) {
            e1.x = *(poly->v + 3) - *(poly->v + 0);
            e1.y = *(poly->v + 4) - *(poly->v + 1);
            e1.z = *(poly->v + 5) - *(poly->v + 2);
            e2.x = *(poly->v + 6) - *(poly->v + 0);
            e2.y = *(poly->v + 7) - *(poly->v + 1);
            e2.z = *(poly->v + 8) - *(poly->v + 2);
            vec3Cross((Vec3f *)&poly->n.x, &e1, &e2);
            vec3Normalize((Vec3f *)&poly->n.x);
            for (j = 0; j < 3; j++) {
                *(poly->v + j * 3) += pos->x;
                *(poly->v + j * 3 + 1) += pos->y;
                *(poly->v + j * 3 + 2) += pos->z;
            }
            polyInit(poly);
        }
    }
    if (finish != 0) {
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
void polyDropSharedEdges(s32 count, Poly *polys, s32 index) {
    u8 edge[3] = { 0, 2, 1 };
    Poly *poly;
    u32 j;
    u32 k;
    u32 l;
    u32 m;
    u32 next;
    s32 far;
    f32 dist;

    poly = &polys[index];
    if (vec3Dist((Vec3f *)(poly->v + 0), (Vec3f *)(poly->v + 3)) < 0.001 ||
        vec3Dist((Vec3f *)(poly->v + 0), (Vec3f *)(poly->v + 6)) < 0.001 ||
        vec3Dist((Vec3f *)(poly->v + 6), (Vec3f *)(poly->v + 3)) < 0.001) {
        *(poly->v + 18) = *(poly->v + 19) = *(poly->v + 20) = -1.0f;
        return;
    }
    for (j = index + 1; j < count; j++) {
        far = 0;
        for (k = 0; k < 3; k++) {
            dist = *(polys[j].v + k * 3) * poly->n.x + *(polys[j].v + k * 3 + 1) * poly->n.y +
                *(polys[j].v + k * 3 + 2) * poly->n.z + poly->d;
            if (ABS(dist) > 0.01) {
                far = 1;
            }
        }
        if (far == 1) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            for (l = 0; l < 3; l++) {
                if (vec3Dist((Vec3f *)(poly->v + k * 3), (Vec3f *)(polys[j].v + l * 3)) < 0.01) {
                    next = (k + 1) % 3;
                    for (m = 0; m < 3; m++) {
                        if (vec3Dist((Vec3f *)(poly->v + next * 3), (Vec3f *)(polys[j].v + m * 3)) < 0.01) {
                            *(poly->v + k + 18) = -1.0f;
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
 * (sBounceCount) and touched in all (sImpactCount), the sphere that hit an edge
 * (sEdgeSphere), the planes of the frame before (sPrevContacts), the edge hit
 * (point sEdgeHit, plane sEdgePoly, distance sEdgeDist), the lowest
 * plane stood on (sEntryEdgePoly), the position and speed at entry (sEntryPos,
 * sEntrySpeedXZ), the sum of the bounces (gBounceSum) and the platforms' push
 * (sPlatPush).  gCollideRecordOnly is set for the camera's two actors, which only
 * record. */
/* THIS OBJECT'S UNINITIALISED VARIABLES: its .bss, vram [0x8028F880,
 * 0x8028F8D4), defined here in address order (their first declarations;
 * COMM_IN_ORDER keeps it; no header declares them). Every gap is the
 * global ladder's (notes/DATA_HIGH_EXTENTS.md). All are this file's alone
 * and static except gBounceSum: a static's alignment is the largest power of
 * two dividing its size, at most 4 (notes/BSS_ALIGNMENT.md), which would put
 * it at 0x8028F8AC; it is at 0x8028F8B0, on the global ladder's 8. */
static Poly *sPrevContacts[4];
static Vec3f sEdgeHit;
static Poly *sEntryEdgePoly;
static Vec3f sEntryPos;
Vec3f gBounceSum;
static Poly *sEdgePoly;
static f32 sEdgeDist;
static f32 sEntrySpeedXZ;
static Vec3f sPlatPush;
static s32 actorCollidePoly(Actor *actor, Poly *poly, Plat *plat);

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
 *  - the loudness is `if (volume < MIN(IMPACT, 100.0f)) volume = MIN(IMPACT,
 *    100.0f)`: the ROM evaluates the clamped product twice (0x80157B58 and
 *    0x80157BBC), with the comparison `volume < x`.  MAX(MIN(), volume) compares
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
void actorCollideWorld(Actor *actor) {
    Vec3f hit;
    Vec3f moved;
    Vec3f away;
    Vec3f v;
    Vec3f centre;
    Actor *other;
    Plat *plat;
    u32 i;
    u32 j;
    s32 res;
    s32 skip;
    f32 entryVelY;
    f32 reach;
    f32 volume;
    f32 len;

    entryVelY = actor->vel.y;
    gContactCount = sBounceCount = sImpactCount = 0;
    sEntryEdgePoly = NULL;
    gBounceSum.x = gBounceSum.y = gBounceSum.z = sPlatPush.x = sPlatPush.y = sPlatPush.z = sEdgeDist = 0.0f;
    sEntryPos = actor->pos;
    sEntrySpeedXZ = sqrtf(actor->vel.x * actor->vel.x + actor->vel.z * actor->vel.z);
    for (j = 0; j < 4; j++) {
        sPrevContacts[j] = actor->col->planes[j];
        actor->col->planes[j] = NULL;
    }
    if (actor == &gCamEye || actor == &gPlayer.probe) {
        gCollideRecordOnly = 1;
    } else {
        gCollideRecordOnly = 0;
    }
    for (other = gPlaneActorList.sentinel.planeNext; other != &gPlaneActorList.sentinel; other = other->planeNext) {
        if (other == actor) {
            continue;
        }
        reach = actor->radius + other->radius;
        reach = reach * reach;
        if (actor == &gCamEye && (other->flags & ACTOR_FLAG_CAMERA_PASSES)) {
            continue;
        }
        if (vec3DistSq(&actor->pos, &other->pos) > reach) {
            continue;
        }
        for (i = 0; i < other->model->root->mesh->count; i++) {
            res = actorCollidePoly(actor, &other->planes[i], NULL);
            if (res & 1) {
                return;
            }
            if (res & 2) {
                goto done;
            }
            if (res & 4) {
                other->alpha = 0xD2;
            }
        }
    }
    for (plat = gPlatList.sentinel.unk00; plat != &gPlatList.sentinel; plat = plat->unk00) {
        if (plat->flags & 0x84) {
            continue;
        }
        if (actor == &gCamEye && (plat->act.flags & ACTOR_FLAG_CAMERA_PASSES)) {
            continue;
        }
        v.x = actor->pos.x - plat->act.pos.x;
        v.y = actor->pos.y - plat->act.pos.y;
        v.z = actor->pos.z - plat->act.pos.z;
        if (v.x * v.x + v.y * v.y + v.z * v.z >
            (actor->radius + plat->act.radius) * (actor->radius + plat->act.radius)) {
            continue;
        }
        if (plat->planesFrame < gModeFrames) {
            platUpdatePlanes(plat);
        }
        for (i = 0; i < plat->act.model->root->mesh->count; i++) {
            res = actorCollidePoly(actor, &plat->act.planes[i], plat);
            if (res & 1) {
                return;
            }
            if (res & 2) {
                goto done;
            }
            if (res & 4) {
                plat->act.alpha = 0xD2;
            }
        }
    }
    if (gCollideRecordOnly != 0) {
        return;
    }
done:
    if (actor->kind == ACTOR_KIND_BALL || gGameState[0].level == 0x13) {
        if (sImpactCount != 0 || (actor->col->planes[0] != NULL && sPrevContacts[0] == NULL)) {
            volume = 0.0f;
            for (j = 0; j < gContactCount; j++) {
                if (volume < MIN(IMPACT(actor, j), 100.0f)) {
                    volume = MIN(IMPACT(actor, j), 100.0f);
                }
            }
            if (actor == &gBall) {
                if (gBallState.growth != 0.0f) {
                    sfxPlayAt(0x88, &actor->pos, volume, randInt(0x38) + 100);
                } else {
                    switch (gBallState.kind) {
                    case 0:
                        sfxPlayAt(0x83, &gBall.pos, volume, randInt(0x38) + 100);
                        break;
                    case 1:
                        sfxPlayAt(0x84, &gBall.pos, volume, randInt(0x28) + 20);
                        break;
                    case 2:
                        sfxPlayAt(0x85, &gBall.pos, volume, randInt(0x38) + 100);
                        break;
                    case 3:
                        sfxPlayAt(0x86, &gBall.pos, volume, randInt(0x24) + 110);
                        break;
                    case 4:
                        sfxPlayAt(0x87, &gBall.pos, volume, randInt(0x38) + 100);
                        break;
                    case 6:
                        sfxPlayAt(0x89, &gBall.pos, volume, randInt(0x24) + 110);
                        break;
                    }
                }
            } else {
                sfxPlayAt(0x83, &actor->pos, volume, 0x80);
            }
        }
    }
    if (sBounceCount != 0) {
        if (actor->vel.y < -3.0) {
            actor->damping = actor->beh->damping;
        }
        gBounceSum.x *= actor->speed * actor->beh->bounce / sBounceCount;
        gBounceSum.y *= actor->speed * actor->beh->bounce / sBounceCount;
        gBounceSum.z *= actor->speed * actor->beh->bounce / sBounceCount;
        actor->vel = gBounceSum;
    } else {
        if (actor->flags & ACTOR_FLAG_GRAVITY) {
            VSUB(&actor->vel, &actor->pos, &actor->prevPos);
        } else {
            vecXZSub(&actor->vel, &actor->pos, &actor->prevPos);
        }
        if (gPhysicsOn != 0 && (actor->flags & ACTOR_FLAG_GRAVITY) && ABS(actor->vel.y) < 0.1) {
            actor->vel.y = actor->vel.y - gGravity / 7.0f;
        }
        len = sqrtf(actor->vel.x * actor->vel.x + actor->vel.z * actor->vel.z);
        if (len != 0.0f && sEntrySpeedXZ < len) {
            actor->vel.x *= sEntrySpeedXZ / len;
            actor->vel.z *= sEntrySpeedXZ / len;
        }
        if (actor->stats != NULL && actor->stats->unk08 != 0) {
            vec3Normalize(&actor->vel);
            actor->vel.x *= actor->speed;
            actor->vel.y *= actor->speed;
            actor->vel.z *= actor->speed;
        }
    }
    moved.x = actor->pos.x - actor->prevPos.x;
    moved.y = actor->pos.y - actor->prevPos.y;
    moved.z = actor->pos.z - actor->prevPos.z;
    if (sqrtf(moved.x * moved.x + moved.z * moved.z) < actor->beh->minSpeed) {
        actor->vel.x = actor->vel.z = 0.0f;
    }
    velAddPush(&actor->vel.x, &sPlatPush.x);
    if (sEdgeDist != 0.0f) {
        skip = 0;
        if (sEntryEdgePoly != NULL) {
            skip = 1;
            if ((gContactCount == 0 || actor->col->unk188 == 0) && actor->vel.y < -3.75 &&
                (gContactCount == 0 || (gContactCount == 1 && actor->col->planes[0] == sEntryEdgePoly))) {
                for (i = 0; i <= sSweepSteps; i++) {
                    vec3Combine(&v, &actor->pos, i / sSweepSteps, &actor->prevPos, 1.0 - i / sSweepSteps);
                    VADD(&v, &v, &gSphereOffset[sEdgeSphere]);
                    if (polyEdgeDist(&v, sEntryEdgePoly, actor->col->spheres[sEdgeSphere].unk18, &hit) != 0.0f) {
                        skip = 0;
                        sEdgeHit = hit;
                        actor->pos = v;
                        break;
                    }
                }
            }
        }
        for (j = 0; j < 4; j++) {
            if (actor->col->planes[j] != NULL && sEdgePoly != actor->col->planes[j]) {
                if (sEdgePoly->n.x * actor->col->planes[j]->n.x + sEdgePoly->n.y * actor->col->planes[j]->n.y +
                    sEdgePoly->n.z * actor->col->planes[j]->n.z > 0.95) {
                    if (ABS(sEdgePoly->d - actor->col->planes[j]->d) <= 0.5) {
                        skip = 1;
                    }
                }
            }
        }
        if (!skip) {
            hit = actor->pos;
            away.x = actor->pos.x - sEdgeHit.x;
            away.y = actor->pos.y - sEdgeHit.y;
            away.z = actor->pos.z - sEdgeHit.z;
            if (actor == &gBall) {
                if (gContactCount == 0 && away.y < 0.0f && actor->vel.y < 0.0f) {
                    centre = *(Vec3f *)&sEdgePoly->v[0];
                    VADD(&centre, &centre, (Vec3f *)&sEdgePoly->v[3]);
                    VADD(&centre, &centre, (Vec3f *)&sEdgePoly->v[6]);
                    VSCALE(&centre, 1.0 / 3.0);
                    VSUB(&centre, &centre, &actor->pos);
                    if (VDOT(&away, &centre) > 0.0f && VDOT(&actor->vel, &centre) > 0.0f) {
                        debugPrint(sprintf(gDebugBuf, "COLLISION PROB FOUND!!!!!!!!!!!!!!!!!!!!\n"));
                        vec3Negate(&away);
                    }
                }
            }
            if ((gContactCount == 0 || actor->col->unk188 == 0) && actor->vel.y < -3.75) {
                actor->prevPos = actor->pos;
            }
            VADD(&away, &away, &gSphereOffset[sEdgeSphere]);
            vec3Normalize(&away);
            vec3AddScaled(&actor->pos, &sEdgeHit, &away, actor->col->spheres[sEdgeSphere].unk18);
            VSUB(&actor->pos, &actor->pos, &gSphereOffset[sEdgeSphere]);
            if (sEntryEdgePoly != NULL) {
                actor->vel.x = v.x - sEdgeHit.x;
                actor->vel.y = v.y - sEdgeHit.y;
                actor->vel.z = v.z - sEdgeHit.z;
                vec3Normalize(&actor->vel);
                actor->vel.x *= actor->speed * actor->beh->bounce;
                actor->vel.y *= actor->speed * actor->beh->bounce;
                actor->vel.z *= actor->speed * actor->beh->bounce;
            } else {
                VSUB(&actor->vel, &actor->pos, &actor->prevPos);
                if ((gContactCount == 0 || actor->col->unk188 == 0) && entryVelY < -3.75) {
                    vec3Normalize(&actor->vel);
                    actor->vel.x *= actor->speed * actor->beh->bounce;
                    actor->vel.y *= actor->speed * actor->beh->bounce;
                    actor->vel.z *= actor->speed * actor->beh->bounce;
                }
                len = sqrtf(actor->vel.x * actor->vel.x + actor->vel.z * actor->vel.z);
                if (len != 0.0f && sEntrySpeedXZ < len) {
                    actor->vel.x *= sEntrySpeedXZ / len;
                    actor->vel.z *= sEntrySpeedXZ / len;
                }
            }
        }
    }
    if (gContactCount == 0) {
        if (sPrevContacts[0] != NULL) {
            actor->col->unk044[0] = 0;
        } else {
            actor->col->unk044[0]++;
        }
    }
    for (i = 0; i < gContactCount; i++) {
        for (j = 0; j < 4; j++) {
            if (actor->col->planes[i] == sPrevContacts[j] && actor->col->planes[i] != NULL) {
                actor->col->unk044[i]++;
                break;
            }
        }
        if (j == 4) {
            actor->col->unk044[i] = 0;
        }
    }
    if (gContactCount < 2) {
        return;
    }
    skip = 1;
    for (i = 0; i < gContactCount; i++) {
        len = (&gSpherePos[actor->col->unk040[i]])->x * actor->col->planes[i]->n.x +
              (&gSpherePos[actor->col->unk040[i]])->y * actor->col->planes[i]->n.y +
              (&gSpherePos[actor->col->unk040[i]])->z * actor->col->planes[i]->n.z + actor->col->planes[i]->d;
        if (len < actor->col->spheres[actor->col->unk040[i]].unk18 - 0.1) {
            len = actor->col->spheres[actor->col->unk040[i]].unk18 - len - 0.1 + 1.0;
            skip = 0;
            break;
        }
    }
    if (skip) {
        return;
    }
    v.x = v.y = v.z = 0.0f;
    for (i = 0; i < gContactCount; i++) {
        v.x += actor->col->planes[i]->n.x;
        v.y += actor->col->planes[i]->n.y;
        v.z += actor->col->planes[i]->n.z;
    }
    vec3Normalize(&v);
    vec3AccScaled(&actor->pos, &v, len);
    vec3AccScaled(&actor->vel, &v, len / 2.5);
}

/* Reflects the unit vector v in the plane whose normal is normal.
 * Non-static __inline because actorCollidePoly has this body open-coded
 * (0x80159860..0x801598CC) while the ROM also has the function out of line,
 * here.  Same construct as bulletLink in src/game/bullet.c. */
__inline void vec3Reflect(Vec3f *v, Vec3f *normal) {
    f32 dot;

    vec3Normalize(v);
    dot = -(v->x * normal->x + v->y * normal->y + v->z * normal->z);
    vec3AccScaled(v, normal, dot + dot);
    vec3Normalize(v);
}

static f32 polyEdgeDist(Vec3f *point, Poly *poly, f32 radius, Vec3f *hit) {
    Vec3f delta;
    f32 along;
    f32 distSq;
    s16 i;

    for (i = 0; i < 3; i++) {
        if (*(poly->v + i + 18) == -1.0f) {
            continue;
        }
        along = *(poly->v + i * 3 + 9) * point->x + *(poly->v + i * 3 + 10) * point->y + *(poly->v + i * 3 + 11) * point->z -
            (*(poly->v + i * 3) * *(poly->v + i * 3 + 9) + *(poly->v + i * 3 + 1) * *(poly->v + i * 3 + 10) +
             *(poly->v + i * 3 + 2) * *(poly->v + i * 3 + 11));
        if (along < 0.0f || along > *(poly->v + i + 18)) {
            continue;
        }
        vec3AddScaled(hit, (Vec3f *)&poly->v[i * 3], (Vec3f *)&poly->v[i * 3 + 9], along);
        delta.x = point->x - hit->x;
        delta.y = point->y - hit->y;
        delta.z = point->z - hit->z;
        distSq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
        if (distSq < radius * radius) {
            return sqrtf(distSq);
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
 *    leaves the velocity for the next sphere in bounceVel; otherwise the actor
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
 *    `sEntryEdgePoly->unk04 > p->unk04` loads the global's operand first.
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
 *    statements behind the normalise of dir compute a vector nothing reads
 *    (0x8015B110..0x8015B170); the ROM has them.
 *  - the loop counters: k for the loop with calls in it ($s0), j for the
 *    three without ($v1, $a0).  One counter for all four is one register.
 *  - bounced is cleared and res set in that order at the top, and in the
 *    spin axis loop the zero test comes first (the ROM's `bnel` takes the
 *    non-zero arm). */
static s32 actorCollidePoly(Actor *actor, Poly *poly, Plat *plat) {
    Vec3f pos;
    Vec3f proj;
    Vec3f hit;
    Vec3f w;
    Vec3f refl[10];
    Vec3f dir;
    Vec3f turn;
    Vec3f relVel;
    Vec3f fromCentre;
    Vec3f bounceVel;
    Vec3f moved;
    u32 others[3];
    Quat axisAngle;
    Quat platTurn;
    Quat tiltTurn;
    u32 axis;
    s32 bounced;
    s32 res;
    s32 i;
    Vec3f *normal;
    s32 onTop;
    u32 k;
    u32 j;
    u32 m;
    f32 depth;
    f32 radius;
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
    if ((poly->e1v == 0.0f && poly->e2v == 0.0f) || (poly->e1u == 0.0f && poly->e2u == 0.0f)) {
        return 0;
    }
    normal = (Vec3f *)poly;
    for (i = actor->col->unk18B - 1; i >= 0; i--) {
        if (actor->col->spheres[i].flags & 4) {
            continue;
        }
        if (res & 2) {
            return res;
        }
        if (bounced) {
            actor->vel = bounceVel;
        }
        pos = gSpherePos[i];
        depth = -(pos.x * normal->x + pos.y * normal->y + pos.z * normal->z + poly->d);
        radius = actor->col->spheres[i].unk18;
        if (depth > 0.0f) {
            if (!(-(actor->prevPos.x * normal->x + actor->prevPos.y * normal->y + actor->prevPos.z * normal->z + poly->d) <= 0.0f)) {
                continue;
            }
            axis = 0;
            while (depth > 0.0f) {
                vec3Combine(&pos, &pos, 0.9f, &actor->prevPos, 0.1f);
                depth = -(pos.x * normal->x + pos.y * normal->y + pos.z * normal->z + poly->d);
                if (++axis == 20) {
                    pos = actor->prevPos;
                    depth = -(pos.x * normal->x + pos.y * normal->y + pos.z * normal->z + poly->d);
                    break;
                }
            }
        }
        if (radius < -depth) {
            continue;
        }
        vec3AddScaled(&proj, &pos, normal, depth);
        u = (&proj.x)[poly->axisU] - poly->v[poly->axisU];
        v = (&proj.x)[poly->axisV] - poly->v[poly->axisV];
        t = -1.0f;
        if (poly->e1u == 0.0f) {
            s = u / poly->e2u;
            if (s >= -0.001 && s <= 1.001) {
                t = (v - s * poly->e2v) / poly->e1v;
            }
        } else {
            s = (v * poly->e1u - u * poly->e1v) / (poly->e2v * poly->e1u - poly->e2u * poly->e1v);
            if (s >= -0.001 && s <= 1.001) {
                t = (u - s * poly->e2u) / poly->e1u;
            }
        }
        if (t < -0.001 || t + s > 1.001) {
            dist = polyEdgeDist(&pos, poly, radius, &hit);
            if (dist == 0.0f) {
                continue;
            }
            if (normal->y > 0.2 && actor->vel.y < 0.0f) {
                actor->col->unk18A |= 2;
            } else {
                actor->col->unk18A |= 4;
            }
            sEdgeHit = hit;
            sEdgeDist = dist;
            sEdgePoly = poly;
            sEntryEdgePoly = NULL;
            sEdgeSphere = i;
            if (plat != NULL && plat->path != NULL && plat->path->wait == -3 && actor->kind == ACTOR_KIND_BALL) {
                if (gGameState[0].level == 0x13) {
                    sfxPlayAt(0x6E, &actor->pos, 100, 0x80);
                } else if (gGameState[0].level == 0x28) {
                    bulletMissileEnd(actor);
                    actor->timer = 1;
                }
                if (actor != &gBall) {
                    actor->kind = ACTOR_KIND_PROJECTILE;
                }
                plat->path->wait = 1;
                plat->pathStop = 2;
            }
            if (actor->flags & ACTOR_FLAG_ONE_HIT) {
                actor->timer = 1;
                res |= 1;
            }
            bounced = 0;
        } else {
            dist = polyEdgeDist(&sEntryPos, poly, radius, &hit);
            if (dist != 0.0f) {
                sEdgeHit = hit;
                sEdgeDist = dist;
                sEdgePoly = poly;
                sEdgeSphere = i;
                if (sEntryEdgePoly == NULL || sEntryEdgePoly->n.y > poly->n.y) {
                    sEntryEdgePoly = poly;
                }
            }
            actor->col->planes[gContactCount] = poly;
            actor->col->unk18A |= 1;
            actor->col->unk010[gContactCount] = proj;
            actor->col->unk040[gContactCount] = i;
            if (normal->y > 0.0f) {
                actor->col->unk054[gContactCount] = 1;
            }
            gContactCount++;
            if (gContactCount == 4) {
                res |= 2;
            }
            if (gCollideRecordOnly != 0) {
                if (actor == &gCamEye) {
                    gCamera.wallDepth[gContactCount - 1] = -depth;
                }
                return res;
            }
            vec3AddScaled(&actor->pos, &proj, normal, radius);
            VSUB(&actor->pos, &actor->pos, &gSphereOffset[i]);
            if (actor->flags & ACTOR_FLAG_ONE_HIT) {
                actor->timer = 1;
                bounced = 0;
                res |= 1;
            } else {
                refl[sBounceCount] = actor->vel;
                if (plat != NULL) {
                    VSUB(&refl[sBounceCount], &refl[sBounceCount], &plat->act.vel);
                }
                vec3Reflect(&refl[sBounceCount], normal);
                if (sEdgeDist == 0.0f && ABS(actor->vel.y) < 2.0 && actor->vel.y < 0.0f) {
                    refl[sBounceCount].y = 0.0f;
                }
                bounced = 1;
                if ((actor->flags & ACTOR_FLAG_GRAVITY) && ABS(actor->vel.y) < gGravity && actor->speed < gGravity * 2) {
                    bounced = 0;
                } else {
                    if (sPrevContacts[0] != NULL) {
                        for (axis = 0; axis < 4; axis++) {
                            if (sPrevContacts[axis] == poly) {
                                if (actor->col->unk044[axis] > 0) {
                                    bounced = 0;
                                }
                            }
                        }
                    }
                    dir = actor->vel;
                    vec3Normalize(&dir);
                    fa = dir.x * normal->x + dir.y * normal->y + dir.z * normal->z;
                    if (fa > -0.3 || (fa > -0.8 && (actor->beh->bounce <= 0.0f || actor->col->unk188 != 0))) {
                        bounced = 0;
                    }
                }
                if (bounced == 1) {
                    if (poly->surf == SURF_WATER) {
                        waterSplash(pos.y + depth + 2.0f, actor, (Vec3f *)poly, 1);
                    }
                    if (poly->surf == SURF_RIPPLE) {
                        waterRipples(proj.x + poly->n.x, proj.y + poly->n.y, proj.z + poly->n.z,
                                      MIN(MAX(ABS(PDOT(&actor->vel, poly)) / 4.0f, 1.0f), 5.0f), 2, (Vec3f *)poly,
                                      gTexBlastRing, 0x800);
                        res |= 4;
                    }
                    if (actor->beh->squashMax != 0.0f && !(actor->flags & ACTOR_FLAG_NO_BOUNCE_SQUASH)) {
                        actorSquash(actor, normal, -(actor->vel.x * normal->x + actor->vel.y * normal->y + actor->vel.z * normal->z) / 25.0f,
                                      actor->beh->squashMax);
                    }
                    if (plat != NULL) {
                        if (plat->flags & 0x200) {
                            platVelocityAt(&sPlatPush, plat, &actor->pos, 0);
                        }
                        for (k = 0; k < 3; k++) {
                            if (plat->unk74[k] != 0) {
                                Vec3f *rv;

                                sfxPlayAt(0x12, &actor->pos, 100, randInt(0x32) + 100);
                                rv = &refl[sBounceCount];
                                (&rv->x)[k] *= plat->unk70;
                            }
                        }
                    }
                    if (actor->beh->bounce >= 0.0f) {
                        bounceVel = refl[sBounceCount];
                        bounceVel.x *= actor->speed * gSurfTypes[poly->surf].bounce;
                        bounceVel.y *= actor->speed * gSurfTypes[poly->surf].bounce;
                        bounceVel.z *= actor->speed * gSurfTypes[poly->surf].bounce;
                        actor->col->unk054[gContactCount - 1] = 0;
                        vec3AccScaled(&gBounceSum, &refl[sBounceCount], gSurfTypes[poly->surf].bounce);
                        sBounceCount++;
                        sImpactCount++;
                    } else {
                        bounced = 0;
                        sImpactCount++;
                    }
                }
                if (bounced == 0 || actor->beh->bounce <= 0.0f) {
                    if (poly->surf == SURF_WATER) {
                        waterWake(&pos, &actor->vel, plat, pos.y + depth + 2.0f, sEntrySpeedXZ, (Quat *)poly);
                    }
                    if (poly->surf == SURF_RIPPLE) {
                        vn = PDOT(&actor->vel, poly);
                        if (vn < -0.5) {
                            waterRipples(proj.x + poly->n.x, proj.y + poly->n.y, proj.z + poly->n.z,
                                          MIN(MAX(ABS(vn) / 4.0f, 1.0f), 5.0f), 1, (Vec3f *)poly, gTexBlastRing, 0x800);
                            res |= 4;
                        }
                    }
                    if (poly->n.y > 0.3 || (actor->flags & ACTOR_FLAG_CAP_3D)) {
                        actor->col->plats[0] = plat;
                    }
                }
            }
        }
        if (actor == &gBall && gBallState.kind == 6 && gPlayerActor.anim->seg != 0x41 && gWarpTimer == 0) {
            VSUB(&moved, &gBall.pos, &gBall.prevPos);
            fa = ABS(PDOT(&moved, poly));
            fa = MAX(fa, ABS(PDOT(&gBall.vel, poly)));
            if (gSurfTypes[poly->surf].breakSpeed < fa ||
                (gSurfTypes[poly->surf].breakSpeed < gBall.speed && gSurfTypes[poly->surf].breakSpeed / 1.5 < fa)) {
                ballShatter();
                res |= 1;
                break;
            }
        }
        actorPlaceSpheres(actor);
        if (poly->surf == SURF_DEADLY) {
            if (actor->flags & ACTOR_FLAG_DIES_ON_DEADLY) {
                actor->timer = 1;
                if (actor == &gBall) {
                    ballDestroy();
                    res |= 1;
                    break;
                }
                if (actor == &gPlayerActor) {
                    playerDamage(0, -1);
                    break;
                }
                if (actor->stats->enemyIndex != -1) {
                    nmeKill(&gNmes[actor->stats->enemyIndex]);
                    break;
                }
                goto plat_part;
            }
        }
        if (poly->surf == SURF_HURT) {
            if (actor == &gPlayerActor ||
                (actor == &gBall && gBall.owner == &gPlayerActor && gPlayer.unk23 == 0)) {
                playerDamage(0, 1);
                break;
            }
        }
    plat_part:
        if (plat == NULL) {
            continue;
        }
        if ((plat->flags & 0x100) && (actor->flags & 0x200)) {
            if (actor->speed > 1.0f || (actor->kind == 0x10 && i != 0)) {
                plat->flags |= 2;
            }
        }
        if ((plat->flags & 0x40000) && actor == &gBall && gBallState.kind == 1 && actor->speed > 6.0f) {
            if (actor->owner == NULL || (actor->owner == &gPlayerActor && gPlayer.unk23 != 0)) {
                plat->flags |= 2;
            }
        }
        if ((actor->flags & 0x400) && (plat->act.flags & 0x400)) {
            actor->col->plats[0] = plat;
        }
        actor->col->plats[2] = plat;
        if (plat->flags & 8) {
            actor->stats->unk0B = 1;
        }
        if (plat->flags & 0x4000) {
            if (actor == &gPlayerActor) {
                playerDamage(1, 1);
                res |= 1;
                break;
            }
            if (actor == &gBall) {
                ballDestroy();
                res |= 1;
                break;
            }
        }
        if (actorTouchWarp(actor, plat) != 0) {
            bounced = 0;
            res |= 1;
            break;
        }
        if (plat->crumb != NULL && plat->crumb->breakAt > 0 && plat->crumb->timer == 0 &&
            !(actor->flags & ACTOR_FLAG_TOUCHED_PLAYER)) {
            plat->crumb->timer = 1;
        }
        if (plat != NULL && plat->path != NULL && plat->path->wait == -3 && actor->kind == ACTOR_KIND_BALL) {
            if (gGameState[0].level == 0x13) {
                sfxPlayAt(0x6E, &actor->pos, 100, 0x80);
            } else if (gGameState[0].level == 0x28) {
                bulletMissileEnd(actor);
                actor->timer = 1;
            }
            if (actor != &gBall) {
                actor->kind = ACTOR_KIND_PROJECTILE;
            }
            plat->path->wait = 1;
            plat->pathStop = 2;
        }
        if (plat->spin != NULL) {
            turn = plat->spin->turn;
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
        if (actor->beh->mass != 0.0f) {
            if (plat->push == NULL || plat->push->unk04 == 0.0f || (actor->flags & ACTOR_FLAG_TOUCHED_PLAYER) ||
                (actor == &gPlayerActor &&
                 (gPlayerActor.stats->state == PLAYER_STATE_BALL || gPlayerActor.stats->state == 5 || gPlayerActor.stats->state == 0xB))) {
            } else {
                VSUB(&relVel, &actor->vel, &plat->act.vel);
                onTop = 0;
                if (actor->col->plats[0] == plat || actor->col->plats[1] == plat) {
                    onTop = 1;
                    if (plat->act.vel.y <= 0.0f) {
                        relVel.y = -gGravity;
                    } else {
                        relVel.y = -plat->act.vel.y - gGravity;
                    }
                    if ((plat->act.flags & 0x200000) && (actor->flags & 0x200000)) {
                        onTop = 0;
                        if (actor->stats->unk09 != 0) {
                            relVel.y = relVel.y / 2.0f;
                        } else {
                            plat->act.vel.y *= 0.9;
                            relVel.y /= 1.2;
                        }
                    }
                }
                relVel.x *= actor->beh->mass / plat->push->unk04;
                relVel.y *= actor->beh->mass / plat->push->unk04;
                relVel.z *= actor->beh->mass / plat->push->unk04;
                if (!onTop) {
                    fb = -(normal->x * relVel.x + normal->y * relVel.y + normal->z * relVel.z) - 0.2;
                } else {
                    fb = -relVel.y;
                }
                if (fb > 0.0f) {
                    w = *normal;
                    w.x *= -fb;
                    w.y *= -fb;
                    w.z *= -fb;
                    for (j = 0; j < 3; j++) {
                        if (plat->push->axes[j] == 0) {
                            (&w.x)[j] = 0.0f;
                        }
                    }
                    VADD(&plat->act.vel, &plat->act.vel, &w);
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
                vecXZSub(&fromCentre, &actor->pos, &plat->act.pos);
                fa = sqrtf(fromCentre.x * fromCentre.x + fromCentre.z * fromCentre.z);
                if (fa != 0.0f) {
                    axisAngle.xyz.z = fromCentre.x / fa;
                    axisAngle.xyz.x = -fromCentre.z / fa;
                    axisAngle.xyz.y = 0.0f;
                    axisAngle.w = actor->beh->mass * actor->vel.y * fa / plat->spin->unk70;
                    axisAngleToQuat(&tiltTurn, &axisAngle);
                    axisAngleToQuat(&platTurn, &plat->act.spin);
                    quatMul(&axisAngle, &platTurn, &tiltTurn);
                    quatToAxisAngle(&plat->act.spin, &axisAngle);
                }
            }
            if ((plat->flags & 0x10) && !(actor->flags & ACTOR_FLAG_TOUCHED_PLAYER)) {
                VSUB(&w, &actor->vel, &plat->act.vel);
                if (actor->flags & ACTOR_FLAG_GRAVITY) {
                    w.y -= gGravity;
                }
                fa = sqrtf((&w.x)[others[0]] * (&w.x)[others[0]] + (&w.x)[others[1]] * (&w.x)[others[1]]);
                if (fa != 0.0f) {
                    (&w.x)[others[0]] /= fa;
                    (&w.x)[others[1]] /= fa;
                }
                fb = (&w.x)[others[0]] * (&poly->n.x)[others[0]] + (&w.x)[others[1]] * (&poly->n.x)[others[1]];
                if (!(fb >= 0.0f)) {
                    VSUB(&dir, &proj, &plat->act.pos);
                    if (plat->spin->angle.y != 0.0f) {
                        vec3RotateY(&dir, &dir, -plat->spin->angle.y);
                    }
                    fc = sqrtf((&dir.x)[others[0]] * (&dir.x)[others[0]] +
                               (&dir.x)[others[1]] * (&dir.x)[others[1]]) * (-fb * fa);
                    fb = (&w.x)[others[0]] * (&dir.x)[others[1]] - (&w.x)[others[1]] * (&dir.x)[others[0]];
                    if (!(ABS(fb) < 0.25)) {
                        fc *= fb;
                        plat->spin->unk20 = 0;
                        fc *= actor->beh->mass;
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
        if ((&turn.x)[axis] == 0.0f) {
            continue;
        }
        if (actor->col->plats[3] == plat) {
            continue;
        }
        VSUB(&hit, &proj, &plat->act.pos);
        (&hit.x)[axis] = 0.0f;
        fc = sqrtf(hit.x * hit.x + hit.y * hit.y + hit.z * hit.z);
        fa = atan2Table((&hit.x)[others[1]], (&hit.x)[others[0]]);
        if (axis == 1) {
            fa += turn.y;
        } else {
            fa -= (&turn.x)[axis];
        }
        (&dir.x)[others[0]] = (&hit.x)[others[0]] - fc * cosf(fa);
        (&dir.x)[others[1]] = (&hit.x)[others[1]] - fc * sinf(fa);
        (&dir.x)[axis] = 0.0f;
        vec3Normalize(&dir);
        VSUB(&hit, &actor->pos, &proj);
        VADD(&hit, &hit, &gSphereOffset[i]);
        if ((&turn.x)[axis] != 0.0f && (plat->flags & 0x10)) {
            for (j = 0; actor->col->planes[j] != NULL; j++) {
                if (poly != actor->col->planes[j]) {
                    if (VDOT(&dir, (Vec3f *)actor->col->planes[j]) < -0.5) {
                        (&plat->spin->turn.x)[axis] = -(&plat->spin->turn.x)[axis] * actor->beh->bounce;
                    }
                }
            }
        }
        if (axis == 1) {
            continue;
        }
        dir.x *= fc * ABS((&turn.x)[axis]);
        dir.y *= fc * ABS((&turn.x)[axis]);
        dir.z *= fc * ABS((&turn.x)[axis]);
        VADD(&actor->vel, &actor->vel, &dir);
        VSUB(&actor->prevPos, &actor->prevPos, &dir);
        if (sBounceCount != 0) {
            VADD(&bounceVel, &bounceVel, &dir);
            VSUB(&gBounceSum, &gBounceSum, &refl[sBounceCount - 1]);
            vec3AccScaled(&dir, &refl[sBounceCount - 1], actor->speed);
            vec3Normalize(&dir);
            VADD(&gBounceSum, &gBounceSum, &dir);
        }
        actor->speed = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y + actor->vel.z * actor->vel.z);
    }
    if (bounced) {
        actor->vel = bounceVel;
    }
    return res;
}


/* The five functions below were byte-exact in src/code_8015B524.c before the
 * re-head. Their constants were externs there; they are literals now that
 * the object owns its run. */
f32 findFloor(Vec3f *pos, Poly **floor, Plat **floorPlat, Ctx *cache) {
    Vec3f offset;
    Vec3f hit;
    Actor *other;
    Plat *plat;
    Poly *poly;
    f32 dist;
    f32 best;
    u32 i;

    best = 1000000.0f;
    hit = *pos;
    *floor = NULL;
    *floorPlat = NULL;
    if (cache != NULL) {
        poly = cache->unk000;
        if (poly != NULL && poly->n.y >= 0.95 && pos->y >= cache->unk014) {
            *floor = poly;
            *floorPlat = cache->unk178;
            return pos->y - cache->unk014;
        }
    }

    for (other = gPlaneActorList.sentinel.planeNext; other != &gPlaneActorList.sentinel; other = other->planeNext) {
        vecXZSub(&offset, pos, &other->pos);
        if (offset.x * offset.x + offset.z * offset.z > other->radius * other->radius) {
            continue;
        }
        if (pos->y - other->pos.y - other->radius > best) {
            continue;
        }
        for (i = 0; i < other->model->root->mesh->count; i++) {
            dist = polyFloorDist(pos, &other->planes[i], (f32 *)&hit, best);
            if (dist != 1000000.0f) {
                best = dist;
                *floor = &other->planes[i];
            }
        }
    }

    for (plat = gPlatList.sentinel.unk00; plat != &gPlatList.sentinel; plat = plat->unk00) {
        if (plat->flags & 0x84) {
            continue;
        }
        if (pos->y - plat->act.pos.y - plat->act.radius > best) {
            continue;
        }
        vecXZSub(&offset, pos, &plat->act.pos);
        if (offset.x * offset.x + offset.z * offset.z > plat->act.radius * plat->act.radius) {
            continue;
        }
        if (plat->planesFrame < gModeFrames) {
            platUpdatePlanes(plat);
        }
        for (i = 0; i < plat->act.model->root->mesh->count; i++) {
            dist = polyFloorDist(pos, &plat->act.planes[i], (f32 *)&hit, best);
            if (dist != 1000000.0f) {
                best = dist;
                *floor = &plat->act.planes[i];
                *floorPlat = plat;
            }
        }
    }

    dist = -1.0f;
    if (best != 1000000.0f) {
        dist = best;
    }
    return dist;
}

static f32 polyFloorDist(Vec3f *pos, Poly *poly, f32 *hit, f32 maxDist) {
    f32 height;
    f32 u;
    f32 v;
    f32 du;
    f32 dv;

    if (poly->n.y <= 0.0f) {
        return 1000000.0f;
    }
    {
        height = pos->x * poly->n.x + pos->y * poly->n.y + pos->z * poly->n.z + poly->d;
        height = height / poly->n.y;
        if (height > 0.0f && height < maxDist) {
            hit[1] = pos->y - height;
            du = hit[poly->axisU] - poly->v[poly->axisU];
            dv = hit[poly->axisV] - poly->v[poly->axisV];
            v = -1.0f;
            if (poly->e1u == 0.0f) {
                u = du / poly->e2u;
                if (u >= -0.001 && u <= 1.001) {
                    v = (dv - u * poly->e2v) / poly->e1v;
                }
            } else {
                u = (dv * poly->e1u - du * poly->e1v) / (poly->e2v * poly->e1u - poly->e2u * poly->e1v);
                if (u >= -0.001 && u <= 1.001) {
                    v = (du - u * poly->e2u) / poly->e1u;
                }
            }
            if (v < -0.001) {
                return 1000000.0f;
            }
            if (v + u > 1.001) {
                return 1000000.0f;
            }
            return height;
        }
    }
    return 1000000.0f;
}

void polyInit(Poly *poly) {
    u32 i;
    f32 maxN;

    poly->d = -(*(poly->v + 0) * poly->n.x + *(poly->v + 1) * poly->n.y + *(poly->v + 2) * poly->n.z);

    maxN = MAX(ABS(poly->n.x), MAX(ABS(poly->n.y), ABS(poly->n.z)));
    if (maxN == ABS(poly->n.x)) {
        poly->axisU = 1;
        poly->axisV = 2;
    } else if (maxN == ABS(poly->n.y)) {
        poly->axisU = 2;
        poly->axisV = 0;
    } else {
        poly->axisU = 0;
        poly->axisV = 1;
    }

    poly->e1u = *(poly->v + 3 + poly->axisU) - *(poly->v + poly->axisU);
    poly->e2u = *(poly->v + 6 + poly->axisU) - *(poly->v + poly->axisU);
    poly->e1v = *(poly->v + 3 + poly->axisV) - *(poly->v + poly->axisV);
    poly->e2v = *(poly->v + 6 + poly->axisV) - *(poly->v + poly->axisV);

    for (i = 0; i < 3; i++) {
        *(poly->v + i * 3 + 9) = *(poly->v + (i + 1) % 3 * 3) - *(poly->v + i * 3);
        *(poly->v + i * 3 + 10) = *(poly->v + (i + 1) % 3 * 3 + 1) - *(poly->v + i * 3 + 1);
        *(poly->v + i * 3 + 11) = *(poly->v + (i + 1) % 3 * 3 + 2) - *(poly->v + i * 3 + 2);
        *(poly->v + i + 18) = sqrtf(*(poly->v + i * 3 + 9) * *(poly->v + i * 3 + 9) +
                                    *(poly->v + i * 3 + 10) * *(poly->v + i * 3 + 10) +
                                    *(poly->v + i * 3 + 11) * *(poly->v + i * 3 + 11));
        if (*(poly->v + i + 18) != 0.0f) {
            *(poly->v + i * 3 + 9) = *(poly->v + i * 3 + 9) / *(poly->v + i + 18);
            *(poly->v + i * 3 + 10) = *(poly->v + i * 3 + 10) / *(poly->v + i + 18);
            *(poly->v + i * 3 + 11) = *(poly->v + i * 3 + 11) / *(poly->v + i + 18);
        }
    }
}

void polyUpdate(Poly *poly) {
    u32 i;
    f32 maxN;

    poly->d = -(*(poly->v + 0) * poly->n.x + *(poly->v + 1) * poly->n.y + *(poly->v + 2) * poly->n.z);

    maxN = MAX(ABS(poly->n.x), MAX(ABS(poly->n.y), ABS(poly->n.z)));

    if (maxN == ABS(poly->n.x)) {
        poly->axisU = 1;
        poly->axisV = 2;
    } else if (maxN == ABS(poly->n.y)) {
        poly->axisU = 2;
        poly->axisV = 0;
    } else {
        poly->axisU = 0;
        poly->axisV = 1;
    }

    poly->e1u = *(poly->v + 3 + poly->axisU) - *(poly->v + poly->axisU);
    poly->e2u = *(poly->v + 6 + poly->axisU) - *(poly->v + poly->axisU);
    poly->e1v = *(poly->v + 3 + poly->axisV) - *(poly->v + poly->axisV);
    poly->e2v = *(poly->v + 6 + poly->axisV) - *(poly->v + poly->axisV);

    for (i = 0; i < 3; i++) {
        *(poly->v + i * 3 + 9) = *(poly->v + (i + 1) % 3 * 3) - *(poly->v + i * 3);
        *(poly->v + i * 3 + 10) = *(poly->v + (i + 1) % 3 * 3 + 1) - *(poly->v + i * 3 + 1);
        *(poly->v + i * 3 + 11) = *(poly->v + (i + 1) % 3 * 3 + 2) - *(poly->v + i * 3 + 2);
        if (*(poly->v + i + 18) != 0.0f) {
            *(poly->v + i * 3 + 9) = *(poly->v + i * 3 + 9) / *(poly->v + i + 18);
            *(poly->v + i * 3 + 10) = *(poly->v + i * 3 + 10) / *(poly->v + i + 18);
            *(poly->v + i * 3 + 11) = *(poly->v + i * 3 + 11) / *(poly->v + i + 18);
        }
    }
}

void actorPlaceSpheres(Actor *actor) {
    Vec3f *pos;
    Vec3f *offset;
    u32 i;

    pos = gSpherePos;
    offset = gSphereOffset;
    for (i = 0; i < actor->col->unk18B; i++) {
        if (actor->col->spheres[i].flags & 0x20) {
            pos[i] = actor->pos;
            offset[i].x = offset[i].y = offset[i].z = 0.0f;
        } else if (actor->col->spheres[i].flags & 0x10) {
            pos[i] = actor->col->spheres[i].unk00;
            offset[i].x = pos[i].x - actor->pos.x;
            offset[i].y = pos[i].y - actor->pos.y;
            offset[i].z = pos[i].z - actor->pos.z;
        } else {
            vec3RotateQuat(&offset[i], &actor->col->spheres[i].unk00, &actor->orient);
            pos[i].x = offset[i].x + actor->pos.x;
            pos[i].y = offset[i].y + actor->pos.y;
            pos[i].z = offset[i].z + actor->pos.z;
        }
    }
}
