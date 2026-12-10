#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "camera.h"
#include "draw.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "lzss.h"
#include "main.h"
#include "maths.h"
#include "namescr.h"
#include "nmetype.h"
#include "objbank.h"
#include "options.h"
#include "platform.h"
#include "records.h"
#include "savegame.h"
#include "sched.h"
#include "screen.h"
#include "sequencer.h"
#include "slotsel.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "title.h"
#include "wind.h"

/* The object's .bss, 0x801F6040..0x801F652C (notes/code_8010E0D0_DATA.md),
 * in address order. Its statics need the block ahead of include/menu.h,
 * which declares the globals (the header's .bss rule), and so ahead of
 * game.h, which includes it. A static is aligned on the largest power of
 * two dividing its size, at most 4, a global on 8 from 8 bytes up
 * (notes/BSS_ALIGNMENT.md): gHighlightB (0x801F6388) and D_801F6408
 * (0x801F6408) sit on 8 behind objects that end at 4 mod 8, so they are
 * global. */
/* The menu's light. */
static LightNode sMenuLight;
/* The backdrop node the logo screens draw (game.c loads it too). */
Backdrop *gMenuBackdrop;
f32 gFgSwingAmp[4];
/* UNKNOWN: 0x78 bytes nothing references. */
static u8 D_801F60B0[0x78];
s32 gFgSwingStage[5];
static s32 sMenuItemCount;
/* UNKNOWN: 0x1D0 bytes nothing references (four ScreenSpr's size). */
static u8 D_801F6140[0x1D0];
/* Two highlight sprites whose colour (unk20..unk23) highlightPulse pulses.
 * The instruction stream addresses only those bytes; that they are ScreenSpr is
 * read off the spacing (0x78: 0x74 on the global ladder, and the second ends
 * at gMenuCursorX) and the member. */
static ScreenSpr sHighlightA;
ScreenSpr gHighlightB;
s32 gMenuCursorX;
s32 gMenuCursorY;
/* UNKNOWN: 0x28 bytes nothing references; the four in front are the
 * ladder's padding. */
u8 D_801F6408[0x28];
static f32 sFgSwingSpeed[4];
/* The two fade sprites, "fade1.bmp" and "fade2.bmp". */
static ScreenSpr sMenuFadeSprites[2];
s32 gMenuFadeAlpha;

#include "game.h"
#include "menu.h"


/* RUN 2'S OBJECT: vram [0x8010E0D0, 0x80110518), 24 functions, 5192 bytes.
 * The LOWEST C object in the ROM -- everything below it is SN's hand-written
 * host-comms and exception plumbing.
 *
 * ALL 24 FUNCTIONS ARE C. It is the front end: the two "fade" sprites that
 * slide across the screen between states (menuFadeLoad..menuFadeUpdate), the
 * boot logo screens (logoScreens), the teardown (killTitle), the
 * foreground actors that swing in and out (fgObjCreate..fgObjsFree), and
 * the menu state machine with its handler table (menuRunState..end).
 *
 * Four things found here that are not this object's alone:
 *
 *   - `if (c) { ...; return 1; } rest; return 0;` and its mirror image do NOT
 *     lay out in source order. jump.c's "if (foo) bar; else break;" rewrite
 *     (gcc-2.7.2.3 jump.c:1800) swaps the two ranges whenever the second ends
 *     in an unconditional jump, which a `return` is, so the block
 *     the ROM has LAST is the one the source wrote FIRST. timeTrialStart and
 *     practiceStart are `if (!c) { short; return 0; } long; return 1;` and
 *     the ROM has the short arm at the bottom. A result variable also gives
 *     that layout but costs $v0 for the block's constants (practiceStart).
 *   - menuFadeFree and menuFadeLoad are non-static `__inline`: each exists
 *     at its own address and open-coded in a later function. The tell is
 *     addressing -- out of line the two sprites are $s0 and $s0 + 0x74, in
 *     the copies they are two separate `la`s.
 *   - An address held in a hoisted register says which SYMBOL the access was
 *     spelled against. fgSwingArrive reads the word at 0x801F6138 as
 *     0x10($s2), $s2 being &gFgSwingStage[0]; a separate extern cannot become
 *     that, so the word is gFgSwingStage[4] everywhere in this file.
 *   - tools/try_match.sh reported menuFadeLoad as a full match with two
 *     store chains in the wrong order: the six `sb` differ only in their
 *     relocation addends, which it masks. The linked verify caught it.
 *     notes/code_8010E0D0/rcmp.py resolves D_/func_ relocations against the
 *     ROM before comparing and was used for everything after that.
 *
 * notes/MAIN_CARVE.md investigated this region and DECLINED it, naming
 * 0x8010E0D0 as "the best available seam for run 2's object ... That is a
 * bet, so it is not declared." It is no longer a bet. The mechanism is
 * LANGUAGE -- the one already accepted for main_asmblob_8011C720 higher up:
 * cc1 cannot emit these instructions, so a blob containing them cannot share
 * a translation unit with C.
 *
 * MEASURED ON BOTH SIDES, by whole-word decoding of every instruction:
 *
 *                              below the seam      this object
 *     COP0 (mfc0/mtc0/tlb)           51                 0
 *     cache                           2                 0
 *     break                           1                 0
 *     ld / sd (64-bit)              121                 0
 *     $k0 or $k1 as an operand      217                 0
 *
 * 392 below, zero here. cc1 -mabi=32 emits none of them: $k0/$k1 are
 * reserved for the exception handler and are never allocatable, ld/sd are
 * not generated for 32-bit scalars, and mfc0/mtc0/cache/break have no C
 * spelling at all. The function immediately below the seam settles it by
 * itself -- it ends `ld $t0,0x208($k0)` at 0x8010E0BC and
 * `sd $t0,0x110($k0)` at 0x8010E0C4, restoring saved registers through the
 * kernel-reserved base register.
 *
 * The four apparent $k0/$k1 uses the same scan reports inside this object
 * were checked and are FALSE POSITIVES of a crude decoder: 0x8010EF40,
 * 0x8010EF44, 0x8010F08C and 0x8010F090 are swc1/lwc1 on $f27 and $f26,
 * where the rt field holds an FP register number, not a GPR. Recorded
 * because the same scan will report them again.
 *
 * THE SEAM IS UNIQUE, and that is what turns the language partition into an
 * address. The language argument puts it above 0x8010DFD4, the last mfc0.
 * The rcsid partition puts it at or below 0x8010E1C8: run 2 is the only run
 * this text references, and 0x8010E1C8 is its first referencing instruction.
 * Between 0x8010DFD4 and 0x8010E0D0 there is no function boundary at all --
 * the COP0-register dump runs through its jr $ra at 0x8010E0C8 -- and the
 * only function starts in (0x8010E0D0, 0x8010E1C8] are 0x8010E0D8 (8 mod 16)
 * and 0x8010E174 (4 mod 16), both excluded because object starts in this ROM
 * are 16-byte aligned without exception. One admissible address.
 *
 * By fill class the seam is FLUSH, and that is deliberately not what is
 * relied on.
 *
 * menuItemNop AND menuFadeWait ARE C BECAUSE splat MADE THEM C, not
 * because anything was reverse-engineered: each is `jr $ra` + nop, an
 * eight-byte empty stub, and spimdisasm recognises that shape and emits
 * `void f(void) {}`. Neither had a label before this carve -- both are the
 * target of no jal, so spimdisasm folded their two words into the end of the
 * function above. Declaring the segment at 0x8010E0D0 is what made the first
 * one a symbol, the same way the segment boundary alone recovered
 * actorConfineToSphere and crcInit.
 *
 * OPT LEVEL: -O2, measured -- not one `addu $fp,$sp,$zero` in the range.
 * Assembler at -O1.
 *
 * NO SPLAT MIS-SPLIT: all 22 of the remaining labels are preceded by
 * jr $ra + delay slot and each contains a jr $ra of its own.
 *
 * RODATA: run 2, ROM 0x10A0..0x1220 (vram 0x801000A0..0x80100220), CLAIMED in
 * glover.yaml as a `.rodata` subsegment cut pair to pair. Strings are cc1's
 * (identical literals merged per file, emitted in the chunk of the first
 * function that names them); every float and double was pooled by the period
 * assembler from a `li.s`/`li.d` in first-use order with no merging, which is
 * why four of the six doubles sit at 4 mod 8 and why 1.0f appears four times.
 * So the C writes plain literals, and functions that share a string have to
 * come out of assembly in text order.
 */

/* The actor and its graphics chain as src/game/game.c spells them (that
 * file's Actor is src/game/draw.c's, at its offsets). padCC runs to 0xE4,
 * the size fgObjCreate allocates and the stride draw.c measured. */

/* Only the link of src/game/screen.c's 0x38-byte Spr is reached here. */

/* The scene-object bank table and the two allocation arrays, exactly as
 * src/game/game.c declares them for freeScn. */

/* One front-end state: up to seven handlers run in turn, and a menu of up to
 * ten items. 0xEC is the ROM's index multiply ((n*15*4 - n)*4) and the items'
 * 0x14 stride its (n*5)*4; menuNavigate reaches cur, count and the items
 * through the State it is handed. Item unk00 is the kind (1..3 selectable, 3
 * skipped by up/down, 4 the terminator), unk04/unk08 the cursor position and
 * unk10 the state to enter. */


/* The fade's direction (-1, 0, +1) and speed, its "busy" flag, and whether
 * the sprites are loaded. */
static f32    sMenuFadeSpeed;
static s32    sMenuFadeLoaded;
static State  sMenuStates[MENU_COUNT];
static u32    sHighlightAlpha;
static u32    sHighlightTarget;
static s32    D_801E58B0;
/* Per-actor rest x, rest y and a rest rotation term, eight slots each (the
 * three arrays are 0x20 apart), and the swing amplitudes and speeds. The
 * rotation term is read from unk78[1] and written back, displaced, to
 * unk78[0]: +0x7C and +0x78 in the ROM. */
static f32    sFgRestX[8];
static f32    sFgRestY[8];
static f32    sFgRestRot[8];
/* Per-slot kind, start tick and bounce factor (initialised data), and the
 * divisor that turns an amplitude into the rotation term. */
static s32    sFgSwingDelay[4];
static f32    sFgSwingBounce[4];
static f32    sFgSwingRotDiv;
static s32    sFgSwingTick;
/* The logo screens' tick counter (unsigned: every test on it is sltiu) and
 * which screen is up. */
static u32    sLogoTick;
static s16    sLogoScreen;
/* The menu cursor sprite. */
extern ScreenSpr   gMenuCursor;
/* osTvType. */
extern Unk801F1B24 gPclTex[];
/* The stick's repeat delay. */
static s16    sMenuStickDelay;
/* The cursor's target scale and x offset, and the integer position it is
 * easing towards (also written by titleUpdate in the next object). */
static f32    sMenuCursorScale;
extern u8     D_80092030[];
extern u8     D_800B7830[];

int  abs(int x);
void func_8011FF08(ScreenSpr *node);
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
s32  crcString(char *name);
void modelFreeDeform(void *arg0);
void lightSet(LightNode *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
void lightAdd(LightNode *n);
void pclInit(void);
static s32 menuNextStep(s32 *step);

/* The head of this object's .rodata run (rcsid run 2, ROM 0x10A0..0x1220): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_801000A0. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

static void menuItemNop(void) {
}

/* Leaves the fade screen once gMenuFadeDone is set: black background, both fades
 * to 300, both framebuffers cleared, then on to game mode 0xF. Written as an
 * early return: jump.c's "if (foo) bar; else break;" rewrite then swaps the
 * two ranges, which is the ROM's layout with the short arm last. The opposite
 * spelling puts the short arm first. practiceStart below has the same shape
 * and cannot be spelled with a result variable instead (its constants would
 * take $v0); this one could, and follows its sibling. Two statements for the
 * fade pair (unk0C, unk0E), in this order: a chained assignment stores the
 * target first. */
s32 timeTrialStart(MenuInput *input, State *state) {
    if (gMenuFadeDone == 0) {
        menuFadeWait();
        return 0;
    }
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 300;
    gGameState[0].fadeTarget = 300;
    screenFadeUpdate();
    memFill(D_80092030, 0, 0x25800);
    memFill(D_800B7830, 0, 0x25800);
    cheatStart(0xF);
    return 1;
}

/* As timeTrialStart, into the practice level: slot 6 of the save table is
 * cleared and made current. cse folds the index of the first gSaveSlots
 * reference to the 6 just stored; the second, across the call, reloads it. */
static s32 practiceStart(MenuInput *input, State *state) {
    if (gMenuFadeDone == 0) {
        menuFadeWait();
        return 0;
    }
    gPracticeMode = 1;
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 300;
    gGameState[0].fadeTarget = 300;
    screenFadeUpdate();
    stopDrawing("practice");
    memFill(D_80092030, 0, 0x25800);
    memFill(D_800B7830, 0, 0x25800);
    killTitle();
    gSaveSlotIndex = 6;
    memZero(&gSaveSlots[gSaveSlotIndex], 0x1C);
    gSaveSlots[gSaveSlotIndex].unk11 = 1;
    gameInitNew();
    stNewLevel(9);
    gMenuState = MENU_TITLE;
    gMenuNextState = MENU_NONE;
    gMenuStep = 0;
    gScreenTick = 0;
    gBannerSwayOff = 0x1F;
    return 1;
}

/* Drops both fade sprites' tiles. __inline and not static for the same
 * reason as menuFadeLoad below: killTitle contains an open-coded copy. */
__inline void menuFadeFree(void) {
    func_8011FF08(&sMenuFadeSprites[0]);
    func_8011FF08(&sMenuFadeSprites[1]);
    sMenuFadeLoaded = 0;
}

/* Loads the two fade sprites and parks them off screen, left and right.
 * __inline and not static: the ROM has this body out of line here AND
 * open-coded in menuFadeClose and menuFadeOpen, where the two sprite
 * addresses are separate `la`s instead of $s0 and $s0 + 0x74. One source,
 * both shapes: MATCHING_GUIDE's note on expand_inline_function is the likely
 * mechanism, the measurement is that all three copies match from this body.
 * The colour bytes are one chain, like the two
 * scale chains: it stores right to left, which is the ROM's [1] b, g, r then
 * [0] b, g, r (two chains in [0], [1] order store [0] first; the harness
 * cannot see that, the link can). */
__inline void menuFadeLoad(void) {
    screenObjAdd(&sMenuFadeSprites[0], "fade1.bmp", 0xA0, 0x78, 0, 1);
    screenObjAdd(&sMenuFadeSprites[1], "fade2.bmp", 0xA0, 0x78, 0, 1);
    sMenuFadeSprites[0].x = -250.0f;
    sMenuFadeSprites[1].x = 550.0f;
    sMenuFadeSprites[0].scaleY = sMenuFadeSprites[1].scaleY = 0x2454;
    sMenuFadeSprites[0].scaleX = sMenuFadeSprites[1].scaleX = 0x32C8;
    sMenuFadeSprites[0].r = sMenuFadeSprites[0].g = sMenuFadeSprites[0].b =
        sMenuFadeSprites[1].r = sMenuFadeSprites[1].g = sMenuFadeSprites[1].b = 0;
    sMenuFadeSprites[0].belowText = 0;
    sMenuFadeSprites[1].belowText = 0;
    gMenuFadeDir = MENU_FADE_STILL;
    sMenuFadeLoaded = 1;
}

/* Starts the fade sprites closing in: direction +1, speed 1.2, opaque. */
void menuFadeClose(void) {
    if (sMenuFadeLoaded == 0) {
        menuFadeLoad();
    }
    sMenuFadeSprites[0].x = -220.0f;
    sMenuFadeSprites[1].x = 520.0f;
    gMenuFadeDir = MENU_FADE_CLOSE;
    sMenuFadeSpeed = 1.2f;
    gMenuFadeAlpha = 0xFF;
}

void menuFadeWait(void) {
}

/* Starts the fade sprites opening out from the centre: direction -1, speed
 * 1.5. */
void menuFadeOpen(void) {
    if (sMenuFadeLoaded == 0) {
        menuFadeLoad();
    }
    sMenuFadeSprites[0].x = 178.0f;
    sMenuFadeSprites[1].x = 122.0f;
    gMenuFadeDir = MENU_FADE_OPEN;
    sMenuFadeSpeed = 1.5f;
}

/* Moves the fade sprites: both at y 520 (120 once gMenuExitFade is set), x
 * stepping apart or together by a speed that grows 16% a tick. gMenuFadeDone is
 * set while the move has finished. Closing in also steps gMusicVolumeNow down by
 * 1000 a tick into sndSetMasterVolume(2, ...) and, until x reaches 160, the alpha
 * at gMenuFadeAlpha down by 10.
 *
 * The y stores are written in both arms: cross-jumping merges them below the
 * join, which is where the ROM has them, and the join is what makes it reload
 * gMenuExitFade. One assignment from a selected value becomes a branchless
 * load-520 / bnez / load-120 and keeps the flag in a register (108 words).
 * 1.16 is a double. */
void menuFadeUpdate(void) {
    if (sMenuFadeLoaded != 0) {
        if (gMenuExitFade == 0) {
            sMenuFadeSprites[0].y = 520.0f;
            sMenuFadeSprites[1].y = 520.0f;
        } else {
            sMenuFadeSprites[0].y = 120.0f;
            sMenuFadeSprites[1].y = 120.0f;
        }
        gMenuFadeDone = 1;
        if (gMenuFadeDir == MENU_FADE_OPEN) {
            if (sMenuFadeSprites[0].x > -250.0f) {
                gMenuFadeDone = 0;
            }
        } else {
            if (gMenuExitFade != 0) {
                if (gMusicVolumeNow > 0) {
                    gMusicVolumeNow -= 1000;
                }
                if (gMusicVolumeNow < 0) {
                    gMusicVolumeNow = 0;
                }
                sndSetMasterVolume(SND_MASK_MUSIC, gMusicVolumeNow);
            }
            if (sMenuFadeSprites[0].x < 160.0f) {
                if (gMenuFadeAlpha > 0) {
                    gMenuFadeAlpha -= 10;
                }
                if (gMenuFadeAlpha < 0) {
                    gMenuFadeAlpha = 0;
                }
                gMenuFadeDone = 0;
            }
        }
        if (gMenuFadeDone == 0) {
            sMenuFadeSprites[0].x += sMenuFadeSpeed * gMenuFadeDir;
            sMenuFadeSprites[1].x -= sMenuFadeSpeed * gMenuFadeDir;
            sMenuFadeSpeed *= 1.16;
        }
    }
}

/* The boot logo screens, one call a tick, returning 1 when done. Tick 1
 * builds the backdrop -- the N64 logo, or the licence screen straight away
 * when osTvType is non-zero -- which fades in over ticks 2..69. A press after
 * tick 125 swaps in the licence screen, a second after tick 250 leaves.
 *
 * Forced by the ROM, each with the alternative measured:
 *  - `goto done`: the non-zero osTvType path enters the one copy of the
 *    teardown directly. A flag tested by the second `if` is not threaded away
 *    (174 words), and writing the teardown twice leaves two copies of both
 *    loops (189), because cross-jumping stops at a label.
 *  - the tick window is two nested tests: `>= 2 && < 70` folds to one range
 *    check (addiu -2 / sltiu 68).
 *  - the alpha step re-reads the member in each arm; cross-jumping merges the
 *    two byte stores and the shared QImode load is what leaves the ROM's
 *    `andi`. A u8 local is promoted to SImode and has none.
 *  - the ternary names "n64.bmp" first: that is the pool order, and the
 *    opposite test sense flips the `bnez` to `beqz`. */
static s32 logoScreens(MenuInput *input, State *state) {
    s32 i;

    if (sLogoTick == 0) {
        texBankLoad(0);
        gViewFar = 30000;
    }
    if (sLogoTick == 1) {
        gMenuBackdrop = jalloc(0x70, 1, "Backdrop");
        gMenuBackdrop->unk6C = gMenuBackdrop->unk6D = gMenuBackdrop->unk6E = 0xFF;
        gMenuBackdrop->alpha = 0;
        gMenuBackdrop->unk4C = 10;
        backdropLink(gMenuBackdrop);
        texFind(&gMenuBackdrop->tex,
                      crcString((D_80000300 == 0) ? "n64.bmp" : "licence.bmp"), 1);
        gMenuBackdrop->unk58 = 0x400;
        gMenuBackdrop->unk5A = 0x400;
        gFog.r = 0;
        gFog.g = 0;
        gFog.b = 0;
    }
    if (sLogoTick >= 2) {
        if (sLogoTick < 70) {
            if (gMenuBackdrop->alpha < 0xFF) {
                if (gMenuBackdrop->alpha + 10 < 0x100) {
                    gMenuBackdrop->alpha += 10;
                } else {
                    gMenuBackdrop->alpha = 0xFF;
                }
            }
        }
    }
    sLogoTick++;
    if (sLogoTick == 125 || sLogoTick == 250) {
        screenFadeOut();
    }
    if (sLogoTick > 125 && screenFadeIsOut() != 0 && sLogoScreen == 0) {
        if (D_80000300 != 0) {
            goto done;
        }
        sLogoScreen = 1;
        texFind(&gMenuBackdrop->tex, crcString("licence.bmp"), 1);
        screenFadeIn();
    }
    if (sLogoTick > 250 && screenFadeIsOut() != 0 && sLogoScreen == 1) {
done:
        for (i = 0; i < 5; i++) {
            jfree(&D_8028F7DC[i].unk00);
        }
        for (i = 0; i < 38; i++) {
            jfree(&gPclTex[i].unk00);
        }
        freeBackdrops();
        return 1;
    }
    return 0;
}

/* Pulses the two highlight colours: sHighlightAlpha is the alpha, chasing the
 * random target sHighlightTarget by -6 / +5 a tick; a new target is drawn once it
 * is within 6. Both are unsigned (sltu), and each test re-reads the alpha the
 * previous one may have stored. */
static s32 highlightPulse(void) {
    sHighlightA.r = 0;
    sHighlightA.g = 0xFF;
    sHighlightA.b = 0;
    sHighlightA.a = sHighlightAlpha;
    gHighlightB.r = 0;
    gHighlightB.g = 0xFF;
    gHighlightB.b = 0xE6;
    gHighlightB.a = ~sHighlightAlpha;
    if (sHighlightTarget < sHighlightAlpha) {
        sHighlightAlpha -= 6;
    }
    if (sHighlightAlpha < sHighlightTarget) {
        sHighlightAlpha += 5;
    }
    if (abs(sHighlightAlpha - sHighlightTarget) < 6) {
        sHighlightTarget = randInt(0xFF);
    }
    return 0;
}

/* Tears the front end down: sprites, backdrop, the foreground actors, every
 * bank's allocations and both sprite lists, then hands the upper region back
 * to the heap. The second half is src/game/game.c's freeScn nearly
 * statement for statement and is spelled as that file spells it. The first
 * three calls after textQueueReap are menuFadeFree open-coded: its two
 * sprite addresses are separate `la`s here, $s0 and $s0 + 0x74 out of line. */
void killTitle(void) {
    s32 i;
    s32 j;
    ScreenSpr *screenSpr;
    ScreenSpr *nextScreenSpr;
    Spr *spr;
    Spr *nextSpr;

    gFrameInterval = 3;
    gTextScale = 1.0f;
    stopDrawing("killtitle");
    textQueueReap();
    menuFadeFree();
    func_8011FF08(&gMenuCursor);
    jfree(&gMenuBackdrop);
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 300;
    gGameState[0].fadeTarget = 300;
    screenFadeUpdate();
    fgObjsFree();
    gGameState[0].mode = 4;
    gMenuState = MENU_TITLE;
    gMenuNextState = MENU_TITLE;
    gMenuStep = MENU_STEPS;
    gScreenTick = 0;
    gBannerSwayOff = 0x1F;
    gCamera.shotTimer = 0;
    gModeFrames = 0;
    jallocDump();
    screenSprListInit();
    sprListInit();
    actorListsInit();
    backdropListInit();
    lightsInit();
    ambSndInit();
    for (i = 0; i < 5; i++) {
        for (j = 0; j < gObjBanks[i].count; j++) {
            modelFreeDeform(gObjBanks[i].entries[j].obj->root);
        }
        jfree(&gObjBanks[i].data);
        gObjBanks[i].count = 0;
    }
    for (i = 0; i < 5; i++) {
        jfree(&D_8028F7DC[i].unk00);
    }
    for (i = 0; i < 38; i++) {
        jfree(&gPclTex[i].unk00);
    }
    for (screenSpr = gScreenSprs.sentinel.next; screenSpr != &gScreenSprs.sentinel; screenSpr = nextScreenSpr) {
        nextScreenSpr = screenSpr->next;
        func_8011FF08(screenSpr);
        screenSpr->next = NULL;
        jfree(&screenSpr);
    }
    screenSprListInit();
    for (spr = gSprs.sentinel.next; spr != &gSprs.sentinel; spr = nextSpr) {
        nextSpr = spr->next;
        jfree(&spr);
    }
    freeBackdrops();
    initLevelSystems();
    jallocDump();
    textLoadFonts();
    actorFree(&gCamEye);
    actorFree(&gCamera.lookAt);
    jallocInit(&D_802B0D10, 0x80400000 - (s32)&D_802B0D10);
    objBankLoad(0);
    camInit();
}

/* Creates one foreground actor from model `name`: position, Euler rotation,
 * scale, and an alpha that also sets flag 2 on the model unless it is 0xFF.
 * Every actor's quaternion is then rebuilt from its rotation. Each access
 * goes back through gFgObjs[D_801EC860], as the ROM reloads it. */
void fgObjCreate(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz,
                   f32 sx, f32 sy, f32 sz, s32 alpha) {
    s32 i;

    gFgObjs[D_801EC860] = jalloc(0xE4, 1, "FGObj");
    actorLoadModel(gFgObjs[D_801EC860], name, x, y, z, 0);
    gFgObjs[D_801EC860]->scale.x = sx;
    gFgObjs[D_801EC860]->scale.y = sy;
    gFgObjs[D_801EC860]->scale.z = sz;
    gFgObjs[D_801EC860]->rot.x = rx;
    gFgObjs[D_801EC860]->rot.y = ry;
    gFgObjs[D_801EC860]->rot.z = rz;
    if (alpha != 0xFF) {
        gFgObjs[D_801EC860]->model->root->flags.h.h32 |= 2;
    }
    gFgObjs[D_801EC860]->alpha = alpha;
    D_801EC860++;
    for (i = 0; i < D_801EC860; i++) {
        eulerToQuat(&gFgObjs[i]->orient, &gFgObjs[i]->rot.x);
    }
}

/* Records the first n foreground actors' rest position (x, y) and rotation
 * term, then resets the four swing slots: amplitude 300, speed 4, stage 1. */
void fgSwingInit(s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        sFgRestX[i] = gFgObjs[i]->pos.x;
        sFgRestY[i] = gFgObjs[i]->pos.y;
        sFgRestRot[i] = gFgObjs[i]->rot.y;
    }
    gFgSwingAmp[0] = 300.0f;
    gFgSwingAmp[1] = 300.0f;
    gFgSwingAmp[2] = 300.0f;
    gFgSwingAmp[3] = 300.0f;
    sFgSwingSpeed[0] = 4.0f;
    sFgSwingSpeed[1] = 4.0f;
    sFgSwingSpeed[2] = 4.0f;
    sFgSwingSpeed[3] = 4.0f;
    gFgSwingStage[0] = 1;
    gFgSwingStage[1] = 1;
    gFgSwingStage[2] = 1;
    gFgSwingStage[3] = 1;
    sFgSwingTick = 0;
}

/* As fgSwingInit's loop, with every actor's swing speed reset to 3. */
void fgSwingLeaveInit(s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        sFgRestX[i] = gFgObjs[i]->pos.x;
        sFgRestY[i] = gFgObjs[i]->pos.y;
        sFgRestRot[i] = gFgObjs[i]->rot.y;
        sFgSwingSpeed[i] = 3.0f;
    }
}

/* The foreground objects swinging away from rest as a screen is left, once a
 * tick (the exit handlers run it until the fade is done): each takes its
 * alpha from slot 0's amplitude (opaque at 0, clear past 110), is displaced
 * from its rest position along the axis and
 * sign its kind (gFgSwingDir) names -- 0/1 plus/minus in y, 2/3 minus/plus in x
 * at 1.6 times the amplitude -- with unk78[0] displaced to match, and has its
 * amplitude grown by a speed that itself grows 0.8 a tick, up to 500.
 *
 * The alpha is one conditional expression assigned to the member: the ROM
 * loads the actor pointer before the first test and stores in every arm. As
 * if/else statements it is 190 words. 111.0f in the first test and 110.0f in
 * the others are the ROM's two literals. gFgSwingStage[4] is discussed at its
 * declaration. 1.6 and 0.8 are doubles. */
void fgSwingLeave(s32 n) {
    s32 i;

    gMenuReady = 0;
    for (i = 0; i < n; i++) {
        gFgObjs[i]->alpha = (gFgSwingStage[4] < 2)
            ? (((111.0f - gFgSwingAmp[0]) * 255.0f / 110.0f > 255.0f) ? 0xFF
               : (((110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f < 0.0f) ? 0
                  : (110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f))
            : 0xFF;
        switch (gFgSwingDir[i]) {
        case 0:
            gFgObjs[i]->pos.y = sFgRestY[i] + gFgSwingAmp[i];
            gFgObjs[i]->rot.x = sFgRestRot[i] + gFgSwingAmp[i] / sFgSwingRotDiv;
            break;
        case 1:
            gFgObjs[i]->pos.y = sFgRestY[i] - gFgSwingAmp[i];
            gFgObjs[i]->rot.x = sFgRestRot[i] + gFgSwingAmp[i] / sFgSwingRotDiv;
            break;
        case 2:
            gFgObjs[i]->pos.x = sFgRestX[i] - gFgSwingAmp[i] * 1.6;
            gFgObjs[i]->rot.x = sFgRestRot[i] + gFgSwingAmp[i] / sFgSwingRotDiv;
            break;
        case 3:
            gFgObjs[i]->pos.x = sFgRestX[i] + gFgSwingAmp[i] * 1.6;
            gFgObjs[i]->rot.x = sFgRestRot[i] + gFgSwingAmp[i] / sFgSwingRotDiv;
            break;
        }
        if (gFgSwingAmp[i] < 500.0f) {
            gFgSwingAmp[i] += sFgSwingSpeed[i];
            sFgSwingSpeed[i] += 0.8;
        }
    }
    for (i = 0; i < D_801EC860; i++) {
        eulerToQuat(&gFgObjs[i]->orient, &gFgObjs[i]->rot.x);
    }
}

/* The same objects swinging in to rest, from the amplitude fgSwingInit
 * set (every screen's update runs it): as fgSwingLeave (at 1.2 times the
 * amplitude), but each slot waits for its own start tick (sFgSwingDelay against
 * the sFgSwingTick counter), shrinks its amplitude, and on reaching 1 reverses
 * its speed scaled by sFgSwingBounce and moves to the next stage -- a bounce. At
 * stage 3 the actor is put back at rest; the `j` loop that does it indexes
 * with `i`, as the ROM does (its five pointers are copies of the outer
 * loop's and none of them advances). gMenuReady reports the last slot done.
 *
 * `sFgSwingTick > sFgSwingDelay[i]` is spelled in the ROM's load order; the other
 * way round the two loads swap. */
void fgSwingArrive(s32 n) {
    s32 i;
    s32 j;

    if (gFgSwingStage[n - 1] >= 3) {
        gMenuReady = 1;
    } else {
        gMenuReady = 0;
    }
    for (i = 0; i < n; i++) {
        if (gFgSwingStage[i] < 4) {
            gFgObjs[i]->alpha = (gFgSwingStage[4] < 2)
                ? (((111.0f - gFgSwingAmp[0]) * 255.0f / 110.0f > 255.0f) ? 0xFF
                   : (((110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f < 0.0f) ? 0
                      : (110.0f - gFgSwingAmp[0]) * 255.0f / 110.0f))
                : 0xFF;
            switch (gFgSwingDir[i]) {
            case 0:
                gFgObjs[i]->pos.y = sFgRestY[i] + gFgSwingAmp[i];
                gFgObjs[i]->rot.x = sFgRestRot[i] + gFgSwingAmp[i] / sFgSwingRotDiv;
                break;
            case 1:
                gFgObjs[i]->pos.y = sFgRestY[i] - gFgSwingAmp[i];
                gFgObjs[i]->rot.x = sFgRestRot[i] + gFgSwingAmp[i] / sFgSwingRotDiv;
                break;
            case 2:
                gFgObjs[i]->pos.x = sFgRestX[i] - gFgSwingAmp[i] * 1.2;
                gFgObjs[i]->rot.x = sFgRestRot[i] + gFgSwingAmp[i] / sFgSwingRotDiv;
                break;
            case 3:
                gFgObjs[i]->pos.x = sFgRestX[i] + gFgSwingAmp[i] * 1.2;
                gFgObjs[i]->rot.x = sFgRestRot[i] + gFgSwingAmp[i] / sFgSwingRotDiv;
                break;
            }
            if (sFgSwingTick > sFgSwingDelay[i]) {
                gFgSwingAmp[i] -= sFgSwingSpeed[i];
                if (gFgSwingAmp[i] < 0.0f) {
                    gFgSwingAmp[i] = 0.0f;
                }
                sFgSwingSpeed[i] += 0.8;
                if (gFgSwingAmp[i] < 1.0f) {
                    sFgSwingSpeed[i] *= -sFgSwingBounce[i];
                    gFgSwingStage[i]++;
                }
                if (gFgSwingStage[i] >= 3) {
                    for (j = 0; j < n; j++) {
                        gFgObjs[i]->pos.x = sFgRestX[i];
                        gFgObjs[i]->pos.y = sFgRestY[i];
                        gFgObjs[i]->rot.x = sFgRestRot[i];
                        gFgSwingAmp[i] = 0.0f;
                    }
                }
            }
        }
    }
    sFgSwingTick++;
    for (i = 0; i < D_801EC860; i++) {
        eulerToQuat(&gFgObjs[i]->orient, &gFgObjs[i]->rot.x);
    }
}

/* Frees every foreground actor fgObjCreate created. */
void fgObjsFree(void) {
    s32 i;

    for (i = 0; i < D_801EC860; i++) {
        actorFreeBlocks(gFgObjs[i], -1);
        jfree(&gFgObjs[i]);
    }
    D_801EC860 = 0;
}

/* One tick of the front-end state machine: gMenuState picks the State,
 * gMenuStep the handler within it. Empty handler slots are stepped over, and
 * a handler returning non-zero advances to the next. The handler is passed
 * the State as well as the input code -- the ROM builds the State's address
 * in $a1 and indexes funcs[] off that same register.
 *
 * The count is stored before gFgSwingStage[4] is cleared. Written the other way
 * round the clear is emitted ahead of the index multiply and the `.count`
 * load, 81/92; the ROM has it after them. (With the word declared as a scalar
 * of its own the opposite statement order is the one that matches -- a scalar
 * store sinks below that load and an array element's does not, presumably
 * MEM_IN_STRUCT_P; not confirmed in a dump. fgSwingArrive rules the scalar
 * declaration out.) */
void menuRunState(MenuInput *input) {
    sMenuItemCount = sMenuStates[gMenuState].count;
    gFgSwingStage[4] = 0;
    if (gMenuStep >= MENU_STEPS) {
        gMenuStep = 0;
    }
    while (sMenuStates[gMenuState].funcs[gMenuStep] == NULL) {
        menuNextStep(&gMenuStep);
    }
    if (sMenuStates[gMenuState].funcs[gMenuStep](input, &sMenuStates[gMenuState]) != 0) {
        menuNextStep(&gMenuStep);
    }
    gMenuTimer += 1.0f;
}

/* Continue-game entry: tears the front end down and starts the saved level. */
void actContGame(void) {
    D_801EC7A7 = 0;
    killTitle();
    stopDrawing("actcontgame");
    gameInitFromSlot();
    stNewLevel(gGameState[0].level);
}

/* Leaves the front end for game mode `mode`. The profiling tag is named twice,
 * around the teardown; one literal, so cse keeps its address in $s0. */
void cheatStart(s32 mode) {
    stopDrawing("cheatstart");
    killTitle();
    stopDrawing("cheatstart");
    gGameState[0].mode = mode;
    loadLevel(1);
    gMenuState = MENU_TITLE;
    gMenuNextState = MENU_NONE;
    gMenuStep = 0;
    gScreenTick = 0;
    gBannerSwayOff = 0x1F;
}

/* Advances a sub-state counter; running off the end of the seven-entry
 * handler table queues state 0xD and remembers the state being left. The load
 * and the increment are two statements on one variable -- `v = *step + 1`
 * puts the load in $v0 and the sum in $a2 -- and the two exclusions are
 * nested ifs, since `&&` folds them into one xori/sltu/and test. */
static s32 menuNextStep(s32 *step) {
    s32 v;
    s32 prev;

    v = *step;
    v++;
    if (v >= MENU_STEPS) {
        prev = gMenuNextState;
        gMenuNextState = MENU_NONE;
        gMenuState = prev;
        v = 0;
        if (gModeFrames >= 0xB) {
            if (prev != MENU_DIFFICULTY) {
                if (prev != MENU_CREDITS) {
                    D_801E58B0 = 0x14;
                }
            }
        }
    }
    *step = v;
    return v;
}

/* The front-end menu, once a tick. Tick 0 sets the scene up -- light, ambient,
 * fog and, for every state but 0, the "backgr.bmp" backdrop -- and the rest
 * turns the pad into an input code for the state machine: 0/1 stick down/up
 * (with a six-tick repeat delay), 4 select, 5 back, 6 nothing.
 *
 * Forced by the ROM, each with the alternative measured:
 *  - `input` is assigned 6 twice, by its initialiser and again after the
 *    setup block: both `sw` are in the ROM, and dropping the initialiser
 *    loses the first (267 words).
 *  - the fog colour is three statements in the backdrop arm (stores r, g, b)
 *    and one chain in the other (stores b, g, r). Spelled alike the two arms
 *    cross-jump into one copy (262 words).
 *  - `enable = 1` is written once, after the join. Written at the end of both
 *    arms it shares an address register with the `enable = 0` above, which
 *    costs $s1 and a larger frame. */
void doMenu(void) {
    MenuInput input = { MENU_INPUT_NONE };

    if (gScreenTick == 0) {
        stopDrawing("domenu");
        D_801E58B0 = 0;
        gFrameInterval = 2;
        initLevelSystems();
        gCamera.follow = &D_801ED3C4;
        gFog.enable = 0;
        gFog.r = 0;
        gFog.g = 0;
        gFog.b = 0;
        memFill(D_80092030, 0, 0x25800);
        memFill(D_800B7830, 0, 0x25800);
        screenFadeIn();
        lightSet(&sMenuLight, 0xFF, 0xC8, 0xFF, 0xFF, 0xC8, 0xFF, 4.0f, 1.0f, 0.0f);
        sMenuLight.next = NULL;
        lightAdd(&sMenuLight);
        lightsSetAmbient(&gLights, 100, 80, 80);
        fadeSetRgb(0, 0, 0);
        gGameState[0].fade = 0xFF;
        gGameState[0].fadeTarget = 300;
        if (gMenuState != MENU_LOGOS) {
            if (D_801E58B8 == 0) {
                texBankLoad(0);
                objBankLoad(70);
            }
            D_801E58B8 = 0;
            pclInit();
            musicPlay(60);
            freeBackdrops();
            gMenuBackdrop = jalloc(0x70, 1, "Backdrop");
            gMenuBackdrop->unk6C = gMenuBackdrop->unk6D = gMenuBackdrop->unk6E = gMenuBackdrop->alpha = 0xFF;
            backdropLink(gMenuBackdrop);
            texFind(&gMenuBackdrop->tex, crcString("backgr.bmp"), 1);
            gMenuBackdrop->unk58 = 0x400;
            gMenuBackdrop->unk5A = 0x400;
            gFog.r = 0;
            gFog.g = 0;
            gFog.b = 0;
        } else {
            gFog.r = gFog.g = gFog.b = 0;
        }
        gFog.enable = 1;
        gFog.min = 990;
        gFog.max = 1000;
        gViewFar = 2500;
        gGameState[0].fade = 0;
        gGameState[0].fadeTarget = 0;
        textSetFont(TEXT_FONT_HELP);
        startDrawing("domenu");
    }
    input.code = MENU_INPUT_NONE;
    gScreenTick++;
    if (gMenuReady != 0) {
        if (gPads[gPadPort].pressed[0] != 0 || gPads[gPadPort].pressed[3] != 0) {
            input.code = MENU_INPUT_SELECT;
        }
    }
    if (gMenuReady != 0) {
        if (gPads[gPadPort].pressed[1] != 0) {
            if (gMenuState != MENU_TITLE) {
                input.code = MENU_INPUT_BACK;
            }
        }
    }
    if (sMenuStickDelay == 0) {
        if (gPads[gPadPort].stickY != 0) {
            if (abs(gPads[gPadPort].stickY) > 40) {
                sMenuStickDelay = 6;
            }
            if (gPads[gPadPort].stickY > 40) {
                input.code = MENU_INPUT_UP;
            } else if (gPads[gPadPort].stickY < -40) {
                input.code = MENU_INPUT_DOWN;
            }
        }
    } else {
        sMenuStickDelay--;
    }
    menuCameraUpdate();
    menuRunState(&input);
    menuFadeUpdate();
}

/* The menu handler: eases the cursor sprite a third of the way to the current
 * item each tick, steps its scale towards sMenuCursorScale by 120, and then acts on
 * the input code -- 0/1 move down/up over the kind-3 items, 2/3 step to the
 * next/previous item if it is selectable, 4 select, 5 back.
 *
 * Read off the opcodes: the item's x goes through the unsigned int-to-float
 * path (cvt.d.w, bgez, add 4294967296.0) and its y through cvt.s.w, and `cur`
 * is compared with sltu, so unk04 and cur are u32. Each range test on the
 * item kind is two nested ifs; `> 0 && < 4` folds to addiu -1 / sltiu 3. The
 * jump table has seven slots, so input 6 has a case of its own. Case 3's
 * wrap stores `count`, not count - 1, as the ROM does. */
s32 menuNavigate(MenuInput *input, State *state) {
    gMenuCursorX = (f32)state->items[state->cur].x + gMenuCursorXOff;
    gMenuCursorY = state->items[state->cur].y;
    gMenuCursor.x -= (gMenuCursor.x - (f32)gMenuCursorX) / 3.0f;
    gMenuCursor.y -= (gMenuCursor.y - (f32)gMenuCursorY) / 3.0f;
    if ((f32)gMenuCursor.scaleX < sMenuCursorScale) {
        gMenuCursor.scaleX += 120;
        gMenuCursor.scaleY += 120;
    }
    if ((f32)gMenuCursor.scaleX > sMenuCursorScale) {
        gMenuCursor.scaleX -= 120;
        gMenuCursor.scaleY -= 120;
    }
    if (gMenuCursor.scaleX < 350) {
        sMenuCursorScale = 1024.0f;
    }
    if (gMenuCursor.scaleX > 909) {
        gMenuCursor.scaleX = 0x400;
        gMenuCursor.scaleY = 0x400;
    }
    switch (input->code) {
    case MENU_INPUT_DOWN:
        if ((u32)state->cur < sMenuItemCount - 1) {
            sfxPlay(0xD4, 100, 0x80, 0x80);
        }
        state->cur++;
        while (state->items[state->cur].kind == MENU_ITEM_SKIP) {
            state->cur++;
        }
        if (state->items[state->cur].kind == MENU_ITEM_END) {
            state->cur--;
        }
        break;
    case MENU_INPUT_UP:
        if ((u32)state->cur > gFgSwingStage[4]) {
            sfxPlay(0xD4, 100, 0x80, 0x80);
        }
        if (state->cur == 0) {
            state->cur = 1;
        }
        state->cur--;
        while (state->items[state->cur].kind == MENU_ITEM_SKIP) {
            state->cur--;
        }
        break;
    case MENU_INPUT_NEXT:
        if (state->items[state->cur + 1].kind > MENU_ITEM_PLAIN) {
            if (state->items[state->cur + 1].kind < MENU_ITEM_END) {
                state->cur++;
                if (state->items[state->cur].kind == MENU_ITEM_END) {
                    state->cur = 0;
                }
            }
        }
        return 1;
    case MENU_INPUT_PREV:
        if (state->cur == 0) {
            if (state->items[state->count - 1].kind > MENU_ITEM_PLAIN) {
                if (state->items[state->count - 1].kind < MENU_ITEM_END) {
                    state->cur = state->count;
                }
            }
        } else {
            if (state->items[state->cur - 1].kind > MENU_ITEM_PLAIN) {
                if (state->items[state->cur - 1].kind < MENU_ITEM_END) {
                    state->cur--;
                }
            }
        }
        return 1;
    case MENU_INPUT_SELECT:
        if (state->items[state->cur].next != MENU_NONE) {
            gMenuNextState = state->items[state->cur].next;
            gBannerSwayOff = 0x1F;
        }
        sfxPlay(0xD8, 100, 0x80, 0x80);
        gMenuCursor.scaleX = 700;
        gMenuCursor.scaleY = 700;
        sMenuCursorScale = 300.0f;
        return 1;
    case MENU_INPUT_BACK:
        gMenuNextState = MENU_TITLE;
        sfxPlay(0xD9, 100, 0x80, 0x80);
        return 1;
    case MENU_INPUT_NONE:
        break;
    }
    return 0;
}

/* THIS OBJECT'S .data, vram 0x801E5890..0x801E659C (ROM 0xE6890..0xE759C),
 * defined here in the ROM's order, below every function it names
 * (notes/code_8010E0D0_DATA.md). It starts behind asm/main.s's memory map
 * (gSnMemMap, 0x50 bytes); "@@8" debris at 0x801E659C ends it. Every slot
 * of the state table is called as a MenuHandler, (MenuInput *, State *),
 * and the screens' handlers are declared so in their headers. Two are
 * not: titleEnter (state 1, slot 0) genuinely takes and returns nothing,
 * and its initialiser draws gcc's "incompatible pointer type" warning;
 * the ROM cannot show whether the original cast it, so it is not cast
 * here. cameo.c's setPresent (state 0, slot 1) is defined (void) and is
 * declared here without a prototype, as this codebase declares a
 * function it calls through a different signature (owner ruling
 * 2026-12-01).
 * Pieces nothing references are marked UNKNOWN where they stand. */
s32 setPresent();

static f32 sMenuCursorScale = 1.0f;
s32 gMenuExitFade = 1;
s32 gMenuReady = 0;
s32 gPracticeMode = 0;
f32 gMenuTimer = 0.0f;
s32 gMenuNextState = MENU_NONE;
s32 gMenuStep = 0;
/* UNKNOWN: a word nothing references; its bytes are 0.3f. */
static f32 D_801E58AC = 0.3f;
static s32 D_801E58B0 = 0;
s32 gMenuState = MENU_LOGOS;
s32 D_801E58B8 = 1;

/* The front end's thirteen screens (State, include/menu.h): the handlers
 * the dispatcher calls by slot, the cursor, the item count and the items.
 * 36 words of it were raw code addresses in the ROM's data; they are the
 * functions named here. */
static State sMenuStates[MENU_COUNT] = {
    { { logoScreens, setPresent, 0, 0, 0, 0, 0 },
      0, 1,
      {
          { MENU_ITEM_PLAIN, 100, 100, 0, MENU_TITLE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { titleEnter, initTitleWait, titleStartSway, titleUpdate, 0, 0, titleExit },
      0, 5,
      {
          { MENU_ITEM_PLAIN, 50, 230, 0, MENU_LEVELSEL },
          { MENU_ITEM_PLAIN, 145, 48, 0, MENU_SLOTS },
          { MENU_ITEM_PLAIN, 120, 93, 0, MENU_PRACTICE },
          { MENU_ITEM_PLAIN, 122, 135, 0, MENU_OPTIONS },
          { MENU_ITEM_PLAIN, 110, 180, 0, MENU_TIMETRIAL },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { slotSelInit, 0, 0, slotSelUpdate, 0, 0, slotSelDone },
      0, 4,
      {
          { MENU_ITEM_PLAIN, 95, 60, menuItemNop, MENU_NONE },
          { MENU_ITEM_PLAIN, 80, 120, 0, MENU_CONTINUE },
          { MENU_ITEM_PLAIN, 80, 149, 0, MENU_NAME },
          { MENU_ITEM_PLAIN, 78, 184, slotSelCopyToggle, MENU_NONE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { 0, optionsInit, optionsStartSway, optionsUpdate, 0, 0, optionsExit },
      0, 4,
      {
          { MENU_ITEM_PLAIN, 116, 70, menuItemNop, MENU_NONE },
          { MENU_ITEM_PLAIN, 116, 103, menuItemNop, MENU_NONE },
          { MENU_ITEM_PLAIN, 116, 157, menuItemNop, MENU_CREDITS },
          { MENU_ITEM_PLAIN, 107, 185, 0, MENU_RECORDS },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { recordsInit, recordsUpdate, 0, recordsExit, 0, 0, 0 },
      0, 1,
      {
          { MENU_ITEM_PLAIN, 160, 200, 0, MENU_OPTIONS },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { initNameScr, nameScrUpdate, nameScrExit, 0, 0, 0, 0 },
      0, 2,
      {
          { MENU_ITEM_PLAIN, 100, 100, 0, MENU_CONTINUE },
          { MENU_ITEM_PLAIN, 100, 130, 0, MENU_CONTINUE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { creditsInit, creditsUpdate, creditsExit, 0, 0, 0, 0 },
      0, 1,
      {
          { MENU_ITEM_PLAIN, 100, 300, 0, MENU_TITLE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, titleDemoStart, 0, 0, 0 },
      0, 1,
      {
          { MENU_ITEM_PLAIN, 100, 100, 0, MENU_TITLE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, contGameStart, 0, 0, 0 },
      0, 1,
      {
          { MENU_ITEM_PLAIN, 100, 300, 0, MENU_TITLE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, levelSelectStart, 0, 0, 0 },
      0, 1,
      {
          { MENU_ITEM_PLAIN, 100, 300, 0, MENU_TITLE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { 0, 0, difficultyInit, difficultyUpdate, difficultyExit, 0, 0 },
      0, 2,
      {
          { MENU_ITEM_PLAIN, 75, 93, 0, MENU_TITLE },
          { MENU_ITEM_PLAIN, 57, 132, 0, MENU_TITLE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, practiceStart, 0, 0, 0 },
      0, 1,
      {
          { MENU_ITEM_PLAIN, 100, 300, 0, MENU_TITLE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, timeTrialStart, 0, 0, 0 },
      0, 1,
      {
          { MENU_ITEM_PLAIN, 100, 300, 0, MENU_TITLE },
          { MENU_ITEM_END, 0, 0, 0, 0 },
      } },
};

static u32 sHighlightAlpha = 0;
static u32 sHighlightTarget = 0xFF;
s32 gMenuFadeDir = MENU_FADE_STILL;
static f32 sMenuFadeSpeed = 1.0f;
s32 gMenuFadeDone = 1;
static s32 sMenuFadeLoaded = 0;
/* UNKNOWN: a word nothing references; its bytes are 0.5f. */
static f32 D_801E64D0 = 0.5f;
static u32 sLogoTick = 0;
static s16 sLogoScreen = 0;
/* UNKNOWN: three words nothing references, each 1.0f by its bytes. */
static f32 D_801E64DC[3] = { 1.0f, 1.0f, 1.0f };
static f32 sFgSwingBounce[4] = { 0.35f, 0.3f, 0.25f, 0.2f };
static s32 sFgSwingTick = 0;
static s32 sFgSwingDelay[4] = { 0, 8, 16, 24 };
s32 gFgSwingDir[8] = { 1, 2, 0, 3, 0, 0, 0, 0 };
static f32 sFgRestX[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static f32 sFgRestY[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static f32 sFgRestRot[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static f32 sFgSwingRotDiv = 10.0f;
static s16 sMenuStickDelay = 0;
/* UNKNOWN: a word nothing references, between the s16 above and the float
 * below, which would otherwise sit at 0x801E6594. */
static s32 D_801E6594 = 0;
f32 gMenuCursorXOff = 0.0f;
