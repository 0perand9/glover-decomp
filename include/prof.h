#ifndef PROF_H
#define PROF_H

/*
 * src/game/prof.c (core): profInit, profStart/profStop, profDraw
 * ("CONTROL", "GRAPHICS", "MUSIC" slots)
 */

#include "types.h"

void profInit(void);

extern u8 gProfDisplay;

#endif /* PROF_H */
