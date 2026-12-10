/*
 * platform.c: the platforms. A Plat ("Platform", made by the level script)
 * is an actor with optional behaviour blocks hanging off it (path, spin,
 * orbit, crumble, stretch, fan, rest, ...; include/platform.h). platsUpdate
 * destroys the ones marked for it and runs platUpdate on the rest, which
 * runs each block's update in a fixed order and rebuilds the collision
 * triangles when they are stale; platChainsUpdate couples the rope planks.
 * platRestSequence is the "Plat_Rest" ride (Glover and the ball taken in
 * and thrown out).
 *
 * Records: Plat, PlatList, the Plat* blocks, Chain (include/platform.h).
 * Entry points: platListInit, platAdd, platSetupPlanes (the loader),
 * platsUpdate, platRestSequence (each frame), platDestroy, platFind,
 * platFindNext, platUpdatePlanes.
 */
#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "cheat.h"
#include "collect.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "levplat.h"
#include "light.h"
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
#include "worldobj.h"

/* The rope table and the platform list (include/platform.h). */
Chain gPlatChains[10];
PlatList gPlatList;

/* One collision triangle of an object's mesh in world space (Plat+0x160
 * points at an array of them): plane normal and distance, then the three
 * corners.  src/game/collide.c, which owns polyInit and polyUpdate,
 * declares the same 0x78 bytes as `Poly` with scalar members. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;
    /* 0x0C */ f32   d;
    /* 0x10 */ Vec3f v[3];
    /* 0x34 */ u8    pad34[0x44];
} Poly; /* 0x78 */

/* This object's .data, in the ROM's order. The order the three Euler axes
 * are applied in (actor.c's eulerToQuat; nmetype.c reads it too): it lies in
 * this object's block, so it is defined here though nothing here reads it. */
s8 gEulerOrder[3] = { 1, 2, 0 };
/* The height margin platMove adds (`lim = o->unk08.y + gPlatGroundMargin`). */
static f32 gPlatGroundMargin = 1.0f;

f32 sqrtf(f32 x);
extern void waterActorUpdate(Water *n, Actor *a, s32 c);
void quatToMtx(Quat *q, f32 *m);
void polyDropSharedEdges(s32 n, Poly *polys, s32 i);
void polyInit(Poly *arg0);
void polyUpdate(Poly *arg0);
static void platBuildPlanes(Plat *o, f32 lift);
f32 sinf(f32 x);
f32 cosf(f32 x);
f32 atan2Table(f32 y, f32 x);
static void platPathUpdate(Plat *o, Vec3f *target);
static void platSpinUpdate(Plat *o);
static void platOrbitUpdate(Plat *o);
static void platMove(Plat *o);
static void platTurn(Plat *o);
static void platWaterUpdate(Plat *o);
static void platRestUpdate(Plat *o);
f32 findFloor(Vec3f *arg0, Poly **arg1, Plat **arg2, void *arg3);
void quatToAxisAngle(Quat *dst, Quat *src);
void blurAddSeg(Blur *t, Vec3f *a, Vec3f *b);
void actorUpdate(Actor *a);
void physicsLateUpdate(void);
void camUpdate(void);
void ballInit(void);
void pclRingScaled(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
static void platChainsUpdate(void);
void footprintFree(Footprint *n);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* The "$Revision:" pair every game object puts at the head of its .rodata
 * run (rcsid run 31); it has to stay ahead of anything here that emits
 * rodata. The floating constants are plain literals, pooled per function. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The objects' frame.  First every object marked dead (flag 2) is destroyed:
 * if it has a Burst it plays the burst's sound and throws that many pieces
 * (pclSpawn), each from the object's position jittered within its
 * half extents and moving a fifth of that offset, with a second kind of
 * piece and a puff (pclRingScaled) unless flag 0x80000; object 0x74 on level
 * 0x23 also flashes the screen and scatters twenty chunks.  Then
 * platUpdate for every object left, a shake about its rest position for
 * one whose PlatCrumb has started and is not yet falling, and the orientation
 * rebuilt from its Spin's angles.  platChainsUpdate last.
 * Matching notes: notes/matching/platform.md. */
void platsUpdate(void) {
    Vec3f vel;
    Vec3f pos;
    Plat *o;
    Plat *next;
    Plat *p;
    Bullet *chunk;
    Pcl *piece;
    s32 i;
    s32 n;

    n = 0;
    for (o = gPlatList.sentinel.unk00; n < gPlatList.count; o = next) {
        n++;
        if (o->flags & PLAT_FLAG_DESTROY) {
            if (o->dest != NULL) {
                if (o->id == 0x74 && gGameState[0].level == LEVEL_SPACE_1) {
                    screenFadeSet(0xDC, 0x64, 0x64, 0xFF, -0x1E);
                    for (i = 0; i < 20; i++) {
                        chunk = bulletNew(4);
                        chunk->act.pos = o->act.pos;
                        chunk->act.vel.x = randInt(0x28) - 0x14;
                        chunk->act.vel.y = randInt(0x28) - 0x14;
                        chunk->act.vel.z = randInt(0x28) - 0x14;
                        bulletSetup(chunk, 0, 0);
                        bulletLink(chunk);
                        chunk->sub[0].anim.desc.scaleStart = randInt(0x100) + 0xD4;
                        chunk->sub[0].anim.desc.scaleEnd = randInt(0x38) + 0x100;
                        chunk->sub[1].anim.desc.scaleStart = randInt(0x100) + 0xD4;
                        chunk->sub[1].anim.desc.scaleEnd = randInt(0x38) + 0x100;
                        sfxPlay(0x63, 0x64, 0x80, 0x80);
                    }
                }
                if (o->dest->burstSfx != 0) {
                    sfxPlayAt(o->dest->burstSfx, &o->act.pos, o->dest->unk08, o->dest->unk0C);
                }
                for (i = 0; i < o->dest->pieces; i++) {
                    pos = o->act.pos;
                    pos.x += randInt((u32)(o->halfExt.x * 2)) - o->halfExt.x;
                    pos.y += randInt((u32)(o->halfExt.y * 2)) - o->halfExt.y;
                    pos.z += randInt((u32)(o->halfExt.z * 2)) - o->halfExt.z;
                    vel.x = pos.x - o->act.pos.x;
                    vel.y = pos.y - o->act.pos.y;
                    vel.z = pos.z - o->act.pos.z;
                    vel.x *= 0.2;
                    vel.y *= 0.2;
                    vel.z *= 0.2;
                    vel.y = randInt(0xA) + 5;
                    piece = pclSpawn(PCL_BURSTER, &pos, &vel, 0, 0);
                    if (piece != NULL) {
                        piece->act.flags |= 0x10000;
                        piece->act.model = o->dest->model;
                        piece->act.scale.x *= (randInt(6) + 6) / 10.0f;
                        piece->act.scale.y *= (randInt(6) + 6) / 10.0f;
                        piece->act.scale.z *= (randInt(6) + 6) / 10.0f;
                        piece->act.rotVel[0] = randInt(0xA) / 5.0f;
                        piece->act.rotVel[1] = randInt(0xA) / 5.0f;
                    }
                    if (!(o->flags & PLAT_FLAG_QUIET_DESTROY)) {
                        vel.x = (randInt(0x65) - 0x32) / 10.0f;
                        vel.z = (randInt(0x65) - 0x32) / 10.0f;
                        vel.y = randInt(0x65) / 10.0f;
                        pclSpawn(PCL_PLAT, &pos, &vel, 0, 0);
                    }
                }
            }
            if (!(o->flags & PLAT_FLAG_QUIET_DESTROY)) {
                pclRingScaled(&o->act.pos, 5, 8.0f, 2.0f);
            }
            platDestroy(o, 1);
            next = gPlatList.sentinel.unk00;
            n = 0;
        } else {
            next = o->unk00;
        }
    }
    for (p = gPlatList.sentinel.unk00; p != &gPlatList.sentinel; p = p->unk00) {
        platUpdate(p);
        if (p->crumb != NULL && p->crumb->timer != 0 && (p->crumb->weight == 0.0f || p->crumb->timer <= p->crumb->fallAt)) {
            p->act.pos.x = p->crumb->home.x + (f32)(randInt(0x19) - 0xD) / 10.0;
            p->act.pos.z = p->crumb->home.z + (f32)(randInt(0x19) - 0xD) / 10.0;
        }
        if (p->spin != NULL && !(p->act.flags & ACTOR_FLAG_SPIN)) {
            eulerToQuat(&p->act.orient, &p->spin->angle.x);
        }
    }
    platChainsUpdate();
}

/* The chain stores `next` first, the ROM's order. */
void platListInit(void) {
    gPlatList.count = 0;
    gPlatList.sentinel.unk00 = gPlatList.sentinel.unk04 = &gPlatList.sentinel;
}

/* Inserts at the head. */
void platAdd(Plat *n) {
    if (n->unk00 == NULL) {
        gPlatList.count++;
        n->unk00 = &gPlatList.sentinel;
        n->unk04 = gPlatList.sentinel.unk04;
        gPlatList.sentinel.unk04->unk00 = n;
        gPlatList.sentinel.unk04 = n;
    }
}

/* Unlinks. Non-static __inline: platDestroy has the body in line. */
__inline void platUnlink(Plat *n) {
    if (n->unk00 != NULL) {
        n->unk04->unk00 = n->unk00;
        n->unk00->unk04 = n->unk04;
        n->unk00 = NULL;
        gPlatList.count--;
    }
}

/* Destroy an object: stop its four sounds, detach or delete what hangs off
 * it in the registry at 0x8029F170 (the one node gPlayer.footprint names is
 * kept, moved to where it is in the world), clear every actor's
 * standing-on pointers that name it, destroy its actor, and with children set
 * destroy the objects attached to it first.  Then unlink it and free its
 * blocks and itself.
 * Matching notes: notes/matching/platform.md. */
void platDestroy(Plat *o, s32 children) {
    Footprint *p;
    Footprint *next;
    Actor *a;
    Plat *child;
    s32 i;
    s32 n = 0;

    if (o->sfx.handle != 0) {
        sfxSlotStop(&o->sfx);
    }
    if (o->spin != NULL && o->spin->sfx.handle != 0) {
        sfxSlotStop(&o->spin->sfx);
    }
    if (o->orbit != NULL && o->orbit->sfx.handle != 0) {
        sfxSlotStop(&o->orbit->sfx);
    }
    if (o->crumb != NULL && o->crumb->sfx.handle != 0) {
        sfxSlotStop(&o->crumb->sfx);
    }
    for (p = gFootprints.sentinel.prev; p != &gFootprints.sentinel; p = next) {
        next = p->prev;
        if (p->plat == o) {
            if (p == gPlayer.footprint) {
                vec3RotateQuat(&p->pos, &p->pos, &p->plat->act.orient);
                p->pos.x += p->plat->act.pos.x;
                p->pos.y += p->plat->act.pos.y;
                p->pos.z += p->plat->act.pos.z;
                p->normal = *p->normalRef;
                p->plat = NULL;
                p->normalRef = NULL;
            } else {
                footprintFree(p);
            }
        }
    }
    for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
        if (a->col != NULL) {
            if (a->col->plats[0] == o) {
                a->col->plats[0] = NULL;
            }
            if (a->col->plats[1] == o) {
                a->col->plats[1] = NULL;
            }
            if (a->col->plats[2] == o) {
                a->col->plats[2] = NULL;
            }
            if (a->col->plats[3] == o) {
                a->col->plats[3] = NULL;
            }
        }
    }
    for (i = 0; i < 120; i++) {
        if (gPcls[i].inUse != 0 && gPcls[i].act.col != NULL) {
            a = &gPcls[i].act;
            if (a->col->plats[0] == o) {
                a->col->plats[0] = NULL;
            }
            if (a->col->plats[1] == o) {
                a->col->plats[1] = NULL;
            }
            if (a->col->plats[2] == o) {
                a->col->plats[2] = NULL;
            }
            if (a->col->plats[3] == o) {
                a->col->plats[3] = NULL;
            }
        }
    }
    actorFree(&o->act);
    if (children != 0) {
        child = gPlatList.sentinel.unk00;
        while (n < gPlatList.count) {
            n++;
            if (child->parent == o) {
                platDestroy(child, 1);
                child = gPlatList.sentinel.unk00;
                n = 0;
            } else {
                child = child->unk00;
            }
        }
    }
    platUnlink(o);
    if (o->path != NULL) {
        for (i = 0; i < 20; i++) {
            jfree(&o->path->stops[i]);
        }
        jfree(&o->path);
    }
    jfree(&o->str);
    jfree(&o->fan);
    jfree(&o->tele);
    jfree(&o->cat);
    jfree(&o->rest);
    jfree(&o->spin);
    jfree(&o->crumb);
    jfree(&o->orbit);
    jfree(&o->mvSpn);
    jfree(&o->conf);
    jfree(&o->conf);
    jfree(&o->push);
    jfree(&o->act.planes);
    jfree(&o->dest);
    jfree(&o->blur);
    jfree(&o);
}

/* Advance the per-axis driver (Plat+0x30) one tick -- it moves the actor's
 * scale (act.unkBC) between its two corners -- and, when a channel lands on
 * a corner within 0.0001, snap it there.
 * Matching notes: notes/matching/platform.md. */
static void platStrUpdate(Plat *o) {
    s32 i;
    s32 snapped;
    f32 vb;
    f32 va;

    if (o->str == NULL) {
        return;
    }
    if (o->str->steps == 0) {
        return;
    }
    snapped = 0;
    if (o->str->phase >= 2) {
        o->str->phase = o->str->phase - 1;
    } else if (o->str->phase < -1) {
        o->str->phase = o->str->phase + 1;
    } else if (o->str->phase != 0) {
        for (i = 0; i < 3; i++) {
            if (o->str->phase == 1) {
                (&o->act.scale.x)[i] += ((&o->str->b.x)[i] - (&o->str->a.x)[i]) / (f32)o->str->steps;
            } else {
                (&o->act.scale.x)[i] -= ((&o->str->b.x)[i] - (&o->str->a.x)[i]) / (f32)o->str->steps;
            }
            vb = (&o->act.scale.x)[i] - (&o->str->b.x)[i];
            if ((f64)(vb > 0.0f ? vb : -vb) <= 0.0001) {
                snapped++;
                (&o->act.scale.x)[i] = (&o->str->b.x)[i];
            } else {
                va = (&o->act.scale.x)[i] - (&o->str->a.x)[i];
                if ((f64)(va > 0.0f ? va : -va) <= 0.0001) {
                    snapped++;
                    (&o->act.scale.x)[i] = (&o->str->a.x)[i];
                }
            }
        }
    }
    if (snapped == 3) {
        o->str->phase = -o->str->phase * (o->str->hold + 1);
    }
}

/* The timed fall (Plat+0x3C): counts frames once started, marks the object
 * as falling (flag 4) past the first threshold, pulls it down by gravity
 * times the weight past the second, and puts it back where it started 400
 * frames after the first or as soon as the object the player rides reports
 * its own first threshold clear.  The second half runs the fall's sound.
 * Matching notes: notes/matching/platform.md. */
static void platCrumbUpdate(Plat *o) {
    PlatCrumb *t = o->crumb;

    if (t == NULL) {
        return;
    }
    if (t->timer <= 0) {
        return;
    }
    if (t->breakAt + 0x190 < t->timer || gPlayer.unk508->rest->countdown != 0) {
        o->act.pos = t->home;
        o->act.alpha = 0x64;
        o->act.vel.x = o->act.vel.y = o->act.vel.z = 0.0f;
        o->flags &= ~PLAT_FLAG_INTANGIBLE;
        o->crumb->timer = 0;
        return;
    }
    if (t->timer++ > o->crumb->breakAt) {
        o->act.alpha = 0;
        o->flags |= PLAT_FLAG_INTANGIBLE;
        if (o->crumb->sfx.handle != 0) {
            sfxSlotStop(&o->crumb->sfx);
        }
    }
    if (o->crumb->timer > o->crumb->fallAt) {
        o->act.vel.y -= gGravity * o->crumb->weight;
    }
    if (o->crumb->sfx.sound == 0) {
        return;
    }
    if (o->crumb->timer > o->crumb->fallAt) {
        o->crumb->sfx.level -= 0x3C;
        if (o->crumb->sfx.level <= 0) {
            sfxSlotStop(&o->crumb->sfx);
            return;
        }
    } else if (o->crumb->sfx.handle == 0) {
        sfxSlotStart(&o->crumb->sfx, o->crumb->sfx.sound, o->crumb->sfx.baseLevel, &o->act.pos, o->crumb->sfx.pitch);
    }
    sfxSlotUpdate(&o->crumb->sfx);
}

/* Move an object along its path (Plat+0x38), or just damp its velocity and
 * measure its speed if it has none.  The countdown at +0x50 is what waits at
 * a stop: negative ranges hold the object while the player (-9..-4) or the
 * second actor (-15..-10) stands on it, a positive one counts down to the
 * next stop, and at zero the object makes for the stop in *target -- snapping
 * to it once within one frame's travel, otherwise accelerating towards it
 * (or, flag 0x2000, along its own heading) and braking when the stopping
 * distance says so.  Speed is capped at Plat+0x1C.  Last, an object with a
 * Gear at +0x34 writes its movement along the gear's axis to every object
 * that carries the gear's id.
 * Matching notes: notes/matching/platform.md. */
static void platPathUpdate(Plat *o, Vec3f *target) {
    Vec3f rel;
    Vec3f toTarget;
    Plat *q;
    s32 moving;
    f32 dsq;
    f32 stopDist;

    o->act.vel.x *= o->act.damping;
    o->act.vel.y *= o->act.damping;
    o->act.vel.z *= o->act.damping;
    moving = 1;
    if (o->path != NULL && o->path->numPoints >= 2) {
        if (o->path->wait >= -9 && o->path->wait <= -4) {
            if (gBall.col->plats[0] == o) {
                o->path->wait = -4;
            } else {
                if (--o->path->wait == -10) {
                    o->path->wait = 1;
                }
            }
        }
        if (o->path->wait >= -15 && o->path->wait <= -10) {
            if (gPlayerActor.col->plats[0] == o) {
                o->path->wait = -10;
            } else {
                if (--o->path->wait == -16) {
                    o->path->wait = 1;
                }
            }
        }
        if (o->path->wait > 0) {
            if (--o->path->wait == 0) {
                o->path->target = (o->path->target + o->path->numPoints + o->path->dir) % o->path->numPoints;
            }
        } else if (o->path->wait == 0 && (!(o->flags & PLAT_FLAG_LOOK_AT_POINT) || o->spin->angle.y == o->spin->goal.y || (o->flags & PLAT_FLAG_GO_FORWARDS))) {
            if (o->parent != NULL) {
                rel.x = o->act.pos.x - o->parent->act.pos.x;
                rel.y = o->act.pos.y - o->parent->act.pos.y;
                rel.z = o->act.pos.z - o->parent->act.pos.z;
            } else {
                rel = o->act.pos;
            }
            toTarget.x = target->x - rel.x;
            toTarget.y = target->y - rel.y;
            toTarget.z = target->z - rel.z;
            dsq = toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z;
            if (dsq <= o->act.speed * o->act.speed) {
                if (!(o->flags & PLAT_FLAG_GO_FORWARDS)) {
                    moving = 0;
                    if (o->parent != NULL) {
                        o->act.pos.x = target->x + o->parent->act.pos.x;
                        o->act.pos.y = target->y + o->parent->act.pos.y;
                        o->act.pos.z = target->z + o->parent->act.pos.z;
                    } else {
                        o->act.pos = *target;
                    }
                    o->act.vel = gVec3Zero;
                    o->act.speed = 0.0f;
                }
                o->path->wait = o->path->stops[o->path->target]->wait;
                o->path->reached = o->path->target;
                if (o->path->stops[o->path->reached]->arriveSfx != 0) {
                    sfxPlayAt(o->path->stops[o->path->reached]->arriveSfx, &o->act.pos, o->path->stops[o->path->reached]->unk10, o->path->stops[o->path->reached]->unk14);
                }
                if (o->flags & PLAT_FLAG_LOOK_AT_POINT) {
                    o->spin->goal.y = angleWrap(atan2Table(o->act.pos.x - o->path->stops[(o->path->target + o->path->numPoints + o->path->dir) % o->path->numPoints]->pos.x, o->act.pos.z - o->path->stops[(o->path->target + o->path->numPoints + o->path->dir) % o->path->numPoints]->pos.z));
                }
                if (o->flags & PLAT_FLAG_PATH_REVERSES) {
                    if (o->path->reached == 0 || o->path->reached == o->path->numPoints - 1) {
                        o->path->dir = -o->path->dir;
                    }
                }
                if ((o->pathStop & PLAT_STOP_AT_NEXT) || (o->path->reached == 0 && (o->pathStop & PLAT_STOP_AT_FIRST))) {
                    o->pathStop |= PLAT_STOP_STOPPED;
                }
            }
            if (moving) {
                if (o->pathStop & PLAT_STOP_STOPPED) {
                    o->act.speed = 0.0f;
                    o->act.vel.x = o->act.vel.y = o->act.vel.z = o->act.speed;
                } else {
                    if (o->flags & PLAT_FLAG_GO_FORWARDS) {
                        o->act.vel.x -= o->path->accel * sinf(o->spin->angle.y);
                        o->act.vel.y += o->path->accel * sinf(o->spin->angle.x);
                        o->act.vel.z -= o->path->accel * cosf(o->spin->angle.y);
                    } else {
                        stopDist = (o->path->accel + o->act.speed) * o->act.speed / (o->path->accel + o->path->accel);
                        vec3Normalize(&toTarget);
                        if (dsq < stopDist * stopDist) {
                            if (o->path->accel < o->act.speed) {
                                vec3AccScaled(&o->act.vel, &toTarget, -o->path->accel);
                            }
                        } else {
                            vec3AccScaled(&o->act.vel, &toTarget, o->path->accel);
                        }
                    }
                    o->act.speed = sqrtf(o->act.vel.x * o->act.vel.x + o->act.vel.y * o->act.vel.y + o->act.vel.z * o->act.vel.z);
                    if (o->maxSpeed < o->act.speed) {
                        o->act.vel.x = o->act.vel.x * (o->maxSpeed / o->act.speed);
                        o->act.vel.y = o->act.vel.y * (o->maxSpeed / o->act.speed);
                        o->act.vel.z = o->act.vel.z * (o->maxSpeed / o->act.speed);
                        o->act.speed = o->maxSpeed;
                    }
                }
            }
        } else if (o->path->wait == -100) {
            o->path->wait--;
        }
    } else {
        o->act.speed = sqrtf(o->act.vel.x * o->act.vel.x + o->act.vel.y * o->act.vel.y + o->act.vel.z * o->act.vel.z);
    }
    if (o->mvSpn != NULL && o->mvSpn->moveSpinScale != 0.0f) {
        for (q = platFindNext(&gPlatList.sentinel, o->mvSpn->moveSpinId); q != NULL; q = platFindNext(q, o->mvSpn->moveSpinId)) {
            q->spin->speed = (o->act.vel.x * o->mvSpn->moveAxis.x + o->act.vel.y * o->mvSpn->moveAxis.y + o->act.vel.z * o->mvSpn->moveAxis.z) * o->mvSpn->moveSpinScale;
        }
    }
}

/* Carry an object along with the object it is attached to (Plat+0x20, a
 * chain): add each ancestor's movement this frame to its position, remember
 * the position and the angles for next frame, and, if the parent turned,
 * turn the velocity, the offset from the parent and (with flag 0x40) the
 * object's own angles by the same amount.  *target gets the path stop being
 * made for, turned likewise; platPathUpdate steers by it.
 * Matching notes: notes/matching/platform.md. */
static void platFollowParent(Plat *o, Vec3f *target) {
    Vec3f rel;
    Plat *par;
    s32 i;
    s32 axis;

    o->act.carryPos = o->act.pos;
    for (par = o->parent; par != NULL; par = par->parent) {
        for (i = 0; i < 3; i++) {
            (&o->act.pos.x)[i] += (&par->act.pos.x)[i] - (&par->act.prevPos.x)[i];
        }
    }
    par = o->parent;
    o->act.prevPos = o->act.pos;
    if (o->spin != NULL) {
        o->spin->prevAngle = o->spin->angle;
    }
    if (o->path != NULL && o->path->numPoints >= 2) {
        *target = o->path->stops[o->path->target]->pos;
    }
    if (par == NULL) {
        return;
    }
    if (par->spin == NULL) {
        return;
    }
    if (par->spin->angle.y - par->spin->prevAngle.y != 0.0f) {
        vec3RotateY(&o->act.vel, &o->act.vel, par->spin->angle.y - par->spin->prevAngle.y);
    } else if (par->spin->angle.x - par->spin->prevAngle.x != 0.0f) {
        vec3RotateAxis(&o->act.vel, &o->act.vel, par->spin->angle.x - par->spin->prevAngle.x, 0);
    } else if (par->spin->angle.z - par->spin->prevAngle.z != 0.0f) {
        vec3RotateAxis(&o->act.vel, &o->act.vel, par->spin->angle.z - par->spin->prevAngle.z, 2);
    }
    axis = 10;
    for (i = 0; i < 3; i++) {
        if ((o->flags & PLAT_FLAG_TURNS_WITH_PARENT) && par->spin != NULL && (&par->spin->angle.x)[i] != (&par->spin->prevAngle.x)[i]) {
            (&o->spin->angle.x)[i] = angleWrap((&o->spin->angle.x)[i] + (&par->spin->angle.x)[i] - (&par->spin->prevAngle.x)[i]);
            (&o->spin->goal.x)[i] = angleWrap((&o->spin->angle.x)[i] + (&par->spin->angle.x)[i] - (&par->spin->prevAngle.x)[i]);
        }
        if (par->spin->axes.b[i] != 0) {
            axis = i;
        }
    }
    if (axis == 10) {
        return;
    }
    rel.x = o->act.pos.x - par->act.pos.x;
    rel.y = o->act.pos.y - par->act.pos.y;
    rel.z = o->act.pos.z - par->act.pos.z;
    vec3RotateAxis(&rel, &rel, (&par->spin->angle.x)[axis] - (&par->spin->prevAngle.x)[axis], axis);
    o->act.pos.x = par->act.pos.x + rel.x;
    o->act.pos.y = par->act.pos.y + rel.y;
    o->act.pos.z = par->act.pos.z + rel.z;
    if (o->path != NULL && o->path->numPoints >= 2) {
        vec3RotateAxis(target, &o->path->stops[o->path->target]->pos, (&par->spin->angle.x)[axis], axis);
    }
}

/* The object's rotation.  Two housekeeping blocks first: with 0x4000 in
 * act.unk28 the per-frame turn held as an axis and angle in act.unkAC is
 * applied to the orientation and its angle decays by the Spin's unk6C; with
 * flag 0x10000 the orientation is eased back towards the identity (snapped
 * to gQuatIdentity once w passes 0.99995).  Then, for each axis the Spin turns
 * about, the stop logic: with unk0C stops round the circle the object halts
 * when it comes within one step of the next one (from below or from above,
 * by the sign of the speed), and with an arc it reverses at either end.  A
 * halt reloads the countdown, zeroes the turn and plays the stop sound;
 * flags 2 and 1 in Plat+0x7A make it final.  While the countdown is zero, or
 * running up from -9, the turn applied is the speed; below -9 it waits for
 * the object's path to reach stop number -unk0E / 10.
 * Matching notes: notes/matching/platform.md. */
static void platSpinUpdate(Plat *o) {
    Quat step;
    Quat axisAngle;
    Quat ease;
    s32 i;
    f32 a;
    f32 b;
    f32 d;

    if (o->act.flags & ACTOR_FLAG_SPIN) {
        axisAngleToQuat(&step, &o->act.spin);
        quatMul(&o->act.orient, &step, &o->act.orient);
        o->act.spin.w *= o->spin->damping;
    }
    if (o->flags & PLAT_FLAG_SELF_RIGHTING) {
        quatToAxisAngle(&axisAngle, &o->act.orient);
        if (o->act.orient.w > 0.99995) {
            o->act.orient = gQuatIdentity;
            o->act.spin.w = 0.0f;
        } else {
            if (axisAngle.w > o->spin->limit) {
                o->act.spin.w = 0.0f;
            }
            axisAngle.w = -(o->spin->accel * axisAngle.w) / o->spin->limit;
            axisAngleToQuat(&ease, &axisAngle);
            quatMul(&o->act.orient, &ease, &o->act.orient);
            quatToAxisAngle(&axisAngle, &o->act.orient);
        }
    }
    if (o->spin != NULL && o->spin->speed != 0.0f) {
        for (i = 0; i < 3; i++) {
            if (o->spin->axes.b[i] != 0) {
                if (o->spin->wait > 0) {
                    o->spin->wait--;
                    if (o->spin->numStops == 1 && o->spin->wait == 0) {
                        o->spin->wait = -2;
                    }
                } else if (o->spin->wait == 0) {
                    if (o->spin->numStops != 0) {
                        a = angleWrap((&o->spin->angle.x)[i]);
                        if (o->spin->speed < 0.0f) {
                            b = angleWrap(6.283185308 - o->spin->nextStop * 6.283185308 / o->spin->numStops + o->spin->unk30);
                        } else {
                            b = angleWrap(o->spin->nextStop * 6.283185308 / o->spin->numStops + o->spin->unk30);
                        }
                        d = angleDist(a, b);
                        if (d < ABS(o->spin->speed)) {
                            o->spin->wait = o->spin->pause;
                            (&o->spin->turn.x)[i] = 0.0f;
                            if (d < 0.0001) {
                                (&o->spin->angle.x)[i] = b;
                            }
                            if ((o->spinStop & PLAT_STOP_AT_NEXT) || (o->spin->nextStop == 0 && (o->spinStop & PLAT_STOP_AT_FIRST))) {
                                o->spin->speed = 0.0f;
                                (&o->spin->angle.x)[i] = b;
                            }
                            o->spin->nextStop = (o->spin->nextStop + 1) % o->spin->numStops;
                            if (o->spin->sfx.sound == 0 && o->spin->stopSfx != 0) {
                                sfxPlayAt(o->spin->stopSfx, &o->act.pos, o->spin->unk90, o->spin->unk94);
                            }
                        }
                    } else if (o->spin->flip != 0.0f) {
                        if (o->spin->speed < 0.0f) {
                            a = angleWrap((&o->spin->angle.x)[i] - o->spin->unk30);
                        } else {
                            a = angleWrap(o->spin->unk30 - (&o->spin->angle.x)[i]);
                        }
                        if (angleDist(a, o->spin->flip) < ABS(o->spin->speed) || angleDist(6.283185308 - o->spin->flip, a) < ABS(o->spin->speed)) {
                            o->spin->wait = o->spin->pause;
                            o->spin->speed = -o->spin->speed;
                            (&o->spin->turn.x)[i] = 0.0f;
                            if ((o->spinStop & PLAT_STOP_AT_NEXT) || (o->spin->nextStop == 1 && (o->spinStop & PLAT_STOP_AT_FIRST))) {
                                o->spin->speed = 0.0f;
                            }
                            sfxSlotStop(&o->spin->sfx);
                            if (o->spin->stopSfx != 0) {
                                sfxPlayAt(o->spin->stopSfx, &o->act.pos, o->spin->unk90, o->spin->unk94);
                            }
                        }
                    }
                }
                if (o->spin->wait <= 0) {
                    if (o->spin->wait < 0) {
                        if (o->spin->wait >= -9) {
                            o->spin->wait++;
                            (&o->spin->turn.x)[i] = o->spin->speed;
                        } else if (o->path != NULL && o->path->reached == -o->spin->wait / 10 && o->path->target == o->path->reached) {
                            o->spin->wait = 1;
                        }
                    } else {
                        (&o->spin->turn.x)[i] = o->spin->speed;
                    }
                }
            }
        }
    }
}

/* Carry the object round its circle (Plat+0x28).  The sound first: the
 * moving sound while the countdown is zero, fading out and followed by the
 * stop sound while it is not.  Then the two coordinates that are not the
 * circle's axis, relative to the centre (and to the parent), give the
 * radius -- and on the game's first frame the starting angle.  The stop
 * logic is platSpinUpdate's, on the angle swept from unk14: equal stops or an
 * arc, the countdown reloaded and the velocity zeroed at each, flags 2 and
 * 1 in Plat+0x7C making it final.  Last the angle advances by the speed
 * (backwards about the y axis) and the velocity is set to what takes the
 * object to its new place on the circle.
 * Matching notes: notes/matching/platform.md. */
static void platOrbitUpdate(Plat *o) {
    f32 rel[2];
    Plat *par = o->parent;
    s32 i;
    s32 j;
    s32 axis;
    f32 r;
    f32 ang;
    f32 a;

    if (o->orbit == NULL) {
        return;
    }
    if (o->orbit->wait != 0) {
        if (o->orbit->sfx.handle != 0) {
            sfxSlotUpdate(&o->orbit->sfx);
            o->orbit->sfx.level -= 0x3C;
            if (o->orbit->sfx.level <= 0) {
                sfxSlotStop(&o->orbit->sfx);
                if (o->orbit->stopSfx != 0) {
                    sfxPlayAt(o->orbit->stopSfx, &o->act.pos, o->orbit->unk44, o->orbit->unk48);
                }
            }
        }
    } else if (o->orbit->sfx.sound != 0) {
        if (o->orbit->sfx.handle == 0) {
            sfxSlotStart(&o->orbit->sfx, o->orbit->sfx.sound, o->orbit->sfx.baseLevel, &o->act.pos, o->orbit->sfx.pitch);
        } else {
            sfxSlotUpdate(&o->orbit->sfx);
        }
    }
    axis = 10;
    if (o->orbit->speed == 0.0f) {
        return;
    }
    j = 0;
    for (i = 0; i < 3; i++) {
        if (o->orbit->axes[i] == 0) {
            rel[j] = (&o->act.pos.x)[i] - (&o->orbit->centre.x)[i];
            if (par != NULL) {
                rel[j] -= (&par->act.pos.x)[i];
            }
            j++;
        } else {
            axis = i;
        }
    }
    r = sqrtf(rel[0] * rel[0] + rel[1] * rel[1]);
    if (gModeFrames == 0) {
        ang = atan2Table(rel[1], rel[0]);
        o->orbit->startAngle = o->orbit->angle = ang;
    } else {
        ang = o->orbit->angle;
    }
    if (o->orbit->wait > 0) {
        o->orbit->wait--;
        if (o->orbit->numStops == 1 && o->orbit->wait == 0) {
            o->orbit->wait = -2;
        }
    } else if (o->orbit->wait == 0) {
        if (o->orbit->axes[1] != 0) {
            if (o->orbit->speed < 0.0f) {
                a = angleWrap(ang - o->orbit->startAngle);
            } else {
                a = angleWrap(o->orbit->startAngle - ang);
            }
        } else {
            if (o->orbit->speed > 0.0f) {
                a = angleWrap(ang - o->orbit->startAngle);
            } else {
                a = angleWrap(o->orbit->startAngle - ang);
            }
        }
        if (o->orbit->numStops != 0) {
            if (angleDist(a, o->orbit->nextStop * 6.283185308 / o->orbit->numStops) < ABS(o->orbit->speed)) {
                o->orbit->wait = o->orbit->pause;
                o->act.vel = gVec3Zero;
                o->orbit->nextStop = (o->orbit->nextStop + 1) % o->orbit->numStops;
                if ((o->orbitStop & PLAT_STOP_AT_NEXT) || (o->orbit->nextStop == 1 && (o->orbitStop & PLAT_STOP_AT_FIRST))) {
                    o->orbit->speed = 0.0f;
                }
            }
        } else if (o->orbit->flip != 0.0f) {
            if (angleDist(a, o->orbit->flip) < ABS(o->orbit->speed) || angleDist(6.283185308 - o->orbit->flip, a) < ABS(o->orbit->speed)) {
                o->orbit->wait = o->orbit->pause;
                o->orbit->speed = -o->orbit->speed;
                o->act.vel = gVec3Zero;
                if ((o->orbitStop & PLAT_STOP_AT_NEXT) || (o->orbit->nextStop == 1 && (o->orbitStop & PLAT_STOP_AT_FIRST))) {
                    o->orbit->speed = 0.0f;
                }
            }
        }
    }
    if (o->orbit->wait > 0) {
        return;
    }
    if (o->orbit->wait < 0) {
        o->orbit->wait++;
    }
    if (axis == 1) {
        o->orbit->angle -= o->orbit->speed;
    } else {
        o->orbit->angle += o->orbit->speed;
    }
    o->orbit->angle = angleWrap(o->orbit->angle);
    rel[0] = r * cosf(o->orbit->angle);
    rel[1] = r * sinf(o->orbit->angle);
    if (par != NULL) {
        j = 0;
        for (i = 0; i < 3; i++) {
            if (o->orbit->axes[i] == 0) {
                (&o->act.vel.x)[i] = rel[j] + (&o->orbit->centre.x)[i] - (&o->act.prevPos.x)[i] + (&par->act.pos.x)[i];
                j++;
            }
        }
    } else {
        j = 0;
        for (i = 0; i < 3; i++) {
            if (o->orbit->axes[i] == 0) {
                (&o->act.vel.x)[i] = (&o->orbit->centre.x)[i] - (&o->act.prevPos.x)[i];
                (&o->act.vel.x)[i] += rel[j];
                j++;
            }
        }
    }
}

/* Move the object by its velocity.  An object with flag 1 in act.unk28
 * first probes the ground (findFloor) under the four corners of its
 * footprint, each pulled in by 0.1: if every probe is further down than its
 * half height plus gPlatGroundMargin (or finds nothing, -1) it is in the air and
 * falls at 1.5 times gravity; otherwise it bounces, the vertical speed
 * reversed and scaled by 0.7.  After the move the position, taken relative
 * to the parent if there is one, is kept inside the box at Plat+0x44 on each
 * axis whose extent is not negative, and the velocity on a clamped axis is
 * zeroed.
 * Matching notes: notes/matching/platform.md. */
static void platMove(Plat *o) {
    Vec3f probe;
    Poly *floorPlane;
    Plat *floorPlat;
    Plat *par = o->parent;
    s32 i;
    s32 hit;
    f32 lim;
    f32 h;

    if (o->act.flags & ACTOR_FLAG_GRAVITY) {
        lim = o->halfExt.y + gPlatGroundMargin;
        probe.y = o->act.pos.y;
        probe.x = o->act.pos.x + o->halfExt.x - 0.1;
        probe.z = o->act.pos.z + o->halfExt.z - 0.1;
        hit = 0;
        h = findFloor(&probe, &floorPlane, &floorPlat, NULL);
        if (h > lim || h == -1.0f) {
            probe.x = o->act.pos.x - o->halfExt.x + 0.1;
            h = findFloor(&probe, &floorPlane, &floorPlat, NULL);
            if (h > lim || h == -1.0f) {
                probe.z = o->act.pos.z - o->halfExt.z + 0.1;
                h = findFloor(&probe, &floorPlane, &floorPlat, NULL);
                if (h > lim || h == -1.0f) {
                    probe.x = o->act.pos.x + o->halfExt.x - 0.1;
                    h = findFloor(&probe, &floorPlane, &floorPlat, NULL);
                    if (h > lim || h == -1.0f) {
                        o->act.vel.y -= gGravity * 1.5;
                        hit = 1;
                    }
                }
            }
        }
        if (!hit) {
            o->act.vel.y = -o->act.vel.y * 0.7;
        }
    }
    for (i = 0; i < 3; i++) {
        (&o->act.pos.x)[i] += (&o->act.vel.x)[i];
    }
    if (o->conf != NULL) {
        for (i = 0; i < 3; i++) {
            if (o->conf->bounds[3 + i] >= 0.0f) {
                (&probe.x)[i] = (&o->act.pos.x)[i];
                if (par != NULL) {
                    (&probe.x)[i] -= (&par->act.pos.x)[i];
                }
                if ((&probe.x)[i] < o->conf->bounds[i]) {
                    (&probe.x)[i] = o->conf->bounds[i];
                    (&o->act.vel.x)[i] = 0.0f;
                } else if ((&probe.x)[i] > o->conf->bounds[i] + o->conf->bounds[3 + i]) {
                    (&probe.x)[i] = o->conf->bounds[i] + o->conf->bounds[3 + i];
                    (&o->act.vel.x)[i] = 0.0f;
                }
                (&o->act.pos.x)[i] = (&probe.x)[i];
                if (par != NULL) {
                    (&o->act.pos.x)[i] += (&par->act.pos.x)[i];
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
 * angle back to zero, drawing a Blur segment if the object has one.  The
 * angle is advanced and wrapped, and held within the limits either side of
 * unk30 -- reaching a limit that is the full unk28 ends the seeking and
 * plays the stop sound.  The turn is damped by unk6C and zeroed below
 * 0.0005.  Last, the Gear couplings pass the turn on to other objects.
 * After the three axes an object flying along its path (flag 0x2000) sets
 * its goals to head for the next stop and bank into the turn, and the
 * moving sound runs while any axis turned.
 * Matching notes: notes/matching/platform.md. */
static void platTurn(Plat *o) {
    Vec3f p0;
    Vec3f p1;
    Vec3f view;
    Actor *lookAt = NULL;
    Plat *q;
    s32 i;
    s32 n;
    f32 moving;
    f32 a;
    f32 d;
    f32 acc;
    f32 lim;

    if (o->spin == NULL) {
        return;
    }
    moving = 0.0f;
    if (o->flags & PLAT_FLAG_LOOK_AT_BALL) {
        lookAt = &gBall;
    } else if (o->flags & PLAT_FLAG_LOOK_AT_HAND) {
        lookAt = &gPlayerActor;
    }
    if (lookAt != NULL) {
        o->spin->goal.y = angleWrap(atan2Table(lookAt->pos.x - o->act.pos.x, lookAt->pos.z - o->act.pos.z));
    }
    for (i = 0; i < 3; i++) {
        if ((&o->spin->turn.x)[i] != 0.0f) {
            moving = (&o->spin->turn.x)[i];
        }
        if (o->flags & PLAT_FLAG_TURN_CAPPED) {
            if ((&o->spin->turn.x)[i] > o->spin->maxTurn) {
                (&o->spin->turn.x)[i] = o->spin->maxTurn;
            }
            if ((&o->spin->turn.x)[i] < -o->spin->maxTurn) {
                (&o->spin->turn.x)[i] = -o->spin->maxTurn;
            }
        }
        if (o->spin->seek[i] == 1) {
            if (o->spin->snaps >= 2) {
                a = angleWrap((&o->spin->angle.x)[i] - o->spin->unk30 + 3.141592654 / o->spin->snaps);
                (&o->spin->goal.x)[i] = angleWrap((s32)(o->spin->snaps * a / 6.283185308) * 3.141592654 * 2.0 / o->spin->snaps + o->spin->unk30);
            }
            d = angleDist((&o->spin->angle.x)[i], (&o->spin->goal.x)[i]);
            if (i == 2 && (o->flags & PLAT_FLAG_GO_FORWARDS)) {
                acc = o->spin->bank * 0.002;
            } else {
                acc = o->spin->accel;
            }
            if (acc != 0.0f) {
                if (ABS(d) <= 0.01) {
                    (&o->spin->angle.x)[i] = (&o->spin->goal.x)[i];
                    (&o->spin->turn.x)[i] *= 0.8;
                } else if ((&o->spin->angle.x)[i] < (&o->spin->goal.x)[i] - acc) {
                    if ((&o->spin->goal.x)[i] - (&o->spin->angle.x)[i] > 3.141592654 - acc) {
                        (&o->spin->turn.x)[i] -= MIN(d, acc);
                    } else {
                        (&o->spin->turn.x)[i] += MIN(d, acc);
                    }
                } else if ((&o->spin->angle.x)[i] > (&o->spin->goal.x)[i] + acc) {
                    if ((&o->spin->angle.x)[i] - (&o->spin->goal.x)[i] > acc + 3.141592654) {
                        (&o->spin->turn.x)[i] += MIN(d, acc);
                    } else {
                        (&o->spin->turn.x)[i] -= MIN(d, acc);
                    }
                } else if (!(o->flags & PLAT_FLAG_TURN_CAPPED)) {
                    if (o->spin->damping == 1.0f || ABS((&o->spin->turn.x)[i]) <= acc) {
                        (&o->spin->angle.x)[i] = (&o->spin->goal.x)[i];
                        (&o->spin->turn.x)[i] = 0.0f;
                    }
                }
            }
            if (o->spin->unk24 != 0.0f && d > o->spin->unk24) {
                (&o->spin->turn.x)[i] *= 1.3;
                o->spin->accel = 0.0f;
            }
        }
        o->spin->unk20++;
        if (o->spin->spring != 0.0f && o->spin->axes.b[i] != 0) {
            if (o->blur != NULL) {
                p0.x = 0.0f;
                p0.y = -o->halfExt.y;
                p0.z = 0.0f;
                vec3RotateAxis(&p0, &p0, (&o->spin->angle.x)[i], i);
                p1 = p0;
                p1.x *= o->blur->unk578;
                p1.y *= o->blur->unk578;
                p1.z *= o->blur->unk578;
                p0.x += o->act.pos.x;
                p0.y += o->act.pos.y;
                p0.z += o->act.pos.z;
                p1.x += o->act.pos.x;
                p1.y += o->act.pos.y;
                p1.z += o->act.pos.z;
                view.x = p0.x - gCamEye.pos.x;
                view.y = p0.y - gCamEye.pos.y;
                view.z = p0.z - gCamEye.pos.z;
                vec3Normalize(&view);
                vec3AccScaled(&p0, &view, 2.0f);
                vec3AccScaled(&p1, &view, 2.0f);
                blurAddSeg(o->blur, &p0, &p1);
            }
            (&o->spin->turn.x)[i] -= angleDiff((&o->spin->angle.x)[i], 0.0f) / o->spin->spring;
        }
        (&o->spin->angle.x)[i] += (&o->spin->turn.x)[i];
        (&o->spin->angle.x)[i] = angleWrap((&o->spin->angle.x)[i]);
        if (o->spin->limit > 0.0f && o->spin->axes.b[i] == 1) {
            d = ((&o->spin->angle.x)[i] > 3.141592654) ? (&o->spin->angle.x)[i] - 6.283185308 : (&o->spin->angle.x)[i];
            d = (d < -3.141592654) ? d + 6.283185308 : d;
            if (o->spin->unk10 & 1) {
                lim = o->spin->limit;
            } else {
                lim = o->spin->unk24 * 4.0f / 5.0f;
            }
            if (d > o->spin->unk30 + lim) {
                (&o->spin->angle.x)[i] = o->spin->unk30 + lim;
                (&o->spin->turn.x)[i] = 0.0f;
                if (o->spin->unk24 != 0.0f && lim == o->spin->limit) {
                    o->flags &= ~PLAT_FLAG_TURN_CAPPED;
                    o->spin->seek[i] = 0;
                    if (o->spin->sfx.sound == 0 && o->spin->stopSfx != 0) {
                        sfxPlayAt(o->spin->stopSfx, &o->act.pos, o->spin->unk90, o->spin->unk94);
                    }
                }
            }
            if (o->spin->unk10 & 2) {
                lim = o->spin->limit;
            } else {
                lim = o->spin->unk24 * 3.0f / 5.0f;
            }
            if (d < o->spin->unk30 - lim - 0.0001) {
                (&o->spin->angle.x)[i] = o->spin->unk30 - lim;
                (&o->spin->turn.x)[i] = 0.0f;
                if (o->spin->unk24 != 0.0f && lim == o->spin->limit) {
                    o->flags &= ~PLAT_FLAG_TURN_CAPPED;
                    o->spin->seek[i] = 0;
                    if (o->spin->sfx.sound == 0 && o->spin->stopSfx != 0) {
                        sfxPlayAt(o->spin->stopSfx, &o->act.pos, o->spin->unk90, o->spin->unk94);
                    }
                }
            }
        }
        if (i == 2 && (o->flags & PLAT_FLAG_GO_FORWARDS)) {
            (&o->spin->turn.x)[i] = 0.0f;
        } else {
            (&o->spin->turn.x)[i] *= o->spin->damping;
        }
        if (ABS((&o->spin->turn.x)[i]) <= 0.0005) {
            (&o->spin->turn.x)[i] = 0.0f;
        }
        if (o->mvSpn != NULL) {
            if (o->mvSpn->turnVelScale != 0.0f) {
                for (q = platFindNext(&gPlatList.sentinel, o->mvSpn->turnVelId); q != NULL; q = platFindNext(q, o->mvSpn->turnVelId)) {
                    q->act.vel = o->mvSpn->vel;
                    q->act.vel.x += q->mvSpn->velBias.x;
                    q->act.vel.y += q->mvSpn->velBias.y;
                    q->act.vel.z += q->mvSpn->velBias.z;
                    q->act.vel.x *= (&o->spin->turn.x)[i] * o->mvSpn->turnVelScale;
                    q->act.vel.y *= (&o->spin->turn.x)[i] * o->mvSpn->turnVelScale;
                    q->act.vel.z *= (&o->spin->turn.x)[i] * o->mvSpn->turnVelScale;
                }
            }
            if (o->mvSpn->turnSpinScale != 0.0f) {
                for (q = platFindNext(&gPlatList.sentinel, o->mvSpn->turnSpinId); q != NULL; q = platFindNext(q, o->mvSpn->turnSpinId)) {
                    q->spin->speed = (&o->spin->turn.x)[i] * o->mvSpn->turnSpinScale;
                }
            }
        }
    }
    if (o->flags & PLAT_FLAG_GO_FORWARDS) {
        n = o->path->target;
        if (n != o->path->reached && o->maxSpeed != 0.0f) {
            p0.x = o->act.pos.x - o->path->stops[n]->pos.x;
            p0.y = o->act.pos.y - o->path->stops[n]->pos.y;
            p0.z = o->act.pos.z - o->path->stops[n]->pos.z;
            o->spin->goal.y = angleWrap(atan2Table(p0.x, p0.z));
            o->spin->goal.x = angleWrap(atan2Table(-p0.y, sqrtf(p0.x * p0.x + p0.z * p0.z)));
            d = angleDiff(o->spin->angle.y, o->spin->prevAngle.y);
            if (ABS(d) >= 0.018) {
                o->spin->goal.z = angleWrap(d * o->spin->bank);
            } else {
                o->spin->goal.z = 0.0f;
            }
        } else {
            o->spin->goal.y = o->spin->angle.y;
            o->spin->goal.z = 0.0f;
        }
    }
    if (moving == 0.0f) {
        if (o->spin->sfx.handle != 0) {
            sfxSlotUpdate(&o->spin->sfx);
            o->spin->sfx.level -= 0x3C;
            if (o->spin->sfx.level <= 0) {
                sfxSlotStop(&o->spin->sfx);
                if (o->spin->stopSfx != 0) {
                    sfxPlayAt(o->spin->stopSfx, &o->act.pos, o->spin->unk90, o->spin->unk94);
                }
            }
        }
    } else if (o->spin->sfx.sound != 0) {
        if (o->spin->sfx.handle == 0) {
            sfxSlotStart(&o->spin->sfx, o->spin->sfx.sound, o->spin->sfx.baseLevel, &o->act.pos, o->spin->sfx.pitch);
        } else {
            sfxSlotUpdate(&o->spin->sfx);
        }
    }
}

/* One object's frame.  First its own sound (the slot at +0x164): it plays
 * while the object is moving -- more than half a unit this frame, or at all
 * if nothing hangs at +0x40 -- and a timed fall, if there is one, is under
 * way; otherwise it fades by 0x3C a frame and stops.  Then the collision
 * triangles if they are stale, and every per-object update in turn.
 * Matching notes: notes/matching/platform.md. */
void platUpdate(Plat *o) {
    Vec3f target;
    Vec3f moved;
    f32 dsq;

    if (o->sfx.sound != 0) {
        moved.x = o->act.pos.x - o->act.prevPos.x;
        moved.y = o->act.pos.y - o->act.prevPos.y;
        moved.z = o->act.pos.z - o->act.prevPos.z;
        dsq = moved.x * moved.x + moved.y * moved.y + moved.z * moved.z;
        if ((o->crumb == NULL || o->crumb->timer > o->crumb->fallAt) && (dsq > 0.25 || (dsq > 0.0f && o->push == NULL))) {
            if (o->sfx.handle == 0) {
                if (o->act.alpha != 0) {
                    sfxSlotStart(&o->sfx, o->sfx.sound, o->sfx.baseLevel, &o->act.pos, o->sfx.pitch);
                }
            } else {
                o->sfx.level = o->sfx.baseLevel;
                sfxSlotUpdate(&o->sfx);
            }
        } else if (o->sfx.handle != 0) {
            o->sfx.level -= 0x3C;
            if (o->sfx.level <= 0) {
                sfxSlotStop(&o->sfx);
            } else {
                sfxSlotUpdate(&o->sfx);
            }
        }
    }
    if (o->act.unk23 != 0 && o->planesFrame < gModeFrames) {
        platUpdatePlanes(o);
    }
    if (o->exitKind != 0) {
        levelExitObjUpdate(o);
    }
    if (o->act.flags & 0x200000) {
        platWaterUpdate(o);
    }
    platFanUpdate(o);
    platCrumbUpdate(o);
    platStrUpdate(o);
    platFollowParent(o, &target);
    platPathUpdate(o, &target);
    platSpinUpdate(o);
    platOrbitUpdate(o);
    platMove(o);
    platTurn(o);
    platRestUpdate(o);
}

/* Walk the collision registry (gWaters); for every node whose box contains
 * the object's position (boxContains), pull the object down, hand its actor
 * to waterActorUpdate and clamp its velocity (act.unk58) to the maximum speed at
 * Plat+0x1C; act.unk74 keeps the speed.
 * Matching notes: notes/matching/platform.md. */
static void platWaterUpdate(Plat *o) {
    Water *p;
    f32 len;

    for (p = gWaters.sentinel.prev; p != &gWaters.sentinel; p = p->prev) {
        if (boxContains(&p->box, &o->act.pos)) {
            o->act.vel.y -= gGravity;
            waterActorUpdate(p, &o->act, 0);
            len = sqrtf(o->act.vel.x * o->act.vel.x + o->act.vel.y * o->act.vel.y + o->act.vel.z * o->act.vel.z);
            o->act.speed = len;
            if (o->maxSpeed < len) {
                o->act.vel.x = o->act.vel.x * (o->maxSpeed / o->act.speed);
                o->act.vel.y = o->act.vel.y * (o->maxSpeed / o->act.speed);
                o->act.vel.z = o->act.vel.z * (o->maxSpeed / o->act.speed);
                o->act.speed = o->maxSpeed;
            }
        }
    }
}

/* Set the object's triangles up (platBuildPlanes), record its scale in the
 * driver's first corner, and grow its bounding radius (+0xB0) and half
 * extents (+0x08) to cover every scaled mesh vertex; then polyDropSharedEdges once
 * per triangle.
 * Matching notes: notes/matching/platform.md. */
void platSetupPlanes(Plat *o, f32 lift) {
    Poly tri;
    MdlMesh *mesh;
    s32 i;
    s32 j;
    f32 len;

    if (o->flags & (PLAT_FLAG_NO_MODEL | PLAT_FLAG_INTANGIBLE)) {
        return;
    }
    platBuildPlanes(o, lift);
    mesh = o->act.model->root->mesh;
    if (o->str != NULL) {
        o->str->a = o->act.scale;
    }
    for (i = 0; i < mesh->count; i++) {
        for (j = 0; j < 3; j++) {
            tri.v[j].x = mesh->verts[mesh->tris[i].v[j]].x;
            tri.v[j].y = mesh->verts[mesh->tris[i].v[j]].y;
            tri.v[j].z = mesh->verts[mesh->tris[i].v[j]].z;
            tri.v[j].x *= o->act.scale.x;
            tri.v[j].y *= o->act.scale.y;
            tri.v[j].z *= o->act.scale.z;
            len = sqrtf(tri.v[j].x * tri.v[j].x + tri.v[j].y * tri.v[j].y + tri.v[j].z * tri.v[j].z);
            if (o->act.radius < len) {
                o->act.radius = len;
            }
            if (o->halfExt.x < ABS(tri.v[j].x)) {
                o->halfExt.x = ABS(tri.v[j].x);
            }
            if (o->halfExt.y < ABS(tri.v[j].y)) {
                o->halfExt.y = ABS(tri.v[j].y);
            }
            if (o->halfExt.z < ABS(tri.v[j].z)) {
                o->halfExt.z = ABS(tri.v[j].z);
            }
        }
    }
    for (i = 0; i < mesh->count; i++) {
        polyDropSharedEdges(mesh->count, o->act.planes, i);
    }
}

/* Rebuild the object's collision triangles (act.unkE0) in world space:
 * each mesh vertex is scaled by Plat+0x13C, lifted by lift, turned by the
 * orientation at +0x11C (quatToMtx makes the matrix) and, once the
 * triangle's normal has been taken from its two edges, moved to the object's
 * position.  polyInit then finishes the triangle.  Skipped for objects
 * with flag 0x80 or 4; the frame it was last done is kept at +0x6E.
 * Matching notes: notes/matching/platform.md. */
static void platBuildPlanes(Plat *o, f32 lift) {
    Vec3f edge1;
    Vec3f edge2;
    f32 m[16];
    MdlMesh *mesh;
    Poly *p;
    s32 i;
    s32 j;
    f32 x;
    f32 y;
    f32 z;

    mesh = o->act.model->root->mesh;
    if (o->flags & (PLAT_FLAG_NO_MODEL | PLAT_FLAG_INTANGIBLE)) {
        return;
    }
    o->planesFrame = gModeFrames;
    quatToMtx(&o->act.orient, m);
    for (i = 0; i < mesh->count; i++) {
        p = &o->act.planes[i];
        for (j = 0; j < 3; j++) {
            x = o->act.scale.x * mesh->verts[mesh->tris[i].v[j]].x;
            y = o->act.scale.y * mesh->verts[mesh->tris[i].v[j]].y + lift;
            z = o->act.scale.z * mesh->verts[mesh->tris[i].v[j]].z;
            p->v[j].x = m[0] * x + m[4] * y + m[8] * z;
            p->v[j].y = m[1] * x + m[5] * y + m[9] * z;
            p->v[j].z = m[2] * x + m[6] * y + m[10] * z;
        }
        edge1.x = p->v[1].x - p->v[0].x;
        edge1.y = p->v[1].y - p->v[0].y;
        edge1.z = p->v[1].z - p->v[0].z;
        edge2.x = p->v[2].x - p->v[0].x;
        edge2.y = p->v[2].y - p->v[0].y;
        edge2.z = p->v[2].z - p->v[0].z;
        vec3Cross(&p->n, &edge1, &edge2);
        vec3Normalize(&p->n);
        for (j = 0; j < 3; j++) {
            p->v[j].x += o->act.pos.x;
            p->v[j].y += o->act.pos.y;
            p->v[j].z += o->act.pos.z;
        }
        polyInit(p);
    }
}

/* Bring the object's collision triangles up to date for this frame
 * (platUpdate calls it when +0x6E is stale; not for flags 0x20000, 0x80
 * or 4).  An object that has no Spin and whose orientation is the identity
 * (w == 1) only needs its vertices scaled and moved and each plane's
 * distance recomputed from the normal it already has; anything else is
 * platBuildPlanes's rebuild through the rotation matrix, without the lift and
 * with polyUpdate finishing the triangle instead of polyInit.
 * Matching notes: notes/matching/platform.md. */
void platUpdatePlanes(Plat *o) {
    Vec3f edge1;
    Vec3f edge2;
    f32 m[16];
    MdlMesh *mesh;
    Poly *p;
    s32 i;
    s32 j;
    f32 x;
    f32 y;
    f32 z;

    mesh = o->act.model->root->mesh;
    if (o->flags & (PLAT_FLAG_STATIC | PLAT_FLAG_NO_MODEL | PLAT_FLAG_INTANGIBLE)) {
        return;
    }
    o->planesFrame = gModeFrames;
    if (o->spin == NULL && o->act.orient.w == 1.0f) {
        for (i = 0; i < mesh->count; i++) {
            p = &o->act.planes[i];
            for (j = 0; j < 3; j++) {
                p->v[j].x = mesh->verts[mesh->tris[i].v[j]].x;
                p->v[j].y = mesh->verts[mesh->tris[i].v[j]].y;
                p->v[j].z = mesh->verts[mesh->tris[i].v[j]].z;
                p->v[j].x *= o->act.scale.x;
                p->v[j].y *= o->act.scale.y;
                p->v[j].z *= o->act.scale.z;
                p->v[j].x += o->act.pos.x;
                p->v[j].y += o->act.pos.y;
                p->v[j].z += o->act.pos.z;
            }
            p->d = -(p->v[0].x * p->n.x + p->v[0].y * p->n.y + p->v[0].z * p->n.z);
        }
    } else {
        quatToMtx(&o->act.orient, m);
        for (i = 0; i < mesh->count; i++) {
            p = &o->act.planes[i];
            for (j = 0; j < 3; j++) {
                x = o->act.scale.x * mesh->verts[mesh->tris[i].v[j]].x;
                y = o->act.scale.y * mesh->verts[mesh->tris[i].v[j]].y;
                z = o->act.scale.z * mesh->verts[mesh->tris[i].v[j]].z;
                p->v[j].x = m[0] * x + m[4] * y + m[8] * z;
                p->v[j].y = m[1] * x + m[5] * y + m[9] * z;
                p->v[j].z = m[2] * x + m[6] * y + m[10] * z;
            }
            edge1.x = p->v[1].x - p->v[0].x;
            edge1.y = p->v[1].y - p->v[0].y;
            edge1.z = p->v[1].z - p->v[0].z;
            edge2.x = p->v[2].x - p->v[0].x;
            edge2.y = p->v[2].y - p->v[0].y;
            edge2.z = p->v[2].z - p->v[0].z;
            vec3Cross(&p->n, &edge1, &edge2);
            vec3Normalize(&p->n);
            for (j = 0; j < 3; j++) {
                p->v[j].x += o->act.pos.x;
                p->v[j].y += o->act.pos.y;
                p->v[j].z += o->act.pos.z;
            }
            polyUpdate(p);
        }
    }
}

/* Finds the platform with this id. Non-static __inline: platChainsUpdate
 * has it in line five times. The key is s32 though the field is s16
 * (notes/matching/platform.md). */
__inline Plat *platFind(s32 id) {
    Plat *p;

    for (p = gPlatList.sentinel.unk00; p != &gPlatList.sentinel; p = p->unk00) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* The same search, resumed from a caller-supplied node instead of from the
 * sentinel; it still terminates on the sentinel, so both walk one list. */
Plat *platFindNext(Plat *n, s32 id) {
    Plat *p;

    for (p = n->unk00; p != &gPlatList.sentinel; p = p->unk00) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* Couple the rotations of the objects in each Chain (a run of consecutive
 * ids): every object pulls its neighbours on either side towards its own
 * angles, by the chain's stiffness times the angle difference
 * (angleDiff) on each axis, and the pulls are then added to the turns
 * the Spins apply this frame -- the two ends always (scaled by 0.075 in a
 * chain of kind 1), the ones between only if their Spin's unk20 is 2 or
 * more.  The table ends at the first chain with no stiffness.
 * Matching notes: notes/matching/platform.md. */
static void platChainsUpdate(void) {
    Vec3f pull[100];
    Vec3f diff;
    Plat *a;
    Plat *b;
    s32 i;
    s32 id;
    s32 k;

    for (i = 0; i < 10; i++) {
        if (gPlatChains[i].stiffness == 0.0f) {
            break;
        }
        for (id = gPlatChains[i].first; id <= gPlatChains[i].last; id++) {
            pull[id - gPlatChains[i].first] = gVec3Zero;
        }
        for (id = gPlatChains[i].first; id <= gPlatChains[i].last; id++) {
            a = platFind(id);
            if (id > gPlatChains[i].first) {
                b = platFind(id - 1);
                for (k = 0; k < 3; k++) {
                    (&diff.x)[k] = angleDiff((&a->spin->angle.x)[k], (&b->spin->angle.x)[k]);
                }
                vec3AddScaled(&pull[id - 1 - gPlatChains[i].first], &pull[id - 1 - gPlatChains[i].first], &diff, gPlatChains[i].stiffness);
            }
            if (id < gPlatChains[i].last) {
                b = platFind(id + 1);
                for (k = 0; k < 3; k++) {
                    (&diff.x)[k] = angleDiff((&a->spin->angle.x)[k], (&b->spin->angle.x)[k]);
                }
                vec3AddScaled(&pull[id + 1 - gPlatChains[i].first], &pull[id + 1 - gPlatChains[i].first], &diff, gPlatChains[i].stiffness);
            }
        }
        if (gPlatChains[i].unk0C == 1) {
            pull[0].x *= 0.075;
            pull[0].y *= 0.075;
            pull[0].z *= 0.075;
        }
        a = platFind(gPlatChains[i].first);
        a->spin->turn.x += pull[0].x;
        a->spin->turn.y += pull[0].y;
        a->spin->turn.z += pull[0].z;
        if (gPlatChains[i].unk0C == 1) {
            (&pull[gPlatChains[i].last - gPlatChains[i].first])->x *= 0.075;
            (&pull[gPlatChains[i].last - gPlatChains[i].first])->y *= 0.075;
            (&pull[gPlatChains[i].last - gPlatChains[i].first])->z *= 0.075;
        }
        a = platFind(gPlatChains[i].last);
        a->spin->turn.x += (&pull[gPlatChains[i].last - gPlatChains[i].first])->x;
        a->spin->turn.y += (&pull[gPlatChains[i].last - gPlatChains[i].first])->y;
        a->spin->turn.z += (&pull[gPlatChains[i].last - gPlatChains[i].first])->z;
        for (id = gPlatChains[i].first + 1; id <= gPlatChains[i].last - 1; id++) {
            a = platFind(id);
            if (a->spin->unk20 >= 2) {
                a->spin->turn.x += (&pull[id - gPlatChains[i].first])->x;
                a->spin->turn.y += (&pull[id - gPlatChains[i].first])->y;
                a->spin->turn.z += (&pull[id - gPlatChains[i].first])->z;
            }
        }
    }
}

/* An object with a ObjRest (Plat+0x54): ease its scale an eighth of the way to
 * the port's target each frame, and while it is armed watch for the second
 * actor (gBall) coming within the object's radius at or below its
 * height.  When it does: six puffs flung outwards a radian apart
 * (colourPuffSpawn), the port is disarmed and its target scale zeroed, the
 * object becomes gPlayer.unk508, the camera actor's position is saved and
 * sound 0x118 plays.
 * Matching notes: notes/matching/platform.md. */
static void platRestUpdate(Plat *o) {
    Vec3f dir;
    ObjRest *rest = o->rest;
    u8 i;

    if (rest == NULL) {
        return;
    }
    o->act.scale.x = o->act.scale.y = o->act.scale.z = o->act.scale.x - (o->act.scale.x - rest->sizeTarget) / 8.0f;
    if (rest->armed == 0) {
        return;
    }
    if (vecXZDist(&gBall.pos, &o->act.pos) < o->act.radius && gBall.pos.y <= o->act.pos.y && o->act.pos.y < gBall.prevPos.y) {
        dir.x = 8.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        vec3RotateY(&dir, &dir, o->spin->angle.y);
        for (i = 0; i < 6; i++) {
            vec3RotateY(&dir, &dir, 1.0f);
            colourPuffSpawn(&o->act.pos, &dir, 2.0f);
        }
        rest->armed = 0;
        rest->sizeTarget = 0.0f;
        gPlayer.unk508 = o;
        rest->camPos = gCamEye.pos;
        sfxPlayAt(0x118, &gBall.pos, 0x64, 0x80);
    }
}

/* The ObjRest sequence: what happens once platRestUpdate has made an object
 * gPlayer.unk508.  The port's countdown (ObjRest+0x02) is started elsewhere
 * at 0x41.  On that first frame the level is put into the state the
 * sequence runs in -- sounds stopped, timers and flags cleared, the camera
 * (the `Camera` at 0x8028F9C8) pointed at the object, the player (gPlayerActor)
 * put under it and shrunk to nothing, the second actor (gBall) parked
 * if there is one, and the scene stepped twenty frames (thirty, and nothing
 * else, on level 0x28).  Every frame after that the object throws six
 * puffs; at 0x23 the player is thrown out of it and the camera follows the
 * player again, at 0xA the second actor likewise; below 0x24 the player
 * grows back; and at zero the port is disarmed and everything is put back.
 * Not on game mode 1.
 *
 * All of the state here is members of objects other files own; each is
 * declared above with where its base comes from.
 * Matching notes: notes/matching/platform.md. */
void platRestSequence(void) {
    Vec3f v;
    ObjRest *rest;
    s32 i;
    f32 k;
    f64 d;

    if (gGameState[0].mode == GAME_MODE_MENU) {
        return;
    }
    if (gPlayer.unk508 == NULL) {
        return;
    }
    rest = gPlayer.unk508->rest;
    if (rest->countdown == 0x41) {
        if (gGameState[0].world != 0 && gGameState[0].level != LEVEL_WAYROOM) {
            gPlayerStats[PSTAT_HURT_FRAMES] = 0x46;
        }
        gCheatsOn &= ~CHEAT_BIT(CHEAT_CONTROL_BALL);
        ballCamModeExit();
        if (gPlayer.sfx[0].handle != 0) {
            sfxSlotStop(&gPlayer.sfx[0]);
        }
        playerSetState(PLAYER_STATE_IDLE);
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C = 13.0f;
        gCamera.follow = &gPlayer.unk508->act.pos;
        gCamera.lookAt.pos = *gCamera.follow;
        gCamera.lead = &gPlayerActor.vel;
        gCamera.shotTimer = 0;
        if (gControlMode == CONTROL_MODE_LOOK) {
            lookViewExit();
        }
        gBallState.unk10C = 0;
        gBallState.lostTimer = 0;
        gPlayer.deathTimer = 0;
        gPlayerActor.owner = NULL;
        if (gGameState[0].level != LEVEL_PREHIST_BOSS && gGameState[0].level != LEVEL_FEAR_BOSS && gGameState[0].level != LEVEL_SPACE_BOSS_1 && gGameState[0].level != LEVEL_SPACE_BOSS_2 && gGameState[0].level != LEVEL_ATLANTIS_BOSS && gGameState[0].level != LEVEL_PIRATES_BOSS && gGameState[0].level != LEVEL_CARNIVAL_BOSS) {
            for (i = 0; i < gNmeCount; i++) {
                nmePlace(&gNmes[i], gNmes[i].ai.home.x, gNmes[i].ai.home.y, gNmes[i].ai.home.z, gNmes[i].ai.unk19C, gNmes[i].ai.heading, gNmes[i].actor.kind);
            }
        }
        gPlayerStats[PSTAT_CAST] = gPlayerStats[24] = POWERUP_NONE;
        gCamera.unk1C8 = 0;
        if (gGameState[0].level == LEVEL_SPACE_BOSS_2) {
            gPlayerActor.pos = gPlayer.unk508->act.pos;
            rest->countdown = 0;
            gPlayerActor.rot.y = gPlayerActor.targetRot.y = angleWrap(gPlayer.unk508->rest->facing + 3.141592654);
            gPlayerActor.scale.x = 0.5f;
            gPlayerActor.scale.y = 0.5f;
            gPlayerActor.scale.z = 0.5f;
            gPlayer.unk508->act.alpha = 0;
            for (i = 0; i < 0x1E; i++) {
                actorUpdate(&gCamEye);
                physicsLateUpdate();
                camUpdate();
            }
            return;
        }
        bulletFreeHoming();
        for (i = 0; i < 3; i++) {
            if (gPlayer.unk540[i] != 0) {
                gloverEffectEnd(i);
                gPlayer.unk540[i] = 0;
            }
        }
        if (D_801EFCF8 != 0) {
            ballSetLost(0xA);
            gBallState.lostTimer = 0;
        }
        gPlayer.unk510 = 0;
        if (gBallState.unk104 != 0) {
            gBallState.unk104 = 1;
        }
        gPlayerActor.flags &= ~ACTOR_FLAG_SPIN;
        if (D_801EFCF8 != 0) {
            gBall.scale.x = gBall.scale.y = gBall.scale.z = 0.0f;
        }
        gBallState.state = 0;
        gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.0f;
        if (D_801EFCF8 != 0) {
            gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = 0.0f;
            gBall.radius = 0.0f;
            gBall.pos = gPlayer.unk508->act.pos;
            gBall.pos.y += 100.0f;
            gPlayer.inputLock = 0x4B;
        } else {
            gPlayer.inputLock = 0x2D;
        }
        gPlayerActor.pos = gPlayer.unk508->act.pos;
        gPlayerActor.pos.y -= gPlayerSizeScale * 12.0 / 0.05;
        gBallState.ownerTimer = 0;
        gPlayer.unk23 = 0;
        playerLockInput(0x41);
        gCamEye.pos = rest->camPos;
        gCamera.lookAt.pos = gPlayerActor.pos;
        gCamera.lookAt.pos.y += gCamera.dist / 11.0f;
        gCamEye.vel.x = gCamEye.vel.y = gCamEye.vel.z = 0.0f;
        gCamera.unk17C = gCamera.unk184 = 0.0f;
        rest->sizeTarget = gPlayerSizeScale / 0.05 * 0.8;
        gPlayerActor.rot.y = gPlayerActor.targetRot.y = rest->facing;
        for (i = 0; i < 0x14; i++) {
            actorUpdate(&gCamEye);
            physicsLateUpdate();
            camUpdate();
        }
        gBallState.unk18 = 0;
        gPlayer.fallFrames = 0;
        playerInit(0);
    } else if (gGameState[0].level == LEVEL_SPACE_BOSS_2) {
        return;
    }
    if (rest->countdown <= 0) {
        return;
    }
    gBallState.ownerTimer = 0;
    gPlayer.unk23 = 0;
    v.x = 8.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    vec3RotateY(&v, &v, gPlayer.unk508->spin->angle.y);
    if (rest->countdown == 0x23 || (rest->countdown == 0xA && D_801EFCF8 != 0)) {
        k = 2.0f;
    } else if (rest->countdown == 0x24 || (rest->countdown == 0xB && D_801EFCF8 != 0)) {
        k = 1.0f;
    } else {
        k = 0.5f;
    }
    if (k >= 1.0f || (gModeFrames & 1)) {
        for (i = 0; i < 6; i++) {
            vec3RotateY(&v, &v, 1.0f);
            colourPuffSpawn(&gPlayer.unk508->act.pos, &v, k);
        }
    }
    if (rest->countdown == 0x23) {
        if (D_801EFCF8 == 0 && (gGameState[0].cameoActive == 0 || gGameState[0].level == LEVEL_ATLANTIS_BONUS)) {
            gCamera.follow = &gPlayerActor.pos;
            gCamera.lead = &gPlayerActor.vel;
            gCamera.unk174 = 5.0f;
        }
        playerSetState(PLAYER_STATE_AIR);
        gPlayerActor.vel.y = gGravity * 5.0f + 3.0f;
        gPlayerActor.rotVel[2] = 1.257f;
        gPlayerActor.rot.z = gPlayerActor.targetRot.z = 0.0f;
    }
    if (rest->countdown < 0x24) {
        for (i = 0; i < 0xF; i++) {
            powerUpEnd(i);
        }
        d = 0.05;
        v.x = v.y = v.z = d;
        gPlayerActor.scale = v;
        gPlayerActor.scale.x *= gPlayerSizeScale / d;
        gPlayerActor.scale.y *= gPlayerSizeScale / d;
        gPlayerActor.scale.z *= gPlayerSizeScale / d;
        k = 9.0f;
        if (D_801EFCF8 != 0) {
            if (rest->countdown == 0xA) {
                ballInit();
                gBall.pos = gPlayer.unk508->act.pos;
                actorRandomSpinAxis(&gBall);
                gBall.vel.y = gGravity * 6.0f + 2.0f;
                gBall.spin.w = 1.2f;
                sfxPlayAt(0x5D, &gBall.pos, 0x64, 0x64);
                if (gGameState[0].cameoActive == 0) {
                    gCamera.follow = &gBall.pos;
                    gCamera.lead = &gBall.vel;
                    gCamera.unk174 = 5.0f;
                }
            }
            if (rest->countdown < 0xB) {
                gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = k * gPlayerSizeScale / 0.05;
            } else {
                gBall.pos = gPlayer.unk508->act.pos;
                gBall.pos.y += 100.0f;
                gBall.pos.x += 100.0f;
                gBall.vel = gVec3Zero;
                gBall.spin.w = 0.0f;
            }
        }
    } else {
        gPlayer.stateLock = 2;
        if (D_801EFCF8 != 0) {
            gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = 0.0f;
            gBall.pos = gPlayer.unk508->act.pos;
            gBall.pos.y += 100.0f;
            gBall.pos.x += 100.0f;
            gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
        }
        gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.0f;
        gPlayerActor.pos.y = gPlayer.unk508->act.pos.y - gPlayerSizeScale * 12.0 / 0.05;
        gPlayerActor.vel = gVec3Zero;
    }
    if (--rest->countdown == 0) {
        if (gGameState[0].cameoActive == 0) {
            gCamera.follow = &gPlayerActor.pos;
        }
        if (D_801EFCF8 != 0) {
            gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = gPlayerSizeScale * 9.0 / 0.05;
        }
        rest->sizeTarget = 0.0f;
        rest->armed = 0;
        gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.05f;
        gPlayerActor.scale.x *= gPlayerSizeScale / 0.05;
        gPlayerActor.scale.y *= gPlayerSizeScale / 0.05;
        gPlayerActor.scale.z *= gPlayerSizeScale / 0.05;
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C = 13.0f;
        gPlayerActor.shadow->size = gPlayerActor.col->spheres[0].unk18 * 0.6;
        playerInit(0);
    }
    if (rest->countdown == 0xA) {
        rest->sizeTarget = 0.0f;
    }
}
