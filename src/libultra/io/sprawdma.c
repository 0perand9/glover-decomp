/* sp/sprawdma.c -- the N64 SDK's raw SP DMA starter, vram
 * 0x801CE790-0x801CE888. One function, which is the whole object.
 *
 * Written as the SDK's own source rather than as recovered C: the structure,
 * names and signature are libreultra's matching decompilation of libultra
 * (n64decomp/libreultra, src/io/sprawdma.c), which carries this exact
 * filename. The one difference is deliberate and forced by the ROM -- Glover
 * linked an assert-ENABLED build of libultra, so the three assert() calls are
 * really there, where libreultra decompiled a build with them compiled out.
 *
 * The #line records two facts read out of the ROM and invents nothing: the
 * file name is the .rodata string at 0x8010C684, and the line numbers are the
 * immediates of the "addiu $a2, $zero, 0x3A", "0x3B" and "0x3C" at 0x801CE7D4,
 * 0x801CE7F8 and 0x801CE81C, filling the three assert calls' delay slots. It
 * is needed because the build preprocesses a stripped copy, so __FILE__ would
 * otherwise expand to a build path. Lines 1-57 of the original are header
 * preamble whose content is not recoverable, and none of it is invented here.
 *
 * Which length register goes with which direction is read off the ROM, not
 * assumed from the OS_READ/OS_WRITE naming: the fall-through arm of the
 * "bnez $s3" at 0x801CE84C ORs 0xC into the register base, so direction ==
 * OS_READ selects SP_WR_LEN_REG. libreultra's source agrees.
 *
 * Codegen note: the two length registers are selected by branch and the store
 * is shared. That is cc1 cross-jumping the two arms of the if/else, not
 * something the source spells.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include <assert.h>

s32 __osSpRawStartDma(s32 direction, u32 devAddr, void *dramAddr, u32 size) {
/* The directive must sit INSIDE the body: at file scope cc1 emits a .file for
 * it, which collides with the one asm_processor's stripped copy already
 * occupies ("file table slot 1 is already occupied"). Inside a function it
 * becomes a .loc and the line numbers still reach the assert calls. */
#line 58 "sprawdma.c"
    assert((devAddr & 0x7) == 0);
    assert(((u32)dramAddr & 0x7) == 0);
    assert((size & 0x7) == 0);

    if (__osSpDeviceBusy()) {
        return -1;
    }
    IO_WRITE(SP_MEM_ADDR_REG, devAddr);
    IO_WRITE(SP_DRAM_ADDR_REG, osVirtualToPhysical(dramAddr));
    if (direction == OS_READ) {
        IO_WRITE(SP_WR_LEN_REG, size - 1);
    } else {
        IO_WRITE(SP_RD_LEN_REG, size - 1);
    }
    return 0;
}

/* This object's .rodata is its assert pair and nothing else: 15 bytes, 0x8010C680
 * to 0x8010C68F, plus the one padding byte the original linker wrote to reach
 * 0x8010C690. That byte comes from a trailing ".align 4" -- fixup_asm's
 * --pad-rodata16, set for this TU in the Makefile -- because an alignment
 * directive is content and survives the output section's SUBALIGN(1).
 *
 * Until that mechanism existed this file carried the 8-byte 2^32 constant at
 * 0x8010C690 as an unreferenced GLOBAL_ASM blob, purely so that spimdisasm's
 * ".align 3" ahead of it would supply the padding byte. That constant belongs
 * to io/viswapcontext.c, which now owns it. */
