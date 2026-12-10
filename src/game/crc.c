/*
 * crc.c: CRC-32 (polynomial 0x04C11DB7, MSB first, initial value 0). crcInit
 * builds the 256-entry table at boot; crcString keys names ("backgr.bmp"),
 * crcBuffer checks the save slots.
 *
 * Entry points: crcInit, crcString, crcBuffer.
 * Why this object has no $Revision pair, and its boundaries:
 * notes/matching/crc.md.
 */
#include "common.h"
#include "types.h"
#include "string.h"
#include "crc.h"

#define CRC32_POLY 0x04C11DB7

extern u32 gCrcTable[256];

void crcInit(void) {
    s32 i;
    s32 j;
    u32 c;

    for (i = 0; i < 256; i++) {
        c = i << 24;
        for (j = 7; j >= 0; j--) {
            if (c & 0x80000000) {
                c = (c << 1) ^ CRC32_POLY;
            } else {
                c <<= 1;
            }
        }
        gCrcTable[i] = c;
    }
}

s32 crcString(u8 *name) {
    s32 i;
    s32 len;
    u32 crc;

    len = strlen(name);
    crc = 0;
    for (i = 0; i < len; i++) {
        crc = (crc << 8) ^ gCrcTable[(crc >> 24) ^ *name++];
    }
    return crc;
}

s32 crcBuffer(u8 *data, s32 len) {
    s32 i;
    u32 crc;

    crc = 0;
    for (i = 0; i < len; i++) {
        crc = (crc << 8) ^ gCrcTable[(crc >> 24) ^ *data++];
    }
    return crc;
}
