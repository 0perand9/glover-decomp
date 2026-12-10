#ifndef WATER_H
#define WATER_H

/*
 * src/game/water.c (render): waterAdd/waterUpdate/waterSplash ("Water"),
 * underwaterUpdate
 */

#include "types.h"
#include "maths.h"

/* Water: one definition for 4 files (8012C5E0, 8018E660, 801A8E30, 801B4010). The text is src/game/water.c's. */
struct Water {
    /* 0x00 */ struct Water *prev;
    /* 0x04 */ struct Water *next;
    /* 0x08 */ Actor *actor;    /* moved with the surface (waterUpdate) */
    /* 0x0C */ Box box;         /* waterTestActor hands it to boxContainsRaised */
    /* 0x24 */ Vec3f current;     /* its current, added to what floats in it */
    /* 0x30 */ f32 level;       /* the height of the surface inside the box */
    /* 0x34 */ f32 levelTo;       /* the height it is moving to */
    /* 0x38 */ s16 id;
    /* 0x3A */ s16 unk3A;
};

/* ListJ: one definition for 2 files (801A8E30, 801B4010). The text is src/game/water.c's. */
struct ListJ {
    /* 0x00 */ Water sentinel;
    /* 0x3C */ s32 count;
};

void waterListInit(void);
void meshAnimateAll(void);
void waterUpdate(void);
void waterWake(Vec3f *pos, Vec3f *vel, void *arg2, f32 y, f32 speed, Quat *q);

extern ListJ gWaters;

/* The pool of particles pclSpawn hands out; the count is declared by
 * platform.c and water.c, whose loops stop at 120. Four files. */
extern s32 gUnderwaterPhase;

#endif /* WATER_H */
