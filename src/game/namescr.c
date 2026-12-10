/*
 * vram 0x80118B70-0x8011AB30 (0x1FC0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 7: 0x80100A70-0x80100C30. First literal 0x80100A94 (= pair +
 * 0x24), last one referenced from this text range 0x80100C20. Nothing
 * outside 0x80118B70-0x8011AB30 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100A70, 0x80100C24): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x80100C24 to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80118B70 -- FILL, the "tcstok._" words described as options.c's upper seam.
 *
 * UPPER boundary 0x8011AB30 -- FILL. jr $ra at 0x8011AB1C, delay slot 0x8011AB20, then three words at
 * 0x8011AB24 -- 0x24350000 0x00000400 0x00000301, i.e. "$5" and then two
 * small non-instruction words: the tail of an ".idata$5" section name.
 */
#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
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
#include "title.h"
#include "wind.h"
#include "string.h"

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/game/menu.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* An actor's graphics chain as src/game/menu.c spells it, down to the
 * flags fgObjCreate sets for a translucent model. */

/* The front-end state record and its menu items, as src/game/menu.c
 * recovered them. An item's unk0C is called when the state is left. */

/* The save slot, level record and level best-time record as
 * src/game/game.c recovered them; see the comments there. */

extern Level     gLevels[];
extern LevelBest gBestTimes[];
extern u8  D_80092030[];
extern u8  D_800B7830[];
extern ScreenSpr gMenuCursor;
/* Four per-item floats, an array: slotSelUpdate and titleUpdate store
 * gBannerSpin[arg1->cur - 1] (%lo(D_801E6610) off cur * 4). */
/* THIS OBJECT'S DATA, defined here (notes/code_80118B70_DATA.md).
 *
 * .data, vram 0x801E66C0..0x801E6730, in the ROM's order: 16-aligned behind
 * "f_it" debris; flush against levplat.c's first word above (the seam
 * is the 16-byte boundary and the two objects' references, which do not
 * overlap). The name-entry screen's alphabet, then the three glyphs it
 * draws for its end, rub-out and space keys. */
static char gNameChars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!?:-1234567890'.,*@ @$@\243";
static char gNameGlyphRubOut[] = "\202";
static char gNameGlyphSpace[] = "\201";
static char gNameGlyphEnd[] = "\200";
/* The name bytes copied into a best-time record, read with lbu: three are
 * used, and difficultyUpdate's entry clears four (memFill(.., 0, 4)). */
static u8 gNameBuf[4] = { 0, 0, 0, 0 };
static u32 gNameCursor = 0;
static u32 gNameRows = 5;
static u32 gNameGridX = 70;
static u32 gNameGridY = 80;
static u32 gNameTextX = 140;
static u32 gNameTextY = 180;
static s32 gNameStickDelay = 0;
static s32 gDifficultyChosen = 0;
static s32 gNameDone = 0;
/* UNKNOWN: a word holding -30 that nothing references; s32 is the smallest
 * declaration that keeps gDifficultyNoteAlpha in place, not a recovered type. */
static s32 D_801E6728 = -30;
/* The alpha of the difficulty screen's "BONUS LEVELS CLOSED" line
 * (difficultyUpdate). */
static s32 gDifficultyNoteAlpha = 0;

/* .bss: vram 0x801F7D34, this one word. The four bytes in front of it, from
 * options.c's end at 0x801F7D2C's 16-byte boundary, are referenced by
 * nothing and are not claimed. */
static u32 gNameCols;

/* Menu text, one pointer per language. */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

void func_8010E558(void);
void menuFadeOpen(void);
void fgSwingInit(s32 n);
void killTitle(void);
void actContGame(void);
void cheatStart(s32 arg0);
void fgSwingLeave(s32 arg0);
void menuFadeClose(void);
void fgSwingLeaveInit(s32 n);
void fgSwingArrive(s32 n);
s32  menuNavigate(MenuInput *input, State *state);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
s32  difficultyUpdate(MenuInput *arg0, State *arg1);
s32  nameScrUpdate(MenuInput *arg0, State *arg1);
void pauseMenuUpdate(void);
s32  abs(s32 x);
/* nameScrExit passes it its own two arguments ($a0/$a1 reloaded from
 * $s0/$s1 before the jal). It was declared without a prototype while its
 * definition said (void) (owner ruling 2026-12-01); it is a state handler,
 * slot 3 of the front end's state 12, and its definition now takes the two
 * arguments every handler is called with, byte-identical, so the call has a
 * prototype. */
s32  timeTrialStart(MenuInput *arg0, State *arg1);

s32 initNameScr(MenuInput *arg0, State *arg1) {
    gMenuActive = 1;
    menuFadeOpen();
    textSetFont(0);
    gNameCols = strlen(gNameChars) / gNameRows;
    gNameCursor = 0;
    gNameDone = 0;
    fgObjCreate("titleboxb.ndo", 0.0f, -38.0f, 400.0f, 0.1f, 0.0f, 3.14f, 2.0f, 3.8f, 1.0f, 0xFF);
    fgObjCreate("titleboxbf.ndo", 0.0f, -38.0f, 400.0f, 0.1f, 0.0f, 3.14f, 2.0f, 3.8f, 1.0f, 100);
    fgSwingInit(2);
    memFill(gNameBuf, 0, 4);
    startDrawing("initnamescr");
    nameScrUpdate(arg0, arg1);
    return 1;
}

/* Resets the four floats and puts up the two "newwave" actors, then goes on
 * as difficultyUpdate in state 6. The ROM reads gBannerSpin[0] back once, just
 * after zeroing it, and keeps it in $f22 across both fgObjCreate calls,
 * so it is a local. */
s32 difficultyInit(MenuInput *arg0, State *arg1) {
    f32 x;

    gMenuReady = 0;
    menuFadeOpen();
    textSetFont(0);
    gBannerSpin[0] = 0.0f;
    gBannerSpin[1] = 0.0f;
    gBannerSpin[2] = 0.0f;
    gBannerSpin[3] = 0.0f;
    x = gBannerSpin[0];
    fgObjCreate("newwave.ndo", x, -30.0f, 400.0f, 0.1f, x, 3.14f, 1.0f, 1.0f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[0], 4);
    animPlay(gFgObjs[0], 0, 1, 1, 1.0f);
    gFgObjs[0]->model->root->flags.h.h32 |= 2;
    fgObjCreate("newwave.ndo", x, 25.0f, 400.0f, 0.1f, x, 3.14f, 1.0f, 1.0f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[1], 4);
    animPlay(gFgObjs[1], 0, 1, 1, 0.9f);
    gFgObjs[1]->model->root->flags.h.h32 |= 2;
    gDifficultyChosen = 0;
    arg1->cur = 1;
    fgSwingInit(2);
    gFgSwingDir[0] = 1;
    gFgSwingDir[1] = 3;
    gFgSwingDir[2] = 0;
    gFgSwingDir[3] = 2;
    arg0->code = 6;
    difficultyUpdate(arg0, arg1);
    return 1;
}

/* strncmp reduced to equal / not equal: 1 at the first differing byte, 0 if
 * the strings agree up to a terminator or for n bytes. */
static s32 strNotEqualN(u8 *a, u8 *b, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        if (a[i] != b[i]) {
            return 1;
        }
        if (a[i] == 0) {
            return 0;
        }
    }
    return 0;
}

/* Copies the three name bytes at gNameBuf into gInitials and into the
 * current save slot, then saveRecordSlot(0) and level 0x2E. __inline and not
 * static: the ROM has this body out of line here and again inside
 * difficultyExit, and -O2 does not inline on its own. */
__inline void actStNg(void) {
    killTitle();
    stopDrawing("actstng");
    gameInitNew();
    gSaveSlots[gSaveSlotIndex].unk00 = gInitials[0] = gNameBuf[0];
    gSaveSlots[gSaveSlotIndex].unk01 = gInitials[1] = gNameBuf[1];
    gSaveSlots[gSaveSlotIndex].unk02 = gInitials[2] = gNameBuf[2];
    saveRecordSlot(0);
    stNewLevel(0x2E);
}

/* The two-choice screen difficultyInit sets up, drawn and run every frame:
 * the heading, a line whose alpha gDifficultyNoteAlpha rises while choice 0 is
 * selected and falls otherwise, and the two choices, the selected one at
 * full size and pulsing; the two banners sway. Input 5 backs out; input 4
 * clears the current save slot and sets its unk11 to the choice.
 *
 * The frame has eight bytes, 0x30..0x38($sp), that no instruction touches.
 * They were carried as an unused `char buf[2]` until the messages became rows
 * of their tables (D_801EADB0[0], [1], [4]; D_801EADF8[10], [14]; see
 * src/game/messages.c). With those rows, cc1 leaves the slot itself, for an
 * address pseudo, and the local is gone (byte-identical; it was the only
 * spelling that matched while each row was a symbol of its own).
 *
 * The switch is on a signed value and has a third case: the ROM tests
 * `cur == 1`, then `cur < 2` (slti) to leave, then `cur != 0`. That is the
 * decision tree of three labels with 1 in the middle -- two labels give
 * `beq 0 / beq 1` with no range test -- and the `bnez` behind the range test
 * is only needed when the index can be negative. The third label does
 * nothing; any value above 1 compiles to the same bytes, so the 2 is not
 * recovered, only that a label was there. */
s32 difficultyUpdate(MenuInput *arg0, State *arg1) {
    textSetFont(1);
    textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[10][gGameState[0].language], 1);
    textPrint(gFgSwingAmp[0] + 160.0f, 190, 0xFF, 0xFF, 0xFF, gDifficultyNoteAlpha, 1.0f, 1.0f, 1, D_801EADF8[14][gGameState[0].language], 1);
    if (arg1->cur == 0) {
        gDifficultyNoteAlpha = MIN(gDifficultyNoteAlpha + 30, 255);
    } else {
        gDifficultyNoteAlpha = MAX(gDifficultyNoteAlpha - 30, 0);
    }
    textSetFont(0);
    textPrint(160, 30.0f - gFgSwingAmp[0], 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, 1, D_801EADB0[4][gGameState[0].language], 1);
    textPrint(gFgSwingAmp[1] + 160.0f, 100, 0xFF, 0xFF, 0xFF,
                  (arg1->cur == 0) ? sinf(gMenuTimer * 0.65) * 90.0f + 128.0f + 38.0f : 0xFF,
                  (arg1->cur != 0) ? 0.8f : 1.0f, (arg1->cur != 0) ? 0.8f : 1.0f, 1,
                  D_801EADB0[0][gGameState[0].language], 1);
    textPrint(160.0f - gFgSwingAmp[0], 139, 0xFF, 0xFF, 0xFF,
                  (arg1->cur == 1) ? sinf(gMenuTimer * 0.65) * 90.0f + 128.0f + 38.0f : 0xFF,
                  (arg1->cur != 1) ? 0.8f : 1.0f, (arg1->cur != 1) ? 0.8f : 1.0f, 1,
                  D_801EADB0[1][gGameState[0].language], 1);
    if (gMenuFadeDone != 0) {
        menuNavigate(arg0, arg1);
    }
    gFgObjs[0]->rot.x = gBannerSpin[1];
    gFgObjs[0]->rot.y = sinf(gMenuTimer * 0.2) * 0.1 + 3.14;
    gFgObjs[0]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
    gFgObjs[1]->rot.x = gBannerSpin[0];
    gFgObjs[1]->rot.y = sinf(gMenuTimer * 0.3) * 0.1 + 3.14;
    gFgObjs[1]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
    if (arg0->code == 0 || arg0->code == 1) {
        gBannerSpin[arg1->cur] = 6.28f;
    }
    gBannerSpin[0] *= 0.9;
    gBannerSpin[1] *= 0.9;
    gBannerSpin[2] *= 0.9;
    gBannerSpin[3] *= 0.9;
    if (arg0->code == 5) {
        gMenuNextState = 5;
        gDifficultyChosen = 0;
        menuFadeClose();
        fgSwingLeaveInit(2);
        return 1;
    }
    if (arg0->code == 4) {
        if (gMenuFadeDir == 1 && gMenuFadeDone == 0) {
            return 0;
        }
        switch (arg1->cur) {
        case 0:
            memZero(&gSaveSlots[gSaveSlotIndex], 0x1C);
            gSaveSlots[gSaveSlotIndex].unk11 = 0;
            gDifficultyChosen = 1;
            gMenuExitFade = 1;
            break;
        case 1:
            memZero(&gSaveSlots[gSaveSlotIndex], 0x1C);
            gSaveSlots[gSaveSlotIndex].unk11 = 1;
            gDifficultyChosen = 1;
            gMenuExitFade = 1;
            break;
        case 2:
            break;
        }
        fgSwingLeaveInit(2);
        menuFadeClose();
        return 1;
    }
    fgSwingArrive(2);
    return 0;
}

/* The name entry screen, drawn and run every frame: the heading (unless the
 * save slot is in state 2), the two swaying boxes fading in, the grid of
 * gNameRows rows by gNameCols characters out of gNameChars with the one
 * under the cursor half as large again, the name so far, and a prompt. The
 * stick moves the cursor (gNameCursor, skipping '@' cells, with a seven-frame
 * repeat delay in gNameStickDelay); one button deletes; the other takes the
 * cell: '$' deletes, 0xA3 ends, anything else is appended, and the third
 * character moves the cursor to the last cell.
 *
 * What the ROM decided:
 *  - `buf` is a 20-byte array initialised from "M" inside the loop body: the
 *    ROM copies the literal's two bytes and clears the other 0x12 with
 *    memset (memFill) on every pass, 0x80119C84..0x80119CA8.
 *  - the '@' cell is `memcpy(buf, " ", strlen(" "))` like the other three:
 *    the ROM loads the byte out of the literal " " (lbu at 0x80119D70)
 *    where an assignment of ' ' would be an immediate.
 *  - the second '@' skip of each direction stands BEHIND the if/else, not in
 *    its else-arm: the first arm's loop falls into it (j at 0x8011A1E8).
 *  - the append stores the terminator at strlen + 1, AFTER the character
 *    has made the string one longer (0x8011A618..0x8011A628): with two
 *    characters in, the third's terminator lands on gNameCursor's first
 *    byte, which the next statement rewrites.
 *  - the grid's cell positions go to float as UNSIGNED (cvt.d.w, a 2^32
 *    correction, cvt.s.d), and the row and column tests are sltu.
 *    gNameTextY is u32 by its own conversion at 0x80119F54. For the rest
 *    the ROM asks only that one side be unsigned -- the six words from
 *    gNameCursor or the loop counters; the globals are a CHOICE.
 *  - abs() and not a written-out test: bltzl / negu in place
 *    (0x8011A0FC) is the built-in's single insn. */
s32 nameScrUpdate(MenuInput *arg0, State *arg1) {
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    f32 scale;

    fgSwingArrive(2);
    textSetFont(1);
    n = 0;
    if (gSaveSlots[gSaveSlotIndex].unk11 != 2) {
        textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[10][gGameState[0].language], 1);
    }
    textSetFont(0);
    pauseMenuUpdate();
    gFgObjs[0]->pos.x = 0.0f;
    gFgObjs[1]->pos.x = 0.0f;
    gFgObjs[0]->pos.y = -38.0f;
    gFgObjs[1]->pos.y = -38.0f;
    gFgObjs[0]->rot.x = 0.0f;
    gFgObjs[1]->rot.x = 0.0f;
    gFgObjs[0]->rot.y = 0.0f;
    gFgObjs[1]->rot.y = 0.0f;
    gFgObjs[0]->rot.z = sinf(gMenuTimer / 7.0f) * 0.05 + 3.14;
    gFgObjs[1]->rot.z = sinf(gMenuTimer / 7.0f) * 0.05 + 3.14;
    gFgObjs[0]->alpha = (gFgSwingStage[4] < 2)
        ? (((111.0f - gFgSwingAmp[0]) * 255.0f / 110.0f > 255.0f)
            ? 0xFF
            : (((110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f < 0) ? 0 : (110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f))
        : 0xFF;
    gFgObjs[1]->alpha = (gFgSwingStage[4] < 2)
        ? (((111.0f - gFgSwingAmp[0]) * 255.0f / 110.0f > 255.0f)
            ? 0x7F
            : (((110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f < 0) ? 0 : (110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f / 2.0f))
        : 0x7F;
    for (k = 0; k < D_801EC860; k++) {
        eulerToQuat(&gFgObjs[k]->orient, &gFgObjs[k]->rot.x);
    }
    for (i = 0; i < gNameRows; i++) {
        for (j = 0; j < gNameCols; j++) {
            char buf[20] = "M";

            buf[0] = gNameChars[n];
            scale = 0.8f;
            switch (gNameChars[n]) {
            case '$':
                memcpy(buf, gNameGlyphRubOut, strlen(gNameGlyphRubOut));
                break;
            case 0xA3:
                memcpy(buf, gNameGlyphEnd, strlen(gNameGlyphEnd));
                break;
            case ' ':
                memcpy(buf, gNameGlyphSpace, strlen(gNameGlyphSpace));
                break;
            case '@':
                memcpy(buf, " ", strlen(" "));
                break;
            }
            if (n == gNameCursor) {
                scale *= 1.5;
            }
            if (i & 1) {
                textPrint((gNameGridX + j * 20) - gFgSwingAmp[1], gNameGridY + i * 20, 0xFF, 0xFF, 0xFF, 0xFF, scale, scale, 1, buf, 1);
            } else {
                textPrint((gNameGridX + j * 20) + gFgSwingAmp[1], gNameGridY + i * 20, 0xFF, 0xFF, 0xFF, 0xFF, scale, scale, 1, buf, 1);
            }
            if (n == gNameCursor) {
                gMenuCursor.x -= (gMenuCursor.x - (gNameGridX + j * 20 - 10)) / 4.0f;
                gMenuCursor.y -= (gMenuCursor.y - (gNameGridY + i * 20 - 10)) / 4.0f;
            }
            n++;
        }
    }
    textPrint(gNameTextX, gNameTextY + gFgSwingAmp[0], 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, gNameBuf, 0);
    if (gSaveSlots[gSaveSlotIndex].unk11 == 2) {
        textPrint(160, 30.0f - gFgSwingAmp[1] / 2.0f, 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, 1, D_801EAD20[10][gGameState[0].language], 1);
    } else {
        textPrint(160, 30.0f - gFgSwingAmp[1] / 2.0f, 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, 1, D_801EAD20[3][gGameState[0].language], 1);
    }
    if (abs(gPads[gPadPort].stickX) > 20 && gNameStickDelay == 0) {
        sfxPlay(0xD4, 100, 0x80, 0x80);
        if (gPads[gPadPort].stickX > 0) {
            if (gNameCursor % gNameCols == gNameCols - 1) {
                gNameCursor -= 9;
            } else {
                gNameCursor++;
            }
            while (gNameChars[gNameCursor] == '@') {
                gNameCursor++;
            }
        } else {
            if (gNameCursor % gNameCols == 0) {
                gNameCursor += 9;
            } else {
                gNameCursor--;
            }
        }
        while (gNameChars[gNameCursor] == '@') {
            gNameCursor--;
        }
        gNameStickDelay = 7;
    }
    if (abs(gPads[gPadPort].stickY) > 20 && gNameStickDelay == 0) {
        sfxPlay(0xD4, 100, 0x80, 0x80);
        if (gPads[gPadPort].stickY > 0) {
            if (gNameCursor >= gNameCols) {
                gNameCursor -= gNameCols;
            } else {
                gNameCursor += 40;
            }
            while (gNameChars[gNameCursor] == '@') {
                gNameCursor -= gNameCols;
            }
        } else {
            if (gNameCursor >= strlen(gNameChars) - gNameCols) {
                gNameCursor -= 40;
            } else {
                gNameCursor += gNameCols;
            }
        }
        while (gNameChars[gNameCursor] == '@') {
            gNameCursor++;
        }
        gNameStickDelay = 7;
    }
    if ((gMenuFadeDone != 0 || gMenuFadeDir != 1) && gMenuReady != 0) {
        if (gPads[gPadPort].pressed[2] != 0 && strlen(gNameBuf) != 0) {
            gNameBuf[strlen(gNameBuf) - 1] = 0;
            sfxPlay(0xD9, 100, 0x80, 0x80);
        }
    }
    if (gMenuReady != 0 && gPads[gPadPort].pressed[0] != 0 && gNameDone == 0) {
        sfxPlay(0xD8, 100, 0x80, 0x80);
        if (gNameChars[gNameCursor] == '$') {
            if (strlen(gNameBuf) != 0) {
                gNameBuf[strlen(gNameBuf) - 1] = 0;
            }
        } else if (gNameChars[gNameCursor] == 0xA3) {
            menuFadeClose();
            gMenuNextState = 10;
            fgSwingLeaveInit(2);
            gNameDone = 1;
            return 1;
        } else {
            if (strlen(gNameBuf) < 3) {
                gNameBuf[strlen(gNameBuf)] = gNameChars[gNameCursor];
                gNameBuf[strlen(gNameBuf) + 1] = 0;
                if (strlen(gNameBuf) == 3) {
                    gNameCursor = strlen(gNameChars) - 1;
                }
            } else {
                gNameCursor = strlen(gNameChars) - 1;
            }
        }
    }
    if (gNameStickDelay != 0) {
        gNameStickDelay--;
    }
    if (arg0->code == 5) {
        if (gMenuNextState != 2) {
            sfxPlay(0xD9, 100, 0x80, 0x80);
            gMenuNextState = 2;
            menuFadeClose();
            fgSwingLeaveInit(2);
            return 1;
        }
    }
    return 0;
}

/* On leaving the fade with gMenuFadeDone set, a save slot in state 2 writes the
 * name into the current level's best-time record and saves before going on
 * as timeTrialStart. */
s32 nameScrExit(MenuInput *arg0, State *arg1) {
    if (gMenuFadeDone == 0) {
        fgSwingLeave(2);
        nameScrUpdate(arg0, arg1);
        func_8010E558();
        return 0;
    }
    fgObjsFree();
    if (gSaveSlots[gSaveSlotIndex].unk11 == 2) {
        gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[0] = gNameBuf[0];
        gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[1] = gNameBuf[1];
        gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[2] = gNameBuf[2];
        saveStoreTimes();
        saveStoreChecksums();
        timeTrialStart(arg0, arg1);
    }
    return 1;
}

/* As timeTrialStart (menu.c), clearing D_801EC7A7 first and going
 * on through actContGame. */
s32 contGameStart(void) {
    if (gMenuFadeDone == 0) {
        func_8010E558();
        return 0;
    }
    D_801EC7A7 = 0;
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 300;
    gGameState[0].fadeTarget = 300;
    screenFadeUpdate();
    memFill(D_80092030, 0, 0x25800);
    memFill(D_800B7830, 0, 0x25800);
    actContGame();
    return 1;
}

/* As timeTrialStart (menu.c), into game mode 2. */
s32 levelSelectStart(void) {
    if (gMenuFadeDone == 0) {
        func_8010E558();
        return 0;
    }
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 300;
    gGameState[0].fadeTarget = 300;
    screenFadeUpdate();
    memFill(D_80092030, 0, 0x25800);
    memFill(D_800B7830, 0, 0x25800);
    cheatStart(2);
    return 1;
}

/* With gMenuFadeDone set and gDifficultyChosen set, resets the fade and both frame
 * buffers as levelSelectStart does and then calls actStNg (inlined). */
s32 difficultyExit(MenuInput *arg0, State *arg1) {
    if (gMenuFadeDone == 0) {
        difficultyUpdate(arg0, arg1);
        fgSwingLeave(2);
        if (gDifficultyChosen != 0) {
            gMenuExitFade = 1;
        }
        return 0;
    }
    fgObjsFree();
    if (gDifficultyChosen != 0) {
        fadeSetRgb(0, 0, 0);
        gGameState[0].fade = 300;
        gGameState[0].fadeTarget = 300;
        screenFadeUpdate();
        memFill(D_80092030, 0, 0x25800);
        memFill(D_800B7830, 0, 0x25800);
        actStNg();
    }
    return 1;
}
