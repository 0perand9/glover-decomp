/* io/epirawread.c -- __osEPiRawReadIo, vram 0x801D1880-0x801D1A10. One
 * function, 100 instructions, which is the whole object.
 *
 * The extended (per-handle) raw PI read: the same per-domain
 * last-programmed-handle comparison over 0xA4600014..0xA4600030 as
 * io/epirawdma.c, then one load through the handle's base address. 0x801D1880
 * is the INTERNAL entry point, not the public osEPiReadIo wrapper -- it
 * programs the four domain registers itself, which a three-line forwarder
 * would not.
 *
 * The object asserts, which is what names it: the eleventh and last of the
 * eleven assert-carrying objects in the ROM, with its own "EX"/"epirawread.c"
 * pair at 0x8010C710/0x8010C714. Its neighbour io/epirawwrite.c does not
 * assert and owns no rodata at all, which is the strongest evidence the two
 * are separate objects.
 *
 * The #line records two facts read out of the ROM and invents nothing: the
 * file name is the string at 0x8010C714, and the line number is the immediate
 * of the "addiu $a2, $zero, 0x2B" filling the assert call's delay slot. It is
 * needed because the build preprocesses a stripped copy, so __FILE__ would
 * otherwise expand to a build path. Whatever occupies lines 1-42 of the
 * original is header preamble whose content is not recoverable, and none of it
 * is invented here. Same treatment, and the same reason for putting the
 * directive inside the body rather than at file scope, as io/sirawread.c.
 *
 * cc1's pool is 0x8010C710..0x8010C721, seventeen bytes: "EX\0" rounded up to
 * four, then "epirawread.c\0". See the note on the blob at the bottom of the
 * file for the fifteen bytes above it.
 *
 * Boundaries: 8-byte pad below at 0x801D1878, FLUSH above at 0x801D1A10 (see
 * epirawwrite.c).
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include <assert.h>
#include "piint.h"

extern OSPiHandle *__osCurrentHandle[];

s32 __osEPiRawReadIo(OSPiHandle *pihandle, u32 devAddr, u32 *data) {
    u32 stat;
    s32 domain;
    OSPiHandle *curr;

#line 43 "epirawread.c"
    assert(data != NULL);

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

    *data = IO_READ(pihandle->baseAddress | devAddr);
    return 0;
}

/* Not this object's bytes. cc1's constant pool ends at 0x8010C721 and the
 * original linker padded from there to libc/xprintf.c's 16-byte boundary,
 * leaving three zero bytes and then twelve bytes of uninitialised text out of
 * its own buffer -- the rodata analogue of the SN object records that mark
 * seams in .text lower down. It has to be emitted from inside this file's
 * subsegment because that is the only place the ".align 2" supplying the three
 * pad bytes can come from. Same arrangement as io/sirawwrite.c. */
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/epirawread/D_8010C724.s")
