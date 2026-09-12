/* io/epirawwrite.c -- __osEPiRawWriteIo, vram 0x801D1A10-0x801D1B54. One
 * function, 81 instructions, which is the whole object.
 *
 * io/epirawread.c's twin: the same PI busy spin, the same per-domain
 * last-programmed-handle comparison over 0xA4600014..0xA4600030, and then a
 * single store through the handle's base address instead of a load. It does
 * NOT assert, which is consistent with the eleven assert-named objects being
 * the complete set -- so its file name comes from the reference layout and not
 * from anything in the ROM, and it owns no .rodata, .data or .bss at all.
 *
 * The argument list is what separates it from its neighbour: three arguments
 * with the datum passed by VALUE in $a2, where __osEPiRawReadIo takes a
 * pointer and dereferences it.
 *
 * Boundaries: FLUSH below at 0x801D1A10 (see epirawread.c), 12-byte pad above
 * at 0x801D1B54.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "piint.h"

extern OSPiHandle *__osCurrentHandle[];

s32 __osEPiRawWriteIo(OSPiHandle *pihandle, u32 devAddr, u32 data) {
    u32 stat;
    s32 domain;
    OSPiHandle *curr;

    WAIT_ON_IOBUSY(stat);

    domain = pihandle->domain;
    curr = __osCurrentHandle[domain];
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
        __osCurrentHandle[domain] = pihandle;
    }

    IO_WRITE(pihandle->baseAddress | devAddr, data);
    return 0;
}
