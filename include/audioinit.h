#ifndef AUDIOINIT_H
#define AUDIOINIT_H

/*
 * src/game/audioinit.c (audio): audioInit starts the audio (main.c calls it
 * at boot); romRead is a blocking cartridge read, which nothing calls.
 */

#include "types.h"

void audioInit(void);
void romRead(u32 devAddr, void *vAddr, s32 len);

#endif /* AUDIOINIT_H */
