#ifndef AUDIOMGR_H
#define AUDIOMGR_H

/* lib/audiodrv/src/audiomgr.c (IDO): the audio manager, the SDK sample's
 * audiomgr.c. sequencer.c configures and creates it. */

#include "common.h"
#include "PR/os_thread.h"
#include "libaudio/synthInternals.h"

typedef struct {
    /* 0x00 */ u32 outputRate;
    /* 0x04 */ u32 framesPerField;
    /* 0x08 */ u32 maxACMDSize;
} AMConfig;

void amCreateAudioMgr(void *sched, ALSynConfig *c, OSPri pri, AMConfig *amc, s32 numBuffers, s32 bufferLength, s32 rate);

/* The synthesizer driver the manager owns; the sequencer adds its player to
 * it. */
extern ALGlobals gAudioGlobals;

#endif /* AUDIOMGR_H */
