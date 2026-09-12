#include <PR/os_internal.h>
#include "src/libultra/io/piint.h"

extern void bzero(void *, s32);
extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32);
extern OSPiHandle *__osPiTable;
extern s32 osPiRawReadIo(u32 devAddr, u32 *data);

OSPiHandle CartRomHandle;

OSPiHandle *osCartRomInit(void) {
    u32 saveMask;
    u32 status = 0;

    if (CartRomHandle.baseAddress == 0xB0000000) {
        return &CartRomHandle;
    }

    CartRomHandle.type = DEVICE_TYPE_CART;
    CartRomHandle.baseAddress = 0xB0000000;

    osPiRawReadIo(0x0, &status);

    CartRomHandle.latency = status & 0xFF;
    CartRomHandle.pulse = (status >> 8) & 0xFF;
    CartRomHandle.pageSize = (status >> 16) & 0x0F;
    CartRomHandle.relDuration = (status >> 20) & 0x0F;
    CartRomHandle.domain = PI_DOMAIN1;
    CartRomHandle.speed = 0;

    bzero(&CartRomHandle.transferInfo, 0x60);

    saveMask = __osDisableInt();
    CartRomHandle.next = __osPiTable;
    __osPiTable = &CartRomHandle;
    __osRestoreInt(saveMask);

    return &CartRomHandle;
}
