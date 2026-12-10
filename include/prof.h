#ifndef PROF_H
#define PROF_H

/*
 * src/game/prof.c (core): profInit, profNewFrame, profStart/profStop,
 * profDraw
 */

#include "types.h"

/* The timers, by the label each caller hands profStart. */
enum ProfTimerId {
    PROF_MAIN = 0,     /* "Main": levelUpdate */
    PROF_GRAPHICS = 1, /* "GRAPHICS": graphicsThread */
    PROF_CONTROL = 2,  /* "CONTROL": controllerThread */
    PROF_NEAR = 3,     /* "NEAR": draw.c's passes, func_8013C9BC */
    PROF_MUSIC = 7,    /* "MUSIC": an audio task on the RSP */
    PROF_RSP = 8,      /* "RSP": a gfx task on the RSP */
    PROF_RDP = 9,      /* "RDP": the same task on the RDP */
    PROF_TIMERS = 10
};

void profInit(void);
void profNewFrame(void);
void profStart(s32 idx, char *name);
void profStop(s32 idx);
void profDraw(void);

extern u8 gProfDisplay;

#endif /* PROF_H */
