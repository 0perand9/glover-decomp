/* io/controller.c -- controller bring-up, vram 0x801CF8C0-0x801CFBCC. Three
 * functions, 195 instructions, no pad between them:
 *
 *   0x801CF8C0  osContInit
 *   0x801CFA5C  __osContGetInitData
 *   0x801CFB10  __osPackRequestData
 *
 * osContInit runs once: it waits until half a second of counter time has
 * passed since boot, sends a status request for four joyports to the PIF,
 * reads the answer back, and reports which ports answered. The other two are
 * its command builder and its reply parser, called from it and from nowhere
 * else in the image.
 *
 * What the ROM decides:
 *
 *  * The wait is a 64-bit unsigned compare against 0x165A0BC = 23437500,
 *    which is 500000 us at 46.875 counts/us. cc1 splits it on the high word
 *    -- "bnel $s2, $zero" at 0x801CF91C skips the wait if the high word is
 *    non-zero -- and tests the low word as "0x165A0BB < lo" at 0x801CF934.
 *    The countdown handed to osSetTimer is the same constant minus the time,
 *    the sltu/subu/subu/subu borrow chain at 0x801CF970.
 *  * `mytimer` is declared before `timerMesgQueue`. Aggregate locals take
 *    their stack slots in declaration order and the ROM has the timer at
 *    0x20($sp) and the queue at 0x40($sp); swapped, the two addresses trade
 *    callee-saved registers and 21 of the 195 words differ.
 *  * `dummy` does double duty and that is the ROM's, not a transcription
 *    slip: its ADDRESS is the one-slot buffer of the local queue, the message
 *    the timer posts ("sw $s0, 0x1C($sp)" at 0x801CF990), and the receive
 *    slot of all three osRecvMesg calls.
 *  * __osSiCreateAccessQueue is called out of line, the jal at 0x801CFA10 --
 *    the body io/siacs.c emits for its non-static `__inline`.
 *  * In __osPackRequestData the pointer is set up AFTER the status-word
 *    store. cse then has the status word's address in hand and derives the
 *    image base from it: "addiu $v1, $v1, %lo(image+0x3C)" followed by
 *    "addiu $a3, $v1, -0x3C" at 0x801CFB38-0x801CFB3C, with the clearing
 *    loop taking its own lui/addiu for image+0x38. Set up ahead of the loop
 *    instead, the way io/contreaddata.c's twin has it, 45 of the 195 words
 *    differ.
 *  * The clearing loop is cc1's reversal of an ascending fifteen-word loop,
 *    as in the twin.
 *  * `cmd` is a u8 parameter, stored straight from $a1 with no mask, and
 *    `bits` is a u8 local -- promoted to a full register and never masked,
 *    then stored with an "sb".
 *
 * What it does not decide: whether `ret` is also assigned from the
 * write-direction __osSiRawStartDma (dropping that assignment, and the
 * initial zero, compiles to the same 195 words); whether the image is passed
 * as `&__osContPifRam` or as its `ramarray` member; and whether the
 * initialised flag is signed. Both references agree on the first, differ on
 * the other two.
 *
 * The object's state. The ran-once flag at 0x801F54C0 is .data, not .bss, for
 * the reason io/siacs.c gives for its own sixteen bytes below: it is
 * explicitly zero-initialised. Only osContInit touches it, so the ROM cannot
 * say whether it was `static`; it is left external because both references
 * have it so and its name carries the library's global prefix. The six
 * uninitialised globals are commons, laid out
 *
 *   0x802AE8C0  __osEepromTimer      0x20
 *   0x802AE8E0  __osEepromTimerQ     0x18
 *   0x802AE8F8  __osEepromTimerMsg   4
 *   0x802AE8FC  __osMaxControllers   1
 *   0x802AE900  __osContPifRam       0x40
 *   0x802AE940  __osContLastCmd      1
 *
 * with each one on the power-of-two boundary at or above its size, capped at
 * 16 -- the rule io/siacs.c records -- so every gap is accounted for (three
 * bytes ahead of the PIF image, none anywhere else) and the block runs
 * without a hole from the first 16-byte boundary above siacs.c's queue.
 * __osEepromTimer is in the block although nothing in this object touches
 * it: commons follow text order here, siacs.c's block is closed below it and
 * this is the next object up. That all six are this object's, and not the
 * top few some later object's, is both references' word plus that position;
 * the ROM has no way to mark where one object's commons end.
 *
 * They are declared `extern` in controller.h and their bytes stay in the
 * .bss filler, because this build cannot place them. The ROM's order is not
 * sorted by alignment in either direction -- 16, 16, 4, 1, 16, 1 -- and the
 * link sorts each object's commons ascending by alignment, which io/siacs.c
 * and io/piacs.c need. Measured, with all six defined here in the ROM's
 * order and the filler split at 0x802AE8C0: ld lays them out __osContLastCmd
 * 0x802AE8C0, __osMaxControllers 0x802AE8C1, __osEepromTimerMsg 0x802AE8C4,
 * __osContPifRam 0x802AE8D0, __osEepromTimer 0x802AE910, __osEepromTimerQ
 * 0x802AE930 -- a block of 0x88 where the ROM's is 0x81. The sort is on
 * alignment, so no declaration order can put the 0x18 queue below its own
 * 4-byte buffer, which is where the ROM has it (and the reverse of siacs.c's
 * pair). Same position as io/leodiskinit.c over __osDiskHandle.
 *
 * What the order says about the source, as far as it can be taken. It is
 * neither reference's definition order (both: PIF image, last-command byte,
 * controller count, then timer, timer queue, timer message). If the original
 * linker took an object's commons in the order its assembly lists them --
 * the reading IO_REST_NOTES gives for siacs.c -- then the list is this cc1's
 * `.comm` order, and that is measured: cc1-sn0001 emits them at the end of
 * the file in order of each symbol's FIRST declaration, so an `extern` in a
 * header ahead of the definitions decides it and the definitions' own order
 * does not. On that reading the ROM's order is the order Glover's SDK first
 * declared these six, most likely in its controller header (the one
 * reference that ships such a header has them in a third order again); the
 * externs in controller.h are written in the ROM's. It is a reading and not
 * a measurement -- the original linker is not available to test.
 *
 * Boundaries: 8-byte pad below at 0x801CF8B8, 4-byte pad above at 0x801CFBCC.
 */
#include <PR/os_internal.h>
#include "siint.h"
#include "controller.h"

extern void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 msgCount);
extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);
extern OSTime osGetTime(void);
extern s32 osSetTimer(OSTimer *t, OSTime countdown, OSTime interval, OSMesgQueue *mq, OSMesg msg);

/* Counter ticks per microsecond is 46.875, three quarters of the 62.5 MHz
 * clock. The ROM holds only the folded product for 500000; the factored
 * spelling is the SDK's public macro and is not recoverable from here. */
#define OS_CPU_COUNTER       (OS_CLOCK_RATE * 3 / 4)
#define OS_USEC_TO_CYCLES(n) (((u64)(n) * (OS_CPU_COUNTER / 15625LL)) / (1000000LL / 15625LL))

#define HALF_A_SECOND OS_USEC_TO_CYCLES(500000)

u32 __osContinitialized = 0;

/* The object's .bss, 0x802AE8C0-0x802AE941: six commons, laid out in the
 * order controller.h first declares them (cc1 writes `.comm` lines in
 * first-declaration order) with the SDK linker's power-of-two-capped-at-16
 * alignment -- 16, 16, 4, 1, 16, 1, which is no sort by alignment, so this
 * object takes SDK_COMM_IN_ORDER (Makefile; notes/SDK_DATA.md). */
OSTimer     __osEepromTimer;
OSMesgQueue __osEepromTimerQ;
OSMesg      __osEepromTimerMsg;
u8          __osMaxControllers;
OSPifRam    __osContPifRam;
u8          __osContLastCmd;

s32 osContInit(OSMesgQueue *mq, u8 *bitpattern, OSContStatus *data) {
    OSMesg dummy;
    s32 ret;
    OSTime t;
    OSTimer mytimer;
    OSMesgQueue timerMesgQueue;

    ret = 0;
    if (__osContinitialized) {
        return ret;
    }
    __osContinitialized = TRUE;

    t = osGetTime();
    if (t < HALF_A_SECOND) {
        osCreateMesgQueue(&timerMesgQueue, &dummy, 1);
        osSetTimer(&mytimer, HALF_A_SECOND - t, 0, &timerMesgQueue, &dummy);
        osRecvMesg(&timerMesgQueue, &dummy, OS_MESG_BLOCK);
    }

    __osMaxControllers = MAXCONTROLLERS;
    __osPackRequestData(CONT_CMD_REQUEST_STATUS);

    ret = __osSiRawStartDma(OS_WRITE, &__osContPifRam);
    osRecvMesg(mq, &dummy, OS_MESG_BLOCK);

    ret = __osSiRawStartDma(OS_READ, &__osContPifRam);
    osRecvMesg(mq, &dummy, OS_MESG_BLOCK);

    __osContGetInitData(bitpattern, data);
    __osContLastCmd = CONT_CMD_REQUEST_STATUS;
    __osSiCreateAccessQueue();
    osCreateMesgQueue(&__osEepromTimerQ, &__osEepromTimerMsg, 1);

    return ret;
}

void __osContGetInitData(u8 *pattern, OSContStatus *data) {
    u8 *ptr;
    __OSContRequesFormat requestformat;
    int i;
    u8 bits;

    bits = 0;
    ptr = (u8 *)&__osContPifRam;
    for (i = 0; i < __osMaxControllers; i++, ptr += sizeof(__OSContRequesFormat), data++) {
        requestformat = *(__OSContRequesFormat *)ptr;
        data->errno = CHNL_ERR(requestformat);
        if (data->errno == 0) {
            data->type = (requestformat.typel << 8) | requestformat.typeh;
            data->status = requestformat.status;
            bits |= 1 << i;
        }
    }
    *pattern = bits;
}

void __osPackRequestData(u8 cmd) {
    u8 *ptr;
    __OSContRequesFormat requestformat;
    int i;

    for (i = 0; i < ARRLEN(__osContPifRam.ramarray); i++) {
        __osContPifRam.ramarray[i] = 0;
    }

    __osContPifRam.pifstatus = CONT_CMD_EXE;
    ptr = (u8 *)&__osContPifRam;
    requestformat.dummy = CONT_CMD_NOP;
    requestformat.txsize = CONT_CMD_REQUEST_STATUS_TX;
    requestformat.rxsize = CONT_CMD_REQUEST_STATUS_RX;
    requestformat.cmd = cmd;
    requestformat.typeh = CONT_CMD_NOP;
    requestformat.typel = CONT_CMD_NOP;
    requestformat.status = CONT_CMD_NOP;
    requestformat.dummy1 = CONT_CMD_NOP;

    for (i = 0; i < __osMaxControllers; i++) {
        *(__OSContRequesFormat *)ptr = requestformat;
        ptr += sizeof(__OSContRequesFormat);
    }
    *ptr = CONT_CMD_END;
}
