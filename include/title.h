#ifndef TITLE_H
#define TITLE_H

/*
 * src/game/title.c (frontend): titleEnter/titleUpdate/titleExit;
 * "inittitlewait", "titleboxb.ndo"
 */

#include "types.h"

/* The title screen's handlers, state 1 of src/game/menu.c's sMenuStates,
 * and the demo's (state 7). titleEnter takes and returns nothing: menu.c's
 * table holds it uncast (see there). */
void titleEnter(void);
s32 initTitleWait(MenuInput *input, State *state);
s32 titleExit(MenuInput *input, State *state);
s32 titleStartSway(MenuInput *input, State *state);
s32 titleUpdate(MenuInput *input, State *state);
s32 titleDemoStart(MenuInput *input, State *state);

extern s32 gSfxVolume;
extern s32 gMusicVolume;
extern s32 gBannerSwayOff;
extern f32 gBannerSpin[4];

/* The .bss global of src/game/title.c (the .bss rule). */
extern s32 gMenuCallOnLeave;

#endif /* TITLE_H */
