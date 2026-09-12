/* os/yieldthread.c -- osYieldThread, vram 0x801D1830-0x801D1878. One function,
 * which is the whole object.
 *
 * The running thread gives up the CPU without blocking: it marks itself
 * runnable again and re-enters the run queue, so the scheduler will pick it up
 * next time round if nothing of higher priority is waiting.
 *
 *   jal __osDisableInt
 *   lw  $v1, __osRunningThread (0x801F4400)
 *   addiu $a0, &__osRunQueue   (0x801F43F8)
 *   addiu $a1, $zero, 0x2
 *   jal __osEnqueueAndYield ; sh $a1, 0x10($v1)
 *
 * Two layout facts fall out of those five instructions. The store is an "sh",
 * a halfword, at offset 0x10 of the thread -- that is OSThread.state, and it
 * is what fixes state as a u16 at 0x10 rather than a word. And the value is 2,
 * OS_STATE_RUNNABLE; a thread that were blocking would store the waiting state
 * instead.
 *
 * The queue address also pins the globals: __osRunQueue at 0x801F43F8 sits
 * immediately above the two words of __osThreadTail at 0x801F43F0, with
 * __osActiveQueue and __osRunningThread following at 0x801F43FC and
 * 0x801F4400. That is the declaration order of the SDK's thread.c, which is
 * independent corroboration of both files' contents.
 *
 * Boundaries: the seam at 0x801D1830 is FLUSH (__osSetGlobalIntMask below ends
 * 16-aligned with no pad); 8-byte pad at 0x801D1878 above, which is
 * pad-proved.
 */
#include "osint.h"

void osYieldThread(void) {
    register u32 saveMask = __osDisableInt();

    __osRunningThread->state = OS_STATE_RUNNABLE;
    __osEnqueueAndYield(&__osRunQueue);

    __osRestoreInt(saveMask);
}
