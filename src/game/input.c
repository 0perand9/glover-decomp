/*
 * input.c: the controllers, and what the player does with them.
 *
 * padInit starts the controllers; padReadDemo is the per-frame update of one
 * port: padRead (the read-back turned into the game's Pad: stick, dead zone,
 * button edges and timers, and the demo recorder) or, during a demo, the
 * playback of the recorded button stream. playerControls is the player's
 * controls for a frame, with the look-around view (lookViewEnter,
 * lookViewExit) and the speed cap actorCapSpeedXZ.
 *
 * Records: Pad (gPads, input.h), one per port plus a fifth for debug.c.
 * Entry points: padInit, padReadDemo, padRead, playerControls, lookViewExit,
 * padABStartHeld, padABStartPressed.
 * The object, its data layout and the measurements: notes/matching/input.md.
 */
#include "common.h"
#include "types.h"
#include "PR/os_cont.h"
#include "PR/os_message.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collect.h"
#include "collide.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "records.h"
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "worldobj.h"

#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* A surface an actor touches: the plane's normal, its constant and a
 * material byte that indexes gSurfTypes. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;    /* lwc1 0x0 / 0x4 / 0x8 at 0x801373B8.. */
    /* 0x0C */ f32   d;
    /* 0x10 */ u8    pad10[0x64];
    /* 0x74 */ u8    surf;    /* lbu 0x74($v1) at 0x80138280 */
} Plane;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
/* As collide.c, platform.c and water.c have it. */
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

#define STICK_MAX       0x4F /* a stick axis is clamped to +-STICK_MAX */
#define STICK_DEAD_ZONE 5

/* .data, in the ROM's order (notes/matching/input.md).
 * The view mode: 0 is the look-around view, 1 and 2 the ordinary ones. */
s32 gControlMode = CONTROL_MODE_NORMAL;
/* The port whose buttons are recorded. Nothing writes it. */
static s32 sDemoRecordPort = 0;
u8 gPauseBlocked = 0;
u8 gPad0Present = 0;
/* One mask per button, in the order of Pad's arrays (PAD_A ..). */
static u16 sPadButtonMasks[PAD_BUTTONS] = {
    A_BUTTON, B_BUTTON, Z_TRIG, START_BUTTON, L_TRIG, R_TRIG, L_JPAD,
    R_JPAD, U_JPAD, D_JPAD, L_CBUTTONS, R_CBUTTONS, U_CBUTTONS, D_CBUTTONS,
};
/* The demo's input record: (frame, buttons) pairs of 16-bit words, closed
 * by a frame of -1. Why s16: notes/matching/input.md. */
s16 *gDemoRecord = NULL;
/* The recorded port's buttons as a bit mask, this frame's and the last. */
static u16 sDemoButtonMask[2] = { 0xFFFF, 0xFFFF };
static u16 sDemoSameFrames = 0;
static s16 sDemoNextFrame = 0;
static s16 sDemoEndTimer = 0;
static f32 sSlidePushScale = 0.4f;
static f32 sRidePushScale = 0.3f;
static f32 sStickTurnDivisor = 200.0f;
static f32 sLookEyeStep = 16.0f;
static f32 sLookAtDistance = 100.0f;
static s32 D_801EC78C = 0;
/* Unreferenced; 0.007f between two of this file's floats. */
static f32 D_801EC790 = 0.007f;
static f32 sLookExitPitch = 6.0f;
static f32 sPoundPushScale = 1.0f;
static f32 sStickTurnMin = 5.0f;
/* .bss, in the ROM's order, which is the order input.h declares them in;
 * why none is static: notes/matching/input.md.
 * The frame padRead last ran in. */
s32 gPadRecordFrame;
u16 gDemoButtons;
s32 gDemoReadFrame;               /* the frame padReadDemo last ran in */
/* The controllers' message queue. */
OSMesgQueue gContMesgQ;
OSContStatus gContStatus[4];   /* what osContInit fills: one per port */
/* The demo record's host file: debug.c stores PCopen's result here and
 * game.c reads it. This file's by position. */
s32 gDemoFile;
f32 gLookSavedYaw;
/* gSiMesgQ's messages. */
OSMesg gSiMesgBuf[8];
/* 0x50 unreferenced bytes the layout requires. */
u8 D_801FAA40[0x50];
/* Ports 0..3, and a fifth that debug.c uses. */
Pad gPads[5];
s16 *gDemoCursor;              /* the demo cursor; see gDemoRecord */
/* gContMesgQ's one message. */
OSMesg gContMesgBuf[1];
/* The queue the controller read and the EEPROM calls wait on. */
OSMesgQueue gSiMesgQ;
OSContPad gContPads[4];      /* what osContGetReadData fills */

int abs(int x);
f32 sqrtf(f32);
f32 sinf(f32);
f32 cosf(f32);
void actorTopPlane(Actor *o, Plane **best, s32 *bestIdx);

static void actorCapSpeedXZ(Actor *a, f32 maxSpeed, f32 prevSpeed);

/* Controller start-up: the SI message queue and its event, osContInit, a
 * second queue (the one savegame.c's EEPROM calls use), then the per-port
 * state. Returns 0; gPad0Present is set when port 0 has a controller.
 * `unused` is the ROM's frame: notes/matching/input.md. */
s32 padInit(void) {
    s32 i;
    s32 j;
    u8 pattern;
    s32 ret = -1;
    s32 unused;

    osCreateMesgQueue(&gContMesgQ, gContMesgBuf, 1);
    osSetEventMesg(OS_EVENT_SI, &gContMesgQ, (void *)1);
    osContInit(&gContMesgQ, &pattern, gContStatus);
    osCreateMesgQueue(&gSiMesgQ, gSiMesgBuf, 8);
    osSetEventMesg(OS_EVENT_SI, &gSiMesgQ, NULL);
    eepDelay(10000);
    for (i = 3; i >= 0; i--) {
        for (j = 0; j < PAD_BUTTONS; j++) {
            gPads[i].sincePressed[j] = 999999;
        }
        if (((pattern >> i) & 1) && !(gContStatus[i].errno & CONT_NO_RESPONSE_ERROR)) {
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
 * with its dead zone taken off, its length and angle, and for each button
 * whether it is down, was down, went down, and for how long. While
 * gPlayer.inputLock holds the port in play (outside the listed levels) the
 * port reads as idle, only START followed. On the port in play a centred
 * stick takes the d-pad's direction. While a demo is being recorded
 * (gDemoMode == 1) each change of the recorded port's buttons appends
 * (frame, buttons) to the record. The ROM's spellings: notes/matching/input.md. */
void padRead(s32 pad) {
    s32 i;
    s32 v;

    gPads[pad].stickMag2 = gPads[pad].stickMag1;
    gPads[pad].stickMag1 = gPads[pad].stickMag;
    if (gGameState[0].mode != GAME_MODE_CUTSCENE && gTipOpen == 0 && gPaused == 0 && gPlayer.inputLock != 0 && pad == gPadPort &&
        (gGameState[0].cameoActive != 0 || (gGameState[0].level != LEVEL_FLYTHRU && gGameState[0].level != LEVEL_FLYTHRU2 &&
                                      gGameState[0].level != LEVEL_CARNIVAL_BONUS && gGameState[0].level != LEVEL_SPACE_BOSS_2))) {
        gPads[pad].stickX = 0;
        gPads[pad].stickY = 0;
        gPads[pad].stickMag = 0.0f;
        for (i = 0; i < PAD_BUTTONS; i++) {
            if (i != PAD_START) {
                gPads[pad].downPrev[i] = gPads[pad].down[i];
                gPads[pad].down[i] = gPads[pad].pressed[i] = 0;
            } else {
                gPads[pad].downPrev[i] = gPads[pad].down[i];
                gPads[pad].down[i] = gPads[pad].pressed[i] = 0;
                if (gContPads[pad].button & sPadButtonMasks[i]) {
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
    v = MAX(gContPads[pad].stick_x, -STICK_MAX);
    v = MIN(v, STICK_MAX);
    if (abs(v) > STICK_DEAD_ZONE) {
        if (v > 0) {
            gPads[pad].stickX = v - STICK_DEAD_ZONE;
        } else {
            gPads[pad].stickX = v + STICK_DEAD_ZONE;
        }
    } else {
        gPads[pad].stickX = 0;
    }
    v = MAX(gContPads[pad].stick_y, -STICK_MAX);
    v = MIN(v, STICK_MAX);
    if (abs(v) > STICK_DEAD_ZONE) {
        if (v > 0) {
            gPads[pad].stickY = v - STICK_DEAD_ZONE;
        } else {
            gPads[pad].stickY = v + STICK_DEAD_ZONE;
        }
    } else {
        gPads[pad].stickY = 0;
    }
    gPads[pad].stickAngle3 = gPads[pad].stickAngle2;
    gPads[pad].stickAngle2 = gPads[pad].stickAngle1;
    gPads[pad].stickAngle1 = gPads[pad].stickAngle;
    for (i = 0; i < PAD_BUTTONS; i++) {
        gPads[pad].downPrev[i] = gPads[pad].down[i];
        gPads[pad].down[i] = gPads[pad].pressed[i] = 0;
        if (gContPads[pad].button & sPadButtonMasks[i]) {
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
    if (pad == gPadPort && gPads[pad].stickX == 0 && gPads[pad].stickY == 0) {
        if (gPads[pad].down[PAD_DUP]) {
            gPads[pad].stickY = STICK_MAX;
        } else if (gPads[pad].down[PAD_DDOWN]) {
            gPads[pad].stickY = -STICK_MAX;
        }
        if (gPads[pad].down[PAD_DLEFT]) {
            gPads[pad].stickX = -STICK_MAX;
        } else if (gPads[pad].down[PAD_DRIGHT]) {
            gPads[pad].stickX = STICK_MAX;
        }
    }
    gPads[pad].stickMag = sqrtf(gPads[pad].stickX * gPads[pad].stickX + gPads[pad].stickY * gPads[pad].stickY);
    if (gPads[pad].stickMag > 0.0f) {
        gPads[pad].stickAngle = atan2Table(gPads[pad].stickX, gPads[pad].stickY);
        gPads[pad].stickAngle = angleWrap(gPads[pad].stickAngle);
    }
    if (gModeFrames < 10) {
        sDemoSameFrames = 0;
    }
    if (gDemoMode == 1 && sDemoRecordPort == gPadPort && gModeFrames >= 10) {
        if (gModeFrames == gPadRecordFrame) {
            return;
        }
        gPadRecordFrame = gModeFrames;
        sDemoButtonMask[1] = sDemoButtonMask[0];
        sDemoButtonMask[0] = 0;
        for (i = 0; i < PAD_BUTTONS; i++) {
            if (gPads[sDemoRecordPort].down[i] || gPads[pad].pressed[i]) {
                sDemoButtonMask[0] |= 1 << i;
            }
        }
        if (sDemoButtonMask[1] != sDemoButtonMask[0]) {
            if (gDemoRecord != NULL) {
                *gDemoCursor = gModeFrames;
                gDemoCursor++;
                *gDemoCursor = gContPads[pad].button;
                gDemoCursor++;
            }
            sDemoSameFrames = 0;
        } else {
            sDemoSameFrames++;
        }
    }
}

/* The per-frame controller update for one port: padRead outside a demo,
 * otherwise the recorded buttons replayed through padRead's button loop,
 * the stick from the d-pad alone. A frame of -1 ends the demo 0x14 frames
 * later, as does A, B or START on the real controller; ending it frees the
 * record and calls levelExitRequest. Runs once a frame at most. */
void padReadDemo(s32 pad) {
    s32 i;

    if (!gameModeHasWorld()) {
        padRead(pad);
        return;
    }
    if (gModeFrames < 9) {
        if (gDemoRecord != NULL) {
            gDemoCursor = gDemoRecord;
            sDemoNextFrame = *gDemoCursor;
            gDemoCursor++;
        }
        return;
    }
    if (gModeFrames == gDemoReadFrame) {
        return;
    }
    gDemoReadFrame = gModeFrames;
    if (gPad0Present && gGameState[0].level != LEVEL_SPBTWEEN && gGameState[0].fade == 0 && gGameState[0].starFade == 0 &&
        ((gContPads[gPadPort].button & sPadButtonMasks[PAD_A]) || (gContPads[gPadPort].button & sPadButtonMasks[PAD_B]) ||
         (gContPads[gPadPort].button & sPadButtonMasks[PAD_START]))) {
        levelExitRequest(EXIT_QUIT, 1, 0);
        jfree((void **)&gDemoRecord);
        gDemoCursor = NULL;
        gDemoMode = 0;
        sDemoNextFrame = -1;
        gDemoButtons = 0;
    }
    if (sDemoNextFrame == gModeFrames) {
        gDemoButtons = *gDemoCursor;
        gDemoCursor++;
        sDemoNextFrame = *gDemoCursor;
        gDemoCursor++;
        if (sDemoNextFrame == -1) {
            sDemoEndTimer = 0x14;
        }
    }
    if (sDemoEndTimer != 0) {
        sDemoEndTimer--;
        if (sDemoEndTimer == 0) {
            if (gGameState[0].level == LEVEL_SPBTWEEN) {
                levelExitRequest(EXIT_NEXT_LEVEL, 1, 0);
            } else {
                levelExitRequest(EXIT_QUIT, 1, 0);
            }
            jfree((void **)&gDemoRecord);
            gDemoCursor = NULL;
            gDemoMode = 0;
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
    for (i = 0; i < PAD_BUTTONS; i++) {
        gPads[pad].downPrev[i] = gPads[pad].down[i];
        gPads[pad].down[i] = gPads[pad].pressed[i] = 0;
        if (gContPads[pad].button & sPadButtonMasks[i]) {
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
            gPads[pad].stickY = STICK_MAX;
        } else if (gPads[pad].down[PAD_DDOWN]) {
            gPads[pad].stickY = -STICK_MAX;
        }
        if (gPads[pad].down[PAD_DLEFT]) {
            gPads[pad].stickX = -STICK_MAX;
        } else if (gPads[pad].down[PAD_DRIGHT]) {
            gPads[pad].stickX = STICK_MAX;
        }
    }
    gPads[pad].stickMag = sqrtf(gPads[pad].stickX * gPads[pad].stickX + gPads[pad].stickY * gPads[pad].stickY);
    if (gPads[pad].stickMag > 0.0f) {
        gPads[pad].stickAngle = atan2Table(gPads[pad].stickX, gPads[pad].stickY);
        gPads[pad].stickAngle = angleWrap(gPads[pad].stickAngle);
    }
}

/* Enters the look-around view: the eye shrinks to a radius of 5 so that
 * playerControls can fly it to the player's head (steer[1] is 1 on the way,
 * 2 once there). The eye's yaw is kept for the way back. */
static void lookViewEnter(void) {
    if (gPlayerActor.stats->state == PLAYER_STATE_WALK) {
        playerSetState(PLAYER_STATE_IDLE);
    }
    gControlMode = CONTROL_MODE_LOOK;
    gLookLeaving = 0;
    gCamera.tracking = 0;
    gCamEye.targetRot.y = gCamEye.rot.y;
    gCamEye.beh->steer[1] = STEER_HALF;
    gHitMarkScaleTarget = 0.002f;
    gCamEye.col->spheres[0].radius = gCamEye.col->spheres[0].targetRadius = 5.0f;
    gLookSavedYaw = gCamEye.rot.y;
}

/* Leaves the look-around view (and is camReset's reset): the look-at point
 * goes sLookAtDistance in front of the eye, scaled by the zoom clamped to
 * [0.5, 1]; the view mode goes back to 1 and the eye gets its radius of 40. */
void lookViewExit(void) {
    Vec3f dir;

    dir.z = sLookAtDistance * MIN(MAX(0.5, gCamZoomScale[2]), 1.0);
    dir.x = dir.y = 0.0f;
    vec3RotateAxis(&dir, &dir, -gCamEye.rot.x, AXIS_X);
    vec3RotateY(&dir, &dir, gCamEye.rot.y);
    gCamera.lookAt.pos.x = gCamEye.pos.x + dir.x;
    gCamera.lookAt.pos.y = gCamEye.pos.y + dir.y;
    gCamera.lookAt.pos.z = gCamEye.pos.z + dir.z;
    gControlMode = CONTROL_MODE_NORMAL;
    gCamera.tracking = 1;
    gCamEye.beh->steer[1] = STEER_OFF;
    gCamEye.beh->turnSpeed = 0.05f;
    gCamera.sideLead = 0.0f;
    gCamera.lookSpeed = 1.0f;
    gHitMarkScaleTarget = 0.003f;
    gCamEye.col->spheres[0].radius = gCamEye.col->spheres[0].targetRadius = 40.0f;
}

/* The player's controls for one frame:
 *  1. START with nothing else going on pauses.
 *  2. Nothing more while gPlayer.inputLock is set.
 *  3. In the ordinary view, standing on something, C-up enters the
 *     look-around view; once there, C-down, C-up, A, B or Z ask to leave.
 *  4. The look-around view: the eye flies to (0, 15, -20) turned by its pitch
 *     and yaw from the player; the stick turns it, and a turn that would push
 *     it into a contact plane is taken back. Nothing else happens there.
 *  5. The stick sets the player's heading against the eye's yaw.
 *  6. The push: on the player along the heading, or on the ball (states 3
 *     and 0xE; 0x14 on the ball, reversed unless the slot's unk11 is set),
 *     through actorAccelOnSurface on a plane, then the speed cap.
 * What the ROM decides here: notes/matching/input.md. */
void playerControls(void) {
    f32 pushLen = 0.0f;
    f32 speedCap;
    f32 speed;
    f32 dist;
    Vec3f vec;
    Vec3f vec2;
    Plane *plane;
    s32 planeIdx;
    s32 i;
    f32 len;

    if (gPads[gPadPort].pressed[PAD_START] && gPaused == 0 && gGameState[0].fade == 0 && gGameOverTick == 0 && gPauseBlocked == 0) {
        sfxPlay(SFX_PAUSE, 0x78, 0x80, 0x80);
        gPaused = 1;
    }
    if (gPlayer.inputLock != 0) {
        return;
    }
    if (gPlayerActor.stats->state != 0x28 && (gPlayer.unk4E4 == NULL || gPlayer.unk4E4->n.y > 0.0f) &&
        gGameState[0].level != LEVEL_SPACE_BOSS_2 &&
        (gPlayerActor.col->onGround || gPlayerActor.stats->state == PLAYER_STATE_EDGE_HANG || gPlayerActor.stats->state == PLAYER_STATE_LEDGE_GRAB ||
         (gBall.owner == &gPlayerActor &&
          (gBall.col->onGround || ((gBall.flags & 0x200000) && gBall.stats->waterState)))) &&
        (gControlMode == CONTROL_MODE_NORMAL || gControlMode == CONTROL_MODE_BALL_CAM)) {
        if (gPads[gPadPort].pressed[PAD_CUP]) {
            lookViewEnter();
        }
    } else if (gCamEye.beh->steer[1] == STEER_FULL) {
        if (gPads[gPadPort].pressed[PAD_CDOWN] || gPads[gPadPort].pressed[PAD_CUP] || gPads[gPadPort].pressed[PAD_A] ||
            gPads[gPadPort].pressed[PAD_B] || gPads[gPadPort].pressed[PAD_Z]) {
            gLookLeaving = 1;
            gCamEye.beh->turnSpeed = 0.5f;
            if (gPads[gPadPort].pressed[PAD_CDOWN]) {
                gPads[gPadPort].ignore[PAD_CDOWN] = 1;
                gPads[gPadPort].down[PAD_CDOWN] = 0;
                gPads[gPadPort].pressed[PAD_CDOWN] = 0;
                gPads[gPadPort].sincePressed[PAD_CDOWN] = 999999;
            }
            if (gPads[gPadPort].pressed[PAD_A]) {
                gPads[gPadPort].ignore[PAD_A] = 1;
                gPads[gPadPort].down[PAD_A] = 0;
                gPads[gPadPort].pressed[PAD_A] = 0;
                gPads[gPadPort].sincePressed[PAD_A] = 999999;
            }
            if (gPads[gPadPort].pressed[PAD_B]) {
                gPads[gPadPort].ignore[PAD_B] = 1;
                gPads[gPadPort].down[PAD_B] = 0;
                gPads[gPadPort].pressed[PAD_B] = 0;
                gPads[gPadPort].sincePressed[PAD_B] = 999999;
            }
            if (gPads[gPadPort].pressed[PAD_Z]) {
                gPads[gPadPort].ignore[PAD_Z] = 1;
                gPads[gPadPort].down[PAD_Z] = 0;
                gPads[gPadPort].pressed[PAD_Z] = 0;
                gPads[gPadPort].sincePressed[PAD_Z] = 999999;
            }
        }
    }
    if (gControlMode == CONTROL_MODE_LOOK) {
        gPlayer.unk4A8.x = gPlayer.unk4A8.y = gPlayer.unk4A8.z = 0.0f;
        vec2.z = -20.0f;
        vec2.x = 0.0f;
        vec2.y = 15.0f;
        vec3RotateAxis(&vec, &vec2, -gCamEye.rot.x, AXIS_X);
        vec3RotateY(&vec2, &vec, gCamEye.rot.y);
        vec2.x += gPlayerActor.pos.x;
        vec2.y += gPlayerActor.pos.y;
        vec2.z += gPlayerActor.pos.z;
        vec.x = vec2.x - gCamEye.pos.x;
        vec.y = vec2.y - gCamEye.pos.y;
        vec.z = vec2.z - gCamEye.pos.z;
        dist = VEC_LEN(&vec);
        if (gCamEye.beh->steer[1] == STEER_FULL) {
            if (gLookLeaving != 0) {
                gCamEye.targetRot.x = sLookExitPitch;
                gCamEye.targetRot.y = gLookSavedYaw;
                if (ABS(gCamEye.rot.x - gCamEye.targetRot.x) < 0.1 && ABS(gCamEye.rot.y - gCamEye.targetRot.y) < 0.1) {
                    lookViewExit();
                    gLookLeaving = 0;
                }
            } else {
                speed = angleDiff(gCamEye.targetRot.y, gPlayerActor.rot.y);
                gCamEye.targetRot.y -= gPads[gPadPort].stickX / 800.0f;
                speed = gCamEye.targetRot.x;
                gCamEye.targetRot.x = angleWrap(gCamEye.targetRot.x - gPads[gPadPort].stickY / 800.0f);
                if (gCamEye.targetRot.x > 0.6 && gCamEye.targetRot.x < 4.962388981) {
                    if (speed <= 3.141592654 / 1.1) {
                        gCamEye.targetRot.x = 0.6f;
                    } else {
                        gCamEye.targetRot.x = 4.962388981f;
                    }
                }
                if (gLookLeaving == 0) {
                    vec2.z = -20.0f;
                    vec2.x = 0.0f;
                    vec2.y = 15.0f;
                    vec3RotateAxis(&vec, &vec2, -gCamEye.targetRot.x, AXIS_X);
                    vec3RotateY(&vec2, &vec, gCamEye.targetRot.y);
                    vec2.x += gPlayerActor.pos.x;
                    vec2.y += gPlayerActor.pos.y;
                    vec2.z += gPlayerActor.pos.z;
                    vec.x = vec2.x - gCamEye.pos.x;
                    vec.y = vec2.y - gCamEye.pos.y;
                    vec.z = vec2.z - gCamEye.pos.z;
                    dist = VEC_LEN(&vec);
                    for (i = 0; i < 4; i++) {
                        if (gCamEye.col->planes[i] != NULL) {
                            if (vec.x * gCamEye.col->planes[i]->n.x + vec.y * gCamEye.col->planes[i]->n.y +
                                vec.z * gCamEye.col->planes[i]->n.z < -0.1) {
                                gCamEye.targetRot.x = gCamEye.rot.x;
                                gCamEye.targetRot.y = gCamEye.rot.y;
                                return;
                            }
                        }
                    }
                }
            }
        } else {
            if (dist > 20.0f) {
                gCamEye.targetRot.y = gPlayerActor.rot.y;
                gCamEye.targetRot.x = 6.07f;
                gCamEye.beh->turnSpeed = MIN(20.0f / dist, 0.2);
            } else {
                gCamEye.beh->turnSpeed = 0.1f;
                gCamEye.beh->steer[1] = STEER_FULL;
            }
        }
        vec2.z = -20.0f;
        vec2.x = 0.0f;
        vec2.y = 15.0f;
        vec3RotateAxis(&vec, &vec2, -gCamEye.rot.x, AXIS_X);
        vec3RotateY(&vec2, &vec, gCamEye.rot.y);
        vec2.x += gPlayerActor.pos.x;
        vec2.y += gPlayerActor.pos.y;
        vec2.z += gPlayerActor.pos.z;
        vec.x = vec2.x - gCamEye.pos.x;
        vec.y = vec2.y - gCamEye.pos.y;
        vec.z = vec2.z - gCamEye.pos.z;
        dist = VEC_LEN(&vec);
        if (dist > sLookEyeStep) {
            vec3AccScaled(&gCamEye.pos, &vec, sLookEyeStep / dist);
        } else {
            gCamEye.pos = vec2;
        }
    }
    if (gControlMode != CONTROL_MODE_NORMAL && gControlMode != CONTROL_MODE_BALL_CAM) {
        return;
    }
    if (gPads[gPadPort].stickMag >= 5.0f) {
        if (gPlayer.unk4E4 != NULL && gPlayer.unk4E4->n.y == -1.0f) {
            gPads[gPadPort].stickX = -gPads[gPadPort].stickX;
            gPads[gPadPort].stickAngle = atan2Table(gPads[gPadPort].stickX, gPads[gPadPort].stickY);
            gPads[gPadPort].stickAngle = angleWrap(gPads[gPadPort].stickAngle);
        }
        if (D_801EC78C == 1 && (gPlayerActor.stats->state == PLAYER_STATE_AIM_LONG || gPlayerActor.stats->state == PLAYER_STATE_AIM_HIGH)) {
            gPlayerActor.targetRot.y = angleWrap(gPads[gPadPort].stickX / sStickTurnDivisor + gPlayerActor.targetRot.y);
        } else if (((gPlayerActor.stats->state != PLAYER_STATE_AIM_HIGH && gPlayerActor.stats->state != PLAYER_STATE_AIM_LONG) ||
                    (gPads[gPadPort].stickMag2 > sStickTurnMin && gPads[gPadPort].stickMag > sStickTurnMin)) &&
                   gPlayerActor.stats->state != 0x29 && gPlayerActor.stats->state != PLAYER_STATE_HURT &&
                   (gPlayerActor.stats->state != 0x26 || gPlayerActor.col->onGround) && gPlayerActor.stats->state != PLAYER_STATE_CROUCH &&
                   gPlayerActor.stats->state != PLAYER_STATE_EDGE_HANG && gPlayerActor.stats->state != PLAYER_STATE_LEDGE_GRAB && gPlayerActor.stats->state != PLAYER_STATE_SKID &&
                   gPlayerActor.stats->state != PLAYER_STATE_SLIDE && gPlayerActor.stats->state != 0x2C &&
                   (gPlayerActor.stats->state != PLAYER_STATE_CAST || gPlayerStats[PSTAT_CAST] != POWERUP_NONE)) {
            gPlayerActor.targetRot.y = angleWrap(-gPads[gPadPort].stickAngle + gCamEye.rot.y);
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_AIM_LONG || gPlayerActor.stats->state == PLAYER_STATE_AIM_HIGH) {
            gPlayerActor.beh->turnSpeed = gPads[gPadPort].stickMag / 80.0f * 0.6;
        }
        gPlayerActor.damping = gPlayerDamping;
    } else {
        if (gPlayerActor.stats->state == PLAYER_STATE_AIM_HIGH || gPlayerActor.stats->state == PLAYER_STATE_AIM_LONG) {
            gPlayerActor.targetRot.y = gPlayerActor.rot.y;
        }
    }
    if (gPlayerActor.stats->state == 0x1F || gPlayerActor.stats->state == 0x21 || gPlayerActor.stats->state == PLAYER_STATE_WALK ||
        gPlayerActor.stats->state == PLAYER_STATE_AIR || gPlayerActor.stats->state == PLAYER_STATE_PUSH || gPlayerActor.stats->state == PLAYER_STATE_SLIDE ||
        gPlayerActor.stats->state == PLAYER_STATE_CRAWL || gPlayerActor.stats->state == PLAYER_STATE_RIDE || gPlayerActor.stats->state == PLAYER_STATE_POUND) {
        vec.x = 0.0f;
        vec.y = 0.0f;
        vec.z = gPlayerActor.beh->accel * 10.0f / gPlayerActor.beh->mass * gPads[gPadPort].stickMag / 180.0f;
        pushLen = angleWrap(gCamEye.rot.y - gPads[gPadPort].stickAngle);
        vec3RotateY(&vec, &vec, pushLen);
        if (gPlayerActor.stats->state == 0x1F) {
            vec.x *= 0.8;
            vec.z *= 0.8;
        } else if (gPlayerActor.stats->state == PLAYER_STATE_POUND) {
            vec.x *= sPoundPushScale;
            vec.z *= sPoundPushScale;
        } else if (gPlayerActor.stats->state == PLAYER_STATE_SLIDE) {
            if ((gPlayer.unk530 != 0 || gPlayer.unk570 != 0) && gPlayerActor.col->planes[0] != NULL) {
                vecXZCopy(&vec2, &gPlayerActor.col->planes[0]->n);
            } else {
                vecXZCopy(&vec2, &gPlayerActor.vel);
            }
            vecXZNormalize(&vec2);
            dist = vec.x * vec2.x + vec.z * vec2.z;
            if (dist > 0.0f) {
                vec.x *= sSlidePushScale;
                vec.z *= sSlidePushScale;
                vec2.x *= sSlidePushScale;
                vec2.z *= sSlidePushScale;
            } else {
                vec.x *= 1.0f - (1.0f - sSlidePushScale) / 2.0f;
                vec.z *= 1.0f - (1.0f - sSlidePushScale) / 2.0f;
                vec2.x *= 1.0f - (1.0f - sSlidePushScale) / 2.0f;
                vec2.z *= 1.0f - (1.0f - sSlidePushScale) / 2.0f;
            }
            vec2.x *= dist;
            vec2.z *= dist;
            vecXZSubFrom(&vec, &vec2);
        }
        if (gPlayerActor.stats->state == 0x21) {
            vec.x *= gPlayer.bladeSpin / gGravity;
            vec.z *= gPlayer.bladeSpin / gGravity;
            if (gBall.owner == &gPlayerActor) {
                vec.x *= gPlayerActor.beh->mass / (gPlayerActor.beh->mass + gBall.beh->mass / 2.0f);
                vec.z *= gPlayerActor.beh->mass / (gPlayerActor.beh->mass + gBall.beh->mass / 2.0f);
            }
        }
        if (gPlayerActor.col->planes[0] != NULL) {
            if (gSurfTypes[gPlayerActor.col->planes[0]->surf].slip > 1.0f) {
                vec.x /= gSurfTypes[gPlayerActor.col->planes[0]->surf].slip / 2.0f;
                vec.z /= gSurfTypes[gPlayerActor.col->planes[0]->surf].slip / 2.0f;
                speedCap = gPlayerActor.beh->moveSpeed * gSurfTypes[gPlayerActor.col->planes[0]->surf].slip / 3.0f;
            } else {
                speedCap = gPlayerActor.beh->moveSpeed * gSurfTypes[gPlayerActor.col->planes[0]->surf].slip;
            }
        } else {
            if (gPlayerActor.stats->state == PLAYER_STATE_RIDE) {
                if (gPlayer.ridden->col->onGround == 0) {
                    if (gPlayer.ridden->shadow->groundDist == -1.0f ||
                        gPlayer.ridden->shadow->groundDist >= gPlayer.ridden->radius + 8.0f) {
                        vec.x *= sRidePushScale;
                        vec.y *= sRidePushScale;
                        vec.z *= sRidePushScale;
                        actorAccelForward(gPlayer.ridden, VEC_LEN_XZ(&vec), gPlayer.ridden->beh->moveSpeed);
                    }
                }
                return;
            } else {
                speedCap = gPlayerActor.beh->moveSpeed;
            }
        }
        speed = VEC_LEN_XZ(&gPlayerActor.vel);
        if (gPlayer.unk4E4 != NULL) {
            plane = gPlayer.unk4E4;
        } else {
            if (gPlayerActor.col->planes[0] != NULL) {
                actorTopPlane(&gPlayerActor, &plane, &planeIdx);
                if (plane != NULL && plane->n.y <= gSteepSlopeY) {
                    plane = NULL;
                }
            } else {
                plane = NULL;
            }
        }
        if (plane != NULL) {
            pushLen = VEC_LEN_XZ(&vec);
            if (pushLen != 0.0f) {
                vec2 = gPlayerActor.vel;
                if (gPlayerActor.flags & ACTOR_FLAG_CAP_3D) {
                    actorAccelOnSurface(&gPlayerActor, &plane->n, pushLen, gPlayerActor.beh->moveSpeed, gPlayerActor.targetRot.y, 1);
                } else {
                    if (gSurfTypes[plane->surf].grip == 1.0f) {
                        actorAccelOnSurface(&gPlayerActor, &plane->n,
                                      ((vec.x * plane->n.x + vec.z * plane->n.z) / (pushLen * 3.0f) + 1.0f) * pushLen,
                                      gPlayerActor.beh->moveSpeed,
                                      angleWrap(-gPads[gPadPort].stickAngle + gCamEye.rot.y), 0);
                    } else {
                        actorAccelOnSurface(&gPlayerActor, &plane->n,
                                      ((vec.x * plane->n.x + vec.z * plane->n.z) / (pushLen * 2.0f) + 1.0f) * pushLen,
                                      gPlayerActor.beh->moveSpeed,
                                      angleWrap(-gPads[gPadPort].stickAngle + gCamEye.rot.y), 0);
                        vec3AccScaled(&gPlayerActor.vel, &plane->n, -gGravity);
                    }
                }
                gPlayer.unk4A8.x = gPlayerActor.vel.x - vec2.x;
                gPlayer.unk4A8.y = gPlayerActor.vel.y - vec2.y;
                gPlayer.unk4A8.z = gPlayerActor.vel.z - vec2.z;
            } else {
                gPlayer.unk4A8.x = gPlayer.unk4A8.y = gPlayer.unk4A8.z = 0.0f;
            }
        } else {
            gPlayerActor.vel.x += vec.x;
            gPlayerActor.vel.y += vec.y;
            gPlayerActor.vel.z += vec.z;
            gPlayer.unk4A8 = vec;
        }
        if (VEC_LEN_XZ(&vec) != 0.0f) {
            gPlayerActor.damping = gPlayerDamping;
        }
        if (gPlayerActor.stats->state != PLAYER_STATE_SLIDE && speed != 0.0f) {
            actorCapSpeedXZ(&gPlayerActor, speedCap, speed);
        }
    } else if (gPlayerActor.stats->state == PLAYER_STATE_BALL || gPlayerActor.stats->state == 0xE) {
        vec.y = 0.0f;
        vec.x = gPlayerActor.beh->accel / 0.5 * gBall.beh->accel * 10.0 / gBall.beh->mass *
                 (sinf(gCamEye.rot.y) * gPads[gPadPort].stickY / 120.0f - sinf(gCamEye.rot.y + 1.570796327) * gPads[gPadPort].stickX / 120.0f);
        vec.z = gPlayerActor.beh->accel / 0.5 * gBall.beh->accel * 10.0 / gBall.beh->mass *
                 (cosf(gCamEye.rot.y) * gPads[gPadPort].stickY / 120.0f - cosf(gCamEye.rot.y + 1.570796327) * gPads[gPadPort].stickX / 120.0f);
        vec.x *= 0.32;
        vec.z *= 0.32;
        speed = VEC_LEN_XZ(&gBall.vel);
        if (speed <= 2.0f) {
            vec.x *= 1.25;
            vec.z *= 1.25;
        }
        if (gBall.col->planes[0] != NULL) {
            if (gSurfTypes[gBall.col->planes[0]->surf].slip > 1.0f) {
                vec.x /= gSurfTypes[gBall.col->planes[0]->surf].slip / 2.0f;
                vec.z /= gSurfTypes[gBall.col->planes[0]->surf].slip / 2.0f;
                speedCap = gBall.beh->moveSpeed * gSurfTypes[gBall.col->planes[0]->surf].slip / 3.0f;
            } else {
                speedCap = gBall.beh->moveSpeed * gSurfTypes[gBall.col->planes[0]->surf].slip;
            }
        } else {
            speedCap = gBall.beh->moveSpeed;
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_BALL && gBall.col->planes[0] != NULL) {
            pushLen = VEC_LEN_XZ(&vec);
            if (pushLen != 0.0f) {
                actorTopPlane(&gBall, &plane, &planeIdx);
                if (plane != NULL && (plane->n.y > 0.3 || gSurfTypes[plane->surf].grip < 1.0f)) {
                    gBall.targetRot.y = gPlayerActor.targetRot.y;
                    vec2 = gBall.vel;
                    if (gSurfTypes[plane->surf].grip == 1.0f) {
                        actorAccelOnSurface(&gBall, &plane->n,
                                      ((vec.x * plane->n.x + vec.z * plane->n.z) / (pushLen * 3.0f) + 1.0f) * pushLen,
                                      gBall.beh->moveSpeed * 10.0f, gPlayerActor.targetRot.y, 0);
                    } else {
                        actorAccelOnSurface(&gBall, &plane->n,
                                      ((vec.x * plane->n.x + vec.z * plane->n.z) / (pushLen * 2.0f) + 1.0f) * pushLen,
                                      gBall.beh->moveSpeed * 10.0f, gPlayerActor.targetRot.y, 0);
                        vec3AccScaled(&gBall.vel, &plane->n, -gGravity);
                    }
                    gPlayer.unk4A8.x = gBall.vel.x - vec2.x;
                    gPlayer.unk4A8.y = gBall.vel.y - vec2.y;
                    gPlayer.unk4A8.z = gBall.vel.z - vec2.z;
                } else {
                    gBall.vel.x += vec.x;
                    gBall.vel.y += vec.y;
                    gBall.vel.z += vec.z;
                    gPlayer.unk4A8 = vec;
                }
            } else {
                gPlayer.unk4A8.x = gPlayer.unk4A8.y = gPlayer.unk4A8.z = 0.0f;
            }
        } else {
            gBall.vel.x += vec.x;
            gBall.vel.y += vec.y;
            gBall.vel.z += vec.z;
            gPlayer.unk4A8 = vec;
        }
        if (VEC_LEN_XZ(&vec) != 0.0f) {
            gPlayerActor.damping = gPlayerDamping;
        }
        if (speed != 0.0f) {
            actorCapSpeedXZ(&gBall, speedCap, speed);
        }
    } else if (gPlayerActor.stats->state == PLAYER_STATE_ON_BALL) {
        vec.y = 0.0f;
        vec.x = gPlayerActor.beh->accel / 0.5 * gBall.beh->accel * 10.0 / gBall.beh->mass *
                 (sinf(gCamEye.rot.y) * gPads[gPadPort].stickY / 180.0f - sinf(gCamEye.rot.y + 1.570796327) * gPads[gPadPort].stickX / 180.0f);
        vec.z = gPlayerActor.beh->accel / 0.5 * gBall.beh->accel * 10.0 / gBall.beh->mass *
                 (cosf(gCamEye.rot.y) * gPads[gPadPort].stickY / 180.0f - cosf(gCamEye.rot.y + 1.570796327) * gPads[gPadPort].stickX / 180.0f);
        vec.x *= 0.32;
        vec.z *= 0.32;
        vec3Negate(&vec);
        speed = VEC_LEN_XZ(&gBall.vel);
        if (gSaveSlots[gSaveSlotIndex].difficulty == DIFFICULTY_EASY) {
            gBall.vel.x -= vec.x;
            gBall.vel.y -= vec.y;
            gBall.vel.z -= vec.z;
        } else {
            gBall.vel.x += vec.x;
            gBall.vel.y += vec.y;
            gBall.vel.z += vec.z;
        }
        if (speed != 0.0f) {
            actorCapSpeedXZ(&gBall, gBall.beh->maxSpeed, speed);
        }
        if (speed <= gBall.beh->moveSpeed) {
            len = VEC_LEN_XZ(&gBall.vel);
            if (len > gBall.beh->moveSpeed) {
                VEC_SCALE_XZ(&gBall.vel, gBall.beh->moveSpeed / len);
            }
        }
    } else {
        if (!(gPlayerActor.flags & ACTOR_FLAG_NO_SPEED_CAP)) {
            actorCapSpeedXZ(&gPlayerActor, gPlayerActor.beh->moveSpeed, 10000.0f);
            gPlayer.unk4A8.x = gPlayer.unk4A8.y = gPlayer.unk4A8.z = 0.0f;
        }
    }
}

/* Whether A, B or START is down (padABStartPressed: was pressed this frame).
 * The explicit `else` is the ROM's. */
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

/* Caps an actor's horizontal speed: above maxSpeed the velocity is scaled
 * back to it if prevSpeed <= maxSpeed, and eased by 0.9 a call otherwise. */
static void actorCapSpeedXZ(Actor *a, f32 maxSpeed, f32 prevSpeed) {
    f32 len;

    len = VEC_LEN_XZ(&a->vel);
    if (len > maxSpeed) {
        if (prevSpeed <= maxSpeed) {
            VEC_SCALE_XZ(&a->vel, maxSpeed / len);
        } else {
            VEC_SCALE_XZ(&a->vel, 0.9);
        }
    }
}
