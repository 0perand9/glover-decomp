#ifndef NAMESCR_H
#define NAMESCR_H

/*
 * src/game/namescr.c (frontend): name entry, difficulty, and the
 * continue / level-select exits; "initnamescr", "actstng"
 */

#include "types.h"

/* Handlers of src/game/menu.c's gMenuStates: name entry (state 5), the
 * difficulty screen (10), continue (8) and level select (9). */
s32 initNameScr(MenuInput *arg0, State *arg1);
s32 difficultyInit(MenuInput *arg0, State *arg1);
s32 difficultyUpdate(MenuInput *arg0, State *arg1);
s32 nameScrUpdate(MenuInput *arg0, State *arg1);
s32 nameScrExit(MenuInput *arg0, State *arg1);
s32 contGameStart(MenuInput *arg0, State *arg1);
s32 levelSelectStart(MenuInput *arg0, State *arg1);
s32 difficultyExit(MenuInput *arg0, State *arg1);

#endif /* NAMESCR_H */
