#ifndef ANIM_H
#define ANIM_H

/*
 * src/game/anim.c (render): the actor animation player, "Act_Anim".
 * Where each member was found: notes/matching/anim.md.
 */

#include "types.h"

#define ANIM_QUEUE_LEN 5 /* segments an ActAnim can queue */
#define ANIM_NO_SEG    (-1)/* ActAnim.seg / qSeg: nothing playing or queued */

/* Actor.anim, "Act_Anim": the segment playing and the queue behind it. */
struct ActAnim {
    /* 0x00 */ s16 lastSeg;                   /* highest valid segment */
    /* 0x02 */ s16 seg;                       /* playing, or ANIM_NO_SEG */
    /* 0x04 */ s32 ended;                     /* segment + 1 of the one that ended this tick, else 0 */
    /* 0x08 */ s32 loop;
    /* 0x0C */ f32 speed;                     /* frames per tick; negative plays backwards */
    /* 0x10 */ s16 qSeg[ANIM_QUEUE_LEN];      /* the queue: segments, */
    /* 0x1A */ u8  pad1A[0x2];
    /* 0x1C */ s32 qLoop[ANIM_QUEUE_LEN];     /* their loop flags */
    /* 0x30 */ f32 qSpeed[ANIM_QUEUE_LEN];    /* and speeds */
    /* 0x44 */ s16 qLen;                      /* entries queued */
    /* 0x46 */ u8  pad46[0x2];
    /* 0x48 */ struct AnimSeg *segs;          /* the model's segment table */
    /* 0x4C */ f32 frame;
}; /* 0x50 */

/* One segment of the table an ActAnim plays from (ActAnim.segs). */
struct AnimSeg {
    /* 0x00 */ s16 first;            /* first frame */
    /* 0x02 */ s16 last;             /* last frame */
    /* 0x04 */ f32 speed;            /* default speed */
    /* 0x08 */ u8  pad08[4];
}; /* 0x0C */

void animReset(Actor *actor);
void animPlay(Actor *actor, s32 seg, u8 loop, u8 queue, f32 speed);
void animSetSpeed(Actor *actor, f32 speed);
void animClearQueue(Actor *actor);
void animStep(Actor *actor);
s32 animAtFrame(Actor *actor, f32 frame);

#endif /* ANIM_H */
