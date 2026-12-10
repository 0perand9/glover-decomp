#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* RUN 17'S OBJECT: vram [0x80133E60, 0x80139C34), 9 functions, 24020 bytes.
 * All nine are C.
 *
 * Shape: the controller layer and what the player does with it.
 * padInit starts the controllers up; padReadDemo is the per-frame
 * update of one port, which is padRead (the read-back turned into the
 * game's Pad: stick, dead zone, button edges and timers, and the demo
 * recorder) or, during a demo, the playback of a recorded button stream.
 * playerControls is the player's controls for a frame, with the look-around
 * view (lookViewEnter enters it, lookViewExit leaves it) and the speed cap
 * actorCapSpeedXZ; padABStartHeld / padABStartPressed ask whether one of three
 * buttons is down / was just pressed. src/code_80139D70.c's main loop calls
 * the first, the per-frame pair and playerControls.
 *
 * notes/code_80133E60_NOTES.md has the frame tables, the Pad evidence
 * table and what -O0 does and does not let the ROM say about the source.
 *
 * This is one of the two seams notes/MAIN_CARVE.md investigated and DECLINED,
 * on the ground that "the two internal seams have NO fill at all" and each was
 * a ~78% FLUSH bet. That is still true of the fill; what has changed is that a
 * second mechanism is available.
 *
 * THE LOWER SEAM IS PROVED BY OPTIMISATION LEVEL, measured for both objects:
 *
 *   `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame-pointer setup)
 *   occurs NINE times in [0x80133E60, 0x80139C34) -- at 0x80133E6C,
 *   0x8013408C, 0x80135578, 0x80136418, 0x801364E4, 0x80136714, 0x80139914,
 *   0x801399F4, 0x80139AD8 -- and NOT ONCE in [0x80133900, 0x80133E60).
 *
 * The nine are one per function, each inside its function's prologue. Below
 * the seam there is no frame pointer at all, and the two clearest cases
 * exclude -O0 outright rather than merely failing to show it: func_80133900's
 * FIRST instruction is `addu $a3,$a0,$zero`, with no stack adjustment
 * anywhere, and func_80133B90 is three instructions long
 * (lw 0xDC($a0) / jr $ra / move). At -O0 this cc1 allocates a frame and
 * spills every parameter to it before use, so neither shape is reachable at
 * -O0. A different optimisation level cannot be the same translation unit.
 *
 * BY FILL CLASS THE SEAM IS STILL FLUSH and nothing changes that:
 * func_80133E24's jr $ra is at 0x80133E58, its delay slot at 0x80133E5C, and
 * 0x80133E60 is `addiu $sp,$sp,-0x30` with no padding between. The fill
 * oracle is simply silent here; the opt-level argument is what makes the
 * boundary a proof, exactly as for code_8017F25C's head.
 *
 * THE UPPER SEAM IS FILL-PROVED: twelve non-zero bytes
 * "30C02E69 64617461 24340000" -- ASCII ".idata$4" -- at 0x80139C34, after
 * actorCapSpeedXZ's jr $ra at 0x80139C2C and its delay slot. Carved as
 * asm/main2z2; the object above it is src/code_80139C40.c.
 *
 * THE RCSID PARTITION AGREES, derived independently: run 17's 140 references
 * span instructions 0x8013647C..0x80139C0C, every one inside this range, and
 * run 16's single reference (-1.0f at 0x80105934) is at 0x80133D9C, below the
 * seam. No function references two runs.
 *
 * SPLAT MIS-SPLITS THIS OBJECT 9 -> 22. The extents are declared in
 * linker_scripts/symbol_addrs.txt; every merged address was checked three
 * ways and the function count is confirmed by the nine frame setups.
 *
 * RODATA: the object owns run 17, ROM 0x6940..0x6B9C (glover.yaml). It is
 * the period assembler's li.s/li.d pool and nothing else, per function in
 * first-use order, so the functions below write their constants as plain
 * literals and must stay in text order.
 *
 * DATA AND BSS: the object owns and DEFINES its globals, .data
 * [0x801EC740, 0x801EC7A0) and .bss [0x801FA9E0, 0x801FB298); it is the
 * first game file that does. Their addresses come from the order of the
 * definitions below and from nothing else (notes/STITCH_FREE.md, the shift
 * test), so that order is part of the match.
 */

/* The head of the run: the "$Revision:" pair every source file in this ROM
 * emits, 0x24 bytes at 0x80105940 that nothing references. They are two
 * `#ident` directives. Measured: for
 *     #ident "$Revision: 1.17 $"
 *     #ident "$Revision: 1.49 $"
 * this cc1 writes `.rdata` and two `.ascii` lines at the head of its output,
 * with no label and no alignment between them or behind them: two 18-byte
 * strings 0x12 apart, which no pair of char arrays gives (cc1 word-aligns an
 * array, so a second one would sit at +0x14). The first pooled constant
 * follows directly, at pair + 0x24, where the ROM has it.
 * In the original they came from two headers every file includes (the same
 * two revisions appear in libultra's own objects: notes/SDK_REFERENCES.md);
 * which headers is not known, and include/ is not this file's to edit, so
 * they stand here. This file has no GLOBAL_ASM pragma left. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The actor sub-objects this file reaches (tags from include/structs.h). Each
 * is the union of what src/code_80165340.c and src/code_80162BE0.c name in
 * theirs, plus what this object shows; a member cites the instruction here
 * that reads or writes it at that width. */

/* A surface an actor touches: the plane's normal, then (as
 * src/code_80165340.c has it) its constant and a material byte that indexes
 * D_801ED74C. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f unk00;    /* lwc1 0x0 / 0x4 / 0x8 at 0x801373B8.. */
    /* 0x0C */ f32   unk0C;
    /* 0x10 */ u8    pad10[0x64];
    /* 0x74 */ u8    unk74;    /* lbu 0x74($v1) at 0x80138280 */
} Plane;

/* The 0x5AC-byte object at 0x8028FBD8, as src/code_80165340.c establishes it
 * (base and size from playerInit's memZero call; see that file).
 * This is that file's declaration with three members named out of its
 * padding, each at the width this object reads it:
 *   +0x01C  s16     lh at 0x801367B8      (there: u8 unk1C[2])
 *   +0x4E4  Plane * lw at 0x801367E8, then lwc1 0x4 off it at 0x801367FC and
 *                   passed on as a plane at 0x80138698 (there: inside
 *                   u8 unk4D8[0x18])
 *   +0x570  s16     lh at 0x80137F4C      (there: u8 unk570[4]) */

/* One row of the surface-material table at 0x801ED74C, stride 0x1C (the ROM
 * indexes it as ((i << 3) - i) << 2), as src/code_8015C350.c declares it. */

/* The 0x1C-byte save slot, as src/code_8011C7F0.c and src/code_80165340.c
 * declare it; this object reads unk11 of the current one (0x801396CC). */

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
/* As src/code_80155B90.c, src/code_80179810.c and src/code_801B4010.c have
 * it. At -O0 the ROM's shape for it is: the operand computed once into the
 * result register, computed again for the test against zero, and negated in
 * place on the false side (0x80136FDC..0x80137018). */
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EC740, 0x801EC7A0),
 * 0x60 bytes, DEFINED here in the ROM's order (glover.yaml carves the range
 * out of main_data; notes/code_80133E60_GLOBALS.md has the extent's evidence,
 * notes/STITCH_FREE.md the rules). cc1 writes an initialised global into .data where its definition
 * stands, in definition order, static or not, so the order of these lines IS
 * the layout: do not sort or regroup them. The two zero bytes at 0x801EC74A
 * and the two at 0x801EC776 are cc1's own `.align 2` ahead of an array and
 * of a float; nothing here writes them.
 * That the ones holding zero are in .data at all says the source gave each
 * an explicit `= 0`: without an initialiser this cc1 emits `.comm` and the
 * variable goes to .bss (as the ones further down do).
 *
 * The view mode (0 is the look-around view: lookViewEnter stores 0 and
 * lookViewExit puts 1 back; playerControls tests for 1 or 2). Stored here
 * and by src/code_8011AB30.c, read by ten more objects;
 * include/variables.h declares it. First word of the run. */
s32 gControlMode = 1;
/* The port whose buttons are being recorded (compared with D_80202218 at
 * 0x8013534C and used as the index at 0x801353D4). Nothing in the ROM writes
 * it. */
s32 gDemoRecordPort = 0;
u8 gPauseBlocked = 0;
u8 gPad0Present = 0;
/* One mask per button, in the order of Pad's arrays: la at 0x80134460,
 * + (i << 1) at 0x80134468. The values are libultra's CONT_A, CONT_B, CONT_G
 * (Z), CONT_START, CONT_L, CONT_R, the d-pad left, right, up, down and the C
 * buttons left, right, up, down. Fourteen: the next symbol is 28 bytes on. */
u16 gPadButtonMasks[14] = {
    0x8000, 0x4000, 0x2000, 0x1000, 0x0020, 0x0010, 0x0200,
    0x0100, 0x0800, 0x0400, 0x0002, 0x0001, 0x0008, 0x0004,
};
/* The demo's input record and the cursor into it: a run of (frame, buttons)
 * pairs of 16-bit words, closed by a frame of -1.
 * THE CURSOR IS A POINTER TO A 16-BIT TYPE: it is stepped by `lw / addiu 2 /
 * addu / sw` (0x801354C8, 0x801355EC, 0x801357B0, 0x801357DC), the extra
 * move being the post-increment's, where `+= 2` on a byte pointer has no
 * move (three instructions for the ROM's four, measured). The words go
 * through it with lhu / sh at 0x0. In THIS object u16 against s16 cannot be
 * told apart: every load through it is narrowed again by the store that
 * follows (a 16-bit value copied to a 16-bit place is loaded with lhu
 * whatever its sign). src/code_80180A80.c decides it: it stores the end
 * marker -1 through the cursor with `li $v0,-1` (0x80181858), which a u16
 * pointee does not give (`li $v0,0xFFFF`). So the pointee is s16, and no
 * file needs a cast. The start pointer is declared the same type because
 * it is assigned to the cursor (0x801355D4); nothing here reads through it.
 * The start pointer is initialised (.data); the cursor, gDemoCursor, is not
 * (.bss, below). */
s16 *gDemoRecord = NULL;
/* The recorded port's buttons as a bit mask, this frame's and the frame
 * before's. CHOICE: one array of two. The ROM reads and writes 0x801EC76C and
 * 0x801EC76E as separate halfwords (0x801353A0, 0x801353A8) and nothing
 * relates them; two adjacent variables assemble identically, in the code and
 * (a u16 scalar is `.align 1`) in .data. */
u16 gDemoButtonMask[2] = { 0xFFFF, 0xFFFF };
u16 D_801EC770 = 0;           /* lhu, addiu 1, sh at 0x80135538..0x80135548 */
s16 gDemoNextFrame = 0;           /* lh at 0x80135788; compared with -1 at 0x80135800 */
s16 gDemoEndTimer = 0;           /* lh at 0x80135818 */
f32 D_801EC778 = 0.4f;
f32 D_801EC77C = 0.3f;
f32 D_801EC780 = 200.0f;
f32 gLookEyeStep = 16.0f;
f32 gLookAtDistance = 100.0f;
s32 D_801EC78C = 0;
/* UNKNOWN: no instruction in the ROM references 0x801EC790, and no data word
 * holds its address. The word is 0x3BE56042, which is 0.007f, and it sits
 * between two of this object's own variables, so it is defined as what its
 * bytes and its neighbours say: one more f32 of this run that nothing uses. */
f32 D_801EC790 = 0.007f;
f32 gLookExitPitch = 6.0f;
f32 D_801EC798 = 1.0f;
f32 D_801EC79C = 5.0f;
extern u8 D_801EC7D3;
extern f32 D_801EEB84;
extern u8 D_801F20F0;         /* as src/code_801B7B40.c */
/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x801FA9E0, 0x801FB298),
 * 0x8B8 bytes, DEFINED here in the ROM's order (glover.yaml carves the range
 * out of main_bss; notes/code_80133E60_GLOBALS.md has the extent's evidence,
 * notes/STITCH_FREE.md the rules). The ROM lays the block out as ONE list,
 * each variable after the one before, aligned to 8 if it is 8 bytes or more,
 * to 4 if 4 or more, to 2 if 2 or more; and cc1 writes a file's `.comm` /
 * `.lcomm` lines at the end of its output in the order each variable was
 * FIRST DECLARED. So the order of these lines is the layout, an `extern` of
 * one of them placed above this block (here or in a header) would move it,
 * and none of them may gain an initialiser (that would move it to .data).
 * The gaps at 0x801FA9E6 (2) and 0x801FA9EC (4) are that alignment.
 *
 * None is `static`. Five cannot be (other files use them); for the rest the
 * ROM does not say, and the layout is the same either way. The first three
 * are each used by one function only, in function order, which is also where
 * `static` locals of padRead and padReadDemo would land: a CHOICE.
 *
 * The frame padRead last ran in (compared with gModeFrames). */
s32 gPadRecordFrame;
u16 gDemoButtons;               /* sh at 0x801357AC; copied to OSContPad.button at 0x801358E4 */
s32 gDemoReadFrame;               /* the frame padReadDemo last ran in */
/* The controllers' message queue: 0x18 bytes (the next symbol is 0x18 on),
 * handed to osCreateMesgQueue, osSetEventMesg and osContInit. It was defined
 * as bytes until the game's files could name the type (PR/os_message.h). */
OSMesgQueue gContMesgQ;
OSContStatus gContStatus[4];   /* what osContInit fills: one per port */
/* Nothing in this object uses it. src/code_80180A80.c (`extern s32`) stores
 * what func_8010D4DC returns here when it writes the demo record out, and
 * func_8012399C in src/code_8011C7F0.c reads it. It is defined here because
 * it lies between two of this object's variables. */
s32 D_801FAA18;
f32 gLookSavedYaw;
/* The second queue's messages: osCreateMesgQueue(gSiMesgQ, gSiMesgBuf, 8). */
OSMesg gSiMesgBuf[8];
/* UNKNOWN: 0x50 bytes that no instruction in the ROM references and no data
 * word points at, between the eight messages above and the pads below.
 * Whether the buffer was declared longer than the count it was created with
 * or other variables nobody uses follow it, the ROM does not say; they are
 * defined as bytes so that the block's layout is the ROM's. */
u8 D_801FAA40[0x50];
/* Five records: the room to the next symbol is 5 * 0x190 exactly. Ports 0..3
 * are the loop's in padInit; src/code_80180A80.c uses the fifth. */
Pad gPads[5];
s16 *gDemoCursor;              /* the demo cursor; see gDemoRecord */
/* The first queue's one message. CHOICE: an array of one; a scalar passed by
 * address assembles the same. */
OSMesg gContMesgBuf[1];
/* The queue the controller read and the EEPROM calls wait on (osRecvMesg in
 * src/code_80139D70.c, src/code_80132940.c): an OSMesgQueue, as above. */
OSMesgQueue gSiMesgQ;
OSContPad gContPads[4];      /* what osContGetReadData fills */
extern Camera D_8028F9C8;
/* The word 4 bytes past the last member src/code_80162BE0.c's Camera names
 * (unk1CC at 0x8028FB94). No instruction this object has relates it to the
 * camera object, so it is declared on its own. */
extern s32 D_8028FB98;
/* Between the camera object and gPlayer; src/code_801AE510.c declares it
 * the same way. */
extern f32 D_8028FBCC;
extern Actor gPlayerActor;
extern Actor D_8029F978;

int abs(int x);
f32 sqrtf(f32);
f32 sinf(f32);
f32 cosf(f32);
/* Defined in C in other files, which have no caller outside themselves until
 * now and so are not in include/functions.h yet. func_801628F4 and
 * func_801B33A0 are declared there over private views of the actor record
 * (`Ent`, `ScreenSpr`) and of the plane (`Vec3f`, `Cand`); the calls here pass
 * &gPlayerActor / &D_8029F978 and a contact plane. */
void func_801B33A0(Actor *o, Plane **best, s32 *bestIdx);
/* Still assembly. */
f32 atan2Table(f32 y, f32 x);

void actorCapSpeedXZ(Actor *a, f32 arg1, f32 arg2);

/* Controller start-up: the SI message queue and its event, osContInit, a
 * second queue (the one the EEPROM layer in src/code_80132940.c uses), then
 * the per-port state. Every port's fourteen counters at +0xE0 start at
 * 999999, and each port that is plugged in and answering is marked present.
 *
 * The ports are walked from 3 down to 0, so `ret` ends as the LOWEST port
 * present, or -1 for none. The test that follows is `if (ret)`, which is true
 * for -1 as well (lw 0x1C($fp) / beqz at 0x8013402C): gPad0Present is set only
 * when port 0 has a controller, cleared otherwise, and the function returns 0
 * on every path.
 *
 * `unused` is the frame's: the locals the code touches end at 0x1F($fp) and
 * the frame is 0x30, eight bytes more than those four locals make. Nothing
 * reads or writes 0x20..0x27($fp), so the source declared one more local
 * behind `ret` and did not use it; its type is not recoverable (anything from
 * one to eight bytes gives the same frame). */
s32 padInit(void) {
    s32 i;
    s32 j;
    u8 pattern;
    s32 ret = -1;
    s32 unused;

    osCreateMesgQueue(&gContMesgQ, gContMesgBuf, 1);
    osSetEventMesg(5, &gContMesgQ, (void *)1);
    osContInit(&gContMesgQ, &pattern, gContStatus);
    osCreateMesgQueue(&gSiMesgQ, gSiMesgBuf, 8);
    osSetEventMesg(5, &gSiMesgQ, NULL);
    eepDelay(10000);
    for (i = 3; i >= 0; i--) {
        for (j = 0; j < 14; j++) {
            gPads[i].sincePressed[j] = 999999;
        }
        if (((pattern >> i) & 1) && !(gContStatus[i].errno & 8)) {
            gPads[i].present = 1;
            ret = i;
        }
    }
    if (ret) {
        gPad0Present = 0;
        ret = 0;
    } else {
        gPad0Present = 1;
    }
    return ret;
}

/* One port's controller read-back turned into the game's Pad: the stick
 * with its dead zone taken off, its length and angle, and for each of the
 * fourteen buttons whether it is down, was down, went down, and for how
 * long. The length two frames back is kept in unk188 / unk18C first.
 *
 * While gPlayer.inputLock is set for the port in play (and the game is not in
 * mode 5, nothing in D_801F20F0 or D_801EC7D3, and either unk12 of the game
 * state is set or the level is not 0x2C, 0x2D, 0x13 or 0x28) the port reads
 * as idle: stick zeroed, every button up, and only button 3 still followed.
 * Otherwise:
 *   - each stick axis is clamped to +-0x4F and loses a dead zone of 5;
 *   - the angle history shifts and every button is updated: unk060 holds a
 *     button off until it has been let go once, unk036 is the press edge,
 *     unk070 counts frames in the present state (unk0A8 gets the count when
 *     it changes) and unk0E0 frames since the last press;
 *   - on the port in play, a centred stick takes the direction of buttons
 *     6..9 at full deflection;
 *   - unk004 is the stick's length and, if it is not zero, unk008 its angle;
 *   - while a demo is being recorded (D_801EC7F0 == 1) the recorded port's
 *     buttons are packed into a mask, and each frame the mask changes the
 *     pair (frame, raw buttons) is appended to the record.
 *
 * WHAT THE ROM DECIDED:
 *  - `v` is an int and each clamp is two statements: the byte is loaded,
 *    clamped below as a byte (lbu, then sll/sra 24 around the test,
 *    0x80134628..0x80134648) and stored to 0x14($fp); then reloaded and
 *    clamped above as a word (0x80134650..0x80134664). Each is the ROM's
 *    MAX / MIN shape: the operand moved to the result, one test, the bound
 *    moved over it.
 *  - `abs(v)` is the bgez / move / negu triple with the move in the delay
 *    slot (0x8013466C): cc1's own abs pattern, the only filled slot in the
 *    function.
 *  - `stickX = v - 5` reads v's low half (lhu 0x16($fp), 0x801346AC): the
 *    store narrows the load.
 *  - $s0 IS THE INDEX OF `unk004 = sqrtf(...)`. The ROM forms pad * 0x190
 *    before the call and keeps it in $s0 across it (0x8013510C, used at
 *    0x801351E0), where the next statement, `unk008 = atan2Table(...)`,
 *    forms its index after the call. sqrtf is a built-in to this cc1, and
 *    for a built-in the left side is expanded first; for an ordinary call
 *    the call comes first (measured on a two-line probe). No local is
 *    `register`.
 *  - `unk070[i]++` forms the element's address three times (0x80134C3C,
 *    0x80134C74, 0x80134CAC) and uses the last two: the statement's value,
 *    the store and the load each expand the reference.
 *  - The record's cursor is stepped in a statement of its own: the word is
 *    stored through it first (0x801354C4), then the cursor is reloaded and
 *    advanced. `*gDemoCursor++ = x` advances first (1333 instructions for
 *    1339, measured).
 *  - `if (gModeFrames == gPadRecordFrame) return;` is a statement and not a fourth
 *    term of the condition above it: the ROM has bne over a jump
 *    (0x8013537C), where a last `&&` term is one branch.
 *  - The loop of the idle arm tests `i != 3` and repeats the two statements
 *    in both arms (0x80134298 and 0x80134370): they are written twice.
 *  - CHOICE, where the ROM cannot say: the idle arm ends in `return` (an
 *    else part holding the rest of the function puts the same jump at
 *    0x80134604). */
void padRead(s32 pad) {
    s32 i;
    s32 v;

    gPads[pad].stickMag2 = gPads[pad].stickMag1;
    gPads[pad].stickMag1 = gPads[pad].stickMag;
    if (gGameState[0].mode != 5 && D_801F20F0 == 0 && D_801EC7D3 == 0 && gPlayer.inputLock != 0 && pad == D_80202218 &&
        (gGameState[0].unk12 != 0 || (gGameState[0].level != 0x2C && gGameState[0].level != 0x2D &&
                                      gGameState[0].level != 0x13 && gGameState[0].level != 0x28))) {
        gPads[pad].stickX = 0;
        gPads[pad].stickY = 0;
        gPads[pad].stickMag = 0.0f;
        for (i = 0; i < 14; i++) {
            if (i != 3) {
                gPads[pad].downPrev[i] = gPads[pad].down[i];
                gPads[pad].down[i] = gPads[pad].pressed[i] = 0;
            } else {
                gPads[pad].downPrev[i] = gPads[pad].down[i];
                gPads[pad].down[i] = gPads[pad].pressed[i] = 0;
                if (gContPads[pad].button & gPadButtonMasks[i]) {
                    if (gPads[pad].ignore[i] == 0) {
                        gPads[pad].down[i] = 1;
                    }
                } else {
                    gPads[pad].ignore[i] = 0;
                }
                if (gPads[pad].down[i] && gPads[pad].downPrev[i] == 0) {
                    gPads[pad].pressed[i] = 1;
                }
            }
        }
        return;
    }
    v = MAX(gContPads[pad].stick_x, -0x4F);
    v = MIN(v, 0x4F);
    if (abs(v) > 5) {
        if (v > 0) {
            gPads[pad].stickX = v - 5;
        } else {
            gPads[pad].stickX = v + 5;
        }
    } else {
        gPads[pad].stickX = 0;
    }
    v = MAX(gContPads[pad].stick_y, -0x4F);
    v = MIN(v, 0x4F);
    if (abs(v) > 5) {
        if (v > 0) {
            gPads[pad].stickY = v - 5;
        } else {
            gPads[pad].stickY = v + 5;
        }
    } else {
        gPads[pad].stickY = 0;
    }
    gPads[pad].stickAngle3 = gPads[pad].stickAngle2;
    gPads[pad].stickAngle2 = gPads[pad].stickAngle1;
    gPads[pad].stickAngle1 = gPads[pad].stickAngle;
    for (i = 0; i < 14; i++) {
        gPads[pad].downPrev[i] = gPads[pad].down[i];
        gPads[pad].down[i] = gPads[pad].pressed[i] = 0;
        if (gContPads[pad].button & gPadButtonMasks[i]) {
            if (gPads[pad].ignore[i] == 0) {
                gPads[pad].down[i] = 1;
            }
        } else {
            gPads[pad].ignore[i] = 0;
        }
        if (gPads[pad].down[i] && gPads[pad].downPrev[i] == 0) {
            gPads[pad].pressed[i] = 1;
        }
        if (gPads[pad].downPrev[i] == gPads[pad].down[i]) {
            gPads[pad].stateFrames[i]++;
        } else {
            gPads[pad].prevStateFrames[i] = gPads[pad].stateFrames[i];
            gPads[pad].stateFrames[i] = 0;
        }
        if (gPads[pad].pressed[i]) {
            gPads[pad].sincePressed[i] = 0;
        } else {
            gPads[pad].sincePressed[i]++;
        }
    }
    if (pad == D_80202218 && gPads[pad].stickX == 0 && gPads[pad].stickY == 0) {
        if (gPads[pad].down[PAD_DUP]) {
            gPads[pad].stickY = 0x4F;
        } else if (gPads[pad].down[PAD_DDOWN]) {
            gPads[pad].stickY = -0x4F;
        }
        if (gPads[pad].down[PAD_DLEFT]) {
            gPads[pad].stickX = -0x4F;
        } else if (gPads[pad].down[PAD_DRIGHT]) {
            gPads[pad].stickX = 0x4F;
        }
    }
    gPads[pad].stickMag = sqrtf(gPads[pad].stickX * gPads[pad].stickX + gPads[pad].stickY * gPads[pad].stickY);
    if (gPads[pad].stickMag > 0.0f) {
        gPads[pad].stickAngle = atan2Table(gPads[pad].stickX, gPads[pad].stickY);
        gPads[pad].stickAngle = angleWrap(gPads[pad].stickAngle);
    }
    if (gModeFrames < 10) {
        D_801EC770 = 0;
    }
    if (D_801EC7F0 == 1 && gDemoRecordPort == D_80202218 && gModeFrames >= 10) {
        if (gModeFrames == gPadRecordFrame) {
            return;
        }
        gPadRecordFrame = gModeFrames;
        gDemoButtonMask[1] = gDemoButtonMask[0];
        gDemoButtonMask[0] = 0;
        for (i = 0; i < 14; i++) {
            if (gPads[gDemoRecordPort].down[i] || gPads[pad].pressed[i]) {
                gDemoButtonMask[0] |= 1 << i;
            }
        }
        if (gDemoButtonMask[1] != gDemoButtonMask[0]) {
            if (gDemoRecord != NULL) {
                *gDemoCursor = gModeFrames;
                gDemoCursor++;
                *gDemoCursor = gContPads[pad].button;
                gDemoCursor++;
            }
            D_801EC770 = 0;
        } else {
            D_801EC770++;
        }
    }
}

/* The per-frame controller update for one port. Outside a demo
 * (gameModeHasWorld() == 0) that is padRead. During one, the port is fed
 * from the record instead: the cursor is set to the record's start while the
 * frame counter is below 9; each time the counter reaches the frame of the
 * next pair, that pair's buttons become current and the frame after it is
 * read; a frame of -1 ends the demo 0x14 frames later, and so does a press of
 * button 0, 1 or 3 on the real controller (only with gPad0Present set, outside
 * level 0x27 and with no fade running). Ending it frees the record and calls
 * levelExitRequest. The current buttons are then written over the port's
 * read-back and run through the same button loop as padRead, with the
 * stick held at zero, so the stick comes from buttons 6..9 alone.
 *
 * It is called once a frame at most: the frame it last ran in is kept in
 * gDemoReadFrame and a second call in the same frame returns.
 *
 * WHAT THE ROM DECIDED:
 *  - The three early exits are `return`s: each `j` to the epilogue is the
 *    whole of its arm (0x8013559C, 0x80135604) or is stepped over by a
 *    branch (0x8013561C over 0x80135624).
 *  - $s0 is the index of `unk004 = sqrtf(...)` again (0x801361EC, used at
 *    0x801362C0); see padRead.
 *  - The frame is 0x28 with one local: 0x14($fp) is the rounding of the
 *    locals to 8 bytes, not a second variable (padRead has its `v`
 *    there, and this function is 937 of 937 with `i` alone).
 *  - gDemoEndTimer is decremented with `--` and tested again from memory (lhu,
 *    addiu -1, addu, sh, then lh at 0x80135840). */
void padReadDemo(s32 pad) {
    s32 i;

    if (!gameModeHasWorld()) {
        padRead(pad);
        return;
    }
    if (gModeFrames < 9) {
        if (gDemoRecord != NULL) {
            gDemoCursor = gDemoRecord;
            gDemoNextFrame = *gDemoCursor;
            gDemoCursor++;
        }
        return;
    }
    if (gModeFrames == gDemoReadFrame) {
        return;
    }
    gDemoReadFrame = gModeFrames;
    if (gPad0Present && gGameState[0].level != 0x27 && gGameState[0].unk0C == 0 && gGameState[0].unk5C == 0 &&
        ((gContPads[D_80202218].button & gPadButtonMasks[PAD_A]) || (gContPads[D_80202218].button & gPadButtonMasks[PAD_B]) ||
         (gContPads[D_80202218].button & gPadButtonMasks[PAD_START]))) {
        levelExitRequest(0xF, 1, 0);
        jfree((void **)&gDemoRecord);
        gDemoCursor = NULL;
        D_801EC7F0 = 0;
        gDemoNextFrame = -1;
        gDemoButtons = 0;
    }
    if (gDemoNextFrame == gModeFrames) {
        gDemoButtons = *gDemoCursor;
        gDemoCursor++;
        gDemoNextFrame = *gDemoCursor;
        gDemoCursor++;
        if (gDemoNextFrame == -1) {
            gDemoEndTimer = 0x14;
        }
    }
    if (gDemoEndTimer != 0) {
        gDemoEndTimer--;
        if (gDemoEndTimer == 0) {
            if (gGameState[0].level == 0x27) {
                levelExitRequest(2, 1, 0);
            } else {
                levelExitRequest(0xF, 1, 0);
            }
            jfree((void **)&gDemoRecord);
            gDemoCursor = NULL;
            D_801EC7F0 = 0;
            gDemoButtons = 0;
            return;
        }
    }
    gContPads[pad].button = gDemoButtons;
    gPads[pad].stickX = 0;
    gPads[pad].stickY = 0;
    gPads[pad].stickAngle3 = gPads[pad].stickAngle2;
    gPads[pad].stickAngle2 = gPads[pad].stickAngle1;
    gPads[pad].stickAngle1 = gPads[pad].stickAngle;
    for (i = 0; i < 14; i++) {
        gPads[pad].downPrev[i] = gPads[pad].down[i];
        gPads[pad].down[i] = gPads[pad].pressed[i] = 0;
        if (gContPads[pad].button & gPadButtonMasks[i]) {
            if (gPads[pad].ignore[i] == 0) {
                gPads[pad].down[i] = 1;
            }
        } else {
            gPads[pad].ignore[i] = 0;
        }
        if (gPads[pad].down[i] && gPads[pad].downPrev[i] == 0) {
            gPads[pad].pressed[i] = 1;
        }
        if (gPads[pad].downPrev[i] == gPads[pad].down[i]) {
            gPads[pad].stateFrames[i]++;
        } else {
            gPads[pad].prevStateFrames[i] = gPads[pad].stateFrames[i];
            gPads[pad].stateFrames[i] = 0;
        }
        if (gPads[pad].pressed[i]) {
            gPads[pad].sincePressed[i] = 0;
        } else {
            gPads[pad].sincePressed[i]++;
        }
    }
    if (gPads[pad].stickX == 0 && gPads[pad].stickY == 0) {
        if (gPads[pad].down[PAD_DUP]) {
            gPads[pad].stickY = 0x4F;
        } else if (gPads[pad].down[PAD_DDOWN]) {
            gPads[pad].stickY = -0x4F;
        }
        if (gPads[pad].down[PAD_DLEFT]) {
            gPads[pad].stickX = -0x4F;
        } else if (gPads[pad].down[PAD_DRIGHT]) {
            gPads[pad].stickX = 0x4F;
        }
    }
    gPads[pad].stickMag = sqrtf(gPads[pad].stickX * gPads[pad].stickX + gPads[pad].stickY * gPads[pad].stickY);
    if (gPads[pad].stickMag > 0.0f) {
        gPads[pad].stickAngle = atan2Table(gPads[pad].stickX, gPads[pad].stickY);
        gPads[pad].stickAngle = angleWrap(gPads[pad].stickAngle);
    }
}

/* Enters the look-around view: the player's state goes back to 0 if it was
 * 1, the mode gControlMode becomes 0 and the scene's eye shrinks to a radius of
 * 5 so that it can be flown to the player's head (playerControls does the
 * flying; unkD0->unk24[1] is 1 while it is on its way and 2 once it is there).
 * The eye's yaw is remembered in gLookSavedYaw for the way back.
 * The two radius members are one chained assignment: 0x74 is stored first,
 * 0x70 second, from one load of the constant. */
void lookViewEnter(void) {
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_WALK) {
        playerSetState(PLAYER_STATE_IDLE);
    }
    gControlMode = 0;
    D_8028FB98 = 0;
    D_8028F9C8.unk1A4 = 0;
    D_8028F8E0.unk84.y = D_8028F8E0.unk78.y;
    D_8028F8E0.unkD0->unk24[1] = 1;
    D_801F1A94 = 0.002f;
    D_8028F8E0.unkD8->unk058[0].unk18 = D_8028F8E0.unkD8->unk058[0].unk1C = 5.0f;
    gLookSavedYaw = D_8028F8E0.unk78.y;
}

/* Leaves the look-around view (and is the camera's reset: func_80162D18 in
 * src/code_80162BE0.c calls it): the camera's look-at point is put in front
 * of the scene's eye, gLookAtDistance away scaled by the zoom D_801EEB84 clamped
 * to [0.5, 1], along the eye's pitch and yaw; the mode goes back to 1 and the
 * eye gets its radius of 40 back.
 * The clamp is the MIN(MAX()) pair and everything in it is double: the ROM
 * converts gLookAtDistance once into $f20, holds it there across the three tests
 * and multiplies in each arm (fold distributes the product over the
 * conditional and saves the shared operand; the arm for 1.0 folds to a plain
 * move, 0x801365AC). */
void lookViewExit(void) {
    Vec3f sp10;

    sp10.z = gLookAtDistance * MIN(MAX(0.5, D_801EEB84), 1.0);
    sp10.x = sp10.y = 0.0f;
    vec3RotateAxis(&sp10, &sp10, -D_8028F8E0.unk78.x, 0);
    vec3RotateY(&sp10, &sp10, D_8028F8E0.unk78.y);
    D_8028F9C8.unk004.unk34.x = D_8028F8E0.unk34.x + sp10.x;
    D_8028F9C8.unk004.unk34.y = D_8028F8E0.unk34.y + sp10.y;
    D_8028F9C8.unk004.unk34.z = D_8028F8E0.unk34.z + sp10.z;
    gControlMode = 1;
    D_8028F9C8.unk1A4 = 1;
    D_8028F8E0.unkD0->unk24[1] = 0;
    D_8028F8E0.unkD0->unk28 = 0.05f;
    D_8028F9C8.unk17C = 0.0f;
    D_8028F9C8.unk174 = 1.0f;
    D_801F1A94 = 0.003f;
    D_8028F8E0.unkD8->unk058[0].unk18 = D_8028F8E0.unkD8->unk058[0].unk1C = 40.0f;
}

/* The player's controls for one frame: the pause request, the look-around
 * view, and the stick turned into a heading and a push on whatever the
 * player is driving. gPlayerActor is the player, D_8029F978 the ball,
 * D_8028F8E0 the scene's eye; gPlayerActor.unkD4->unk04 is the player's state
 * and decides nearly everything below.
 *
 *  1. Button 3 pressed with nothing else going on asks for the pause
 *     (func_801793DC, D_801EC7D3).
 *  2. Nothing more while gPlayer.inputLock is set.
 *  3. In the ordinary view (gControlMode 1 or 2), standing on something that
 *     allows it, button 12 enters the look-around view (lookViewEnter).
 *     Once the eye has arrived there (its unkD0->unk24[1] is 2), buttons 13,
 *     12, 0, 1 and 2 ask to leave: D_8028FB98 is set and the presses are
 *     swallowed.
 *  4. The look-around view (gControlMode == 0): the eye's place is the point
 *     (0, 15, -20) turned by its pitch and yaw and added to the player. On
 *     the way in it is flown there; once there the stick turns the target
 *     angles (pitch kept out of the band between 0.6 and 4.962388981), and a
 *     turn that would push the eye into one of its contact planes is taken
 *     back. On the way out the angles go back to gLookExitPitch and the yaw
 *     lookViewEnter remembered, and lookViewExit ends the view when they
 *     are within 0.1. Nothing else happens in this view.
 *  5. The stick (unk004 its length, unk008 its angle) sets the player's
 *     heading unk84.y against the eye's yaw, except in the states listed.
 *  6. The push. States 0x1F, 0x21, 1, 2, 0x1D, 0x23, 0x15, 0x24 and 0x12
 *     push the player along the heading; 3 and 0xE push the ball along the
 *     stick as the eye sees it; 0x14 does the same with other constants and
 *     pushes it the other way unless the save slot's unk11 is set. A push on
 *     something that stands on a plane goes through func_801628F4, and the
 *     change it makes to the velocity is left in gPlayer.unk4A8. Each
 *     ends by capping the speed with actorCapSpeedXZ.
 *
 * WHAT THE ROM DECIDED. The object is -O0, so every statement compiles by
 * itself; the function came out 3209 of 3209 at the first complete build,
 * and what is below is the reading the instruction order gives, not a
 * search. The points where the ROM says something about the source:
 *
 *  - THE FRAME, 0x80: six outgoing argument words (func_801628F4 takes six),
 *    locals from 0x18($fp), $fp and $ra at 0x58, four call-saved FP pairs
 *    above. Every byte of the locals is accounted for:
 *      0x18 sp18   0x1C sp1C   0x20 sp20   0x24 sp24      four floats
 *      0x28 sp28   0x38 sp38   two Vec3f, each on an 8-byte boundary and
 *                              rounded up to 16 (0x34 and 0x44 are that
 *                              rounding, not locals)
 *      0x48 sp48   0x4C sp4C   0x50 sp50   0x54 sp54
 *    Declaration order is slot order.
 *  - sp18's initialiser is a dead store and is the ROM's: `sw $zero,
 *    0x18($fp)` is the function's first instruction (0x80136718) and all
 *    three later uses assign it first.
 *  - `sp20 = angleDiff(...)` at 0x801370CC is also dead: the next
 *    statement but one overwrites sp20 with the pitch, and nothing reads it
 *    between. The call and its store are in the ROM.
 *  - $f20 AND $f22 ARE THE TWO `sp18 * 2.0f`. cc1 turns x * 2.0f into x + x
 *    and saves x; at -O0 a saved expression keeps its register to the end of
 *    the function, so each of the two gets a call-saved register of its own
 *    (0x80138824, 0x80139144) and neither is reused. $f24 and $f26 are
 *    ordinary temporaries: the double factor and the first sinf/cosf term,
 *    each alive across the second call of its statement (0x80138AA0,
 *    0x80138AF4 and three more times). No local is `register`.
 *  - A float met by an unsuffixed constant is computed in double: the 0.1,
 *    0.6, 0.8, 0.32 and 1.25 below, `/ 0.5 * ... * 10.0`, and
 *    `+ 1.570796327` inside the sinf/cosf arguments all show as cvt.d.s and
 *    an 8-byte pool entry. 2.8559933218181817 at 0x801059D0 is
 *    3.141592654 / 1.1 to the last bit, and 4.962388981 is that pi times 1.5
 *    plus 0.25; how the source spelled either is not recoverable (CHOICE: the
 *    quotient for the first, the value for the second).
 *  - The sum `unkD0->unk00 + ball->unkD0->unk00 / 2.0f` (0x801381E0) has the
 *    player's pointer loaded BEFORE the ball's although the ball's term is
 *    the add's first operand in the ROM: expand_binop swaps a commutative
 *    operation's operands when only the second is in a register, so the
 *    order of the pointer loads is the source order and the order of the
 *    operands is not. Written the other way round the ball's pointer is
 *    loaded first (16 instructions differ, measured).
 *  - `unkCC->unk00 >= unk30 + 8.0f` (0x80138434) is spelled that way round
 *    for the same reason: unkCC is loaded first, the sum second, and the
 *    compare is c.le.s sum, unk00. `unk30 + 8.0f <= unkCC->unk00` loads them
 *    in the other order (10 instructions differ, measured).
 *  - A plane is handed to vecXZCopy, func_801628F4 and vec3AccScaled as
 *    its normal, `&p->unk00`; at offset 0 that is the pointer itself, so the
 *    ROM does not show whether the source took the member's address or cast.
 *  - The states are tested one `==` or `!=` at a time, re-reading
 *    unkD4->unk04 each time; there is no jump table and no `switch` (a
 *    switch reads its operand once).
 *  - `if (gPlayer.inputLock != 0) return;` is a return and not a wrapped
 *    body: the ROM has a beqz (0x801367BC) over an unconditional jump to
 *    the epilogue (0x801367C4), where a wrapped body tests once. So is the exit at
 *    0x801384FC, which is followed by the dead jump over its else part
 *    (0x80138504), and the one inside the loop at 0x80137458.
 *  - CHOICE, where the ROM cannot say: the mode test at 0x801376D4 is
 *    written as a return, and the three states at the end as if / else if /
 *    else. A body wrapped in the first, or a `return` closing each arm of
 *    the second, puts the same jumps to the epilogue at the same addresses
 *    (0x801376FC; 0x80138A08, 0x8013939C, 0x80139874).
 *
 * Every vector here is a global's member or a local, so no access forms an
 * address in a register; the lengths and the one XZ scale are written with
 * the macros actorCapSpeedXZ requires, as a CHOICE (see the note at
 * VEC_LEN_XZ). */
void playerControls(void) {
    f32 sp18 = 0.0f;
    f32 sp1C;
    f32 sp20;
    f32 sp24;
    Vec3f sp28;
    Vec3f sp38;
    Plane *sp48;
    s32 sp4C;
    s32 sp50;
    f32 sp54;

    if (gPads[D_80202218].pressed[PAD_START] && D_801EC7D3 == 0 && gGameState[0].unk0C == 0 && D_801E7470 == 0 && gPauseBlocked == 0) {
        func_801793DC(0xB3, 0x78, 0x80, 0x80);
        D_801EC7D3 = 1;
    }
    if (gPlayer.inputLock != 0) {
        return;
    }
    if (gPlayerActor.unkD4->unk04 != 0x28 && (gPlayer.unk4E4 == NULL || gPlayer.unk4E4->unk00.y > 0.0f) &&
        gGameState[0].level != 0x28 &&
        (gPlayerActor.unkD8->unk188 || gPlayerActor.unkD4->unk04 == PLAYER_STATE_EDGE_HANG || gPlayerActor.unkD4->unk04 == PLAYER_STATE_LEDGE_GRAB ||
         (D_8029F978.unk2C == &gPlayerActor &&
          (D_8029F978.unkD8->unk188 || ((D_8029F978.unk28 & 0x200000) && D_8029F978.unkD4->unk09)))) &&
        (gControlMode == 1 || gControlMode == 2)) {
        if (gPads[D_80202218].pressed[PAD_CUP]) {
            lookViewEnter();
        }
    } else if (D_8028F8E0.unkD0->unk24[1] == 2) {
        if (gPads[D_80202218].pressed[PAD_CDOWN] || gPads[D_80202218].pressed[PAD_CUP] || gPads[D_80202218].pressed[PAD_A] ||
            gPads[D_80202218].pressed[PAD_B] || gPads[D_80202218].pressed[PAD_Z]) {
            D_8028FB98 = 1;
            D_8028F8E0.unkD0->unk28 = 0.5f;
            if (gPads[D_80202218].pressed[PAD_CDOWN]) {
                gPads[D_80202218].ignore[PAD_CDOWN] = 1;
                gPads[D_80202218].down[PAD_CDOWN] = 0;
                gPads[D_80202218].pressed[PAD_CDOWN] = 0;
                gPads[D_80202218].sincePressed[PAD_CDOWN] = 999999;
            }
            if (gPads[D_80202218].pressed[PAD_A]) {
                gPads[D_80202218].ignore[PAD_A] = 1;
                gPads[D_80202218].down[PAD_A] = 0;
                gPads[D_80202218].pressed[PAD_A] = 0;
                gPads[D_80202218].sincePressed[PAD_A] = 999999;
            }
            if (gPads[D_80202218].pressed[PAD_B]) {
                gPads[D_80202218].ignore[PAD_B] = 1;
                gPads[D_80202218].down[PAD_B] = 0;
                gPads[D_80202218].pressed[PAD_B] = 0;
                gPads[D_80202218].sincePressed[PAD_B] = 999999;
            }
            if (gPads[D_80202218].pressed[PAD_Z]) {
                gPads[D_80202218].ignore[PAD_Z] = 1;
                gPads[D_80202218].down[PAD_Z] = 0;
                gPads[D_80202218].pressed[PAD_Z] = 0;
                gPads[D_80202218].sincePressed[PAD_Z] = 999999;
            }
        }
    }
    if (gControlMode == 0) {
        gPlayer.unk4A8.x = gPlayer.unk4A8.y = gPlayer.unk4A8.z = 0.0f;
        sp38.z = -20.0f;
        sp38.x = 0.0f;
        sp38.y = 15.0f;
        vec3RotateAxis(&sp28, &sp38, -D_8028F8E0.unk78.x, 0);
        vec3RotateY(&sp38, &sp28, D_8028F8E0.unk78.y);
        sp38.x += gPlayerActor.unk34.x;
        sp38.y += gPlayerActor.unk34.y;
        sp38.z += gPlayerActor.unk34.z;
        sp28.x = sp38.x - D_8028F8E0.unk34.x;
        sp28.y = sp38.y - D_8028F8E0.unk34.y;
        sp28.z = sp38.z - D_8028F8E0.unk34.z;
        sp24 = VEC_LEN(&sp28);
        if (D_8028F8E0.unkD0->unk24[1] == 2) {
            if (D_8028FB98 != 0) {
                D_8028F8E0.unk84.x = gLookExitPitch;
                D_8028F8E0.unk84.y = gLookSavedYaw;
                if (ABS(D_8028F8E0.unk78.x - D_8028F8E0.unk84.x) < 0.1 && ABS(D_8028F8E0.unk78.y - D_8028F8E0.unk84.y) < 0.1) {
                    lookViewExit();
                    D_8028FB98 = 0;
                }
            } else {
                sp20 = angleDiff(D_8028F8E0.unk84.y, gPlayerActor.unk78.y);
                D_8028F8E0.unk84.y -= gPads[D_80202218].stickX / 800.0f;
                sp20 = D_8028F8E0.unk84.x;
                D_8028F8E0.unk84.x = angleWrap(D_8028F8E0.unk84.x - gPads[D_80202218].stickY / 800.0f);
                if (D_8028F8E0.unk84.x > 0.6 && D_8028F8E0.unk84.x < 4.962388981) {
                    if (sp20 <= 3.141592654 / 1.1) {
                        D_8028F8E0.unk84.x = 0.6f;
                    } else {
                        D_8028F8E0.unk84.x = 4.962388981f;
                    }
                }
                if (D_8028FB98 == 0) {
                    sp38.z = -20.0f;
                    sp38.x = 0.0f;
                    sp38.y = 15.0f;
                    vec3RotateAxis(&sp28, &sp38, -D_8028F8E0.unk84.x, 0);
                    vec3RotateY(&sp38, &sp28, D_8028F8E0.unk84.y);
                    sp38.x += gPlayerActor.unk34.x;
                    sp38.y += gPlayerActor.unk34.y;
                    sp38.z += gPlayerActor.unk34.z;
                    sp28.x = sp38.x - D_8028F8E0.unk34.x;
                    sp28.y = sp38.y - D_8028F8E0.unk34.y;
                    sp28.z = sp38.z - D_8028F8E0.unk34.z;
                    sp24 = VEC_LEN(&sp28);
                    for (sp50 = 0; sp50 < 4; sp50++) {
                        if (D_8028F8E0.unkD8->unk000[sp50] != NULL) {
                            if (sp28.x * D_8028F8E0.unkD8->unk000[sp50]->unk00.x + sp28.y * D_8028F8E0.unkD8->unk000[sp50]->unk00.y +
                                sp28.z * D_8028F8E0.unkD8->unk000[sp50]->unk00.z < -0.1) {
                                D_8028F8E0.unk84.x = D_8028F8E0.unk78.x;
                                D_8028F8E0.unk84.y = D_8028F8E0.unk78.y;
                                return;
                            }
                        }
                    }
                }
            }
        } else {
            if (sp24 > 20.0f) {
                D_8028F8E0.unk84.y = gPlayerActor.unk78.y;
                D_8028F8E0.unk84.x = 6.07f;
                D_8028F8E0.unkD0->unk28 = MIN(20.0f / sp24, 0.2);
            } else {
                D_8028F8E0.unkD0->unk28 = 0.1f;
                D_8028F8E0.unkD0->unk24[1] = 2;
            }
        }
        sp38.z = -20.0f;
        sp38.x = 0.0f;
        sp38.y = 15.0f;
        vec3RotateAxis(&sp28, &sp38, -D_8028F8E0.unk78.x, 0);
        vec3RotateY(&sp38, &sp28, D_8028F8E0.unk78.y);
        sp38.x += gPlayerActor.unk34.x;
        sp38.y += gPlayerActor.unk34.y;
        sp38.z += gPlayerActor.unk34.z;
        sp28.x = sp38.x - D_8028F8E0.unk34.x;
        sp28.y = sp38.y - D_8028F8E0.unk34.y;
        sp28.z = sp38.z - D_8028F8E0.unk34.z;
        sp24 = VEC_LEN(&sp28);
        if (sp24 > gLookEyeStep) {
            vec3AccScaled(&D_8028F8E0.unk34, &sp28, gLookEyeStep / sp24);
        } else {
            D_8028F8E0.unk34 = sp38;
        }
    }
    if (gControlMode != 1 && gControlMode != 2) {
        return;
    }
    if (gPads[D_80202218].stickMag >= 5.0f) {
        if (gPlayer.unk4E4 != NULL && gPlayer.unk4E4->unk00.y == -1.0f) {
            gPads[D_80202218].stickX = -gPads[D_80202218].stickX;
            gPads[D_80202218].stickAngle = atan2Table(gPads[D_80202218].stickX, gPads[D_80202218].stickY);
            gPads[D_80202218].stickAngle = angleWrap(gPads[D_80202218].stickAngle);
        }
        if (D_801EC78C == 1 && (gPlayerActor.unkD4->unk04 == 5 || gPlayerActor.unkD4->unk04 == 0xB)) {
            gPlayerActor.unk84.y = angleWrap(gPads[D_80202218].stickX / D_801EC780 + gPlayerActor.unk84.y);
        } else if (((gPlayerActor.unkD4->unk04 != 0xB && gPlayerActor.unkD4->unk04 != 5) ||
                    (gPads[D_80202218].stickMag2 > D_801EC79C && gPads[D_80202218].stickMag > D_801EC79C)) &&
                   gPlayerActor.unkD4->unk04 != 0x29 && gPlayerActor.unkD4->unk04 != PLAYER_STATE_HURT &&
                   (gPlayerActor.unkD4->unk04 != 0x26 || gPlayerActor.unkD8->unk188) && gPlayerActor.unkD4->unk04 != PLAYER_STATE_CROUCH &&
                   gPlayerActor.unkD4->unk04 != PLAYER_STATE_EDGE_HANG && gPlayerActor.unkD4->unk04 != PLAYER_STATE_LEDGE_GRAB && gPlayerActor.unkD4->unk04 != PLAYER_STATE_SKID &&
                   gPlayerActor.unkD4->unk04 != PLAYER_STATE_SLIDE && gPlayerActor.unkD4->unk04 != 0x2C &&
                   (gPlayerActor.unkD4->unk04 != PLAYER_STATE_CAST || gPlayerStats[PSTAT_CAST] != 0xF)) {
            gPlayerActor.unk84.y = angleWrap(-gPads[D_80202218].stickAngle + D_8028F8E0.unk78.y);
        }
        if (gPlayerActor.unkD4->unk04 == 5 || gPlayerActor.unkD4->unk04 == 0xB) {
            gPlayerActor.unkD0->unk28 = gPads[D_80202218].stickMag / 80.0f * 0.6;
        }
        gPlayerActor.unk70 = D_8028FBCC;
    } else {
        if (gPlayerActor.unkD4->unk04 == 0xB || gPlayerActor.unkD4->unk04 == 5) {
            gPlayerActor.unk84.y = gPlayerActor.unk78.y;
        }
    }
    if (gPlayerActor.unkD4->unk04 == 0x1F || gPlayerActor.unkD4->unk04 == 0x21 || gPlayerActor.unkD4->unk04 == PLAYER_STATE_WALK ||
        gPlayerActor.unkD4->unk04 == PLAYER_STATE_AIR || gPlayerActor.unkD4->unk04 == PLAYER_STATE_PUSH || gPlayerActor.unkD4->unk04 == PLAYER_STATE_SLIDE ||
        gPlayerActor.unkD4->unk04 == PLAYER_STATE_CRAWL || gPlayerActor.unkD4->unk04 == PLAYER_STATE_RIDE || gPlayerActor.unkD4->unk04 == PLAYER_STATE_POUND) {
        sp28.x = 0.0f;
        sp28.y = 0.0f;
        sp28.z = gPlayerActor.unkD0->unk04 * 10.0f / gPlayerActor.unkD0->unk00 * gPads[D_80202218].stickMag / 180.0f;
        sp18 = angleWrap(D_8028F8E0.unk78.y - gPads[D_80202218].stickAngle);
        vec3RotateY(&sp28, &sp28, sp18);
        if (gPlayerActor.unkD4->unk04 == 0x1F) {
            sp28.x *= 0.8;
            sp28.z *= 0.8;
        } else if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_POUND) {
            sp28.x *= D_801EC798;
            sp28.z *= D_801EC798;
        } else if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_SLIDE) {
            if ((gPlayer.unk530 != 0 || gPlayer.unk570 != 0) && gPlayerActor.unkD8->unk000[0] != NULL) {
                vecXZCopy(&sp38, &gPlayerActor.unkD8->unk000[0]->unk00);
            } else {
                vecXZCopy(&sp38, &gPlayerActor.unk58);
            }
            vecXZNormalize(&sp38);
            sp24 = sp28.x * sp38.x + sp28.z * sp38.z;
            if (sp24 > 0.0f) {
                sp28.x *= D_801EC778;
                sp28.z *= D_801EC778;
                sp38.x *= D_801EC778;
                sp38.z *= D_801EC778;
            } else {
                sp28.x *= 1.0f - (1.0f - D_801EC778) / 2.0f;
                sp28.z *= 1.0f - (1.0f - D_801EC778) / 2.0f;
                sp38.x *= 1.0f - (1.0f - D_801EC778) / 2.0f;
                sp38.z *= 1.0f - (1.0f - D_801EC778) / 2.0f;
            }
            sp38.x *= sp24;
            sp38.z *= sp24;
            vecXZSubFrom(&sp28, &sp38);
        }
        if (gPlayerActor.unkD4->unk04 == 0x21) {
            sp28.x *= gPlayer.unk50C / D_801ED680;
            sp28.z *= gPlayer.unk50C / D_801ED680;
            if (D_8029F978.unk2C == &gPlayerActor) {
                sp28.x *= gPlayerActor.unkD0->unk00 / (gPlayerActor.unkD0->unk00 + D_8029F978.unkD0->unk00 / 2.0f);
                sp28.z *= gPlayerActor.unkD0->unk00 / (gPlayerActor.unkD0->unk00 + D_8029F978.unkD0->unk00 / 2.0f);
            }
        }
        if (gPlayerActor.unkD8->unk000[0] != NULL) {
            if (D_801ED74C[gPlayerActor.unkD8->unk000[0]->unk74].unk00 > 1.0f) {
                sp28.x /= D_801ED74C[gPlayerActor.unkD8->unk000[0]->unk74].unk00 / 2.0f;
                sp28.z /= D_801ED74C[gPlayerActor.unkD8->unk000[0]->unk74].unk00 / 2.0f;
                sp1C = gPlayerActor.unkD0->unk0C * D_801ED74C[gPlayerActor.unkD8->unk000[0]->unk74].unk00 / 3.0f;
            } else {
                sp1C = gPlayerActor.unkD0->unk0C * D_801ED74C[gPlayerActor.unkD8->unk000[0]->unk74].unk00;
            }
        } else {
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_RIDE) {
                if (gPlayer.ridden->unkD8->unk188 == 0) {
                    if (gPlayer.ridden->unkCC->unk00 == -1.0f ||
                        gPlayer.ridden->unkCC->unk00 >= gPlayer.ridden->unk30 + 8.0f) {
                        sp28.x *= D_801EC77C;
                        sp28.y *= D_801EC77C;
                        sp28.z *= D_801EC77C;
                        func_8016049C(gPlayer.ridden, VEC_LEN_XZ(&sp28), gPlayer.ridden->unkD0->unk0C);
                    }
                }
                return;
            } else {
                sp1C = gPlayerActor.unkD0->unk0C;
            }
        }
        sp20 = VEC_LEN_XZ(&gPlayerActor.unk58);
        if (gPlayer.unk4E4 != NULL) {
            sp48 = gPlayer.unk4E4;
        } else {
            if (gPlayerActor.unkD8->unk000[0] != NULL) {
                func_801B33A0(&gPlayerActor, &sp48, &sp4C);
                if (sp48 != NULL && sp48->unk00.y <= D_801EF474) {
                    sp48 = NULL;
                }
            } else {
                sp48 = NULL;
            }
        }
        if (sp48 != NULL) {
            sp18 = VEC_LEN_XZ(&sp28);
            if (sp18 != 0.0f) {
                sp38 = gPlayerActor.unk58;
                if (gPlayerActor.unk28 & 0x8000) {
                    func_801628F4(&gPlayerActor, &sp48->unk00, sp18, gPlayerActor.unkD0->unk0C, gPlayerActor.unk84.y, 1);
                } else {
                    if (D_801ED74C[sp48->unk74].unk10 == 1.0f) {
                        func_801628F4(&gPlayerActor, &sp48->unk00,
                                      ((sp28.x * sp48->unk00.x + sp28.z * sp48->unk00.z) / (sp18 * 3.0f) + 1.0f) * sp18,
                                      gPlayerActor.unkD0->unk0C,
                                      angleWrap(-gPads[D_80202218].stickAngle + D_8028F8E0.unk78.y), 0);
                    } else {
                        func_801628F4(&gPlayerActor, &sp48->unk00,
                                      ((sp28.x * sp48->unk00.x + sp28.z * sp48->unk00.z) / (sp18 * 2.0f) + 1.0f) * sp18,
                                      gPlayerActor.unkD0->unk0C,
                                      angleWrap(-gPads[D_80202218].stickAngle + D_8028F8E0.unk78.y), 0);
                        vec3AccScaled(&gPlayerActor.unk58, &sp48->unk00, -D_801ED680);
                    }
                }
                gPlayer.unk4A8.x = gPlayerActor.unk58.x - sp38.x;
                gPlayer.unk4A8.y = gPlayerActor.unk58.y - sp38.y;
                gPlayer.unk4A8.z = gPlayerActor.unk58.z - sp38.z;
            } else {
                gPlayer.unk4A8.x = gPlayer.unk4A8.y = gPlayer.unk4A8.z = 0.0f;
            }
        } else {
            gPlayerActor.unk58.x += sp28.x;
            gPlayerActor.unk58.y += sp28.y;
            gPlayerActor.unk58.z += sp28.z;
            gPlayer.unk4A8 = sp28;
        }
        if (VEC_LEN_XZ(&sp28) != 0.0f) {
            gPlayerActor.unk70 = D_8028FBCC;
        }
        if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_SLIDE && sp20 != 0.0f) {
            actorCapSpeedXZ(&gPlayerActor, sp1C, sp20);
        }
    } else if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL || gPlayerActor.unkD4->unk04 == 0xE) {
        sp28.y = 0.0f;
        sp28.x = gPlayerActor.unkD0->unk04 / 0.5 * D_8029F978.unkD0->unk04 * 10.0 / D_8029F978.unkD0->unk00 *
                 (sinf(D_8028F8E0.unk78.y) * gPads[D_80202218].stickY / 120.0f - sinf(D_8028F8E0.unk78.y + 1.570796327) * gPads[D_80202218].stickX / 120.0f);
        sp28.z = gPlayerActor.unkD0->unk04 / 0.5 * D_8029F978.unkD0->unk04 * 10.0 / D_8029F978.unkD0->unk00 *
                 (cosf(D_8028F8E0.unk78.y) * gPads[D_80202218].stickY / 120.0f - cosf(D_8028F8E0.unk78.y + 1.570796327) * gPads[D_80202218].stickX / 120.0f);
        sp28.x *= 0.32;
        sp28.z *= 0.32;
        sp20 = VEC_LEN_XZ(&D_8029F978.unk58);
        if (sp20 <= 2.0f) {
            sp28.x *= 1.25;
            sp28.z *= 1.25;
        }
        if (D_8029F978.unkD8->unk000[0] != NULL) {
            if (D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00 > 1.0f) {
                sp28.x /= D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00 / 2.0f;
                sp28.z /= D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00 / 2.0f;
                sp1C = D_8029F978.unkD0->unk0C * D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00 / 3.0f;
            } else {
                sp1C = D_8029F978.unkD0->unk0C * D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00;
            }
        } else {
            sp1C = D_8029F978.unkD0->unk0C;
        }
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL && D_8029F978.unkD8->unk000[0] != NULL) {
            sp18 = VEC_LEN_XZ(&sp28);
            if (sp18 != 0.0f) {
                func_801B33A0(&D_8029F978, &sp48, &sp4C);
                if (sp48 != NULL && (sp48->unk00.y > 0.3 || D_801ED74C[sp48->unk74].unk10 < 1.0f)) {
                    D_8029F978.unk84.y = gPlayerActor.unk84.y;
                    sp38 = D_8029F978.unk58;
                    if (D_801ED74C[sp48->unk74].unk10 == 1.0f) {
                        func_801628F4(&D_8029F978, &sp48->unk00,
                                      ((sp28.x * sp48->unk00.x + sp28.z * sp48->unk00.z) / (sp18 * 3.0f) + 1.0f) * sp18,
                                      D_8029F978.unkD0->unk0C * 10.0f, gPlayerActor.unk84.y, 0);
                    } else {
                        func_801628F4(&D_8029F978, &sp48->unk00,
                                      ((sp28.x * sp48->unk00.x + sp28.z * sp48->unk00.z) / (sp18 * 2.0f) + 1.0f) * sp18,
                                      D_8029F978.unkD0->unk0C * 10.0f, gPlayerActor.unk84.y, 0);
                        vec3AccScaled(&D_8029F978.unk58, &sp48->unk00, -D_801ED680);
                    }
                    gPlayer.unk4A8.x = D_8029F978.unk58.x - sp38.x;
                    gPlayer.unk4A8.y = D_8029F978.unk58.y - sp38.y;
                    gPlayer.unk4A8.z = D_8029F978.unk58.z - sp38.z;
                } else {
                    D_8029F978.unk58.x += sp28.x;
                    D_8029F978.unk58.y += sp28.y;
                    D_8029F978.unk58.z += sp28.z;
                    gPlayer.unk4A8 = sp28;
                }
            } else {
                gPlayer.unk4A8.x = gPlayer.unk4A8.y = gPlayer.unk4A8.z = 0.0f;
            }
        } else {
            D_8029F978.unk58.x += sp28.x;
            D_8029F978.unk58.y += sp28.y;
            D_8029F978.unk58.z += sp28.z;
            gPlayer.unk4A8 = sp28;
        }
        if (VEC_LEN_XZ(&sp28) != 0.0f) {
            gPlayerActor.unk70 = D_8028FBCC;
        }
        if (sp20 != 0.0f) {
            actorCapSpeedXZ(&D_8029F978, sp1C, sp20);
        }
    } else if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_ON_BALL) {
        sp28.y = 0.0f;
        sp28.x = gPlayerActor.unkD0->unk04 / 0.5 * D_8029F978.unkD0->unk04 * 10.0 / D_8029F978.unkD0->unk00 *
                 (sinf(D_8028F8E0.unk78.y) * gPads[D_80202218].stickY / 180.0f - sinf(D_8028F8E0.unk78.y + 1.570796327) * gPads[D_80202218].stickX / 180.0f);
        sp28.z = gPlayerActor.unkD0->unk04 / 0.5 * D_8029F978.unkD0->unk04 * 10.0 / D_8029F978.unkD0->unk00 *
                 (cosf(D_8028F8E0.unk78.y) * gPads[D_80202218].stickY / 180.0f - cosf(D_8028F8E0.unk78.y + 1.570796327) * gPads[D_80202218].stickX / 180.0f);
        sp28.x *= 0.32;
        sp28.z *= 0.32;
        vec3Negate(&sp28);
        sp20 = VEC_LEN_XZ(&D_8029F978.unk58);
        if (gSaveSlots[gSaveSlotIndex].unk11 == 0) {
            D_8029F978.unk58.x -= sp28.x;
            D_8029F978.unk58.y -= sp28.y;
            D_8029F978.unk58.z -= sp28.z;
        } else {
            D_8029F978.unk58.x += sp28.x;
            D_8029F978.unk58.y += sp28.y;
            D_8029F978.unk58.z += sp28.z;
        }
        if (sp20 != 0.0f) {
            actorCapSpeedXZ(&D_8029F978, D_8029F978.unkD0->unk08, sp20);
        }
        if (sp20 <= D_8029F978.unkD0->unk0C) {
            sp54 = VEC_LEN_XZ(&D_8029F978.unk58);
            if (sp54 > D_8029F978.unkD0->unk0C) {
                VEC_SCALE_XZ(&D_8029F978.unk58, D_8029F978.unkD0->unk0C / sp54);
            }
        }
    } else {
        if (!(gPlayerActor.unk28 & 0x1000000)) {
            actorCapSpeedXZ(&gPlayerActor, gPlayerActor.unkD0->unk0C, 10000.0f);
            gPlayer.unk4A8.x = gPlayer.unk4A8.y = gPlayer.unk4A8.z = 0.0f;
        }
    }
}

/* Whether any of three of the port's buttons is down (padABStartPressed: was
 * pressed this frame). The explicit `else` is the ROM's: the `return 1` is
 * followed by a second jump to the epilogue (0x801399C4), the one an if/else
 * emits to step over its else part.
 * The parameter is a u8: it is copied to a byte slot of the function's own,
 * 0x0($fp), and read back with lbu. */
s32 padABStartHeld(u8 pad) {
    if (gPads[pad].down[PAD_A] || gPads[pad].down[PAD_B] || gPads[pad].down[PAD_START]) {
        return 1;
    } else {
        return 0;
    }
}

s32 padABStartPressed(u8 pad) {
    if (gPads[pad].pressed[PAD_A] || gPads[pad].pressed[PAD_B] || gPads[pad].pressed[PAD_START]) {
        return 1;
    } else {
        return 0;
    }
}

/* Caps an actor's horizontal speed: above arg1 the x and z velocity are
 * scaled back to arg1 if arg2 <= arg1, and eased by 0.9 a call otherwise
 * (in double: the constant has no suffix).
 * The velocity is reached through its address at every access, which is
 * what requires the two macros; see the note at VEC_LEN_XZ. */
void actorCapSpeedXZ(Actor *a, f32 arg1, f32 arg2) {
    f32 len;

    len = VEC_LEN_XZ(&a->unk58);
    if (len > arg1) {
        if (arg2 <= arg1) {
            VEC_SCALE_XZ(&a->unk58, arg1 / len);
        } else {
            VEC_SCALE_XZ(&a->unk58, 0.9);
        }
    }
}
