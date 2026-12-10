/*
 * wind.c: wind volumes and platform fans. A Wind ("Wind", LAND_OP_WIND) is a
 * box that blows particles along its direction and pushes actors, falling
 * off outside it; a PlatFan ("Plat_Fan"/"Plat_Magnet") pushes or pulls
 * actors in a cone in front of its platform.
 *
 * Records: Wind, WindList, PlatFan (include/wind.h).
 * Entry points: windListInit, windAdd (the loader), windUpdate (each frame),
 * platFanUpdate (platUpdate), windFindNext (puzzle actions).
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "draw.h"
#include "game.h"
#include "landload.h"
#include "light.h"
#include "maths.h"
#include "menu.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "records.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* The wind volumes (include/wind.h). */
WindList gWindList;

f32 sqrtf(f32 x);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))

void windListInit(void) {
    gWindList.count = 0;
    gWindList.sentinel.next = &gWindList.sentinel;
    gWindList.sentinel.prev = &gWindList.sentinel;
}

void windAdd(Wind *n) {
    if (n->prev == NULL) {
        gWindList.count++;
        n->next = &gWindList.sentinel;
        n->prev = gWindList.sentinel.prev;
        gWindList.sentinel.prev->next = n;
        gWindList.sentinel.prev = n;
        vec3Normalize(&n->dir);
    }
}

/* The "$Revision:" pair every game object puts at the head of its .rodata
 * run (rcsid run 37); it has to stay ahead of anything here that emits
 * rodata. The floating constants are plain literals, pooled per function. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void platFanUpdate(Plat *o) {
    PlatFan *fan;
    PlatSpin *spin;
    Actor *a;
    Vec3f push;
    Vec3f d;
    Vec3f axis;
    f32 ang;
    f32 dot;
    f32 lim;
    f32 distSq;
    f32 dist;
    f32 f;
    f32 mass;
    f32 vy;

    if (o->fan == NULL) {
        return;
    }
    fan = o->fan;
    spin = o->spin;
    if (spin != NULL) {
        if ((ang = spin->angle.y - spin->prevAngle.y) != 0.0f) {
            vec3RotateY(&fan->dir, &fan->dir, ang);
        } else if ((ang = spin->angle.x - spin->prevAngle.x) != 0.0f) {
            vec3RotateAxis(&fan->dir, &fan->dir, ang, AXIS_X);
        } else if ((ang = spin->angle.z - spin->prevAngle.z) != 0.0f) {
            vec3RotateAxis(&fan->dir, &fan->dir, ang, AXIS_Z);
        }
    }
    if (fan->on != 1) {
        return;
    }
    for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
        if ((fan->strength > 0.0f && (a->flags & 0x800)) || (fan->strength < 0.0f && (a->flags & 0x400))) {
            d.x = a->pos.x - o->act.pos.x;
            d.y = a->pos.y - o->act.pos.y;
            d.z = a->pos.z - o->act.pos.z;
            dot = d.x * fan->dir.x + d.y * fan->dir.y + d.z * fan->dir.z;
            if (dot <= 0.0f) {
                continue;
            }
            vec3AddScaled(&axis, &d, &fan->dir, fan->unk1C);
            vec3Normalize(&axis);
            lim = axis.x * fan->dir.x + axis.y * fan->dir.y + axis.z * fan->dir.z;
            if (fan->unk14 < lim) {
                distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                dist = sqrtf(distSq);
                dot /= dist;
                if (dot <= 0.1 || distSq < a->radius * a->radius) {
                    continue;
                }
                f = fan->strength * (lim - fan->unk14) / (distSq * dot * dot * (1.0f - fan->unk14));
                mass = a->beh->mass > 0.1 ? a->beh->mass : 0.1f;
                f *= 10.0f / mass;
                if (ABS(f * (fan->unk18 + 1.0f)) > 0.01) {
                    vec3Combine(&push, &fan->dir, 1.0f - fan->unk18, &d, fan->unk18 / dist);
                    vec3AddScaled(&a->vel, &a->vel, &push, f);
                    vy = a->vel.y;
                    if (vy > 15.0) {
                        vy = 15.0f;
                    }
                    a->vel.y = vy;
                    a->flags |= 0x1000;
                }
            }
        }
    }
}

/* Each frame, every registry entry with unk24 == 1 does two things: every
 * other frame it emits particles along dir from its box (corner unk00,
 * size unk0C), and it pushes every actor with flag 0x800
 * along dir -- in full inside the box, falling off over unk2C outside it.
 * `act` is a copy of the walk pointer the ROM keeps in a second register
 * (notes/matching/wind.md). */
void windUpdate(void) {
    Wind *n;
    Actor *a;
    Actor *act;
    Pcl *p;
    s8 side[3];
    f32 d[3];
    Vec3f pos;
    s32 i;
    s32 j;
    s32 life;
    s32 out;
    f32 f;
    f32 mass;

    for (n = gWindList.sentinel.prev; n != &gWindList.sentinel; n = n->prev) {
        if (n->on != 1) {
            continue;
        }
        if (gModeFrames & 1) {
            for (i = 0; i < n->strength; i++) {
                f = n->strength * (randInt(10) / 4.0f + 12.0f);
                life = 0;
                for (j = 0; j < 3; j++) {
                    if ((&n->dir.x)[j] == 0.0f) {
                        (&pos.x)[j] = randInt(n->size[j]);
                    } else {
                        if (life < n->size[j] / f) {
                            life = n->size[j] / f;
                        }
                        if ((&n->dir.x)[j] < 0.0f) {
                            (&pos.x)[j] = n->size[j];
                        } else {
                            (&pos.x)[j] = 0.0f;
                        }
                    }
                    (&pos.x)[j] += n->corner[j];
                }
                p = pclSpawn(PCL_P, &pos, &n->dir, 0, 0);
                if (p != NULL) {
                    p->act.vel.x *= f;
                    p->act.vel.y *= f;
                    p->act.vel.z *= f;
                    p->act.timer = life;
                    if (randInt(2) == 0) {
                        p->spr.flags |= SPR_FLAG_FLIP_X;
                    }
                }
            }
        }
        for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
            if (!(a->flags & 0x800)) {
                continue;
            }
            act = a;
            out = 3;
            mass = act->beh->mass > 0.1 ? act->beh->mass : 0.1f;
            for (i = 0; i < 3; i++) {
                if ((&act->pos.x)[i] < n->corner[i]) {
                    side[i] = -1;
                    out--;
                } else if (n->corner[i] + n->size[i] < (&act->pos.x)[i]) {
                    side[i] = 1;
                    out--;
                } else {
                    side[i] = 0;
                }
            }
            if (out == 3) {
                vec3AddScaled(&act->vel, &act->vel, &n->dir, n->strength * 10.0f / mass);
                act->flags |= 0x1000;
            } else if (out != 0) {
                for (j = 0; j < 3; j++) {
                    if (side[j] == 1) {
                        d[j] = (&act->pos.x)[j] - n->corner[j] - n->size[j];
                    } else if (side[j] == -1) {
                        d[j] = n->corner[j] - (&act->pos.x)[j];
                    } else {
                        d[j] = 0.0f;
                    }
                }
                f = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                if (f < n->falloff) {
                    f = n->strength * (n->falloff - f) * 10.0f / (n->falloff * mass);
                    if (f > 0.01) {
                        vec3AddScaled(&act->vel, &act->vel, &n->dir, f);
                        act->flags |= 0x1000;
                    }
                }
            }
        }
    }
}

/* Walks the registry backwards from n->prev looking for a node whose id
 * matches (the ROM's beql: notes/matching/wind.md). */
Wind *windFindNext(Wind *n, s32 id) {
    Wind *p;

    for (p = n->prev; p != &gWindList.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}
