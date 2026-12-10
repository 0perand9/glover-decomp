#ifndef NMETYPE_H
#define NMETYPE_H

/*
 * src/game/nmetype.c (enemies): nmeUpdate<Type> for each enemy type
 * (nmeUpdateBat, nmeUpdateCannon, ...)
 */

#include "types.h"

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
/* Defined lower in this file.  A prototype in scope is load-bearing: it takes
 * two trailing f32s, so default promotions would change the call. (nmetype.c) */
void nmeSpawnRing(Vec3f *pos, s32 n, f32 a, f32 b);
void nmeUpdateRobot(Nme *o);
void nmeUpdateSpank(Nme *o);
void nmeUpdateBabySpk(Nme *o);
/* Forward declaration for a function defined LOWER in this file than its
 * first caller.  It is load-bearing, not tidiness: without a prototype in
 * scope cc1 applies the default argument promotions, so the f32 goes out as a
 * double (cvt.d.s $f12,$f12) and the pointer lands in $a2 instead of $a1.
 * try_match cannot see this, because in a standalone candidate the callee is
 * an extern with a prototype -- it took a linked `make verify` to find. (nmetype.c) */
s32 nmeAnimPassed(f32 x, Nme *o);
void nmeUpdateReggie(Nme *o);
void nmeUpdateEvilGlove(Nme *o);
void nmeUpdateKloset(Nme *o);
void bulletSpawnScaled(Vec3f *arg0, Vec3f *arg1, s16 arg2, f32 arg3, f32 arg4);
void nmeUpdateBat(Nme *o);
void nmeUpdateEvilRobot(Nme *o);
void nmeUpdateHubChicken(Nme *o);
s32 nmeHubChickIndex(void);

/* end of the .bss of src/game/input.c */
extern s32 gModeFrames;

#endif /* NMETYPE_H */
