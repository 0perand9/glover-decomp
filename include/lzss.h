#ifndef LZSS_H
#define LZSS_H

/*
 * src/game/lzss.c (core): lzssDecode, lzssPutByte
 */

#include "types.h"

void memFill(u8 *dst, u8 c, s32 n);
s32 lzssDecode(u8 *src, u8 *dst);

#endif /* LZSS_H */
