/* io/conteeplongread.c -- osEepromLongRead, vram 0x801D0370-0x801D03E0. One
 * function, 28 instructions, which is the whole object. It references no
 * symbol of ours at all: one call, four registers and a loop.
 *
 * It reads `length` bytes an 8-byte page at a time through
 * conteepread.c's osEepromRead, stopping on the first failure and returning
 * that failure's code. The 8 is read off the "addiu $s0, $s0, -0x8" and
 * "addiu $s2, $s2, 0x8" at 0x801D03B4 and 0x801D03C0.
 *
 * Two things the ROM decides:
 *
 *  * `address` is a u8 PARAMETER, not an int. It is kept in $s1 as a full
 *    word and re-masked with "andi $a1, $s1, 0xFF" at every call, which is
 *    the signature of a QImode subreg parameter -- a u8 local would be
 *    promoted to SImode and never masked. See the promoted-subreg entry in
 *    tools/MATCHING_GUIDE.md.
 *  * The three updates are in the order length, address, buffer. Written
 *    address, buffer, length -- the obvious order -- everything else is
 *    identical and the two "addiu"s at 0x801D03B4 and 0x801D03B8 come out
 *    transposed, 26/28. The length decrement is first in the source and reorg
 *    lifts it into the failure test's delay slot; the buffer advance is last
 *    and fills the loop branch's.
 *
 * Boundaries: 12-byte pad below at 0x801D0364, 4-byte pad above at
 * 0x801D03E0 -- pirawread.c starts at 0x801D03E0. Both ends pad-proved.
 */
#include "common.h"
#include "controller.h"

s32 osEepromLongRead(OSMesgQueue *mq, u8 address, u8 *buffer, s32 length) {
    s32 ret = 0;

    while (length > 0) {
        ret = osEepromRead(mq, address, buffer);
        if (ret != 0) {
            break;
        }
        length -= EEPROM_BLOCK_SIZE;
        address++;
        buffer += EEPROM_BLOCK_SIZE;
    }

    return ret;
}
