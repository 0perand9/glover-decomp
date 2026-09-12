/* si/sirawdma.c -- __osSiRawStartDma, vram 0x801CF710-0x801CF7C8.
 *
 * 46/46, measured with AS_OPT=-O2:
 *   AS_OPT=-O2 bash tools/try_match.sh <this file> __osSiRawStartDma '-O2 -G0'
 *   -> 46/46 words match   *** FULL MATCH (modulo relocs) ***
 *
 * This is NOT a codegen near-miss. The function is byte-exact. It is held
 * back by one byte of .rodata padding that nothing in the build can emit.
 *
 * Why it cannot land
 * ------------------
 * Writing the real assert() means cc1 emits the macro's two strings itself,
 * so the object owns its .rodata run. This object's run is
 * 0x8010C6D0..0x8010C6E0 and cc1's constant pool fills only 15 of those 16
 * bytes: 4 for "EX\0" rounded up to a word, then 11 for "sirawdma.c\0". The
 * byte at 0x8010C6DF is the original linker's padding up to the next object's
 * 16-byte boundary.
 *
 * That byte has to be emitted by some input section, and the only mechanism
 * available is the .align directive spimdisasm writes ahead of a symbol kept
 * inside this file's own subsegment (see linker_scripts/symbol_addrs.txt for
 * the two places that trick is used). The first symbol past the pool is
 * 0x8010C6E0 -- which is pirawread.c's own "EX". Carrying it here would mean
 * pirawread.c could not own its run and would have to stay assembly.
 *
 * A separate `rodata` subsegment cannot supply the byte either: spimdisasm
 * works in whole words, so it can neither begin a section nor place a symbol
 * at an address that is not 4-aligned. A subsegment starting at 0x8010C6C1
 * was tried during this work and silently came out three bytes short.
 *
 * So sirawdma.c and pirawread.c are mutually exclusive: exactly one of the
 * two can own its .rodata run. pirawread.c was taken because it leaves
 * sirawdma.c's run untouched in the shared asm rodata file. To swap them
 * instead, give sirawdma a `.rodata` subsegment of 0xD6D0..0xD6F0, mark
 * D_8010C6E0 (align:4) and D_8010C6E4 force_not_migration, pull both into
 * this file with GLOBAL_ASM pragmas after the function, and revert
 * src/pirawread.c to a pragma.
 *
 * Where the byte SHOULD have come from
 * -------------------------------------
 * The original link did not special-case anything here: every one of these
 * objects declares a 16-byte-aligned .rodata, and the byte at 0x8010C6DF is
 * just ld aligning the next input section up to it. Our build reproduces that
 * alignment exactly -- readelf on build/src/libultra/io/pirawread.c.o reports
 * .rodata with an alignment of 16, as do all the C objects in this directory.
 *
 * What throws it away is SUBALIGN(1) on the .main output section, which splat
 * emits because glover.yaml sets "subalign: 1" (see the comment there: the
 * segment's .text ends on a non-16-aligned address, so the default
 * SUBALIGN(16) would insert four bytes of padding and shift everything after
 * it). SUBALIGN overrides the alignment EVERY input section in that output
 * section declares, so pirawread.c.o's alignment of 16 never gets honoured
 * and ld places its .rodata flush against the 15 bytes cc1 emitted for
 * sirawdma.c. That is the whole of the blocker: not that nothing can emit the
 * byte, but that the thing which would have emitted it is globally disabled
 * for a reason that has nothing to do with this file.
 *
 * That narrows what a fix has to look like. It does not need unaligned rodata
 * support in spimdisasm; it needs a way to re-introduce alignment at one
 * point inside an otherwise SUBALIGN(1) section. Either of these would do it:
 *
 *   - a per-subsegment "align" in splat that emits ". = ALIGN(., 16);" before
 *     the subsegment's entries rather than only at section or segment end
 *     (splat 0.50's segment.align is only consulted by _end_section and
 *     _end_segment, both of which this project disables); or
 *   - per-subsegment subalign, so the run from 0xD6D0 onwards could opt back
 *     in to SUBALIGN(16) while the rest of .main stays at 1.
 *
 * Either one lands both files with no other change, and this file goes
 * straight into src/ unchanged. Until then the two remain mutually exclusive.
 */

#include "common.h"

/* __assert, at vram 0x801CA030. */
extern void __assert(const char *, const char *, s32);

/* __osSiDeviceBusy, at vram 0x801CF4A0 -- its own object, as everything in
 * this library is. */
extern s32 __osSiDeviceBusy(void);

/* osWritebackDCache, osVirtualToPhysical, osInvalDCache. */
extern void osWritebackDCache(void *, u32);
extern u32 osVirtualToPhysical(void *);
extern void osInvalDCache(void *, u32);

#define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))

#define IO_WRITE(a, d) (*(volatile u32 *)((a) | 0xA0000000) = (u32)(d))

#define SI_DRAM_ADDR_REG      0x04800000
#define SI_PIF_ADDR_RD64B_REG 0x04800004
#define SI_PIF_ADDR_WR64B_REG 0x04800010
#define PIF_RAM_START         0x1FC007C0

s32 __osSiRawStartDma(s32 direction, void *dramAddr) {
#line 55 "sirawdma.c"
    assert(((u32)dramAddr & 0x3) == 0);

    if (__osSiDeviceBusy()) {
        return -1;
    }
    if (direction == 1) {
        osWritebackDCache(dramAddr, 64);
    }
    IO_WRITE(SI_DRAM_ADDR_REG, osVirtualToPhysical(dramAddr));
    /* Which way round the test goes is read off the ROM: the fall-through arm
     * of the "bnel $s1, $zero" ORs in 4, so direction == 0 selects
     * SI_PIF_ADDR_RD64B. */
    if (direction == 0) {
        IO_WRITE(SI_PIF_ADDR_RD64B_REG, PIF_RAM_START);
    } else {
        IO_WRITE(SI_PIF_ADDR_WR64B_REG, PIF_RAM_START);
    }
    if (direction == 0) {
        osInvalDCache(dramAddr, 64);
    }
    return 0;
}
