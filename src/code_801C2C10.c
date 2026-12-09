#include "common.h"
#include "PR/libaudio.h"
#include "PR/os_message.h"

/* IDO-COMPILED AUDIO OBJECT 2 of 3: vram [0x801C2C10, 0x801C3710), 7
 * functions in [0x801C2C10, 0x801C3708) and then IDO's padding of .text to
 * 16 bytes. Lower seam pad-proved: two zero words after func_801C2BB0's spent
 * delay slot.
 *
 * The audio manager. func_801C2C10 creates it: osCreateMesgQueue,
 * osCreateThread/osStartThread, alHeapDBAlloc, osAiSetFrequency,
 * osCartRomInit and osDriveRomInit in one function. func_801C3198 is the
 * per-frame AI feed (osAiGetLength, osVirtualToPhysical, osAiSetNextBuffer,
 * osSendMesg). The shape is that of the SDK sample audio manager that many
 * games copied, extended with a choice of cartridge or 64DD ROM for the
 * sample DMA (func_801C33A4) and with the buffer count, buffer length and
 * field rate as parameters; the names are not recovered here.
 *
 * func_801C3364 is still GLOBAL_ASM: it tests and clears a function-local
 * static (it is the only form IDO addresses with a fresh lui at the load
 * and at the store; a file-scope static or an extern shares one address
 * register, 12/16), and that static is this object's .data, which it does
 * not own yet.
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
    /* 0x00 */ u32 outputRate;
    /* 0x04 */ u32 framesPerField;
    /* 0x08 */ u32 maxACMDSize;
} AMConfig;

typedef struct {
    /* 0x000 */ Acmd *ACMDList[2];
    /* 0x008 */ AudioInfo *audioInfo[4];
    /* 0x018 */ AMThread thread;
    /* 0x1C8 */ OSMesgQueue audioFrameMsgQ;
    /* 0x1E0 */ OSMesg audioFrameMsgBuf[8];
    /* 0x200 */ OSMesgQueue audioReplyMsgQ;
    /* 0x218 */ OSMesg audioReplyMsgBuf[8];
    /* 0x238 */ u8 g[0x50]; /* the synthesizer's globals; only its address is taken */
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

extern AMAudioMgr D_802AB090;
extern u64 D_802AB318[];
extern AMDMAState D_802AD318;
extern u32 D_802AD324;
extern u32 D_802AD328;
extern u32 D_802AD32C;
extern u32 D_802AD330;
extern OSMesgQueue D_802AD338;
extern void *D_802AD350;
extern AMDMABuffer *D_802AD354;
extern AMIoMesg *D_802AD358;
extern OSMesg *D_802AD35C;
extern s32 D_802AD360;
extern s32 D_802AD364;
extern void *D_802AD368;
extern void *D_802AD36C;
extern u32 D_801F4170;
extern u32 D_801F4174;
extern u32 D_801F4178;
extern s32 D_801F417C;
extern AudioInfo *D_801F4180;
extern s32 D_801F4184;
extern s32 D_802AB070;
extern u64 D_801BE9E0[];
extern u64 D_801F3E00[];
extern u64 func_8011C720[];
extern u64 func_8011C7F0[];

extern void *osCartRomInit(void);
extern void *osDriveRomInit(void);
extern s32 osAiSetFrequency(u32);
extern u32 osAiGetLength(void);
extern s32 osAiSetNextBuffer(void *, u32);
extern u32 osVirtualToPhysical(void *);
extern s32 osEPiStartDma(void *, AMIoMesg *, s32);
extern void func_801C3710(void *, ALSynConfig *);
extern void alClose(void *);
extern OSMesgQueue *func_8017F660(void *);
extern void func_8017F9A4(void *, void *, OSMesgQueue *);

void func_801C3040(void *arg);
s32 func_801C3198(AudioInfo *info, AudioInfo *lastInfo);
void func_801C3364(AudioInfo *info);
s32 func_801C33A4(s32 addr, s32 len, void *state);
ALDMANew func_801C35B8(AMDMAState **state);
void func_801C35F0(void);

void func_801C2C10(void *sched, ALSynConfig *c, OSPri pri, AMConfig *amc, s32 numBuffers, s32 bufferLength, s32 rate) {
    f32 fsize;
    /* Unsigned: the DMA-buffer loop's entry test is `beqz` on numBuffers - 1,
     * where an s32 counter gives `blez`. */
    u32 i;

    D_802AD368 = osCartRomInit();
    D_802AD36C = osDriveRomInit();
    D_802AD350 = sched;
    D_802AD360 = bufferLength;
    D_802AD318.initialized = FALSE;
    if (amc->outputRate < 22050) {
        D_802AD364 = 80;
    } else {
        D_802AD364 = 240;
    }
    c->dmaproc = (ALDMANew)func_801C35B8;
    c->outputRate = osAiSetFrequency(amc->outputRate);

    D_802AD354 = alHeapAlloc(c->heap, 1, numBuffers * sizeof(AMDMABuffer));
    D_802AD358 = alHeapAlloc(c->heap, 1, numBuffers * 2 * sizeof(AMIoMesg));
    D_802AD35C = alHeapAlloc(c->heap, 1, numBuffers * 2 * sizeof(OSMesg));

    fsize = (f32)amc->framesPerField * c->outputRate / (f32)rate;
    D_802AD328 = (s32)fsize;
    if (D_802AD328 < fsize) {
        D_802AD328++;
    }
    if (D_802AD328 & 0xF) {
        D_802AD328 = (D_802AD328 & ~0xF) + 0x10;
    }
    D_802AD324 = D_802AD328 - 0x10;
    D_802AD32C = D_802AD364 + D_802AD328 + 0x10;

    func_801C3710(D_802AB090.g, c);

    D_802AD354[0].node.prev = NULL;
    D_802AD354[0].node.next = NULL;
    for (i = 0; i < numBuffers - 1; i++) {
        alLink(&D_802AD354[i + 1].node, &D_802AD354[i].node);
        D_802AD354[i].ptr = alHeapAlloc(c->heap, 1, bufferLength);
    }
    D_802AD354[i].ptr = alHeapAlloc(c->heap, 1, bufferLength);

    for (i = 0; i < 2; i++) {
        D_802AB090.ACMDList[i] = alHeapAlloc(c->heap, 1, amc->maxACMDSize * sizeof(Acmd));
    }
    D_802AD330 = amc->maxACMDSize;

    for (i = 0; i < 4; i++) {
        D_802AB090.audioInfo[i] = alHeapAlloc(c->heap, 1, sizeof(AudioInfo));
        D_802AB090.audioInfo[i]->msg.type = 2;
        D_802AB090.audioInfo[i]->msg.info = D_802AB090.audioInfo[i];
        D_802AB090.audioInfo[i]->data = alHeapAlloc(c->heap, 1, D_802AD32C * 4);
    }

    osCreateMesgQueue(&D_802AB090.audioReplyMsgQ, D_802AB090.audioReplyMsgBuf, 8);
    osCreateMesgQueue(&D_802AB090.audioFrameMsgQ, D_802AB090.audioFrameMsgBuf, 8);
    osCreateMesgQueue(&D_802AD338, D_802AD35C, numBuffers * 2);
    if (!D_801F417C) {
        osCreateThread((struct OSThread_s *)&D_802AB090.thread, 3, func_801C3040, NULL, D_802AB318 + 0x2000 / sizeof(u64), pri);
    }
    osStartThread((struct OSThread_s *)&D_802AB090.thread);
    D_801F417C = TRUE;
}

void func_801C3040(void *arg) {
    /* Unsigned: with s32, IDO reuses the 1 it keeps in $s4 for OS_MESG_BLOCK
     * (`move $s2,$s4`); the ROM sets it with its own `li $s2,1`. */
    u32 done = FALSE;
    AMDoneMsg *msg;
    u8 client[8];

    func_8017F9A4(D_802AD350, client, &D_802AB090.audioFrameMsgQ);
    while (!done) {
        osRecvMesg(&D_802AB090.audioFrameMsgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
        osRecvMesg(&D_802AB090.audioFrameMsgQ, NULL, OS_MESG_NOBLOCK);
        switch (msg->type) {
            case 1:
                if (func_801C3198(D_802AB090.audioInfo[D_801F4170 % 4], D_801F4180)) {
                    osRecvMesg(&D_802AB090.audioReplyMsgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
                    func_801C3364(msg->info);
                    D_801F4180 = msg->info;
                }
                break;
            case 3:
                break;
            case 10:
                done = TRUE;
                break;
        }
    }
    alClose(D_802AB090.g);
}

s32 func_801C3198(AudioInfo *info, AudioInfo *lastInfo) {
    s16 *audioPtr;
    Acmd *cmdp;
    s32 cmdLen;
    AMScTask *t;

    func_801C35F0();
    audioPtr = (s16 *)osVirtualToPhysical(info->data);
    if (lastInfo != NULL) {
        osAiSetNextBuffer(lastInfo->data, lastInfo->frameSamples << 2);
    }
    info->frameSamples = (D_802AD328 - (osAiGetLength() >> 2) + D_802AD364 + 0x10) & 0xFFF0;
    if ((u32)info->frameSamples < D_802AD324) {
        info->frameSamples = D_802AD324;
    }
    cmdp = alAudioFrame(D_802AB090.ACMDList[D_801F4178], &cmdLen, audioPtr, info->frameSamples);
    if (cmdLen == 0) {
        return FALSE;
    }
    t = &info->task;
    t->next = NULL;
    t->msgQ = &D_802AB090.audioReplyMsgQ;
    t->msg = &info->msg;
    t->list.data_ptr = (u64 *)D_802AB090.ACMDList[D_801F4178];
    t->list.data_size = (cmdp - D_802AB090.ACMDList[D_801F4178]) * sizeof(Acmd);
    t->list.type = 2;
    t->list.ucode_boot = func_8011C720;
    t->list.ucode_boot_size = (u32)func_8011C7F0 - (u32)func_8011C720;
    t->list.flags = 0;
    t->list.ucode = D_801BE9E0;
    t->list.ucode_data = D_801F3E00;
    t->list.ucode_data_size = 0x800;
    t->list.dram_stack = NULL;
    t->list.dram_stack_size = 0;
    t->list.output_buff = NULL;
    t->list.output_buff_size = NULL;
    t->list.yield_data_ptr = NULL;
    t->list.yield_data_size = 0;
    osSendMesg(func_8017F660(D_802AD350), t, OS_MESG_BLOCK);
    D_801F4178 ^= 1;
    return TRUE;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C2C10/func_801C3364.s")

s32 func_801C33A4(s32 addr, s32 len, void *state) {
    void *foundBuffer;
    s32 delta;
    s32 addrEnd;
    s32 buffEnd;
    AMDMABuffer *dmaPtr;
    AMDMABuffer *lastDmaPtr;
    void *handle;
    AMIoMesg *iomsg;

    if ((addr & 0xFF000000) == 0xFF000000) {
        handle = D_802AD36C;
        addr = (addr & 0xFFFFFF) + 0x140000;
    } else {
        if (D_802AB070 & 1) {
            return osVirtualToPhysical((void *)addr);
        }
        handle = D_802AD368;
    }

    lastDmaPtr = NULL;
    dmaPtr = D_802AD318.firstUsed;
    addrEnd = addr + len;
    while (dmaPtr != NULL) {
        buffEnd = dmaPtr->startAddr + D_802AD360;
        if (dmaPtr->startAddr > addr) {
            break;
        } else if (addrEnd <= buffEnd) {
            dmaPtr->lastFrame = D_801F4170;
            foundBuffer = dmaPtr->ptr + addr - dmaPtr->startAddr;
            return osVirtualToPhysical(foundBuffer);
        }
        lastDmaPtr = dmaPtr;
        dmaPtr = (AMDMABuffer *)dmaPtr->node.next;
    }

    dmaPtr = D_802AD318.firstFree;
    if (dmaPtr == NULL) {
        return osVirtualToPhysical(D_802AD318.firstUsed);
    }
    D_802AD318.firstFree = (AMDMABuffer *)dmaPtr->node.next;
    alUnlink(&dmaPtr->node);
    if (lastDmaPtr != NULL) {
        alLink(&dmaPtr->node, &lastDmaPtr->node);
    } else if (D_802AD318.firstUsed != NULL) {
        lastDmaPtr = D_802AD318.firstUsed;
        D_802AD318.firstUsed = dmaPtr;
        dmaPtr->node.next = &lastDmaPtr->node;
        dmaPtr->node.prev = NULL;
        lastDmaPtr->node.prev = &dmaPtr->node;
    } else {
        D_802AD318.firstUsed = dmaPtr;
        dmaPtr->node.next = NULL;
        dmaPtr->node.prev = NULL;
    }

    foundBuffer = dmaPtr->ptr;
    delta = addr & 1;
    addr -= delta;
    dmaPtr->startAddr = addr;
    dmaPtr->lastFrame = D_801F4170;

    iomsg = &D_802AD358[D_801F4174++];
    iomsg->pri = 0;
    iomsg->retQueue = &D_802AD338;
    iomsg->dramAddr = foundBuffer;
    iomsg->devAddr = addr;
    iomsg->size = D_802AD360;
    osEPiStartDma(handle, iomsg, 0);
    return osVirtualToPhysical(foundBuffer) + delta;
}

ALDMANew func_801C35B8(AMDMAState **state) {
    if (!D_802AD318.initialized) {
        D_802AD318.firstUsed = NULL;
        D_802AD318.firstFree = D_802AD354;
        D_802AD318.initialized = TRUE;
    }
    *state = &D_802AD318;
    return (ALDMANew)func_801C33A4;
}

void func_801C35F0(void) {
    u32 i;
    AMIoMesg *iomsg;
    AMDMABuffer *dmaPtr;
    AMDMABuffer *nextPtr;

    for (i = 0; i < D_801F4174; i++) {
        osRecvMesg(&D_802AD338, (OSMesg *)&iomsg, OS_MESG_NOBLOCK);
    }

    dmaPtr = D_802AD318.firstUsed;
    while (dmaPtr != NULL) {
        nextPtr = (AMDMABuffer *)dmaPtr->node.next;
        if (dmaPtr->lastFrame + 1 < D_801F4170) {
            if (D_802AD318.firstUsed == dmaPtr) {
                D_802AD318.firstUsed = (AMDMABuffer *)dmaPtr->node.next;
            }
            alUnlink(&dmaPtr->node);
            if (D_802AD318.firstFree != NULL) {
                alLink(&dmaPtr->node, &D_802AD318.firstFree->node);
            } else {
                D_802AD318.firstFree = dmaPtr;
                dmaPtr->node.next = NULL;
                dmaPtr->node.prev = NULL;
            }
        }
        dmaPtr = nextPtr;
    }

    D_801F4174 = 0;
    D_801F4170++;
}
