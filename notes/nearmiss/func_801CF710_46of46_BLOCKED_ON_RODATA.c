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
 * If a way is ever found to emit a lone padding byte -- a 4-aligned symbol
 * splat can be told to start at 0x8010C6DC without breaking cc1's string, or
 * a splat/spimdisasm version that handles unaligned rodata sections -- both
 * files can land and this file goes straight into src/ unchanged.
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
