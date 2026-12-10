#ifndef CAMEO_H
#define CAMEO_H

/*
 * src/game/cameo.c (flow): cameoStart/cameoUpdate/cameoRunInst, setPresent
 * ("setpresent"), setFlythru ("setflythru"); "Cameo", "CameoInst"
 */

#include "types.h"
#include "draw.h"
#include "maths.h"

/* CameoInst.op: what cameoRunInst does with a step. */
enum CameoOp {
    CAMEO_OP_ANIMATE,       /* play an animation on an actor */
    CAMEO_OP_CAMERA,        /* point the camera at an actor or the step's position */
    CAMEO_OP_MOVE,          /* move something towards the step's position */
    CAMEO_OP_TURN,          /* turn an actor, or push the eye along its heading */
    CAMEO_OP_ATTACH,        /* put something at an actor's collision sphere */
    CAMEO_OP_FLAG_ENEMY,    /* set an enemy's flag 0x100 for the step's duration */
    CAMEO_OP_LIGHTNING      /* the weather's flash count, and a sound */
};

/* The list at 0x801F9628 and its count. Compared field by field: cameo.c
 * (Seq/CameoInst, which links, arms and runs it), game.c and
 * nmetype.c (NodeK: frees it; reads the first node's steps) and
 * levplat.c / levelcode.c (`Cut *`: the first node's unk08).
 * A node is armed through unk08 and holds unk0C steps from +0x10.
 *
 * ONE RECORD, HEAD AND COUNT (owner ruling 2026-12-01). The count is the word
 * 0x60 behind the head in .bss, the shape of game.c's LinkJ. The ROM
 * shows it is a member: cameoLink keeps the count's lw/addiu/sw behind
 * the `seq->next->prev = seq` store, which sched1 moves above it for a
 * fixed-address scalar (12/19) and not for a member of the object the node
 * store may alias (19/19). Nothing matched touches +0x14..+0x5F. */
struct CameoInst {
    /* 0x00 */ s16 op;
    /* 0x02 */ s16 frame;       /* 8012ACC0, 8019A990 */
    /* 0x04 */ s16 length;       /* 8012ACC0 */
    /* 0x06 */ s16 trigger;       /* 8012ACC0 */
    /* 0x08 */ s16 done;       /* 8012ACC0, 8019A990 */
    /* 0x0A */ s16 target;       /* 8012ACC0 (cameoRunInst): who the step acts on. lh at 0x8012B0D0 */
    /* 0x0C */ union {          /* the step's operand, by opcode (cameoRunInst): */
                   struct {
                       s16 unk00;   /* lh at 0x8012B124, 0x8012B9F4 */
                       s16 unk02;   /* lh at 0x8012B098, 0x8012BB28 */
                   } s;
                   f32   f;     /* lwc1 at 0x8012B2C0, 0x8012B368 */
                   Vec3f v;     /* copied whole at 0x8012B8B4; its address taken at 0x8012B18C */
               } arg;
    /* 0x18 */ f32 speed;       /* lwc1 at 0x8012B12C, 0x8012B830 */
};

struct Seq {
    /* 0x00 */ struct Seq *next;
    /* 0x04 */ struct Seq *prev;    /* 8012ACC0 */
    /* 0x08 */ s32 frame;           /* 8012ACC0, 8011AB30, 8012C5E0 */
    /* 0x0C */ s32 count;           /* 8012ACC0, 8011C7F0 */
    /* 0x10 */ CameoInst *insts[1];   /* unk0C of them. 8012ACC0, 8011C7F0, 8019A990 */
};

struct CameoList {
    /* 0x00 */ Seq head;
    /* 0x14 */ u8  pad14[0x4C];
    /* 0x60 */ s32 count;           /* 8012ACC0, 80139D70 */
};

extern Hit *D_801E76B0;

extern Vec3f D_801EE8E4;

/* THE .bss OF src/game/cameo.c, WHOLE AND IN ORDER (the rule at the top
 * of this file): gCameoSavedCamFollow to gCameos. The last is the sequence list and
 * its count, see CameoList (levplat.c, game.c, cameo.c,
 * levelcode.c, main.c, nmetype.c). */
extern Vec3f *gCameoSavedCamFollow;
extern Vec3f *gCameoSavedCamFollowVel;
extern Hit D_801F95C8;
extern Hit D_801F95F0;
extern Vec3f gCameoCamPos;
extern CameoList gCameos;

#endif /* CAMEO_H */
