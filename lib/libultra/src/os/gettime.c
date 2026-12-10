/* os/gettime.c -- osGetTime, vram 0x801C7080-0x801C7104. One function, which
 * is the whole object.
 *
 * The ROM reads the clock the way the SDK does: bracket the sampling in
 * __osDisableInt/__osRestoreInt so the timer interrupt cannot advance
 * __osCurrentTime and __osBaseCounter between the two loads, take the CP0
 * Count through osGetCount, and add the counts elapsed since the base to the
 * 64-bit software clock.
 *
 *   jal __osDisableInt ; addu $s4, $v0, $zero   saveMask survives in $s4
 *   jal osGetCount
 *   lw  $v1, __osBaseCounter (0x802AD5E0)
 *   lw  $s2, 0x802AD5E8 / lw $s3, 0x802AD5EC    __osCurrentTime, hi then lo
 *   jal __osRestoreInt ; subu $s0, $v0, $v1     elapsed = count - base
 *
 * The tail is what pins the types. "addu $s1, $s0, $zero" then
 * "addu $s0, $zero, $zero" widens the elapsed count to 64 bits with a zero
 * upper word -- an unsigned 32-bit value promoted to a 64-bit one -- and the
 * "addu/sltu/addu/addu" quartet that follows is the ordinary 64-bit add with
 * carry. A signed elapsed count would have sign-extended with an sra instead.
 *
 * Glover linked a non-_DEBUG build: the SDK guards an "is the VI manager
 * running" error return at the top of this function under _DEBUG, and the ROM
 * has no branch before the first call.
 *
 * Boundaries: 4-byte pad ending at 0x801C7080 below, 12-byte pad at 0x801C7104
 * above. Both ends pad-proved.
 */
#include "osint.h"

OSTime osGetTime(void) {
    u32 count;
    u32 elapsed;
    OSTime now;
    register u32 saveMask;

    saveMask = __osDisableInt();
    count = osGetCount();
    elapsed = count - __osBaseCounter;
    now = __osCurrentTime;
    __osRestoreInt(saveMask);
    return now + elapsed;
}
