/*
 * The options screen (MENU_OPTIONS): two 16-segment sliders for the music
 * and sound-effect volumes (the note and the horn), CREDITS and HI SCORES.
 *
 * Entry points: the handlers optionsInit, optionsStartSway, optionsUpdate
 * and optionsExit.
 * Matching notes and the carve's history: notes/matching/options.md.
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
#include "maths.h"
#include "menu.h"
#include "messages.h"
#include "objbank.h"
#include "options.h"
#include "platform.h"
#include "records.h"
#include "screen.h"
#include "sequencer.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "title.h"
#include "wind.h"

/* The "$Revision" pair every source file emits; it must precede all rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

extern Unk801F1B24 gPclTex[];

/* THIS OBJECT'S DATA, defined here (notes/code_80117020_DATA.md).
 *
 * .data, vram 0x801E66B0..0x801E66BC: three words between two runs of linker
 * debris ("ey_get@G$0A@" below, "f_it" above). Only the middle one is
 * referenced. The other two are UNKNOWN: s32 is the smallest declaration
 * that holds each place, not a recovered type. */
static s32 D_801E66B0 = 0;
static s32 sSfxClickDelay = 5;
static s32 D_801E66B8 = 3;

/* .bss, vram 0x801F6DC0..0x801F7D2C: the screen's sprites, an ScreenSpr, two
 * arrays of sixteen and another ScreenSpr. gMusicSlider is global though
 * only this file uses it: it starts on 8 (0x801F6E38) behind the 0x74-byte
 * sOptionsNote, and a static is aligned at most on 4
 * (notes/BSS_ALIGNMENT.md). No header declares it. */
static ScreenSpr sOptionsNote;
ScreenSpr gMusicSlider[16];
static ScreenSpr sSfxSlider[16];
static ScreenSpr sOptionsHorn;

f32  sinf(f32 x);

/* State.cur on the options screen: the rows of sMenuStates[MENU_OPTIONS]
 * (menu.c), by what optionsUpdate does on each (the stick moves
 * gMusicVolume on row 0, gSfxVolume on row 1) and the labels it prints. */
enum OptionsRow {
    OPTIONS_ROW_MUSIC,      /* gMusicVolume, sOptionsNote pulses */
    OPTIONS_ROW_SFX,        /* gSfxVolume, sOptionsHorn pulses */
    OPTIONS_ROW_CREDITS,    /* gMsgCredits; MENU_CREDITS */
    OPTIONS_ROW_HI_SCORES   /* MSG_MENU_HI_SCORES; MENU_RECORDS */
};

s32 optionsExit(MenuInput *input, State *state) {
    s32 i;

    if (gMenuFadeDone == 0) {
        optionsUpdate(input, state);
        fgSwingLeave(4);
        menuFadeWait();
        return 0;
    }
    fgObjsFree();
    for (i = 0; i < 16; i++) {
        screenSprFree(&gMusicSlider[i]);
        screenSprFree(&sSfxSlider[i]);
    }
    screenSprFree(&sOptionsNote);
    screenSprFree(&sOptionsHorn);
    return 1;
}

/* FADE is the FGObj swing's alpha (menu.c's fgSwingLeave), written out at
 * each use as the ROM has it; PULSE the selected item's throb. */
#define FADE(x, full) \
    ((gFgSwingStage[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? (full) \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f)) \
        : (full))
#define FADE_HALF(x) \
    ((gFgSwingStage[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? 0x7F \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f / 2.0f)) \
        : 0x7F)
#define PULSE(k) (sinf(gMenuTimer * (k)) * 90.0f + 128.0f + 38.0f)

/* The options screen's per-frame draw and input: the sliders follow the
 * stick on the selected row (the sound row clicks every five ticks), the
 * selected item pulses. Byte-exact only with fixup_asm.py's pass 0c (the
 * measurement in notes/matching/options.md). */
s32 optionsUpdate(MenuInput *input, State *state) {
    s32 i;
    s32 j;

    textSetFont(TEXT_FONT_HELP);
    textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgSlot[MSG_SLOT_BACK][gGameState[0].language], TEXT_ALIGN_CENTER);
    textSetFont(TEXT_FONT_BIG);
    if (gBannerSwayOff == 0) {
        gFgObjs[0]->rot.x = gBannerSpin[1];
        gFgObjs[0]->rot.y = sinf(gMenuTimer * 0.2) * 0.1 + 3.14;
        gFgObjs[0]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
        gFgObjs[1]->rot.x = gBannerSpin[0];
        gFgObjs[1]->rot.y = sinf(gMenuTimer * 0.3) * 0.1 + 3.14;
        gFgObjs[1]->rot.z = sinf(gMenuTimer * 0.15) * 0.1;
        gFgObjs[2]->rot.x = gBannerSpin[3];
        gFgObjs[2]->rot.y = sinf(gMenuTimer * 0.15) * 0.1 + 3.14;
        gFgObjs[2]->rot.z = sinf(gMenuTimer * 0.2) * 0.1;
        gFgObjs[3]->rot.x = gBannerSpin[2];
        gFgObjs[3]->rot.y = sinf(gMenuTimer * 0.19) * 0.1 + 3.14;
        gFgObjs[3]->rot.z = sinf(gMenuTimer * 0.2) * 0.1;
    }
    switch (state->cur) {
    case OPTIONS_ROW_MUSIC:
        gMusicVolume += (s16)(gPads[gPadPort].stickX / 30);
        break;
    case OPTIONS_ROW_SFX:
        gSfxVolume += (s16)(gPads[gPadPort].stickX / 30);
        if (gPads[gPadPort].stickX != 0) {
            if (sSfxClickDelay == 0) {
                sndStartSound(SFX_BOUNCE, 100, 0x80, 0, SND_PRIO_DEFAULT);
                sSfxClickDelay = 5;
            } else {
                sSfxClickDelay--;
            }
        }
        break;
    }
    sOptionsNote.x = 2.0f * gFgSwingAmp[2] + 260.0f;
    sOptionsHorn.x = 270.0f - gFgSwingAmp[1];
    if (gSfxVolume < 0) {
        gSfxVolume = 0;
    }
    if (gSfxVolume > 160) {
        gSfxVolume = 160;
    }
    if (gMusicVolume < 0) {
        gMusicVolume = 0;
    }
    if (gMusicVolume > 160) {
        gMusicVolume = 160;
    }
    for (j = 0; j < 16; j++) {
        gMusicSlider[j].x = (j * 6 + 135) + gFgSwingAmp[2];
        gMusicSlider[j].a = FADE(gFgSwingAmp[0], 0xFF);
        sSfxSlider[j].x = (j * 6 + 135) - 2.0f * gFgSwingAmp[1];
        sSfxSlider[j].a = FADE(gFgSwingAmp[0], 0xFF);
        if ((f32)(gMusicVolume - 5) / 10.0 < j) {
            gMusicSlider[j].a = FADE_HALF(gFgSwingAmp[0]);
        }
        if ((f32)(gSfxVolume - 5) / 10.0 < j) {
            sSfxSlider[j].a = FADE_HALF(gFgSwingAmp[0]);
        }
    }
    pauseMenuUpdate();
    for (i = 0; i < gFgObjCount; i++) {
        eulerToQuat(&gFgObjs[i]->orient, &gFgObjs[i]->rot.x);
    }
    if (state->cur == OPTIONS_ROW_SFX) {
        sOptionsHorn.a = FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) / 255.0f;
    } else {
        sOptionsHorn.a = FADE(gFgSwingAmp[0], 0xFF);
    }
    if (state->cur == OPTIONS_ROW_MUSIC) {
        sOptionsNote.a = FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) / 255.0f;
    } else {
        sOptionsNote.a = FADE(gFgSwingAmp[0], 0xFF);
    }
    if (state->cur == OPTIONS_ROW_CREDITS) {
        textPrint(gFgSwingAmp[0] + 173.0f, 161, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) / 255.0f, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgCredits[gGameState[0].language], TEXT_ALIGN_CENTER);
    } else {
        textPrint(gFgSwingAmp[0] + 173.0f, 161, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, gMsgCredits[gGameState[0].language], TEXT_ALIGN_CENTER);
    }
    if (state->cur == OPTIONS_ROW_HI_SCORES) {
        textPrint(175, gFgSwingAmp[1] + 193.0f, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) / 255.0f, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgMenu[MSG_MENU_HI_SCORES][gGameState[0].language], TEXT_ALIGN_CENTER);
    } else {
        textPrint(175, gFgSwingAmp[1] + 193.0f, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, gMsgMenu[MSG_MENU_HI_SCORES][gGameState[0].language], TEXT_ALIGN_CENTER);
    }
    textPrint(160, 30, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, gMsgMenu[MSG_MENU_OPTIONS][gGameState[0].language], TEXT_ALIGN_CENTER);
    menuCameraOrbitUpdate();
    menuNavigate(input, state);
    if (input->code == MENU_INPUT_DOWN || input->code == MENU_INPUT_UP) {
        gBannerSpin[state->cur] = 6.28f;
    }
    gBannerSpin[0] *= 0.9;
    gBannerSpin[1] *= 0.9;
    gBannerSpin[2] *= 0.9;
    gBannerSpin[3] *= 0.9;
    if (input->code == MENU_INPUT_SELECT || input->code == MENU_INPUT_BACK) {
        if (state->cur >= OPTIONS_ROW_CREDITS || input->code == MENU_INPUT_BACK) {
            if (gMenuFadeDir == MENU_FADE_CLOSE && gMenuFadeDone == 0) {
                return 0;
            }
            menuFadeClose();
            fgSwingLeaveInit(4);
            gFgObjs[4]->anim->loop = 0;
            animPlay(gFgObjs[4], 1, 0, 0, 0.7f);
            return 1;
        }
    }
    fgSwingArrive(4);
    return 0;
}

s32 optionsStartSway(MenuInput *input, State *state) {
    gBannerSwayOff = 0;
    return 1;
}

/* Sets up the sound options screen: two 16-segment sliders, one for each of
 * the two volume levels (gMusicVolume on the upper row, gSfxVolume on the
 * lower; a segment past (level - 5) / 10 is dimmed to 0x5A), four banners,
 * the glove, and the horn and note sprites with their animation records. */
s32 optionsInit(MenuInput *input, State *state) {
    s32 i;

    menuFadeOpen();
    gBannerSpin[0] = 0.0f;
    gBannerSpin[1] = 0.0f;
    gBannerSpin[2] = 0.0f;
    gBannerSpin[3] = 0.0f;
    textSetFont(TEXT_FONT_BIG);
    for (i = 0; i < 16; i++) {
        screenObjAdd(&gMusicSlider[i], "sliderbit.bmp", i * 6 + 155, 80, 0, 1);
        gMusicSlider[i].a = 0xFF;
        gMusicSlider[i].r = 0xFF;
        gMusicSlider[i].g = 0x50;
        gMusicSlider[i].b = 0xFF;
        gMusicSlider[i].scaleX = 990;
        gMusicSlider[i].scaleY = 1450 - (16 - i) * 60;
        if ((f32)(gMusicVolume - 5) / 10.0 < i) {
            gMusicSlider[i].a = 0x5A;
        }
        screenObjAdd(&sSfxSlider[i], "sliderbit.bmp", i * 6 + 155, 110, 0, 1);
        sSfxSlider[i].a = 0xFF;
        sSfxSlider[i].r = 0x50;
        sSfxSlider[i].g = 0xFF;
        sSfxSlider[i].b = 0x50;
        sSfxSlider[i].scaleX = 990;
        sSfxSlider[i].scaleY = 1450 - (16 - i) * 60;
        if ((f32)(gSfxVolume - 5) / 10.0 < i) {
            sSfxSlider[i].a = 0x5A;
        }
    }
    fgObjCreate("newwave.ndo", -25.0f, 18.0f, 500.0f, 0.1f, 0.0f, 3.14f, 1.2f, 0.7f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[0], ACTOR_PART_ANIM);
    animPlay(gFgObjs[0], 0, 1, 1, 1.0f);
    gFgObjs[0]->scale.x = 1.3f;
    fgObjCreate("newwave.ndo", -25.0f, 70.0f, 500.0f, 0.1f, 0.0f, 3.14f, 1.0f, 0.7f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[1], ACTOR_PART_ANIM);
    animPlay(gFgObjs[1], 0, 1, 1, 1.1f);
    gFgObjs[1]->scale.x = 1.3f;
    fgObjCreate("newwave.ndo", -25.0f, -125.0f, 500.0f, 0.1f, 0.0f, 3.14f, 0.9f, 0.9f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[2], ACTOR_PART_ANIM);
    animPlay(gFgObjs[2], 0, 1, 1, 0.9f);
    gFgObjs[2]->scale.x = 1.3f;
    fgObjCreate("newwave.ndo", -25.0f, -70.0f, 500.0f, 0.1f, 0.0f, 3.14f, 0.9f, 0.9f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[3], ACTOR_PART_ANIM);
    animPlay(gFgObjs[3], 0, 1, 1, 0.9f);
    gFgObjs[3]->scale.x = 1.3f;
    fgObjCreate("newglove.ndo", 360.0f, 396.0f, 550.0f, 0.0f, 3.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[4], ACTOR_PART_ANIM);
    animPlay(gFgObjs[4], 0, 0, 0, 1.0f);
    animPlay(gFgObjs[4], 2, 1, 1, 1.0f);
    screenObjAdd(&sOptionsHorn, "horn0001.bmp", 270, 112, 0, 1);
    sOptionsHorn.frames = &gPclTex[33];
    sOptionsHorn.belowText = 0;
    screenObjAdd(&sOptionsNote, "note0001.bmp", 260, 70, 0, 1);
    sOptionsNote.frames = &gPclTex[34];
    sOptionsNote.belowText = 0;
    fgSwingInit(4);
    gFgSwingDir[0] = 3;
    gFgSwingDir[1] = 0;
    gFgSwingDir[2] = 1;
    gFgSwingDir[3] = 2;
    optionsUpdate(input, state);
    return 1;
}
