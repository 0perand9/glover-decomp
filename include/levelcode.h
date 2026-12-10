#ifndef LEVELCODE_H
#define LEVELCODE_H

/*
 * src/game/levelcode.c (flow): levelCodeUpdate (a switch on the level), the
 * bosses (carnivalBossUpdate, fearBossUpdate, ...)
 */

#include "types.h"
#include "actor.h"
#include "maths.h"
#include "screen.h"

void levelCodeUpdate(void);
void setFlythr2(void);

extern s16 gClockDelay;
extern s16 gTimeUpTimer;

/* The twenty globals of src/game/levelcode.c's .bss, gClockFrames to D_801FA930,
 * in order. That file defines its .bss above its #include of this header
 * (three of the block are static), so this list cannot reorder it. */
extern s16 gClockFrames;
extern Plat *D_801FA6A4;
extern Vec3f D_801FA6A8;
extern Vec3f D_801FA6C0;
extern Vec3f D_801FA6D8;
extern f32 D_801FA6F0[3];
extern s32 D_801FA6FC;
extern Spr D_801FA700;
extern u8 D_801FA738;
extern s32 D_801FA73C;
extern s32 gCheatShowIndex;
extern s32 gCheatShowAlpha;
extern f32 gCheatShowSlide;
extern s32 D_801FA74C;
extern s32 D_801FA750;
extern s16 gClock;
extern Actor D_801FA758;
extern Actor D_801FA840;
extern Spr *D_801FA928[2];
extern Vec3f D_801FA930;

extern Vec3f D_8025D678;

#endif /* LEVELCODE_H */
