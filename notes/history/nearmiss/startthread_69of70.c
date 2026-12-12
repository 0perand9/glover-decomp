/* NEAR MISS -- NOT IN THE BUILD. 69 instructions built against 70 in the ROM.
 *
 * The structure is right and every instruction matches in content; the build
 * is short by exactly one nop. The ROM leaves the delay slot of its
 * "jal __osPopThread" empty:
 *
 *     801C78F0  lw   $a0, 0x8($s0)
 *     801C78F4  jal  __osPopThread
 *     801C78F8  nop                     <-- unfilled in the ROM
 *     801C78FC  addu $a0, $s1, $zero
 *     801C7900  addu $a1, $v0, $zero
 *
 * while this source assembles to the same instructions with the "lw" pulled
 * down into that slot, which shortens the function by one word and shifts
 * everything after it. Scored under SDK=1 AS_OPT=-O2 with -O2 -G0; every
 * word from 0x801C7900 onward is content-identical and misaligned only by
 * the missing word.
 *
 * Two variants were tried and neither closes it. Binding the popped thread to
 * a named local before the enqueue changes nothing (still 69). Hoisting the
 * shared "__osEnqueueThread(&__osRunQueue, t)" out of the if/else so the two
 * arms merge into it is much worse -- 62 instructions, 4/70 -- which is
 * positive evidence that the enqueue really is written out separately in each
 * arm, as it is below.
 *
 * The remaining difference is a delay-slot scheduling decision, and closing it
 * by adding a construct whose only purpose is to occupy that slot would be
 * exactly the kind of codegen steering that is not admissible here. Left
 * unmatched on purpose; the object stays an asm subsegment.
 *
 * os/startthread.c -- osStartThread, vram 0x801C7860-0x801C7978. One function,
 * which is the whole object.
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
 * thread remembers in OSThread.queue:
 *
 *   lw   $v0, 0x8($s0)
 *   beql $v0, $zero, ...       never queued
 *   bne  $v0, $s1, .L801C78E0  queued somewhere other than the run queue
 *
 * If the thread was not on a queue, or was already on the run queue, it
 * becomes runnable directly. If it was blocked on some other queue -- waiting
 * on a message queue, say -- it goes back onto that queue as waiting, and the
 * highest-priority thread now at the head of it is promoted to the run queue
 * instead. That is the __osEnqueueThread/__osPopThread/__osEnqueueThread
 * sequence at 0x801C78E8 through 0x801C7904.
 *
 * The tail is the same preemption check osSetThreadPri ends with, plus one
 * extra case ahead of it: if no thread is running at all, this call is the
 * first start and control is handed straight to __osDispatchThread, which does
 * not return here.
 *
 * Boundaries: 12-byte pad ending at 0x801C7860 below, 8-byte pad at 0x801C7978
 * above. Both ends pad-proved.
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
