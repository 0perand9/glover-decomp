#ifndef NMETYPE_H
#define NMETYPE_H

/*
 * src/game/nmetype.c (enemies): the per-type enemy routines nmeRunAi
 * (nmeai.c) dispatches on the enemy type, nmeUpdate<Model> after the type's
 * model file, and their helpers.
 */

#include "types.h"

/* The per-type routines, in the file's order. */
void nmeUpdateSwish(Nme *o);
void nmeUpdateCrumpet(Nme *o);
void nmeUpdateCannon(Nme *o);
void nmeUpdateMalcom(Nme *o);
void nmeUpdateSamtex(Nme *o);
void nmeUpdateSucker(Nme *o);
void nmeUpdateChopstik(Nme *o);
void nmeUpdateOpec(Nme *o);
void nmeUpdateRobes(Nme *o);
void nmeUpdateRaptor(Nme *o);
void nmeUpdateChuck(Nme *o);
void nmeUpdateFrog(Nme *o);
void nmeUpdateBovva(Nme *o);
void nmeUpdateTracey(Nme *o);
void nmeUpdateCymon(Nme *o);
void nmeUpdateFumble(Nme *o);
void nmeUpdateJoff(Nme *o);
void nmeUpdateCancer(Nme *o);
void nmeUpdateKirk(Nme *o);
void nmeUpdateRobot(Nme *o);
void nmeUpdateSpank(Nme *o);
void nmeUpdateBabySpk(Nme *o);
void nmeUpdateReggie(Nme *o);
void nmeUpdateEvilGlove(Nme *o);
void nmeUpdateKloset(Nme *o);
void nmeUpdateBat(Nme *o);
void nmeUpdateEvilRobot(Nme *o);
void nmeUpdateHubChicken(Nme *o);

/* Helpers. nmeSpawnRing and nmeAnimPassed are defined below their first
 * callers in nmetype.c, and their prototypes are load-bearing there: without
 * one the f32 arguments go out as doubles. */
void nmeRingPush(Footprint *p);
void nmeSpawnRing(Vec3f *pos, s32 n, f32 a, f32 b);
s32 nmeAnimPassed(f32 x, Actor *a);
void bulletSpawnScaled(Vec3f *pos, Vec3f *vel, s16 kind, f32 startScale, f32 endScale);
s32 nmeHubChickIndex(void);

/* end of the .bss of src/game/input.c */
extern s32 gModeFrames;

#endif /* NMETYPE_H */
