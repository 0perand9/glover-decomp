/* io/piacs.c -- the PI access mutex, vram 0x801D1B60-0x801D1C48. Three
 * functions, 58 instructions, no pad between them:
 *
 *   0x801D1B60  __osPiCreateAccessQueue
 *   0x801D1BB4  __osPiGetAccess
 *   0x801D1C20  __osPiRelAccess
 *
 * The PI side of io/siacs.c and instruction for instruction the same object:
 * the buffer at 0x802B0CE0, the OSMesgQueue at 0x802B0CF0 and the
 * created-once flag at 0x801F55F0. Everything siacs.c's header establishes
 * about the shape -- the non-static `__inline` create function that
 * __osPiGetAccess open-codes rather than calls, OS_MESG_BLOCK on the wait and
 * OS_MESG_NOBLOCK on the post, and the COMMON alignment that accounts for the
 * 12-byte gap between buffer and queue -- holds here unchanged.
 *
 * Two things differ from the SI side, and both are osCreatePiManager's doing:
 *
 *  * the created-once flag is NOT static. io/pimgr.c reads 0x801F55F0
 *    directly at 0x801D04E4 and calls the out-of-line
 *    __osPiCreateAccessQueue only when it is zero, so the flag is external
 *    where io/siacs.c's is private. It is still explicitly zero-initialised,
 *    hence .data and not .bss.
 *  * osCreatePiManager also takes the address of __osPiAccessQueue directly
 *    at 0x801D0564, to install it as the device manager's acsQueue.
 *
 * Boundaries: 12-byte pad below at 0x801D1B54, 8-byte pad above at
 * 0x801D1C48.
 */
#include "../os/osint.h"

extern void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 msgCount);
extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);

#define NUM_PI_MESSAGES 1

u32 __osPiAccessQueueCreated = 0;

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
