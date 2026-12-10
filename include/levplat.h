#ifndef LEVPLAT_H
#define LEVPLAT_H

/*
 * src/game/levplat.c (world): per-level platform code called from
 * levelCodeUpdate: atBonus ("atbonus"), "Plat_Push"
 */

#include "types.h"
#include "maths.h"

void carnivalBonusUpdate(void);
void fearBonusUpdate(void);
void prehistBonusUpdate(void);
void ballCamModeEnter(void);
void ballCamModeExit(void);
void atBonus(void);
void spBtweenUpdate(void);

/* The two globals of src/game/levplat.c's .bss (levelcode.c reads them), in
 * order. The rest of the block is static; that file defines it above its
 * #include of this header, so this list cannot reorder it. */
extern s32 gCarnivalShots;
extern s32 gCarnivalHits;

#endif /* LEVPLAT_H */
