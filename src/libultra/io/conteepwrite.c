/* io/conteepwrite.c -- the EEPROM page writer and the status probe every
 * EEPROM object shares, vram 0x801CFC50-0x801D0030. Three functions, 248
 * instructions, no pad between them:
 *
 *   0x801CFC50  osEepromWrite
 *   0x801CFDD8  __osPackEepWriteData
 *   0x801CFE9C  __osEepStatus
 *
 * osEepromWrite is osEepromRead with the data going the other way: take the
 * SI access queue, ask what is fitted, refuse an address past the last page,
 * wait out the busy bit, send one write command through the PIF image at
 * 0x802AE950 and return the channel error bits of the record that comes back.
 * __osPackEepWriteData builds the command; its one caller is 0x801CFD10, hence
 * `static`. __osEepStatus sends a status request on the EEPROM channel and
 * unpacks the answer into the caller's OSContStatus. It is the function that
 * fixes the grouping: osEepromProbe (0x801CFBE8) and osEepromRead (0x801D005C,
 * 0x801D00C0) both call INTO this object for it.
 *
 * __osEepPifRam, the 64-byte image at 0x802AE950, is declared extern and
 * OWNERSHIP IS PENDING: its bytes are still in the .bss filler. The reference
 * decompilations (ultralib, libreultra) define it in conteepread.c; nothing in
 * the code of either object here says which of them owns it.
 *
 * What the ROM decides, and where it parts from the references:
 *
 *  * osEepromWrite calls __osEepStatus TWICE in a row with the same arguments,
 *    at 0x801CFC84 and 0x801CFC90, and uses only the second result.
 *    osEepromRead calls it once. This is ultralib's pre-2.0J arm; its later
 *    source dropped the duplicate.
 *  * The rest of the pre-2.0J shape is here too, exactly as in conteepread.c:
 *    each failure releases the queue and returns on the spot (__osSiRelAccess
 *    at 0x801CFCCC, 0x801CFCE4 and 0x801CFDAC), a status failure returns the
 *    constant 8, the range test is "address > 64" ("sltiu $v0, $v0, 0x41" at
 *    0x801CFCC0) returning a literal -1, and the 16-kbit arm's u8-against-256
 *    test leaves no instruction. The packer fills all fifteen command words
 *    with 0xFF before building its record.
 *  * __osEepStatus leaves __osContLastCmd at 0, the status-request command --
 *    "sb $zero" at 0x801CFF7C. ultralib's 2.0J-and-later source stores 0xFE
 *    there.
 *  * __osEepStatus's first loop clears SIXTEEN words, indexing the
 *    fifteen-word command array one past its end and so through the status
 *    word at 0x802AE98C: "addiu $v0, $zero, 0xF" counting down to -1 from
 *    that address. The very next statement then sets the status word to 1
 *    through that same address. Both references have the overrun.
 *  * __osEepStatus ends in a test that cannot matter -- return the error byte
 *    if it is non-zero, otherwise 0 -- and the test is in the ROM as
 *    "sltu $v0, $zero, $a0" / "negu" / "and $v0, $a0, $v0" at 0x801D0008.
 *    A bare "return data->errno" is three instructions shorter. The byte is
 *    re-read from the caller's structure ("lbu $a0, 0x3($s2)") rather than
 *    taken from the register it was just computed in.
 *  * After the reply comes back __osEepStatus's four-byte skip STORES zeros as
 *    it goes ("sb $zero, 0x0($a2)" at 0x801CFFAC); osEepromWrite's skip at
 *    0x801CFD68 is the same loop with an empty body, as in osEepromRead.
 *    `ptr` in osEepromWrite is initialised in its declaration and rides in
 *    $s2 across every call.
 *  * Only __osEepStatus's second __osSiRawStartDma result is used (moved to
 *    $s0 in osRecvMesg's delay slot at 0x801CFF98). The other three DMA
 *    results in this file are discarded, so the references' "ret =" on those
 *    lines has no trace here and is not written; nor are their dead "ret = 0"
 *    initialisers. For the same reason the first of osEepromWrite's two
 *    status calls is written as a bare call.
 *  * Frame of osEepromWrite: the 12-byte record at 0x10($sp), the status at
 *    0x20($sp). BLK locals take slots in declaration order, so `eepromformat`
 *    is declared before `sdata` -- the opposite order to osEepromRead.
 *  * `address` is a u8 PARAMETER, re-masked at both uses.
 *
 * This file includes conteep_pending.h INSTEAD of controller.h, because that
 * header's __osEepStatus prototype (u16 *) is not this function's -- see the
 * note at the top of conteep_pending.h.
 *
 * Boundaries: 12-byte pad below at 0x801CFC44. FLUSH above: osEepromRead starts
 * on the 16-byte boundary at 0x801D0030 with no pad. The bet is argued from
 * the reference closure -- these three are one file there and the next two
 * are another -- and from the call direction, since conteepread.c calls INTO
 * this object (for __osEepStatus) and not the other way round.
 */
#include "common.h"
#include <PR/os_internal.h>
#include "siint.h"
#include "conteep_pending.h"

static void __osPackEepWriteData(u8 address, u8 *buffer);

s32 osEepromWrite(OSMesgQueue *mq, u8 address, u8 *buffer) {
    s32 ret;
    s32 i;
    u16 type;
    u8 *ptr = (u8 *)__osEepPifRam.ramarray;
    __OSContEepromFormat eepromformat;
    OSContStatus sdata;

    __osSiGetAccess();
    __osEepStatus(mq, &sdata);
    ret = __osEepStatus(mq, &sdata);
    type = sdata.type & (CONT_EEPROM | CONT_EEP16K);

    if (ret != 0) {
        __osSiRelAccess();
        return CONT_NO_RESPONSE_ERROR;
    }

    switch (type) {
        case CONT_EEPROM:
            if (address > EEPROM_MAXBLOCKS) {
                __osSiRelAccess();
                return -1;
            }
            break;
        case CONT_EEPROM | CONT_EEP16K:
            if (address > EEP16K_MAXBLOCKS) {
                __osSiRelAccess();
                return -1;
            }
            break;
        default:
            __osSiRelAccess();
            return CONT_NO_RESPONSE_ERROR;
    }

    while (sdata.status & CONT_EEPROM_BUSY) {
        __osEepStatus(mq, &sdata);
    }

    __osPackEepWriteData(address, buffer);
    __osSiRawStartDma(OS_WRITE, &__osEepPifRam);
    osRecvMesg(mq, NULL, OS_MESG_BLOCK);
    __osSiRawStartDma(OS_READ, &__osEepPifRam);
    __osContLastCmd = CONT_CMD_WRITE_EEPROM;
    osRecvMesg(mq, NULL, OS_MESG_BLOCK);

    for (i = 0; i < MAXCONTROLLERS; i++) {
        ptr++;
    }

    eepromformat = *(__OSContEepromFormat *)ptr;
    ret = CHNL_ERR(eepromformat);

    __osSiRelAccess();
    return ret;
}

static void __osPackEepWriteData(u8 address, u8 *buffer) {
    u8 *ptr = (u8 *)__osEepPifRam.ramarray;
    __OSContEepromFormat eepromformat;
    s32 i;

    for (i = 0; i < ARRLEN(__osEepPifRam.ramarray); i++) {
        __osEepPifRam.ramarray[i] = CONT_CMD_NOP;
    }
    __osEepPifRam.pifstatus = CONT_CMD_EXE;

    eepromformat.txsize = CONT_CMD_WRITE_EEPROM_TX;
    eepromformat.rxsize = CONT_CMD_WRITE_EEPROM_RX;
    eepromformat.cmd = CONT_CMD_WRITE_EEPROM;
    eepromformat.address = address;

    for (i = 0; i < ARRLEN(eepromformat.data); i++) {
        eepromformat.data[i] = *buffer++;
    }

    for (i = 0; i < MAXCONTROLLERS; i++) {
        *ptr++ = 0;
    }

    *(__OSContEepromFormat *)ptr = eepromformat;
    ptr += sizeof(__OSContEepromFormat);
    ptr[0] = CONT_CMD_END;
}

s32 __osEepStatus(OSMesgQueue *mq, OSContStatus *data) {
    s32 ret;
    s32 i;
    u8 *ptr;
    __OSContRequesFormat requestformat;

    for (i = 0; i < ARRLEN(__osEepPifRam.ramarray) + 1; i++) {
        __osEepPifRam.ramarray[i] = 0;
    }
    __osEepPifRam.pifstatus = CONT_CMD_EXE;

    ptr = (u8 *)__osEepPifRam.ramarray;
    for (i = 0; i < MAXCONTROLLERS; i++) {
        *ptr++ = 0;
    }

    requestformat.dummy = CONT_CMD_NOP;
    requestformat.txsize = CONT_CMD_REQUEST_STATUS_TX;
    requestformat.rxsize = CONT_CMD_REQUEST_STATUS_RX;
    requestformat.cmd = CONT_CMD_REQUEST_STATUS;
    requestformat.typeh = CONT_CMD_NOP;
    requestformat.typel = CONT_CMD_NOP;
    requestformat.status = CONT_CMD_NOP;
    requestformat.dummy1 = CONT_CMD_NOP;
    *(__OSContRequesFormat *)ptr = requestformat;
    ptr += sizeof(__OSContRequesFormat);
    *ptr = CONT_CMD_END;

    __osSiRawStartDma(OS_WRITE, &__osEepPifRam);
    osRecvMesg(mq, NULL, OS_MESG_BLOCK);
    __osContLastCmd = CONT_CMD_REQUEST_STATUS;
    ret = __osSiRawStartDma(OS_READ, &__osEepPifRam);
    osRecvMesg(mq, NULL, OS_MESG_BLOCK);

    if (ret != 0) {
        return ret;
    }

    ptr = (u8 *)__osEepPifRam.ramarray;
    for (i = 0; i < MAXCONTROLLERS; i++) {
        *ptr++ = 0;
    }

    requestformat = *(__OSContRequesFormat *)ptr;
    data->errno = CHNL_ERR(requestformat);
    data->type = (requestformat.typel << 8) | requestformat.typeh;
    data->status = requestformat.status;

    if (data->errno != 0) {
        return data->errno;
    }
    return 0;
}
