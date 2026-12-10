#ifndef ANIM_H
#define ANIM_H

/*
 * src/game/anim.c (render): animReset/animPlay/animStep/animAtFrame;
 * "Act_Anim"
 */

#include "types.h"

/* Actor.anim, "Act_Anim".
 * unk48 was an s32 in draw.c, which only tests it against zero, and
 * is a pointer because playerStateUpdate indexes it (`unk48[8].unk00`). */
struct ActAnim {
    /* 0x00 */ s16 lastSeg;           /* named by 80197360, NO INSTRUCTION FOUND: its matched code reaches
                                     * seg, unk04 and loop, not this */
    /* 0x02 */ s16 seg;           /* 80165340, 80191120, 80197360 */
    /* 0x04 */ s32 ended;           /* 80165340, 80197360 */
    /* 0x08 */ s32 loop;           /* 80165340, 80191120, 80197360 */
    /* 0x0C */ f32 speed;           /* 80165340, 80197360 */
    /* 0x10 */ s16 qSeg[5];        /* the queue, five entries: segments (80133900 writes all five
                                     * out, `sh` at 0x80133954..0x80133974, and shifts them down in
                                     * animStep; 80165340 reads [0]), */
    /* 0x1A */ u8  pad1A[0x2];
    /* 0x1C */ s32 qLoop[5];        /* their loop flags (80133900: sw at 0x80133B70), */
    /* 0x30 */ f32 qSpeed[5];        /* and speeds (80133900: swc1 at 0x80133B78, and the -1.0f
                                     * stored to [4] at 0x80133DA0; 80165340: playerLetGoRide stores
                                     * a segment's unk04 to [0], `swc1 $f0,0x30($a0)` at
                                     * 0x801765B0) */
    /* 0x44 */ s16 qLen;           /* entries queued. 8019A990: `lh $v0,0x44($v0)` at 0x801A22D8
                                     * (nmeUpdateBabySpk) */
    /* 0x46 */ u8  pad46[0x2];
    /* 0x48 */ struct AnimSeg *segs; /* 801425D0, 80165340, 80197360 (its `AnimClip`) */
    /* 0x4C */ f32 frame;           /* 801425D0, 80165340, 80191120, 80197360 */
}; /* 0x50 */

/* One segment of the table an ActAnim plays from (ActAnim.unk48): 12 bytes,
 * the stride every indexed access uses. Five files had it, all of this
 * layout (player.c as `Seg`); none reaches +0x08. */
struct AnimSeg {
    /* 0x00 */ s16 first;            /* first frame */
    /* 0x02 */ s16 last;            /* last frame */
    /* 0x04 */ f32 speed;            /* default speed. A float: nmeUpdateSamtex doubles entry
                                      * [unk02]'s into ActAnim.unk0C; nmeUpdateSwish reads entry
                                      * 15's (lwc1 0xB8 off the table) */
    /* 0x08 */ u8  pad08[4];
}; /* 0x0C */

void animReset(Actor *actor);
/* An actor: unkDC is loaded off it (lw 0xDC, 0x801339B4). loop and queue are u8: the body masks both (andi 0xFF at 0x801339CC and 0x80133A2C). speed is f32: lwc1 0x38($sp) at 0x801339B8. Eight files declared it, six with s32 for the two bytes and one with s32 for the float; every caller is byte-identical with this. */
void animPlay(Actor *actor, s32 seg, u8 loop, u8 queue, f32 speed);
void animSetSpeed(Actor *actor, f32 speed);
/* An actor (lw 0xDC off it at 0x80133B9C). Two files declared the parameter as the 0x300-byte record that opens with one. */
void animClearQueue(Actor *actor);
void animStep(Actor *actor);
s32 animAtFrame(Actor *actor, f32 frame);

#endif /* ANIM_H */
