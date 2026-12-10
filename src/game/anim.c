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

/* vram [0x80133900, 0x80133E60), 1376 bytes, six functions, -O2: the actor
 * animation player. Everything here works on Actor.unkDC ("Act_Anim",
 * ActAnim in include/structs.h): reset / play or queue a segment / set the
 * speed / empty the queue / advance one tick / query the frame. It was
 * asm/main2z.s, the last of the old main2z blob.
 *
 * THAT THESE SIX ARE ONE OBJECT IS NOT PROVED. It is one of three readings
 * and it is staged, not established; glover.yaml has the three side by side
 * at this segment. In short:
 *
 *  - the head, 0x80133900, is proved (FILL: "D.dll/  " at 0x801338F8);
 *  - the end, 0x80133E60, is proved (optimisation level: run 17's object
 *    above is -O0, nine `addu $fp,$sp,$zero`, and there is none here);
 *  - rodata run 16 (the pair at 0x80105910 and ONE literal, the -1.0f that
 *    animStep loads at 0x80133D9C) belongs to the object animStep
 *    is in;
 *  - rodata run 15, directly below it, is 0x3940 bytes of message strings
 *    that no instruction references. If the file those strings come from
 *    has code, that code is the first two or the first four functions here
 *    and there is a seam at 0x80133B90 or at 0x80133BD0 (both FLUSH, nothing
 *    separates them). If it has none, there is no seam and all six are run
 *    16's object. This file is that third reading.
 *
 * The C is the same under all three: no function here touches a global, the
 * one call inside the range (animPlay -> animClearQueue) compiles the
 * same with the callee in this file or another, and every FP constant below
 * animStep is 0.0f, so nothing in the code depends on where the seam
 * is. Splitting this file at either candidate later moves functions and
 * changes no byte.
 *
 * RODATA: run 16, ROM 0x6910..0x6938, owned: the pair below and the -1.0f,
 * which the assembler pools from `anim->unk30[4] = -1.0f`. The eight bytes
 * behind it (00000000 06000102) are fill up to run 17's pair and belong to
 * no object.
 */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Actor.unkC8 as this file reaches into it. */
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Reset an actor's animation state from its model's. One struct assignment
 * (the 0x50-byte word loop) and then ten stores, each through a fresh
 * actor->unkDC; the five queue slots are written out, not looped
 * (animClearQueue is the loop). */
void animReset(Actor *actor) {
    *actor->anim = *actor->model->anim;
    actor->anim->seg = -1;
    actor->anim->qSeg[0] = -1;
    actor->anim->qSeg[1] = -1;
    actor->anim->qSeg[2] = -1;
    actor->anim->qSeg[3] = -1;
    actor->anim->qSeg[4] = -1;
    actor->anim->loop = 0;
    actor->anim->qLen = 0;
    actor->anim->frame = 0.0f;
    actor->anim->ended = 0;
}

/* Play segment `seg` now, or queue it behind what is playing; speed 0 means
 * the segment's own.
 * `if (seg > anim->unk00) seg = 0;` is the ROM's `seg &= -(count >= seg)`;
 * the two early tests are one `&&` chain (the ROM's `and` of two set-flags)
 * followed by a nested `if`. */
void animPlay(Actor *actor, s32 seg, u8 loop, u8 queue, f32 speed) {
    ActAnim *anim = actor->anim;
    AnimSeg *s;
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
        s = &anim->segs[anim->seg];
        anim->frame = s->first;
        animClearQueue(actor);
        if (rate < 0.0f) {
            anim->frame = s->last;
        }
    } else if (anim->seg == -1) {
        anim->seg = seg;
        anim->loop = loop;
        anim->speed = rate;
    } else if (anim->qLen != 5) {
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
    for (i = 0; i < 5; i++) {
        actor->anim->qSeg[i] = -1;
    }
}

/* Advance one tick: clamp or wrap, and take the next queued segment.
 * The clamp is MIN(MAX(frame, first), last) as macros: the ROM has the
 * comparison distributed over both arms (first < frame ? frame < last :
 * first < last) and then the inner MAX evaluated again. */
void animStep(Actor *actor) {
    ActAnim *anim = actor->anim;
    AnimSeg *s;
    s32 i;

    if (anim == NULL || anim->segs == NULL) {
        return;
    }
    s = &anim->segs[anim->seg];
    if (anim->seg < 0) {
        return;
    }
    anim->ended = 0;
    anim->frame += anim->speed;
    if ((anim->frame > s->last || anim->frame < s->first) && anim->loop == 0) {
        anim->frame = MIN(MAX(anim->frame, s->first), s->last);
        anim->ended = anim->seg + 1;
        if (anim->qSeg[0] != -1) {
            anim->seg = anim->qSeg[0];
            anim->loop = anim->qLoop[0];
            anim->speed = anim->qSpeed[0];
            if (anim->speed < 0.0f) {
                anim->frame = anim->segs[anim->seg].last;
            } else {
                anim->frame = anim->segs[anim->seg].first;
            }
            for (i = 0; i < 4; i++) {
                anim->qSeg[i] = anim->qSeg[i + 1];
                anim->qLoop[i] = anim->qLoop[i + 1];
                anim->qSpeed[i] = anim->qSpeed[i + 1];
            }
            anim->qSeg[4] = -1;
            anim->qLoop[4] = -1;
            anim->qSpeed[4] = -1.0f;
            if (anim->qLen > 0) {
                anim->qLen--;
            }
        }
    } else if (anim->frame > s->last) {
        anim->frame = s->first;
    } else if (anim->frame < s->first) {
        anim->frame = s->last;
    }
}

/* Is the current frame in [frame, frame + speed)? The sum is `speed + frame`
 * in that operand order (add.s $f0,$f0,$f2). */
s32 animAtFrame(Actor *actor, f32 frame) {
    if (actor->anim->frame >= frame && actor->anim->frame < actor->anim->speed + frame) {
        return 1;
    }
    return 0;
}
