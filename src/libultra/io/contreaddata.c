/* io/contreaddata.c -- the controller button/stick read, vram
 * 0x801CF530-0x801CF70C. Three functions, 119 instructions, no pad between
 * them:
 *
 *   0x801CF530  osContStartReadData
 *   0x801CF5B8  osContGetReadData
 *   0x801CF654  __osPackReadData
 *
 * The first takes the SI access queue, sends the read-buttons command block
 * to the PIF if the last block sent was something else, and starts the read
 * back; the second unpacks what came back into the caller's OSContPad array;
 * the third builds the command block. The object defines no data of its own:
 * the PIF image, the controller count and the last-command byte it works on
 * (0x802AE900, 0x802AE8FC, 0x802AE940) are io/controller.c's.
 *
 * What the ROM decides:
 *
 *  * osContStartReadData assigns `ret` from BOTH __osSiRawStartDma calls and
 *    returns only the second. Nothing of the first assignment survives in the
 *    code, so that half is the reference's reading rather than this ROM's;
 *    what the ROM does show is the result of the read-direction call parked
 *    in $s0 across __osSiRelAccess ("addu $s0, $v0, $zero" in that call's
 *    delay slot at 0x801CF5A0).
 *  * The write-direction wait passes a NULL message pointer --
 *    "addu $a1, $zero, $zero" at 0x801CF574 -- where osContInit hands
 *    osRecvMesg the address of a local.
 *  * In __osPackReadData the pointer is set up BEFORE the clearing loop: the
 *    image address is materialised once into $a3 at 0x801CF658 and the loop's
 *    walking pointer is derived from it ("addiu $v0, $a3, 0x38"). Assigning
 *    it after the status store, as __osPackRequestData does, costs that
 *    sharing and reorders the tail (74 of the 119 words match). The two pack
 *    functions really are written differently here.
 *  * The clearing loop counts DOWN from 14 with a pointer walking back from
 *    +0x38. That is cc1's loop reversal of an ordinary ascending
 *    `for (i = 0; i < 15; i++)`, not a descending loop in the source.
 *  * __osMaxControllers is re-read from memory at every loop test (the
 *    lui/lbu pairs at 0x801CF630 and 0x801CF6E4): the stores through `data`
 *    and `ptr` may alias it, so the bound is the global itself and not a
 *    local copy.
 *
 * Two spellings the codegen does not discriminate, recorded so nobody reads
 * a recovery into them: `&__osContPifRam` against `__osContPifRam.ramarray`
 * (one reference has each), and `0xFFFF` against `-1` for the button
 * halfword -- both give "ori $v0, $zero, 0xFFFF".
 *
 * Boundaries: 4-byte pads on both sides, at 0x801CF52C and 0x801CF70C.
 */
#include <PR/os_internal.h>
#include "siint.h"
#include "controller.h"

extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);

static void __osPackReadData(void);

s32 osContStartReadData(OSMesgQueue *mq) {
    s32 ret = 0;

    __osSiGetAccess();

    if (__osContLastCmd != CONT_CMD_READ_BUTTON) {
        __osPackReadData();
        ret = __osSiRawStartDma(OS_WRITE, &__osContPifRam);
        osRecvMesg(mq, NULL, OS_MESG_BLOCK);
    }

    ret = __osSiRawStartDma(OS_READ, &__osContPifRam);
    __osContLastCmd = CONT_CMD_READ_BUTTON;
    __osSiRelAccess();

    return ret;
}

void osContGetReadData(OSContPad *data) {
    u8 *ptr;
    __OSContReadFormat readformat;
    int i;

    ptr = (u8 *)&__osContPifRam;
    for (i = 0; i < __osMaxControllers; i++, ptr += sizeof(__OSContReadFormat), data++) {
        readformat = *(__OSContReadFormat *)ptr;
        data->errno = CHNL_ERR(readformat);
        if (data->errno == 0) {
            data->button = readformat.button;
            data->stick_x = readformat.stick_x;
            data->stick_y = readformat.stick_y;
        }
    }
}

static void __osPackReadData(void) {
    u8 *ptr;
    __OSContReadFormat readformat;
    int i;

    ptr = (u8 *)&__osContPifRam;
    for (i = 0; i < ARRLEN(__osContPifRam.ramarray); i++) {
        __osContPifRam.ramarray[i] = 0;
    }

    __osContPifRam.pifstatus = CONT_CMD_EXE;
    readformat.dummy = CONT_CMD_NOP;
    readformat.txsize = CONT_CMD_READ_BUTTON_TX;
    readformat.rxsize = CONT_CMD_READ_BUTTON_RX;
    readformat.cmd = CONT_CMD_READ_BUTTON;
    readformat.button = 0xFFFF;
    readformat.stick_x = -1;
    readformat.stick_y = -1;

    for (i = 0; i < __osMaxControllers; i++) {
        *(__OSContReadFormat *)ptr = readformat;
        ptr += sizeof(__OSContReadFormat);
    }

    *ptr = CONT_CMD_END;
}
