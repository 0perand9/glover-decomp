#ifndef WATER_H
#define WATER_H

/*
 * src/game/water.c (render): bodies of water ("Water"), the actors in them
 * and the underwater look.
 */

#include "types.h"
#include "maths.h"

/* What waterActorUpdate stores in an actor's ActStats.unk09. */
enum WaterState {
    WATER_OUT,      /* 0: cleared every frame by waterUpdate */
    WATER_ABOVE,    /* 1: in the box, above the surface */
    WATER_AFLOAT,   /* 2: at the surface */
    WATER_UNDER,    /* 3: more than half its radius under */
    WATER_FLAGGED   /* 4: an actor with flag 0x200000 */
};

/* A body of water: a box with a level surface inside it. One definition
 * for levelcode.c, puzzle.c, bullet.c and water.c. */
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

/* The registry of bodies of water (gWaters): a sentinel and the count. */
struct ListJ {
    /* 0x00 */ Water sentinel;
    /* 0x3C */ s32 count;
};

void waterListInit(void);
void waterAdd(Water *w);
void waterActorUpdate(Water *w, Actor *a, s32 addCurrent);
void waterSplash(f32 y, Actor *a, Vec3f *dir, s16 flag);
void meshAnimateAll(void);
void waterUpdate(void);
void waterRipples(f32 x, f32 y, f32 z, f32 size, s32 count, Vec3f *dir, Texture *tex, s16 flags);
Water *waterFind(s32 id);
s32 waterTestActor(Actor *a, Water *w, s32 wake);
void waterWake(Vec3f *pos, Vec3f *vel, void *plat, f32 y, f32 speed, Quat *q);

extern ListJ gWaters;

#endif /* WATER_H */
