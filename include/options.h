#ifndef OPTIONS_H
#define OPTIONS_H

/*
 * src/game/options.c (frontend): the options screen, its music and
 * sound-effect sliders
 */

#include "types.h"

/* The options screen's handlers, state 3 of src/game/menu.c's gMenuStates. */
s32 optionsExit(MenuInput *arg0, State *arg1);
s32 optionsUpdate(MenuInput *arg0, State *arg1);
s32 optionsStartSway(MenuInput *arg0, State *arg1);
s32 optionsInit(MenuInput *arg0, State *arg1);

#endif /* OPTIONS_H */
