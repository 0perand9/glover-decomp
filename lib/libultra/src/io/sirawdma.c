/* si/sirawdma.c -- the N64 SDK's raw SI DMA starter, __osSiRawStartDma, vram
 * 0x801CF710-0x801CF7C8. One function, which is the whole object.
 *
 * The object names itself: it passes ("EX", "sirawdma.c", 55) to the assert
 * handler at 0x801CA030, and the line number is the "addiu $a2, $zero, 0x37"
 * filling that call's delay slot. Its rodata run is 0x8010C6D0..0x8010C6E0,
 * referenced from nowhere else in the ROM. The #line records only those two
 * facts; lines 1-54 of the original are preamble whose content is not
 * recoverable and none of it is invented here.
 *
 * Which way round the direction test goes is read off the ROM rather than
 * assumed: the fall-through arm of the "bnel $s1, $zero" at 0x801CF790 ORs 4
 * into the register address, so direction == OS_READ selects
 * SI_PIF_ADDR_RD64B_REG and anything else selects SI_PIF_ADDR_WR64B_REG. The
 * writeback is on the OS_WRITE side and the invalidate on the OS_READ side,
 * both over 64 bytes, which is PIF RAM's size.
 *
 * This function was byte-exact at 46/46 for a long time without being able to
 * land, and the blocker was one byte of .rodata: cc1's constant pool is 15
 * bytes ("EX\0" padded to a word, then "sirawdma.c\0") where the run is 16, and
 * the byte at 0x8010C6DF is the original linker aligning the next object's
 * .rodata up to 16. Our objects still declare that alignment, but SUBALIGN(1)
 * on the .main output section overrides every input section's alignment, so it
 * was never honoured -- which made this file and pirawread.c mutually
 * exclusive, since only one of them could own its run.
 *
 * The way out is that an ALIGNMENT DIRECTIVE IS CONTENT. SUBALIGN overrides a
 * section's alignment attribute; it cannot touch fill bytes gas has already
 * laid into the section. A trailing ".align 4" therefore emits the byte, and
 * fixup_asm's --pad-rodata16 (set for this TU in the Makefile) appends one.
 * Both objects now own their runs and nothing else changed.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include <assert.h>
#include "siint.h"

extern void osWritebackDCache(void *, s32);
extern void osInvalDCache(void *, s32);

s32 __osSiRawStartDma(s32 direction, void *dramAddr) {
/* Inside the body, as in sirawread.c: at file scope cc1 turns the directive
 * into a .file that collides with the one asm_processor's stripped copy
 * already occupies. */
#line 55 "sirawdma.c"
    assert(((u32)dramAddr & 0x3) == 0);

    if (__osSiDeviceBusy()) {
        return -1;
    }

    if (direction == OS_WRITE) {
        osWritebackDCache(dramAddr, 64);
    }

    IO_WRITE(SI_DRAM_ADDR_REG, osVirtualToPhysical(dramAddr));

    if (direction == OS_READ) {
        IO_WRITE(SI_PIF_ADDR_RD64B_REG, PIF_RAM_START);
    } else {
        IO_WRITE(SI_PIF_ADDR_WR64B_REG, PIF_RAM_START);
    }

    if (direction == OS_READ) {
        osInvalDCache(dramAddr, 64);
    }

    return 0;
}
