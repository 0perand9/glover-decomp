/*
 * collect.c: garibs, pickups, power-ups, score and lives.
 *
 * Garibs come in groups (GaribGp, "GaribGp%d"); garibsUpdate drops a
 * released group, collects a garib Glover or the ball touches and scores
 * the combo. A pickup (Collect, "Collect") shows a power-up's model;
 * collectsUpdate spins it, takes it and starts the power-up (powerUpStart),
 * and runs the fifteen power-up timers down to powerUpEnd. scoreAdd,
 * gainLife and garibCollected keep the score, lives and garib count.
 *
 * Records: Garib, GaribGp, GaribList, Collect, CollectList (include/collect.h).
 * Entry points: collectListInit, garibGpListInit, collectNew and the garib
 * group functions (the loader), collectiblesUpdate (each frame),
 * powerUpStart/powerUpEnd, scoreAdd, gainLife, garibCollected.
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
#include "crc.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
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
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* The pickups, the finished level's garib total (only game.c uses it: it
 * reads gGaribTotal as gLastGaribTotal[1] and copies it into [0] at the level's
 * end), the level's garib count and the garib groups (include/collect.h). */
CollectList gCollectList;
s32 gLastGaribTotal[1];
s32 gGaribTotal;
GaribList gGaribGpList;

static void garibsUpdate(void);
static void collectsUpdate(void);

extern u8 *gPowerUpModels[];
/* The particle textures (src/game/particle.c), as far as this file's sprite
 * table needs them: records of 0x10 bytes whose head is a WidgetSub. */
extern Unk801F1B24 gPclTex[];

/* The particle a garib sheds, and the sound the ball's combo plays. */
static s16 gGaribSparkle = 6;
static s16 sComboGaribSfx = 145;
/* The garib kinds' sprites (enum GaribKind), each one of the particle
 * textures (include/screen.h declares it). */
WidgetDesc gGaribSprites[4] = {
    { (WidgetSub *)&gPclTex[12], 0, SPR_ANIM_RANDOM_LOOP, 150, 150, 64, 64, 0, 0 },
    { (WidgetSub *)&gPclTex[35], 0, SPR_ANIM_OFF, 255, 255, 64, 64, 0, 0 },
    { (WidgetSub *)&gPclTex[19], 0, SPR_ANIM_RANDOM_LOOP, 255, 255, 64, 64, 0, 0 },
    { (WidgetSub *)&gPclTex[36], 32, SPR_ANIM_RANDOM_LOOP, 150, 150, 64, 64, 0, 0 },
};
/* The rest height of each kind (garibsUpdate). Four, one per kind: the
 * fourth is 0.0. */
static f32 gGaribRestHeight[4] = { 10.0f, 13.0f, 13.0f, 0.0f };
/* The combo timer and the combo count (garibsUpdate). */
static s16 gComboTimer = 0;
static s16 gComboCount = 0;
/* The combo's pitch step: this object's last .data, ending off a word
 * boundary (notes/matching/collect.md). */
s16 gComboPitchStep = 8;
/* The HUD's garib counter sprite (screen.c's ScreenSpr): garibsUpdate
 * bursts debris from its position. */
extern Spr gHudGaribSpr;
int abs(int x);

/* Three registries, each a circular list whose sentinel is a whole node in
 * the list record, with the count behind it. */

extern f32 findFloor(void *arg0, void *arg1, void *arg2, void *arg3);

/* Appends at the tail. Non-static __inline: collectNew has a copy of the
 * body in line as well. */
__inline void collectAdd(Collect *n) {
    if (n->prev == NULL) {
        gCollectList.count++;
        n->next = &gCollectList.sentinel;
        n->prev = gCollectList.sentinel.prev;
        gCollectList.sentinel.prev->next = n;
        gCollectList.sentinel.prev = n;
    }
}

/* Unlinks, destroys the actor and frees the node. Non-static __inline:
 * collectsUpdate has a copy of the body in line as well. */
__inline void collectFree(Collect *n) {
    if (n->prev != NULL) {
        gCollectList.count--;
        n->prev->next = n->next;
        n->next->prev = n->prev;
        actorFree(&n->act);
        jfree(&n);
    }
}

void collectListInit(void) {
    gCollectList.count = 0;
    gCollectList.sentinel.next = &gCollectList.sentinel;
    gCollectList.sentinel.prev = &gCollectList.sentinel;
}

/* The chained assignment is the ROM's store order (notes/matching/collect.md). */
void garibGpListInit(void) {
    gGaribGpList.count = 0;
    gGaribGpList.sentinel.next = gGaribGpList.sentinel.prev = &gGaribGpList.sentinel;
}

/* Registry C inserts at the HEAD, where B appends at the tail. */
void garibGpAdd(GaribGp *n) {
    if (n->next == NULL) {
        gGaribGpList.count++;
        n->prev = &gGaribGpList.sentinel;
        n->next = gGaribGpList.sentinel.next;
        gGaribGpList.sentinel.next->prev = n;
        gGaribGpList.sentinel.next = n;
    }
}

void garibGpRemove(GaribGp *n) {
    n->prev->next = n->next;
    n->next->prev = n->prev;
    gGaribGpList.count--;
}

void garibRingInit(GaribRing *l) {
    l->count = 0;
    l->sentinel.prev = &l->sentinel;
    l->sentinel.next = &l->sentinel;
}

/* `l` holds &o->list ahead of the test, as the ROM does
 * (notes/matching/collect.md). */
void garibGpAddGarib(GaribGp *o, Garib *n) {
    GaribRing *l = &o->list;

    if (n->next == NULL) {
        l->count++;
        n->prev = &l->sentinel;
        n->next = l->sentinel.next;
        l->sentinel.next->prev = n;
        l->sentinel.next = n;
    }
}

/* The "$Revision:" pair every game object puts at the head of its .rodata
 * run (rcsid run 38); it has to stay ahead of anything here that emits
 * rodata. The floating constants are plain literals, pooled per function. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void garibGpRelease(s16 id, f32 height) {
    GaribGp *n;
    Garib *s;
    void *plat;

    for (n = gGaribGpList.sentinel.next; n != &gGaribGpList.sentinel; n = n->next) {
        if (n->id == id && (height != 0.0f || n->held == 1)) {
            if (height != 0.0f) {
                n->centre.y = height;
            }
            n->held = 0;
            for (s = n->list.sentinel.next; s != &n->list.sentinel; s = s->next) {
                if (s->state == GARIB_HIDDEN) {
                    s->size = 1.0f;
                    s->sizeTarget = 1.0f;
                    s->fallSpeed = 0;
                    sprAnimStart(&s->spr, &gGaribSprites[s->kind], 0);
                    sprLink(&s->spr, NULL);
                    if (height != 0.0f) {
                        s->spr.pos.y = height;
                    }
                    s->state = GARIB_LIVE;
                    if (s->unk0F == 0) {
                        s->height = findFloor(&s->spr.pos, &s->plane, &plat, 0);
                    }
                }
            }
        }
    }
}

/* dst = a - b. An inline, not written out at its two uses: the ROM reads
 * each component of the object by its own address (notes/matching/collect.md). */
static __inline void vecSub(Vec3f *d, Vec3f *a, Vec3f *b) {
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}

/* The garibs' frame, group by group. Each shown garib records its distance
 * from the camera, falls and bounces while its group is loose until it comes
 * to rest (GARIB_LANDED), eases its size and, for GARIB_KIND_LIFE, sheds a
 * sparkle. Unless Glover and the ball are both beyond the group's radius,
 * each garib is tested against the nearer of the two and collected within
 * its radius + 15: the combo goes up (one for Glover, two for the ball), and
 * the score and the particle follow the combo (10, 20, 50, 100, 500, doubled
 * for the power ball); a healing or life garib scores 500 and heals.
 *
 * The ROM reads some locals before this function assigns them (when the
 * ball or Glover block is skipped); those reads, and the other spellings
 * the ROM fixes, are in notes/matching/collect.md. */
static void garibsUpdate(void) {
    GaribGp *n;
    Garib *s;
    Vec3f v;
    Pcl *p;
    Pcl *q;
    s32 first;
    s32 who;
    s32 mult;
    s32 pitch;
    f32 r;
    f32 best;
    f32 dBall;
    f32 dPlayer;
    f32 rPlayer;
    f32 vel;

    if (gComboTimer == 0 || --gComboTimer == 0) {
        gComboCount = 0;
    }
    for (n = gGaribGpList.sentinel.next; n != &gGaribGpList.sentinel; n = n->next) {
        first = 1;
        for (s = n->list.sentinel.next; s != &n->list.sentinel; s = s->next) {
            if (s->state != GARIB_HIDDEN) {
                if (s->state >= 2) {
                    s->state--;
                }
                s->camDistSq = vec3DistSq(&s->spr.pos, &gCamEye.pos);
                r = gGaribRestHeight[s->kind];
                if (n->held == 0 && s->state != GARIB_LANDED) {
                    vel = (s->fallSpeed - gGravity > -15.0) ? s->fallSpeed - gGravity : -15.0;
                    s->fallSpeed = vel;
                    s->spr.pos.y += s->fallSpeed;
                    if (first) {
                        n->centre.y += s->fallSpeed;
                    }
                    if (s->unk0F == 0) {
                        s->height += s->fallSpeed;
                    }
                    if (s->height < r && s->fallSpeed <= 0.0f) {
                        s->fallSpeed = -s->fallSpeed * 0.7;
                        s->spr.pos.y += s->fallSpeed;
                        if (first) {
                            n->centre.y += s->fallSpeed;
                        }
                        if (s->unk0F == 0) {
                            s->height += s->fallSpeed;
                        }
                        if (((s->fallSpeed > 0.0f) ? s->fallSpeed : -s->fallSpeed) < 0.5) {
                            s->state = GARIB_LANDED;
                        }
                    }
                    first = 0;
                }
                s->size = s->size - (s->size - s->sizeTarget) / 2.0f;
                s->spr.scaleY = s->spr.scaleX = s->size * 64.0f;
                if (s->kind == GARIB_KIND_LIFE) {
                    v.x = 0.0f;
                    v.y = sineWave(5.0f, 0.0f, gModeFrames) * 5.0f;
                    v.z = 10.0f;
                    vec3RotateY(&v, &v, (f32)gModeFrames / 3.0);
                    v.x += s->spr.pos.x;
                    v.y += s->spr.pos.y;
                    v.z += s->spr.pos.z;
                    q = pclSpawn(gGaribSparkle, &v, &gVec3Zero, 0, 0);
                    if (q != NULL) {
                        q->act.timer = q->life = q->spr.anim.desc.life = q->spr.anim.life = 10;
                    }
                }
            }
        }
        if (vec3Dist(&n->centre, &gPlayerActor.pos) > n->radius &&
            vec3Dist(&n->centre, &gBall.pos) > n->radius) {
            continue;
        }
        for (s = n->list.sentinel.next; s != &n->list.sentinel; s = s->next) {
            if (abs(s->state) == 1) {
                best = 100000.0f;
                if (gBallState.lostTimer == 0) {
                    r = gBall.radius * 1.5;
                    vecSub(&v, &gBall.pos, &s->spr.pos);
                    best = v.x * v.x + v.y * v.y + v.z * v.z;
                    dBall = best;
                    who = 2;
                    mult = 1;
                    if (gBallState.kind == BALL_KIND_CBALL) {
                        mult = 2;
                    }
                }
                if (gPlayerActor.stats->state != PLAYER_STATE_BALL) {
                    vecSub(&v, &gPlayerActor.pos, &s->spr.pos);
                    dPlayer = v.x * v.x + v.y * v.y + v.z * v.z;
                    rPlayer = gPlayerActor.radius;
                    if (dPlayer < dBall) {
                        r = rPlayer;
                        best = dPlayer;
                        who = 1;
                        mult = 1;
                    }
                }
                if (best < (r + 15.0) * (r + 15.0)) {
                    s->state = GARIB_HIDDEN;
                    sprUnlink(&s->spr);
                    pclSpawn(PCL_BSTAR, &s->spr.pos, &gVec3Zero, 0, 0);
                    if (who == 1) {
                        if (gComboCount < 5) {
                            gComboCount++;
                        }
                    } else {
                        if (gComboCount < 6) {
                            gComboCount += 2;
                        }
                    }
                    gComboTimer = 20;
                    if (s->kind != GARIB_KIND_PLAIN) {
                        if (gPlayerStats[PSTAT_HEALTH] < 3) {
                            gPlayerStats[PSTAT_HEALTH]++;
                            gHudMeters[2].value = 0x800;
                        }
                        p = pclSpawn(PCL_SCORE + 4, &s->spr.pos, &gVec3Zero, 0, 0);
                        scoreAdd(mult * 500);
                        gHudMeters[0].value = 0x800;
                        debrisBurst(gHudGaribSpr.pos.x, gHudGaribSpr.pos.y, 6, DEBRIS_SPARK);
                        if (s->kind == GARIB_KIND_LIFE) {
                            gainLife();
                        } else {
                            garibCollected(&s->spr.pos, 0x80, SFX_GARIB);
                        }
                    } else {
                        debrisBurst(gHudGaribSpr.pos.x, gHudGaribSpr.pos.y, 6, DEBRIS_SPARK);
                        pitch = (gComboCount - 1) * gComboPitchStep + 0x80;
                        switch (gComboCount) {
                        case 1:
                            p = pclSpawn(PCL_SCORE, &s->spr.pos, &gVec3Zero, 0, 0);
                            scoreAdd(mult * 10);
                            break;
                        case 2:
                            p = pclSpawn(PCL_SCORE + 1, &s->spr.pos, &gVec3Zero, 0, 0);
                            scoreAdd(mult * 20);
                            break;
                        case 3:
                            p = pclSpawn(PCL_SCORE + 2, &s->spr.pos, &gVec3Zero, 0, 0);
                            scoreAdd(mult * 50);
                            break;
                        case 4:
                            p = pclSpawn(PCL_SCORE + 3, &s->spr.pos, &gVec3Zero, 0, 0);
                            scoreAdd(mult * 100);
                            break;
                        default:
                            if (best == dPlayer) {
                                pitch -= gComboPitchStep;
                                p = pclSpawn(PCL_SCORE + 3, &s->spr.pos, &gVec3Zero, 0, 0);
                                scoreAdd(mult * 100);
                            } else {
                                p = pclSpawn(PCL_SCORE + 4, &s->spr.pos, &gVec3Zero, 0, 0);
                                scoreAdd(mult * 500);
                            }
                            break;
                        }
                        if (mult == 1) {
                            garibCollected(&s->spr.pos, pitch, SFX_GARIB);
                        } else {
                            garibCollected(&s->spr.pos, pitch, sComboGaribSfx);
                        }
                    }
                    if (p != NULL) {
                        p->act.pos.y += 6.0f;
                    }
                    if (mult == 2) {
                        p = pclSpawn(PCL_SCORE + 5, &s->spr.pos, &gVec3Zero, 0, 0);
                        if (p != NULL) {
                            p->act.pos.y -= 2.0f;
                        }
                    }
                }
            }
        }
    }
}

/* The pickups' frame, three passes: every pickup spins, shrinks away when
 * taken (300 points; freed, or back after `respawn` frames) and grows back;
 * one within reach of Glover is taken, and its power-up starts at once or
 * waits for Glover to cast it (PLAYER_STATE_CAST); and the fifteen power-up
 * timers run down to powerUpEnd. Matching notes: notes/matching/collect.md. */
static void collectsUpdate(void) {
    Collect *n;
    Collect *next;
    Vec3f v;
    Pcl *p;
    f32 f;
    s32 d;
    s32 i;

    for (n = gCollectList.sentinel.prev; n != &gCollectList.sentinel; n = next) {
        next = n->prev;
        n->act.rot.y = angleWrap(n->act.rot.y - 0.2);
        eulerToQuat(&n->act.orient, &n->act.rot.x);
        if (n->timer > 0) {
            n->act.shadow->alphaTo = 0;
            n->timer--;
            f = (f32)n->timer * 0.7 / 10.0;
            n->act.scale.x = f;
            n->act.scale.y = f;
            n->act.scale.z = f;
            if (n->timer == 0) {
                pclBurst(&n->act.pos, 6, PCL_STAR);
                scoreAdd(300);
                if (n->respawn == 0) {
                    collectFree(n);
                } else {
                    n->timer = -n->respawn;
                }
            }
        } else if (n->timer < 0) {
            n->timer++;
            if (-n->timer < 10) {
                if (n->size == 0.0f) {
                    n->timer--;
                } else {
                    f = (f32)(n->timer + 10) * 0.7 / 10.0;
                    n->act.scale.x = f;
                    n->act.scale.y = f;
                    n->act.scale.z = f;
                }
            }
            if (n->timer == 0) {
                n->active = 1;
                n->act.shadow->alphaTo = 0xFF;
            }
        }
        if (n->active != 0) {
            f = n->act.scale.x;
            f -= (f - n->size) / 2.0f;
            n->act.scale.x = f;
            n->act.scale.y = f;
            n->act.scale.z = f;
            d = (n->act.alpha - n->unkFC) / 2;
            if (d < -15) {
                d = -15;
            }
            if (d > 15) {
                d = 15;
            }
            f = d;
            n->act.alpha -= f;
            if (n->unkFC > 0) {
                v.x = 0.0f;
                v.y = sineWave(5.0f, 0.0f, gModeFrames) * 5.0f + randInt(5) - 2.0f;
                v.z = 14.0f;
                vec3RotateY(&v, &v, (f32)gModeFrames / 3.0);
                v.x += n->act.pos.x;
                v.y += n->act.pos.y;
                v.z += n->act.pos.z;
                p = pclSpawn(gGaribSparkle, &v, &gVec3Zero, 0, 0);
                if (p != NULL) {
                    p->act.timer = p->life = p->spr.anim.desc.life = p->spr.anim.life = 10;
                }
            }
        }
    }
    for (n = gCollectList.sentinel.prev; n != &gCollectList.sentinel; n = n->prev) {
        Vec3f *pos = &gPlayerActor.pos;

        if (n->active == 1 && n->size != 0.0f && n->unkFC > 0) {
            v.x = pos->x - n->act.pos.x;
            v.y = pos->y - n->act.pos.y;
            v.z = pos->z - n->act.pos.z;
            if (v.x * v.x + v.y * v.y + v.z * v.z < n->radiusSq) {
                n->active = 0;
                n->timer = 10;
                n->act.shadow->alphaTo = 0;
                sfxPlayAt(SFX_PICKUP, &n->act.pos, 100, 0x80);
                gPlayerStats[PSTAT_CAST] = n->kind;
                gPlayerStats[24] = n->kind;
                if (gPlayer.otherGlove != 0 || gPlayerActor.stats->state == 0x21 || gBall.owner == &gPlayerActor ||
                    gGameState[0].level == LEVEL_SPACE_BONUS || n->kind == POWERUP_DEATH || n->kind == POWERUP_FROG || n->kind == POWERUP_RBLADES) {
                    powerUpStart(n->kind, n->time);
                } else {
                    playerSetState(PLAYER_STATE_CAST);
                    gPlayer.castTime = n->time;
                }
            }
        }
    }
    for (i = 0; i < 15; i++) {
        if (gPlayerStats[5 + i] > 0) {
            if (gPlayerStats[5 + i] >= 2) {
                gPlayerStats[5 + i]--;
            } else {
                powerUpEnd(i);
            }
        }
    }
}

void collectiblesUpdate(void) {
    garibsUpdate();
    collectsUpdate();
}

/* Loads a power-up's model into an actor (the shape of actorLoadModel),
 * turned away from the other carried model if there is one. Non-static
 * __inline: powerUpStart has four copies in line (notes/matching/collect.md). */
__inline void powerUpLoadModel(Actor *a, s32 idx, f32 scale) {
    if (a->model == NULL) {
        objFind(&a->model, crcString(gPowerUpModels[idx]), gPowerUpModels[idx], 1);
        actorAllocParts(a, 0);
        a->flags = 0x10004;
        a->kind = idx + 1000;
        a->orient = gQuatIdentity;
        a->scale.x = scale;
        a->scale.y = scale;
        a->scale.z = scale;
        if (a == &gPlayer.potionActor && gBallState.powerUpActor.model != NULL) {
            a->rot.y = angleWrap(gBallState.powerUpActor.rot.y + 3.141592654);
        } else if (a == &gBallState.powerUpActor && gPlayer.potionActor.model != NULL) {
            a->rot.y = angleWrap(gPlayer.potionActor.rot.y + 3.141592654);
        }
        actorLink(a);
    }
}

/* Takes power-up `kind` for `time` frames (the timers collectsUpdate runs
 * down are gPlayerStats[5 + kind]): a negative time is set as it is, a
 * positive one is added to a timer already running, and only a fresh timer
 * goes on to switch the effect on. Kinds 0..2 swap the model Glover carries
 * (gPlayer.potionActor) and are remembered in gPlayerStats[22]; 3 recolours his
 * skin from the second texture; 4..6 change how he moves, 5 and 6 with a
 * model of their own (fastActor, bladesActor); 7..12 change the ball's kind
 * (gActBeh[kind - 6], its textures and its four trail actors), 11 only
 * arming it the first time; 13 and 14 put the model on the ball's partner
 * actor (gBallState.powerUpActor). -1 ends 7..12.
 * Matching notes: notes/matching/collect.md. */
void powerUpStart(s32 kind, s32 time) {
    s32 i;

    if (kind == POWERUP_SNOW && gBallState.growth == 0.0f) {
        ballTextureMixKind(BALL_KIND_SNOW);
        *gGballTexWord = gBallTextures[BALL_KIND_SNOW]->pixels;
        *gGballPalWord = gBallTextures[BALL_KIND_SNOW]->palette;
        *gCballTexWord = gBallTextures[BALL_KIND_SNOW]->pixels;
        *gCballPalWord = gBallTextures[BALL_KIND_SNOW]->palette;
        *gGblBtTexWord = gBallTextures[BALL_KIND_SNOW]->pixels;
        *gGblBtPalWord = gBallTextures[BALL_KIND_SNOW]->palette;
        gBallState.growth = 1.0f;
        gBall.beh = &gActBeh[5];
        for (i = 0; i < 4; i++) {
            gBallHitMarks[i].alpha = 0;
        }
        return;
    }
    if (kind > 0) {
        if (time < 0) {
            gPlayerStats[5 + kind] = time;
        } else if (gPlayerStats[5 + kind] != 0) {
            gPlayerStats[5 + kind] += time;
            return;
        } else {
            gPlayerStats[5 + kind] = time;
        }
    }
    switch (kind) {
    case -1:
        gBall.shadow->alphaTo = 0xFF;
        for (i = 7; i < 13; i++) {
            powerUpEnd(i);
        }
        break;
    case POWERUP_STICKY:
        gPlayer.unk4E8 = 0;
        gPlayerActor.flags |= ACTOR_FLAG_SPIN | ACTOR_FLAG_CAP_3D;
        *gShinTexWords[0] = gGloveTex[1]->pixels;
        *gShinTexWords[1] = gGloveTex[1]->pixels;
        if (gShinPalWords[0] != NULL) {
            *gShinPalWords[0] = gGloveTex[1]->palette;
        }
        if (gShinPalWords[1] != NULL) {
            *gShinPalWords[1] = gGloveTex[1]->palette;
        }
        colourPuffRing(&gPlayerActor.pos);
        sfxPlayAt(SFX_POWERUP, &gPlayerActor.pos, 100, 200);
        break;
    case POWERUP_HERCULES:
        gPlayer.squashStep = 1;
        gPlayer.unk514 = 0;
        gPlayer.stateLock = 10;
        gPlayerActor.beh->mass = 18.0f;
        playerScaleSize(&gPlayerActor.col->spheres[0].targetRadius, 13.0f);
        gPlayerActor.col->spheres[0].radius = gPlayerActor.col->spheres[0].targetRadius;
        colourPuffRing(&gPlayerActor.pos);
        sfxPlayAt(SFX_POWERUP, &gPlayerActor.pos, 100, 200);
        break;
    case POWERUP_FAST:
        gPlayerActor.beh->accel = 10.0f;
        gPlayerActor.beh->moveSpeed = 10.0f;
        powerUpLoadModel(&gPlayer.fastActor, kind, 0.2f);
        colourPuffRing(&gPlayerActor.pos);
        sfxPlayAt(SFX_POWERUP, &gPlayerActor.pos, 100, 200);
        break;
    case POWERUP_BLADES:
        powerUpEnd(POWERUP_STICKY);
        powerUpEnd(POWERUP_HERCULES);
        powerUpEnd(POWERUP_FAST);
        playerSetState(0x21);
        gPlayer.bladeSpin = 0;
        gPlayerActor.beh->accel = gPlayerActor.beh->accel * 0.2;
        powerUpLoadModel(&gPlayer.bladesActor, 0, 0.2f);
        gPlayer.bladesActor.owner = &gPlayerActor;
        gPlayer.bladesActor.scale.x = 0.15f;
        gPlayer.bladesActor.scale.y = 0.05f;
        gPlayer.bladesActor.scale.z = 0.15f;
        colourPuffRing(&gPlayerActor.pos);
        sfxPlayAt(SFX_POWERUP, &gPlayerActor.pos, 100, 200);
        break;
    case POWERUP_CBALL:
        if (gBallState.growth != 0.0f) {
            actorThrowPieces(&gBall, gSnowBitModel, 8, 1.0f);
        }
        gCheatsOn &= ~CHEAT_BIT(CHEAT_ENEMY_BALL);
    case POWERUP_BOWLING:
    case POWERUP_POWER:
    case POWERUP_BEARING:
    case POWERUP_BEACH:
        powerUpEnd(POWERUP_SNOW);
    case POWERUP_SNOW:
        if (gBallState.extraSphereFrames == 0) {
            ballTextureMixKind(kind - 6);
            *gGballTexWord = gBallTextures[kind - 6]->pixels;
            *gGballPalWord = gBallTextures[kind - 6]->palette;
            *gCballTexWord = gBallTextures[kind - 6]->pixels;
            *gCballPalWord = gBallTextures[kind - 6]->palette;
            *gGblBtTexWord = gBallTextures[kind - 6]->pixels;
            *gGblBtPalWord = gBallTextures[kind - 6]->palette;
        }
        gBall.flags &= ~gBall.beh->flags;
        gBall.beh = &gActBeh[kind - 6];
        gBall.flags |= gBall.beh->flags;
        gBall.col->spheres[0].targetRadius = gBall.beh->sphereRadius;
        gBall.shadow->alphaTo = 0xFF;
        ballSetKind(kind - 6);
        if (gGameState[0].level == LEVEL_PREHIST_BOSS) {
            gBall.damping = 1.0f;
        } else {
            gBall.damping = gBall.beh->damping;
        }
        if (kind == POWERUP_CBALL) {
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 0;
            }
        } else {
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 100;
            }
        }
        break;
    case POWERUP_BOOMER:
        nmeReleaseBall();
        gBallInactive = 0;
        gBall.flags = gActBeh[gBallState.kind].flags;
        powerUpEnd(POWERUP_VANISH);
        if (playerHoldsBall() == 0) {
            gBallState.boomerFrames = 50;
        }
        powerUpLoadModel(&gBallState.powerUpActor, kind, 0.2f);
        break;
    case POWERUP_VANISH:
        nmeReleaseBall();
        gBallInactive = 0;
        gBall.flags = gActBeh[gBallState.kind].flags;
        powerUpEnd(POWERUP_BOOMER);
        if (playerHoldsBall() == 0) {
            gBallState.boomerFrames = 50;
        }
        powerUpLoadModel(&gBallState.powerUpActor, kind, 0.2f);
        break;
    case POWERUP_RBLADES:
    case POWERUP_DEATH:
    case POWERUP_FROG:
    default:
        for (i = 0; i < 3; i++) {
            if (i != kind) {
                powerUpEnd(i);
            }
        }
        if (kind != POWERUP_RBLADES) {
            powerUpLoadModel(&gPlayer.potionActor, kind, 0.2f);
        }
        gPlayerStats[PSTAT_POTION] = kind;
        break;
    }
    if (gBall.beh->squashMax == 0.0f) {
        gBall.stats->squash.f = 0.0f;
    }
}

/* Ends power-up `kind`: the pickups of that kind that are away come back
 * in ten frames, its timer is cleared and what powerUpStart switched on is
 * undone. BulletKind 11 with the ball already armed (gBallState.growth) only puts
 * the ball back to the kind it had.
 * Matching notes: notes/matching/collect.md. */
void powerUpEnd(s32 kind) {
    Vec3f pos;
    struct ActCol *col;
    Collect *n;
    s32 i;

    if (kind == POWERUP_SNOW && gBallState.growth != 0.0f) {
        gBallState.growth = 0.0f;
        *gGballTexWord = gBallTextures[gBallState.kind]->pixels;
        *gGballPalWord = gBallTextures[gBallState.kind]->palette;
        *gCballTexWord = gBallTextures[gBallState.kind]->pixels;
        *gCballPalWord = gBallTextures[gBallState.kind]->palette;
        *gGblBtTexWord = gBallTextures[gBallState.kind]->pixels;
        *gGblBtPalWord = gBallTextures[gBallState.kind]->palette;
        gBall.col->spheres[0].radius = gBall.col->spheres[0].targetRadius = gActBeh[gBallState.kind].sphereRadius;
        gBall.beh = &gActBeh[gBallState.kind];
        if (gBall.beh->squashMax == 0.0f) {
            gBall.stats->squash.f = 0.0f;
        }
        for (i = 0; i < 4; i++) {
            gBallHitMarks[i].alpha = 100;
        }
        return;
    }
    if (gPlayerStats[5 + kind] != 0) {
        for (n = gCollectList.sentinel.prev; n != &gCollectList.sentinel; n = n->prev) {
            if (n->kind == kind && n->timer < 0) {
                n->timer = -11;
            }
        }
        gPlayerStats[5 + kind] = 0;
        switch (kind) {
        case POWERUP_DEATH:
            gPlayerStats[PSTAT_POTION] = POWERUP_NONE;
            gCheatsOn &= ~CHEAT_BIT(CHEAT_DEATH_SPELL);
            gPlayer.potionActor.model = NULL;
            actorUnlink(&gPlayer.potionActor);
            break;
        case POWERUP_FROG:
            gPlayerStats[PSTAT_POTION] = POWERUP_NONE;
            gCheatsOn &= ~CHEAT_BIT(CHEAT_FROG_SPELL);
            gPlayer.potionActor.model = NULL;
            actorUnlink(&gPlayer.potionActor);
            break;
        case POWERUP_STICKY:
            *gShinTexWords[0] = gGloveTex[0]->pixels;
            *gShinTexWords[1] = gGloveTex[0]->pixels;
            if (gShinPalWords[0] != NULL) {
                *gShinPalWords[0] = gGloveTex[0]->palette;
            }
            if (gShinPalWords[1] != NULL) {
                *gShinPalWords[1] = gGloveTex[0]->palette;
            }
            gPlayerActor.flags &= ~(ACTOR_FLAG_SPIN | ACTOR_FLAG_CAP_3D);
            gPlayer.unk4E4 = 0;
            gPlayerActor.targetRot.z = gPlayerActor.rot.z = 0.0f;
            colourPuffRing(&gPlayerActor.pos);
            break;
        case POWERUP_HERCULES:
            gPlayer.squashStep = 1;
            gPlayer.unk514 = 1;
            gPlayer.stateLock = 10;
            gPlayerActor.beh->mass = 10.0f;
            gPlayerActor.beh->accel = 5.0f;
            playerScaleSize(&gPlayerActor.col->spheres[0].targetRadius, 13.0f);
            gPlayerActor.col->spheres[0].radius = gPlayerActor.col->spheres[0].targetRadius;
            gPlayerActor.beh->moveSpeed = 7.0f;
            gPlayerActor.damping = 0.6f;
            gPlayerDamping = 0.6f;
            gCheatsOn &= ~CHEAT_BIT(CHEAT_HERCULES);
            colourPuffRing(&gPlayerActor.pos);
            break;
        case POWERUP_FAST:
            gPlayerActor.beh->moveSpeed = 7.0f;
            gCheatsOn &= ~CHEAT_BIT(CHEAT_SPEEDUP);
            gPlayerActor.beh->accel = 5.0f;
            gPlayer.fastActor.model = NULL;
            actorUnlink(&gPlayer.fastActor);
            colourPuffRing(&gPlayerActor.pos);
            break;
        case POWERUP_BLADES:
            if (gPlayer.deathTimer == 0) {
                if (gBall.owner == &gPlayerActor) {
                    playerSetState(PLAYER_STATE_BALL);
                } else {
                    playerToIdle();
                }
            }
            gPlayerActor.beh->accel = gPlayerActor.beh->accel / 0.2;
            gPlayer.bladesActor.model = NULL;
            actorUnlink(&gPlayer.bladesActor);
            gPlayerActor.flags |= ACTOR_FLAG_GRAVITY;
            gBall.flags |= ACTOR_FLAG_GRAVITY;
            gPlayerActor.col->spheres[0].flags |= HIT_CENTRED;
            col = gPlayerActor.col;
            col->spheres[0].pos.y = 0.0f;
            gPlayerActor.rot.x = gPlayerActor.targetRot.x = col->spheres[0].pos.y;
            eulerToQuat(&gPlayerActor.orient, &gPlayerActor.rot.x);
            pos = gPlayerActor.pos;
            pos.y += 10.0f;
            colourPuffRing(&pos);
            gPads[gPadPort].ignore[PAD_A] = 1;
            gPads[gPadPort].ignore[PAD_B] = 1;
            break;
        case POWERUP_BOWLING:
        case POWERUP_POWER:
        case POWERUP_BEARING:
        case POWERUP_BEACH:
        case POWERUP_SNOW:
        case POWERUP_CBALL:
            if (gBallState.extraSphereFrames == 0) {
                ballTextureMixKind(BALL_KIND_NORMAL);
                *gGballTexWord = gBallTextures[BALL_KIND_NORMAL]->pixels;
                *gGballPalWord = gBallTextures[BALL_KIND_NORMAL]->palette;
                *gCballTexWord = gBallTextures[BALL_KIND_CBALL]->pixels;
                *gCballPalWord = gBallTextures[BALL_KIND_CBALL]->palette;
                *gGblBtTexWord = gBallTextures[BALL_KIND_NORMAL]->pixels;
                *gGblBtPalWord = gBallTextures[BALL_KIND_NORMAL]->palette;
            }
            ballSetKind(BALL_KIND_NORMAL);
            gBall.flags &= ~gBall.beh->flags;
            gBall.beh = &gActBeh[0];
            gBall.flags |= gBall.beh->flags;
            gBall.col->spheres[0].targetRadius = 9.0f;
            gBall.damping = gBall.beh->damping;
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 100;
            }
            break;
        case POWERUP_BOOMER:
            gBallState.powerUpActor.model = NULL;
            gCheatsOn &= ~CHEAT_BIT(CHEAT_BOOMERANG_BALL);
            actorUnlink(&gBallState.powerUpActor);
            gBallState.boomerFrames = 0;
            gBall.flags |= ACTOR_FLAG_GRAVITY;
            break;
        case POWERUP_VANISH:
            gBallState.powerUpActor.model = NULL;
            gCheatsOn &= ~CHEAT_BIT(CHEAT_VANISH_BALL);
            actorUnlink(&gBallState.powerUpActor);
            if (gBall.radius <= 0.1 && gPlayer.deathTimer == 0) {
                powerUpEnd(POWERUP_POWER);
                powerUpEnd(POWERUP_BOWLING);
                powerUpEnd(POWERUP_BEACH);
                powerUpEnd(POWERUP_SNOW);
                powerUpEnd(POWERUP_CBALL);
                powerUpEnd(POWERUP_BEARING);
                gBall.col->spheres[0].targetRadius = 9.0f;
                gBall.vel = gVec3Zero;
                gBall.prevVel = gVec3Zero;
                if (gPlayerStats[5 + POWERUP_BLADES] != 0) {
                    gBall.owner = &gPlayerActor;
                    gPlayer.letGoFrames = 0;
                    gBallState.ownerTimer = 0;
                } else {
                    gBall.pos = gPlayerActor.pos;
                    gBall.prevPos = gPlayerActor.pos;
                    gBall.carryPos = gPlayerActor.pos;
                    playerSetState(PLAYER_STATE_BALL);
                }
            }
            break;
        }
    }
}

void powerUpEndAll(void) {
    s32 i;

    for (i = 0; i < 15; i++) {
        powerUpEnd(i);
    }
}

Collect *collectNew(s16 kind, Vec3f *pos, s16 respawn, s16 time) {
    Collect *n;
    void *plat;

    n = jalloc(sizeof(Collect), 1, "Collect");
    n->kind = kind;
    n->act.pos = *pos;
    n->respawn = respawn;
    n->time = time;
    objFind(&n->act.model, crcString(gPowerUpModels[n->kind]), NULL, 1);
    actorAllocParts(&n->act, ACTOR_PART_ANIM | ACTOR_PART_SHADOW);
    animPlay(&n->act, 0, 1, 0, 0.0f);
    n->size = 0.4f;
    n->act.scale.x = n->size;
    n->act.scale.y = n->size;
    n->act.scale.z = n->size;
    n->unkFC = 0x65;
    n->act.kind = ACTOR_KIND_COLLECT;
    n->act.orient = gQuatIdentity;
    n->radiusSq = 400.0f;
    n->active = 1;
    n->act.flags = 0x10104;
    n->act.shadow->groundDist = findFloor(&n->act.pos, &n->act.shadow->ground, &plat, 0);
    n->act.shadow->size = 10.0f;
    n->act.shadow->alphaTo = 0xFF;
    n->act.shadow->alphaStep = 0x1E;
    actorLink(&n->act);
    collectAdd(n);
    return n;
}

/* Extra life: lives up, the lives meter flashed, two jingles. Non-static
 * __inline: scoreAdd has the body in line, and the player calls this copy. */
__inline void gainLife(void) {
    gPlayerStats[PSTAT_LIVES]++;
    gHudMeters[3].value = 0x800;
    sfxPlay(SFX_EXTRA_LIFE, 100, 0x80, 0x80);
    sfxPlay(0x10D, 100, 0x80, 0x80);
}

void garibCollected(Vec3f *pos, s16 pitch, s16 sound) {
    sfxPlayAt(sound, pos, 100, pitch);
    if (++gPlayerStats[PSTAT_GARIBS] % 10 == 0 && gPlayerStats[PSTAT_HEALTH] < 3) {
        gPlayerStats[PSTAT_HEALTH]++;
        gHudMeters[2].value = 0x800;
    }
    if (gPlayerStats[PSTAT_GARIBS] % gDifficulties[gSaveSlots[gSaveSlotIndex].difficulty].garibsPerLife == 0) {
        gainLife();
    }
    gHudMeters[0].value = 0x800;
    if (gPlayerStats[PSTAT_GARIBS] == gGaribTotal) {
        scoreAdd(5000);
        sfxPlayAt(0x110, &gPlayerActor.pos, 100, 0x80);
        if (gPlayer.otherGlove == 0 && gGameState[0].level != LEVEL_CARNIVAL_BONUS
            && gPlayerActor.stats->state != PLAYER_STATE_ON_BALL && gPlayerActor.stats->state != 0x21
            && playerHoldsBall() == 0 && gPlayerActor.owner == NULL) {
            animPlay(&gPlayerActor, 0xD, 0, 0, 0.0f);
            gPlayerActor.targetRot.y = gCamEye.rot.y;
            gPlayerActor.stats->state = PLAYER_STATE_SCRIPTED;
            gPlayer.stateLock = 0x3F5;
            playerLockInput(0x14);
            gPlayerActor.vel.x *= 0.5;
            gPlayerActor.vel.y *= 0.5;
            gPlayerActor.vel.z *= 0.5;
        }
    }
}

/* Adds to the score and awards a life each time it crosses a multiple of the
 * difficulty's interval. */
void scoreAdd(s32 points) {
    s32 interval;
    s32 score;

    interval = gDifficulties[gSaveSlots[gSaveSlotIndex].difficulty].scorePerLife;
    score = gPlayerStats[PSTAT_SCORE] + points;
    if (score / interval > gPlayerStats[PSTAT_SCORE] / interval) {
        gainLife();
    }
    gPlayerStats[PSTAT_SCORE] = score;
}
