#include "src/libultra/os/osint.h"

extern void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 msgCount);
extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);

#define NUM_PI_MESSAGES 1

static u32 __osPiAccessQueueCreated = 0;

OSMesg __osPiAccessBuf[NUM_PI_MESSAGES];
OSMesgQueue __osPiAccessQueue;

__inline void __osPiCreateAccessQueue(void) {
    __osPiAccessQueueCreated = 1;
    osCreateMesgQueue(&__osPiAccessQueue, __osPiAccessBuf, NUM_PI_MESSAGES);
    osSendMesg(&__osPiAccessQueue, NULL, OS_MESG_NOBLOCK);
}

void __osPiGetAccess(void) {
    OSMesg dummy;

    if (!__osPiAccessQueueCreated) {
        __osPiCreateAccessQueue();
    }
    osRecvMesg(&__osPiAccessQueue, &dummy, OS_MESG_BLOCK);
}

void __osPiRelAccess(void) {
    osSendMesg(&__osPiAccessQueue, NULL, OS_MESG_NOBLOCK);
}
