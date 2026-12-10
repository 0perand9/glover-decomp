/*
 * vram 0x80110520-0x80112830 (0x2310 bytes, 5 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. All five functions are C. Method and
 * oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 3: 0x80100220-0x80100400. First literal 0x80100244 (= pair +
 * 0x24), last one referenced from this text range 0x801003F0. Nothing
 * outside 0x80110520-0x80112830 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100220, 0x801003FC): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x801003FC to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80110520 -- FILL. jr $ra at 0x80110510, delay slot 0x80110514, then two words of
 * non-zero fill 0x80110518..0x80110520 reading "len\0__im" -- _tcslen next
 * to the PE import-thunk prefix __imp_. Not code, not program data.
 *
 * UPPER boundary 0x80112830 -- FILL. jr $ra at 0x80112824, delay slot 0x80112828 (sltiu $v0,$v0,1), then
 * one word 0x0A00CCA8 at 0x8011282C. find_boundaries.py does NOT report
 * this seam because that word decodes as a syntactically valid `j`; its
 * target is 0x800332A0, which is not in the ROM's address space, so it
 * cannot be an instruction that ever executes.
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

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/game/menu.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* src/game/game.c's save slot. */

/* The front-end state record and its menu items, as src/game/menu.c
 * recovered them. An item's unk0C is called when the state is left. */

extern s32      gSlotCopying;
extern s32      gSlotPrompt;
extern s32      gSlotPicking;
extern s32      D_801E65AC;
extern s32      gSlotRowY;
extern s32      gSlotStickDelay;

/* THIS OBJECT'S .data, vram 0x801E65A0..0x801E65BC (ROM 0xE75A0..0xE75BC),
 * in the ROM's order: 16-aligned behind "@@8" debris; the word at
 * 0x801E65BC (0x3C), which nothing references, is not claimed.
 * notes/code_80110520_DATA.md. gMenuActive is declared in include/slotsel.h. */
s32 gSlotCopying = 0;
s32 gSlotPrompt = 0;
s32 gSlotPicking = 0;
s32 D_801E65AC = 0;
s32 gMenuActive = 1;
s32 gSlotRowY = 35;
s32 gSlotStickDelay = 8;
extern u8       D_801EC7A7;
/* The object's .bss, 0x801F65A8..0x801F6866 (notes/code_80110520_DATA.md):
 * the six slot sprites and two scalars. */
ScreenSpr gSlotSprites[6];
s32 gSlotAction;
s16 gSlotCopySrc;
extern ScreenSpr     gMenuCursor;
/* The name drawn on an empty slot, by language. */
/* The slot screen's texts, [text][language]. The ROM scales the two indices
 * separately (0x80111694), and cse reaches [11][lang] as -0xC off the
 * register holding &[12] (0x80110938) and [8][lang] as +0x18 off &[6]
 * (0x80111B14). */

int  abs(int x);
s32  sprintf(char *s, const char *fmt, ...);
f32  sinf(f32 x);
void menuFadeClose(void);
void func_8010E558(void);
void menuFadeOpen(void);
void fgSwingInit(s32 n);
void fgSwingLeaveInit(s32 n);
void fgSwingArrive(s32 n);
s32  menuNavigate(MenuInput *input, State *state);
s32  saveSlotIsEmpty(s32 slot);
void menuCameraOrbitUpdate(void);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void fgSwingLeave(s32 n);
void screenSprFree(ScreenSpr *node);
s32  slotSelUpdate(MenuInput *arg0, State *arg1);

/* Starts or ends a slot copy: the first press remembers the slot under the
 * cursor as the source, the second asks to overwrite if the cursor has moved.
 * It is a menu item's callback (gMenuStates[2].items[3].unk0C, the word at
 * 0x801E5B00), and slotSelUpdate's case 3 calls it: its body is in the ROM there, statement
 * for statement (0x801120D0), and nothing in the ROM jumps to it.
 *
 * `__inline`, without `static`, gives both copies with the object compiled
 * -O2 as the Makefile has it; without the keyword the call is a jal (1867 of
 * slotSelUpdate's 1896 words). Compiled -O3 no keyword is needed: all five
 * functions are byte-identical with it and without it, and the object's
 * three other calls into itself are the ones -finline-functions leaves alone
 * (saveSlotIsEmpty, defined after its caller; slotSelUpdate, 1896 words). So
 * the bytes do not say which of the two the original had. */
__inline void slotSelCopyToggle(void) {
    if (gSlotCopying == 0) {
        gSlotCopySrc = gSaveSlotIndex;
    } else if (gSaveSlotIndex != gSlotCopySrc) {
        gSlotPrompt = 1;
    }
    gSlotCopying = gSlotCopying == 0;
    gMenuStep--;
}

/* The save-slot screen, drawn and run every frame: the heading, the six
 * slots with their names, and under them either the three buttons (start,
 * erase, copy) or, while gSlotPrompt is set, the two answers to the erase /
 * overwrite prompt. gSlotPicking is the slot page (a button was chosen and the
 * cursor is on the slots; the chosen button is kept in gSlotAction and the
 * slot's time and completion are shown), gSlotCopying the copy in progress
 * (source slot gSlotCopySrc) and gSaveSlotIndex the slot under the cursor.
 *
 * What the ROM decided, each with the alternative measured (words of 1896):
 *  - the third button's text row is `gSlotCopying + 2 + (gSlotCopying ?
 *    (gSaveSlotIndex == gSlotCopySrc) : 0)`: copy, paste, and cancel on the source
 *    slot. The ROM (0x80111644) reads gSlotCopying once, has `+ 2` in a
 *    register ahead of both tests, and multiplies by three in each arm on a
 *    different register (the + 3 arm and the + 2 arm) with only the `sll 2`
 *    shared. That is fold distributing `+` over a conditional operand, which
 *    wraps the other operand in a SAVE_EXPR, and then `* 12` over the result:
 *    (S, c1 ? (c2 ? (S + 1) * 12 : S * 12) : S * 12). fold does it for a
 *    `?:` or a comparison, not for `&&`: `+ (gSlotCopying && ...)` is a
 *    store-flag (1869), and with the conditional around the whole row,
 *    `c ? gSlotCopying + 3 : gSlotCopying + 2` or `gSlotCopying + (c ? 3 : 2)`,
 *    there is no SAVE_EXPR, the false arm reloads gSlotCopying and jump2 merges
 *    the multiplies (1880; a conditional over the rows or over the strings
 *    1873, 1872). `(c2 ? 1 : 0)` inside and `!= 0` on the test are the same
 *    bytes as this.
 *  - `arg0->code = 6; gSlotPicking = 0; arg1->cur = gSlotAction;` (B on the
 *    slot page, 0x80111CF8) loads gSlotAction ahead of the store through
 *    arg0: the store is a member store. See MenuInput in include/menu.h.
 *  - three more counters than `i` and `j`: the completion count's loop has
 *    its own ($t2, with the five shift amounts in $a1-$a3/$t0/$t1) and so
 *    has the loop that sets the actors' unk26 ($v1). With `i` for the first
 *    the counter takes $s0; with one variable for the two of them the first
 *    loop's counter takes $a1 and its five givs each move up a register.
 *  - `count` is unsigned (multu/srl for `* 100 / 90` at 0x80110870) and is
 *    zeroed ahead of the `if`, between the two stores it sits between in
 *    the ROM (0x80110758).
 *  - the slot name's x is `i * 50 + (s16)(xoff + 35)`: the ROM adds 35 to
 *    the offset and then the i * 50 induction variable, which starts at 0
 *    (0x80110CF8, 0x80110DC0). Without the narrowing fold moves the 35 onto
 *    i * 50 whichever way the sum is associated (1892, 1889: the variable
 *    then starts at 0x23 and the addiu is gone); the cast around the whole
 *    sum or on the left (1892, 1889, 1894) and an s16 `xoff` (1886, 1885,
 *    1885, 1888) give other code. It is a cast to the parameter's own type
 *    and the only spelling found.
 *  - the erase prompt's second line is drawn by two calls, one per arm of
 *    `lang == 2` (0.8f wide in that language); the ROM has the argument
 *    stores in both arms (0x80111AB0, 0x80111ADC).
 *  - `gFgObjs[2]->alpha = 0` twice in a row is the ROM's (0x801116E8,
 *    0x801116F4).
 *  - case 2 walks down with `i - 1` as the index (`for (i = 6; i > 0;
 *    i--)`): the ROM keeps i and i - 1 in two registers and does not reduce
 *    the index (0x80112210). `for (i = 5; i >= 0; i--)` is reduced to a
 *    walking offset.
 *  - the three `arg1->cur = 0; gSlotAction = k; gSlotPicking = 1;` tails are
 *    in that order (six orders measured; the others leave a store in the
 *    wrong place or the first tail merged into the other two).
 *  - case 3's toggle is a call of slotSelCopyToggle, expanded in place (see
 *    there). Written out statement by statement it is the same bytes.
 *  - `arg1->cur` (s32) is tested signed throughout (bgtz/blez/slti at
 *    0x80111114, 0x80111138, 0x80111B4C, 0x80111D4C). */

/* The selected item's alpha, swinging between 76 and 256; a button's alpha
 * (pulsing if it is the current item, halved or dimmed while a copy is in
 * progress) and its scale. Each use in the ROM is the expression in full. */
#define PULSE(k) (sinf(gMenuTimer * (k)) * 90.0f + 128.0f + 38.0f)
#define ITEM_ALPHA(n) \
    ((arg1->cur == (n)) ? ((gSlotCopying != 0) ? pulse / 2.0f : pulse) : ((gSlotCopying != 0) ? 0x80 : 0xFF))
#define ITEM_SCALE(n) ((arg1->cur == (n)) ? 1.0f : 0.8f)

s32 slotSelUpdate(MenuInput *arg0, State *arg1) {
    char buf[256];
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    u32 count;
    s32 xoff;
    f32 pulse;
    s32 saved;

    textSetFont(1);
    textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[10][gGameState[0].language], 1);
    textSetFont(0);
    gSlotSprites[0].x = 35.0f - gFgSwingAmp[2];
    gSlotSprites[1].x = 85.0f - gFgSwingAmp[1];
    gSlotSprites[2].x = 135.0f - gFgSwingAmp[0];
    gSlotSprites[3].x = gFgSwingAmp[0] + 185.0f;
    gSlotSprites[4].x = gFgSwingAmp[1] + 235.0f;
    gSlotSprites[5].x = gFgSwingAmp[2] + 285.0f;
    gFgObjs[0]->scale.x = 1.5f;
    gFgObjs[1]->scale.x = 1.5f;
    gFgObjs[2]->scale.x = 1.5f;
    gFgObjs[2]->scale.y = 1.0f;
    count = 0;
    gFgSwingStage[4] = 1;
    gFgObjs[2]->scale.z = 1.0f;
    if (gSlotPicking != 0) {
        for (k = 0; k < 6; k++) {
            if ((gSaveSlots[gSaveSlotIndex].unk04 >> (k * 5)) & 1) {
                count += 2;
            }
            if ((gSaveSlots[gSaveSlotIndex].unk04 >> (k * 5 + 1)) & 1) {
                count += 2;
            }
            if ((gSaveSlots[gSaveSlotIndex].unk04 >> (k * 5 + 2)) & 1) {
                count += 2;
            }
            if ((gSaveSlots[gSaveSlotIndex].unk04 >> (k * 5 + 3)) & 1) {
                count += 3;
            }
            if ((gSaveSlots[gSaveSlotIndex].unk04 >> (k * 5 + 4)) & 1) {
                count += 2;
            }
            count += (gSaveSlots[gSaveSlotIndex].unk08 >> (k * 5)) & 1;
            count += (gSaveSlots[gSaveSlotIndex].unk08 >> (k * 5 + 1)) & 1;
            count += (gSaveSlots[gSaveSlotIndex].unk08 >> (k * 5 + 2)) & 1;
            count += (gSaveSlots[gSaveSlotIndex].unk08 >> (k * 5 + 4)) & 1;
        }
        count = count * 100 / 90;
        textSetFont(1);
        sprintf(buf, D_801EADF8[12][gGameState[0].language], gSaveSlots[gSaveSlotIndex].unk0C,
                (gSaveSlots[gSaveSlotIndex].unk10 < 3) ? 3 : gSaveSlots[gSaveSlotIndex].unk10);
        textPrint(160, 80, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, buf, 1);
        sprintf(buf, D_801EADF8[11][gGameState[0].language], count);
        textPrint(160, 90, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, buf, 1);
        textSetFont(0);
    }
    if (gSlotPrompt != 0) {
        gFgObjs[0]->scale.x = 0.9f;
        gFgObjs[1]->scale.x = 0.9f;
        gFgObjs[2]->scale.x = 0.0f;
        gFgObjs[2]->scale.y = 0.0f;
        gFgSwingStage[4] = 2;
        gFgSwingStage[5] = 3;
        gFgObjs[2]->scale.z = 0.0f;
    }
    for (i = 0; i < 6; i++) {
        if (i == gSaveSlotIndex && (gSlotPicking != 0 || gSlotCopying != 0)) {
            gSlotSprites[i].r = 0xFF;
            gSlotSprites[i].g = 0xFF;
            gSlotSprites[i].b = 0xFF;
            gSlotSprites[i].a = (arg1->cur == 0) ? PULSE(0.65) : 0xFF;
            gSlotSprites[i].scaleX = 1500;
            gSlotSprites[i].scaleY = 1500;
        } else if (gSlotCopying != 0 && i == gSlotCopySrc) {
            gSlotSprites[i].r = 0xFF;
            gSlotSprites[i].g = 100;
            gSlotSprites[i].b = 100;
            gSlotSprites[i].a = 0xFF;
            gSlotSprites[i].scaleX = 1400;
            gSlotSprites[i].scaleY = 1400;
        } else {
            gSlotSprites[i].r = 155;
            gSlotSprites[i].g = 155;
            gSlotSprites[i].b = 155;
            gSlotSprites[i].a = 0xFF;
            gSlotSprites[i].scaleX = 0x400;
            gSlotSprites[i].scaleY = 0x400;
        }
    }
    if (arg1->cur == 0 || gSlotCopying != 0) {
        if (gMenuActive != 0 && gSlotPrompt == 0 && gMenuFadeDone != 0) {
            if (abs(gPads[gPadPort].stickX) > 20) {
                if (gSlotStickDelay == 0) {
                    if (gPads[gPadPort].stickX > 0) {
                        if (gSaveSlotIndex < 5) {
                            gSaveSlotIndex++;
                            sfxPlay(0xD4, 100, 0x80, 0x80);
                        }
                    } else if (gSaveSlotIndex > 0) {
                        sfxPlay(0xD4, 100, 0x80, 0x80);
                        gSaveSlotIndex--;
                    }
                    gSlotStickDelay = 8;
                }
            }
        }
        if (gSlotStickDelay != 0) {
            gSlotStickDelay--;
        }
    } else {
        gSlotStickDelay = 8;
    }
    textSetFont(1);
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
        textSetFont(1);
        if (saveSlotIsEmpty(i)) {
            textPrint(i * 50 + (s16)(xoff + 35), gSlotRowY + 30, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, D_801EAD20[5][gGameState[0].language], 1);
        } else {
            textPrint(i * 50 + (s16)(xoff + 35), gSlotRowY + 30, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1, &gSaveSlots[i], 1);
        }
        textSetFont(0);
    }
    textSetFont(0);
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
    for (j = 0; j < D_801EC860; j++) {
        eulerToQuat(&gFgObjs[j]->orient, &gFgObjs[j]->rot.x);
    }
    if (gSlotCopying == 0) {
        if (arg1->cur == 0) {
            arg1->items[0].x = gSaveSlotIndex * 50 + 35;
        }
        if (gMenuActive != 0) {
            menuNavigate(arg0, arg1);
        }
        if (arg1->cur <= 0) {
            if (gSlotPicking == 0) {
                arg1->cur = 1;
            }
        }
        if (arg1->cur > 0) {
            if (gSlotPicking != 0) {
                arg1->cur = 0;
            }
        }
    } else {
        gMenuCursor.x -= (gMenuCursor.x - (f32)(gSaveSlotIndex * 50 + 35)) / 3.0f;
        gMenuCursor.y -= (gMenuCursor.y - 60.0f) / 3.0f;
    }
    if (gSlotPrompt == 0) {
        for (m = 0; m < D_801EC860; m++) {
            gFgObjs[m]->alpha = 0xFF;
        }
        saved = arg1->cur;
        if (gSlotPicking != 0) {
            arg1->cur = gSlotAction;
        }
        textPrint(gFgSwingAmp[0] + 160.0f, gSlotRowY + 95, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(1), ITEM_SCALE(1), ITEM_SCALE(1), 1, D_801EADF8[0][gGameState[0].language], 1);
        textPrint(160.0f - gFgSwingAmp[1], gSlotRowY + 126, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(2), ITEM_SCALE(2), ITEM_SCALE(2), 1, D_801EADF8[1][gGameState[0].language], 1);
        textPrint(gFgSwingAmp[2] + 160.0f, gSlotRowY + 159, 0xFF, 0xFF, 0xFF, (arg1->cur == 3) ? pulse : 0xFF, ITEM_SCALE(3), ITEM_SCALE(3), 1,
                      D_801EADF8[gSlotCopying + 2 + (gSlotCopying ? (gSaveSlotIndex == gSlotCopySrc) : 0)][gGameState[0].language], 1);
        arg1->cur = saved;
    } else {
        gFgObjs[2]->alpha = 0;
        gFgObjs[2]->alpha = 0;
        textPrint(gFgSwingAmp[0] + 160.0f, gSlotRowY + 124, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(2), ITEM_SCALE(2), ITEM_SCALE(2), 1, D_801EADF8[5][gGameState[0].language], 1);
        textPrint(160.0f - gFgSwingAmp[0], gSlotRowY + 159, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(3), ITEM_SCALE(3), ITEM_SCALE(3), 1, D_801EADF8[6][gGameState[0].language], 1);
        textSetFont(1);
        textPrint(gFgSwingAmp[0] + 160.0f, gSlotRowY + 78, 0xFF, 50, 50, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[7][gGameState[0].language], 1);
        if (gGameState[0].language == 2) {
            textPrint(160.0f - gFgSwingAmp[0], gSlotRowY + 93, 0xFF, 50, 50, 0xFF, 0.8f, 1.0f, 1, D_801EADF8[8][gGameState[0].language], 1);
        } else {
            textPrint(160.0f - gFgSwingAmp[0], gSlotRowY + 93, 0xFF, 50, 50, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[8][gGameState[0].language], 1);
        }
        textSetFont(0);
        if (arg1->cur < 2) {
            arg1->cur = 2;
        }
        if (arg1->cur > 3) {
            arg1->cur = 3;
        }
        if (arg0->code == 4) {
            arg0->code = 6;
            if (arg1->cur == 2) {
                if (gSlotPrompt == 2) {
                    arg0->code = 4;
                    gMenuActive = 0;
                    arg1->cur = 1;
                    gSlotPrompt = 3;
                } else {
                    gSaveSlots[gSaveSlotIndex] = gSaveSlots[gSlotCopySrc];
                    saveStoreSlots();
                    saveStoreChecksums();
                    gSlotPrompt = 0;
                    arg1->cur = 3;
                }
            } else {
                if (gSlotPrompt == 2) {
                    arg1->cur = 2;
                }
                gSlotPrompt = 0;
            }
        }
    }
    if (gPads[gPadPort].pressed[1] != 0) {
        if (gSlotCopying != 0) {
            gSaveSlotIndex = gSlotCopySrc;
        } else if (gSlotPicking != 0) {
            arg0->code = 6;
            gSlotPicking = 0;
            arg1->cur = gSlotAction;
        }
    }
    if (gSlotPicking != 0) {
        gFgSwingStage[5] = 0;
    }
    if (arg0->code == 0 || arg0->code == 1) {
        if (arg1->cur > 0) {
            gBannerSpin[arg1->cur - 1] = 6.28f;
        }
    }
    gBannerSpin[0] *= 0.9;
    gBannerSpin[1] *= 0.9;
    gBannerSpin[2] *= 0.9;
    if (arg0->code == 5) {
        if (gSlotPrompt == 0) {
            gMenuNextState = 1;
            gSlotPicking = 0;
            menuFadeClose();
            gSlotCopying = 0;
            gSlotPrompt = 0;
            fgSwingLeaveInit(3);
            D_801E65AC = 1;
            gMenuActive = 0;
            return 1;
        }
        gSlotPicking = 0;
        gSlotPrompt = 0;
    }
    if (gSlotPrompt != 0) {
        gMenuCursorXOff = 40.0f;
    } else {
        gMenuCursorXOff = 0.0f;
    }
    if (arg0->code == 4) {
        if (gSlotCopying != 0) {
            sfxPlay(0xD8, 100, 0x80, 0x80);
        }
        switch (arg1->cur) {
        case 0:
            switch (gSlotAction) {
            case 1:
                if (gSaveSlots[gSaveSlotIndex].unk00 == 0xD) {
                    arg1->cur = 2;
                    gMenuNextState = 5;
                    gSlotPicking = 0;
                    menuFadeClose();
                    gMenuActive = 0;
                    fgSwingLeaveInit(3);
                } else {
                    gMenuActive = 0;
                    gMenuExitFade = 1;
                    menuFadeClose();
                    gSlotPicking = 0;
                    fgSwingLeaveInit(3);
                }
                return 1;
            case 2:
                if (gSaveSlots[gSaveSlotIndex].unk00 == 0xD) {
                    arg1->cur = 2;
                    gSlotPicking = 0;
                    menuFadeClose();
                    fgSwingLeaveInit(3);
                    gMenuActive = 0;
                    return 1;
                }
                gSlotPrompt = 2;
                gSlotPicking = 0;
                arg1->cur = 2;
                break;
            case 3:
                if (saveSlotIsEmpty(gSaveSlotIndex)) {
                    if (gSlotCopying != 0) {
                        gSaveSlots[gSaveSlotIndex] = gSaveSlots[gSlotCopySrc];
                        saveStoreSlots();
                        saveStoreChecksums();
                        gSlotPrompt = 0;
                        gSlotPicking = 0;
                        gSlotCopying = 0;
                        arg1->cur = 3;
                        break;
                    }
                }
                slotSelCopyToggle();
                if (gSlotCopying == 0) {
                    gSlotPicking = 0;
                    arg1->cur = 3;
                }
                break;
            }
            break;
        case 1:
            if (gSlotPrompt == 3) {
                menuFadeClose();
                gSlotPicking = 0;
                arg1->cur = 2;
                fgSwingLeaveInit(3);
                gMenuActive = 0;
                return 1;
            }
            gSaveSlotIndex = 0;
            for (i = 0; i < 6; i++) {
                if (gSaveSlots[i].unk00 != 0xD) {
                    gSaveSlotIndex = i;
                }
            }
            arg1->cur = 0;
            gSlotAction = 1;
            gSlotPicking = 1;
            break;
        case 2:
            for (i = 6; i > 0; i--) {
                if (gSaveSlots[i - 1].unk00 == 0xD) {
                    gSaveSlotIndex = i - 1;
                }
            }
            arg1->cur = 0;
            gSlotAction = 2;
            gSlotPicking = 1;
            break;
        case 3:
            gSaveSlotIndex = 0;
            for (i = 0; i < 6; i++) {
                if (gSaveSlots[i].unk00 != 0xD) {
                    gSaveSlotIndex = i;
                }
            }
            arg1->cur = 0;
            gSlotAction = 3;
            gSlotPicking = 1;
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

s32 slotSelInit(MenuInput *arg0, State *arg1) {
    menuFadeOpen();
    gSaveSlotIndex = 0;
    arg1->cur = 1;
    fgObjCreate("newwave.ndo", 0.0f, -125.0f, 500.0f, 3.14f, 0.0f, 0.0f, 3.3f, 1.2f, 1.0f, 255);
    actorAllocParts(gFgObjs[0], 4);
    animPlay(gFgObjs[0], 0, 1, 1, 0.8f);
    gFgObjs[0]->scale.x = 1.5f;
    fgObjCreate("newwave.ndo", 0.0f, -70.0f, 500.0f, 3.14f, 0.0f, 3.14f, 3.3f, 1.2f, 1.0f, 255);
    actorAllocParts(gFgObjs[1], 4);
    animPlay(gFgObjs[1], 0, 1, 1, 1.1f);
    gFgObjs[1]->scale.x = 1.5f;
    fgObjCreate("newwave.ndo", 0.0f, -15.0f, 500.0f, 3.14f, 0.0f, 0.0f, 3.6f, 1.2f, 1.0f, 255);
    actorAllocParts(gFgObjs[2], 4);
    animPlay(gFgObjs[2], 0, 1, 1, 1.0f);
    gFgObjs[2]->scale.x = 1.5f;
    screenObjAdd(&gSlotSprites[0], "saveslot.bmp", 0x3C, gSlotRowY + 5, 0, 1);
    screenObjAdd(&gSlotSprites[1], "saveslot.bmp", 0x64, gSlotRowY + 5, 0, 1);
    screenObjAdd(&gSlotSprites[2], "saveslot.bmp", 0x8C, gSlotRowY + 5, 0, 1);
    screenObjAdd(&gSlotSprites[3], "saveslot.bmp", 0xB4, gSlotRowY + 5, 0, 1);
    screenObjAdd(&gSlotSprites[4], "saveslot.bmp", 0xDC, gSlotRowY + 5, 0, 1);
    screenObjAdd(&gSlotSprites[5], "saveslot.bmp", 0x104, gSlotRowY + 5, 0, 1);
    fgSwingInit(3);
    gFgSwingDir[0] = 1;
    gFgSwingDir[1] = 2;
    gFgSwingDir[2] = 3;
    gFgSwingDir[3] = 0;
    slotSelUpdate(arg0, arg1);
    D_801E65AC = 0;
    return 1;
}

s32 slotSelDone(MenuInput *arg0, State *arg1) {
    if (gMenuFadeDone == 0) {
        slotSelUpdate(arg0, arg1);
        fgSwingLeave(3);
        func_8010E558();
        return 0;
    }
    if (gMenuNextState != 8) {
        D_801EC7A7 = 1;
    }
    stopDrawing("slotseldone");
    screenSprFree(&gSlotSprites[0]);
    screenSprFree(&gSlotSprites[1]);
    screenSprFree(&gSlotSprites[2]);
    screenSprFree(&gSlotSprites[3]);
    screenSprFree(&gSlotSprites[4]);
    screenSprFree(&gSlotSprites[5]);
    gSlotPrompt = 0;
    fgObjsFree();
    if (D_801E65AC == 0) {
        if (arg1->items[arg1->cur].onLeave != NULL) {
            D_801F6C88 = 1;
            arg1->items[arg1->cur].onLeave();
            return 0;
        }
    } else {
        D_801E65AC = 0;
    }
    gMenuActive = 0;
    return 1;
}

s32 saveSlotIsEmpty(s32 slot) {
    return gSaveSlots[slot].unk00 == 0xD;
}
