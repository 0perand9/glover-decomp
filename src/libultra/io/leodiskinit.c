/* io/leodiskinit.c -- osLeoDiskInit, vram 0x801D0B90-0x801D0C84. One
 * function, 61 instructions, which is the whole object.
 *
 * osCartRomInit's shape over the 64DD block at 0xA5000000. There is no header
 * word to unpack, so the four timing bytes are immediates (3, 6, 6, 2); but
 * unlike the other two accessors it also programs the four PI DOM2 registers
 * 0xA4600024..0xA4600030 directly, which is what separates a DOMAIN2 device
 * from a DOMAIN1 one. Its handle is LeoDiskHandle at 0x802AFBE0 and it links
 * onto the same __osPiTable.
 *
 * The "already initialised" guard is an early return, for the reason set out
 * in io/cartrominit.c's header; unlike its two siblings this one tests nothing
 * at all before writing, because osLeoDiskInit's own baseAddress compare is
 * the first thing in the function.
 *
 * __osDiskHandle is the four-byte pointer at 0x802AFC54, which is exactly
 * LeoDiskHandle + 0x74 -- flush against the end of this object's handle with
 * no alignment gap. The ROM does not separate two readings: this object's
 * second common, or the first common of the object linked next
 * (io/leointerrupt.c, whose leoDiskStack is 16-aligned at 0x802AFC60, so the
 * eight bytes between decide nothing). Both references define it here, and it
 * is defined here. GNU ld's alignment sort would put the pointer BELOW the
 * 0x74 handle, so this object takes SDK_COMM_IN_ORDER (Makefile), which lays
 * the two out in declaration order with the SDK linker's alignment, as the
 * ROM has them (notes/SDK_DATA.md).
 *
 * Boundaries: 12-byte pads on both sides, at 0x801D0B84 and 0x801D0C84.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "piint.h"

extern void bzero(void *, s32);

OSPiHandle LeoDiskHandle;

OSPiHandle *__osDiskHandle;

OSPiHandle *osLeoDiskInit(void) {
    u32 saveMask;

    LeoDiskHandle.type = DEVICE_TYPE_64DD;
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
