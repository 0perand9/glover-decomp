/*
 * spike.c: spikes, platforms that hurt. A Spike ("spike", made by the level
 * script's LAND_OP_SPIKE) names its platform; spikesUpdate hurts Glover,
 * bursts the ball and kills enemies that come within reach of one.
 *
 * Records: Spike, SpikeList (include/spike.h).
 * Entry points: spikeListInit, spikeAdd (the loader), spikesUpdate (each frame).
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "draw.h"
#include "game.h"
#include "landload.h"
#include "light.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "records.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "spike.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* The spikes (include/spike.h). */
SpikeList gSpikeList;

f32 sqrtf(f32 x);

/* The "$Revision:" pair every game object puts at the head of its .rodata
 * run (rcsid run 39); it has to stay ahead of anything here that emits
 * rodata. The floating constants are plain literals, pooled per function. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The reach spikesUpdate adds to an actor's radius; game.c reads it too. */
s32 gSpikeReach = 20;

void spikesUpdate(void) {
    Spike *n;
    Actor *a;
    Vec3f pos;

    for (n = gSpikeList.sentinel.prev; n != &gSpikeList.sentinel; n = n->prev) {
        pos = n->plat->act.pos;
        for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
            if (a == &gPlayerActor) {
                if (VEC_LEN_XZ(&gPlayerActor.vel) > 1.6
                    || gPlayerActor.col->onGround == 0) {
                    if (vec3Dist(&a->pos, &pos) < gPlayerActor.col->spheres[0].radius + 1.0 + gSpikeReach) {
                        playerDamage(0, 1);
                    }
                }
            } else if (a == &gBall) {
                if (gBallState.state != BALL_STATE_DESTROYED) {
                    if (vec3Dist(&a->pos, &pos) < gBall.radius + 1.0 + gSpikeReach) {
                        ballDestroy();
                    }
                }
            } else if (a->kind == NME_BUGLE) {
                if (vec3Dist(&a->pos, &pos) < a->col->spheres[0].radius + 4.0 + gSpikeReach) {
                    nmeKill(&gNmes[a->stats->enemyIndex]);
                }
            }
        }
    }
}

void spikeListInit(void) {
    gSpikeList.count = 0;
    gSpikeList.sentinel.next = &gSpikeList.sentinel;
    gSpikeList.sentinel.prev = &gSpikeList.sentinel;
}

/* Appends at the tail. sentinel.prev is the tail and sentinel.next the head,
 * so (Spike *)&sentinel is itself a usable node and the list is never
 * null-checked. */
void spikeAdd(Spike *n) {
    if (n->prev == NULL) {
        gSpikeList.count++;
        n->next = &gSpikeList.sentinel;
        n->prev = gSpikeList.sentinel.prev;
        gSpikeList.sentinel.prev->next = n;
        gSpikeList.sentinel.prev = n;
    }
}
