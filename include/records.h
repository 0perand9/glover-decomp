#ifndef RECORDS_H
#define RECORDS_H

/*
 * src/game/records.c (frontend): recordsInit/recordsUpdate,
 * creditsInit/creditsUpdate
 */

#include "types.h"
#include "screen.h"

/* LevelBest: one definition for 4 files (80114740, 80118B70, 8011C7F0, 8012C5E0). The text is src/game/records.c's. */
struct LevelBest {
    /* 0x00 */ s16  score;
    /* 0x02 */ char name[4];
}; /* 0x06 */

/* The .bss of src/game/records.c, all of it, in address order (the .bss
 * rule). */
extern s32 D_801F6C90;
extern s32 D_801F6C94;
extern s32 D_801F6C98;
extern s32 D_801F6C9C;
extern s16 D_801F6CA0;
extern s32 D_801F6CA4;
extern s32 D_801F6CA8;
extern s32 D_801F6CAC;
/* 8-byte records whose first word points to text. (levelcode.c) */
extern s32 D_801F6CB0;
extern f32 D_801F6CB4;
extern f32 D_801F6CB8;
extern f32 D_801F6CBC;
extern s32 D_801F6CC0;
extern s32 D_801F6CC4;
extern ScreenSpr gRecordsArrows[2];
extern s32 D_801F6DB0;

#endif /* RECORDS_H */
