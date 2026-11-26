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
 * ONE OPEN QUESTION, and it is a layout question rather than a codegen one.
 * __osDiskHandle is the four-byte pointer at 0x802AFC54, which is exactly
 * LeoDiskHandle + 0x74 -- flush against the end of this object's handle with
 * no alignment gap. That is consistent with TWO readings and the ROM does not
 * separate them: it could be this object's second COMMON symbol, or the first
 * COMMON symbol of whichever object the linker placed next (that object is
 * now known: io/leointerrupt.c, whose 0x1000-byte leoDiskStack is at
 * 0x802AFC60 -- 16-aligned, so eight pad bytes separate the two either way
 * and the gap decides nothing). It is declared `extern`
 * here, which is the weaker of the two claims -- the four bytes stay inside
 * the unattributed .bss filler and no object claims them.
 *
 * This build cannot express the other reading, and that is worth recording
 * because it is a property of GNU ld and not of the source. The original
 * linker allocated an object's commons in ORDER OF APPEARANCE, each aligned to
 * the power of two at or above its size capped at 16; io/siacs.c and
 * io/piacs.c prove it, because there a four-byte buffer precedes a 0x18 queue.
 * GNU ld offers only --sort-common=ascending or descending, i.e. by alignment,
 * plus an unsorted mode that is really link-hash-table order. Under
 * "ascending" -- which is what io/siacs.c and io/piacs.c need -- a 0x74 handle
 * declared before a four-byte pointer comes out in the opposite order, putting
 * the pointer below the handle instead of above it. So if the two really are
 * one object, this file is one declaration away from being right and the
 * blocker is the linker.
 *
 * Boundaries: 12-byte pads on both sides, at 0x801D0B84 and 0x801D0C84.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "piint.h"

extern void bzero(void *, s32);

OSPiHandle LeoDiskHandle;

extern OSPiHandle *__osDiskHandle;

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
