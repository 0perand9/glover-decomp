/*
 * lzss.c: the LZSS decompressor. DMAMemory (jalloc.c) unpacks the ROM's
 * "FLA2" files with lzssDecode; memFill is the byte fill it clears its
 * window with, which seven other files use too.
 *
 * Entry points: lzssDecode, memFill.
 * Measurements and boundary evidence: notes/matching/lzss.md.
 */
#include "common.h"
#include "types.h"
#include "lzss.h"

#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

#define LZSS_WINDOW_SIZE 0x1000
#define LZSS_WINDOW_MASK (LZSS_WINDOW_SIZE - 1)

/* The output cursor and the count of bytes written; lzssDecode sets both. */
static u8 *sLzssOut = 0;
static s32 sLzssOutCount = 0;

/* The sliding window and its write index. */
static u8 sLzssWindow[LZSS_WINDOW_SIZE];
static s16 sLzssWindowPos;

void memFill(u8 *dst, u8 c, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        dst[i] = c;
    }
}

/* Emit one byte: to the output, and into the window. */
static void lzssPutByte(u8 byte) {
    *sLzssOut++ = byte;
    sLzssOutCount++;
    sLzssWindow[sLzssWindowPos] = byte;
    sLzssWindowPos = (sLzssWindowPos + 1) & LZSS_WINDOW_MASK;
}

/* One flag byte per eight items, a set bit meaning a back-reference: a 4-bit
 * length and a 12-bit distance into the window. A back-reference whose first
 * byte is zero ends the stream. Returns the number of bytes written.
 * The `* 16` and the inner else are the ROM's: notes/matching/lzss.md. */
s32 lzssDecode(u8 *src, u8 *dst) {
    s16 flags = 0;
    s16 len = 0;
    s16 off = 0;
    s16 i = 0;

    sLzssOut = dst;
    sLzssOutCount = 0;
    sLzssWindowPos = 0;
    memFill(sLzssWindow, 0, LZSS_WINDOW_SIZE);

    while (1) {
        flags = *src++;
        for (i = 0; i != 8; i++) {
            if (flags & 0x80) {
                if ((len = *src++) == 0) {
                    return sLzssOutCount;
                } else {
                    off = LZSS_WINDOW_SIZE - ((len & 0xF0) * 16 + *src++);
                    len = len & 0xF;
                    len = len + 2;
                    while (len != 0) {
                        lzssPutByte(sLzssWindow[(sLzssWindowPos + off) & LZSS_WINDOW_MASK]);
                        len--;
                    }
                }
            } else {
                lzssPutByte(*src++);
            }
            flags = flags + flags;
        }
    }
    return sLzssOutCount;
}
