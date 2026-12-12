#ifndef DEBUG_H
#define DEBUG_H

/*
 * src/game/debug.c (flow): debugControls, takeScreenShot ("Taking screen
 * shot"), demo records ("c:\n64\oddballs\incbins\records\%s.moo")
 */

#include "types.h"
#include "actor.h"
#include "camera.h"
#include "texbank.h"

void levelLateUpdate(void);
void texBlur(u8 *buf, u32 count, u32 stride);
void colourTintGreen(u8 *red, u8 *green, u8 *blue);

/* debug.c's .bss, in its order: the title camera, the pictures, a
 * picture record, a picture, three actors, the cheat switches, a picture. */
extern Cam D_802978E8;
/* The spawn cursor at 0x8029FA50 is Actor.unk0D8, NOT a bare `ActCol *` global,
 * and ballShrink is what proves it (the member-vs-scalar oracle this file
 * uses throughout).  0x8029FA50 == &gBall + 0xD8, one word past unk0D0
 * (= D_8029FA48).  As a bare scalar pointer its load is a fixed scalar, which
 * gcc 2.7 exempts from the varying-struct stores through it, so cse hoists one
 * load and reuses it -- 35/71.  As Actor.unk0D8 the load carries
 * MEM_IN_STRUCT_P, the f32 stores through the cursor conflict with it, and the
 * pointer is reloaded before every dereference exactly as the ROM does -- 71/71.
 * ballSproutSpheres's single use does not discriminate, so nothing contradicts it. (ball.c) */
extern Texture *gTexRestart;
extern Texture *gTexBubble;
extern Texture *gTexShadow;      /* "newshadow.bmp" (game.c binds it, shadow.c draws it) */
extern Texture *gTexAiWake;
extern Texture *gTexBlastRing;   /* "blastring.bmp" (likewise) */
extern Texture gFadeTex[1];
extern Texture *gTexGlovePrint;  /* "gloveprnt.bmp" (likewise) */
extern Actor gBallSphereActors[3];
/* The cheat switches that are on, bit n for cheat n (cheat.c).
 * UNSIGNED, and the ROM decides it: cheatThrow tests
 * `gCheatsOn & (1 << n)` by building the mask (`sllv` / `and`, 0x801BBA20
 * and 0x801BC078); on an s32 fold rewrites that as `(gCheatsOn >> n) & 1`
 * (`srav` / `andi 1`). The other twelve files test it against constant masks
 * and are byte-identical either way (measured). */
extern u32 gCheatsOn;
extern Texture *gTexAiRipple;

#endif /* DEBUG_H */
