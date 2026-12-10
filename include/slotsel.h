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
s32 slotSelUpdate(MenuInput *arg0, State *arg1);
s32 slotSelInit(MenuInput *arg0, State *arg1);
s32 slotSelDone(MenuInput *arg0, State *arg1);

extern s32 gMenuActive;

#endif /* SLOTSEL_H */
