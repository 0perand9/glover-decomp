/* os/stopthread.c -- osStopThread, vram 0x801C7980-0x801C7A34. One function,
 * which is the whole object.
 *
 * Takes a thread out of whatever queue it is in and marks it stopped. A NULL
 * argument means "stop the caller", which the ROM implements by substituting
 * the running state and letting the dispatch below fall into the first case:
 *
 *   addiu $v1, $zero, 0x4      the assumed state for the NULL case
 *   beqz  $s0, .L801C79A8      argument NULL -- keep it
 *   lhu   $v1, 0x10($s0)       otherwise read the thread's own state
 *
 * The "lhu" and the "andi $v1, $v1, 0xFFFF" that follows are what mark state
 * as a u16 rather than a word, matching the halfword store osYieldThread
 * makes at the same offset.
 *
 * What follows is a switch, not a chain of ifs: the compiler emitted a
 * three-way comparison tree over the constants 4, 2 and 8 with a "slti $v0,
 * $v1, 0x5" pivot in the middle, which is how gcc 2.7 narrows a small dense
 * set of case labels. The two non-running cases share a body, so RUNNABLE and
 * WAITING fall through to the same dequeue.
 *
 * The dequeue case reads the thread's own queue pointer with
 * "lw $a0, 0x8($s0)", which is what establishes OSThread.queue at offset 0x8 --
 * a thread remembers which queue it is on so it can be removed from it without
 * the caller knowing.
 *
 * Boundaries: 8-byte pad ending at 0x801C7980 below, 12-byte pad at 0x801C7A34
 * above. Both ends pad-proved.
 */
#include "osint.h"

void osStopThread(OSThread *t) {
    register u32 saveMask = __osDisableInt();
    register u16 state;

    state = (t == NULL) ? OS_STATE_RUNNING : t->state;

    switch (state) {
        case OS_STATE_RUNNING:
            __osRunningThread->state = OS_STATE_STOPPED;
            __osEnqueueAndYield(NULL);
            break;
        case OS_STATE_RUNNABLE:
        case OS_STATE_WAITING:
            t->state = OS_STATE_STOPPED;
            __osDequeueThread(t->queue, t);
            break;
    }

    __osRestoreInt(saveMask);
}
