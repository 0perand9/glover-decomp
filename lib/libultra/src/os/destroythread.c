/* os/destroythread.c -- osDestroyThread, vram 0x801C6FB0-0x801C707C. One
 * function, which is the whole object.
 *
 * Removes a thread from both of the lists it can be on. Those lists are
 * different chains through the same structure, and the ROM uses two different
 * link fields for them, which is what makes the layout legible:
 *
 *   lw $a0, 0x8($s0)    t->queue    -- the scheduling queue the thread is in
 *   lw $v0, 0xC($s0)    t->tlnext   -- the thread-list chain of all threads
 *
 * The scheduling queue is unlinked through __osDequeueThread, but the active
 * list is walked inline here, because its head is a plain pointer
 * (__osActiveQueue at 0x801F43FC) rather than a queue object.
 *
 * A NULL argument means "destroy the caller". The ROM takes that path with a
 * "bnez $s0" whose not-taken side loads __osRunningThread and jumps straight
 * past the state test -- the caller is by definition running, so there is no
 * queue to dequeue it from.
 *
 * The active-list walk is the older of the two forms the SDK has used. It
 * carries its own successor variable and terminates on a NULL tlnext
 * ("beqz $v0" at 0x801C7028, and the "bnez $v0" that closes the loop). The
 * other form walks until it meets a sentinel whose priority is -1 and needs no
 * successor variable; this ROM is not that. Recorded as an observation about
 * this object, not as a version claim.
 *
 * Destroying the running thread ends with a call to __osDispatchThread, which
 * does not return to this function -- the thread it picks resumes wherever it
 * yielded. The __osRestoreInt below it is reached only when some other thread
 * was destroyed.
 *
 * Boundaries: 4-byte pads at both ends. Both pad-proved.
 */
#include "osint.h"

void osDestroyThread(OSThread *t) {
    register u32 saveMask;
    register OSThread *pred;
    register OSThread *succ;

    saveMask = __osDisableInt();

    if (t == NULL) {
        t = __osRunningThread;
    } else if (t->state != OS_STATE_STOPPED) {
        __osDequeueThread(t->queue, t);
    }

    if (__osActiveQueue == t) {
        __osActiveQueue = __osActiveQueue->tlnext;
    } else {
        pred = __osActiveQueue;
        succ = pred->tlnext;

        while (succ != NULL) {
            if (succ == t) {
                pred->tlnext = t->tlnext;
                break;
            }
            pred = succ;
            succ = pred->tlnext;
        }
    }

    if (t == __osRunningThread) {
        __osDispatchThread();
    }

    __osRestoreInt(saveMask);
}
