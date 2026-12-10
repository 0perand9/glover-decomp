#ifndef INPUT_H
#define INPUT_H

/*
 * src/game/input.c (player): padInit/padRead/padReadDemo, playerControls,
 * the demo record/playback
 */

#include "types.h"
#include "PR/os_cont.h"
#include "PR/os_message.h"

/* ---- controller state ---------------------------------------------------- */

/* From input.c, the file that fills the record in every frame;
 * "this object" below is that file. notes/code_80133E60_NOTES.md, "Pad:
 * the evidence table", has every member with offset, width and instruction
 * address, and which other files' scalars are elements of these arrays. */
/* One controller's state, 0x190 bytes: the stride is the ROM's own index
 * expansion, ((i * 3) << 3 + i) << 4. Four other files have a private view of
 * this record (src/game/player.c the fullest). The offsets agree with
 * theirs; the SPELLING does not, because this object, which fills the record
 * in, shows what they could not: the per-button members are arrays of
 * fourteen, one element per entry of the mask table gPadButtonMasks.
 *
 * Each array is shown by a site that forms its base in a register and adds a
 * variable index (padRead; padReadDemo has the same loop):
 *   unk01A  u8   la D_801FAAAA at 0x801342E4, + i at 0x801342F4
 *   unk028  u8   la D_801FAAB8 at 0x801342B4, + i at 0x801342C4
 *   unk036  u8   la D_801FAAC6 at 0x8013434C, + i at 0x8013435C
 *   unk060  u8   la D_801FAAF0 at 0x801344A8, + i at 0x801344B8
 *   unk070  s32  la D_801FAB00 at 0x80134C64, + (i << 2) at 0x80134C70
 *   unk0A8  s32  la D_801FAB38 at 0x80134D24, + (i << 2) at 0x80134D30
 *   unk0E0  s32  la D_801FAB70 at 0x80134E14, + (i << 2) at 0x80134E20; also
 *                padInit, 0x80133F6C
 * The loop bound is 14 everywhere (slti 0xE), and fourteen elements is the
 * distance from each array to the next: 0x1A, 0x28, 0x36; 0x60 to 0x6E; 0x70,
 * 0xA8, 0xE0, 0x118. Nothing in this object touches 0x44..0x5F.
 *
 * So src/game/player.c's unk036/unk037/unk038/unk039/unk03A/unk03B are
 * unk036[0..5], its unk01A/unk01B/unk01C are unk01A[0..2], unk01F is
 * unk01A[5], unk029 is unk028[1], unk060/unk061 are unk060[0..1], unk069 is
 * unk060[9] and its `s32 unk0E8` is unk0E0[2]; src/game/game.c's
 * unk34..unk37 off D_801FAA92 are unk036[0..3]. A constant index assembles
 * to the same symbol+offset as a member of its own, so no other file's code
 * can tell. Its `f32 unk004` is the same member here. stickX/stickY are
 * src/game/levplat.c's names. *
 * Readers elsewhere: camSwing (camera.c) swings the eye with
 * unk01A[10] and unk01A[11] and sets unk060[10]/[11] to hold them off, and
 * scales the port index by 400 at 0x801649D8; camUpdate reads unk004
 * (lwc1 at 0x80163FF4). screen.c indexes unk01A[] and unk0E0[]
 * together and its comment took them for a per-player progress record (a
 * "found" flag per pickup type and the level it first appears on). That
 * reading and this one cannot both be right; the layout is the same and the
 * file that fills the record in says buttons. */
struct Pad {
    /* 0x000 */ s16 stickX;       /* sh 0x80134218; lh 0x801370F8; lhu, negu, sh 0x801377C4 */
    /* 0x002 */ s16 stickY;       /* sh 0x80134240; lh 0x80137158 */
    /* 0x004 */ f32 stickMag;       /* the stick's length. swc1 0x801351E0; lwc1 0x8013772C */
    /* 0x008 */ f32 stickAngle;       /* its angle. swc1 0x801352B4, 0x80137878 */
    /* 0x00C */ f32 stickAngle1;       /* the three angles before it, newest first: */
    /* 0x010 */ f32 stickAngle2;       /* lwc1/swc1 0x80134884..0x80134930 */
    /* 0x014 */ f32 stickAngle3;
    /* 0x018 */ u8  pad018[2];
    /* 0x01A */ u8  down[14];   /* button is down */
    /* 0x028 */ u8  downPrev[14];   /* was down the frame before */
    /* 0x036 */ u8  pressed[14];   /* went down this frame */
    /* 0x044 */ u8  pad044[0x1C];
    /* 0x060 */ u8  ignore[14];   /* ignore it until it is let go */
    /* 0x06E */ u8  pad06E[2];
    /* 0x070 */ s32 stateFrames[14];   /* frames in its present state */
    /* 0x0A8 */ s32 prevStateFrames[14];   /* how long the state before lasted */
    /* 0x0E0 */ s32 sincePressed[14];   /* frames since it last went down */
    /* 0x118 */ s32 present;       /* a controller is plugged in. sw 0x80134008 */
    /* 0x11C */ u8  pad11C[0x6C];
    /* 0x188 */ f32 stickMag1;       /* stickMag a frame ago. lwc1 0x801340D4; swc1 0x80134130 */
    /* 0x18C */ f32 stickMag2;       /* and two frames ago. swc1 0x801340E0; lwc1 0x801379F0 */
}; /* 0x190 */

/* The index of a button in Pad's per-button arrays: the order of the masks in
 * gPadButtonMasks (CONT_A, CONT_B, Z, START, L, R, the d-pad left, right, up,
 * down, the C buttons left, right, up, down). */
#define PAD_A        0
#define PAD_B        1
#define PAD_Z        2
#define PAD_START    3
#define PAD_L        4
#define PAD_R        5
#define PAD_DLEFT    6
#define PAD_DRIGHT   7
#define PAD_DUP      8
#define PAD_DDOWN    9
#define PAD_CLEFT    10
#define PAD_CRIGHT   11
#define PAD_CUP      12
#define PAD_CDOWN    13
#define PAD_BUTTONS  14

/* The SDK's button masks (os_cont.h), for OSContPad.button. */
#define A_BUTTON     0x8000
#define B_BUTTON     0x4000
#define Z_TRIG       0x2000
#define START_BUTTON 0x1000
#define U_JPAD       0x0800
#define D_JPAD       0x0400
#define L_JPAD       0x0200
#define R_JPAD       0x0100
#define L_TRIG       0x0020
#define R_TRIG       0x0010
#define U_CBUTTONS   0x0008
#define D_CBUTTONS   0x0004
#define L_CBUTTONS   0x0002
#define R_CBUTTONS   0x0001

/* gControlMode: the view the controls work in. lookViewEnter sets LOOK and
 * lookViewExit puts NORMAL back; playerControls moves the player only in
 * NORMAL and BALL_CAM (2, the ball camera: player.c's reading). */
#define CONTROL_MODE_LOOK     0
#define CONTROL_MODE_NORMAL   1
#define CONTROL_MODE_BALL_CAM 2

s32 padInit(void);
void padRead(s32 pad);
void padReadDemo(s32 pad);
void lookViewExit(void);
void playerControls(void);
s32 padABStartHeld(u8 pad);
s32 padABStartPressed(u8 pad);

extern s32 gControlMode;
extern u8 gPauseBlocked;
extern u8 gPad0Present;
extern s16 *gDemoRecord;
extern f32 D_801EEB84;

/* THE .bss OF src/game/input.c, WHOLE AND IN ORDER (the rule at the top of
 * this file): fourteen lines, gPadRecordFrame to gContPads. Do not remove one,
 * reorder them, or declare one of them earlier in any header; the file's own
 * definitions carry the evidence for each type. */
extern s32 gPadRecordFrame;

extern u16 gDemoButtons;
extern s32 gDemoReadFrame;
extern OSMesgQueue gContMesgQ;
extern OSContStatus gContStatus[4];
extern s32 D_801FAA18;
extern f32 gLookSavedYaw;
extern OSMesg gSiMesgBuf[8];
extern u8 D_801FAA40[0x50];
extern Pad gPads[5];
extern s16 *gDemoCursor;
extern OSMesg gContMesgBuf[1];
extern OSMesgQueue gSiMesgQ;
extern OSContPad gContPads[4];

#endif /* INPUT_H */
