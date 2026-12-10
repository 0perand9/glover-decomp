#ifndef LANDLOAD_H
#define LANDLOAD_H

/*
 * src/game/landload.c (world): landLoad, landOp*: "Parsing landscape file
 * %s"
 */

#include "types.h"
#include "maths.h"

/* Blur: one definition for 2 files (80182090, 80179810). The text is src/game/landload.c's. */
struct Blur {
    /* 0x000 */ u8  unk000[0x577];
    /* 0x577 */ u8  unk577;
    /* 0x578 */ f32 unk578;
    /* 0x57C */ u8  unk57C[4];
};

/* Tele: one definition for 2 files (80182090, 8018E660). The text is src/game/landload.c's. */
struct PlatTele {
    /* 0x00 */ f32   unk00[3];
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   on;
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u16   unk12;
    /* 0x14 */ Plat *target;
};

void landLoad(s32 arg0);
void func_80182EB4(Plat *actor, u8 arg1);
void func_80182F0C(Actor *actor, u8 arg1);
void platAddPathPoint(Plat *plat, f32 x, f32 y, f32 z, s32 arg4);
void platPlace(Plat *actor, Vec3f *pos, f32 arg2);
void landRead(void *dst, u8 **pp, s32 n);
void landActorSetup(Actor *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5);

extern Vec3f gBallStart;
extern Vec3f gSavedBallPos;
extern s32 D_801EFCF8;
extern s32 D_801EFCFC;
extern s32 gSavedBallLevel;

/* The shared buffer every file formats its debug output into; the result
 * goes to debugPrint / debugCrash in main.c. */
extern u8 gDebugBuf[];

#endif /* LANDLOAD_H */
