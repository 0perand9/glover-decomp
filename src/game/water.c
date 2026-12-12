/*
 * Water. A body of water ("Water", include/water.h) is a box with a level
 * surface in it, an optional actor carried with the surface and a current;
 * the level file creates them (waterAdd) into the registry gWaters. Every
 * frame waterUpdate moves each surface toward its target level and tests the
 * actors and particles against it: waterActorUpdate floats, damps and lifts
 * what is inside, waterSplash / waterRipples / waterWake leave "Footprint"
 * rings on the surface. underwaterUpdate fades the fog, ambient light and
 * music while the camera is under water. meshAnimateAll animates the UVs of
 * deforming meshes.
 *
 * Entry points: waterListInit, waterAdd, waterUpdate, meshAnimateAll,
 * waterTestActor, waterActorUpdate, waterFind.
 *
 * Object boundaries, rodata ownership and measurements:
 * notes/matching/water.md.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "cheat.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "jalloc.h"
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
#include "sequencer.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "water.h"
#include "wind.h"
#include "worldobj.h"

/* One of the records Actor.planes points at ("Obj_Planes"; its corners as
 * a flat array: notes/matching/water.md). */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;
    /* 0x0C */ f32 d;
    /* 0x10 */ f32 v[21];   /* opens with its three corners, x y z each */
    /* 0x64 */ u8 pad64[0x10];
    /* 0x74 */ u8 surf;
    /* 0x75 */ u8 pad75[0x3];
} Poly;



/* This object's .data, in the ROM's order: the cap on what floats' upward
 * step, the particle kind waterUpdate throws off actors' planes and the push
 * it gives it, four bytes nothing references, the fog distance under water
 * and whether the camera is under water. */
static f32 gWaterLiftMax = 6.0f;
static s32 sPlaneDripKind = PCL_FARDUS;
static f32 sPlaneDripPush = -6.0f;
static u8 D_801F1B0C[4] = { 0x00, 0x00, 0xFF, 0x00 };
static u16 gUnderwaterFogMin = 920;
static s32 gEyeUnderwater = 0;

/* This object's .bss: underwaterUpdate's sway phase. */
static s32 gUnderwaterPhase;

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

f32 sqrtf(f32 x);
void actorTopPlane(Actor *a, Poly **best, s32 *bestIdx);
static void underwaterUpdate(void);

void waterListInit(void) {
    gWaters.count = 0;
    gWaters.sentinel.next = &gWaters.sentinel;
    gWaters.sentinel.prev = &gWaters.sentinel;
}

/* Appends a body of water to the registry, unless it is linked already.
 * (The object's lower seam is a judgement: notes/matching/water.md.) */
void waterAdd(Water *w) {
    if (w->prev == NULL) {
        gWaters.count++;
        w->next = &gWaters.sentinel;
        w->prev = gWaters.sentinel.prev;
        gWaters.sentinel.prev->next = w;
        gWaters.sentinel.prev = w;
    }
}

/* run 47 opens with this pair; this object owns the run, so its float
 * constants are plain literals (notes/matching/water.md) */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* What a surface does to an actor inside its box: classifies it in
 * stats->waterState (WATER_ABOVE / AFLOAT / UNDER, or WATER_FLAGGED for an actor
 * with flag 0x200000), adds the current when `addCurrent`, damps it,
 * splashes, lifts a floater and, on the way out, bleeds off the vertical
 * speed. Called by waterTestActor every frame, by waterUpdate for PCL_TRAJ
 * particles and by platform.c. */
void waterActorUpdate(Water *w, Actor *a, s32 addCurrent) {
    Vec3f up;
    Poly *plane;
    s32 idx;
    f32 bottom;
    f32 prevBottom;
    f32 lift;

    if (a->beh != NULL) {
        bottom = a->pos.y - a->radius / a->beh->unk2C;
        prevBottom = a->prevPos.y - a->radius / a->beh->unk2C;
    } else {
        bottom = a->pos.y;
        prevBottom = a->prevPos.y;
    }
    if (bottom < w->level) {
        if (a->shadow != NULL && a->shadow->groundDist == -1.0f) {
            return;
        }
        if (a->stats != NULL) {
            if (a->flags & 0x200000) {
                a->stats->waterState = WATER_FLAGGED;
            } else if (w->level < a->pos.y) {
                a->stats->waterState = WATER_ABOVE;
            } else if (a->pos.y + a->radius / 2.0f < w->level) {
                a->stats->waterState = WATER_UNDER;
            } else {
                a->stats->waterState = WATER_AFLOAT;
            }
        }
        if (a->stats != NULL && a->stats->waterState == WATER_UNDER && a == &gPlayerActor && gModeFrames % 10 == 0) {
            if (randInt(10) < 5) {
                up.x = 0.0f;
                up.z = 0.0f;
                up.y = 1.0f;
                pclSpawn(PCL_BUBBLE, &a->pos, &up, 0, 0);
            }
        }
        if (addCurrent) {
            a->vel.x += w->current.x;
            a->vel.y += w->current.y;
            a->vel.z += w->current.z;
        }
        if (!(a->flags & 0x200000)) {
            if (a->pos.y < w->level) {
                a->vel.x *= 0.8;
                a->vel.z *= 0.8;
            }
            a->vel.y *= 0.85;
            if ((a->flags & ACTOR_FLAG_SPIN) && a->col->planes[0] == NULL) {
                a->spin.w *= 0.9;
            }
            return;
        }
        if (a->col != NULL) {
            if (a->col->onGround == 0 || a->col->planes[0] == NULL) {
                if (w->level - 2.0f < prevBottom && bottom <= w->level - 2.0f) {
                    waterRipples(a->pos.x, w->level, a->pos.z, (s32)(a->radius / 8.0f + 1.0f), 2, NULL, gTexAiRipple, 0x400);
                    if (a == &gBall) {
                        sfxPlayAt(SFX_STEP_WATER, &a->pos, 0x28, 0x80);
                    }
                }
            } else if (a->vel.y < 0.0f && a->pos.y < w->level) {
                actorTopPlane(a, &plane, &idx);
                vec3AccScaled(&a->vel, &plane->n, -gGravity / 2.0f);
            }
        }
        if (w->level <= prevBottom) {
            if (a->flags & ACTOR_FLAG_ONE_HIT) {
                a->timer = 1;
                return;
            }
            if (a->stats != NULL) {
                a->stats->unk0A = 1;
            }
            if (a == &gBall) {
                if (gPlayerActor.stats->state == 0xE) {
                    if (a->pos.y + a->radius / 2.0f < w->level) {
                        a->vel.x *= 0.4;
                        a->vel.y *= 0.4;
                        a->vel.z *= 0.4;
                    } else {
                        a->vel.x *= 0.8;
                        a->vel.y *= 0.8;
                        a->vel.z *= 0.8;
                    }
                    return;
                }
                if (gPlayerActor.stats->state != PLAYER_STATE_ON_BALL && gPlayerActor.stats->state != PLAYER_STATE_BALL) {
                    if (-a->vel.y * 1.3 < a->speed && sqrtf(a->vel.x * a->vel.x + a->vel.z * a->vel.z) > 5.0f) {
                        waterRipples(a->pos.x, w->level, a->pos.z, 2.0f, 1, NULL, gTexAiRipple, 0x400);
                        a->vel.x *= 0.8;
                        a->vel.z *= 0.8;
                        a->vel.y = -a->vel.y * 0.6;
                        return;
                    }
                }
            }
            a->vel.x *= 0.7;
            a->vel.y *= 0.5;
            a->vel.z *= 0.7;
        } else {
            a->vel.x *= 0.9;
            a->vel.z *= 0.9;
            lift = (w->level - bottom) / 5.0f + gGravity / 3.0f;
            a->vel.y = a->vel.y + MIN(lift, gWaterLiftMax);
        }
    } else if ((a->flags & 0x200000) && prevBottom < w->level && a->stats != NULL && a->stats->unk0A != 0) {
        if (a == &gBall || a->kind == ACTOR_KIND_PROJECTILE) {
            /* read once; landed on the blanket instruction and still open
             * (HANDOFF.md, rulings of 2026-12-09): notes/matching/water.md */
            Actor *g = &gPlayerActor;

            if (a == &gBall && g->stats->state == 0xE) {
                playerSetState(0xF);
            } else if (a->stats->waterState != WATER_OUT) {
                if (a->kind == ACTOR_KIND_PROJECTILE || gPlayerActor.stats->state != 0xE) {
                    a->stats->unk0A = 0;
                    a->vel.y *= 0.8;
                }
            }
        } else {
            a->stats->unk0A = 0;
            a->vel.y *= 0.6;
        }
        if (a->vel.y > 3.0f) {
            a->vel.y = 3.0f;
        }
    }
}

/* Empty, and nothing calls it. */
static void func_801B48D4(void) {
}

/* The splash an actor makes crossing the surface at height y: footprint
 * rings from waterRipples sized by its fall speed (clamped to 1..5), a sound
 * for all but kind 4 when that is 2 or more, and pclRingRandom when it is 3
 * or more. `v + 0.0f` is the ROM's: notes/matching/water.md. */
void waterSplash(f32 y, Actor *a, Vec3f *dir, s16 flag) {
    Vec3f pos;
    f32 v;
    f32 w;
    f32 t;

    if (a->shadow != NULL && a->shadow->groundDist == -1.0f) {
        return;
    }
    pos.x = a->pos.x;
    pos.z = a->pos.z;
    pos.y = y;
    if (a->kind == 3) {
        if (flag) {
            v = ABS(a->prevVel.y / 2.0f);
            waterRipples(pos.x, pos.y, pos.z, MIN(MAX(v, 1.0f), 5.0f), 1, dir, gTexAiRipple, 0x400);
        }
    } else if (flag) {
        t = MIN(10.0f, a->beh->mass);
        v = ABS(a->prevVel.y * t / 15.0f);
        v = MIN(MAX(v, 1.0f), 5.0f);
        w = v * 20.0f;
        waterRipples(pos.x, pos.y, pos.z, v, 1, dir, gTexAiRipple, 0x400);
        if (a->kind != ACTOR_KIND_PROJECTILE && w >= 40.0f) {
            sfxPlayAt(a->vel.y > 0.0f ? 3 : 2, &a->pos, w, 0x80);
        }
    }
    if (flag) {
        if (v >= 3.0f) {
            pclRingRandom(&pos, MIN(v + 0.0f, 5.0f), v);
        }
    }
}

/* Once a frame: eases the alpha of every actor standing on a surface-12
 * plane toward 0x50; advances every UV-animated mesh (MDL_FLAG_UV_ANIM) of
 * the actor list and of gFgObjs with meshWaveUv; and scrolls the mesh of
 * every platform with flag 0x200 at rest, once per frame (the root node's
 * first word is the frame stamp). */
void meshAnimateAll(void) {
    Actor *a;
    Plat *plat;
    s32 i;

    for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
        if (a->planes != NULL && a->planes->surf == SURF_RIPPLE) {
            a->alpha = a->alpha - (a->alpha - 0x50) / 2.5;
        }
        if (a->model->root->flags.h.h32 & MDL_FLAG_UV_ANIM) {
            meshWaveUv(a->model->root);
        }
    }
    for (i = 0; i < gFgObjCount; i++) {
        a = gFgObjs[i];
        if (a->model->root->flags.h.h32 & MDL_FLAG_UV_ANIM) {
            meshWaveUv(a->model->root);
        }
    }
    for (plat = gPlatList.sentinel.next; plat != &gPlatList.sentinel; plat = plat->next) {
        if ((plat->flags & PLAT_FLAG_CARRIES) && plat->pull == 0.0f) {
            if (gModeFrames < 12 || plat->act.model->root->unk00 < gModeFrames) {
                meshScrollUv(&plat->act, -plat->carry.z, -plat->carry.x);
                plat->act.model->root->unk00 = gModeFrames;
            }
        }
    }
}

/* The per-frame pass over the water: the weather and underwaterUpdate,
 * then every actor with planes and a period (unk23) throws a particle off a
 * random corner of a random plane every unk23 frames, and every actor's
 * water state is cleared; then every surface moves its level toward levelTo
 * (a quarter of the difference, at most 1 a frame), keeps its box 25 either
 * side of it and carries its actor along, and is tested against every wet-
 * able actor (waterTestActor) and every particle in use: PCL_TRAJ floats
 * (waterActorUpdate), PCL_BUBBLE pops above the surface, any other splashes
 * and is retired on the frame it crosses (PCL_P silently).
 * The loop forms are the ROM's: notes/matching/water.md. */
void waterUpdate(void) {
    Vec3f pos;
    Vec3f dir;
    Actor *a;
    Water *w;
    Pcl *pcl;
    Pcl *drip;
    f32 step;
    s32 i;

    weatherUpdate();
    underwaterUpdate();
    if (gModeFrames == 0) {
        return;
    }
    for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
        if (a->planes != NULL && a->unk23 != 0 && gModeFrames % a->unk23 == 0) {
            /* VSUB, every operand an address: notes/matching/water.md */
            pos = *(Vec3f *)&a->planes[randInt(a->model->root->mesh->count)].v[randInt(3) * 3];
            VSUB(&dir, &pos, &gCamEye.pos);
            vec3Normalize(&dir);
            vec3AccScaled(&pos, &dir, sPlaneDripPush);
            drip = pclSpawn(sPlaneDripKind, &pos, &gVec3Zero, 0, 0);
            if (drip != NULL) {
                drip->spr.anim.desc.frameDelay = 0;
            }
        }
        if (a->stats != NULL) {
            a->stats->waterState = WATER_OUT;
        }
    }
    if (gPlayer.ballCopy != NULL) {
        gPlayer.ballCopy->act.stats->waterState = WATER_OUT;
    }
    for (w = gWaters.sentinel.prev; w != &gWaters.sentinel; w = w->prev) {
        if (w->level != w->levelTo) {
            step = (w->level - w->levelTo) / 4.0f;
            step = MIN(MAX(step, -1.0f), 1.0f);
            w->level = w->level - step;
            if (w->level - 25.0f < w->box.pos.y) {
                w->box.pos.y = w->level - 25.0f;
            }
            w->box.size.y = w->level + 25.0f - w->box.pos.y;
            if (w->actor != NULL) {
                w->actor->pos.y -= step;
            }
        }
        for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
            if (!(a->flags & 0x10000) && (a->flags & 0x200010)) {
                waterTestActor(a, w, 1);
            }
        }
        for (i = 0; i < PCL_MAX; i++) {
            if (gPcls[i].inUse == 0) {
                continue;
            }
            pcl = &gPcls[i];
            if (pcl->kind == PCL_SMOKE || pcl->kind == PCL_PUFF) {
                continue;
            }
            if (boxContains(&w->box, &pcl->act.pos)) {
                if (pcl->kind == PCL_TRAJ) {
                    if ((pcl->act.flags & 0x200080) == 0x200080 && w->level <= pcl->act.pos.y + pcl->act.radius && pcl->act.prevPos.y + pcl->act.radius < w->level) {
                        pcl->act.timer = 1;
                    }
                    waterActorUpdate(w, &pcl->act, 0);
                } else {
                    if (pcl->kind == PCL_BUBBLE && pcl->act.pos.y > w->level) {
                        pclRetire(pcl);
                    }
                    if (w->level <= pcl->act.pos.y + pcl->act.radius && pcl->act.prevPos.y + pcl->act.radius < w->level) {
                        if (pcl->kind == PCL_P) {
                            waterSplash(w->level, &pcl->act, NULL, 0);
                        } else {
                            waterSplash(w->level, &pcl->act, NULL, 1);
                        }
                        pclRetire(pcl);
                    } else if (pcl->act.pos.y - pcl->act.radius < w->level && w->level <= pcl->act.prevPos.y - pcl->act.radius) {
                        if (pcl->kind == PCL_P) {
                            waterSplash(w->level, &pcl->act, NULL, 0);
                        } else {
                            waterSplash(w->level, &pcl->act, NULL, 1);
                        }
                        pclRetire(pcl);
                    }
                }
            }
        }
    }
}

/* Throws `count` footprint rings out from (x, y, z), the i-th of size
 * i * size / 2, along `dir` or straight up when the caller passes none.
 * `buf` is never used; the frame has room for it: notes/matching/water.md. */
void waterRipples(f32 x, f32 y, f32 z, f32 size, s32 count, Vec3f *dir, Texture *tex, s16 flags) {
    Vec3f vel;
    u8 buf[0x68];
    Vec3f pos;
    Footprint *fp;
    s32 i;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    for (i = 1; i <= count; i++) {
        fp = jalloc(sizeof(Footprint), 1, "Footprint");
        fp->plat = 0;
        if (dir == NULL) {
            vel.x = vel.z = 0.0f;
            vel.y = 1.0f;
            footprintInit(fp, &pos, &vel, (i * size) / 2.0f, 80.0f, tex, FOOTPRINT_QUAD | FOOTPRINT_FAINT | FOOTPRINT_RECYCLE, flags);
        } else {
            footprintInit(fp, &pos, dir, (i * size) / 2.0f, 80.0f, tex, FOOTPRINT_FAINT | FOOTPRINT_RECYCLE, flags);
        }
        fp->alphaTo = 0;
        fp->size = 0.0f;
        if (tex == gTexAiRipple) {
            fp->alpha = 0xC8;
        }
        fp->alphaStep = 10;
        footprintLink(fp);
    }
}

/* The body of water with this id, or NULL. (The s32 parameter is the
 * ROM's: notes/matching/water.md.) */
Water *waterFind(s32 id) {
    Water *w;

    for (w = gWaters.sentinel.prev; w != &gWaters.sentinel; w = w->prev) {
        if (w->id == id) {
            return w;
        }
    }
    return NULL;
}

/* The underwater look, once a frame (waterUpdate). The camera is under
 * water when it is inside a surface's box and below its level. The fog
 * colour and distance, the backdrop's alpha and the ambient light are eased
 * a quarter of the way to the underwater values or back to the level's own,
 * the music is ducked and filtered, the player now and then makes a bubble
 * sound, the view's up vector sways, and the lights' scroll angles are
 * driven or put back to rest. The forms of the steps are the ROM's, and `unused`
 * is never used: notes/matching/water.md. */
static void underwaterUpdate(void) {
    Vec3f unused;
    Water *w;
    LightNode *light;
    s32 wasUnder;
    s32 r;
    s32 g;
    s32 b;
    s32 alpha;
    s16 dist;
    f32 d;

    wasUnder = gEyeUnderwater;
    gEyeUnderwater = 0;
    for (w = gWaters.sentinel.prev; w != &gWaters.sentinel; w = w->prev) {
        if (boxContains(&w->box, &gCamEye.pos) && gCamEye.pos.y - 0.0f < w->level) {
            gEyeUnderwater = 1;
        }
    }
    if (gEyeUnderwater) {
        r = (gGameState[0].level == LEVEL_PIRATES_BONUS) ? 0x15 : 0x2B;
        g = (gGameState[0].level == LEVEL_PIRATES_BONUS) ? 0x68 : 0xD0;
        b = (gGameState[0].level == LEVEL_PIRATES_BONUS) ? 0x4C : 0x99;
        dist = gUnderwaterFogMin;
        alpha = 0;
    } else {
        r = D_8028D7E0.r;
        g = D_8028D7E0.g;
        b = D_8028D7E0.b;
        dist = D_8028D7E0.min;
        alpha = (gGameState[0].level == LEVEL_HUB_7) ? gHubBackdropTint[6][3] : 0xFF;
    }
    d = gFog.r - r;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        gFog.r = gFog.r - d;
    }
    d = gFog.g - g;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        gFog.g = gFog.g - d;
    }
    d = gFog.b - b;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        gFog.b = gFog.b - d;
    }
    d = gFog.min - dist;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        gFog.min = gFog.min - d;
    }
    if (gBackdrops.count != 0) {
        d = gBackdrops.sentinel.next->alpha - alpha;
        if (ABS(d) > 1.0f) {
            d = d / 4.0f;
            gBackdrops.sentinel.next->alpha = gBackdrops.sentinel.next->alpha - d;
        }
    }
    if (gEyeUnderwater) {
        sndSetFxMix(gMusic.handle, 0x3C);
        sndSetVolume(gMusic.handle, 0x37);
        if (!(gCheatsOn & CHEAT_BIT(CHEAT_FISH_EYE))) {
            gViewFovTarget = 0x46;
        }
        if (gPlayerActor.stats->waterState == WATER_UNDER) {
            switch (randInt(100)) {
            case 1:
                sfxPlayAt(0x115, &gCamEye.pos, 0x3C, 0x80);
                break;
            case 2:
                sfxPlayAt(0x116, &gCamEye.pos, 0x3C, 0x80);
                break;
            case 3:
                sfxPlayAt(0x117, &gCamEye.pos, 0x3C, 0x80);
                break;
            case 4:
                sfxPlayAt(0xE8, &gCamEye.pos, 0x3C, 0x80);
                break;
            case 5:
                sfxPlayAt(0xE9, &gCamEye.pos, 0x3C, 0x80);
                break;
            }
        }
        r = 0x21;
        g = 0xB2;
        b = 0x7B;
        if (!wasUnder) {
            gUnderwaterPhase = -gModeFrames;
        }
        vec3RotateAxis(&gViewUp, &gViewUpRest, sineWave(20.0f, gModeFrames, gUnderwaterPhase) / 10.0f, AXIS_Z);
        for (light = gLights.list.sentinel.next; light != &gLights.list.sentinel; light = light->next) {
            light->angleTo[0] = angleWrap(light->angleTo[1] + 0.05);
            light->angleTo[1] = angleWrap(light->angleTo[1] + 0.1);
        }
    } else {
        sndSetFxMix(gMusic.handle, 0);
        sndSetVolume(gMusic.handle, 0x50);
        if (!(gCheatsOn & CHEAT_BIT(CHEAT_FISH_EYE))) {
            if (gGameState[0].level < LEVEL_INTRO) {
                gViewFovTarget = 0x2D;
            } else {
                gViewFovTarget = 0x23;
            }
        }
        r = gAmbientR;
        g = gAmbientG;
        b = gAmbientB;
        vec3Combine(&gViewUp, &gViewUp, 0.49f, &gViewUpRest, 0.51f);
        vec3Normalize(&gViewUp);
        for (light = gLights.list.sentinel.next; light != &gLights.list.sentinel; light = light->next) {
            light->angleTo[0] = light->angleRest[0];
            light->angleTo[1] = light->angleRest[1];
        }
    }
    d = gLights.a.l.col[0] - r;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        gLights.a.l.col[0] = gLights.a.l.col[0] - d;
        gLights.a.l.colc[0] = gLights.a.l.colc[0] - d;
    }
    d = gLights.a.l.col[1] - g;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        gLights.a.l.col[1] = gLights.a.l.col[1] - d;
        gLights.a.l.colc[1] = gLights.a.l.colc[1] - d;
    }
    d = gLights.a.l.col[2] - b;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        gLights.a.l.col[2] = gLights.a.l.col[2] - d;
        gLights.a.l.colc[2] = gLights.a.l.colc[2] - d;
    }
    gCamEye.stats->waterState = gEyeUnderwater;
}

/* One actor against one body of water: inside the box the actor gets
 * waterActorUpdate every frame, waterSplash on the frame its top or bottom
 * edge crosses the surface, and, when `wake`, waterWake while it straddles
 * it. Returns whether any of that happened or the actor is in water. */
s32 waterTestActor(Actor *a, Water *w, s32 wake) {
    s32 ret = 0;

    if (boxContainsRaised(&w->box, &a->pos, a->radius)) {
        if (a == &gPlayerActor && gPlayerActor.stats->state == PLAYER_STATE_BALL) {
            return 0;
        }
        if (w->level <= a->pos.y + a->radius && a->prevPos.y + a->radius < w->level) {
            waterSplash(w->level, a, NULL, 1);
            ret = 1;
        } else if (a->pos.y - a->radius < w->level && w->level <= a->prevPos.y - a->radius) {
            waterSplash(w->level, a, NULL, 1);
            ret = 1;
        }
        waterActorUpdate(w, a, !(a->flags & 0x10000000));
        if (wake && a->pos.y - a->radius < w->level && w->level <= a->pos.y + a->radius) {
            waterWake(&a->pos, &a->vel, a->col->plats[0], w->level, sqrtf(a->vel.x * a->vel.x + a->vel.z * a->vel.z), &gUpAxisAngle);
            ret = 1;
        }
    }
    if (a->stats != NULL && a->stats->waterState != WATER_OUT) {
        ret = 1;
    }
    return ret;
}

/* The ripple an actor leaves while it straddles a surface: every third
 * frame, and only near the camera, one footprint ring at pos + vel lifted
 * to the surface height y, sized by the horizontal speed clamped to
 * 1.5..2.0, fainter when the actor is nearly still. `plat` is not used, nor
 * is `buf`; `speed` is assigned back: notes/matching/water.md. */
void waterWake(Vec3f *pos, Vec3f *vel, void *plat, f32 y, f32 speed, Quat *q) {
    Vec3f pt;
    Vec3f dir;
    u8 buf[0x68];
    Footprint *fp;
    s8 slow = 0;

    if (gModeFrames % 3 != 0) {
        return;
    }
    if (vec3DistSq(pos, &gCamEye.pos) > gViewFarSq + gViewFarSq) {
        return;
    }
    if (speed < 0.5) {
        slow = 1;
    }
    fp = jalloc(sizeof(Footprint), 1, "Footprint");
    fp->plat = 0;
    vecXZAdd(&pt, pos, vel);
    pt.y = y;
    dir = *(Vec3f *)q;
    speed = MIN(MAX(speed, 1.5), 2.0);
    footprintInit(fp, &pt, &dir, speed, 15.0f, gTexAiWake, FOOTPRINT_FAINT | FOOTPRINT_RECYCLE, 0x400);
    fp->size = 0.6f;
    fp->alpha = slow ? 0x32 : 0x5A;
    fp->r = 0xC8;
    fp->alphaTo = 0;
    fp->g = 0xFF;
    fp->b = 0xFF;
    footprintLink(fp);
}
