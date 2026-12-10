#ifndef CHEAT_H
#define CHEAT_H

/*
 * src/game/cheat.c (flow): the cheat codes. The pause menu feeds the C
 * buttons to cheatEnterUpdate, cheatThrow applies a cheat, cheatNameScroll
 * and cheatCodeDraw show the name and the code.
 *
 * cheatEnterUpdate and cheatThrow are not declared here: their callers
 * (game.c, title.c) declare them with the argument and return types their
 * code was matched with (u8 return, s32 arguments).
 */

#include "types.h"

/* gCheats' records, by the names they print; a switch is bit n of gCheatsOn
 * (CHEAT_BIT). */
enum CheatId {
    CHEAT_LOCATE_GARIBS,
    CHEAT_CALL_BALL,
    CHEAT_CHECKPOINTS,
    CHEAT_INFINITE_LIVES,
    CHEAT_POWERBALL,
    CHEAT_CONTROL_BALL,
    CHEAT_INFINITE_ENERGY,
    CHEAT_ENEMY_BALL,
    CHEAT_LOW_GRAVITY,
    CHEAT_BIG_BALL,
    CHEAT_FISH_EYE,             /* 10 */
    CHEAT_CAMERA_ROTATE_R,
    CHEAT_CAMERA_ROTATE_L,
    CHEAT_MAD_GARIBS,
    CHEAT_DEATH_SPELL,
    CHEAT_FROG_SPELL,
    CHEAT_HERCULES,
    CHEAT_SPEEDUP,
    CHEAT_BOOMERANG_BALL,
    CHEAT_VANISH_BALL,
    CHEAT_FROGGY,               /* 20 */
    CHEAT_SECRET_CHEAT,
    CHEAT_ALL_CHEATS_OFF,
    CHEAT_LEVEL_SELECT,
    CHEAT_OPEN_PORTALS,
    CHEAT_OPEN_LEVELS,
    CHEAT_COUNT
};

#define CHEAT_BIT(id) (1 << (id))

/* The digits a code is made of: which C button (cheatButtonDigit; the
 * buttons are Pad.pressed[10..13] by input.c's gPadButtonMasks). */
enum CheatDigit {
    CHEAT_DIGIT_C_DOWN,
    CHEAT_DIGIT_C_UP,
    CHEAT_DIGIT_C_LEFT,
    CHEAT_DIGIT_C_RIGHT
};

/* One record of the cheat table gCheats (0x801F21BC, 44 bytes each). */
struct Cheat {
    /* 0x00 */ char name[0x20];    /* its name, shown as "<name> ON!" / "<name> OFF!" */
    /* 0x20 */ u8   code[8];       /* the button sequence cheatMatch compares
                                    * gCheatCode against */
    /* 0x28 */ s32  oneShot;       /* 0: a switch, kept as bit n of gCheatsOn. 1: a
                                    * message only, shown as it stands */
}; /* 0x2C */

/* CheatNote: one definition for 2 files (8019A990, 801BB710). The text is src/game/nmetype.c's. */
struct CheatNote {
    /* 0x00 */ s16 sfx;
    /* 0x02 */ s16 pan;
};

u8 cheatEnterUpdate(void);
void cheatThrow(u8 id, u8 show);
void cheatNameScroll(void);
void cheatCodeDraw(void);

/* The model the "enemy ball" switch gives the ball, an index into the names
 * gNmeModelNames and the scales D_801EFDE8. (cheat.c) */
extern u8 gCheatEnemyBall;

/* The code entered so far, a digit 0..3 per button, 0xFF where none yet;
 * gCheatCodeLen is how many. */
extern u8 gCheatCode[];
extern u8 gCheatCodeLen;
extern s32 gCheatTextTick;
extern CheatNote gCheatNotes[];
extern Cheat gCheats[];
/* The one uninitialised global of src/game/cheat.c (the rest of its .bss is
 * static). */
extern u8 gCheatCodeGlyphs[];

#endif /* CHEAT_H */
