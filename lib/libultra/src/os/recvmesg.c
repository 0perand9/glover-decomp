/* os/recvmesg.c -- osRecvMesg, vram 0x801C7430-0x801C7554. One function, which
 * is the whole object.
 *
 * Takes a message out of a queue's ring buffer, blocking while the ring is
 * empty if the caller asked to block. The mirror image of osSendMesg, and the
 * two share the same loop shape:
 *
 *   lw   $v1, 0x8($s0)          validCount
 *   bnez $v1, .L801C74A0        something to take
 *   ...
 *   bnez $s1, .L801C7484        flag is not NOBLOCK -- wait
 *
 * The "bnez $s1" is what fixes OS_MESG_NOBLOCK as zero: the give-up path is
 * the one taken when the flag is false. The waiting thread parks on
 * &mq->mtqueue, which is the queue address itself ("addu $a0, $s0, $zero"),
 * where osSendMesg parks on mq + 4.
 *
 * The destination pointer is optional. "beqz $s4, .L801C74C0" skips the copy
 * out entirely when the caller passed NULL, which is how a caller waits for an
 * event without caring what the message was.
 *
 * The index arithmetic is a signed remainder, with the same pair of gcc 2.7
 * division traps osSendMesg carries -- "break 7" for a zero divisor and
 * "break 6" for the INT_MIN / -1 overflow. They mark the operands as signed.
 *
 * The compiler interleaved the two counter updates: the ROM decrements
 * validCount before storing the new first, having loaded both counters and the
 * full queue head up front. The source order of two independent stores is not
 * recoverable from that and nothing here depends on it.
 *
 * Boundaries: 8-byte pad ending at 0x801C7430 below, 12-byte pad at 0x801C7554
 * above. Both ends pad-proved.
 */
#include "osint.h"

s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag) {
    register u32 saveMask;

    saveMask = __osDisableInt();

    while (mq->validCount == 0) {
        if (flag == OS_MESG_NOBLOCK) {
            __osRestoreInt(saveMask);
            return -1;
        } else {
            __osRunningThread->state = OS_STATE_WAITING;
            __osEnqueueAndYield(&mq->mtqueue);
        }
    }

    if (msg != NULL) {
        *msg = mq->msg[mq->first];
    }

    mq->first = (mq->first + 1) % mq->msgCount;
    mq->validCount--;

    if (mq->fullqueue->next != NULL) {
        osStartThread(__osPopThread(&mq->fullqueue));
    }

    __osRestoreInt(saveMask);
    return 0;
}
