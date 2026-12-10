#ifndef MEMMAP_H
#define MEMMAP_H

/*
 * src/game/memmap.c (core): text-less: the host-access memory map libsn.c
 * reads, and run 1's $Revision pair (inferred)
 */

#include "types.h"

/* MemRegion: one entry of the host-access memory map, src/game/memmap.c's
 * table, which src/sn/libsn.c's snMemTransfer walks until `end` reaches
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
