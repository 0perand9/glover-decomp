#ifndef MENU_H
#define MENU_H

/*
 * src/game/menu.c (frontend): doMenu, the front-end state table D_801E58BC;
 * "domenu"
 */

#include "types.h"
#include "screen.h"

/* What a front-end state handler is handed as its first argument (State's
 * funcs[], src/game/menu.c): the tick's input code -- 0/1 stick down/up,
 * 2/3 next/previous, 4 select, 5 back, 6 nothing -- as the first member of a
 * record, not as a bare `s32 *`.
 *
 * The ROM shows it at one site, slotSelUpdate (src/game/slotsel.c) at
 * 0x80111CF8: `arg0->code = 6; sSlotPicking = 0; arg1->cur = sSlotAction;`
 * reads sSlotAction AHEAD of the store through arg0. sched1 lifts a fixed
 * scalar's load over a varying store only when that store is a member store
 * (true_dependence's MEM_IN_STRUCT_P exemption). Through `s32 *arg0` the
 * .sched dump has the load depending on the store, and all six orders of the
 * three statements leave it behind (1893 of 1896 words at best); through the
 * member the dependence is gone and the source order above is exact. The one
 * other spelling that reaches the ROM's order is the forbidden one, reading
 * sSlotAction into a single-use local first.
 * Nothing contradicts it: with the record every handler of the five screen
 * objects, menuNavigate and the two callers that own the word
 * (doMenu's `input`, func_801282BC's `mode`) are byte-identical
 * (make objcheck, 170 of 170 objects; recordsUpdate's two store pairs
 * included), and so are the two complete bodies held in notes/nearmiss
 * (optionsUpdate, titleUpdate).
 * Only the first word is shown: no handler reads past it. */
struct MenuInput {
    /* 0x00 */ s32 code;
};

/* Fog: one definition for 9 files (8010E0D0, 8011C7F0, 801425D0, 8014A5C0, 80182090, 80188F90, 8018E660, 801A6820, 801B4010). The text is src/game/menu.c's. */
struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
};

/* Unk801F1B24: one definition for 3 files (8010E0D0, 80117020, 8011C7F0). The text is src/game/menu.c's. */
struct Unk801F1B24 {
    /* 0x00 */ void *unk00;
    /* 0x04 */ u8    pad04[0xC];
}; /* 0x10 */

/* MenuItem: one definition for 6 files (8010E0D0, 80110520, 80112830, 80114740, 80117020, 80118B70). The text is src/game/title.c's. */
struct MenuItem {
    /* 0x00 */ s32 kind;
    /* 0x04 */ u32 x;
    /* 0x08 */ s32 y;
    /* 0x0C */ void (*onLeave)(void);
    /* 0x10 */ s32 next;
}; /* 0x14 */

/* One slot of a State: called with the tick's input and the State; a
 * non-zero return moves the state machine on to the next slot. */
typedef s32 (*MenuHandler)(MenuInput *input, State *state);

/* State: one definition for 6 files (8010E0D0, 80110520, 80112830, 80114740, 80117020, 80118B70). The text is src/game/menu.c's. */
struct State {
    /* 0x00 */ MenuHandler funcs[7];
    /* 0x1C */ s32 cur;              /* signed in the four screens (bgtz/blez/slti at 0x80111114,
                                      * 0x80111138, 0x80111B4C, 0x80111D4C and more), unsigned in
                                      * menuNavigate's two bound tests (sltu at 0x8011027C,
                                      * 0x80110328), which cast: EXCEPTIONS.md */
    /* 0x20 */ s32 count;
    /* 0x24 */ MenuItem items[10];
}; /* 0xEC */

s32 timeTrialStart(MenuInput *arg0, State *arg1);
void menuFadeClose(void);
void menuFadeWait(void);
void menuFadeOpen(void);
void menuFadeUpdate(void);
void killTitle(void);
/* As src/game/menu.c defines it. (nmetype.c) */
void fgObjCreate(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz, f32 sx, f32 sy, f32 sz, s32 alpha);
void fgSwingInit(s32 n);
void fgSwingLeaveInit(s32 n);
void fgSwingLeave(s32 n);
void fgSwingArrive(s32 n);
void fgObjsFree(void);
void menuRunState(MenuInput *arg0);
void actContGame(void);
void cheatStart(s32 arg0);
void doMenu(void);
s32 menuNavigate(MenuInput *input, State *state);

extern s32 gMenuExitFade;
extern s32 gMenuReady;
extern s32 gPracticeMode;
extern f32 gMenuTimer;
extern s32 gMenuNextState;
extern s32 gMenuStep;
extern s32 gMenuState;
extern s32 gMenuKeepBanks;
extern s32 gMenuFadeDir;
extern s32 gMenuFadeDone;

/* The four swing slots' kinds, src/game/menu.c's array. (slotsel.c) */
extern s32 gFgSwingDir[];

extern f32 gMenuCursorXOff;

/* The .bss globals of src/game/menu.c, in address order: that file
 * defines them, with its statics, above its #include of this header (the
 * .bss rule). */
extern Backdrop *gMenuBackdrop;
extern f32 gFgSwingAmp[4];
/* [0..3] are the swing stages. [4] is the word splat labels D_801F6138, and
 * it has to be reached through this array: fgSwingArrive loads it as
 * 0x10($s2) off the register holding &gFgSwingStage[0], which only an address
 * expressed against the same symbol can become -- as a separate
 * `extern s32 D_801F6138` that function is 270 words against 267. Whether the
 * original was a longer array or a struct of {s32[4]; s32} the codegen does
 * not say (both spellings are byte-identical). Nothing shows the word after
 * it, sMenuItemCount, to belong to the same object, so that one stays a scalar. (menu.c) */
extern s32 gFgSwingStage[5];
extern ScreenSpr gHighlightB;
extern s32 gMenuCursorX;
extern s32 gMenuCursorY;
extern u8 D_801F6408[0x28];
extern s32 gMenuFadeAlpha;

/* A table of actor pointers: drawScene walks it after the three lists
 * below (five files). */
extern Actor *gFgObjs[];

#endif /* MENU_H */
