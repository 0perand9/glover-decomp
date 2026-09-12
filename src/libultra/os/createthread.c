/* os/createthread.c -- osCreateThread, vram 0x801C6550-0x801C6620. One
 * function, which is the whole object.
 *
 * Fills in a thread structure so that __osDispatchThread can later restore it
 * as though it had been interrupted, then links it into the list of all
 * threads. The thread is left stopped; osStartThread is what makes it run.
 *
 * Three of the stores are sign-extending pairs, and they are the reason the
 * source needs a double cast rather than a plain one:
 *
 *   addu $t1, $a3, $zero / sra $t0, $a3, 31      context.a0  = arg
 *   sra  $v0, $a0, 31                            context.ra  = &__osCleanupThread
 *   addu $t3, $a3 / sra $t2, $a3, 31             context.sp  = sp - 16
 *
 * Each writes a 64-bit context slot from a 32-bit value, and the "sra ..., 31"
 * is an arithmetic shift -- the value is widened as signed. Casting a pointer
 * straight to u64 would have zero-extended instead, so the cast has to go
 * through a signed 32-bit type first.
 *
 * The stack adjustment is done in 64-bit arithmetic after the widening, not
 * before: "addiu $t3, $t3, -0x10" on the low word, then "sltiu"/"addiu"/"addu"
 * to propagate the borrow into the high word. That is a 64-bit subtract, which
 * is what places the "- 16" on the right-hand side of the cast.
 *
 * The three magic constants are folded masks, which is why the ROM shows only
 * their results:
 *
 *   0xFF03      context.sr    -- all interrupt mask bits, IE and EXL
 *   0x3F        context.rcp   -- the RCP mask bits shifted down by 16
 *   0x01000800  context.fpcsr -- flush-to-zero and the invalid-op enable
 *
 * The return address is __osCleanupThread at 0x801C6F60, which lives inside
 * exceptasm.s. A thread that returns from its entry point lands there, which
 * is how a thread function is allowed to simply end.
 *
 * Only the final link into the active list needs interrupts off, and the ROM
 * disables them for exactly that: the "lw/sw" pair on __osActiveQueue and the
 * "sw $v1, 0xC($s0)" that hangs the old head off the new thread's tlnext.
 *
 * Glover linked a non-_DEBUG build: the SDK checks the stack for 8-byte
 * alignment and range-checks the priority under _DEBUG, and the ROM's body has
 * no branch anywhere in it.
 *
 * Boundaries: 12-byte pad ending at 0x801C6550 below. The seam at 0x801C6620
 * is FLUSH -- this function ends 16-aligned and exceptasm.s's __osException
 * begins there with no pad, so that boundary is a bet rather than a proof.
 */
#include "osint.h"

void osCreateThread(OSThread *t, OSId id, void (*entry)(void *), void *arg, void *sp, OSPri p) {
    register u32 saveMask;
    u32 mask;

    t->id = id;
    t->priority = p;
    t->next = NULL;
    t->queue = NULL;
    t->context.pc = (u32)entry;
    t->context.a0 = (s64)(s32)arg;
    t->context.sp = (s64)(s32)sp - 16;
    t->context.ra = (s64)(s32)__osCleanupThread;

    mask = OS_IM_ALL;
    t->context.sr = (mask & (SR_IMASK | SR_IE)) | SR_EXL;
    t->context.rcp = (mask & RCP_IMASK) >> RCP_IMASKSHIFT;
    t->context.fpcsr = FPCSR_FS | FPCSR_EV | FPCSR_RM_RN;

    t->fp = 0;
    t->state = OS_STATE_STOPPED;
    t->flags = 0;

    saveMask = __osDisableInt();
    t->tlnext = __osActiveQueue;
    __osActiveQueue = t;
    __osRestoreInt(saveMask);
}
