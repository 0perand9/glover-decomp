#ifndef LEVPLAT_H
#define LEVPLAT_H

/*
 * src/game/levplat.c (world): per-level platform code called from
 * levelCodeUpdate: atBonus ("atbonus"), "Plat_Push"
 */

#include "types.h"
#include "maths.h"

void func_8011AB30(void);
void func_8011BB3C(void);
void func_8011BBD0(void);
void func_8011BCB8(void);
void func_8011BD60(void);
void atBonus(void);
void func_8011C36C(void);

/* The two globals of src/game/levplat.c's .bss (levelcode.c reads them), in
 * order. The rest of the block is static; that file defines it above its
 * #include of this header, so this list cannot reorder it. */
extern s32 D_801F7D84;
extern s32 D_801F7D88;

#endif /* LEVPLAT_H */
