#ifndef _OS_INTERNAL_H_
#define _OS_INTERNAL_H_

#include "common.h"

/* Uncached (kseg1) access to the RCP register block -- the lone
 * "| 0xA0000000" the ROM shows at every one of these accessors. */
#define IO_READ(addr)        (*(volatile u32 *)(((addr) | 0xA0000000)))
#define IO_WRITE(addr, data) (*(volatile u32 *)(((addr) | 0xA0000000)) = (u32)(data))

#define OS_READ  0
#define OS_WRITE 1

extern u32 osVirtualToPhysical(void *);

#endif
