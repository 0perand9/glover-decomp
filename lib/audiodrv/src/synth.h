#ifndef SYNTH_H
#define SYNTH_H

/* lib/audiodrv/src/synth.c (IDO): the game's copy of libaudio's synthesizer set-up,
 * with a table of switchable effect settings. */

#include "common.h"
#include "libaudio/synthInternals.h"

/* fxSelect's settings, the indices of gFxSettings. */
#define FX_NONE      0
#define FX_SMALLROOM 1
#define FX_BIGROOM   2
#define FX_CHORUS    3
#define FX_FLANGE    4
#define FX_ECHO      5

void synInit(ALGlobals *g, ALSynConfig *c);
s32 fxSelect(s32 index);

#endif /* SYNTH_H */
