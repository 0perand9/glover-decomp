#ifndef CAMEO_H
#define CAMEO_H

/*
 * src/game/cameo.c (flow): cameos, the scripted sequences of a level ("Cameo"
 * records of "CameoInst" steps), and the starts of LEVEL_PRESENT and
 * LEVEL_FLYTHRU.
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

/* CameoInst.target: who a step acts on (cameoRunInst's cases). A value
 * n > 0 is enemy n - 1 (gNmes[target - 1]); -4..-7 are the set pieces of
 * CAMEO_OP_MOVE, one each, and stay numbers. */
enum CameoTarget {
    CAMEO_TARGET_CAMERA = -2,   /* the camera's target (MOVE, ATTACH: gCameoCamPos) */
    CAMEO_TARGET_SELF = -1,     /* the step's own position (CAMERA), or the eye (MOVE, TURN, ATTACH) */
    CAMEO_TARGET_PLAYER = 0     /* gPlayerActor */
};

/* One step of a cameo (the level file's "CameoInst"). */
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

/* A cameo (the level file's "Cameo"; landload.c has its own name for it).
 * It is armed while frame is non-zero and holds count steps. */
struct Seq {
    /* 0x00 */ struct Seq *next;
    /* 0x04 */ struct Seq *prev;    /* 8012ACC0 */
    /* 0x08 */ s32 frame;           /* 8012ACC0, 8011AB30, 8012C5E0 */
    /* 0x0C */ s32 count;           /* 8012ACC0, 8011C7F0 */
    /* 0x10 */ CameoInst *insts[1];   /* unk0C of them. 8012ACC0, 8011C7F0, 8019A990 */
};

/* The cameo list: a head and its count, one record (owner ruling
 * 2026-12-01: cameoLink's count is a member; notes/matching/cameo.md).
 * Nothing matched touches +0x14..+0x5F. */
struct CameoList {
    /* 0x00 */ Seq head;
    /* 0x14 */ u8  pad14[0x4C];
    /* 0x60 */ s32 count;           /* 8012ACC0, 80139D70 */
};

void cameoListInit(void);
void cameoLink(Seq *seq);
void cameoStart(s32 index);
void cameoUpdateAll(void);
s32 setPresent(MenuInput *input, State *state);
void presentUpdate(void);
void setFlythru(void);
void flythruUpdate(void);

/* The landscape's "CamColSph" records past the first two (landload.c
 * allocates them). Defined in cameo.c by position only. */
extern Hit *gCamColSphs;

extern Vec3f D_801EE8E4;

/* The .bss of src/game/cameo.c, whole and in order (include/README.md, the
 * .bss rule). The two camera spheres are "CamColSph" records 0 and 1. */
extern Vec3f *gCameoSavedCamFollow;
extern Vec3f *gCameoSavedCamFollowVel;
extern Hit gCamColSphEye;
extern Hit gCamColSphLook;
extern Vec3f gCameoCamPos;
extern CameoList gCameos;

#endif /* CAMEO_H */
