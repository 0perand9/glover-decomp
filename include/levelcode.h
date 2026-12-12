#ifndef LEVELCODE_H
#define LEVELCODE_H

/*
 * src/game/levelcode.c (flow): levelCodeUpdate, each level's own frame code
 * (the bosses, the wayroom, the credits fly-through) and the level clock;
 * setFlythr2 starts LEVEL_FLYTHRU2.
 */

#include "types.h"
#include "actor.h"
#include "maths.h"
#include "screen.h"

void levelCodeUpdate(void);
void setFlythr2(void);

extern s16 gClockDelay;
extern s16 gTimeUpTimer;

/* The globals of src/game/levelcode.c's .bss, in order (the .bss rule); the
 * rest of the block is static. That file defines its .bss above its
 * #include of this header, so this list cannot reorder it. */
extern s32 gSpaceShield;
extern s16 gClock;
extern Actor gBossWeapon;
extern Spr *gFearHands[2];

extern Vec3f gPlayerPrevPos;

#endif /* LEVELCODE_H */
