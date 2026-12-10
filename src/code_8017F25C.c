/* The head of this object's .rodata run (run 32): the unreferenced
 * "$Revision:" pair every source file in this ROM emits, as the two `#ident`
 * lines it came from (see src/code_8010E0D0.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"


typedef struct { u8 unk00[0x50]; } ModeEntry;

typedef struct {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
} ModeInfo;

typedef struct GameCtx {
    /* 0x000 */ s16 unk000;
    /* 0x002 */ s16 unk002;
    /* 0x004 */ u8  unk004[0x18];
    /* 0x01C */ u8  unk01C[0x20];
    /* 0x03C */ u8  unk03C[0x18];
    /* 0x054 */ u8  unk054[0x20];
    /* 0x074 */ u8  unk074[0x18];
    /* 0x08C */ u8  unk08C[0x20];
    /* 0x0AC */ u8  unk0AC[0x18];
    /* 0x0C4 */ u8  unk0C4[0x20];
    /* 0x0E4 */ u8  unk0E4[0x18];
    /* 0x0FC */ u8  unk0FC[0x20];
    /* 0x11C */ u8  unk11C[0x18];
    /* 0x134 */ u8  unk134[0x24];
    /* 0x158 */ u8  unk158[0x1B0];
    /* 0x308 */ u8  unk308[0x1B0];
    /* 0x4B8 */ u8  unk4B8[0x1B0];
    /* 0x668 */ s32 unk668;
    /* 0x66C */ s32 unk66C;
    /* 0x670 */ s32 unk670;
    /* 0x674 */ s32 unk674;
    /* 0x678 */ s32 unk678;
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

typedef struct Sched {
    /* 0x000 */ u8           pad000[0x4];
    /* 0x004 */ OSMesgQueue  unk004;
    /* 0x01C */ OSMesg       unk01C[8];
    /* 0x03C */ OSMesgQueue  unk03C;
    /* 0x054 */ OSMesg       unk054[8];
    /* 0x074 */ OSMesgQueue  unk074;
    /* 0x08C */ OSMesg       unk08C[8];
    /* 0x0AC */ OSMesgQueue  unk0AC;
    /* 0x0C4 */ OSMesg       unk0C4[8];
    /* 0x0E4 */ OSMesgQueue  unk0E4;
    /* 0x0FC */ OSMesg       unk0FC[8];
    /* 0x11C */ OSMesgQueue  unk11C;
    /* 0x134 */ OSMesg       unk134[8];
    /* 0x154 */ u8           pad154[0x668 - 0x154];
    /* 0x668 */ OSScClient  *clientList;
    /* 0x66C */ SCTask      *unk66C;
    /* 0x670 */ SCTask      *unk670;
    /* 0x674 */ SCTask      *unk674;
    /* 0x678 */ s32          unk678;
} Sched;




typedef struct QueueNode {
    /* 0x00 */ struct QueueNode *next;
    /* 0x04 */ void *queue;
} QueueNode;

typedef struct {
    u8 pad00[0xC];
    void *unk0C;
} Fb;

typedef struct Obj_80180024 {
    u8 pad00[0x668];
    QueueNode *unk668;
} Obj_80180024;

extern Obj_80180024 gSched;

/* THIS OBJECT'S UNINITIALISED GLOBALS (part): its .bss from 0x80292C10 to
 * 0x80296C30, in the order they are defined here (first declarations;
 * COMM_IN_ORDER keeps it; include/variables.h declares none of them).
 * notes/DATA_HIGH_EXTENTS.md has the extent.
 *  - D_80292C10, a byte, is also the top of the third thread's stack, which
 *    lies below it; that stack's base, and so its size, is not shown, and it
 *    is not defined here.
 *  - D_80292C18 is the 0x14-byte mode record schedTimerLoop copies in and
 *    out; 8 bytes or more, so on 8 behind the byte.
 *  - D_80292C30 and D_80294C30 are the second and first threads' stacks,
 *    0x2000 bytes each: each thread is given the end of its own, which is the
 *    next variable's address (0x80294C30, 0x80296C30). */
u8  D_80292C10;
u8  D_80292C18[0x14];
u64 D_80292C30[0x2000 / sizeof(u64)];
u64 D_80294C30[0x2000 / sizeof(u64)];
extern ModeEntry D_801F4790[];
extern ModeEntry D_801F47B8[];
extern void osViSetMode(void *arg0);
/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern void memcpy(void *dst, void *src, s32 len);
/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFC90,
 * 0x801EFCA0), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout; the byte at 0x801EFC93
 * is cc1's `.align 2` ahead of the array.
 *
 * A countdown (0x14 when armed), the current interval and the interval it
 * is reset to, which seven other files set to 2 or 3 (include/variables.h
 * declares D_801EFC92). */
u8 D_801EFC90 = 0;
u8 D_801EFC91 = 2;
u8 D_801EFC92 = 2;
/* Handed to schedBroadcast as its record. Four bytes by extent. */
u8 D_801EFC94[4] = { 0, 9, 0, 11 };
/* Two pairs of frame counters, the second pair for the other mode. */
s16 D_801EFC98[2] = { 0, 0 };
s16 D_801EFC9C[2] = { 0, 0 };
extern u8  gMainThread[];
extern u8  D_80200168[];
extern void func_801C0B70(void *arg0, s32 arg1);
extern s32 osSetIntMask(s32 arg0);
extern void osWritebackDCacheAll(void);
extern void osSpTaskYield(void);
extern s32  osSpTaskYielded(OSTask *tp);
extern void osSpTaskLoad(OSTask *tp);
extern void osSpTaskStartGo(OSTask *tp);
extern void profStart(s32 id, char *name);
extern void profStop(s32 id);




/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void schedSetRetraceCount(GameCtx *ctx, u8 arg1);
void schedCreate(GameCtx *ctx, u8 arg1, u8 arg2);
void *schedGetAudioTaskQ(void *arg0);
void schedEventThread(void *arg0);
void schedAddClient(Sched *arg0, OSScClient *arg1, OSMesgQueue *arg2);
void schedRemoveClient(Sched *arg0, OSScClient *arg1);
void schedBroadcast(Sched *arg0, void *arg1);
void schedAudioThread(Sched *sc);
void schedGfxThread(Sched *sc);
void schedWaitFramebuffer(Sched *arg0, Fb *arg1);
void schedTimerLoop(Obj_80180024 *arg0);

/* This object's head was corrected from 0x8017F25C (12 mod 16, which no
 * object start in this ROM is) down to 0x8017F200, so schedSetRetraceCount is this
 * object's FIRST function.  The mechanism is the optimisation level:
 * schedSetRetraceCount builds an -O0 frame pointer (`addu $fp,$sp,$zero`) and the
 * function ending at 0x8017F1F8 below it does not, holding $s0-$s3 and
 * $f20/$f21 across calls instead.  0x03A0F021 occurs 12 times in this object
 * and not once in 0x8015C350-0x8017F200.  See glover.yaml and
 * notes/MAIN1D_CARVE.md. */
void schedSetRetraceCount(GameCtx *ctx, u8 arg1) {
    osViSetEvent(ctx->unk074, 0x29A, arg1);
}

void schedCreate(GameCtx *ctx, u8 arg1, u8 arg2) {
    ModeInfo sp20;
    s16 sp38;
    s16 sp3A;
    f32 sp3C;

    sp38 = 0x3C;
    sp3A = 0x258;
    sp3C = 0.88f;

    ctx->unk66C = 0;
    ctx->unk670 = 0;
    ctx->unk674 = 0;
    ctx->unk668 = 0;
    ctx->unk678 = 1;
    ctx->unk000 = 1;
    ctx->unk002 = 3;

    osCreateMesgQueue(ctx->unk074, ctx->unk08C, 8);
    osCreateMesgQueue(ctx->unk0AC, ctx->unk0C4, 8);
    osCreateMesgQueue(ctx->unk0E4, ctx->unk0FC, 8);
    osCreateMesgQueue(ctx->unk03C, ctx->unk054, 8);
    osCreateMesgQueue(ctx->unk004, ctx->unk01C, 8);
    osCreateMesgQueue(ctx->unk11C, ctx->unk134, 8);

    osCreateViManager(0xFE);
    osViSetMode(&D_801F4790[arg1]);
    osViBlack(1);

    if (D_80000300 == 0) {
        memcpy(&sp20, &D_801F47B8[arg1], 0x14);
        memcpy(D_80292C18, &D_801F47B8[arg1], 0x14);
        sp20.unk08 = (sp38 << 16) + sp3A;
        memcpy(&D_801F47B8[arg1], &sp20, 0x14);
        osViSetYScale(sp3C);
        D_80292C10 = arg1;
    }

    osViSetEvent(ctx->unk074, 0x29A, arg2);
    osSetEventMesg(4, ctx->unk0AC, 0x29B);
    osSetEventMesg(9, ctx->unk0E4, 0x29C);
    osSetEventMesg(0xE, ctx->unk074, 0x29D);

    osCreateThread(ctx->unk158, 0x13, schedEventThread, ctx, D_80294C30 + 0x2000 / sizeof(u64), 0x78);
    osStartThread(ctx->unk158);
    osCreateThread(ctx->unk308, 0x12, schedAudioThread, ctx, D_80292C30 + 0x2000 / sizeof(u64), 0x6E);
    osStartThread(ctx->unk308);
    osCreateThread(ctx->unk4B8, 0x11, schedGfxThread, ctx, &D_80292C10, 0x64);
    osStartThread(ctx->unk4B8);
}

void *schedGetAudioTaskQ(void *arg0) {
    return (void *)((u8 *)arg0 + 4);
}


void *schedGetGfxTaskQ(void *arg0) {
    return (void *)((u8 *)arg0 + 0x3C);
}


void schedEventThread(void *arg0) {
    s32 msg = 0;

    while (1) {
        osRecvMesg((u8 *)arg0 + 0x74, &msg, 1);
        switch (msg) {
        case 0x29A:
            D_801EFC98[0]++;
            D_801EFC98[1]++;
            if (D_801EFC98[0] >= D_801EFC91 && D_801EC7C8 == 0) {
                D_801EFC91 = D_801EFC92;
                D_801EFC98[0] = 0;
                schedBroadcast(arg0, D_801EFC94);
            } else if (D_801EC7C8 != 0 && D_801EFC98[0] >= D_801EFC91) {
                D_801EFC98[0] = D_801EFC91 - 1;
            }
            if (D_801EFC98[1] >= 3) {
                D_801EFC98[1] = 0;
                schedBroadcast(arg0, arg0);
            }
            if (D_801EFC90 != 0) {
                D_801EFC90--;
                if (D_801EFC90 < 8) {
                    D_8028D7E8.alpha = 0xFF;
                    gGameState[0].unk0C = 0x12C;
                }
                if (D_801EFC90 == 0) {
                    osStopThread(gMainThread);
                    osStopThread(gGraphicsThread);
                    osStopThread(gControllerThread);
                    osStopThread(D_80200168);
                    if (D_80000300 == 0) {
                        memcpy(&D_801F47B8[D_80292C10], D_80292C18, 0x14);
                        osViSetYScale(1.0f);
                    }
                }
            }
            break;
        case 0x29D:
            schedBroadcast(arg0, (u8 *)arg0 + 2);
            func_801C0B70(D_80290420.handle, 0x14);
            D_801EFC90 = 0x14;
            screenFadeOut();
            break;
        }
    }
}





void schedAddClient(Sched *arg0, OSScClient *arg1, OSMesgQueue *arg2) {
    s32 mask;

    mask = osSetIntMask(1);
    arg1->msgQ = arg2;
    arg1->next = arg0->clientList;
    arg0->clientList = arg1;
    osSetIntMask(mask);
}

void schedRemoveClient(Sched *arg0, OSScClient *arg1) {
    OSScClient *cur;
    OSScClient *prev;
    s32 mask;

    cur = arg0->clientList;
    prev = NULL;
    mask = osSetIntMask(1);
    while (cur != NULL) {
        if (cur == arg1) {
            if (prev != NULL) {
                prev->next = arg1->next;
            } else {
                arg0->clientList = arg1->next;
            }
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    osSetIntMask(mask);
}


void schedBroadcast(Sched *arg0, void *arg1) {
    OSScClient *cur;

    cur = arg0->clientList;
    while (cur != NULL) {
        osSendMesg(cur->msgQ, arg1, 0);
        cur = cur->next;
    }
}


void schedAudioThread(Sched *sc) {
    OSMesg  sp10 = NULL;
    SCTask *sp14 = NULL;
    SCTask *sp18 = NULL;
    s32     sp1C = 0;

    while (1) {
        osRecvMesg(&sc->unk004, (OSMesg *)&sp14, 1);
        osWritebackDCacheAll();
        sp1C = 0;
        sp18 = sc->unk66C;
        if (sp18 != NULL) {
            osSpTaskYield();
            osRecvMesg(&sc->unk0AC, &sp10, 1);
            if (osSpTaskYielded(&sp18->list)) {
                sp1C = 1;
            } else {
                sp1C = 2;
            }
        }
        profStart(7, "MUSIC");
        sc->unk670 = sp14;
        osSpTaskLoad(&sp14->list);
        osSpTaskStartGo(&sp14->list);
        osRecvMesg(&sc->unk0AC, &sp10, 1);
        sc->unk670 = NULL;
        profStop(7);
        if (sc->unk674 != NULL) {
            osSendMesg(&sc->unk11C, (OSMesg)&sp10, 1);
        }
        if (sp1C == 1) {
            osSpTaskLoad(&sp18->list);
            osSpTaskStartGo(&sp18->list);
        } else if (sp1C == 2) {
            osSendMesg(&sc->unk0AC, (OSMesg)&sp10, 1);
        }
        osSendMesg(sp14->msgQ, sp14->msg, 1);
    }
}




void schedGfxThread(Sched *sc) {
    OSMesg  sp10 = NULL;
    SCTask *sp14;

    while (1) {
        osRecvMesg(&sc->unk03C, (OSMesg *)&sp14, 1);
        schedWaitFramebuffer(sc, sp14);
        if (sc->unk670 != NULL) {
            sc->unk674 = sp14;
            osRecvMesg(&sc->unk11C, &sp10, 1);
            sc->unk674 = NULL;
        }
        sc->unk66C = sp14;
        osSpTaskLoad(&sp14->list);
        osSpTaskStartGo(&sp14->list);
        profStart(8, "RSP");
        profStart(9, "RDP");
        osRecvMesg(&sc->unk0AC, &sp10, 1);
        sc->unk66C = NULL;
        profStop(8);
        osRecvMesg(&sc->unk0E4, &sp10, 1);
        profStop(9);
        if (sc->unk678 != 0) {
            osViBlack(0);
            sc->unk678 = 0;
        }
        if (sp14->flags & 0x40) {
            osViSwapBuffer(sp14->framebuffer);
        }
        osSendMesg(sp14->msgQ, sp14->msg, 1);
    }
}




void schedWaitFramebuffer(Sched *arg0, Fb *arg1) {
    s32 msg;
    QueueNode node;
    void *fb;

    msg = 0;
    fb = arg1->unk0C;
    while (osViGetCurrentFramebuffer() == fb || osViGetNextFramebuffer() == fb) {
        schedAddClient(arg0, &node, &arg0->unk11C);
        osRecvMesg(&arg0->unk11C, &msg, 1);
        schedRemoveClient(arg0, &node);
    }
}


void schedTimerLoop(Obj_80180024 *arg0) {
    OSMesgQueue mq;
    OSMesg msgbuf[8];
    QueueNode node;
    OSTimer timer;
    s32 msg;
    Obj_80180024 *self;

    msg = 0;
    self = arg0;
    osCreateMesgQueue(&mq, msgbuf, 8);
    schedAddClient(&gSched, &node, &mq);
    osSetTimer(&timer, 0, (D_801F43D0 * 19667) / 1000000, &mq, (OSMesg)10);
    while (1) {
        osRecvMesg(&mq, (OSMesg *)&msg, 1);
        if (msg == 10) {
            D_801EFC9C[0]++;
            D_801EFC9C[1]++;
            if (D_801EFC9C[0] >= D_801EFC91 && D_801EC7C8 == 0) {
                D_801EFC91 = D_801EFC92;
                D_801EFC9C[0] = 0;
                schedBroadcast(self, D_801EFC94);
            } else if (D_801EC7C8 != 0 && D_801EFC9C[0] >= D_801EFC91) {
                D_801EFC9C[0] = D_801EFC91 - 1;
            }
            if (D_801EFC9C[1] >= 3) {
                D_801EFC9C[1] = 0;
                schedBroadcast(self, self);
            }
        }
    }
}





