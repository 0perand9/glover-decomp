#include "common.h"
#include "structs.h"
#include "functions.h"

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
 *    func_80133BD0 loads at 0x80133D9C) belongs to the object func_80133BD0
 *    is in;
 *  - rodata run 15, directly below it, is 0x3940 bytes of message strings
 *    that no instruction references. If the file those strings come from
 *    has code, that code is the first two or the first four functions here
 *    and there is a seam at 0x80133B90 or at 0x80133BD0 (both FLUSH, nothing
 *    separates them). If it has none, there is no seam and all six are run
 *    16's object. This file is that third reading.
 *
 * The C is the same under all three: no function here touches a global, the
 * one call inside the range (func_80133998 -> func_80133B9C) compiles the
 * same with the callee in this file or another, and every FP constant below
 * func_80133BD0 is 0.0f, so nothing in the code depends on where the seam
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

/* One segment of the table an ActAnim plays from (ActAnim.unk48). */
struct AnimSeg {
    /* 0x00 */ s16 unk00;       /* first frame */
    /* 0x02 */ s16 unk02;       /* last frame */
    /* 0x04 */ f32 unk04;       /* default speed */
    /* 0x08 */ u8  pad08[4];
}; /* 0xC */
typedef struct AnimSeg AnimSeg;

/* Actor.unkC8 as this file reaches into it. */
struct ActSkel {
    /* 0x00 */ u8 pad00[0x18];
    /* 0x18 */ ActAnim *unk18;  /* the model's own animation record */
};

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Reset an actor's animation state from its model's. One struct assignment
 * (the 0x50-byte word loop) and then ten stores, each through a fresh
 * actor->unkDC; the five queue slots are written out, not looped
 * (func_80133B9C is the loop). */
void func_80133900(Actor *actor) {
    *actor->unkDC = *actor->unkC8->unk18;
    actor->unkDC->unk02 = -1;
    actor->unkDC->unk10[0] = -1;
    actor->unkDC->unk10[1] = -1;
    actor->unkDC->unk10[2] = -1;
    actor->unkDC->unk10[3] = -1;
    actor->unkDC->unk10[4] = -1;
    actor->unkDC->unk08 = 0;
    actor->unkDC->unk44 = 0;
    actor->unkDC->unk4C = 0.0f;
    actor->unkDC->unk04 = 0;
}

/* Play segment `seg` now, or queue it behind what is playing; speed 0 means
 * the segment's own.
 * `if (seg > anim->unk00) seg = 0;` is the ROM's `seg &= -(count >= seg)`;
 * the two early tests are one `&&` chain (the ROM's `and` of two set-flags)
 * followed by a nested `if`. */
void func_80133998(Actor *actor, s32 seg, u8 loop, u8 queue, f32 speed) {
    ActAnim *anim = actor->unkDC;
    AnimSeg *s;
    f32 rate;

    if (anim == NULL || anim->unk48 == NULL) {
        return;
    }
    if (anim->unk02 == seg && queue == 0 && anim->unk04 == 0) {
        if ((speed == 0.0f && anim->unk0C == anim->unk48[seg].unk04) || speed == anim->unk0C) {
            anim->unk08 = loop;
            return;
        }
    }
    if (seg > anim->unk00) {
        seg = 0;
    }
    if (speed == 0.0f) {
        rate = actor->unkDC->unk48[seg].unk04;
    } else {
        rate = speed;
    }
    if (queue == 0) {
        anim->unk02 = seg;
        anim->unk08 = loop;
        anim->unk0C = rate;
        anim->unk04 = 0;
        s = &anim->unk48[anim->unk02];
        anim->unk4C = s->unk00;
        func_80133B9C(actor);
        if (rate < 0.0f) {
            anim->unk4C = s->unk02;
        }
    } else if (anim->unk02 == -1) {
        anim->unk02 = seg;
        anim->unk08 = loop;
        anim->unk0C = rate;
    } else if (anim->unk44 != 5) {
        anim->unk10[anim->unk44] = seg;
        anim->unk1C[anim->unk44] = loop;
        anim->unk30[anim->unk44] = rate;
        anim->unk44++;
    }
}

/* Set the playing speed. */
void func_80133B90(Actor *actor, f32 speed) {
    actor->unkDC->unk0C = speed;
}

/* Empty the queue. */
void func_80133B9C(Actor *actor) {
    s32 i;

    actor->unkDC->unk44 = 0;
    for (i = 0; i < 5; i++) {
        actor->unkDC->unk10[i] = -1;
    }
}

/* Advance one tick: clamp or wrap, and take the next queued segment.
 * The clamp is MIN(MAX(frame, first), last) as macros: the ROM has the
 * comparison distributed over both arms (first < frame ? frame < last :
 * first < last) and then the inner MAX evaluated again. */
void func_80133BD0(Actor *actor) {
    ActAnim *anim = actor->unkDC;
    AnimSeg *s;
    s32 i;

    if (anim == NULL || anim->unk48 == NULL) {
        return;
    }
    s = &anim->unk48[anim->unk02];
    if (anim->unk02 < 0) {
        return;
    }
    anim->unk04 = 0;
    anim->unk4C += anim->unk0C;
    if ((anim->unk4C > s->unk02 || anim->unk4C < s->unk00) && anim->unk08 == 0) {
        anim->unk4C = MIN(MAX(anim->unk4C, s->unk00), s->unk02);
        anim->unk04 = anim->unk02 + 1;
        if (anim->unk10[0] != -1) {
            anim->unk02 = anim->unk10[0];
            anim->unk08 = anim->unk1C[0];
            anim->unk0C = anim->unk30[0];
            if (anim->unk0C < 0.0f) {
                anim->unk4C = anim->unk48[anim->unk02].unk02;
            } else {
                anim->unk4C = anim->unk48[anim->unk02].unk00;
            }
            for (i = 0; i < 4; i++) {
                anim->unk10[i] = anim->unk10[i + 1];
                anim->unk1C[i] = anim->unk1C[i + 1];
                anim->unk30[i] = anim->unk30[i + 1];
            }
            anim->unk10[4] = -1;
            anim->unk1C[4] = -1;
            anim->unk30[4] = -1.0f;
            if (anim->unk44 > 0) {
                anim->unk44--;
            }
        }
    } else if (anim->unk4C > s->unk02) {
        anim->unk4C = s->unk00;
    } else if (anim->unk4C < s->unk00) {
        anim->unk4C = s->unk02;
    }
}

/* Is the current frame in [frame, frame + speed)? The sum is `speed + frame`
 * in that operand order (add.s $f0,$f0,$f2). */
s32 func_80133E24(Actor *actor, f32 frame) {
    if (actor->unkDC->unk4C >= frame && actor->unkDC->unk4C < actor->unkDC->unk0C + frame) {
        return 1;
    }
    return 0;
}
