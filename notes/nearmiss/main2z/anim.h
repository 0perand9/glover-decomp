/* Shared by the six main2z candidates: the animation state func_80142700
 * hangs off an actor at +0xDC ("Act_Anim", 0x50 bytes; ActAnim in
 * include/structs.h, which names fewer members) and one segment of the
 * table it plays from. */
#include "common.h"

typedef struct AnimSeg {
    /* 0x00 */ s16 unk00;       /* first frame */
    /* 0x02 */ s16 unk02;       /* last frame */
    /* 0x04 */ f32 unk04;       /* default speed */
    /* 0x08 */ u8  pad08[4];
} AnimSeg; /* 0xC */

typedef struct ActAnim {
    /* 0x00 */ s16 unk00;       /* highest segment number */
    /* 0x02 */ s16 unk02;       /* the segment playing, -1 for none */
    /* 0x04 */ s32 unk04;       /* set when the segment has run out */
    /* 0x08 */ s32 unk08;       /* loop */
    /* 0x0C */ f32 unk0C;       /* speed, frames a tick; negative plays backwards */
    /* 0x10 */ s16 unk10[5];    /* the queue: segments, */
    /* 0x1C */ s32 unk1C[5];    /* their loop flags */
    /* 0x30 */ f32 unk30[5];    /* and speeds */
    /* 0x44 */ s16 unk44;       /* entries queued */
    /* 0x48 */ AnimSeg *unk48;
    /* 0x4C */ f32 unk4C;       /* the current frame */
} ActAnim; /* 0x50 */

typedef struct ActSkel {
    /* 0x00 */ u8 pad00[0x18];
    /* 0x18 */ ActAnim *unk18;  /* the model's own animation record */
} ActSkel;

typedef struct Actor {
    /* 0x00 */ u8 pad00[0xC8];
    /* 0xC8 */ ActSkel *unkC8;
    /* 0xCC */ u8 padCC[0x10];
    /* 0xDC */ ActAnim *unkDC;
} Actor;
