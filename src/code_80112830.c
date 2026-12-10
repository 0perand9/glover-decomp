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
 * LOWER boundary 0x80112830 -- FILL, the 0x0A00CCA8 word described as code_80110520.c's upper seam.
 *
 * UPPER boundary 0x80114740 -- FILL. jr $ra at 0x80114730, delay slot 0x80114734, then two words at
 * 0x80114738 reading "ength.__" -- the tail of _tcslen/wcslen next to
 * __imp_.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"

/* The object's .bss, 0x801F69D0..0x801F6C8C (notes/code_80112830_DATA.md).
 * include/variables.h declares both, in this order (the header's .bss rule). */
ScreenSpr D_801F69D0[6];
/* Written here and by code_80110520. */
s32 D_801F6C88;

#include "variables.h"

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/code_8010E0D0.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The front-end state record and its menu items, as src/code_8010E0D0.c
 * recovered them. An item's unk0C is called when the state is left. */

/* The actor's graphics chain, src/code_8010E0D0.c's spelling of it. */

/* The save slot as src/code_8011C7F0.c recovered it. */

extern u8       D_80092030[];
extern u8       D_800B7830[];
extern s32      gTitleBannerXOff;
extern u8       gDemoIndex;
extern u8       D_801F1CD4[0x10];
extern ScreenSpr     D_801F9208;

void func_8010E558(void);
void menuFadeOpen(void);
void fgSwingInit(s32 n);
void killTitle(void);
void fgSwingLeave(s32 n);
void func_8011F9F4(void);
void stNewLevel(s32 level);
void func_8012BEE0(void);
void func_8014A50C(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_801BB9AC(s32 arg0, s32 arg1);
s32  titleUpdate(MenuInput *arg0, State *arg1);

void titleEnter(void) {
    textSetFont(0);
    D_801EC7F0 = 0;
    sprListInit();
    if (D_801F9208.unk24 == NULL) {
        func_8014A50C(&D_801F9208, "glob01.bmp", 0x69, 0x3C, 0, 1);
        D_801F9208.unk70 = D_801F1CD4;
        D_801F9208.unk6C = 0;
    }
    gMenuActive = 1;
    gTextScale = 1.0f;
}

/* Sets up the title screen: four "newwave.ndo" banners built by hand (the
 * calls fgObjCreate makes, with a name of their own for the allocation and
 * no quaternion pass), the glove as the fifth foreground actor, and the four
 * swing slots. The banners are shifted sideways by gTitleBannerXOff. */
s32 initTitleWait(MenuInput *arg0, State *arg1) {
    menuFadeOpen();
    gMenuActive = 1;
    arg1->cur = 1;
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
    func_80142928(gFgObjs[0], "newwave.ndo", -15.0f, -30.0f, 400.0f, 0);
    gFgObjs[0]->unk78.z = 3.14f;
    gFgObjs[0]->unk78.y = 0.0f;
    gFgObjs[0]->unk78.x = -0.2f;
    gFgObjs[0]->unk26 = 0xFF;
    gFgObjs[0]->unkC8->unk0C->flags.h.h32 |= 2;
    func_80142700(gFgObjs[0], 4);
    func_80133998(gFgObjs[0], 0, 1, 1, 1.0f);
    gFgObjs[1] = jalloc(0xE4, 1, "TitA1");
    func_80142928(gFgObjs[1], "newwave.ndo", -15.0f, 35.0f, 400.0f, 0);
    gFgObjs[1]->unk78.z = 3.14f;
    gFgObjs[1]->unk78.y = 0.0f;
    gFgObjs[1]->unk78.x = -0.2f;
    gFgObjs[1]->unkBC.y = 0.6f;
    gFgObjs[1]->unk26 = 0xFF;
    gFgObjs[1]->unkC8->unk0C->flags.h.h32 |= 2;
    func_80142700(gFgObjs[1], 4);
    func_80133998(gFgObjs[1], 0, 1, 1, 0.8f);
    gFgObjs[2] = jalloc(0xE4, 1, "TitA1");
    func_80142928(gFgObjs[2], "newwave.ndo", -15.0f, 95.0f, 400.0f, 0);
    gFgObjs[2]->unk78.z = 3.14f;
    gFgObjs[2]->unk78.y = 0.0f;
    gFgObjs[2]->unk26 = 0xFF;
    gFgObjs[2]->unkC8->unk0C->flags.h.h32 |= 2;
    func_80142700(gFgObjs[2], 4);
    func_80133998(gFgObjs[2], 0, 1, 1, 1.1f);
    gFgObjs[3] = jalloc(0xE4, 1, "TitA1");
    func_80142928(gFgObjs[3], "newwave.ndo", -15.0f, -90.0f, 400.0f, 0);
    gFgObjs[3]->unk78.z = 3.14f;
    gFgObjs[3]->unk78.y = 0.0f;
    gFgObjs[3]->unk26 = 0xFF;
    gFgObjs[3]->unkC8->unk0C->flags.h.h32 |= 2;
    func_80142700(gFgObjs[3], 4);
    func_80133998(gFgObjs[3], 0, 1, 1, 1.1f);
    D_801EC860 = 4;
    fgObjCreate("newglove.ndo", 325.0f, 396.0f, 550.0f, 0.0f, 3.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
    func_80142700(gFgObjs[4], 4);
    func_80133998(gFgObjs[4], 0, 0, 0, 1.0f);
    func_80133998(gFgObjs[4], 3, 0, 1, 1.0f);
    func_80133998(gFgObjs[4], 2, 1, 1, 1.0f);
    gFgObjs[0]->unk34.x += gTitleBannerXOff;
    gFgObjs[1]->unk34.x += gTitleBannerXOff;
    gFgObjs[2]->unk34.x += gTitleBannerXOff;
    gFgObjs[3]->unk34.x += gTitleBannerXOff;
    fgSwingInit(4);
    gMenuCursorXOff = 0.0f;
    titleUpdate(arg0, arg1);
    menuFadeOpen();
    startDrawing("inittitlewait");
    return 1;
}

s32 titleExit(MenuInput *arg0, State *arg1) {
    if (gMenuFadeDone == 0) {
        fgSwingLeave(4);
        if (gMenuNextState == 9 || gMenuNextState == 12) {
            gMenuExitFade = 1;
        }
        func_8010E558();
        titleUpdate(arg0, arg1);
        return 0;
    }
    /* Nested, not one && chain: fold would merge the 3 and 4 tests into a
     * range check, and the ROM compares 3, 4 and 2 one at a time. */
    if (gMenuNextState != 3) {
        if (gMenuNextState != 4) {
            if (gMenuNextState != 2) {
                stopDrawing("donttitleweair");
                memFill(D_80092030, 0, 0x25800);
                memFill(D_800B7830, 0, 0x25800);
            }
        }
    }
    fgObjsFree();
    gMenuActive = 1;
    if (arg1->items[arg1->cur].unk0C != NULL && D_801F6C88 != 0) {
        arg1->items[arg1->cur].unk0C();
        return 0;
    }
    return 1;
}

s32 titleStartSway(void *arg0, void *arg1) {
    titleUpdate(arg0, arg1);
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
 *  - the selected entry's brightness is `gTitleItemBright[i] / 255` in all four
 *    arms, not `[0]`..`[3]`: 1374 against 1124. cse folds the index inside
 *    each `if (i == k)` (the ROM's absolute `lw %lo(gTitleItemBright + 4k)`), but
 *    the address pseudos they leave behind are loop.c movables: with them
 *    gTitleItemBright's address has savings 5 and life 5, which at the threshold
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
 *  - the two clamps test `gTitleItemBrightTarget[i] < gTitleItemBright[i]` and `>` with the
 *    target on the left: 1395 against 1382. The later of the two loads is
 *    the giv loop.c reduces first, and the ROM steps gTitleItemBright's pointer
 *    ahead of gTitleItemBrightTarget's (0x801140E8, 0x80114108).
 *  - both clamps have an `else` that stores the target, so the second undoes
 *    the first's step: the ROM's own logic.
 *  - `arg1->cur > 0` is a signed test (blez at 0x801143A8), as
 *    optionsUpdate's and difficultyUpdate's are.
 *  - D_801F69D0 is six ScreenSpr directly ahead of D_801F6C88 (0x801F69D0 +
 *    6 * 0x74 = 0x801F6C88); the ROM walks their unk0C from 0x801F69DC in
 *    steps of 0x74. Nothing else in the ROM references them.
 *  - the cursor's easing in the `else` of `gMenuFadeDone != 0` is the head of
 *    menuNavigate (src/code_8010E0D0.c) written out again.
 *  - D_801E7584 is gGameState[0].unk54 and D_801FB108 is
 *    D_801FAA90[4].unk036[2] (notes/reconcile/BLOCKERS.md). */
extern s32      gTitleItemBrightTarget[4];
extern s32      gTitleItemBright[4];
extern f32      D_801E65E8[4];
extern f32      D_801E65F8[4];
extern u8       gTitleTextR;
extern u8       gTitleTextG;
extern u8       gTitleTextB;
extern s32      gTitleIdleTimer;

/* THIS OBJECT'S .data, vram 0x801E65C0..0x801E662D (ROM 0xE75C0..0xE762D),
 * in the ROM's order: 16-aligned; it ends with the u8 gDemoIndex, and "amb"
 * debris follows from 0x801E662D. notes/code_80112830_DATA.md. gSfxVolume,
 * gMusicVolume, gBannerSwayOff and gBannerSpin are declared in variables.h (other
 * files use them). */
s32 gSfxVolume = 110;
s32 gMusicVolume = 110;
s32 gTitleItemBrightTarget[4] = { 255, 127, 127, 127 };
s32 gTitleItemBright[4] = { 255, 127, 127, 127 };
f32 D_801E65E8[4] = { 0.2f, 0.01f, 0.01f, 0.01f };
f32 D_801E65F8[4] = { 0.2f, 0.01f, 0.01f, 0.01f };
s32 gBannerSwayOff = 31;
s32 gTitleBannerXOff = -40;
/* UNKNOWN: a word holding -110 that no symbol names; it is what
 * gBannerSpin[cur - 1] reads for cur 0 (0x801E6610, which slotSelUpdate and
 * titleUpdate form as gBannerSpin - 4), if that ever happens. s32 by its
 * value; not a recovered type. */
s32 D_801E6610 = -110;
f32 gBannerSpin[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
u8 gTitleTextR = 0xFF;
u8 gTitleTextG = 0xFF;
u8 gTitleTextB = 0xFF;
s32 gTitleIdleTimer = 600;
u8 gDemoIndex = 0;

void menuFadeClose(void);
void fgSwingLeaveInit(s32 n);
void fgSwingArrive(s32 n);
s32  menuNavigate(MenuInput *input, State *state);
void func_8012519C(void);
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

s32 titleUpdate(MenuInput *arg0, State *arg1) {
    s32 i;
    s32 j;

    gPracticeMode = 0;
    func_8012643C();
    if (arg0->code != 6) {
        gTitleIdleTimer = 600;
    }
    for (i = 0; i < 6; i++) {
        if (D_801F69D0[i].unk0C < 44.0f) {
            D_801F69D0[i].unk0C += 2.0f;
        }
    }
    for (i = 0; i < 4; i++) {
        if (arg1->cur == i + 1) {
            gTitleItemBrightTarget[i] = 0xFF;
            D_801E65E8[i] = 0.25f;
        } else {
            gTitleItemBrightTarget[i] = 0xB4;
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
        if (gTitleItemBrightTarget[i] < gTitleItemBright[i]) {
            gTitleItemBright[i] -= 2;
        } else {
            gTitleItemBright[i] = gTitleItemBrightTarget[i];
        }
        if (gTitleItemBrightTarget[i] > gTitleItemBright[i]) {
            gTitleItemBright[i] += 2;
        } else {
            gTitleItemBright[i] = gTitleItemBrightTarget[i];
        }
        if (arg1->cur != i + 1) {
            if (i == 0) {
                textPrint(gFgSwingAmp[1] + 199.0f, i * 35 + 53, gTitleTextR, gTitleTextG, gTitleTextB, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][gGameState[0].unk56], 1);
            }
            if (i == 1) {
                textPrint(199.0f - gFgSwingAmp[0], i * 35 + 63, gTitleTextR, gTitleTextG, gTitleTextB, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][gGameState[0].unk56], 1);
            }
            if (i == 2) {
                textPrint(gFgSwingAmp[2] + 199.0f, i * 35 + 73, gTitleTextR, gTitleTextG, gTitleTextB, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][gGameState[0].unk56], 1);
            }
            if (i == 3) {
                textPrint(gFgSwingAmp[2] + 199.0f, i * 35 + 83, gTitleTextR, gTitleTextG, gTitleTextB, FADE(gFgSwingAmp[0], 0xFF), 0.8f, 0.8f, 1, D_801EADB0[2][gGameState[0].unk56], 1);
            }
        } else {
            if (i == 0) {
                textPrint(gFgSwingAmp[1] + 199.0f, i * 35 + 53, gTitleTextR, gTitleTextG, gTitleTextB, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) * (gTitleItemBright[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][gGameState[0].unk56], 1);
            }
            if (i == 1) {
                textPrint(199.0f - gFgSwingAmp[0], i * 35 + 63, gTitleTextR, gTitleTextG, gTitleTextB, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) * (gTitleItemBright[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][gGameState[0].unk56], 1);
            }
            if (i == 2) {
                textPrint(gFgSwingAmp[2] + 199.0f, i * 35 + 73, gTitleTextR, gTitleTextG, gTitleTextB, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) * (gTitleItemBright[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][gGameState[0].unk56], 1);
            }
            if (i == 3) {
                textPrint(gFgSwingAmp[2] + 199.0f, i * 35 + 83, gTitleTextR, gTitleTextG, gTitleTextB, FADE(gFgSwingAmp[0], 255.0f) * PULSE(0.65) * (gTitleItemBright[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EADB0[2][gGameState[0].unk56], 1);
            }
        }
        if (gBannerSwayOff == 0) {
            gFgObjs[0]->unk78.x = gBannerSpin[2];
            gFgObjs[0]->unk78.y = sinf(gMenuTimer * 0.2) * 0.1 + 3.14;
            gFgObjs[0]->unk78.z = sinf(gMenuTimer * 0.15) * 0.1;
            gFgObjs[1]->unk78.x = gBannerSpin[1];
            gFgObjs[1]->unk78.y = sinf(gMenuTimer * 0.3) * 0.1 + 3.14;
            gFgObjs[1]->unk78.z = sinf(gMenuTimer * 0.15) * 0.1;
            gFgObjs[2]->unk78.x = gBannerSpin[0];
            gFgObjs[2]->unk78.y = sinf(gMenuTimer * 0.1) * 0.1 + 3.14;
            gFgObjs[2]->unk78.z = sinf(gMenuTimer * 0.15) * 0.1;
            gFgObjs[3]->unk78.x = gBannerSpin[3];
            gFgObjs[3]->unk78.y = sinf(gMenuTimer * 0.18) * 0.1 + 3.14;
            gFgObjs[3]->unk78.z = sinf(gMenuTimer * 0.15) * 0.1;
        }
        for (j = 0; j < D_801EC860; j++) {
            func_8015C350(&gFgObjs[j]->unk9C, &gFgObjs[j]->unk78.x);
        }
    }
    D_801F6C88 = 1;
    func_8012519C();
    if (randInt(200) == 15) {
        if (gFgObjs[4]->unkDC->unk02 == 2 && gFgObjs[4]->unkDC->unk08 != 0) {
            gFgObjs[4]->unkDC->unk08 = 0;
            func_80133998(gFgObjs[4], 3, 0, 1, 1.0f);
            func_80133998(gFgObjs[4], 2, 1, 1, 1.0f);
        }
    }
    gTitleIdleTimer--;
    if (gTitleIdleTimer == 0) {
        gMenuNextState = 7;
        gBannerSwayOff = 31;
        gTitleIdleTimer = 600;
        gSaveSlotIndex = 6;
        D_801F6C88 = 0;
        gMenuExitFade = 1;
        gGameState[0].unk54 |= 1;
        menuFadeClose();
        return 1;
    }
    if (D_801FAA90[4].unk036[2] != 0) {
        D_801EC7F0++;
        if (D_801EC7F0 >= 3) {
            D_801EC7F0 = 0;
        }
    }
    gFgSwingStage[4] = 1;
    if (gMenuFadeDone != 0) {
        menuNavigate(arg0, arg1);
    } else {
        gMenuCursorX = (f32)arg1->items[arg1->cur].unk04 + gMenuCursorXOff;
        gMenuCursorY = arg1->items[arg1->cur].unk08;
        D_801F9208.unk0C -= (D_801F9208.unk0C - (f32)gMenuCursorX) / 3.0f;
        D_801F9208.unk10 -= (D_801F9208.unk10 - (f32)gMenuCursorY) / 3.0f;
    }
    if (arg1->cur == 0 && !(D_80297BEC & 0x800000)) {
        arg1->cur = 1;
    }
    if (arg0->code == 0 || arg0->code == 1) {
        if (arg1->cur > 0) {
            gBannerSpin[arg1->cur - 1] = 6.28f;
        }
    }
    gBannerSpin[0] *= 0.9;
    gBannerSpin[1] *= 0.9;
    gBannerSpin[2] *= 0.9;
    gBannerSpin[3] *= 0.9;
    if (arg0->code == 4 || arg0->code == 5) {
        if (gMenuFadeDir == 1 && gMenuFadeDone == 0) {
            return 0;
        }
        if (gMenuNextState == 9 || gMenuNextState == 12) {
            gMenuExitFade = 1;
            gGameState[0].unk54 |= 1;
        }
        gMenuExitFade = 0;
        if (arg1->cur == 2) {
            gMenuExitFade = 1;
        }
        menuFadeClose();
        fgSwingLeaveInit(4);
        gFgObjs[4]->unkDC->unk08 = 0;
        func_80133998(gFgObjs[4], 1, 0, 0, 0.7f);
        return 1;
    }
    profDraw();
    fgSwingArrive(4);
    return 0;
}

/* cse folds the save-table index to the 6 just stored, as in
 * src/code_8010E0D0.c's practiceStart. */
s32 titleDemoStart(void) {
    stopDrawing("dkr");
    memFill(D_80092030, 0, 0x25800);
    memFill(D_800B7830, 0, 0x25800);
    killTitle();
    gTextScale = 1.0f;
    stopDrawing("dkr");
    gMenuExitFade = 1;
    gSaveSlotIndex = 6;
    gSaveSlots[gSaveSlotIndex].unk11 = 1;
    func_801BB9AC(0x16, 0);
    D_801F21A8 = 1;
    func_8011F9F4();
    D_801EC7F0 = 2;
    switch (gDemoIndex) {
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
        D_801EC7F0 = 0;
        func_8012BEE0();
        break;
    }
    gDemoIndex = (gDemoIndex + 1) % 6;
    return 0;
}
