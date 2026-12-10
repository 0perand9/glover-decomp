/* os/jammesg.c -- osJamMesg, vram 0x801D0950-0x801D0A84. One function, 77
 * instructions, which is the whole object.
 *
 * The same function as os/sendmesg.c except for where it puts the message.
 * osSendMesg appends at (first + validCount) % msgCount; this one PREPENDS, by
 * stepping `first` backwards and storing the new head index back into the
 * queue. The ROM spells that out at 0x801D09D8-0x801D0A24:
 *
 *   lw   $v0, 0xC($s0)     first
 *   lw   $v1, 0x10($s0)    msgCount
 *   addu $v0, $v0, $v1
 *   addiu $v0, $v0, -0x1   first + msgCount - 1
 *   div  $zero, $v0, $v1
 *   mfhi $v1               % msgCount
 *   sw   $v1, 0xC($s0)     stored BACK -- this is the ring head moving
 *   lw   $v0, 0x14($s0)    msg
 *   sll  $v1, $v1, 2
 *   sw   $s5, 0x0($v1+$v0) mq->msg[first] = msg
 *
 * The "div" carries gcc 2.7's two signed-division traps behind it (break 7 for
 * a zero divisor, break 6 for the INT_MIN/-1 overflow), which is the tell that
 * both operands are s32 -- an unsigned modulo would be "divu" with only the
 * first trap. Same evidence as sendmesg.c's.
 *
 * Everything above the store is byte-identical in structure to osSendMesg: the
 * interrupt save, the "while (validCount >= msgCount)" wait loop that re-tests
 * after every wakeup, the "flag == OS_MESG_BLOCK" test that decides whether to
 * park on &mq->fullqueue or to give up with -1, and the wake of a receiver off
 * mq->mtqueue afterwards. The wait loop hoists the literal 1 into $s4 and the
 * OS_STATE_WAITING 8 into $s3 because both are live across the whole loop.
 *
 * Boundaries: 12-byte pad ending at 0x801D0950 below, 8-byte pad above at
 * 0x801D0A84. Both ends pad-proved.
 *
 * The object is filed under os/ rather than io/ because it is a message-queue
 * primitive, not a device accessor -- it touches no register block and calls
 * only kernel entry points. Its vram happens to sit between two io objects,
 * which says something about the original link order and nothing about which
 * library it came from.
 */
#include "osint.h"

s32 osJamMesg(OSMesgQueue *mq, OSMesg msg, s32 flag) {
    register u32 saveMask;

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

    mq->first = (mq->first + mq->msgCount - 1) % mq->msgCount;
    mq->msg[mq->first] = msg;
    mq->validCount++;

    if (mq->mtqueue->next != NULL) {
        osStartThread(__osPopThread(&mq->mtqueue));
    }

    __osRestoreInt(saveMask);
    return 0;
}
