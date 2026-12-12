#ifndef MAIN_H
#define MAIN_H

/*
 * src/game/main.c (core): boot, idleproc, mainproc, gameLoop, the threads;
 * stopDrawing("main")
 */

#include "types.h"
#include "PR/os_thread.h"
#include "maths.h"

void debugPrint(s32 arg0);
void debugCrash(char *label);
void gfxLoadModelIdentity(void);
void gfxSetupView(void);
void gfxSetupViewOrigin(void);
void gfxSetRenderMode(void);
void gfxInitState(void);
/* gfxCloseTask's flags: the last task of a frame swaps to its framebuffer
 * (the scheduler's SC_SWAPBUFFER). */
#define GFX_SWAPBUFFER 0x40

void gfxCloseTask(s32 sprite, s32 flags);

extern f32 gViewFarSq;
extern u8 gStatMtxBuilt;
extern u8 gDrawRequest;
extern u8 gDrawActive;
extern u8 gDrawBackdropsOnly;
extern u8 gGfxFreeze;
extern Vec3f gViewUpRest;
extern Vec3f gViewUp;
extern s32 gGfxTasksPending;

/* jalloc's switch between the two ends of the table: allocations made
 * once the frame counter gModeFrames is running, with gGfxFrameCount at 2 or more,
 * are dynamic. Both are s32 in the files that own them. (jalloc.c) */
extern s32 gGfxFrameCount;

extern u8 gWorldFrozen;
extern u8 gPaused;
extern u8 gDrawStopped;
extern u8 gDrawScreenSprs;
extern s16 gViewFar;
extern s16 gViewNear;
extern s16 gViewFov;
extern s16 gViewFovTarget;
extern u8 gRenderTexEdge;
extern u8 gRenderXlu;
extern u8 gRenderZBuffer;
extern u8 D_801EC7EA;
extern u8 gMicrocode;
extern u8 gTexMirror;
extern s32 gDemoMode;
extern u8 gFrameIndex;

extern OSThread gControllerThread;

extern OSThread gGraphicsThread;
extern u8 gUpdatedSinceDraw;
extern u8 *gGfxFrame;

#endif /* MAIN_H */
