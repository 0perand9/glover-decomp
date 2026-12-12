/*
 * Name entry (MENU_NAME), the difficulty screen (MENU_DIFFICULTY) and the
 * front end's ways into the game from the save slots: continue
 * (contGameStart -> actContGame), level select (levelSelectStart) and the
 * new game (difficultyExit -> actStNg, "actstng").
 *
 * Entry points: the handlers initNameScr ("initnamescr"), nameScrUpdate,
 * nameScrExit, difficultyInit, difficultyUpdate, difficultyExit,
 * contGameStart and levelSelectStart.
 * Matching notes and the carve's history: notes/matching/namescr.md.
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
#include "namescr.h"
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

/* The "$Revision" pair every source file emits; it must precede all rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

extern Level     gLevels[];
extern LevelBest gBestTimes[];
extern u8  gFramebuffer0[];
extern u8  gFramebuffer1[];
extern f32 sinf(f32);
/* THIS OBJECT'S DATA, defined here (notes/data/namescr.md).
 *
 * .data, vram 0x801E66C0..0x801E6730, in the ROM's order: 16-aligned behind
 * "f_it" debris; flush against levplat.c's first word above (the seam
 * is the 16-byte boundary and the two objects' references, which do not
 * overlap). The name-entry screen's alphabet, then the three glyphs it
 * draws for its end, rub-out and space keys. */
static char sNameChars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!?:-1234567890'.,*@ @$@\243";
static char sNameGlyphRubOut[] = "\202";
static char sNameGlyphSpace[] = "\201";
static char sNameGlyphEnd[] = "\200";
/* The name bytes copied into a best-time record, read with lbu: three are
 * used, and difficultyUpdate's entry clears four (memFill(.., 0, 4)). */
static u8 sNameBuf[4] = { 0, 0, 0, 0 };
static u32 sNameCursor = 0;
static u32 sNameRows = 5;
static u32 sNameGridX = 70;
static u32 sNameGridY = 80;
static u32 sNameTextX = 140;
static u32 sNameTextY = 180;
static s32 sNameStickDelay = 0;
static s32 sDifficultyChosen = 0;
static s32 sNameDone = 0;
/* UNKNOWN: a word holding -30 that nothing references; s32 is the smallest
 * declaration that keeps sDifficultyNoteAlpha in place, not a recovered type. */
static s32 D_801E6728 = -30;
/* The alpha of the difficulty screen's "BONUS LEVELS CLOSED" line
 * (difficultyUpdate). */
static s32 sDifficultyNoteAlpha = 0;

/* .bss: vram 0x801F7D34, this one word. The four bytes in front of it, from
 * options.c's end at 0x801F7D2C's 16-byte boundary, are referenced by
 * nothing and are not claimed. */
static u32 sNameCols;

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

s32  abs(s32 x);

s32 initNameScr(MenuInput *input, State *state) {
    gMenuActive = 1;
    menuFadeOpen();
    textSetFont(TEXT_FONT_BIG);
    sNameCols = strlen(sNameChars) / sNameRows;
    sNameCursor = 0;
    sNameDone = 0;
    fgObjCreate("titleboxb.ndo", 0.0f, -38.0f, 400.0f, 0.1f, 0.0f, 3.14f, 2.0f, 3.8f, 1.0f, 0xFF);
    fgObjCreate("titleboxbf.ndo", 0.0f, -38.0f, 400.0f, 0.1f, 0.0f, 3.14f, 2.0f, 3.8f, 1.0f, 100);
    fgSwingInit(2);
    memFill(sNameBuf, 0, 4);
    startDrawing("initnamescr");
    nameScrUpdate(input, state);
    return 1;
}

/* Puts up the difficulty screen's two banners and goes on as
 * difficultyUpdate. The banners' x and y rotation are gBannerSpin[0] read
 * back once into a local (notes/matching/namescr.md). */
s32 difficultyInit(MenuInput *input, State *state) {
    f32 x;

    gMenuReady = 0;
    menuFadeOpen();
    textSetFont(TEXT_FONT_BIG);
    gBannerSpin[0] = 0.0f;
    gBannerSpin[1] = 0.0f;
    gBannerSpin[2] = 0.0f;
    gBannerSpin[3] = 0.0f;
    x = gBannerSpin[0];
    fgObjCreate("newwave.ndo", x, -30.0f, 400.0f, 0.1f, x, 3.14f, 1.0f, 1.0f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[0], ACTOR_PART_ANIM);
    animPlay(gFgObjs[0], 0, 1, 1, 1.0f);
    gFgObjs[0]->model->root->flags.h.h32 |= 2;
    fgObjCreate("newwave.ndo", x, 25.0f, 400.0f, 0.1f, x, 3.14f, 1.0f, 1.0f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[1], ACTOR_PART_ANIM);
    animPlay(gFgObjs[1], 0, 1, 1, 0.9f);
    gFgObjs[1]->model->root->flags.h.h32 |= 2;
    sDifficultyChosen = 0;
    state->cur = DIFFICULTY_NORMAL;
    fgSwingInit(2);
    gFgSwingDir[0] = 1;
    gFgSwingDir[1] = 3;
    gFgSwingDir[2] = 0;
    gFgSwingDir[3] = 2;
    input->code = MENU_INPUT_NONE;
    difficultyUpdate(input, state);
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

/* Starts a new game: the three name bytes into gInitials and the current
 * save slot, saveRecordSlot(0), level 0x2E. __inline and not static: the ROM
 * has it out of line and again inside difficultyExit. */
__inline void actStNg(void) {
    killTitle();
    stopDrawing("actstng");
    gameInitNew();
    gSaveSlots[gSaveSlotIndex].name[0] = gInitials[0] = sNameBuf[0];
    gSaveSlots[gSaveSlotIndex].name[1] = gInitials[1] = sNameBuf[1];
    gSaveSlots[gSaveSlotIndex].name[2] = gInitials[2] = sNameBuf[2];
    saveRecordSlot(0);
    stNewLevel(LEVEL_INTRO);
}

/* The difficulty screen, drawn and run every frame: the heading, the
 * BONUS LEVELS CLOSED line (fading in while EASY is selected), and EASY and
 * NORMAL, the selected one pulsing. Back returns to name entry; select
 * clears the current save slot and sets its difficulty: State.cur is the
 * DifficultyLevel stored (row 0 EASY, row 1 NORMAL). Matching (the frame,
 * the three-label switch): notes/matching/namescr.md. */
s32 difficultyUpdate(MenuInput *input, State *state) {
    textSetFont(TEXT_FONT_HELP);
    textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_BACK][gGameState[0].language], TEXT_ALIGN_CENTER);
    textPrint(gFgSwingAmp[0] + 160.0f, 190, 0xFF, 0xFF, 0xFF, sDifficultyNoteAlpha, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_BONUS_CLOSED][gGameState[0].language], TEXT_ALIGN_CENTER);
    if (state->cur == DIFFICULTY_EASY) {
        sDifficultyNoteAlpha = MIN(sDifficultyNoteAlpha + 30, 255);
    } else {
        sDifficultyNoteAlpha = MAX(sDifficultyNoteAlpha - 30, 0);
    }
    textSetFont(TEXT_FONT_BIG);
    textPrint(160, 30.0f - gFgSwingAmp[0], 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, TEXT_STATE_NEW, gMsgDifficulty[MSG_DIFF_SELECT][gGameState[0].language], TEXT_ALIGN_CENTER);
    textPrint(gFgSwingAmp[1] + 160.0f, 100, 0xFF, 0xFF, 0xFF,
                  (state->cur == DIFFICULTY_EASY) ? sinf(gMenuTimer * 0.65) * 90.0f + 128.0f + 38.0f : 0xFF,
                  (state->cur != DIFFICULTY_EASY) ? 0.8f : 1.0f, (state->cur != DIFFICULTY_EASY) ? 0.8f : 1.0f, TEXT_STATE_NEW,
                  gMsgDifficulty[MSG_DIFF_EASY][gGameState[0].language], TEXT_ALIGN_CENTER);
    textPrint(160.0f - gFgSwingAmp[0], 139, 0xFF, 0xFF, 0xFF,
                  (state->cur == DIFFICULTY_NORMAL) ? sinf(gMenuTimer * 0.65) * 90.0f + 128.0f + 38.0f : 0xFF,
                  (state->cur != DIFFICULTY_NORMAL) ? 0.8f : 1.0f, (state->cur != DIFFICULTY_NORMAL) ? 0.8f : 1.0f, TEXT_STATE_NEW,
                  gMsgDifficulty[MSG_DIFF_NORMAL][gGameState[0].language], TEXT_ALIGN_CENTER);
    if (gMenuFadeDone != 0) {
        menuNavigate(input, state);
    }
    gFgObjs[0]->rot.x = gBannerSpin[1];
    gFgObjs[0]->rot.y = sinf(gMenuTimer * 0.2) * 0.1 + 3.14;
    gFgObjs[0]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
    gFgObjs[1]->rot.x = gBannerSpin[0];
    gFgObjs[1]->rot.y = sinf(gMenuTimer * 0.3) * 0.1 + 3.14;
    gFgObjs[1]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
    if (input->code == MENU_INPUT_DOWN || input->code == MENU_INPUT_UP) {
        gBannerSpin[state->cur] = 6.28f;
    }
    gBannerSpin[0] *= 0.9;
    gBannerSpin[1] *= 0.9;
    gBannerSpin[2] *= 0.9;
    gBannerSpin[3] *= 0.9;
    if (input->code == MENU_INPUT_BACK) {
        gMenuNextState = MENU_NAME;
        sDifficultyChosen = 0;
        menuFadeClose();
        fgSwingLeaveInit(2);
        return 1;
    }
    if (input->code == MENU_INPUT_SELECT) {
        if (gMenuFadeDir == MENU_FADE_CLOSE && gMenuFadeDone == 0) {
            return 0;
        }
        switch (state->cur) {
        case DIFFICULTY_EASY:
            memZero(&gSaveSlots[gSaveSlotIndex], sizeof(SaveSlot));
            gSaveSlots[gSaveSlotIndex].difficulty = DIFFICULTY_EASY;
            sDifficultyChosen = 1;
            gMenuExitFade = 1;
            break;
        case DIFFICULTY_NORMAL:
            memZero(&gSaveSlots[gSaveSlotIndex], sizeof(SaveSlot));
            gSaveSlots[gSaveSlotIndex].difficulty = DIFFICULTY_NORMAL;
            sDifficultyChosen = 1;
            gMenuExitFade = 1;
            break;
        case DIFFICULTY_TIME_TRIAL:
            break;
        }
        fgSwingLeaveInit(2);
        menuFadeClose();
        return 1;
    }
    fgSwingArrive(2);
    return 0;
}

/* The name entry screen, drawn and run every frame: the heading, the two
 * boxes, the grid of sNameRows rows by sNameCols characters of sNameChars
 * with the one under the cursor larger, the name so far, and a prompt. The
 * stick moves the cursor (skipping '@' cells); one button deletes; the
 * other takes the cell: '$' deletes, 0xA3 ends, anything else is appended.
 * Matching (the buffer, the unsigned grid): notes/matching/namescr.md. */
s32 nameScrUpdate(MenuInput *input, State *state) {
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    f32 scale;

    fgSwingArrive(2);
    textSetFont(TEXT_FONT_HELP);
    n = 0;
    if (gSaveSlots[gSaveSlotIndex].difficulty != DIFFICULTY_TIME_TRIAL) {
        textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_BACK][gGameState[0].language], TEXT_ALIGN_CENTER);
    }
    textSetFont(TEXT_FONT_BIG);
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
    for (k = 0; k < gFgObjCount; k++) {
        eulerToQuat(&gFgObjs[k]->orient, &gFgObjs[k]->rot.x);
    }
    for (i = 0; i < sNameRows; i++) {
        for (j = 0; j < sNameCols; j++) {
            char buf[20] = "M";

            buf[0] = sNameChars[n];
            scale = 0.8f;
            switch (sNameChars[n]) {
            case '$':
                memcpy(buf, sNameGlyphRubOut, strlen(sNameGlyphRubOut));
                break;
            case 0xA3:
                memcpy(buf, sNameGlyphEnd, strlen(sNameGlyphEnd));
                break;
            case ' ':
                memcpy(buf, sNameGlyphSpace, strlen(sNameGlyphSpace));
                break;
            case '@':
                memcpy(buf, " ", strlen(" "));
                break;
            }
            if (n == sNameCursor) {
                scale *= 1.5;
            }
            if (i & 1) {
                textPrint((sNameGridX + j * 20) - gFgSwingAmp[1], sNameGridY + i * 20, 0xFF, 0xFF, 0xFF, 0xFF, scale, scale, TEXT_STATE_NEW, buf, TEXT_ALIGN_CENTER);
            } else {
                textPrint((sNameGridX + j * 20) + gFgSwingAmp[1], sNameGridY + i * 20, 0xFF, 0xFF, 0xFF, 0xFF, scale, scale, TEXT_STATE_NEW, buf, TEXT_ALIGN_CENTER);
            }
            if (n == sNameCursor) {
                gMenuCursor.x -= (gMenuCursor.x - (sNameGridX + j * 20 - 10)) / 4.0f;
                gMenuCursor.y -= (gMenuCursor.y - (sNameGridY + i * 20 - 10)) / 4.0f;
            }
            n++;
        }
    }
    textPrint(sNameTextX, sNameTextY + gFgSwingAmp[0], 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, TEXT_STATE_NEW, sNameBuf, TEXT_ALIGN_LEFT);
    if (gSaveSlots[gSaveSlotIndex].difficulty == DIFFICULTY_TIME_TRIAL) {
        textPrint(160, 30.0f - gFgSwingAmp[1] / 2.0f, 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, TEXT_STATE_NEW, gMsgMenu[MSG_MENU_NEW_BEST_TIME][gGameState[0].language], TEXT_ALIGN_CENTER);
    } else {
        textPrint(160, 30.0f - gFgSwingAmp[1] / 2.0f, 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, TEXT_STATE_NEW, gMsgMenu[MSG_MENU_ENTER_NAME][gGameState[0].language], TEXT_ALIGN_CENTER);
    }
    if (abs(gPads[gPadPort].stickX) > 20 && sNameStickDelay == 0) {
        sfxPlay(SFX_MENU_MOVE, 100, 0x80, 0x80);
        if (gPads[gPadPort].stickX > 0) {
            if (sNameCursor % sNameCols == sNameCols - 1) {
                sNameCursor -= 9;
            } else {
                sNameCursor++;
            }
            while (sNameChars[sNameCursor] == '@') {
                sNameCursor++;
            }
        } else {
            if (sNameCursor % sNameCols == 0) {
                sNameCursor += 9;
            } else {
                sNameCursor--;
            }
        }
        while (sNameChars[sNameCursor] == '@') {
            sNameCursor--;
        }
        sNameStickDelay = 7;
    }
    if (abs(gPads[gPadPort].stickY) > 20 && sNameStickDelay == 0) {
        sfxPlay(SFX_MENU_MOVE, 100, 0x80, 0x80);
        if (gPads[gPadPort].stickY > 0) {
            if (sNameCursor >= sNameCols) {
                sNameCursor -= sNameCols;
            } else {
                sNameCursor += 40;
            }
            while (sNameChars[sNameCursor] == '@') {
                sNameCursor -= sNameCols;
            }
        } else {
            if (sNameCursor >= strlen(sNameChars) - sNameCols) {
                sNameCursor -= 40;
            } else {
                sNameCursor += sNameCols;
            }
        }
        while (sNameChars[sNameCursor] == '@') {
            sNameCursor++;
        }
        sNameStickDelay = 7;
    }
    if ((gMenuFadeDone != 0 || gMenuFadeDir != MENU_FADE_CLOSE) && gMenuReady != 0) {
        if (gPads[gPadPort].pressed[PAD_Z] != 0 && strlen(sNameBuf) != 0) {
            sNameBuf[strlen(sNameBuf) - 1] = 0;
            sfxPlay(SFX_MENU_BACK, 100, 0x80, 0x80);
        }
    }
    if (gMenuReady != 0 && gPads[gPadPort].pressed[PAD_A] != 0 && sNameDone == 0) {
        sfxPlay(SFX_MENU_SELECT, 100, 0x80, 0x80);
        if (sNameChars[sNameCursor] == '$') {
            if (strlen(sNameBuf) != 0) {
                sNameBuf[strlen(sNameBuf) - 1] = 0;
            }
        } else if (sNameChars[sNameCursor] == 0xA3) {
            menuFadeClose();
            gMenuNextState = MENU_DIFFICULTY;
            fgSwingLeaveInit(2);
            sNameDone = 1;
            return 1;
        } else {
            if (strlen(sNameBuf) < 3) {
                sNameBuf[strlen(sNameBuf)] = sNameChars[sNameCursor];
                sNameBuf[strlen(sNameBuf) + 1] = 0;
                if (strlen(sNameBuf) == 3) {
                    sNameCursor = strlen(sNameChars) - 1;
                }
            } else {
                sNameCursor = strlen(sNameChars) - 1;
            }
        }
    }
    if (sNameStickDelay != 0) {
        sNameStickDelay--;
    }
    if (input->code == MENU_INPUT_BACK) {
        if (gMenuNextState != MENU_SLOTS) {
            sfxPlay(SFX_MENU_BACK, 100, 0x80, 0x80);
            gMenuNextState = MENU_SLOTS;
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
s32 nameScrExit(MenuInput *input, State *state) {
    if (gMenuFadeDone == 0) {
        fgSwingLeave(2);
        nameScrUpdate(input, state);
        menuFadeWait();
        return 0;
    }
    fgObjsFree();
    if (gSaveSlots[gSaveSlotIndex].difficulty == DIFFICULTY_TIME_TRIAL) {
        gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[0] = sNameBuf[0];
        gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[1] = sNameBuf[1];
        gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[2] = sNameBuf[2];
        saveStoreTimes();
        saveStoreChecksums();
        timeTrialStart(input, state);
    }
    return 1;
}

/* As timeTrialStart (menu.c), clearing gDrawBackdropsOnly first and going
 * on through actContGame. */
s32 contGameStart(MenuInput *input, State *state) {
    if (gMenuFadeDone == 0) {
        menuFadeWait();
        return 0;
    }
    gDrawBackdropsOnly = 0;
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 300;
    gGameState[0].fadeTarget = 300;
    screenFadeUpdate();
    memFill(gFramebuffer0, 0, 0x25800);
    memFill(gFramebuffer1, 0, 0x25800);
    actContGame();
    return 1;
}

/* As timeTrialStart (menu.c), into game mode 2. */
s32 levelSelectStart(MenuInput *input, State *state) {
    if (gMenuFadeDone == 0) {
        menuFadeWait();
        return 0;
    }
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 300;
    gGameState[0].fadeTarget = 300;
    screenFadeUpdate();
    memFill(gFramebuffer0, 0, 0x25800);
    memFill(gFramebuffer1, 0, 0x25800);
    cheatStart(GAME_MODE_LEVEL_SELECT);
    return 1;
}

/* With gMenuFadeDone set and sDifficultyChosen set, resets the fade and both frame
 * buffers as levelSelectStart does and then calls actStNg (inlined). */
s32 difficultyExit(MenuInput *input, State *state) {
    if (gMenuFadeDone == 0) {
        difficultyUpdate(input, state);
        fgSwingLeave(2);
        if (sDifficultyChosen != 0) {
            gMenuExitFade = 1;
        }
        return 0;
    }
    fgObjsFree();
    if (sDifficultyChosen != 0) {
        fadeSetRgb(0, 0, 0);
        gGameState[0].fade = 300;
        gGameState[0].fadeTarget = 300;
        screenFadeUpdate();
        memFill(gFramebuffer0, 0, 0x25800);
        memFill(gFramebuffer1, 0, 0x25800);
        actStNg();
    }
    return 1;
}
