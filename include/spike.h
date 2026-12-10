#ifndef SPIKE_H
#define SPIKE_H

/*
 * src/game/spike.c (world): spikeAdd/spikesUpdate/spikeListInit ("spike")
 */

#include "types.h"

/* A spike: jalloc(0xC, 1, "spike") in landload.c's loader
 * (opcode 0x82), which hands it the platform it makes dangerous, and a node
 * of spike.c's registry at 0x80299488 (SpikeList). Three views:
 * spike.c's NodeE (the text), landload.c's Unk82, and
 * game.c's bare link at 0x8029948C. */
struct Spike {
    /* 0x00 */ struct Spike *prev;
    /* 0x04 */ struct Spike *next;
    /* 0x08 */ Plat *plat;
}; /* 0xC */

/* The spikes' registry. The count comes FIRST, ahead of the sentinel, which
 * is why spikeListInit reaches the sentinel with "+4" where the other
 * registries use a negative offset off the count's own address. */
struct SpikeList {
    /* 0x00 */ s32   count;
    /* 0x04 */ Spike sentinel;
};

void spikesUpdate(void);
void spikeListInit(void);
void spikeAdd(Spike *n);

extern s32 gSpikeReach;

/* The spikes (spike.c defines it). */
extern SpikeList gSpikeList;

#endif /* SPIKE_H */
