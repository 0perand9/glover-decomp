#ifndef CHEAT_H
#define CHEAT_H

/*
 * src/game/cheat.c (flow): cheatEnterUpdate/cheatMatch/cheatCodeDraw
 * ("LOCATE GARIBS")
 */

#include "types.h"

/* CheatNote: one definition for 2 files (8019A990, 801BB710). The text is src/game/nmetype.c's. */
struct CheatNote {
    /* 0x00 */ s16 sfx;
    /* 0x02 */ s16 pan;
};

/* The model the "big ball" switch gives the ball, an index into the names
 * gNmeModelNames and the scales D_801EFDE8. (cheat.c) */
extern u8 gCheatEnemyBall;

extern u8 gCheatCodeLen;
extern s32 gCheatTextTick;
extern CheatNote gCheatNotes[];
extern u8 gCheatCodeGlyphs[];
extern s32 gCheatNoteFrames;
extern u8 gCheatCodeShown[];

#endif /* CHEAT_H */
