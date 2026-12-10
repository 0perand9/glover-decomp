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

/* The seven globals of src/game/levplat.c's .bss, in order. That file
 * defines its .bss above its #include of this header (two of the block are
 * static), so this list cannot reorder it. */
extern Vec3f D_801F7D40;
extern Vec3f D_801F7D58;
extern s32 D_801F7D70;
extern s32 D_801F7D74;
extern f32 D_801F7D78;
extern s32 D_801F7D7C;
extern s32 D_801F7D80;
extern s32 D_801F7D84;
extern s32 D_801F7D88;

#endif /* LEVPLAT_H */
