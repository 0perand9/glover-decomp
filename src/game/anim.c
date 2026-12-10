/*
 * The actor animation player. An animated actor has an ActAnim
 * ("Act_Anim", Actor.anim, include/anim.h): the segment playing, its speed
 * and frame, and a five-entry queue of segments to play next, over the
 * model's segment table (AnimSeg: first frame, last frame, default speed).
 *
 * Entry points: animReset (from actorAllocParts), animPlay / animSetSpeed /
 * animClearQueue (the actors' behaviour code), animStep (actorDraw, once per
 * drawn frame), animAtFrame.
 *
 * Whether these six functions are one object is not proved:
 * notes/matching/anim.md.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "draw.h"
#include "landload.h"
#include "maths.h"
#include "objbank.h"
#include "platform.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* rodata run 16 opens with this pair */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Reset an actor's animation state from its model's. */
void animReset(Actor *actor) {
    *actor->anim = *actor->model->anim;
    actor->anim->seg = ANIM_NO_SEG;
    actor->anim->qSeg[0] = ANIM_NO_SEG;
    actor->anim->qSeg[1] = ANIM_NO_SEG;
    actor->anim->qSeg[2] = ANIM_NO_SEG;
    actor->anim->qSeg[3] = ANIM_NO_SEG;
    actor->anim->qSeg[4] = ANIM_NO_SEG;
    actor->anim->loop = 0;
    actor->anim->qLen = 0;
    actor->anim->frame = 0.0f;
    actor->anim->ended = 0;
}

/* Play segment `seg` now, or queue it behind what is playing; speed 0 means
 * the segment's own. */
void animPlay(Actor *actor, s32 seg, u8 loop, u8 queue, f32 speed) {
    ActAnim *anim = actor->anim;
    AnimSeg *entry;
    f32 rate;

    if (anim == NULL || anim->segs == NULL) {
        return;
    }
    if (anim->seg == seg && queue == 0 && anim->ended == 0) {
        if ((speed == 0.0f && anim->speed == anim->segs[seg].speed) || speed == anim->speed) {
            anim->loop = loop;
            return;
        }
    }
    if (seg > anim->lastSeg) {
        seg = 0;
    }
    if (speed == 0.0f) {
        rate = actor->anim->segs[seg].speed;
    } else {
        rate = speed;
    }
    if (queue == 0) {
        anim->seg = seg;
        anim->loop = loop;
        anim->speed = rate;
        anim->ended = 0;
        entry = &anim->segs[anim->seg];
        anim->frame = entry->first;
        animClearQueue(actor);
        if (rate < 0.0f) {
            anim->frame = entry->last;
        }
    } else if (anim->seg == ANIM_NO_SEG) {
        anim->seg = seg;
        anim->loop = loop;
        anim->speed = rate;
    } else if (anim->qLen != ANIM_QUEUE_LEN) {
        anim->qSeg[anim->qLen] = seg;
        anim->qLoop[anim->qLen] = loop;
        anim->qSpeed[anim->qLen] = rate;
        anim->qLen++;
    }
}

/* Set the playing speed. */
void animSetSpeed(Actor *actor, f32 speed) {
    actor->anim->speed = speed;
}

/* Empty the queue. */
void animClearQueue(Actor *actor) {
    s32 i;

    actor->anim->qLen = 0;
    for (i = 0; i < ANIM_QUEUE_LEN; i++) {
        actor->anim->qSeg[i] = ANIM_NO_SEG;
    }
}

/* Advance one tick: clamp or wrap, and take the next queued segment.
 * The clamp is two macros: notes/matching/anim.md. */
void animStep(Actor *actor) {
    ActAnim *anim = actor->anim;
    AnimSeg *entry;
    s32 i;

    if (anim == NULL || anim->segs == NULL) {
        return;
    }
    entry = &anim->segs[anim->seg];
    if (anim->seg < 0) {
        return;
    }
    anim->ended = 0;
    anim->frame += anim->speed;
    if ((anim->frame > entry->last || anim->frame < entry->first) && anim->loop == 0) {
        anim->frame = MIN(MAX(anim->frame, entry->first), entry->last);
        anim->ended = anim->seg + 1;
        if (anim->qSeg[0] != ANIM_NO_SEG) {
            anim->seg = anim->qSeg[0];
            anim->loop = anim->qLoop[0];
            anim->speed = anim->qSpeed[0];
            if (anim->speed < 0.0f) {
                anim->frame = anim->segs[anim->seg].last;
            } else {
                anim->frame = anim->segs[anim->seg].first;
            }
            for (i = 0; i < ANIM_QUEUE_LEN - 1; i++) {
                anim->qSeg[i] = anim->qSeg[i + 1];
                anim->qLoop[i] = anim->qLoop[i + 1];
                anim->qSpeed[i] = anim->qSpeed[i + 1];
            }
            anim->qSeg[ANIM_QUEUE_LEN - 1] = ANIM_NO_SEG;
            anim->qLoop[ANIM_QUEUE_LEN - 1] = -1;
            anim->qSpeed[ANIM_QUEUE_LEN - 1] = -1.0f;
            if (anim->qLen > 0) {
                anim->qLen--;
            }
        }
    } else if (anim->frame > entry->last) {
        anim->frame = entry->first;
    } else if (anim->frame < entry->first) {
        anim->frame = entry->last;
    }
}

/* Is the current frame in [frame, frame + speed)? */
s32 animAtFrame(Actor *actor, f32 frame) {
    if (actor->anim->frame >= frame && actor->anim->frame < actor->anim->speed + frame) {
        return 1;
    }
    return 0;
}
