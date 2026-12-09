/* os/timerintr.c -- the timer service, vram 0x801C7A80-0x801C7D78. Four
 * functions with no pads between them, and the reference file holds exactly
 * these four in this order, which corroborates both the grouping and the name:
 *
 *   0x801C7A80  __osTimerServicesInit
 *   0x801C7AD4  __osTimerInterrupt
 *   0x801C7C10  __osSetTimerIntr
 *   0x801C7C70  __osInsertTimer
 *
 * The timer list is a circular doubly-linked list through a sentinel, and the
 * values stored in it are *deltas*: each timer's value counts from the moment
 * the one before it expires, not from a common epoch. That is what makes
 * __osInsertTimer subtract as it walks and makes the interrupt handler service
 * only the head. Every arithmetic operation on those values is 64-bit, and the
 * ROM shows it -- sltu/bne pairs for the comparisons and subu/subu/sltu
 * triples for the subtractions.
 *
 * Boundaries: 12-byte pad ending at 0x801C7A80 below, 8-byte pad at 0x801C7D78
 * above. Both ends pad-proved.
 *
 * Data: the object's .data is 0x801F4410-0x801F4420, __osTimerList
 * initialised to the sentinel's address (the word 0x802AD600, a relocation in
 * the ROM), then twelve zero bytes up to drvrnew.c's tables on the 16-byte
 * line (--pad-data16). Its .bss is the five commons below,
 * 0x802AD5E0-0x802AD620, in osint.h's declaration order (base counter, VI
 * count, clock, timer counter) and then the sentinel, which is declared here
 * ahead of __osTimerList for that reason. GNU ld sorts an object's commons by
 * alignment and cannot give 4, 4, 8, 4, 16, so the Makefile's
 * SDK_COMM_IN_ORDER has the assembler allocate them in line order with the
 * SDK linker's alignment instead (notes/SDK_DATA.md).
 */
#include "osint.h"

extern OSTimer __osBaseTimer;

OSTime   __osCurrentTime;
u32      __osBaseCounter;
u32      __osViIntrCount;
u32      __osTimerCounter;
OSTimer  __osBaseTimer;
OSTimer *__osTimerList = &__osBaseTimer;

/* Clears the software clock and resets the timer list to an empty ring whose
 * only member is the sentinel it points at.
 *
 * The three globals it zeroes are adjacent, and the order the ROM writes them
 * in is what places __osViIntrCount at 0x802AD5E4 -- between __osBaseCounter
 * at 0x802AD5E0 and the two words of __osCurrentTime at 0x802AD5E8.
 *
 * The sentinel is made to point at itself in both directions ("sw $v0,
 * 0x4($v0)" then "sw $v0, 0x0($v0)"), which is the empty-list condition every
 * other function here tests for by comparing __osTimerList->next against
 * __osTimerList.
 */
void __osTimerServicesInit(void) {
    __osCurrentTime = 0;
    __osBaseCounter = 0;
    __osViIntrCount = 0;

    __osTimerList->next = __osTimerList->prev = __osTimerList;
    __osTimerList->interval = __osTimerList->value = 0;
    __osTimerList->mq = NULL;
    __osTimerList->msg = NULL;
}

/* Runs off the CP0 Compare interrupt and retires every timer that has come
 * due, then reprograms Compare for whatever is left.
 *
 * The loop is unbounded ("for (;;)") with three exits, and the ROM's branch
 * targets show all three: the list ran empty, so Compare is disarmed with
 * __osSetCompare(0); the head is not due yet, so its remaining delta is
 * written back and Compare is set for it; or a timer fired, in which case the
 * body falls through to unlink it and the loop goes round again. A timer whose
 * expiry releases the next one is why this has to be a loop at all.
 *
 * The due test is a 64-bit unsigned compare of the elapsed count against the
 * head's delta, which the ROM spells across three instructions -- "sltu $v0,
 * $a2, $v1" on the high words, then "bne $v1, $a2" to fall through to the low
 * word when they are equal. The elapsed count is a u32 widened into the
 * ($a2, $a3) pair with a zero high word, which is the tell that it is unsigned
 * rather than signed.
 *
 * The retire path posts the timer's message without blocking, and then, if the
 * timer is periodic, reloads its value from its interval and reinserts it. The
 * interval test is likewise 64-bit: "lw $v0, 0x8($s0)" then a separate
 * "lw $v0, 0xC($s0)" for the low word when the high word is zero.
 *
 * This build has no profiling path. Later SDKs branch here on whether the
 * timer's queue is the internal profiling queue and, when it is, walk a table
 * of text ranges to bump a histogram bucket instead of posting a message. The
 * ROM goes straight from the NULL check to osSendMesg. Recorded as an
 * observation about this object, not as a version claim.
 */
void __osTimerInterrupt(void) {
    OSTimer *t;
    u32 count;
    u32 elapsed;

    if (__osTimerList->next == __osTimerList) {
        return;
    }

    for (;;) {
        t = __osTimerList->next;

        if (t == __osTimerList) {
            __osSetCompare(0);
            __osTimerCounter = 0;
            break;
        }

        count = osGetCount();
        elapsed = count - __osTimerCounter;
        __osTimerCounter = count;

        if (elapsed < t->value) {
            t->value -= elapsed;
            __osSetTimerIntr(t->value);
            break;
        }

        t->prev->next = t->next;
        t->next->prev = t->prev;
        t->next = NULL;
        t->prev = NULL;

        if (t->mq != NULL) {
            osSendMesg(t->mq, t->msg, OS_MESG_NOBLOCK);
        }

        if (t->interval != 0) {
            t->value = t->interval;
            __osInsertTimer(t);
        }
    }
}

/* Reprograms the CP0 Compare register so the next timer interrupt fires the
 * requested number of counts from now. The store to __osTimerCounter records
 * the count the new deadline was measured from -- that is the value
 * __osTimerInterrupt above subtracts to learn how much time really elapsed.
 *
 * The deadline is computed at 64 bits and only then narrowed, and the ROM
 * shows both halves of that:
 *
 *   addu $a1, $v0, $zero     the count, as the low word of a 64-bit value
 *   addu $a0, $zero, $zero   and a zero high word
 *   jal  __osSetCompare ; addu $a0, $s1, $a1
 *
 * The "addu $a0, $zero, $zero" is dead -- the delay slot overwrites $a0 before
 * the call -- and it survives precisely because the sum was formed as an
 * OSTime and only the low word was needed once __osSetCompare's u32 parameter
 * truncated it. Writing the addition at 32 bits instead loses both that
 * widening and the eight bytes of frame the 64-bit temporary occupies, and
 * comes out two instructions short.
 *
 * There is no floor on the requested time here. Later SDKs clamp it up to 468
 * counts first, so that a deadline cannot be set so close that it has already
 * passed by the time Compare is written; the ROM has no such compare.
 */
void __osSetTimerIntr(OSTime tim) {
    OSTime newTime;
    u32 saveMask;

    saveMask = __osDisableInt();
    __osTimerCounter = osGetCount();
    newTime = __osTimerCounter + tim;
    __osSetCompare(newTime);
    __osRestoreInt(saveMask);
}

/* Links a timer into the list at the position its delay earns it, and returns
 * the delta it ended up holding.
 *
 * Because the stored values are deltas, finding the insertion point and
 * computing the new timer's own value are the same walk: each entry passed
 * over has its value subtracted from the remaining time. The loop therefore
 * ends either at the sentinel, meaning the timer goes last, or at the first
 * entry that outlasts what is left.
 *
 * The one subtlety is the fix-up afterwards. If the timer was inserted before
 * some existing entry, that entry's delta is now measured from the wrong
 * point, so "timep->value -= tim" rebases it onto the newcomer. The guard
 * against doing that to the sentinel is the "timep != __osTimerList" test,
 * which the ROM performs a second time for exactly this purpose.
 */
OSTime __osInsertTimer(OSTimer *t) {
    OSTimer *timep;
    OSTime tim;
    u32 saveMask = __osDisableInt();

    timep = __osTimerList->next;
    tim = t->value;

    for (; timep != __osTimerList && tim > timep->value; timep = timep->next) {
        tim -= timep->value;
    }

    t->value = tim;

    if (timep != __osTimerList) {
        timep->value -= tim;
    }

    t->next = timep;
    t->prev = timep->prev;
    timep->prev->next = t;
    timep->prev = t;

    __osRestoreInt(saveMask);
    return tim;
}
