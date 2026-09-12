#include "common.h"

/* sp/sprawdma.c -- the N64 SDK's raw SP DMA starter, __osSpRawStartDma, vram
 * 0x801CE790-0x801CE888. One function, which is the whole object.
 *
 * The object names itself three times over: it hands ("EX", "sprawdma.c", 58),
 * (.., 59) and (.., 60) to the assert handler at func_801CA030, one per
 * argument-alignment assert. func_801CA030 is the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument.
 *
 * The #line directive records two facts read out of the ROM and invents
 * nothing: the file name is the .rodata string at 0x8010C684, and the line
 * numbers are the immediates of the three "addiu $a2, $zero, 0x3A/0x3B/0x3C"
 * that fill the assert calls' delay slots. It is needed because the build
 * preprocesses build/src/sprawdma.c.stripped.c, so __FILE__ would otherwise
 * expand to the build path, and because the original's lines 1-57 are SDK
 * header preamble that is not part of this file. Nothing about that preamble's
 * content is recoverable and none of it is invented here.
 *
 * Codegen note: the two length registers are selected by branch and the store
 * is shared. That is cc1's cross-jump of the two arms of the if/else, not
 * something the source spells -- writing the store once with a computed
 * address would not produce the "j" into the middle of the merged tail.
 */

/* __assert, at vram 0x801CA030. */
extern void func_801CA030(const char *, const char *, s32);

/* __osSpDeviceBusy, at vram 0x801CE730 -- unambiguously its own object (eight
 * bytes of .text padding on both sides). */
extern s32 func_801CE730(void);

/* osVirtualToPhysical, at vram 0x801C7D90. */
extern u32 func_801C7D90(void *);

#define assert(EX) ((EX) ? (void)0 : func_801CA030("EX", __FILE__, __LINE__))

#define IO_WRITE(a, d) (*(volatile u32 *)((a) | 0xA0000000) = (u32)(d))

#define SP_MEM_ADDR_REG  0x04040000
#define SP_DRAM_ADDR_REG 0x04040004
#define SP_RD_LEN_REG    0x04040008
#define SP_WR_LEN_REG    0x0404000C

s32 func_801CE790(s32 direction, void *spAddr, void *dramAddr, u32 size) {
#line 58 "sprawdma.c"
    assert(((u32)spAddr & 0x7) == 0);
    assert(((u32)dramAddr & 0x7) == 0);
    assert((size & 0x7) == 0);

    if (func_801CE730()) {
        return -1;
    }
    IO_WRITE(SP_MEM_ADDR_REG, spAddr);
    IO_WRITE(SP_DRAM_ADDR_REG, func_801C7D90(dramAddr));
    /* Which way round this test goes is read off the ROM, not assumed from the
     * SDK's OS_READ/OS_WRITE naming: the fall-through arm of the "bnez $s3"
     * ORs in 0xC, so direction == 0 selects SP_WR_LEN. */
    if (direction == 0) {
        IO_WRITE(SP_WR_LEN_REG, size - 1);
    } else {
        IO_WRITE(SP_RD_LEN_REG, size - 1);
    }
    return 0;
}

/* Not this object's bytes: an 8-byte 2^32 / 0.0 constant pair belonging to a
 * neighbouring run, which nothing in this function references. It is carried
 * here because the ".align 3" spimdisasm writes ahead of it is also what emits
 * the single padding byte at 0x8010C68F, where cc1's constant pool ends -- and
 * no separate rodata subsegment can emit that byte (see
 * linker_scripts/symbol_addrs.txt). */
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/sprawdma/D_8010C690.s")
