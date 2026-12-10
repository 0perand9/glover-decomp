#ifndef NAMESCR_H
#define NAMESCR_H

/*
 * src/game/namescr.c (frontend): name entry, difficulty, and the
 * continue / level-select exits; "initnamescr", "actstng"
 */

#include "types.h"

/* Handlers of src/game/menu.c's sMenuStates: name entry (state 5), the
 * difficulty screen (10), continue (8) and level select (9). */
s32 initNameScr(MenuInput *input, State *state);
s32 difficultyInit(MenuInput *input, State *state);
s32 difficultyUpdate(MenuInput *input, State *state);
s32 nameScrUpdate(MenuInput *input, State *state);
s32 nameScrExit(MenuInput *input, State *state);
s32 contGameStart(MenuInput *input, State *state);
s32 levelSelectStart(MenuInput *input, State *state);
s32 difficultyExit(MenuInput *input, State *state);

#endif /* NAMESCR_H */
