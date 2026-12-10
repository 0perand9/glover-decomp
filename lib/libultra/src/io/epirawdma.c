/* io/epirawdma.c -- __osEPiRawStartDma, vram 0x801D06E0-0x801D08AC. One
 * function, 115 instructions, which is the whole object.
 *
 * io/pirawdma.c's __osPiRawStartDma with the per-device PI domain registers
 * added: before starting the transfer it compares the caller's OSPiHandle
 * against whichever handle last programmed that domain, writes only the timing
 * bytes that differ, and records the new owner. That per-domain
 * last-programmed array is what forces every shape here.
 *
 *  * __osCurrentHandle is TWO entries indexed by the handle's own domain byte,
 *    not a single word: the load at 0x801D0740 is a lui/addu/lw against
 *    "sll $v0, $a2, 2" off the domain, and the store-back at 0x801D07F0 uses
 *    the same index. It is declared extern here: its definition is the two
 *    words at 0x801F55E0, initialised to {&CartRomHandle, &LeoDiskHandle},
 *    and which object owns them is not settled. The reference layout puts the
 *    array in this file, but the eight zero bytes above it at 0x801F55E8 are
 *    unattributed and unreferenced, so claiming the run would also mean
 *    claiming where it ends. Left as the weaker declaration.
 *  * The domain test is "domain == PI_DOMAIN1" against the DOM2 register set,
 *    read off the "bnez $a2" at 0x801D0754.
 *  * The direction test is a switch with a default returning -1, the same
 *    shape as io/pirawdma.c's.
 *
 * This object is one of the three that needed fixup_asm's --sdk SYMBASE GPR
 * load rule: for a symbol-plus-index GPR load above 0x801BF918 the ROM uses
 * the load's own destination register as the address scratch, and the
 * unaided rewrite forces $at. Without that rule this file links at the right
 * size and differs by exactly nine bytes, all of them at 0x801D0740.
 *
 * Boundaries: FLUSH below at 0x801D06E0 (see pirawdma.c), 4-byte pad above at
 * 0x801D08AC.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "piint.h"

extern OSPiHandle *__osCurrentHandle[];

s32 __osEPiRawStartDma(OSPiHandle *pihandle, s32 dir, u32 devAddr, void *dramAddr, u32 size) {
    u32 stat;
    OSPiHandle *curr;
    s32 domain;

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
