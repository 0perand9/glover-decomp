#include "common.h"
#include "libaudio/synthInternals.h"
#include "PR/os_message.h"
#include "audiomgr.h"

/* IDO-COMPILED AUDIO OBJECT 2 of 3: vram [0x801C2C10, 0x801C3710), 7
 * functions in [0x801C2C10, 0x801C3708) and then IDO's padding of .text to
 * 16 bytes. Lower seam pad-proved: two zero words after sndSetFlags's spent
 * delay slot.
 *
 * The audio manager. amCreateAudioMgr creates it: osCreateMesgQueue,
 * osCreateThread/osStartThread, alHeapDBAlloc, osAiSetFrequency,
 * osCartRomInit and osDriveRomInit in one function. amHandleFrameMsg is the
 * per-frame AI feed (osAiGetLength, osVirtualToPhysical, osAiSetNextBuffer,
 * osSendMesg). The shape is that of the SDK sample audio manager that many
 * games copied, extended with a choice of cartridge or 64DD ROM for the
 * sample DMA (amDma) and with the buffer count, buffer length and
 * field rate as parameters; the names are not recovered here.
 *
 * amHandleDoneMsg's flag is a function-local static: that is the only form
 * IDO addresses with a fresh lui at the load and at the store (a file-scope
 * static or an extern shares one address register, 12/16).
 *
 * IDO 7.1 -O2 -mips2, like the object below it (Makefile, IDO_TUS;
 * notes/IDO_AUDIO.md).
 */

#define TRUE 1
#define FALSE 0
#define OS_MESG_NOBLOCK 0
#define OS_MESG_BLOCK 1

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
extern s32 gSndFlags;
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
extern void synInit(ALGlobals *, ALSynConfig *);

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
    /* Unsigned: the DMA-buffer loop's entry test is `beqz` on numBuffers - 1,
     * where an s32 counter gives `blez`. */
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
        gAudioMgr.audioInfo[i]->msg.type = 2;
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
    /* Unsigned: with s32, IDO reuses the 1 it keeps in $s4 for OS_MESG_BLOCK
     * (`move $s2,$s4`); the ROM sets it with its own `li $s2,1`. */
    u32 done = FALSE;
    AMDoneMsg *msg;
    u8 client[8];

    schedAddClient(gAudioSched, client, &gAudioMgr.audioFrameMsgQ);
    while (!done) {
        osRecvMesg(&gAudioMgr.audioFrameMsgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
        osRecvMesg(&gAudioMgr.audioFrameMsgQ, NULL, OS_MESG_NOBLOCK);
        switch (msg->type) {
            case 1:
                if (amHandleFrameMsg(gAudioMgr.audioInfo[gAudioFrameCount % 4], gAudioLastInfo)) {
                    osRecvMesg(&gAudioMgr.audioReplyMsgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
                    amHandleDoneMsg(msg->info);
                    gAudioLastInfo = msg->info;
                }
                break;
            case 3:
                break;
            case 10:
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
    t->list.type = 2;
    t->list.ucode_boot = rspbootTextStart;
    t->list.ucode_boot_size = (u32)rspbootTextEnd - (u32)rspbootTextStart;
    t->list.flags = 0;
    t->list.ucode = aspMainTextStart;
    t->list.ucode_data = aspMainDataStart;
    t->list.ucode_data_size = 0x800;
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

void amHandleDoneMsg(AudioInfo *info) {
    static s32 D_801F4184 = TRUE;

    if ((osAiGetLength() >> 2) == 0 && D_801F4184 == FALSE) {
        D_801F4184 = FALSE;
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

    if ((addr & 0xFF000000) == 0xFF000000) {
        handle = gAudioDriveHandle;
        addr = (addr & 0xFFFFFF) + 0x140000;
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
