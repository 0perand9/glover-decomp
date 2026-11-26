/* io/conteepprobe.c -- osEepromProbe, vram 0x801CFBD0-0x801CFC44. One
 * function, 29 instructions, which is the whole object.
 *
 * It takes the SI access queue, asks conteepwrite.c's __osEepStatus for the
 * part's status record, and turns the top two bits of its type halfword into
 * the EEPROM size: 0x8000 is a 4-kbit part, 0xC000 a 16-kbit one, anything
 * else no part at all. It touches no register block, no .data and no .bss,
 * and references no symbol of ours -- the whole object is three calls and a
 * decision.
 *
 * Three things the ROM decides:
 *
 *  * There are TWO locals, not one. The type halfword is loaded once
 *    ("lhu $v1, 0x10($sp)"), masked with 0xC000, and then masked again with
 *    0xFFFF before the compares. The second mask is a u16 zero-extension, so
 *    the switch reads a u16 *register* variable; if the masking were written
 *    back into the address-taken record it would cost a second lhu, and the
 *    ROM has only one.
 *  * The record is an OSContStatus, not a bare u16. This function alone
 *    cannot tell them apart -- it reads only the halfword at +0, and a u16
 *    local compiles to the same 29 words -- but the callee can: __osEepStatus
 *    at 0x801CFE9C stores a halfword at +0 and bytes at +2 and +3 through the
 *    pointer it is given, so a two-byte local would be overrun.
 *  * The mask is applied UNCONDITIONALLY, in the "andi $v1, $v1, 0xC000"
 *    filling the status test's delay slot at 0x801CFBF8 -- so the assignment
 *    sits above the `if`, not inside it.
 *
 * The compares are "ori"-built constants rather than "addiu" because 0x8000
 * and 0xC000 do not fit a sign-extended 16-bit immediate.
 *
 * Boundaries: 4-byte pad below at 0x801CFBCC, 12-byte pad above at 0x801CFC44.
 * Both ends pad-proved.
 */
#include "common.h"
#include "siint.h"
#include "controller.h"

s32 osEepromProbe(OSMesgQueue *mq) {
    s32 ret;
    u16 type;
    OSContStatus sdata;

    __osSiGetAccess();
    ret = __osEepStatus(mq, &sdata);
    type = sdata.type & (CONT_EEPROM | CONT_EEP16K);

    if (ret == 0) {
        switch (type) {
            case CONT_EEPROM:
                ret = EEPROM_TYPE_4K;
                break;
            case CONT_EEPROM | CONT_EEP16K:
                ret = EEPROM_TYPE_16K;
                break;
            default:
                ret = 0;
                break;
        }
    } else {
        ret = 0;
    }

    __osSiRelAccess();
    return ret;
}
