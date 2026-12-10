#ifndef MEMMAP_H
#define MEMMAP_H

/*
 * libsn's private header: the host-access memory map (memmap.c, a
 * text-less object of libsn.a) that libsn.c's snMemTransfer reads.
 */

#include "common.h"

typedef struct MemRegion MemRegion;

/* MemRegion: one entry of the host-access memory map, memmap.c's
 * table, which libsn.c's snMemTransfer walks until `end` reaches
 * the requested address. flags is the access allowed: snMemTransfer tests it
 * against the request's mode (MEMMAP_READ or MEMMAP_WRITE), then for how to
 * move the bytes. */
#define MEMMAP_READ  1 /* the host may read it */
#define MEMMAP_WRITE 2 /* the host may write it */
#define MEMMAP_PI    4 /* PI space: copied a byte at a time over the PI */
#define MEMMAP_WORD  8 /* written as whole words (read-modify-write per byte) */

struct MemRegion {
    /* 0x0 */ u32 end;
    /* 0x4 */ u32 flags;
};

#endif /* MEMMAP_H */
