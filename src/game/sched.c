/*
 * sched.c: the scheduler, the SDK sample scheduler's shape (osScCreateScheduler
 * and its threads) with the game's frame pacing in its event thread.
 *
 * Records: Sched (gSched, defined in .bss outside this object), the SDK's
 * OSSched in shape, also seen as GameCtx by schedCreate; OSScClient, SCTask.
 * Entry points: schedCreate, schedAddClient, schedGetAudioTaskQ,
 * schedGetGfxTaskQ. Threads: schedEventThread (VI retrace and pre-NMI:
 * a frame message every gFrameInterval retraces, the retrace message every
 * third), schedAudioThread and schedGfxThread (run the tasks, the audio task
 * yielding the RSP's gfx task).
 * The object's head and its data: notes/matching/sched.md.
 */
/* The rcsid pair stays ahead of everything that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"
#include "common.h"
#include "types.h"
#include "PR/os_message.h"
#include "PR/os_system.h"
#include "PR/os_thread.h"
#include "PR/os_time.h"
#include "PR/os_vi.h"
#include "actor.h"
#include "anim.h"
#include "draw.h"
#include "game.h"
#include "landload.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "objbank.h"
#include "platform.h"
#include "prof.h"
#include "records.h"
#include "savegame.h"
#include "sched.h"
#include "screen.h"
#include "sequencer.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* The SDK sample scheduler's event messages. */
#define VIDEO_MSG     0x29A
#define RSP_DONE_MSG  0x29B
#define RDP_DONE_MSG  0x29C
#define PRE_NMI_MSG   0x29D

#define SCHED_RETRACE_MSG 1     /* Sched.retraceMsg: broadcast every third retrace */
#define SCHED_PRENMI_MSG  3     /* Sched.prenmiMsg: broadcast on pre-NMI */
#define SCHED_TIMER_MSG   10    /* schedTimerLoop's timer message */
#define SCHED_STACK_SIZE  0x2000
#define SC_SWAPBUFFER     0x40  /* SCTask.flags: swap to its framebuffer when done */
#define PRENMI_COUNTDOWN  0x14  /* retraces from pre-NMI to stopping the threads */


/* A VI mode's per-field registers (the SDK's OSViFieldRegs). */
typedef struct {
    /* 0x00 */ s32 origin;
    /* 0x04 */ s32 yScale;
    /* 0x08 */ s32 vStart;
    /* 0x0C */ s32 vBurst;
    /* 0x10 */ s32 vIntr;
} ModeInfo;

/* One record of osViModeTable, laid out as the SDK's OSViMode (which is
 * private to libultra here): the PAL patch reaches its first field record. */
typedef struct {
    /* 0x00 */ u8 type;
    /* 0x04 */ u32 comRegs[9];
    /* 0x28 */ ModeInfo fldRegs[2];
} ModeEntry;

typedef struct GameCtx {
    /* 0x000 */ s16 retraceMsg;
    /* 0x002 */ s16 prenmiMsg;
    /* 0x004 */ u8  audioTaskQ[0x18];
    /* 0x01C */ u8  audioTaskBuf[0x20];
    /* 0x03C */ u8  gfxTaskQ[0x18];
    /* 0x054 */ u8  gfxTaskBuf[0x20];
    /* 0x074 */ u8  eventQ[0x18];
    /* 0x08C */ u8  eventBuf[0x20];
    /* 0x0AC */ u8  spDoneQ[0x18];
    /* 0x0C4 */ u8  spDoneBuf[0x20];
    /* 0x0E4 */ u8  dpDoneQ[0x18];
    /* 0x0FC */ u8  dpDoneBuf[0x20];
    /* 0x11C */ u8  waitQ[0x18];
    /* 0x134 */ u8  waitBuf[0x20];
    /* 0x154 */ u8  pad154[0x4];
    /* 0x158 */ u8  eventThread[0x1B0];
    /* 0x308 */ u8  audioThread[0x1B0];
    /* 0x4B8 */ u8  gfxThread[0x1B0];
    /* 0x668 */ s32 clientList;
    /* 0x66C */ s32 curGfxTask;
    /* 0x670 */ s32 curAudioTask;
    /* 0x674 */ s32 waitingGfxTask;
    /* 0x678 */ s32 screenBlack;
} GameCtx;

/* A scheduler client, the SDK's OSScClient: schedAddClient is osScAddClient
 * (mask interrupts, store the client's queue, push it on the list) and
 * schedRemoveClient osScRemoveClient. */
typedef struct OSScClient {
    /* 0x00 */ struct OSScClient *next;
    /* 0x04 */ OSMesgQueue *msgQ;
} OSScClient;

typedef struct OSTask {
    /* 0x00 */ u8 pad00[0x40];
} OSTask;

typedef struct SCTask {
    /* 0x00 */ struct SCTask *next;
    /* 0x04 */ u32            state;
    /* 0x08 */ u32            flags;
    /* 0x0C */ void          *framebuffer;
    /* 0x10 */ OSTask         list;
    /* 0x50 */ OSMesgQueue   *msgQ;
    /* 0x54 */ OSMesg         msg;
} SCTask;

/* The SDK's OSSched in shape. GameCtx is the same record as schedCreate sees
 * it. The threads are byte arrays: an OSThread member would raise the
 * struct's alignment to 8. */
typedef struct Sched {
    /* 0x000 */ s16          retraceMsg;
    /* 0x002 */ s16          prenmiMsg;
    /* 0x004 */ OSMesgQueue  audioTaskQ;
    /* 0x01C */ OSMesg       audioTaskBuf[8];
    /* 0x03C */ OSMesgQueue  gfxTaskQ;
    /* 0x054 */ OSMesg       gfxTaskBuf[8];
    /* 0x074 */ OSMesgQueue  eventQ;
    /* 0x08C */ OSMesg       eventBuf[8];
    /* 0x0AC */ OSMesgQueue  spDoneQ;
    /* 0x0C4 */ OSMesg       spDoneBuf[8];
    /* 0x0E4 */ OSMesgQueue  dpDoneQ;
    /* 0x0FC */ OSMesg       dpDoneBuf[8];
    /* 0x11C */ OSMesgQueue  waitQ;
    /* 0x134 */ OSMesg       waitBuf[8];
    /* 0x154 */ u8           pad154[0x4];
    /* 0x158 */ u8           eventThread[0x1B0];
    /* 0x308 */ u8           audioThread[0x1B0];
    /* 0x4B8 */ u8           gfxThread[0x1B0];
    /* 0x668 */ OSScClient  *clientList;
    /* 0x66C */ SCTask      *curGfxTask;
    /* 0x670 */ SCTask      *curAudioTask;
    /* 0x674 */ SCTask      *waitingGfxTask;
    /* 0x678 */ s32          screenBlack;
} Sched;


typedef struct QueueNode {
    /* 0x00 */ struct QueueNode *next;
    /* 0x04 */ void *queue;
} QueueNode;

typedef struct {
    u8 pad00[0xC];
    void *framebuffer;
} Fb;

typedef struct Obj_80180024 {
    u8 pad00[0x668];
    QueueNode *clientList;
} Obj_80180024;

extern Obj_80180024 gSched;

/* .bss, in definition order (sched.h declares none of them). sPalViMode is
 * also the top of the third thread's stack, which lies below it; gPalViField
 * is the VI field record schedCreate saves and the pre-NMI restores; then the
 * audio and event threads' stacks. gPalViField and gSchedAudioStack are
 * global because the ROM places them as globals: notes/matching/sched.md. */
static u8 sPalViMode;
u8  gPalViField[0x14];
u64 gSchedAudioStack[SCHED_STACK_SIZE / sizeof(u64)];
static u64 sSchedEventStack[SCHED_STACK_SIZE / sizeof(u64)];
extern ModeEntry osViModeTable[];
extern void osViSetMode(void *arg0);
/* Not <string.h>'s: a conflicting prototype keeps the call out of line
 * (notes/matching/sched.md). */
extern void memcpy(void *dst, void *src, s32 len);
/* .data, in the ROM's order: the pre-NMI countdown (0x14 when armed), the
 * current frame interval and the interval it is reset to (seven other files
 * set gFrameInterval to 2 or 3). */
static u8 sPreNmiCountdown = 0;
static u8 sFrameIntervalCur = 2;
u8 gFrameInterval = 2;
/* The frame message schedBroadcast hands the clients (SchedMsg, code 9). */
static u8 sSchedFrameMsg[4] = { 0, 9, 0, 11 };
/* Retrace and timer counters: [0] towards the next frame message, [1]
 * towards the next retrace message. */
static s16 sSchedRetraceCount[2] = { 0, 0 };
static s16 sSchedTimerCount[2] = { 0, 0 };
extern u8  gMainThread[];
extern u8  D_80200168[];
extern s32 osSetIntMask(s32 arg0);
extern void osWritebackDCacheAll(void);
extern void osSpTaskYield(void);
extern s32  osSpTaskYielded(OSTask *tp);
extern void osSpTaskLoad(OSTask *tp);
extern void osSpTaskStartGo(OSTask *tp);


static void schedSetRetraceCount(GameCtx *ctx, u8 retraceCount);
void schedCreate(GameCtx *ctx, u8 viMode, u8 retraceCount);
void *schedGetAudioTaskQ(void *sc);
static void schedEventThread(void *sc);
void schedAddClient(Sched *sc, OSScClient *client, OSMesgQueue *msgQ);
static void schedRemoveClient(Sched *sc, OSScClient *client);
static void schedBroadcast(Sched *sc, void *msg);
static void schedAudioThread(Sched *sc);
static void schedGfxThread(Sched *sc);
static void schedWaitFramebuffer(Sched *sc, Fb *task);
static void schedTimerLoop(Obj_80180024 *sc);

static void schedSetRetraceCount(GameCtx *ctx, u8 retraceCount) {
    osViSetEvent(ctx->eventQ, VIDEO_MSG, retraceCount);
}

void schedCreate(GameCtx *ctx, u8 viMode, u8 retraceCount) {
    ModeInfo fld;
    s16 firstLine;
    s16 lastLine;
    f32 yScale;

    firstLine = 0x3C;
    lastLine = 0x258;
    yScale = 0.88f;

    ctx->curGfxTask = 0;
    ctx->curAudioTask = 0;
    ctx->waitingGfxTask = 0;
    ctx->clientList = 0;
    ctx->screenBlack = 1;
    ctx->retraceMsg = SCHED_RETRACE_MSG;
    ctx->prenmiMsg = SCHED_PRENMI_MSG;

    osCreateMesgQueue(ctx->eventQ, ctx->eventBuf, 8);
    osCreateMesgQueue(ctx->spDoneQ, ctx->spDoneBuf, 8);
    osCreateMesgQueue(ctx->dpDoneQ, ctx->dpDoneBuf, 8);
    osCreateMesgQueue(ctx->gfxTaskQ, ctx->gfxTaskBuf, 8);
    osCreateMesgQueue(ctx->audioTaskQ, ctx->audioTaskBuf, 8);
    osCreateMesgQueue(ctx->waitQ, ctx->waitBuf, 8);

    osCreateViManager(0xFE);
    osViSetMode(&osViModeTable[viMode]);
    osViBlack(1);

    if (D_80000300 == OS_TV_PAL) {
        memcpy(&fld, &osViModeTable[viMode].fldRegs[0], sizeof(ModeInfo));
        memcpy(gPalViField, &osViModeTable[viMode].fldRegs[0], 0x14);
        fld.vStart = (firstLine << 16) + lastLine;
        memcpy(&osViModeTable[viMode].fldRegs[0], &fld, 0x14);
        osViSetYScale(yScale);
        sPalViMode = viMode;
    }

    osViSetEvent(ctx->eventQ, VIDEO_MSG, retraceCount);
    osSetEventMesg(OS_EVENT_SP, ctx->spDoneQ, RSP_DONE_MSG);
    osSetEventMesg(OS_EVENT_DP, ctx->dpDoneQ, RDP_DONE_MSG);
    osSetEventMesg(OS_EVENT_PRENMI, ctx->eventQ, PRE_NMI_MSG);

    osCreateThread(ctx->eventThread, 0x13, schedEventThread, ctx, sSchedEventStack + SCHED_STACK_SIZE / sizeof(u64), 0x78);
    osStartThread(ctx->eventThread);
    osCreateThread(ctx->audioThread, 0x12, schedAudioThread, ctx, gSchedAudioStack + SCHED_STACK_SIZE / sizeof(u64), 0x6E);
    osStartThread(ctx->audioThread);
    osCreateThread(ctx->gfxThread, 0x11, schedGfxThread, ctx, &sPalViMode, 0x64);
    osStartThread(ctx->gfxThread);
}

void *schedGetAudioTaskQ(void *sc) {
    return (void *)((u8 *)sc + 4);
}


void *schedGetGfxTaskQ(void *sc) {
    return (void *)((u8 *)sc + 0x3C);
}


static void schedEventThread(void *sc) {
    s32 msg = 0;

    while (1) {
        osRecvMesg((u8 *)sc + 0x74, &msg, OS_MESG_BLOCK);
        switch (msg) {
        case VIDEO_MSG:
            sSchedRetraceCount[0]++;
            sSchedRetraceCount[1]++;
            if (sSchedRetraceCount[0] >= sFrameIntervalCur && gGfxTasksPending == 0) {
                sFrameIntervalCur = gFrameInterval;
                sSchedRetraceCount[0] = 0;
                schedBroadcast(sc, sSchedFrameMsg);
            } else if (gGfxTasksPending != 0 && sSchedRetraceCount[0] >= sFrameIntervalCur) {
                sSchedRetraceCount[0] = sFrameIntervalCur - 1;
            }
            if (sSchedRetraceCount[1] >= 3) {
                sSchedRetraceCount[1] = 0;
                schedBroadcast(sc, sc);
            }
            if (sPreNmiCountdown != 0) {
                sPreNmiCountdown--;
                if (sPreNmiCountdown < 8) {
                    gFadePlane.alpha = 0xFF;
                    gGameState[0].fade = 0x12C;
                }
                if (sPreNmiCountdown == 0) {
                    osStopThread(gMainThread);
                    osStopThread(gGraphicsThread);
                    osStopThread(gControllerThread);
                    osStopThread(D_80200168);
                    if (D_80000300 == OS_TV_PAL) {
                        memcpy(&osViModeTable[sPalViMode].fldRegs[0], gPalViField, 0x14);
                        osViSetYScale(1.0f);
                    }
                }
            }
            break;
        case PRE_NMI_MSG:
            schedBroadcast(sc, (u8 *)sc + 2);
            sndStop(gMusic.handle, 0x14);
            sPreNmiCountdown = PRENMI_COUNTDOWN;
            screenFadeOut();
            break;
        }
    }
}


void schedAddClient(Sched *sc, OSScClient *client, OSMesgQueue *msgQ) {
    s32 mask;

    mask = osSetIntMask(1);
    client->msgQ = msgQ;
    client->next = sc->clientList;
    sc->clientList = client;
    osSetIntMask(mask);
}

static void schedRemoveClient(Sched *sc, OSScClient *client) {
    OSScClient *cur;
    OSScClient *prev;
    s32 mask;

    cur = sc->clientList;
    prev = NULL;
    mask = osSetIntMask(1);
    while (cur != NULL) {
        if (cur == client) {
            if (prev != NULL) {
                prev->next = client->next;
            } else {
                sc->clientList = client->next;
            }
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    osSetIntMask(mask);
}


static void schedBroadcast(Sched *sc, void *msg) {
    OSScClient *cur;

    cur = sc->clientList;
    while (cur != NULL) {
        osSendMesg(cur->msgQ, msg, OS_MESG_NOBLOCK);
        cur = cur->next;
    }
}


static void schedAudioThread(Sched *sc) {
    OSMesg  msg = NULL;
    SCTask *task = NULL;
    SCTask *gfxTask = NULL;
    s32     yielded = 0;

    while (1) {
        osRecvMesg(&sc->audioTaskQ, (OSMesg *)&task, OS_MESG_BLOCK);
        osWritebackDCacheAll();
        yielded = 0;
        gfxTask = sc->curGfxTask;
        if (gfxTask != NULL) {
            osSpTaskYield();
            osRecvMesg(&sc->spDoneQ, &msg, OS_MESG_BLOCK);
            if (osSpTaskYielded(&gfxTask->list)) {
                yielded = 1;
            } else {
                yielded = 2;
            }
        }
        profStart(PROF_MUSIC, "MUSIC");
        sc->curAudioTask = task;
        osSpTaskLoad(&task->list);
        osSpTaskStartGo(&task->list);
        osRecvMesg(&sc->spDoneQ, &msg, OS_MESG_BLOCK);
        sc->curAudioTask = NULL;
        profStop(PROF_MUSIC);
        if (sc->waitingGfxTask != NULL) {
            osSendMesg(&sc->waitQ, (OSMesg)&msg, OS_MESG_BLOCK);
        }
        if (yielded == 1) {
            osSpTaskLoad(&gfxTask->list);
            osSpTaskStartGo(&gfxTask->list);
        } else if (yielded == 2) {
            osSendMesg(&sc->spDoneQ, (OSMesg)&msg, OS_MESG_BLOCK);
        }
        osSendMesg(task->msgQ, task->msg, OS_MESG_BLOCK);
    }
}


static void schedGfxThread(Sched *sc) {
    OSMesg  msg = NULL;
    SCTask *task;

    while (1) {
        osRecvMesg(&sc->gfxTaskQ, (OSMesg *)&task, OS_MESG_BLOCK);
        schedWaitFramebuffer(sc, task);
        if (sc->curAudioTask != NULL) {
            sc->waitingGfxTask = task;
            osRecvMesg(&sc->waitQ, &msg, OS_MESG_BLOCK);
            sc->waitingGfxTask = NULL;
        }
        sc->curGfxTask = task;
        osSpTaskLoad(&task->list);
        osSpTaskStartGo(&task->list);
        profStart(PROF_RSP, "RSP");
        profStart(PROF_RDP, "RDP");
        osRecvMesg(&sc->spDoneQ, &msg, OS_MESG_BLOCK);
        sc->curGfxTask = NULL;
        profStop(PROF_RSP);
        osRecvMesg(&sc->dpDoneQ, &msg, OS_MESG_BLOCK);
        profStop(PROF_RDP);
        if (sc->screenBlack != 0) {
            osViBlack(0);
            sc->screenBlack = 0;
        }
        if (task->flags & SC_SWAPBUFFER) {
            osViSwapBuffer(task->framebuffer);
        }
        osSendMesg(task->msgQ, task->msg, OS_MESG_BLOCK);
    }
}


static void schedWaitFramebuffer(Sched *sc, Fb *task) {
    s32 msg;
    QueueNode node;
    void *fb;

    msg = 0;
    fb = task->framebuffer;
    while (osViGetCurrentFramebuffer() == fb || osViGetNextFramebuffer() == fb) {
        schedAddClient(sc, &node, &sc->waitQ);
        osRecvMesg(&sc->waitQ, &msg, OS_MESG_BLOCK);
        schedRemoveClient(sc, &node);
    }
}


static void schedTimerLoop(Obj_80180024 *sc) {
    OSMesgQueue mq;
    OSMesg msgbuf[8];
    QueueNode node;
    OSTimer timer;
    s32 msg;
    Obj_80180024 *self;

    msg = 0;
    self = sc;
    osCreateMesgQueue(&mq, msgbuf, 8);
    schedAddClient(&gSched, &node, &mq);
    osSetTimer(&timer, 0, (osClockRate * 19667) / 1000000, &mq, (OSMesg)SCHED_TIMER_MSG);
    while (1) {
        osRecvMesg(&mq, (OSMesg *)&msg, OS_MESG_BLOCK);
        if (msg == SCHED_TIMER_MSG) {
            sSchedTimerCount[0]++;
            sSchedTimerCount[1]++;
            if (sSchedTimerCount[0] >= sFrameIntervalCur && gGfxTasksPending == 0) {
                sFrameIntervalCur = gFrameInterval;
                sSchedTimerCount[0] = 0;
                schedBroadcast(self, sSchedFrameMsg);
            } else if (gGfxTasksPending != 0 && sSchedTimerCount[0] >= sFrameIntervalCur) {
                sSchedTimerCount[0] = sFrameIntervalCur - 1;
            }
            if (sSchedTimerCount[1] >= 3) {
                sSchedTimerCount[1] = 0;
                schedBroadcast(self, self);
            }
        }
    }
}


