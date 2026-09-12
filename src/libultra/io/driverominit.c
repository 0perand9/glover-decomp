/* io/driverominit.c -- osDriveRomInit, vram 0x801D1320-0x801D13DC. One
 * function, 47 instructions, which is the whole object.
 *
 * The third of the three rom-init accessors and the simplest: it has no header
 * word to unpack and no PI domain registers to program, so the four timing
 * bytes are plain immediates (0x40, 7, 7, 2) over the 0xA6000000 block. Its
 * handle is DriveRomHandle at 0x802B0C60 and it links onto the same
 * __osPiTable as the other two.
 *
 * The "already initialised" guard is an EARLY RETURN, and this is the object
 * that proved it -- nine spellings of the if-wrapped form were measured here
 * (plain, `register`-qualified saveMask, a pointer local for the insertion, a
 * pointer local for the whole body, the two list stores swapped, a comma
 * expression, the bzero target as a byte offset, the speed store moved) and
 * every one came out 45 of 47 with identical instruction content. The
 * mechanism is in io/cartrominit.c's header.
 *
 * DriveRomHandle is a global tentative definition, hence `.comm`, hence the
 * COMMON clause in the .main_bss input statements; its address is the
 * lui/addiu pair at 0x801D13C0.
 *
 * Boundaries: FLUSH below at 0x801D1320 (see leointerrupt.c), 4-byte pad above
 * at 0x801D13DC.
 */
#include <PR/os_internal.h>
#include "piint.h"

extern void bzero(void *, s32);

OSPiHandle DriveRomHandle;

OSPiHandle *osDriveRomInit(void) {
    u32 saveMask;

    if (DriveRomHandle.baseAddress == 0xA6000000) {
        return &DriveRomHandle;
    }

    DriveRomHandle.type = DEVICE_TYPE_BULK;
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
