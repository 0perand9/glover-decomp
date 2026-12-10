/*
 * audiomgr.c: the audio manager, the SDK sample audio manager (audiomgr.c)
 * function for function, with a choice of cartridge or 64DD ROM for the
 * sample DMA and the buffer count, buffer length and field rate as
 * parameters.
 *
 * amCreateAudioMgr (called by sndInit) sets up the DMA buffers, the
 * synthesizer (synInit) and the manager thread, amMain. amMain is a
 * scheduler client: on each retrace message amHandleFrameMsg builds an audio
 * frame (alAudioFrame, which runs the sequencer) and hands the task to the
 * scheduler's audio queue. amDma / amDmaNew are the synthesizer's DMA
 * callback, amClearDma frees buffers not used for a frame.
 *
 * Main records: AMAudioMgr (gAudioMgr: the command lists, the four
 * AudioInfo frames, the thread and its queues), AMDMABuffer / AMDMAState
 * (the sample DMA cache).
 *
 * Built by IDO 7.1 -O2 -mips2 (notes/IDO_AUDIO.md). Matching notes:
 * notes/matching/audiomgr.md.
 */
#include "common.h"
#include "libaudio/synthInternals.h"
#include "PR/os_message.h"
#include "audiomgr.h"
#include "sequencer.h"
#include "synth.h"


#define TRUE 1
#define FALSE 0
#define OS_MESG_NOBLOCK 0
#define OS_MESG_BLOCK 1

/* The scheduler's messages (src/game/sched.c: retraceMsg 1, prenmiMsg 3),
 * the done message the audio task returns, and the sample's quit message. */
#define OS_SC_RETRACE_MSG 1
#define OS_SC_DONE_MSG    2
#define OS_SC_PRE_NMI_MSG 3
#define QUIT_MSG          10

#define M_AUDTASK          2
#define SP_UCODE_DATA_SIZE 0x800

/* A sample address whose top byte is 0xFF is in the 64DD's ROM, at this
 * offset. */
#define DRIVE_ADDR     0xFF000000
#define DRIVE_ROM_BASE 0x140000

/* An OSThread (0x1B0 bytes: the record's queues follow it). This file only
 * takes its address. */
typedef struct {
    u8 pad[0x1B0];
} AMThread;

typedef struct {
    /* 0x00 */ u16 type;
    /* 0x02 */ u8  pri;
    /* 0x03 */ u8  status;
    /* 0x04 */ OSMesgQueue *retQueue;
    /* 0x08 */ void *dramAddr;
    /* 0x0C */ u32 devAddr;
    /* 0x10 */ u32 size;
    /* 0x14 */ void *piHandle;
} AMIoMesg;

typedef struct {
    /* 0x00 */ u32 type;
    /* 0x04 */ u32 flags;
    /* 0x08 */ u64 *ucode_boot;
    /* 0x0C */ u32 ucode_boot_size;
    /* 0x10 */ u64 *ucode;
    /* 0x14 */ u32 ucode_size;
    /* 0x18 */ u64 *ucode_data;
    /* 0x1C */ u32 ucode_data_size;
    /* 0x20 */ u64 *dram_stack;
    /* 0x24 */ u32 dram_stack_size;
    /* 0x28 */ u64 *output_buff;
    /* 0x2C */ u64 *output_buff_size;
    /* 0x30 */ u64 *data_ptr;
    /* 0x34 */ u32 data_size;
    /* 0x38 */ u64 *yield_data_ptr;
    /* 0x3C */ u32 yield_data_size;
} AMTask;

typedef struct AMScTask {
    /* 0x00 */ struct AMScTask *next;
    /* 0x04 */ u32 state;
    /* 0x08 */ u32 flags;
    /* 0x0C */ void *framebuffer;
    /* 0x10 */ AMTask list;
    /* 0x50 */ OSMesgQueue *msgQ;
    /* 0x54 */ OSMesg msg;
} AMScTask;

struct AudioInfo;

typedef struct {
    /* 0x00 */ s16 type;
    /* 0x04 */ struct AudioInfo *info;
} AMDoneMsg;

typedef struct AudioInfo {
    /* 0x00 */ s16 *data;
    /* 0x04 */ s16 frameSamples;
    /* 0x08 */ AMScTask task;
    /* 0x60 */ AMDoneMsg msg;
} AudioInfo;

typedef struct {
    /* 0x000 */ Acmd *ACMDList[2];
    /* 0x008 */ AudioInfo *audioInfo[4];
    /* 0x018 */ AMThread thread;
    /* 0x1C8 */ OSMesgQueue audioFrameMsgQ;
    /* 0x1E0 */ OSMesg audioFrameMsgBuf[8];
    /* 0x200 */ OSMesgQueue audioReplyMsgQ;
    /* 0x218 */ OSMesg audioReplyMsgBuf[8];
} AMAudioMgr;

typedef struct {
    /* 0x00 */ ALLink node;
    /* 0x08 */ u32 startAddr;
    /* 0x0C */ u32 lastFrame;
    /* 0x10 */ char *ptr;
} AMDMABuffer;

typedef struct {
    /* 0x00 */ u8 initialized;
    /* 0x04 */ AMDMABuffer *firstUsed;
    /* 0x08 */ AMDMABuffer *firstFree;
} AMDMAState;

AMAudioMgr gAudioMgr;
ALGlobals gAudioGlobals;
u64 gAudioMgrStack[0x2000 / sizeof(u64)];
AMDMAState gAudioDmaState;
u32 gAudioMinFrameSize;
u32 gAudioFrameSize;
u32 gAudioMaxFrameSize;
u32 gAudioMaxRspCmds;
OSMesgQueue gAudioDmaMesgQ;
void *gAudioSched;
AMDMABuffer *gAudioDmaBuffs;
AMIoMesg *gAudioDmaIoMesgBuf;
OSMesg *gAudioDmaMesgBuf;
s32 gAudioDmaBufLen;
s32 gAudioExtraSamples;
void *gAudioCartHandle;
void *gAudioDriveHandle;
u32 gAudioFrameCount = 0;
u32 gAudioNextDma = 0;
u32 gAudioCurAcmdList = 0;
s32 gAudioMgrStarted = FALSE;
AudioInfo *gAudioLastInfo = NULL;
extern u64 aspMainTextStart[];
extern u64 aspMainDataStart[];
extern u64 rspbootTextStart[];
extern u64 rspbootTextEnd[];

extern void *osCartRomInit(void);
extern void *osDriveRomInit(void);
extern s32 osAiSetFrequency(u32);
extern u32 osAiGetLength(void);
extern s32 osAiSetNextBuffer(void *, u32);
extern u32 osVirtualToPhysical(void *);
extern s32 osEPiStartDma(void *, AMIoMesg *, s32);

extern OSMesgQueue *schedGetAudioTaskQ(void *);
extern void schedAddClient(void *, void *, OSMesgQueue *);

void amMain(void *arg);
s32 amHandleFrameMsg(AudioInfo *info, AudioInfo *lastInfo);
void amHandleDoneMsg(AudioInfo *info);
s32 amDma(s32 addr, s32 len, void *state);
ALDMANew amDmaNew(AMDMAState **state);
void amClearDma(void);

void amCreateAudioMgr(void *sched, ALSynConfig *c, OSPri pri, AMConfig *amc, s32 numBuffers, s32 bufferLength, s32 rate) {
    f32 fsize;
    /* Unsigned: notes/matching/audiomgr.md. */
    u32 i;

    gAudioCartHandle = osCartRomInit();
    gAudioDriveHandle = osDriveRomInit();
    gAudioSched = sched;
    gAudioDmaBufLen = bufferLength;
    gAudioDmaState.initialized = FALSE;
    if (amc->outputRate < 22050) {
        gAudioExtraSamples = 80;
    } else {
        gAudioExtraSamples = 240;
    }
    c->dmaproc = (ALDMANew)amDmaNew;
    c->outputRate = osAiSetFrequency(amc->outputRate);

    gAudioDmaBuffs = alHeapAlloc(c->heap, 1, numBuffers * sizeof(AMDMABuffer));
    gAudioDmaIoMesgBuf = alHeapAlloc(c->heap, 1, numBuffers * 2 * sizeof(AMIoMesg));
    gAudioDmaMesgBuf = alHeapAlloc(c->heap, 1, numBuffers * 2 * sizeof(OSMesg));

    fsize = (f32)amc->framesPerField * c->outputRate / (f32)rate;
    gAudioFrameSize = (s32)fsize;
    if (gAudioFrameSize < fsize) {
        gAudioFrameSize++;
    }
    if (gAudioFrameSize & 0xF) {
        gAudioFrameSize = (gAudioFrameSize & ~0xF) + 0x10;
    }
    gAudioMinFrameSize = gAudioFrameSize - 0x10;
    gAudioMaxFrameSize = gAudioExtraSamples + gAudioFrameSize + 0x10;

    synInit(&gAudioGlobals, c);

    gAudioDmaBuffs[0].node.prev = NULL;
    gAudioDmaBuffs[0].node.next = NULL;
    for (i = 0; i < numBuffers - 1; i++) {
        alLink(&gAudioDmaBuffs[i + 1].node, &gAudioDmaBuffs[i].node);
        gAudioDmaBuffs[i].ptr = alHeapAlloc(c->heap, 1, bufferLength);
    }
    gAudioDmaBuffs[i].ptr = alHeapAlloc(c->heap, 1, bufferLength);

    for (i = 0; i < 2; i++) {
        gAudioMgr.ACMDList[i] = alHeapAlloc(c->heap, 1, amc->maxACMDSize * sizeof(Acmd));
    }
    gAudioMaxRspCmds = amc->maxACMDSize;

    for (i = 0; i < 4; i++) {
        gAudioMgr.audioInfo[i] = alHeapAlloc(c->heap, 1, sizeof(AudioInfo));
        gAudioMgr.audioInfo[i]->msg.type = OS_SC_DONE_MSG;
        gAudioMgr.audioInfo[i]->msg.info = gAudioMgr.audioInfo[i];
        gAudioMgr.audioInfo[i]->data = alHeapAlloc(c->heap, 1, gAudioMaxFrameSize * 4);
    }

    osCreateMesgQueue(&gAudioMgr.audioReplyMsgQ, gAudioMgr.audioReplyMsgBuf, 8);
    osCreateMesgQueue(&gAudioMgr.audioFrameMsgQ, gAudioMgr.audioFrameMsgBuf, 8);
    osCreateMesgQueue(&gAudioDmaMesgQ, gAudioDmaMesgBuf, numBuffers * 2);
    if (!gAudioMgrStarted) {
        osCreateThread((struct OSThread_s *)&gAudioMgr.thread, 3, amMain, NULL, gAudioMgrStack + 0x2000 / sizeof(u64), pri);
    }
    osStartThread((struct OSThread_s *)&gAudioMgr.thread);
    gAudioMgrStarted = TRUE;
}

void amMain(void *arg) {
    /* Unsigned: notes/matching/audiomgr.md. */
    u32 done = FALSE;
    AMDoneMsg *msg;
    u8 client[8];

    schedAddClient(gAudioSched, client, &gAudioMgr.audioFrameMsgQ);
    while (!done) {
        osRecvMesg(&gAudioMgr.audioFrameMsgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
        osRecvMesg(&gAudioMgr.audioFrameMsgQ, NULL, OS_MESG_NOBLOCK);
        switch (msg->type) {
            case OS_SC_RETRACE_MSG:
                if (amHandleFrameMsg(gAudioMgr.audioInfo[gAudioFrameCount % 4], gAudioLastInfo)) {
                    osRecvMesg(&gAudioMgr.audioReplyMsgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
                    amHandleDoneMsg(msg->info);
                    gAudioLastInfo = msg->info;
                }
                break;
            case OS_SC_PRE_NMI_MSG:
                break;
            case QUIT_MSG:
                done = TRUE;
                break;
        }
    }
    alClose(&gAudioGlobals);
}

s32 amHandleFrameMsg(AudioInfo *info, AudioInfo *lastInfo) {
    s16 *audioPtr;
    Acmd *cmdp;
    s32 cmdLen;
    AMScTask *t;

    amClearDma();
    audioPtr = (s16 *)osVirtualToPhysical(info->data);
    if (lastInfo != NULL) {
        osAiSetNextBuffer(lastInfo->data, lastInfo->frameSamples << 2);
    }
    info->frameSamples = (gAudioFrameSize - (osAiGetLength() >> 2) + gAudioExtraSamples + 0x10) & 0xFFF0;
    if ((u32)info->frameSamples < gAudioMinFrameSize) {
        info->frameSamples = gAudioMinFrameSize;
    }
    cmdp = alAudioFrame(gAudioMgr.ACMDList[gAudioCurAcmdList], &cmdLen, audioPtr, info->frameSamples);
    if (cmdLen == 0) {
        return FALSE;
    }
    t = &info->task;
    t->next = NULL;
    t->msgQ = &gAudioMgr.audioReplyMsgQ;
    t->msg = &info->msg;
    t->list.data_ptr = (u64 *)gAudioMgr.ACMDList[gAudioCurAcmdList];
    t->list.data_size = (cmdp - gAudioMgr.ACMDList[gAudioCurAcmdList]) * sizeof(Acmd);
    t->list.type = M_AUDTASK;
    t->list.ucode_boot = rspbootTextStart;
    t->list.ucode_boot_size = (u32)rspbootTextEnd - (u32)rspbootTextStart;
    t->list.flags = 0;
    t->list.ucode = aspMainTextStart;
    t->list.ucode_data = aspMainDataStart;
    t->list.ucode_data_size = SP_UCODE_DATA_SIZE;
    t->list.dram_stack = NULL;
    t->list.dram_stack_size = 0;
    t->list.output_buff = NULL;
    t->list.output_buff_size = NULL;
    t->list.yield_data_ptr = NULL;
    t->list.yield_data_size = 0;
    osSendMesg(schedGetAudioTaskQ(gAudioSched), t, OS_MESG_BLOCK);
    gAudioCurAcmdList ^= 1;
    return TRUE;
}

/* firstTime is function-local static: notes/matching/audiomgr.md. */
void amHandleDoneMsg(AudioInfo *info) {
    static s32 firstTime = TRUE;

    if ((osAiGetLength() >> 2) == 0 && firstTime == FALSE) {
        firstTime = FALSE;
    }
}

s32 amDma(s32 addr, s32 len, void *state) {
    void *foundBuffer;
    s32 delta;
    s32 addrEnd;
    s32 buffEnd;
    AMDMABuffer *dmaPtr;
    AMDMABuffer *lastDmaPtr;
    void *handle;
    AMIoMesg *iomsg;

    if ((addr & DRIVE_ADDR) == DRIVE_ADDR) {
        handle = gAudioDriveHandle;
        addr = (addr & 0xFFFFFF) + DRIVE_ROM_BASE;
    } else {
        if (gSndFlags & 1) {
            return osVirtualToPhysical((void *)addr);
        }
        handle = gAudioCartHandle;
    }

    lastDmaPtr = NULL;
    dmaPtr = gAudioDmaState.firstUsed;
    addrEnd = addr + len;
    while (dmaPtr != NULL) {
        buffEnd = dmaPtr->startAddr + gAudioDmaBufLen;
        if (dmaPtr->startAddr > addr) {
            break;
        } else if (addrEnd <= buffEnd) {
            dmaPtr->lastFrame = gAudioFrameCount;
            foundBuffer = dmaPtr->ptr + addr - dmaPtr->startAddr;
            return osVirtualToPhysical(foundBuffer);
        }
        lastDmaPtr = dmaPtr;
        dmaPtr = (AMDMABuffer *)dmaPtr->node.next;
    }

    dmaPtr = gAudioDmaState.firstFree;
    if (dmaPtr == NULL) {
        return osVirtualToPhysical(gAudioDmaState.firstUsed);
    }
    gAudioDmaState.firstFree = (AMDMABuffer *)dmaPtr->node.next;
    alUnlink(&dmaPtr->node);
    if (lastDmaPtr != NULL) {
        alLink(&dmaPtr->node, &lastDmaPtr->node);
    } else if (gAudioDmaState.firstUsed != NULL) {
        lastDmaPtr = gAudioDmaState.firstUsed;
        gAudioDmaState.firstUsed = dmaPtr;
        dmaPtr->node.next = &lastDmaPtr->node;
        dmaPtr->node.prev = NULL;
        lastDmaPtr->node.prev = &dmaPtr->node;
    } else {
        gAudioDmaState.firstUsed = dmaPtr;
        dmaPtr->node.next = NULL;
        dmaPtr->node.prev = NULL;
    }

    foundBuffer = dmaPtr->ptr;
    delta = addr & 1;
    addr -= delta;
    dmaPtr->startAddr = addr;
    dmaPtr->lastFrame = gAudioFrameCount;

    iomsg = &gAudioDmaIoMesgBuf[gAudioNextDma++];
    iomsg->pri = 0;
    iomsg->retQueue = &gAudioDmaMesgQ;
    iomsg->dramAddr = foundBuffer;
    iomsg->devAddr = addr;
    iomsg->size = gAudioDmaBufLen;
    osEPiStartDma(handle, iomsg, 0);
    return osVirtualToPhysical(foundBuffer) + delta;
}

ALDMANew amDmaNew(AMDMAState **state) {
    if (!gAudioDmaState.initialized) {
        gAudioDmaState.firstUsed = NULL;
        gAudioDmaState.firstFree = gAudioDmaBuffs;
        gAudioDmaState.initialized = TRUE;
    }
    *state = &gAudioDmaState;
    return (ALDMANew)amDma;
}

void amClearDma(void) {
    u32 i;
    AMIoMesg *iomsg;
    AMDMABuffer *dmaPtr;
    AMDMABuffer *nextPtr;

    for (i = 0; i < gAudioNextDma; i++) {
        osRecvMesg(&gAudioDmaMesgQ, (OSMesg *)&iomsg, OS_MESG_NOBLOCK);
    }

    dmaPtr = gAudioDmaState.firstUsed;
    while (dmaPtr != NULL) {
        nextPtr = (AMDMABuffer *)dmaPtr->node.next;
        if (dmaPtr->lastFrame + 1 < gAudioFrameCount) {
            if (gAudioDmaState.firstUsed == dmaPtr) {
                gAudioDmaState.firstUsed = (AMDMABuffer *)dmaPtr->node.next;
            }
            alUnlink(&dmaPtr->node);
            if (gAudioDmaState.firstFree != NULL) {
                alLink(&dmaPtr->node, &gAudioDmaState.firstFree->node);
            } else {
                gAudioDmaState.firstFree = dmaPtr;
                dmaPtr->node.next = NULL;
                dmaPtr->node.prev = NULL;
            }
        }
        dmaPtr = nextPtr;
    }

    gAudioNextDma = 0;
    gAudioFrameCount++;
}
