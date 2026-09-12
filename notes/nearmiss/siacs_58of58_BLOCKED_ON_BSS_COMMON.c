#include "src/libultra/os/osint.h"

extern void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 msgCount);
extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);

#define NUM_SI_MESSAGES 1

static u32 __osSiAccessQueueCreated = 0;

OSMesg __osSiAccessBuf[NUM_SI_MESSAGES];
OSMesgQueue __osSiAccessQueue;

__inline void __osSiCreateAccessQueue(void) {
    __osSiAccessQueueCreated = 1;
    osCreateMesgQueue(&__osSiAccessQueue, __osSiAccessBuf, NUM_SI_MESSAGES);
    osSendMesg(&__osSiAccessQueue, NULL, OS_MESG_NOBLOCK);
}

void __osSiGetAccess(void) {
    OSMesg dummy;

    if (!__osSiAccessQueueCreated) {
        __osSiCreateAccessQueue();
    }
    osRecvMesg(&__osSiAccessQueue, &dummy, OS_MESG_BLOCK);
}

void __osSiRelAccess(void) {
    osSendMesg(&__osSiAccessQueue, NULL, OS_MESG_NOBLOCK);
}
