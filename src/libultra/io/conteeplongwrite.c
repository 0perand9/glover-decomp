/* io/conteeplongwrite.c -- osEepromLongWrite, vram 0x801D0280-0x801D0364. One
 * function, 57 instructions, which is the whole object.
 *
 * It writes `length` bytes an 8-byte page at a time through conteepwrite.c's
 * osEepromWrite, and after every page parks on controller.c's EEPROM timer
 * queue until a one-shot timer fires, which is the part's write-cycle time.
 * It is the only function in this directory that pairs osEepromWrite with
 * osSetTimer and osRecvMesg. It owns no data: the timer at 0x802AE8C0, its
 * queue at 0x802AE8E0 and the queue's one-slot buffer at 0x802AE8F8 are
 * controller.c's (osContInit creates the queue at 0x801CFA18).
 *
 * What the ROM decides:
 *
 *  * The delay is 562500 counter ticks, the "lui $a3, 0x8" / "ori $a3, $a3,
 *    0x9544" at 0x801D0304 under a zero high word in $a2 -- 12 ms of the
 *    46.875 MHz CP0 counter (OS_CLOCK_RATE * 3 / 4). The interval is a 64-bit
 *    zero, stored as the $t0/$t1 pair at 0x10($sp) and 0x14($sp), so the timer
 *    is one-shot. Whether the original spelled the count as a
 *    microseconds-to-cycles macro is not recoverable; the number is.
 *  * The timer's message argument is the ADDRESS of the queue's buffer,
 *    0x802AE8F8 in $s6, not a value read from it.
 *  * A failed page is `return ret;`, not `break;`. With `break` the function
 *    comes out one instruction long (58 for 57) with `ret` and `length`
 *    exchanging $s0 and $s1; with `return` it is 57/57. The visible sign is
 *    the failure branch at 0x801D02E0 landing on the epilogue at 0x801D033C,
 *    past the "addu $v0, $s0, $zero" the loop's normal exit runs.
 *    conteeplongread.c next door is written with `break` and does not
 *    contradict this: there the two spellings assemble to the same 28 words
 *    (measured standalone with try_match, not through a link).
 *  * `address` is a u8 PARAMETER re-masked at the call ("andi $a1, $s2,
 *    0xFF"), and the three updates are in the order length, address, buffer,
 *    both exactly as in conteeplongread.c.
 *
 * Boundaries: FLUSH below at 0x801D0280 (see conteepread.c), 12-byte pad above
 * at 0x801D0364.
 */
#include "common.h"
#include "controller.h"

extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);
extern s32 osSetTimer(OSTimer *t, OSTime countdown, OSTime interval, OSMesgQueue *mq, OSMesg msg);

s32 osEepromLongWrite(OSMesgQueue *mq, u8 address, u8 *buffer, s32 length) {
    s32 ret = 0;

    while (length > 0) {
        ret = osEepromWrite(mq, address, buffer);
        if (ret != 0) {
            return ret;
        }
        length -= EEPROM_BLOCK_SIZE;
        address++;
        buffer += EEPROM_BLOCK_SIZE;
        osSetTimer(&__osEepromTimer, 562500, 0, &__osEepromTimerQ, &__osEepromTimerMsg);
        osRecvMesg(&__osEepromTimerQ, NULL, OS_MESG_BLOCK);
    }

    return ret;
}
