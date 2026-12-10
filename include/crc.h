#ifndef CRC_H
#define CRC_H

/*
 * src/game/crc.c (core): CRC-32 over strings (the game's asset keys) and
 * buffers (the save slots)
 */

#include "types.h"

void crcInit(void);
s32 crcString(u8 *name);
s32 crcBuffer(u8 *data, s32 len);

#endif /* CRC_H */
