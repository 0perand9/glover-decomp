#ifndef _PIINT_H_
#define _PIINT_H_

#include <PR/rcp.h>

/* The SDK's PI busy-wait, named as libreultra's src/io/pirawread.c calls it.
 * The shape is read off the ROM at 0x801D0414-0x801D043C: PI_STATUS_REG is
 * loaded once before the test and again at the top of each iteration, which is
 * what a leading read followed by a while loop produces. A plain
 * "while (IO_READ(PI_STATUS_REG) & 3);" does not, because it would re-test
 * before the first load. */
#define WAIT_ON_IOBUSY(stat)                                    \
    stat = IO_READ(PI_STATUS_REG);                              \
    while (stat & (PI_STATUS_DMA_BUSY | PI_STATUS_IO_BUSY)) {   \
        stat = IO_READ(PI_STATUS_REG);                          \
    }

#endif
