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
s32 initTitleWait(MenuInput *arg0, State *arg1);
s32 titleExit(MenuInput *arg0, State *arg1);
s32 titleStartSway(MenuInput *arg0, State *arg1);
s32 titleUpdate(MenuInput *arg0, State *arg1);
s32 titleDemoStart(MenuInput *arg0, State *arg1);

extern s32 gSfxVolume;
extern s32 gMusicVolume;
extern s32 gBannerSwayOff;
extern f32 gBannerSpin[4];

/* The .bss global of src/game/title.c (the .bss rule). */
extern s32 gMenuCallOnLeave;

#endif /* TITLE_H */
