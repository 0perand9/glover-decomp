/*
 * The save-slot screen (MENU_SLOTS): six slots in a row with their owners'
 * names, CONTINUE, NEW GAME and COPY SLOT, an erase / overwrite prompt, and
 * the score and completion of the slot under the cursor.
 *
 * Entry points: the handlers slotSelInit, slotSelUpdate and slotSelDone
 * ("slotseldone"), and slotSelCopyToggle, the COPY item's callback.
 * Matching notes and the carve's history: notes/matching/slotsel.md.
 */
#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "landload.h"
#include "light.h"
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

/* The "$Revision" pair every source file emits; it must precede all rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* THIS OBJECT'S .data, vram 0x801E65A0..0x801E65BC (ROM 0xE75A0..0xE75BC),
 * in the ROM's order: 16-aligned behind "@@8" debris; the word at
 * 0x801E65BC (0x3C), which nothing references, is not claimed.
 * notes/code_80110520_DATA.md. gMenuActive is declared in include/slotsel.h. */
static s32 sSlotCopying = 0;
static s32 sSlotPrompt = 0;
static s32 sSlotPicking = 0;
static s32 sSlotBackedOut = 0;
s32 gMenuActive = 1;
static s32 sSlotRowY = 35;
static s32 sSlotStickDelay = 8;
/* The object's .bss, 0x801F65A8..0x801F6866 (notes/code_80110520_DATA.md):
 * the six slot sprites and two scalars. */
static ScreenSpr sSlotSprites[6];
static s32 sSlotAction;
static s16 sSlotCopySrc;

int  abs(int x);
s32  sprintf(char *s, const char *fmt, ...);
f32  sinf(f32 x);
static s32 saveSlotIsEmpty(s32 slot);

/* State.cur on the slot screen, and sSlotAction (the button chosen before
 * the cursor goes to the slots): the rows of sMenuStates[MENU_SLOTS]
 * (menu.c), by the labels slotSelUpdate prints (gMsgSlot) and the screen
 * each leads to. While sSlotPrompt is set rows 2 and 3 are the prompt's
 * answers instead. */
enum SlotRow {
    SLOT_ROW_SLOTS,         /* the six slots */
    SLOT_ROW_CONTINUE,      /* MSG_SLOT_CONTINUE; MENU_CONTINUE */
    SLOT_ROW_NEW_GAME,      /* MSG_SLOT_NEW_GAME; MENU_NAME */
    SLOT_ROW_COPY,          /* MSG_SLOT_COPY (PASTE, CANCEL while copying); slotSelCopyToggle */
    SLOT_ROW_YES = 2,       /* MSG_SLOT_YES */
    SLOT_ROW_NO = 3         /* MSG_SLOT_NO */
};

/* Starts or ends a slot copy: the first press remembers the slot under the
 * cursor as the source, the second asks to overwrite if the cursor has moved.
 * The COPY item's onLeave, and slotSelUpdate's case 3 has it expanded in
 * place: __inline without static gives both (notes/matching/slotsel.md). */
__inline void slotSelCopyToggle(void) {
    if (sSlotCopying == 0) {
        sSlotCopySrc = gSaveSlotIndex;
    } else if (gSaveSlotIndex != sSlotCopySrc) {
        sSlotPrompt = 1;
    }
    sSlotCopying = sSlotCopying == 0;
    gMenuStep--;
}

/* The selected item's alpha, swinging between 76 and 256; a button's alpha
 * (pulsing if it is the current item, halved or dimmed while a copy is in
 * progress) and its scale. Each use in the ROM is the expression in full. */
#define PULSE(k) (sinf(gMenuTimer * (k)) * 90.0f + 128.0f + 38.0f)
#define ITEM_ALPHA(n) \
    ((state->cur == (n)) ? ((sSlotCopying != 0) ? pulse / 2.0f : pulse) : ((sSlotCopying != 0) ? 0x80 : 0xFF))
#define ITEM_SCALE(n) ((state->cur == (n)) ? 1.0f : 0.8f)

/* The save-slot screen, drawn and run every frame: the heading, the six
 * slots with their names, and under them either the three buttons (start,
 * erase, copy) or, while sSlotPrompt is set, the two answers to the erase /
 * overwrite prompt. sSlotPicking is the slot page (a button was chosen and
 * the cursor is on the slots; the button is kept in sSlotAction and the
 * slot's score and completion are shown), sSlotCopying the copy in progress
 * (source slot sSlotCopySrc) and gSaveSlotIndex the slot under the cursor.
 * Matching (the third button's row, the s16 cast in the name's x, the loop
 * counters): notes/matching/slotsel.md. */
s32 slotSelUpdate(MenuInput *input, State *state) {
    char buf[256];
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    u32 count;
    s32 xoff;
    f32 pulse;
    s32 saved;

    textSetFont(TEXT_FONT_HELP);
    textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_BACK][gGameState[0].language], TEXT_ALIGN_CENTER);
    textSetFont(TEXT_FONT_BIG);
    sSlotSprites[0].x = 35.0f - gFgSwingAmp[2];
    sSlotSprites[1].x = 85.0f - gFgSwingAmp[1];
    sSlotSprites[2].x = 135.0f - gFgSwingAmp[0];
    sSlotSprites[3].x = gFgSwingAmp[0] + 185.0f;
    sSlotSprites[4].x = gFgSwingAmp[1] + 235.0f;
    sSlotSprites[5].x = gFgSwingAmp[2] + 285.0f;
    gFgObjs[0]->scale.x = 1.5f;
    gFgObjs[1]->scale.x = 1.5f;
    gFgObjs[2]->scale.x = 1.5f;
    gFgObjs[2]->scale.y = 1.0f;
    count = 0;
    gFgSwingStage[4] = 1;
    gFgObjs[2]->scale.z = 1.0f;
    if (sSlotPicking != 0) {
        for (k = 0; k < 6; k++) {
            if ((gSaveSlots[gSaveSlotIndex].levelsDone >> (k * 5)) & 1) {
                count += 2;
            }
            if ((gSaveSlots[gSaveSlotIndex].levelsDone >> (k * 5 + 1)) & 1) {
                count += 2;
            }
            if ((gSaveSlots[gSaveSlotIndex].levelsDone >> (k * 5 + 2)) & 1) {
                count += 2;
            }
            if ((gSaveSlots[gSaveSlotIndex].levelsDone >> (k * 5 + 3)) & 1) {
                count += 3;
            }
            if ((gSaveSlots[gSaveSlotIndex].levelsDone >> (k * 5 + 4)) & 1) {
                count += 2;
            }
            count += (gSaveSlots[gSaveSlotIndex].levelsAllGaribs >> (k * 5)) & 1;
            count += (gSaveSlots[gSaveSlotIndex].levelsAllGaribs >> (k * 5 + 1)) & 1;
            count += (gSaveSlots[gSaveSlotIndex].levelsAllGaribs >> (k * 5 + 2)) & 1;
            count += (gSaveSlots[gSaveSlotIndex].levelsAllGaribs >> (k * 5 + 4)) & 1;
        }
        count = count * 100 / 90;
        textSetFont(TEXT_FONT_HELP);
        sprintf(buf, gMsgSlot[MSG_SLOT_SCORE][gGameState[0].language], gSaveSlots[gSaveSlotIndex].score,
                (gSaveSlots[gSaveSlotIndex].lives < 3) ? 3 : gSaveSlots[gSaveSlotIndex].lives);
        textPrint(160, 80, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, TEXT_STATE_NEW, buf, TEXT_ALIGN_CENTER);
        sprintf(buf, gMsgSlot[MSG_SLOT_COMPLETE][gGameState[0].language], count);
        textPrint(160, 90, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, TEXT_STATE_NEW, buf, TEXT_ALIGN_CENTER);
        textSetFont(TEXT_FONT_BIG);
    }
    if (sSlotPrompt != 0) {
        gFgObjs[0]->scale.x = 0.9f;
        gFgObjs[1]->scale.x = 0.9f;
        gFgObjs[2]->scale.x = 0.0f;
        gFgObjs[2]->scale.y = 0.0f;
        gFgSwingStage[4] = 2;
        gFgSwingStage[5] = 3;
        gFgObjs[2]->scale.z = 0.0f;
    }
    for (i = 0; i < 6; i++) {
        if (i == gSaveSlotIndex && (sSlotPicking != 0 || sSlotCopying != 0)) {
            sSlotSprites[i].r = 0xFF;
            sSlotSprites[i].g = 0xFF;
            sSlotSprites[i].b = 0xFF;
            sSlotSprites[i].a = (state->cur == SLOT_ROW_SLOTS) ? PULSE(0.65) : 0xFF;
            sSlotSprites[i].scaleX = 1500;
            sSlotSprites[i].scaleY = 1500;
        } else if (sSlotCopying != 0 && i == sSlotCopySrc) {
            sSlotSprites[i].r = 0xFF;
            sSlotSprites[i].g = 100;
            sSlotSprites[i].b = 100;
            sSlotSprites[i].a = 0xFF;
            sSlotSprites[i].scaleX = 1400;
            sSlotSprites[i].scaleY = 1400;
        } else {
            sSlotSprites[i].r = 155;
            sSlotSprites[i].g = 155;
            sSlotSprites[i].b = 155;
            sSlotSprites[i].a = 0xFF;
            sSlotSprites[i].scaleX = 0x400;
            sSlotSprites[i].scaleY = 0x400;
        }
    }
    if (state->cur == SLOT_ROW_SLOTS || sSlotCopying != 0) {
        if (gMenuActive != 0 && sSlotPrompt == 0 && gMenuFadeDone != 0) {
            if (abs(gPads[gPadPort].stickX) > 20) {
                if (sSlotStickDelay == 0) {
                    if (gPads[gPadPort].stickX > 0) {
                        if (gSaveSlotIndex < 5) {
                            gSaveSlotIndex++;
                            sfxPlay(SFX_MENU_MOVE, 100, 0x80, 0x80);
                        }
                    } else if (gSaveSlotIndex > 0) {
                        sfxPlay(SFX_MENU_MOVE, 100, 0x80, 0x80);
                        gSaveSlotIndex--;
                    }
                    sSlotStickDelay = 8;
                }
            }
        }
        if (sSlotStickDelay != 0) {
            sSlotStickDelay--;
        }
    } else {
        sSlotStickDelay = 8;
    }
    textSetFont(TEXT_FONT_HELP);
    for (i = 0; i < 6; i++) {
        switch (i) {
        case 0:
            xoff = -gFgSwingAmp[2];
            break;
        case 1:
            xoff = -gFgSwingAmp[1];
            break;
        case 2:
            xoff = -gFgSwingAmp[0];
            break;
        case 3:
            xoff = gFgSwingAmp[0];
            break;
        case 4:
            xoff = gFgSwingAmp[1];
            break;
        case 5:
            xoff = gFgSwingAmp[2];
            break;
        }
        textSetFont(TEXT_FONT_HELP);
        if (saveSlotIsEmpty(i)) {
            textPrint(i * 50 + (s16)(xoff + 35), sSlotRowY + 30, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, TEXT_STATE_NEW, gMsgMenu[MSG_MENU_EMPTY][gGameState[0].language], TEXT_ALIGN_CENTER);
        } else {
            textPrint(i * 50 + (s16)(xoff + 35), sSlotRowY + 30, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, TEXT_STATE_NEW, gSaveSlots[i].name, TEXT_ALIGN_CENTER);
        }
        textSetFont(TEXT_FONT_BIG);
    }
    textSetFont(TEXT_FONT_BIG);
    menuCameraOrbitUpdate();
    pulse = PULSE(0.65);
    gFgObjs[0]->rot.x = gBannerSpin[2];
    gFgObjs[0]->rot.y = sinf(gMenuTimer * 0.2) * 0.1 + 3.14;
    gFgObjs[0]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
    gFgObjs[1]->rot.x = gBannerSpin[1];
    gFgObjs[1]->rot.y = sinf(gMenuTimer * 0.3) * 0.1 + 3.14;
    gFgObjs[1]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
    gFgObjs[2]->rot.x = gBannerSpin[0];
    gFgObjs[2]->rot.y = sinf(gMenuTimer * 0.1) * 0.1 + 3.14;
    gFgObjs[2]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
    for (j = 0; j < gFgObjCount; j++) {
        eulerToQuat(&gFgObjs[j]->orient, &gFgObjs[j]->rot.x);
    }
    if (sSlotCopying == 0) {
        if (state->cur == SLOT_ROW_SLOTS) {
            state->items[0].x = gSaveSlotIndex * 50 + 35;
        }
        if (gMenuActive != 0) {
            menuNavigate(input, state);
        }
        if (state->cur <= SLOT_ROW_SLOTS) {
            if (sSlotPicking == 0) {
                state->cur = SLOT_ROW_CONTINUE;
            }
        }
        if (state->cur > SLOT_ROW_SLOTS) {
            if (sSlotPicking != 0) {
                state->cur = SLOT_ROW_SLOTS;
            }
        }
    } else {
        gMenuCursor.x -= (gMenuCursor.x - (f32)(gSaveSlotIndex * 50 + 35)) / 3.0f;
        gMenuCursor.y -= (gMenuCursor.y - 60.0f) / 3.0f;
    }
    if (sSlotPrompt == 0) {
        for (m = 0; m < gFgObjCount; m++) {
            gFgObjs[m]->alpha = 0xFF;
        }
        saved = state->cur;
        if (sSlotPicking != 0) {
            state->cur = sSlotAction;
        }
        textPrint(gFgSwingAmp[0] + 160.0f, sSlotRowY + 95, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(SLOT_ROW_CONTINUE), ITEM_SCALE(SLOT_ROW_CONTINUE), ITEM_SCALE(SLOT_ROW_CONTINUE), TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_CONTINUE][gGameState[0].language], TEXT_ALIGN_CENTER);
        textPrint(160.0f - gFgSwingAmp[1], sSlotRowY + 126, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(SLOT_ROW_NEW_GAME), ITEM_SCALE(SLOT_ROW_NEW_GAME), ITEM_SCALE(SLOT_ROW_NEW_GAME), TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_NEW_GAME][gGameState[0].language], TEXT_ALIGN_CENTER);
        textPrint(gFgSwingAmp[2] + 160.0f, sSlotRowY + 159, 0xFF, 0xFF, 0xFF, (state->cur == SLOT_ROW_COPY) ? pulse : 0xFF, ITEM_SCALE(SLOT_ROW_COPY), ITEM_SCALE(SLOT_ROW_COPY), TEXT_STATE_NEW,
                      gMsgSlot[sSlotCopying + MSG_SLOT_COPY + (sSlotCopying ? (gSaveSlotIndex == sSlotCopySrc) : 0)][gGameState[0].language], TEXT_ALIGN_CENTER);
        state->cur = saved;
    } else {
        gFgObjs[2]->alpha = 0;
        gFgObjs[2]->alpha = 0;
        textPrint(gFgSwingAmp[0] + 160.0f, sSlotRowY + 124, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(SLOT_ROW_YES), ITEM_SCALE(SLOT_ROW_YES), ITEM_SCALE(SLOT_ROW_YES), TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_YES][gGameState[0].language], TEXT_ALIGN_CENTER);
        textPrint(160.0f - gFgSwingAmp[0], sSlotRowY + 159, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(SLOT_ROW_NO), ITEM_SCALE(SLOT_ROW_NO), ITEM_SCALE(SLOT_ROW_NO), TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_NO][gGameState[0].language], TEXT_ALIGN_CENTER);
        textSetFont(TEXT_FONT_HELP);
        textPrint(gFgSwingAmp[0] + 160.0f, sSlotRowY + 78, 0xFF, 50, 50, 0xFF, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_SURE][gGameState[0].language], TEXT_ALIGN_CENTER);
        if (gGameState[0].language == LANG_GERMAN) {
            textPrint(160.0f - gFgSwingAmp[0], sSlotRowY + 93, 0xFF, 50, 50, 0xFF, 0.8f, 1.0f, TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_ERASE_WARNING][gGameState[0].language], TEXT_ALIGN_CENTER);
        } else {
            textPrint(160.0f - gFgSwingAmp[0], sSlotRowY + 93, 0xFF, 50, 50, 0xFF, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_ERASE_WARNING][gGameState[0].language], TEXT_ALIGN_CENTER);
        }
        textSetFont(TEXT_FONT_BIG);
        if (state->cur < SLOT_ROW_YES) {
            state->cur = SLOT_ROW_YES;
        }
        if (state->cur > SLOT_ROW_NO) {
            state->cur = SLOT_ROW_NO;
        }
        if (input->code == MENU_INPUT_SELECT) {
            input->code = MENU_INPUT_NONE;
            if (state->cur == SLOT_ROW_YES) {
                if (sSlotPrompt == 2) {
                    input->code = MENU_INPUT_SELECT;
                    gMenuActive = 0;
                    state->cur = SLOT_ROW_CONTINUE;
                    sSlotPrompt = 3;
                } else {
                    gSaveSlots[gSaveSlotIndex] = gSaveSlots[sSlotCopySrc];
                    saveStoreSlots();
                    saveStoreChecksums();
                    sSlotPrompt = 0;
                    state->cur = SLOT_ROW_COPY;
                }
            } else {
                if (sSlotPrompt == 2) {
                    state->cur = SLOT_ROW_NEW_GAME;
                }
                sSlotPrompt = 0;
            }
        }
    }
    if (gPads[gPadPort].pressed[PAD_B] != 0) {
        if (sSlotCopying != 0) {
            gSaveSlotIndex = sSlotCopySrc;
        } else if (sSlotPicking != 0) {
            input->code = MENU_INPUT_NONE;
            sSlotPicking = 0;
            state->cur = sSlotAction;
        }
    }
    if (sSlotPicking != 0) {
        gFgSwingStage[5] = 0;
    }
    if (input->code == MENU_INPUT_DOWN || input->code == MENU_INPUT_UP) {
        if (state->cur > 0) {
            gBannerSpin[state->cur - 1] = 6.28f;
        }
    }
    gBannerSpin[0] *= 0.9;
    gBannerSpin[1] *= 0.9;
    gBannerSpin[2] *= 0.9;
    if (input->code == MENU_INPUT_BACK) {
        if (sSlotPrompt == 0) {
            gMenuNextState = MENU_TITLE;
            sSlotPicking = 0;
            menuFadeClose();
            sSlotCopying = 0;
            sSlotPrompt = 0;
            fgSwingLeaveInit(3);
            sSlotBackedOut = 1;
            gMenuActive = 0;
            return 1;
        }
        sSlotPicking = 0;
        sSlotPrompt = 0;
    }
    if (sSlotPrompt != 0) {
        gMenuCursorXOff = 40.0f;
    } else {
        gMenuCursorXOff = 0.0f;
    }
    if (input->code == MENU_INPUT_SELECT) {
        if (sSlotCopying != 0) {
            sfxPlay(SFX_MENU_SELECT, 100, 0x80, 0x80);
        }
        switch (state->cur) {
        case SLOT_ROW_SLOTS:
            switch (sSlotAction) {
            case SLOT_ROW_CONTINUE:
                if (gSaveSlots[gSaveSlotIndex].name[0] == 0xD) {
                    state->cur = SLOT_ROW_NEW_GAME;
                    gMenuNextState = MENU_NAME;
                    sSlotPicking = 0;
                    menuFadeClose();
                    gMenuActive = 0;
                    fgSwingLeaveInit(3);
                } else {
                    gMenuActive = 0;
                    gMenuExitFade = 1;
                    menuFadeClose();
                    sSlotPicking = 0;
                    fgSwingLeaveInit(3);
                }
                return 1;
            case SLOT_ROW_NEW_GAME:
                if (gSaveSlots[gSaveSlotIndex].name[0] == 0xD) {
                    state->cur = SLOT_ROW_NEW_GAME;
                    sSlotPicking = 0;
                    menuFadeClose();
                    fgSwingLeaveInit(3);
                    gMenuActive = 0;
                    return 1;
                }
                sSlotPrompt = 2;
                sSlotPicking = 0;
                state->cur = SLOT_ROW_YES;
                break;
            case SLOT_ROW_COPY:
                if (saveSlotIsEmpty(gSaveSlotIndex)) {
                    if (sSlotCopying != 0) {
                        gSaveSlots[gSaveSlotIndex] = gSaveSlots[sSlotCopySrc];
                        saveStoreSlots();
                        saveStoreChecksums();
                        sSlotPrompt = 0;
                        sSlotPicking = 0;
                        sSlotCopying = 0;
                        state->cur = SLOT_ROW_COPY;
                        break;
                    }
                }
                slotSelCopyToggle();
                if (sSlotCopying == 0) {
                    sSlotPicking = 0;
                    state->cur = SLOT_ROW_COPY;
                }
                break;
            }
            break;
        case SLOT_ROW_CONTINUE:
            if (sSlotPrompt == 3) {
                menuFadeClose();
                sSlotPicking = 0;
                state->cur = SLOT_ROW_NEW_GAME;
                fgSwingLeaveInit(3);
                gMenuActive = 0;
                return 1;
            }
            gSaveSlotIndex = 0;
            for (i = 0; i < 6; i++) {
                if (gSaveSlots[i].name[0] != 0xD) {
                    gSaveSlotIndex = i;
                }
            }
            state->cur = SLOT_ROW_SLOTS;
            sSlotAction = SLOT_ROW_CONTINUE;
            sSlotPicking = 1;
            break;
        case SLOT_ROW_NEW_GAME:
            for (i = 6; i > 0; i--) {
                if (gSaveSlots[i - 1].name[0] == 0xD) {
                    gSaveSlotIndex = i - 1;
                }
            }
            state->cur = SLOT_ROW_SLOTS;
            sSlotAction = SLOT_ROW_NEW_GAME;
            sSlotPicking = 1;
            break;
        case SLOT_ROW_COPY:
            gSaveSlotIndex = 0;
            for (i = 0; i < 6; i++) {
                if (gSaveSlots[i].name[0] != 0xD) {
                    gSaveSlotIndex = i;
                }
            }
            state->cur = SLOT_ROW_SLOTS;
            sSlotAction = SLOT_ROW_COPY;
            sSlotPicking = 1;
            break;
        case 4:
            menuFadeClose();
            fgSwingLeaveInit(3);
            gMenuActive = 0;
            return 1;
        }
    }
    fgSwingArrive(3);
    return 0;
}

s32 slotSelInit(MenuInput *input, State *state) {
    menuFadeOpen();
    gSaveSlotIndex = 0;
    state->cur = SLOT_ROW_CONTINUE;
    fgObjCreate("newwave.ndo", 0.0f, -125.0f, 500.0f, 3.14f, 0.0f, 0.0f, 3.3f, 1.2f, 1.0f, 255);
    actorAllocParts(gFgObjs[0], ACTOR_PART_ANIM);
    animPlay(gFgObjs[0], 0, 1, 1, 0.8f);
    gFgObjs[0]->scale.x = 1.5f;
    fgObjCreate("newwave.ndo", 0.0f, -70.0f, 500.0f, 3.14f, 0.0f, 3.14f, 3.3f, 1.2f, 1.0f, 255);
    actorAllocParts(gFgObjs[1], ACTOR_PART_ANIM);
    animPlay(gFgObjs[1], 0, 1, 1, 1.1f);
    gFgObjs[1]->scale.x = 1.5f;
    fgObjCreate("newwave.ndo", 0.0f, -15.0f, 500.0f, 3.14f, 0.0f, 0.0f, 3.6f, 1.2f, 1.0f, 255);
    actorAllocParts(gFgObjs[2], ACTOR_PART_ANIM);
    animPlay(gFgObjs[2], 0, 1, 1, 1.0f);
    gFgObjs[2]->scale.x = 1.5f;
    screenObjAdd(&sSlotSprites[0], "saveslot.bmp", 0x3C, sSlotRowY + 5, 0, 1);
    screenObjAdd(&sSlotSprites[1], "saveslot.bmp", 0x64, sSlotRowY + 5, 0, 1);
    screenObjAdd(&sSlotSprites[2], "saveslot.bmp", 0x8C, sSlotRowY + 5, 0, 1);
    screenObjAdd(&sSlotSprites[3], "saveslot.bmp", 0xB4, sSlotRowY + 5, 0, 1);
    screenObjAdd(&sSlotSprites[4], "saveslot.bmp", 0xDC, sSlotRowY + 5, 0, 1);
    screenObjAdd(&sSlotSprites[5], "saveslot.bmp", 0x104, sSlotRowY + 5, 0, 1);
    fgSwingInit(3);
    gFgSwingDir[0] = 1;
    gFgSwingDir[1] = 2;
    gFgSwingDir[2] = 3;
    gFgSwingDir[3] = 0;
    slotSelUpdate(input, state);
    sSlotBackedOut = 0;
    return 1;
}

s32 slotSelDone(MenuInput *input, State *state) {
    if (gMenuFadeDone == 0) {
        slotSelUpdate(input, state);
        fgSwingLeave(3);
        menuFadeWait();
        return 0;
    }
    if (gMenuNextState != MENU_CONTINUE) {
        gDrawBackdropsOnly = 1;
    }
    stopDrawing("slotseldone");
    screenSprFree(&sSlotSprites[0]);
    screenSprFree(&sSlotSprites[1]);
    screenSprFree(&sSlotSprites[2]);
    screenSprFree(&sSlotSprites[3]);
    screenSprFree(&sSlotSprites[4]);
    screenSprFree(&sSlotSprites[5]);
    sSlotPrompt = 0;
    fgObjsFree();
    if (sSlotBackedOut == 0) {
        if (state->items[state->cur].onLeave != NULL) {
            gMenuCallOnLeave = 1;
            state->items[state->cur].onLeave();
            return 0;
        }
    } else {
        sSlotBackedOut = 0;
    }
    gMenuActive = 0;
    return 1;
}

static s32 saveSlotIsEmpty(s32 slot) {
    return gSaveSlots[slot].name[0] == 0xD;
}
