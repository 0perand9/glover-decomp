/* os/startthread.c -- osStartThread, vram 0x801C7860-0x801C7978. One
 * function, 70 words, which is the whole object.
 *
 * Makes a thread eligible to run. What has to happen depends on where the
 * thread currently is, so the body opens on its state:
 *
 *   lhu $v1, 0x10($s0)
 *   beq $v1, 1, .L801C78AC     stopped
 *   bne $v1, 8, .L801C790C     not waiting either -- nothing to do
 *
 * A waiting thread is simply moved to the run queue. A stopped one is the
 * interesting case, and the ROM distinguishes two sub-cases on the queue the
 * thread remembers in OSThread.queue: the never-queued and already-on-the-
 * run-queue cases make the thread runnable directly; a thread blocked on some
 * other queue goes back onto it as waiting while its head thread is promoted
 * to the run queue -- the __osEnqueueThread/__osPopThread/__osEnqueueThread
 * sequence, whose tail at 0x801C7904 is shared by all three enqueue sites.
 *
 * The tail is the same preemption check osSetThreadPri ends with, plus one
 * extra case ahead of it: if no thread is running at all, this call is the
 * first start and control is handed straight to __osDispatchThread.
 *
 * What this object taught the build: the SDK's assembler (pre-2.9-era gas)
 * never swapped the FIRST instruction after a .set noreorder block into the
 * delay slot of the branch that follows it (tc-mips.c's
 * prev_prev_insn_unreordered), so "lw $a0, 0x8($s0)" stands alone at
 * 0x801C78F0 and the slot of "jal __osPopThread" stays a nop. Modern gas
 * agrees except when the noreorder block ended with an unconditional jump --
 * it then clears its instruction history and swaps anyway. fixup_asm's pass
 * _old_gas_no_swap_after_noreorder pins such instructions by giving them
 * their own noreorder bracket; no C spelling of this body can keep the swap
 * out without a construct whose only purpose is to occupy the slot.
 *
 * Boundaries: 12-byte pad ending at 0x801C7860 below, 8-byte pad at
 * 0x801C7978 above. Both ends pad-proved.
 */
#include "osint.h"

void osStartThread(OSThread *t) {
    register u32 saveMask;

    saveMask = __osDisableInt();

    switch (t->state) {
        case OS_STATE_WAITING:
            t->state = OS_STATE_RUNNABLE;
            __osEnqueueThread(&__osRunQueue, t);
            break;

        case OS_STATE_STOPPED:
            if (t->queue == NULL || t->queue == &__osRunQueue) {
                t->state = OS_STATE_RUNNABLE;
                __osEnqueueThread(&__osRunQueue, t);
            } else {
                t->state = OS_STATE_WAITING;
                __osEnqueueThread(t->queue, t);
                __osEnqueueThread(&__osRunQueue, __osPopThread(t->queue));
            }
            break;
    }

    if (__osRunningThread == NULL) {
        __osDispatchThread();
    } else if (__osRunningThread->priority < __osRunQueue->priority) {
        __osRunningThread->state = OS_STATE_RUNNABLE;
        __osEnqueueAndYield(&__osRunQueue);
    }

    __osRestoreInt(saveMask);
}
