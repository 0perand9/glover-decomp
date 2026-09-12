#include <PR/os_internal.h>
#include "src/libultra/io/piint.h"

#define DEVICE_TYPE_INIT 1

extern void bzero(void *, s32);
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32);
extern OSPiHandle *__osPiTable;

OSPiHandle DriveRomHandle;

OSPiHandle *osDriveRomInit(void) {
    u32 saveMask;

    if (DriveRomHandle.baseAddress == 0xA6000000) {
        return &DriveRomHandle;
    }

    DriveRomHandle.type = DEVICE_TYPE_INIT;
    DriveRomHandle.baseAddress = 0xA6000000;
    DriveRomHandle.latency = 0x40;
    DriveRomHandle.pulse = 7;
    DriveRomHandle.pageSize = 7;
    DriveRomHandle.relDuration = 2;
    DriveRomHandle.domain = PI_DOMAIN1;
    DriveRomHandle.speed = 0;

    bzero(&DriveRomHandle.transferInfo, 0x60);

    saveMask = __osDisableInt();
    DriveRomHandle.next = __osPiTable;
    __osPiTable = &DriveRomHandle;
    __osRestoreInt(saveMask);

    return &DriveRomHandle;
}
