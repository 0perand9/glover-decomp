/*
 * vram 0x80117020-0x80118B70 (0x1B50 bytes, 4 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 6: 0x80100840-0x80100A70. First literal 0x80100864 (= pair +
 * 0x24), last one referenced from this text range 0x80100A64. Nothing
 * outside 0x80117020-0x80118B70 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100840, 0x80100A6C): the pair is the `#ident` lines below, and the
 * one word of non-zero debris at 0x80100A6C is an asm subsegment.
 *
 * LOWER boundary 0x80117020 -- FILL, the "cspbrk._" words described as records.c's upper seam.
 *
 * UPPER boundary 0x80118B70 -- FILL. jr $ra at 0x80118B60, delay slot 0x80118B64, then two words at
 * 0x80118B68 reading "tcstok._" -- _tcstok.
 *
 * Run 6 is referenced by 116 distinct literals from this text range and by
 * nothing outside it. Corroborating the seam from the rodata side: the 8 bytes
 * at 0x80100838, immediately before run 6's pair, read "char_tra" -- MSVC's
 * char_traits. The rodata inter-section padding is not zeroed any more than
 * the .text fill is; see notes/MAIN_CARVE.md for the same check on all 18
 * runs, and for why "pair - 0xC" must not be treated as a build stamp here.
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
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "title.h"
#include "wind.h"

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/game/menu.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The front-end state record and its menu items, as src/game/menu.c
 * recovered them. */

/* The sprite animation records, src/game/menu.c's table. */

extern Unk801F1B24 gPclTex[];
extern char *gMsgCredits[];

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

void func_8011FF08(ScreenSpr *node);
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void menuCameraOrbitUpdate(void);
void sndStartSound(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
f32  sinf(f32 x);

s32 optionsExit(MenuInput *arg0, State *arg1) {
    s32 i;

    if (gMenuFadeDone == 0) {
        optionsUpdate(arg0, arg1);
        fgSwingLeave(4);
        menuFadeWait();
        return 0;
    }
    fgObjsFree();
    for (i = 0; i < 16; i++) {
        func_8011FF08(&gMusicSlider[i]);
        func_8011FF08(&sSfxSlider[i]);
    }
    func_8011FF08(&sOptionsNote);
    func_8011FF08(&sOptionsHorn);
    return 1;
}

/* The sound options screen's per-frame draw and input.
 *
 * ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0c (the pad
 * behind an emptied `bc1fl` slot).  At the four selected-slider alphas cc1
 * writes `bc1fl / mul.s (annulled slot) / j / mul.s (slot)` and the ROM has
 * `mul / bc1fl / nop / nop / mul / j / nop`; without the rule the function is
 * one `nop` short at each of 0x80117A54, 0x80117C14, 0x80117DD8 and
 * 0x801180C8 (1317 instructions for 1321).
 *
 * What the ROM decided:
 *  - FADE is one expression written out at each use: 255 at full, and
 *    (110 - x) * 255 / 110 clamped at 0 once x is under 111 (the first test
 *    is against 111, the value against 110; both are the ROM's). Multiplied
 *    by the pulse it is `k * (c ? a : b)`, the product in each arm, which is
 *    where the four bc1fl sites come from.
 *  - the sliders' loop has a counter of its own (`j`, in $a2: no call in the
 *    loop); the actor loop's is `i` ($s0).
 *  - `sOptionsNote.unk0C` is set before `sOptionsHorn.unk0C`: the ROM anchors
 *    gFgSwingAmp's addresses on [2], the first one the block meets
 *    (la at 0x80117528, [1] and [0] at -4 and -8 off it in the loop).
 *  - the stick's step is narrowed to s16 before it is added (sll/sra 16 at
 *    0x80117458).
 *  - only slider 1 clicks (sndStartSound with a five-frame gap); case 0 has
 *    no such block in the ROM.
 *  - `arg1->cur >= 2` is a signed test (slti at 0x801184B4), as the
 *    switch in difficultyUpdate is.
 *  - no local buffer here: the frame's 8 bytes at 0x30($sp) are reload's
 *    (built without one the frame is the ROM's 0x70). */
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

s32 optionsUpdate(MenuInput *arg0, State *arg1) {
    s32 i;
    s32 j;

    textSetFont(TEXT_FONT_HELP);
    textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, TEXT_STATE_NEW, D_801EADF8[MSG_SLOT_BACK][gGameState[0].language], TEXT_ALIGN_CENTER);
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
    switch (arg1->cur) {
    case 0:
        gMusicVolume += (s16)(gPads[gPadPort].stickX / 30);
        break;
    case 1:
        gSfxVolume += (s16)(gPads[gPadPort].stickX / 30);
        if (gPads[gPadPort].stickX != 0) {
            if (sSfxClickDelay == 0) {
                sndStartSound(0x83, 100, 0x80, 0, -1);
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
    for (i = 0; i < D_801EC860; i++) {
        eulerToQuat(&gFgObjs[i]->orient, &gFgObjs[i]->rot.x);
    }
    if (arg1->cur == 1) {
        sOptionsHorn.a = FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) / 255.0f;
    } else {
        sOptionsHorn.a = FADE(gFgSwingAmp[0], 0xFF);
    }
    if (arg1->cur == 0) {
        sOptionsNote.a = FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) / 255.0f;
    } else {
        sOptionsNote.a = FADE(gFgSwingAmp[0], 0xFF);
    }
    if (arg1->cur == 2) {
        textPrint(gFgSwingAmp[0] + 173.0f, 161, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) / 255.0f, 1.0f, 1.0f, TEXT_STATE_NEW, gMsgCredits[gGameState[0].language], TEXT_ALIGN_CENTER);
    } else {
        textPrint(gFgSwingAmp[0] + 173.0f, 161, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, gMsgCredits[gGameState[0].language], TEXT_ALIGN_CENTER);
    }
    if (arg1->cur == 3) {
        textPrint(175, gFgSwingAmp[1] + 193.0f, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) / 255.0f, 1.0f, 1.0f, TEXT_STATE_NEW, D_801EAD20[MSG_MENU_HI_SCORES][gGameState[0].language], TEXT_ALIGN_CENTER);
    } else {
        textPrint(175, gFgSwingAmp[1] + 193.0f, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, D_801EAD20[MSG_MENU_HI_SCORES][gGameState[0].language], TEXT_ALIGN_CENTER);
    }
    textPrint(160, 30, 0xFF, 0xFF, 0xFF, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, TEXT_STATE_NEW, D_801EAD20[MSG_MENU_OPTIONS][gGameState[0].language], TEXT_ALIGN_CENTER);
    menuCameraOrbitUpdate();
    menuNavigate(arg0, arg1);
    if (arg0->code == MENU_INPUT_DOWN || arg0->code == MENU_INPUT_UP) {
        gBannerSpin[arg1->cur] = 6.28f;
    }
    gBannerSpin[0] *= 0.9;
    gBannerSpin[1] *= 0.9;
    gBannerSpin[2] *= 0.9;
    gBannerSpin[3] *= 0.9;
    if (arg0->code == MENU_INPUT_SELECT || arg0->code == MENU_INPUT_BACK) {
        if (arg1->cur >= 2 || arg0->code == MENU_INPUT_BACK) {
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

s32 optionsStartSway(MenuInput *arg0, State *arg1) {
    gBannerSwayOff = 0;
    return 1;
}

/* Sets up the sound options screen: two 16-segment sliders, one for each of
 * the two volume levels (gMusicVolume on the upper row, gSfxVolume on the
 * lower; a segment past (level - 5) / 10 is dimmed to 0x5A), four banners,
 * the glove, and the horn and note sprites with their animation records. */
s32 optionsInit(MenuInput *arg0, State *arg1) {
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
    actorAllocParts(gFgObjs[0], 4);
    animPlay(gFgObjs[0], 0, 1, 1, 1.0f);
    gFgObjs[0]->scale.x = 1.3f;
    fgObjCreate("newwave.ndo", -25.0f, 70.0f, 500.0f, 0.1f, 0.0f, 3.14f, 1.0f, 0.7f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[1], 4);
    animPlay(gFgObjs[1], 0, 1, 1, 1.1f);
    gFgObjs[1]->scale.x = 1.3f;
    fgObjCreate("newwave.ndo", -25.0f, -125.0f, 500.0f, 0.1f, 0.0f, 3.14f, 0.9f, 0.9f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[2], 4);
    animPlay(gFgObjs[2], 0, 1, 1, 0.9f);
    gFgObjs[2]->scale.x = 1.3f;
    fgObjCreate("newwave.ndo", -25.0f, -70.0f, 500.0f, 0.1f, 0.0f, 3.14f, 0.9f, 0.9f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[3], 4);
    animPlay(gFgObjs[3], 0, 1, 1, 0.9f);
    gFgObjs[3]->scale.x = 1.3f;
    fgObjCreate("newglove.ndo", 360.0f, 396.0f, 550.0f, 0.0f, 3.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
    actorAllocParts(gFgObjs[4], 4);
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
    optionsUpdate(arg0, arg1);
    return 1;
}
