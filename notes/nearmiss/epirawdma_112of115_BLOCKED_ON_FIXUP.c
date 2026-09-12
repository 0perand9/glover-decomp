#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "src/libultra/io/piint.h"

#define PI_DRAM_ADDR_REG 0x04600000
#define PI_CART_ADDR_REG 0x04600004
#define PI_RD_LEN_REG    0x04600008
#define PI_WR_LEN_REG    0x0460000C

#define PI_BSD_DOM1_LAT_REG 0x04600014
#define PI_BSD_DOM1_PWD_REG 0x04600018
#define PI_BSD_DOM1_PGS_REG 0x0460001C
#define PI_BSD_DOM1_RLS_REG 0x04600020
#define PI_BSD_DOM2_LAT_REG 0x04600024
#define PI_BSD_DOM2_PWD_REG 0x04600028
#define PI_BSD_DOM2_PGS_REG 0x0460002C
#define PI_BSD_DOM2_RLS_REG 0x04600030

#define K0_TO_PHYS(x) ((u32)(x) & 0x1FFFFFFF)

#define PI_DOMAIN1 0
#define PI_DOMAIN2 1

typedef struct OSPiHandle_s {
    /* 0x00 */ struct OSPiHandle_s *next;
    /* 0x04 */ u8 type;
    /* 0x05 */ u8 latency;
    /* 0x06 */ u8 pageSize;
    /* 0x07 */ u8 relDuration;
    /* 0x08 */ u8 pulse;
    /* 0x09 */ u8 domain;
    /* 0x0C */ u32 baseAddress;
    /* 0x10 */ u32 speed;
    /* 0x14 */ u32 transferInfo[0x18];
} OSPiHandle;

extern OSPiHandle *D_801F55E0[];

s32 __osEPiRawStartDma(OSPiHandle *pihandle, s32 dir, u32 devAddr, void *dramAddr, u32 size) {
    u32 stat;
    OSPiHandle *curr;
    s32 domain;

    WAIT_ON_IOBUSY(stat);

    domain = pihandle->domain;
    curr = D_801F55E0[domain];
    if (curr != pihandle) {
        if (domain == PI_DOMAIN1) {
            if (curr->latency != pihandle->latency) {
                IO_WRITE(PI_BSD_DOM1_LAT_REG, pihandle->latency);
            }
            if (curr->pageSize != pihandle->pageSize) {
                IO_WRITE(PI_BSD_DOM1_PGS_REG, pihandle->pageSize);
            }
            if (curr->relDuration != pihandle->relDuration) {
                IO_WRITE(PI_BSD_DOM1_RLS_REG, pihandle->relDuration);
            }
            if (curr->pulse != pihandle->pulse) {
                IO_WRITE(PI_BSD_DOM1_PWD_REG, pihandle->pulse);
            }
        } else {
            if (curr->latency != pihandle->latency) {
                IO_WRITE(PI_BSD_DOM2_LAT_REG, pihandle->latency);
            }
            if (curr->pageSize != pihandle->pageSize) {
                IO_WRITE(PI_BSD_DOM2_PGS_REG, pihandle->pageSize);
            }
            if (curr->relDuration != pihandle->relDuration) {
                IO_WRITE(PI_BSD_DOM2_RLS_REG, pihandle->relDuration);
            }
            if (curr->pulse != pihandle->pulse) {
                IO_WRITE(PI_BSD_DOM2_PWD_REG, pihandle->pulse);
            }
        }
        D_801F55E0[domain] = pihandle;
    }

    IO_WRITE(PI_DRAM_ADDR_REG, osVirtualToPhysical(dramAddr));
    IO_WRITE(PI_CART_ADDR_REG, K0_TO_PHYS(pihandle->baseAddress | devAddr));

    switch (dir) {
        case OS_READ:
            IO_WRITE(PI_WR_LEN_REG, size - 1);
            break;
        case OS_WRITE:
            IO_WRITE(PI_RD_LEN_REG, size - 1);
            break;
        default:
            return -1;
    }
    return 0;
}
