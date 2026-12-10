/*
 * vram 0x80112830-0x80114740 (0x1F10 bytes, 6 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 4: 0x80100400-0x80100600. First literal 0x80100424 (= pair +
 * 0x24), last one referenced from this text range 0x801005DC. Nothing
 * outside 0x80112830-0x80114740 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100400, 0x801005F8): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x801005F8 to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80112830 -- FILL, the 0x0A00CCA8 word described as slotsel.c's upper seam.
 *
 * UPPER boundary 0x80114740 -- FILL. jr $ra at 0x80114730, delay slot 0x80114734, then two words at
 * 0x80114738 reading "ength.__" -- the tail of _tcslen/wcslen next to
 * __imp_.
 */
#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "camera.h"
#include "cheat.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "lzss.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "messages.h"
#include "objbank.h"
#include "platform.h"
#include "records.h"
#include "savegame.h"
#include "screen.h"
#include "slotsel.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* The object's .bss, 0x801F69D0..0x801F6C8C (notes/code_80112830_DATA.md),
 * ahead of include/title.h, which declares the global (the header's .bss
 * rule). */
static ScreenSpr D_801F69D0[6];
/* Written here and by slotsel.c. */
s32 gMenuCallOnLeave;

#include "title.h"


/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/game/menu.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The front-end state record and its menu items, as src/game/menu.c
 * recovered them. An item's unk0C is called when the state is left. */

/* The actor's graphics chain, src/game/menu.c's spelling of it. */

/* The save slot as src/game/game.c recovered it. */

extern u8       D_80092030[];
extern u8       D_800B7830[];
static s32      sTitleBannerXOff;
static u8       sDemoIndex;
extern u8       D_801F1CD4[0x10];
extern ScreenSpr     gMenuCursor;

void setFlythru(void);
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void cheatThrow(s32 arg0, s32 arg1);

void titleEnter(void) {
    textSetFont(TEXT_FONT_BIG);
    gDemoMode = 0;
    sprListInit();
    if (gMenuCursor.tiles == NULL) {
        screenObjAdd(&gMenuCursor, "glob01.bmp", 0x69, 0x3C, 0, 1);
        gMenuCursor.frames = D_801F1CD4;
        gMenuCursor.belowText = 0;
    }
    gMenuActive = 1;
    gTextScale = 1.0f;
}

/* Sets up the title screen: four "newwave.ndo" banners built by hand (the
 * calls fgObjCreate makes, with a name of their own for the allocation and
 * no quaternion pass), the glove as the fifth foreground actor, and the four
 * swing slots. The banners are shifted sideways by sTitleBannerXOff. */
s32 initTitleWait(MenuInput *input, State *state) {
    menuFadeOpen();
    gMenuActive = 1;
    state->cur = 1;
    gFgSwingStage[4] = 1;
    gFgSwingDir[0] = 1;
    gFgSwingDir[1] = 2;
    gFgSwingDir[2] = 0;
    gFgSwingDir[3] = 3;
    gBannerSpin[0] = 0.0f;
    gBannerSpin[1] = 0.0f;
    gBannerSpin[2] = 0.0f;
    gBannerSpin[3] = 0.0f;
    gFgObjs[0] = jalloc(0xE4, 1, "TitA1");
    actorLoadModel(gFgObjs[0], "newwave.ndo", -15.0f, -30.0f, 400.0f, 0);
    gFgObjs[0]->rot.z = 3.14f;
    gFgObjs[0]->rot.y = 0.0f;
    gFgObjs[0]->rot.x = -0.2f;
    gFgObjs[0]->alpha = 0xFF;
    gFgObjs[0]->model->root->flags.h.h32 |= 2;
    actorAllocParts(gFgObjs[0], 4);
    animPlay(gFgObjs[0], 0, 1, 1, 1.0f);
    gFgObjs[1] = jalloc(0xE4, 1, "TitA1");
    actorLoadModel(gFgObjs[1], "newwave.ndo", -15.0f, 35.0f, 400.0f, 0);
    gFgObjs[1]->rot.z = 3.14f;
    gFgObjs[1]->rot.y = 0.0f;
    gFgObjs[1]->rot.x = -0.2f;
    gFgObjs[1]->scale.y = 0.6f;
    gFgObjs[1]->alpha = 0xFF;
    gFgObjs[1]->model->root->flags.h.h32 |= 2;
    actorAllocParts(gFgObjs[1], 4);
    animPlay(gFgObjs[1], 0, 1, 1, 0.8f);
    gFgObjs[2] = jalloc(0xE4, 1, "TitA1");
    actorLoadModel(gFgObjs[2], "newwave.ndo", -15.0f, 95.0f, 400.0f, 0);
    gFgObjs[2]->rot.z = 3.14f;
    gFgObjs[2]->rot.y = 0.0f;
    gFgObjs[2]->alpha = 0xFF;
    gFgObjs[2]->model->root->flags.h.h32 |= 2;
    actorAllocParts(gFgObjs[2], 4);
    animPlay(gFgObjs[2], 0, 1, 1, 1.1f);
    gFgObjs[3] = jalloc(0xE4, 1, "TitA1");
    actorLoadModel(gFgObjs[3], "newwave.ndo", -15.0f, -90.0f, 400.0f, 0);
    gFgObjs[3]->rot.z = 3.14f;
    gFgObjs[3]->rot.y = 0.0f;
    gFgObjs[3]->alpha = 0xFF;
    gFgObjs[3]->model->root->flags.h.h32 |= 2;
    actorAllocParts(gFgObjs[3], 4);
    animPlay(gFgObjs[3], 0, 1, 1, 1.1f);
    D_801EC860 = 4;
    fgObjCreate("newglove.ndo", 325.0f, 396.0f, 550.0f, 0.0f, 3.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[4], 4);
    animPlay(gFgObjs[4], 0, 0, 0, 1.0f);
    animPlay(gFgObjs[4], 3, 0, 1, 1.0f);
    animPlay(gFgObjs[4], 2, 1, 1, 1.0f);
    gFgObjs[0]->pos.x += sTitleBannerXOff;
    gFgObjs[1]->pos.x += sTitleBannerXOff;
    gFgObjs[2]->pos.x += sTitleBannerXOff;
    gFgObjs[3]->pos.x += sTitleBannerXOff;
    fgSwingInit(4);
    gMenuCursorXOff = 0.0f;
    titleUpdate(input, state);
    menuFadeOpen();
    startDrawing("inittitlewait");
    return 1;
}

s32 titleExit(MenuInput *input, State *state) {
    if (gMenuFadeDone == 0) {
        fgSwingLeave(4);
        if (gMenuNextState == MENU_LEVELSEL || gMenuNextState == MENU_TIMETRIAL) {
            gMenuExitFade = 1;
        }
        menuFadeWait();
        titleUpdate(input, state);
        return 0;
    }
    /* Nested, not one && chain: fold would merge the 3 and 4 tests into a
     * range check, and the ROM compares 3, 4 and 2 one at a time. */
    if (gMenuNextState != MENU_OPTIONS) {
        if (gMenuNextState != MENU_RECORDS) {
            if (gMenuNextState != MENU_SLOTS) {
                stopDrawing("donttitleweair");
                memFill(D_80092030, 0, 0x25800);
                memFill(D_800B7830, 0, 0x25800);
            }
        }
    }
    fgObjsFree();
    gMenuActive = 1;
    if (state->items[state->cur].onLeave != NULL && gMenuCallOnLeave != 0) {
        state->items[state->cur].onLeave();
        return 0;
    }
    return 1;
}

s32 titleStartSway(MenuInput *input, State *state) {
    titleUpdate(input, state);
    gBannerSwayOff = 0;
    return 1;
}

/* The title menu's per-frame draw and input: the four entries, the banners'
 * sway, the idle timeout into the demo.
 *
 * ASSEMBLER RULES: byte-exact only with tools/fixup_asm.py's passes 0c and
 * 0d.  At each of the four selected-entry alphas cc1 writes
 *     bc1fl / mul.s A (annulled slot) / j / mul.s B (slot) / $L: mul.s C
 * and the ROM has
 *     mul A / bc1fl / nop / NOP / mul B / j / nop / $L: NOP / mul C
 * The first is pass 0c's pad behind the emptied `bc1fl` slot (0x801137E8,
 * 0x801139C8, 0x80113BAC, 0x80113D90), the second pass 0d's pad behind the
 * multiply hoisted out of the `j` (0x801137F8, 0x801139D8, 0x80113BBC,
 * 0x80113DA0).  Without either the function is 1409 instructions for 1417;
 * with pass 0c alone, 1413.
 *
 * What the ROM decided (each measured with the tool as it stands, LCS/1417):
 *  - the selected entry's brightness is `sTitleItemBright[i] / 255` in all four
 *    arms, not `[0]`..`[3]`: 1374 against 1124. cse folds the index inside
 *    each `if (i == k)` (the ROM's absolute `lw %lo(sTitleItemBright + 4k)`), but
 *    the address pseudos they leave behind are loop.c movables: with them
 *    sTitleItemBright's address has savings 5 and life 5, which at the threshold
 *    it meets (61 less 3 for each of the four moved before it) is
 *    49 * 25 = 1225 against the loop's 1191 insns, so it is moved and the
 *    clamps get the walking pointer in $s5. With constant indices it has
 *    savings 2 and stays. One more move is also what keeps 3.14 in the loop
 *    (life 88 at threshold 10 or 13); it is then loaded there into $f20,
 *    and the 0.0f sits in $s7 (`mtc1 $s7,$f14` at every compare with zero),
 *    as the ROM has both. (.loop: "Insn 447: regno 252 (life 5), move-insn
 *    savings 5 moved", "Insn 2611: regno 1192 (life 88) ... not desirable".)
 *  - every entry's y is `i * 35 + K` (53, 63, 73, 83), in the dim arms too:
 *    1382 against 1374 with the literals 53/98/143/188 there. In the dim
 *    arms cse folds all four sums to constants in pseudos. loop.c moves the
 *    first two out of the loop (life 79 at thresholds 43 and 19), where they
 *    get no register and are rebuilt at the call, last (`addiu $a1,$zero,
 *    0x35` at 0x8011335C, 0x62 at 0x80113480); by the last two the
 *    threshold is 13 (79 * 13 < 1191) and they stay where the sum was
 *    computed, ahead of the alpha (0x801134EC, 0x80113614). A literal is
 *    loaded last in all four. In the lit arms cse has lost `i` by then (its
 *    path is ten branches long) and the sum is the ROM's
 *    `addiu $a1,$t0,K` off the i * 35 induction variable.
 *  - the two clamps test `sTitleItemBrightTarget[i] < sTitleItemBright[i]` and `>` with the
 *    target on the left: 1395 against 1382. The later of the two loads is
 *    the giv loop.c reduces first, and the ROM steps sTitleItemBright's pointer
 *    ahead of sTitleItemBrightTarget's (0x801140E8, 0x80114108).
 *  - both clamps have an `else` that stores the target, so the second undoes
 *    the first's step: the ROM's own logic.
 *  - `state->cur > 0` is a signed test (blez at 0x801143A8), as
 *    optionsUpdate's and difficultyUpdate's are.
 *  - D_801F69D0 is six ScreenSpr directly ahead of gMenuCallOnLeave (0x801F69D0 +
 *    6 * 0x74 = 0x801F6C88); the ROM walks their unk0C from 0x801F69DC in
 *    steps of 0x74. Nothing else in the ROM references them.
 *  - the cursor's easing in the `else` of `gMenuFadeDone != 0` is the head of
 *    menuNavigate (src/game/menu.c) written out again.
 *  - D_801E7584 is gGameState[0].exitFlags and D_801FB108 is
 *    gPads[4].pressed[2] (notes/reconcile/BLOCKERS.md). */
/* THIS OBJECT'S .data, vram 0x801E65C0..0x801E662D (ROM 0xE75C0..0xE762D),
 * in the ROM's order: 16-aligned; it ends with the u8 sDemoIndex, and "amb"
 * debris follows from 0x801E662D. notes/code_80112830_DATA.md. gSfxVolume,
 * gMusicVolume, gBannerSwayOff and gBannerSpin are declared in include/title.h (other
 * files use them). */
s32 gSfxVolume = 110;
s32 gMusicVolume = 110;
static s32 sTitleItemBrightTarget[4] = { 255, 127, 127, 127 };
static s32 sTitleItemBright[4] = { 255, 127, 127, 127 };
static f32 D_801E65E8[4] = { 0.2f, 0.01f, 0.01f, 0.01f };
static f32 D_801E65F8[4] = { 0.2f, 0.01f, 0.01f, 0.01f };
s32 gBannerSwayOff = 31;
static s32 sTitleBannerXOff = -40;
/* UNKNOWN: a word holding -110 that no symbol names; it is what
 * gBannerSpin[cur - 1] reads for cur 0 (0x801E6610, which slotSelUpdate and
 * titleUpdate form as gBannerSpin - 4), if that ever happens. s32 by its
 * value; not a recovered type. */
static s32 D_801E6610 = -110;
f32 gBannerSpin[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
static u8 sTitleTextR = 0xFF;
static u8 sTitleTextG = 0xFF;
static u8 sTitleTextB = 0xFF;
static s32 sTitleIdleTimer = 600;
static u8 sDemoIndex = 0;

void menuCameraOrbitUpdate(void);
void profDraw(void);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
f32  sinf(f32 x);

#define ABS(x) ((x) > 0 ? (x) : -(x))
#define FADE(x, full) \
    ((gFgSwingStage[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? (full) \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f)) \
        : (full))
#define PULSE(k) (sinf(gMenuTimer * (k)) * 90.0f + 128.0f + 38.0f)

s32 titleUpdate(MenuInput *input, State *state) {
    s32 i;
    s32 j;

    gPracticeMode = 0;
    pauseMenuUpdate();
    if (input->code != MENU_INPUT_NONE) {
        sTitleIdleTimer = 600;
    }
    for (i = 0; i < 6; i++) {
        if (D_801F69D0[i].x < 44.0f) {
            D_801F69D0[i].x += 2.0f;
        }
    }
    for (i = 0; i < 4; i++) {
        if (state->cur == i + 1) {
            sTitleItemBrightTarget[i] = 0xFF;
            D_801E65E8[i] = 0.25f;
        } else {
            sTitleItemBrightTarget[i] = 0xB4;
            D_801E65E8[i] = 0.1f;
        }
        if (D_801E65E8[i] < D_801E65F8[i]) {
            if (ABS(D_801E65E8[i] - D_801E65F8[i]) > 0.04) {
                D_801E65F8[i] -= 0.01;
            } else {
                D_801E65F8[i] = D_801E65E8[i];
            }
        }
        if (D_801E65E8[i] > D_801E65F8[i]) {
            if (ABS(D_801E65E8[i] - D_801E65F8[i]) > 0.04) {
                D_801E65F8[i] += 0.01;
            } else {
                D_801E65F8[i] = D_801E65E8[i];
            }
        }
        if (sTitleItemBrightTarget[i] < sTitleItemBright[i]) {
            sTitleItemBright[i] -= 2;
        } else {
            sTitleItemBright[i] = sTitleItemBrightTarget[i];
        }
        if (sTitleItemBrightTarget[i] > sTitleItemBright[i]) {
            sTitleItemBright[i] += 2;
        } else {
            sTitleItemBright[i] = sTitleItemBrightTarget[i];
        }
        if (state->cur != i + 1) {
            if (i == 0) {
                textPrint(gFgSwingAmp[1] + 199.0f, i * 35 + 53, sTitleTextR, sTitleTextG, sTitleTextB, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, D_801EAD20[i][gGameState[0].language], TEXT_ALIGN_CENTER);
            }
            if (i == 1) {
                textPrint(199.0f - gFgSwingAmp[0], i * 35 + 63, sTitleTextR, sTitleTextG, sTitleTextB, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, D_801EAD20[i][gGameState[0].language], TEXT_ALIGN_CENTER);
            }
            if (i == 2) {
                textPrint(gFgSwingAmp[2] + 199.0f, i * 35 + 73, sTitleTextR, sTitleTextG, sTitleTextB, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, D_801EAD20[i][gGameState[0].language], TEXT_ALIGN_CENTER);
            }
            if (i == 3) {
                textPrint(gFgSwingAmp[2] + 199.0f, i * 35 + 83, sTitleTextR, sTitleTextG, sTitleTextB, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, D_801EADB0[MSG_DIFF_TIME_TRIAL][gGameState[0].language], TEXT_ALIGN_CENTER);
            }
        } else {
            if (i == 0) {
                textPrint(gFgSwingAmp[1] + 199.0f, i * 35 + 53, sTitleTextR, sTitleTextG, sTitleTextB, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) * (sTitleItemBright[i] / 255) / 255.0f, 1.0f, 1.0f, TEXT_STATE_NEW, D_801EAD20[i][gGameState[0].language], TEXT_ALIGN_CENTER);
            }
            if (i == 1) {
                textPrint(199.0f - gFgSwingAmp[0], i * 35 + 63, sTitleTextR, sTitleTextG, sTitleTextB, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) * (sTitleItemBright[i] / 255) / 255.0f, 1.0f, 1.0f, TEXT_STATE_NEW, D_801EAD20[i][gGameState[0].language], TEXT_ALIGN_CENTER);
            }
            if (i == 2) {
                textPrint(gFgSwingAmp[2] + 199.0f, i * 35 + 73, sTitleTextR, sTitleTextG, sTitleTextB, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) * (sTitleItemBright[i] / 255) / 255.0f, 1.0f, 1.0f, TEXT_STATE_NEW, D_801EAD20[i][gGameState[0].language], TEXT_ALIGN_CENTER);
            }
            if (i == 3) {
                textPrint(gFgSwingAmp[2] + 199.0f, i * 35 + 83, sTitleTextR, sTitleTextG, sTitleTextB, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) * (sTitleItemBright[i] / 255) / 255.0f, 1.0f, 1.0f, TEXT_STATE_NEW, D_801EADB0[MSG_DIFF_TIME_TRIAL][gGameState[0].language], TEXT_ALIGN_CENTER);
            }
        }
        if (gBannerSwayOff == 0) {
            gFgObjs[0]->rot.x = gBannerSpin[2];
            gFgObjs[0]->rot.y = sinf(gMenuTimer * 0.2) * 0.1 + 3.14;
            gFgObjs[0]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
            gFgObjs[1]->rot.x = gBannerSpin[1];
            gFgObjs[1]->rot.y = sinf(gMenuTimer * 0.3) * 0.1 + 3.14;
            gFgObjs[1]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
            gFgObjs[2]->rot.x = gBannerSpin[0];
            gFgObjs[2]->rot.y = sinf(gMenuTimer * 0.1) * 0.1 + 3.14;
            gFgObjs[2]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
            gFgObjs[3]->rot.x = gBannerSpin[3];
            gFgObjs[3]->rot.y = sinf(gMenuTimer * 0.18) * 0.1 + 3.14;
            gFgObjs[3]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
        }
        for (j = 0; j < D_801EC860; j++) {
            eulerToQuat(&gFgObjs[j]->orient, &gFgObjs[j]->rot.x);
        }
    }
    gMenuCallOnLeave = 1;
    menuCameraOrbitUpdate();
    if (randInt(200) == 15) {
        if (gFgObjs[4]->anim->seg == 2 && gFgObjs[4]->anim->loop != 0) {
            gFgObjs[4]->anim->loop = 0;
            animPlay(gFgObjs[4], 3, 0, 1, 1.0f);
            animPlay(gFgObjs[4], 2, 1, 1, 1.0f);
        }
    }
    sTitleIdleTimer--;
    if (sTitleIdleTimer == 0) {
        gMenuNextState = MENU_DEMO;
        gBannerSwayOff = 31;
        sTitleIdleTimer = 600;
        gSaveSlotIndex = 6;
        gMenuCallOnLeave = 0;
        gMenuExitFade = 1;
        gGameState[0].exitFlags |= 1;
        menuFadeClose();
        return 1;
    }
    if (gPads[4].pressed[2] != 0) {
        gDemoMode++;
        if (gDemoMode >= 3) {
            gDemoMode = 0;
        }
    }
    gFgSwingStage[4] = 1;
    if (gMenuFadeDone != 0) {
        menuNavigate(input, state);
    } else {
        gMenuCursorX = (f32)state->items[state->cur].x + gMenuCursorXOff;
        gMenuCursorY = state->items[state->cur].y;
        gMenuCursor.x -= (gMenuCursor.x - (f32)gMenuCursorX) / 3.0f;
        gMenuCursor.y -= (gMenuCursor.y - (f32)gMenuCursorY) / 3.0f;
    }
    if (state->cur == 0 && !(gCheatsOn & 0x800000)) {
        state->cur = 1;
    }
    if (input->code == MENU_INPUT_DOWN || input->code == MENU_INPUT_UP) {
        if (state->cur > 0) {
            gBannerSpin[state->cur - 1] = 6.28f;
        }
    }
    gBannerSpin[0] *= 0.9;
    gBannerSpin[1] *= 0.9;
    gBannerSpin[2] *= 0.9;
    gBannerSpin[3] *= 0.9;
    if (input->code == MENU_INPUT_SELECT || input->code == MENU_INPUT_BACK) {
        if (gMenuFadeDir == MENU_FADE_CLOSE && gMenuFadeDone == 0) {
            return 0;
        }
        if (gMenuNextState == MENU_LEVELSEL || gMenuNextState == MENU_TIMETRIAL) {
            gMenuExitFade = 1;
            gGameState[0].exitFlags |= 1;
        }
        gMenuExitFade = 0;
        if (state->cur == 2) {
            gMenuExitFade = 1;
        }
        menuFadeClose();
        fgSwingLeaveInit(4);
        gFgObjs[4]->anim->loop = 0;
        animPlay(gFgObjs[4], 1, 0, 0, 0.7f);
        return 1;
    }
    profDraw();
    fgSwingArrive(4);
    return 0;
}

/* cse folds the save-table index to the 6 just stored, as in
 * src/game/menu.c's practiceStart. */
s32 titleDemoStart(MenuInput *input, State *state) {
    stopDrawing("dkr");
    memFill(D_80092030, 0, 0x25800);
    memFill(D_800B7830, 0, 0x25800);
    killTitle();
    gTextScale = 1.0f;
    stopDrawing("dkr");
    gMenuExitFade = 1;
    gSaveSlotIndex = 6;
    gSaveSlots[gSaveSlotIndex].unk11 = 1;
    cheatThrow(0x16, 0);
    gCheatTextTick = 1;
    gameInitNew();
    gDemoMode = 2;
    switch (sDemoIndex) {
    case 0:
        stNewLevel(10);
        break;
    case 1:
        stNewLevel(16);
        break;
    case 2:
        stNewLevel(20);
        break;
    case 3:
        stNewLevel(25);
        break;
    case 4:
        stNewLevel(30);
        break;
    case 5:
        gDemoMode = 0;
        setFlythru();
        break;
    }
    sDemoIndex = (sDemoIndex + 1) % 6;
    return 0;
}
