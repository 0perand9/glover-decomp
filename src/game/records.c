/*
 * vram 0x80114740-0x80117020 (0x28E0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. All ten functions are C. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 5: 0x80100600-0x80100840. First literal 0x80100624 (= pair +
 * 0x24), last one referenced from this text range 0x80100834. Nothing
 * outside 0x80114740-0x80117020 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100600, 0x80100838): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x80100838 to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80114740 -- FILL, the "ength.__" words described as title.c's upper seam.
 *
 * UPPER boundary 0x80117020 -- FILL. jr $ra at 0x80117010, delay slot 0x80117014, then two words at
 * 0x80117018 reading "cspbrk._" -- _tcscspn / _tcspbrk.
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
#include "platform.h"
#include "records.h"
#include "savegame.h"
#include "sched.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* The object's .bss, 0x801F6C90..0x801F6DB4 (notes/code_80114740_DATA.md),
 * in address order. include/variables.h declares all of them, in this order
 * (the header's .bss rule). */
s32 D_801F6C90;
s32 D_801F6C94;
/* UNKNOWN: a word nothing references. */
s32 D_801F6C98;
s32 D_801F6C9C;
s16 D_801F6CA0;
s32 D_801F6CA4;
s32 D_801F6CA8;
s32 D_801F6CAC;
s32 D_801F6CB0;
f32 D_801F6CB4;
f32 D_801F6CB8;
f32 D_801F6CBC;
s32 D_801F6CC0;
s32 D_801F6CC4;
/* The two arrows, "arrow.bmp" and "arrowrev.bmp". */
ScreenSpr gRecordsArrows[2];
s32 D_801F6DB0;

#include "string.h"

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/game/menu.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The front-end state record and its menu items, as src/game/menu.c
 * recovered them. An item's unk0C is called when the state is left. */

/* 8-byte records holding two text pointers; a record whose second string
 * starts with three spaces ends the table. */

/* A level's best-time record, as src/game/game.c recovered it. */

extern LevelBest   gBestTimes[];
/* The six-entry high-score table, src/game/game.c's record. */

extern HiScore     gHiScores[];
/* The six best-times headings and the two page titles, one pointer per
 * language. */
extern char       *D_801EABA8[][3];
extern f32         D_801E6630;
extern f32         D_801E6634;
extern s32         gRecordsConfirmReset;
extern s32         gRecordsStickDelay;
/* The five rank labels, one pointer per language. */
extern f32         gRecordsBoxScale;
extern f32         gRecordsBoxScaleTarget;
extern s32         gRecordsPage;
extern s32         gRecordsNextPage;
extern s32         D_801E6690;
extern f32         gRecordsBounces;
extern f32         gRecordsSlide;
extern f32         gRecordsSlideSpeed;
extern s32         gCreditsScroll;
extern s32         gCreditsLineGap;

/* THIS OBJECT'S .data, vram 0x801E6630..0x801E66A4 (ROM 0xE7630..0xE76A4),
 * in the ROM's order: 16-aligned behind title.c's "amb" debris;
 * "ey_get@G$0A@" debris above. notes/code_80114740_DATA.md. */
f32 D_801E6630 = 1024.0f;
f32 D_801E6634 = 1024.0f;
f32 gRecordsBoxScale = 1.0f;
f32 gRecordsBoxScaleTarget = 1.0f;
s32 gRecordsConfirmReset = 0;
s32 gRecordsPage = -1;
s32 gRecordsNextPage = -1;
/* UNKNOWN: 0x34 zero bytes nothing references. */
s32 D_801E664C[13] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
s32 gCreditsScroll = 0;
/* UNKNOWN: two words nothing references (4 and 0x104). */
s32 D_801E6684 = 4;
s32 D_801E6688 = 0x104;
s32 gCreditsLineGap = 20;
s32 D_801E6690 = 0;
f32 gRecordsBounces = 0.0f;
f32 gRecordsSlide = 250.0f;
f32 gRecordsSlideSpeed = -53.0f;
s32 gRecordsStickDelay = 40;
extern u8          D_801F652B;
/* The menu cursor sprite. */
extern ScreenSpr        gMenuCursor;

extern s32 sprintf(void *buf, void *fmt, ...);
void menuFadeClose(void);
void func_8010E558(void);
void menuFadeOpen(void);
void fgSwingInit(s32 n);
void fgSwingLeave(s32 n);
void func_8011FF08(ScreenSpr *node);
s32  recordsUpdate(MenuInput *arg0, State *arg1);
void fgSwingLeaveInit(s32 n);
void fgSwingArrive(s32 n);
void recordsDrawTimes(char *title, s32 first);
f32  sinf(f32 x);
s32  abs(s32 x);
void menuCameraOrbitUpdate(void);
s32  menuNavigate(MenuInput *input, State *state);
void textEncodeLarge(u8 *str);
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);

void creditsPageInit(void) {
    D_801F6CB0 = 1;
    D_801F6C9C = 0;
    D_801F6CA0 = 0;
    D_801F6CB4 = -300.0f;
    D_801F6CB8 = 300.0f;
}

#define ABS(x) ((x) > 0 ? (x) : -(x))

/* Draws the story text one page at a time: record D_801F6CA0's second string
 * slides across the middle of the screen (x offset D_801F6CB4) while record
 * D_801F6CB0's first string rises underneath it (y offset D_801F6CB8), each
 * fading with its distance from rest. D_801F6C9C counts the frames a page
 * has been at rest; after 50 both lines move on, and once the line is 500
 * off screen the next record is taken.
 *
 * The two eased steps and the two alphas are each one expression per
 * variable: the ROM stores each eased value once behind the merge, and
 * computes 255 - |x| as `255 - x` in one arm and `x + 255` in the other,
 * which is the subtraction distributed over ABS's two arms. */
void creditsPageDraw(void) {
    s32 alpha;
    s32 alpha2;

    if (D_801F6CB4 > 500.0f) {
        D_801F6C9C = 0;
        D_801F6CB0++;
        D_801F6CB4 = -300.0f;
        D_801F6CB8 = 300.0f;
        if (D_801EAF00[D_801F6CB0].name[0] == 0) {
            D_801F6CA0 = D_801F6CB0;
            if (D_801EAF00[D_801F6CB0].heading[0] != 0) {
                D_801F6CB0++;
            }
        }
    }
    if (D_801F6CB4 < -1.0f) {
        D_801F6CB8 += D_801F6CB4 / 3.0f;
        D_801F6CB4 -= D_801F6CB4 / 3.0f;
        if (D_801F6CB4 > -1.0f) {
            D_801F6CB4 = 0;
        }
    } else {
        D_801F6C9C++;
        if (D_801F6C9C > 50) {
            D_801F6CB8 += (D_801F6CB4 / 2.0f < 1.0f) ? 1.0f : D_801F6CB4 / 3.0f;
            D_801F6CB4 += (D_801F6CB4 / 2.0f < 1.0f) ? 1.0f : D_801F6CB4 / 3.0f;
        }
    }
    alpha = (255.0f - ABS(D_801F6CB4) < 0) ? 0 : 255.0f - ABS(D_801F6CB4);
    alpha2 = (255.0f - ABS(D_801F6CB4 * 2) < 0) ? 0 : 255.0f - ABS(D_801F6CB4 * 2);
    textSetFont(1);
    if ((D_801F6CA0 == D_801F6CB0 - 1 && D_801F6C9C < 51) || (D_801EAF00[D_801F6CB0 + 1].name[0] == 0 && D_801F6C9C > 50)) {
        textPrint((s32)D_801F6CB4 + 160, 180, 0xFF, 0xFF, 0, alpha, 1.0f, 1.0f, 1, D_801EAF00[D_801F6CA0].heading, 1);
    } else {
        textPrint(160, 180, 0xFF, 0xFF, 0, 0xFF, 1.0f, 1.0f, 1, D_801EAF00[D_801F6CA0].heading, 1);
    }
    textPrint(160, (s32)D_801F6CB8 / 3 + 200, 0xFF, 0xFF, 0xFF, alpha2, 1.0f, 1.0f, 1, D_801EAF00[D_801F6CB0].name, 1);
    textSetFont(0);
}

s32 creditsInit(void) {
    gCreditsScroll = 0;
    gFrameInterval = 3;
    gTextScale = 1.0f;
    textSetFont(1);
    gMenuReady = 1;
    menuFadeOpen();
    gMenuFadeAlpha = 0xFF;
    return 1;
}

s32 creditsUpdate(MenuInput *arg0, State *arg1) {
    s32 i;
    s32 y;

    gMenuCursor.x -= (gMenuCursor.x + 32.0f) / 4.0f;
    gCreditsScroll++;
    for (i = 0; D_801EAF00[i].heading[0] != ' ' || D_801EAF00[i].heading[1] != ' ' || D_801EAF00[i].heading[2] != ' '; i++) {
        y = i * gCreditsLineGap - gCreditsScroll + 260;
        if (y > -20 && y < 260) {
            textPrint(0x37, y, 0xFF, 0xFF, 0xFF, D_801F652B, 1.0f, 1.0f, 1, D_801EAF00[i].name, 0);
            textPrint(0x24, y, 0xFF, 0x9B, 0x9B, D_801F652B, 1.0f, 1.0f, 1, D_801EAF00[i].heading, 0);
        } else if (y < -19 && i > 0 && D_801EAF00[i + 1].heading[0] == ' ' && D_801EAF00[i + 1].heading[1] == ' ' && D_801EAF00[i + 1].heading[2] == ' ') {
            gMenuNextState = 1;
            menuFadeClose();
            return 1;
        }
    }
    menuCameraOrbitUpdate();
    menuNavigate(arg0, arg1);
    if (arg0->code == 4 || arg0->code == 5) {
        if (gMenuFadeDir != 1 || gMenuFadeDone != 0) {
            menuFadeClose();
            gMenuNextState = 3;
            return 1;
        }
    }
    return 0;
}

/* Scrolls the D_801EAF00 records up the screen, gCreditsLineGap pixels apart,
 * drawing each one that is on screen as two lines of text. */
s32 creditsExit(void) {
    s32 i;
    s32 y;

    gCreditsScroll++;
    if (gMenuFadeDone == 0) {
        func_8010E558();
        for (i = 0; D_801EAF00[i].heading[0] != ' ' || D_801EAF00[i].heading[1] != ' ' || D_801EAF00[i].heading[2] != ' '; i++) {
            y = i * gCreditsLineGap - gCreditsScroll + 260;
            if (y > -20 && y < 260) {
                textPrint(0x37, y, 0xFF, 0xFF, 0xFF, D_801F652B, 1.0f, 1.0f, 1, D_801EAF00[i].name, 0);
                textPrint(0x24, y, 0xFF, 0x9B, 0x9B, D_801F652B, 1.0f, 1.0f, 1, D_801EAF00[i].heading, 0);
            }
        }
        return 0;
    }
    gFrameInterval = 2;
    gTextScale = 1.0f;
    return 1;
}

s32 recordsExit(MenuInput *arg0, State *arg1) {
    s32 ret;

    if (gMenuFadeDone != 0) {
        func_8011FF08(&gRecordsArrows[0]);
        func_8011FF08(&gRecordsArrows[1]);
        fgObjsFree();
        ret = 1;
    } else {
        fgSwingLeave(2);
        recordsUpdate(arg0, arg1);
        func_8010E558();
        ret = 0;
    }
    return ret;
}

s32 recordsInit(MenuInput *arg0, State *arg1) {
    D_801F6C90 = 0xFF;
    D_801F6C94 = 0;
    D_801F6CA8 = 0xFF;
    D_801F6CAC = 0;
    D_801F6CC0 = 0;
    D_801F6CC4 = 0xFF;
    D_801F6DB0 = 0;
    gRecordsBounces = 0.0f;
    gRecordsSlideSpeed = 0.0f;
    fgObjCreate("titleboxb.ndo", 0.0f, -48.0f, 400.0f, 0.1f, 0.0f, 3.14f, 1.6f, 3.5f, 1.0f, 0xFF);
    fgObjCreate("titleboxbf.ndo", 0.0f, -48.0f, 400.0f, 0.1f, 0.0f, 3.14f, 1.6f, 3.5f, 1.0f, 100);
    screenObjAdd(&gRecordsArrows[0], "arrow.bmp", 0xCD, 0xD2, 4, 1);
    screenObjAdd(&gRecordsArrows[1], "arrowrev.bmp", 0x7D, 0xD2, 4, 1);
    gRecordsArrows[1].a = 0;
    D_801E6690 = 0;
    gRecordsPage = -1;
    gRecordsNextPage = -1;
    gRecordsBoxScale = 1.0f;
    gRecordsBoxScaleTarget = 1.0f;
    menuFadeOpen();
    fgSwingInit(2);
    D_801F6CA4 = 0;
    gRecordsSlide = 250.0f;
    recordsUpdate(arg0, arg1);
    return 1;
}

/* Draws one best-times table: the title, then five rows of rank label, name
 * and m:ss time for records first..first+4, the rows sliding in from
 * alternate sides by gRecordsSlide. Five rows written out, not a loop: the ROM
 * has fifteen separate call sequences.
 *
 * buf's size is recovered only as 49..56 bytes (a BLK local rounds up to
 * 8): with 56 the frame is the ROM's 0xD0, the other 32 bytes of locals
 * being slots reload hands to pseudos that lose out once all nine
 * callee-saved registers are taken. */
void recordsDrawTimes(char *title, s32 first) {
    char buf[56];

    textPrint(40.0f - gRecordsSlide, 60, 0xFF, 0xFF, 0x80, 0xFF, 0.7f, 0.7f, 1, title, 0);
    textSetFont(1);
    sprintf(buf, "%6s", D_801EABA8[6][gGameState[0].language]);
    textPrint(gRecordsSlide + 55.0f, 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", gBestTimes[first].name);
    textPrint(gRecordsSlide + 170.0f, 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(gBestTimes[first].score / 60), (s16)(gBestTimes[first].score % 60));
    textPrint(gRecordsSlide + 235.0f, 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%6s", D_801EABA8[7][gGameState[0].language]);
    textPrint(55.0f - gRecordsSlide, 100, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", gBestTimes[first + 1].name);
    textPrint(170.0f - gRecordsSlide, 100, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(gBestTimes[first + 1].score / 60), (s16)(gBestTimes[first + 1].score % 60));
    textPrint(235.0f - gRecordsSlide, 100, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%6s", D_801EABA8[8][gGameState[0].language]);
    textPrint(gRecordsSlide + 55.0f, 120, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", gBestTimes[first + 2].name);
    textPrint(gRecordsSlide + 170.0f, 120, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(gBestTimes[first + 2].score / 60), (s16)(gBestTimes[first + 2].score % 60));
    textPrint(gRecordsSlide + 235.0f, 120, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%6s", D_801EABA8[9][gGameState[0].language]);
    textPrint(55.0f - gRecordsSlide, 140, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", gBestTimes[first + 3].name);
    textPrint(170.0f - gRecordsSlide, 140, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(gBestTimes[first + 3].score / 60), (s16)(gBestTimes[first + 3].score % 60));
    textPrint(235.0f - gRecordsSlide, 140, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%6s", D_801EABA8[10][gGameState[0].language]);
    textPrint(gRecordsSlide + 55.0f, 160, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", gBestTimes[first + 4].name);
    textPrint(gRecordsSlide + 170.0f, 160, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(gBestTimes[first + 4].score / 60), (s16)(gBestTimes[first + 4].score % 60));
    textPrint(gRecordsSlide + 235.0f, 160, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
}

/* The records screen, drawn and run every frame: the heading, the two boxes
 * fading in and breathing with gRecordsBoxScale, the two arrows, and the page
 * gRecordsPage -- -1 the high-score table, 0..5 a level's five best times
 * (recordsDrawTimes). The stick turns the page: the old page drops away under
 * gRecordsSlideSpeed until it has gone 250 down, the new one (gRecordsNextPage) bounces
 * in. With gRecordsConfirmReset set the screen is asking whether to reset the page
 * shown: input 4 copies the defaults over it, 4 or 5 ends the question.
 *
 * What the ROM decided:
 *  - the two tables are reset with memcpy between TYPED arrays: an inline
 *    word loop for the high scores (0x80116AC0) and lwl/lwr words with an
 *    `lh` tail for a level's five times (0x80116B08..0x80116B7C). cc1
 *    takes memcpy's alignment from the declarations and from nothing else
 *    (a cast leaves it at the bytes' 1; measured), so gHiScoresDefault and
 *    gBestTimesDefault are records in include/variables.h.
 *  - the arrows' frames: the first arrow's eased size is updated BEFORE its
 *    position is set, and the second's after. cse bases every address of
 *    one object on the first it meets in the block, and the ROM holds
 *    &gRecordsArrows[0].scaleY in a register (0x80116520) but reaches
 *    gRecordsArrows[1]'s by absolute address. `gRecordsSlideSpeed -= 1.0f` stands
 *    between them: of the thirty orders that keep those two facts, only
 *    this one gives the ROM's three float registers ($f14, $f12, $f10).
 *  - `gRecordsSlideSpeed = -(gRecordsSlideSpeed * 0.2)` is ahead of `gRecordsBounces += 1.0f`:
 *    the ROM converts the old speed to double before it loads the bounce
 *    count (0x80116424, 0x8011642C).
 *  - the leave test is `if (gMenuFadeDir == 1 && gMenuFadeDone == 0) return 0;`
 *    inside `arg0->code == 5`, as difficultyUpdate has it: written as one
 *    condition around the body, cse carries the compared 1 across the two
 *    calls in a saved register and stores it to D_801F6CA4; the ROM loads a
 *    fresh one (0x80116EE4).
 *  - the high-score loop has a counter of its own (`j`, $s4): sharing `i`
 *    with the two actor loops ($s0) trades their registers.
 *  - buf is recovered as 49..56 bytes (a BLK local rounds up to 8; the
 *    frame's other 24 bytes of locals are reload's). It read 57..64 while
 *    the menu rows D_801EAD20[8] and [9] were symbols of their own; as rows
 *    of one table (src/game/messages.c) cc1 keeps one more slot itself. */
s32 recordsUpdate(MenuInput *arg0, State *arg1) {
    char buf[56];
    s32 i;
    s32 j;

    textSetFont(1);
    textPrint(260, gFgSwingAmp[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[10][gGameState[0].language], 1);
    textSetFont(0);
    gRecordsArrows[0].scaleX = 0x400;
    gRecordsArrows[0].scaleY = 0x400;
    gRecordsArrows[1].scaleX = 0x400;
    gRecordsArrows[1].scaleY = 0x400;
    if (gRecordsPage == -1) {
        D_801F6CC0 = 0;
    } else {
        D_801F6CC0 = 0xFF;
    }
    if (gRecordsPage == 5) {
        D_801F6CC4 = 0;
    } else {
        D_801F6CC4 = 0xFF;
    }
    D_801F6CBC = (gFgSwingStage[4] < 2)
        ? (((111.0f - gFgSwingAmp[0]) * 255.0f / 110.0f > 255.0f)
            ? 255.0f
            : (((110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f < 0) ? 0 : (110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f))
        : 255.0f;
    if (gRecordsConfirmReset != 0) {
        D_801F6CC0 = 0;
        D_801F6CC4 = 0;
        D_801F6CBC = 0.0f;
    }
    D_801F6DB0++;
    D_801E6630 = 1024.0f;
    D_801E6634 = 1024.0f;
    gRecordsArrows[1].a -= (gRecordsArrows[1].a - D_801F6CC0) / 6;
    gRecordsArrows[0].a -= (gRecordsArrows[0].a - D_801F6CC4) / 6;
    fgSwingArrive(2);
    gFgObjs[0]->pos.x = 0.0f;
    gFgObjs[1]->pos.x = 0.0f;
    gFgObjs[0]->pos.y = -48.0f;
    gFgObjs[1]->pos.y = -48.0f;
    gFgObjs[0]->rot.y = 0.0f;
    gFgObjs[1]->rot.y = 0.0f;
    gFgObjs[0]->rot.x = 0.0f;
    gFgObjs[1]->rot.x = 0.0f;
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
    for (i = 0; i < D_801EC860; i++) {
        eulerToQuat(&gFgObjs[i]->orient, &gFgObjs[i]->rot.x);
    }
    gRecordsBoxScale += (gRecordsBoxScaleTarget - gRecordsBoxScale) / 3.0f;
    gFgObjs[0]->scale.y = gRecordsBoxScale * 3.5;
    gFgObjs[0]->scale.x = gRecordsBoxScale * 1.6;
    gFgObjs[1]->scale.y = gRecordsBoxScale * 3.5;
    gFgObjs[1]->scale.x = gRecordsBoxScale * 1.6;
    if (gMenuReady != 0 && gRecordsConfirmReset == 0) {
        if (abs(gPads[gPadPort].stickX) > 20) {
            if (gPads[gPadPort].stickX > 0) {
                if (gRecordsPage < 5) {
                    gMenuCursor.x = 210.0f;
                    D_801E6630 = 600.0f;
                    if (gRecordsStickDelay == 0) {
                        gRecordsNextPage = gRecordsPage + 1;
                        gRecordsBoxScaleTarget = 1.2f;
                        sfxPlay(0xD4, 100, 0x80, 0x80);
                        gRecordsStickDelay = 40;
                        gRecordsBounces = 0.0f;
                        D_801E6690 = 0;
                        gRecordsSlideSpeed = 53.0f;
                    }
                }
            } else if (gRecordsPage >= 0) {
                gMenuCursor.x = 110.0f;
                D_801E6634 = 600.0f;
                if (gRecordsStickDelay == 0) {
                    gRecordsNextPage = gRecordsPage - 1;
                    gRecordsBoxScaleTarget = 1.2f;
                    sfxPlay(0xD4, 100, 0x80, 0x80);
                    gRecordsStickDelay = 40;
                    gRecordsBounces = 0.0f;
                    D_801E6690 = 0;
                    gRecordsSlideSpeed = 53.0f;
                }
            }
        }
    }
    if (gRecordsBoxScale > 1.14) {
        gRecordsBoxScaleTarget = 1.0f;
    }
    gRecordsSlide += gRecordsSlideSpeed;
    if (gRecordsSlide < 0.0f) {
        gRecordsSlideSpeed = -(gRecordsSlideSpeed * 0.2);
        gRecordsBounces += 1.0f;
    }
    if (gRecordsBounces > 2.0f) {
        gRecordsSlideSpeed = 0.0f;
        gRecordsSlide = 0.0f;
    }
    if (D_801F6CA4 == 0 && gRecordsSlide > 250.0f) {
        gRecordsPage = gRecordsNextPage;
        gRecordsSlideSpeed = -(gRecordsSlideSpeed * 0.4);
    }
    if (gRecordsSlide < 0.0f) {
        gRecordsSlide = 0.0f;
    }
    gRecordsArrows[0].scaleY -= (gRecordsArrows[0].scaleY - D_801E6630) / 3.0f;
    gRecordsArrows[0].scaleX = gRecordsArrows[0].scaleY;
    gRecordsSlideSpeed -= 1.0f;
    gRecordsArrows[0].x = gFgSwingAmp[0] + 205.0f;
    gRecordsArrows[1].x = 125.0f - gFgSwingAmp[0];
    gRecordsArrows[1].scaleY -= (gRecordsArrows[1].scaleY - D_801E6634) / 3.0f;
    gRecordsArrows[1].scaleX = gRecordsArrows[1].scaleY;
    if (D_801E6690 < 255) {
        D_801E6690 += (255 - D_801E6690) / 3;
    }
    if (D_801E6690 > 255) {
        D_801E6690 = 255;
    }
    if (gRecordsStickDelay != 0) {
        gRecordsStickDelay--;
    }
    for (i = 0; i < D_801EC860; i++) {
        eulerToQuat(&gFgObjs[i]->orient, &gFgObjs[i]->rot.x);
    }
    textSetFont(0);
    if (gRecordsPage == -1) {
        D_801F6CA8 = 0xFF;
        D_801F6CAC = 0;
    } else {
        D_801F6CAC = 0xFF;
        D_801F6CA8 = 0;
    }
    D_801F6C90 -= (D_801F6C90 - D_801F6CA8) / 5;
    D_801F6C94 -= (D_801F6C94 - D_801F6CAC) / 5;
    textPrint(160, 30.0f - gFgSwingAmp[0] / 4.0f, 0xFF, 0xFF, 0xFF, D_801F6C90, 1.0f, 1.0f, 1, D_801EAD20[9][gGameState[0].language], 1);
    textPrint(160, 30.0f - gFgSwingAmp[0] / 4.0f, 0xFF, 0xFF, 0xFF, D_801F6C94, 1.0f, 1.0f, 1, D_801EAD20[8][gGameState[0].language], 1);
    switch (gRecordsPage) {
    case -1:
        textSetFont(1);
        for (j = 0; j < 6; j++) {
            gHiScores[j].name[3] = 0;
            textPrint(120.0f - gRecordsSlide, j * 20 + 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, gHiScores[j].name, 1);
            sprintf(buf, "%lu", gHiScores[j].score);
            textPrint(gRecordsSlide + 200.0f, j * 20 + 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 1);
        }
        break;
    case 0:
        recordsDrawTimes(D_801EABA8[0][gGameState[0].language], 0);
        break;
    case 1:
        recordsDrawTimes(D_801EABA8[1][gGameState[0].language], 5);
        break;
    case 2:
        recordsDrawTimes(D_801EABA8[2][gGameState[0].language], 10);
        break;
    case 3:
        recordsDrawTimes(D_801EABA8[3][gGameState[0].language], 15);
        break;
    case 4:
        recordsDrawTimes(D_801EABA8[4][gGameState[0].language], 20);
        break;
    case 5:
        recordsDrawTimes(D_801EABA8[5][gGameState[0].language], 25);
        break;
    }
    menuNavigate(arg0, arg1);
    if (gRecordsConfirmReset != 0) {
        gMenuCursor.x = 560.0f;
        if (arg0->code == 4) {
            switch (gRecordsPage) {
            case -1:
                memcpy(gHiScores, gHiScoresDefault, 6 * sizeof(HiScore));
                break;
            case 0:
                memcpy(&gBestTimes[0], &gBestTimesDefault[0], 5 * sizeof(LevelBest));
                break;
            case 1:
                memcpy(&gBestTimes[5], &gBestTimesDefault[5], 5 * sizeof(LevelBest));
                break;
            case 2:
                memcpy(&gBestTimes[10], &gBestTimesDefault[10], 5 * sizeof(LevelBest));
                break;
            case 3:
                memcpy(&gBestTimes[15], &gBestTimesDefault[15], 5 * sizeof(LevelBest));
                break;
            case 4:
                memcpy(&gBestTimes[20], &gBestTimesDefault[20], 5 * sizeof(LevelBest));
                break;
            case 5:
                memcpy(&gBestTimes[25], &gBestTimesDefault[25], 5 * sizeof(LevelBest));
                break;
            }
            arg0->code = 6;
            gRecordsConfirmReset = 0;
        }
        if (arg0->code == 5) {
            gRecordsConfirmReset = 0;
            arg0->code = 6;
        }
    }
    if (arg0->code == 5) {
        if (gMenuFadeDir == 1 && gMenuFadeDone == 0) {
            return 0;
        }
        menuFadeClose();
        gRecordsBounces = 0.0f;
        D_801E6690 = 0;
        gRecordsSlideSpeed = 53.0f;
        fgSwingLeaveInit(2);
        D_801F6CA4 = 1;
        gMenuNextState = 3;
        return 1;
    }
    return 0;
}

/* Converts both strings of every D_801EAF00 record to the large font's glyph
 * encoding. */
void creditsEncode(void) {
    s16 i;

    for (i = 0; D_801EAF00[i].heading[0] != ' ' || D_801EAF00[i].heading[1] != ' ' || D_801EAF00[i].heading[2] != ' '; i++) {
        textEncodeLarge(D_801EAF00[i].name);
        textEncodeLarge(D_801EAF00[i].heading);
    }
}
