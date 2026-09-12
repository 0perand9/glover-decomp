/* os/sendmesg.c -- osSendMesg, vram 0x801C7560-0x801C7690. One function, which
 * is the whole object.
 *
 * Posts a message into a queue's ring buffer, blocking while the ring is full
 * if the caller asked to block.
 *
 * The full test is a signed compare of the two counters the queue carries:
 *
 *   lw  $v1, 0x8($s0)     validCount
 *   lw  $a0, 0x10($s0)    msgCount
 *   slt $v1, $v1, $a0     room left?
 *
 * and the wait is a loop, not a single test -- the "beqz $v0, .L801C75AC" at
 * 0x801C75E0 re-checks after every wakeup, because another thread may have
 * taken the slot in between. The waiting thread parks on &mq->fullqueue, which
 * the ROM forms as "addiu $a0, $s0, 0x4" in a delay slot.
 *
 * The slot index is a signed remainder: the "div" at 0x801C75F8 is followed by
 * the two traps gcc 2.7 emits around a signed division -- a "break 7" if the
 * divisor is zero and a "break 6" for the INT_MIN / -1 overflow case. Those
 * breaks are the compiler's, not the SDK's, and they are the tell that the
 * operands are signed s32 rather than unsigned; an unsigned modulo would emit
 * "divu" and only the divide-by-zero trap.
 *
 *   mfhi $v0              (first + validCount) % msgCount
 *   sll  $v0, $v0, 2      scaled by sizeof(OSMesg)
 *   sw   $s5, 0x0($v0)    mq->msg[index] = msg
 *
 * After the store, a thread blocked waiting to receive is woken: the ROM
 * checks mq->mtqueue->next for a non-empty queue before popping, so the
 * common uncontended case costs one load and a branch.
 *
 * Boundaries: 12-byte pad ending at 0x801C7560 below. The seam at 0x801C7690
 * is FLUSH -- this function ends 16-aligned and osSetEventMesg begins there
 * with no pad, so that boundary is a bet rather than a proof.
 */
#include "osint.h"

s32 osSendMesg(OSMesgQueue *mq, OSMesg msg, s32 flag) {
    register u32 saveMask;
    s32 index;

    saveMask = __osDisableInt();

    while (mq->validCount >= mq->msgCount) {
        if (flag == OS_MESG_BLOCK) {
            __osRunningThread->state = OS_STATE_WAITING;
            __osEnqueueAndYield(&mq->fullqueue);
        } else {
            __osRestoreInt(saveMask);
            return -1;
        }
    }

    index = (mq->first + mq->validCount) % mq->msgCount;
    mq->msg[index] = msg;
    mq->validCount++;

    if (mq->mtqueue->next != NULL) {
        osStartThread(__osPopThread(&mq->mtqueue));
    }

    __osRestoreInt(saveMask);
    return 0;
}
