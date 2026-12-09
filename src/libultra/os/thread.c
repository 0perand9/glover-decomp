/* os/thread.c -- __osDequeueThread, vram 0x801C7A40-0x801C7A74. Thirteen
 * instructions, and this one function is the whole object.
 *
 * It unlinks a thread from a singly-linked priority queue. The walk treats the
 * queue head pointer itself as if it were the "next" field of a predecessor
 * node -- "lw $v0, 0x0($a0)" loads through the OSThread ** argument exactly as
 * it later loads through a real OSThread * -- which is why the predecessor is
 * held as an OSThread * aimed at the head rather than as an OSThread **. That
 * aliasing is the SDK's own, not a device to steer codegen: it is what lets
 * the unlink store "sw $v0, 0x0($a0)" serve both the first-element case and
 * the interior case with no special case for the head.
 *
 * The loop shape is read straight off the branches: the entry test is a
 * "beqz $v0" past the whole loop, the match test is a "bnel $v0, $a1" whose
 * delay slot carries the "pred = succ" advance, and the bottom is a
 * "lw/bnez" that reloads and repeats. The successful unlink leaves through a
 * "j" to the shared return rather than falling out of the loop.
 *
 * Glover linked a non-_DEBUG build: the SDK clears the removed thread's own
 * next pointer after unlinking it under _DEBUG, and the ROM stores only once.
 *
 * Boundaries: 12-byte pads at both ends. Both pad-proved. The reference's
 * thread.c holds exactly this one function, which corroborates the grouping
 * and the file name.
 *
 * Data: the object's .data is 0x801F43F0-0x801F4410, the five globals below
 * in declaration order -- __osThreadTail {NULL, -1}, __osRunQueue and
 * __osActiveQueue (both the address of the tail, which the ROM holds as
 * relocations), __osRunningThread and __osFaultedThread -- and eight zero
 * bytes up to timerintr.c's block on the 16-byte line (--pad-data16). The
 * block is used by a dozen os objects and the exception handler, so no
 * reference picks an owner; its position between initialize.c's and
 * timerintr.c's data, which is this object's place in text, does
 * (notes/SDK_DATA.md). __osFaultedThread is read by exceptasm.s only.
 */
#include "osint.h"

struct __osThreadTail_s __osThreadTail = { NULL, -1 };
OSThread *__osRunQueue = (OSThread *)&__osThreadTail;
OSThread *__osActiveQueue = (OSThread *)&__osThreadTail;
OSThread *__osRunningThread = NULL;
OSThread *__osFaultedThread = NULL;

void __osDequeueThread(register OSThread **queue, register OSThread *t) {
    register OSThread *pred;
    register OSThread *succ;

    pred = (OSThread *)queue;
    succ = pred->next;

    while (succ != NULL) {
        if (succ == t) {
            pred->next = t->next;
            return;
        }
        pred = succ;
        succ = pred->next;
    }
}
