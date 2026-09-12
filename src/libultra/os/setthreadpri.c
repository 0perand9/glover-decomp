/* os/setthreadpri.c -- osSetThreadPri, vram 0x801C76F0-0x801C77B8. One
 * function, which is the whole object.
 *
 * Changes a thread's priority and, if that makes some other thread more
 * deserving of the CPU than the caller, yields immediately.
 *
 * The early-out is a comparison against the thread's current priority:
 *
 *   lw  $v0, 0x4($s0)              t->priority
 *   beq $v0, $s1, .L801C7798       unchanged -- nothing to do but restore
 *
 * which is what places priority at offset 0x4, agreeing with the second word
 * of __osThreadTail that osCreateMesgQueue's sentinel relies on.
 *
 * The store of the new priority sits in the delay slot of the next branch
 * ("sw $s1, 0x4($s0)" under "beq $s0, $v0, .L801C7764"), so it happens on both
 * sides of that test: the priority is always written, and only the requeue is
 * conditional. A thread that is running has no queue to be moved within, and a
 * stopped one is not on any queue either, which is the pair of conditions
 * guarding the dequeue/enqueue.
 *
 * The tail is the preemption check. It compares the running thread's priority
 * against the head of the run queue with a signed "slt", and if the running
 * thread is now the lower of the two it marks itself runnable and re-enters
 * the queue -- the same two-step osYieldThread performs, for the same reason.
 * Reading "$v1, 0x4($a0)" and "$v0, 0x4($v0)" is the priority field of the
 * running thread and of __osRunQueue's first entry respectively.
 *
 * Glover linked a non-_DEBUG build: the SDK range-checks the requested
 * priority at the top of the function under _DEBUG, and the ROM's first
 * instruction after the prologue is the __osDisableInt call.
 *
 * Boundaries: 4-byte pad ending at 0x801C76F0 below, 8-byte pad at 0x801C77B8
 * above. Both ends pad-proved.
 */
#include "osint.h"

void osSetThreadPri(OSThread *t, OSPri pri) {
    register u32 saveMask;

    saveMask = __osDisableInt();

    if (t == NULL) {
        t = __osRunningThread;
    }

    if (t->priority != pri) {
        t->priority = pri;

        if (t != __osRunningThread && t->state != OS_STATE_STOPPED) {
            __osDequeueThread(t->queue, t);
            __osEnqueueThread(t->queue, t);
        }

        if (__osRunningThread->priority < __osRunQueue->priority) {
            __osRunningThread->state = OS_STATE_RUNNABLE;
            __osEnqueueAndYield(&__osRunQueue);
        }
    }

    __osRestoreInt(saveMask);
}
