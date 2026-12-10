#ifndef SCHED_H
#define SCHED_H

/*
 * src/game/sched.c (core): schedCreate, schedEventThread, schedGfxThread,
 * schedAudioThread (the SDK sample scheduler's shape, whose file is
 * sched.c)
 */

#include "types.h"

void *schedGetGfxTaskQ(void *arg0);

extern u8 gFrameInterval;

#endif /* SCHED_H */
