#ifndef TITLE_H
#define TITLE_H

/*
 * src/game/title.c (frontend): titleEnter/titleUpdate/titleExit;
 * "inittitlewait", "titleboxb.ndo"
 */

#include "types.h"
#include "screen.h"

extern s32 gSfxVolume;
extern s32 gMusicVolume;
extern s32 gBannerSwayOff;
extern f32 gBannerSpin[4];

/* The .bss of src/game/title.c, in address order (the .bss rule). */
extern ScreenSpr D_801F69D0[6];
extern s32 D_801F6C88;

#endif /* TITLE_H */
