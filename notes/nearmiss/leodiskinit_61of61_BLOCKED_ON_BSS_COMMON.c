#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "src/libultra/io/piint.h"

#define DEVICE_TYPE_LEO 2

extern void bzero(void *, s32);
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32);
extern OSPiHandle *__osPiTable;

OSPiHandle LeoDiskHandle;
OSPiHandle *__osDiskHandle;

OSPiHandle *osLeoDiskInit(void) {
    u32 saveMask;

    LeoDiskHandle.type = DEVICE_TYPE_LEO;
    LeoDiskHandle.baseAddress = 0xA5000000;
    LeoDiskHandle.latency = 3;
    LeoDiskHandle.pulse = 6;
    LeoDiskHandle.pageSize = 6;
    LeoDiskHandle.domain = PI_DOMAIN2;
    LeoDiskHandle.relDuration = 2;

    IO_WRITE(PI_BSD_DOM2_LAT_REG, 3);
    IO_WRITE(PI_BSD_DOM2_PWD_REG, 6);
    IO_WRITE(PI_BSD_DOM2_PGS_REG, 6);
    IO_WRITE(PI_BSD_DOM2_RLS_REG, 2);

    LeoDiskHandle.speed = 0;

    bzero(&LeoDiskHandle.transferInfo, 0x60);

    saveMask = __osDisableInt();
    LeoDiskHandle.next = __osPiTable;
    __osPiTable = &LeoDiskHandle;
    __osDiskHandle = &LeoDiskHandle;
    __osRestoreInt(saveMask);

    return &LeoDiskHandle;
}
