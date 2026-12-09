/* io/conteepread.c -- the EEPROM page reader, vram 0x801D0030-0x801D0280. Two
 * functions, 148 instructions, no pad between them:
 *
 *   0x801D0030  osEepromRead
 *   0x801D01C4  __osPackEepReadData
 *
 * osEepromRead takes the SI access queue, asks conteepwrite.c's __osEepStatus
 * what is fitted, refuses an address past the part's last page, waits out the
 * busy bit, then sends one read command through the shared PIF image at
 * 0x802AE950 and copies the eight data bytes out of the record that comes
 * back. __osPackEepReadData builds that command. It is called from the one
 * site at 0x801D00D8 and from nowhere else in the ROM, hence `static`.
 *
 * What the ROM decides, and where it parts from the reference decompilations
 * (ultralib, libreultra):
 *
 *  * This is the OLDER of the two shapes ultralib carries (its pre-2.0J arm),
 *    and every difference is visible: each failure releases the queue and
 *    returns on the spot, so __osSiRelAccess is called from three places
 *    (0x801D0098, 0x801D00B0, 0x801D019C); a status failure returns the
 *    constant 8 rather than the callee's code; and the range test is
 *    "address > 64" -- "sltiu $v0, $v0, 0x41" at 0x801D008C -- where the later
 *    source has ">=". Page 64 of a 4-kbit part therefore passes. The packer
 *    likewise still has the two fill loops the later source dropped: fifteen
 *    words of 0xFF over the image and eight zero bytes over the record's data.
 *  * An out-of-range address returns -1. ultralib spells that with a named
 *    constant; libreultra's 2.0I header has no such name and the ROM gives
 *    only the "addiu $v0, $zero, -0x1" at 0x801D00A4, so it is a literal here.
 *  * The 16-kbit arm tests a u8 against 256, which cannot be true, and leaves
 *    no instruction: 0xC000 goes straight to the wait loop at 0x801D00A8.
 *  * The four-byte skip over the controller channels is a real LOOP whose
 *    body is only "ptr++": "addiu $v0, $v0, -0x1" / "bgez" / "addiu $s2, $s2,
 *    0x1" at 0x801D0130. `ptr += 4` comes out four instructions short.
 *    `ptr` is initialised in its declaration, above the first call; assigned
 *    beside the loop instead it never needs a callee-saved register and the
 *    frame shrinks to 0x38.
 *  * The two __osSiRawStartDma results are discarded -- $v0 is overwritten
 *    with the constant 4 straight after the second call -- so the references'
 *    "ret =" on those two lines has no trace here and is not written. The
 *    same goes for their dead "ret = 0" and "i = 0" initialisers.
 *  * Frame: the status at 0x10($sp), the 12-byte record at 0x18($sp). BLK
 *    locals take slots in declaration order, so `sdata` is declared before
 *    `eepromformat` -- the opposite order to osEepromWrite, and both agree
 *    with the references.
 *  * `address` is a u8 PARAMETER: kept whole in $s0 and re-masked at each use
 *    ("andi $v0, $s0, 0xFF" for the range test, "andi $a0, $s0, 0xFF" in the
 *    packer call's delay slot), as in conteeplongread.c.
 *
 * .bss: __osEepPifRam, 0x802AE950-0x802AE990, the EEPROM objects' PIF image.
 * Both this object and conteepwrite.c use it and both sit between
 * controller.c and pimgr.c in text, so the ROM cannot say which defines it;
 * the references define it here, and that is followed (notes/SDK_DATA.md).
 *
 * Boundaries: FLUSH on BOTH sides -- 0x801D0030 and 0x801D0280 are both 16-byte
 * boundaries reached with no pad. Two bets, argued from the reference's file
 * split and from the fact that osEepromLongRead (0x801D0370) calls
 * osEepromRead rather than being part of it.
 */
#include "common.h"
#include <PR/os_internal.h>
#include "siint.h"
#include "controller.h"

OSPifRam __osEepPifRam;

extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);

static void __osPackEepReadData(u8 address);

s32 osEepromRead(OSMesgQueue *mq, u8 address, u8 *buffer) {
    s32 ret;
    s32 i;
    u16 type;
    u8 *ptr = (u8 *)__osEepPifRam.ramarray;
    OSContStatus sdata;
    __OSContEepromFormat eepromformat;

    __osSiGetAccess();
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

    __osPackEepReadData(address);
    __osSiRawStartDma(OS_WRITE, &__osEepPifRam);
    osRecvMesg(mq, NULL, OS_MESG_BLOCK);
    __osSiRawStartDma(OS_READ, &__osEepPifRam);
    __osContLastCmd = CONT_CMD_READ_EEPROM;
    osRecvMesg(mq, NULL, OS_MESG_BLOCK);

    for (i = 0; i < MAXCONTROLLERS; i++) {
        ptr++;
    }

    eepromformat = *(__OSContEepromFormat *)ptr;
    ret = CHNL_ERR(eepromformat);

    if (ret == 0) {
        for (i = 0; i < ARRLEN(eepromformat.data); i++) {
            *buffer++ = eepromformat.data[i];
        }
    }

    __osSiRelAccess();
    return ret;
}

static void __osPackEepReadData(u8 address) {
    u8 *ptr = (u8 *)__osEepPifRam.ramarray;
    __OSContEepromFormat eepromformat;
    s32 i;

    for (i = 0; i < ARRLEN(__osEepPifRam.ramarray); i++) {
        __osEepPifRam.ramarray[i] = CONT_CMD_NOP;
    }
    __osEepPifRam.pifstatus = CONT_CMD_EXE;

    eepromformat.txsize = CONT_CMD_READ_EEPROM_TX;
    eepromformat.rxsize = CONT_CMD_READ_EEPROM_RX;
    eepromformat.cmd = CONT_CMD_READ_EEPROM;
    eepromformat.address = address;

    for (i = 0; i < ARRLEN(eepromformat.data); i++) {
        eepromformat.data[i] = 0;
    }

    for (i = 0; i < MAXCONTROLLERS; i++) {
        *ptr++ = 0;
    }

    *(__OSContEepromFormat *)ptr = eepromformat;
    ptr += sizeof(__OSContEepromFormat);
    ptr[0] = CONT_CMD_END;
}
