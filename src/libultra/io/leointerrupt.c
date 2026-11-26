/* io/leointerrupt -- the two resume helpers are C; __osLeoInterrupt itself
 * is still assembly.
 *
 * Three functions, no pad between them:
 *
 *   0x801D0C90  __osLeoInterrupt
 *   0x801D119C  __osLeoAbnormalResume
 *   0x801D126C  __osLeoResume
 *
 * The first is named outright by the 64DD ASIC registers it reads -- 0xA5000508
 * and 0xA5000510, which nothing else in the ROM touches -- and by its use of
 * __OSGlobalIntMask (0x801F43E0). The other two are called from it and from
 * nowhere else, and the reference file holds exactly these three in this
 * order.
 *
 * Boundaries: 12-byte pad below at 0x801D0C84. FLUSH above: osDriveRomInit starts on the
 * 16-byte boundary at 0x801D1320 with no pad. The bet is argued from subsystem
 * -- the interrupt handler and the rom-init accessor are different files in
 * every reference layout -- and from the call graph, which does not cross.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "piint.h"

extern OSPiHandle *__osDiskHandle;

/* The PI event's slot in __osEventStateTab: the two loads in __osLeoResume
 * are of 0x802AD5A0 and 0x802AD5A4, which is the table base 0x802AD560 plus
 * eight 8-byte entries. io/pimgr.c installs the same number. */
#define OS_EVENT_PI 8

static void __osLeoAbnormalResume(void);
static void __osLeoResume(void);

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/leointerrupt/__osLeoInterrupt.s")

static void __osLeoAbnormalResume(void) {
    __OSTranxInfo *info;
    u32 pi_stat;

    info = &__osDiskHandle->transferInfo;
    WAIT_ON_IOBUSY(pi_stat);
    IO_WRITE(LEO_BM_CTL, info->bmCtlShadow | LEO_BM_CTL_RESET);
    WAIT_ON_IOBUSY(pi_stat);
    IO_WRITE(LEO_BM_CTL, info->bmCtlShadow);
    __osLeoResume();
    IO_WRITE(PI_STATUS_REG, PI_CLR_INTR);
    __OSGlobalIntMask |= OS_IM_PI;
}

static void __osLeoResume(void) {
    __OSEventState *es;
    OSMesgQueue *mq;
    s32 last;

    es = &__osEventStateTab[OS_EVENT_PI];
    mq = es->messageQueue;
    if (mq == NULL || mq->validCount >= mq->msgCount) {
        return;
    }
    last = (mq->first + mq->validCount) % mq->msgCount;
    mq->msg[last] = es->message;
    mq->validCount++;
    if (mq->mtqueue->next != NULL) {
        __osEnqueueThread(&__osRunQueue, __osPopThread(&mq->mtqueue));
    }
}
