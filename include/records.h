#ifndef RECORDS_H
#define RECORDS_H

/*
 * src/game/records.c (frontend): recordsInit/recordsUpdate,
 * creditsInit/creditsUpdate
 */

#include "types.h"

/* LevelBest: one definition for 4 files (80114740, 80118B70, 8011C7F0, 8012C5E0). The text is src/game/records.c's. */
struct LevelBest {
    /* 0x00 */ s16  score;
    /* 0x02 */ char name[4];
}; /* 0x06 */

/* levelcode.c's story pages. */
void creditsPageInit(void);
void creditsPageDraw(void);
/* The credits' and the records screen's handlers, states 6 and 4 of
 * src/game/menu.c's sMenuStates. */
s32 creditsInit(MenuInput *arg0, State *arg1);
s32 creditsUpdate(MenuInput *arg0, State *arg1);
s32 creditsExit(MenuInput *arg0, State *arg1);
s32 recordsExit(MenuInput *arg0, State *arg1);
s32 recordsInit(MenuInput *arg0, State *arg1);
s32 recordsUpdate(MenuInput *arg0, State *arg1);

/* The .bss global of src/game/records.c (the .bss rule). */
/* 8-byte records whose first word points to text. (levelcode.c) */
extern s32 gCreditsLine;

#endif /* RECORDS_H */
