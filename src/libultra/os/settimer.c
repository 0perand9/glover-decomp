/* os/settimer.c -- osSetTimer, vram 0x801C77C0-0x801C7854. One function, which
 * is the whole object.
 *
 * The argument shape is readable straight off the prologue. Two OSTime
 * parameters force the o32 register pairs apart: the timer goes in $a0, the
 * countdown takes the $a2/$a3 pair, and the interval, the queue and the
 * message have all been pushed onto the caller's stack, which is why the
 * function opens by reloading them from 0x28, 0x2C, 0x30 and 0x34 of the frame
 * it has just cut.
 *
 * The six head stores lay the structure out -- see OSTimer in osint.h. The
 * branch pair that follows is the countdown test:
 *
 *   bnez $a2, .L801C7814      countdown high word non-zero
 *   bnel $a3, $zero, .L801C7818
 *
 * Testing both halves separately is how a 64-bit "countdown != 0" compiles,
 * and when it is zero the interval words that were parked in $v0/$v1 are
 * stored over value instead. That is the conditional the source spells as
 * "(countdown != 0) ? countdown : interval".
 *
 * The tail is the pre-VERSION_K form of this function: insert the timer, and
 * if it landed at the head of the list, reprogram the interrupt with the time
 * __osInsertTimer returned. Later SDKs replace this with a longer body that
 * disables interrupts around the insert, rebases the old head's value against
 * osGetCount and always calls __osSetTimerIntr. None of that is here -- the
 * ROM has no __osDisableInt call in this function at all. Recorded as an
 * observation about this object, not as a version claim.
 *
 * The return is a constant zero, materialised twice ("addu $v0, $zero, $zero"
 * in the delay slot of the bnel and again after the call) because both paths
 * have to produce it.
 *
 * Boundaries: 8-byte pad ending at 0x801C77C0 below, 12-byte pad at 0x801C7854
 * above. Both ends pad-proved.
 */
#include "osint.h"

s32 osSetTimer(OSTimer *t, OSTime countdown, OSTime interval, OSMesgQueue *mq, OSMesg msg) {
    OSTime time;

    t->next = NULL;
    t->prev = NULL;
    t->interval = interval;
    t->value = (countdown != 0) ? countdown : interval;
    t->mq = mq;
    t->msg = msg;

    time = __osInsertTimer(t);

    if (__osTimerList->next == t) {
        __osSetTimerIntr(time);
    }

    return 0;
}
