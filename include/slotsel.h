#ifndef SLOTSEL_H
#define SLOTSEL_H

/*
 * src/game/slotsel.c (frontend): slotSelInit/slotSelUpdate/slotSelDone;
 * "slotseldone", "saveslot.bmp"
 */

#include "types.h"

/* The save-slot screen's handlers, state 2 of src/game/menu.c's
 * sMenuStates, and the COPY item's callback. */
void slotSelCopyToggle(void);
s32 slotSelUpdate(MenuInput *input, State *state);
s32 slotSelInit(MenuInput *input, State *state);
s32 slotSelDone(MenuInput *input, State *state);

extern s32 gMenuActive;

#endif /* SLOTSEL_H */
