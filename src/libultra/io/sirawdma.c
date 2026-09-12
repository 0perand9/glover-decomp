/* si/sirawdma.c -- the N64 SDK's raw SI DMA starter, __osSiRawStartDma, vram
 * 0x801CF710-0x801CF7C8. One function, which is the whole object.
 *
 * This one is NOT a codegen near-miss. The function is byte-exact at 46/46
 * words as real C (notes/nearmiss/func_801CF710_46of46_BLOCKED_ON_RODATA.c),
 * and its structure was confirmed against libreultra's src/io/sirawdma.c:
 *
 *     s32 __osSiRawStartDma(s32 direction, void *dramAddr);
 *
 * with a writeback of the 64-byte buffer guarded by OS_WRITE, an invalidate
 * guarded by OS_READ, SI_DRAM_ADDR_REG taking osVirtualToPhysical(dramAddr),
 * and PIF_RAM_START going to SI_PIF_ADDR_RD64B_REG for OS_READ or
 * SI_PIF_ADDR_WR64B_REG otherwise. The ROM agrees on every one of those, and
 * adds the one assert() libreultra's NDEBUG build does not have: line 55, read
 * off the "addiu $a2, $zero, 0x37" at 0x801CF744.
 *
 * What holds it back is one byte of .rodata. Writing the real assert() makes
 * cc1 emit the macro's strings, so this object owns its rodata run
 * 0x8010C6D0..0x8010C6E0 -- but cc1's constant pool fills only 15 of those 16
 * bytes ("EX\0" padded to a word, then "sirawdma.c\0"). The byte at 0x8010C6DF
 * is the original linker's padding up to the next object's 16-byte boundary,
 * and the only mechanism this build has for emitting it is the ".align"
 * spimdisasm writes ahead of a symbol kept inside this file's own subsegment.
 * The first symbol past the pool is 0x8010C6E0 -- pirawread.c's own "EX".
 *
 * So sirawdma.c and pirawread.c are mutually exclusive: exactly one of the two
 * can own its rodata run, and pirawread.c was taken because it leaves this
 * run untouched in the shared asm rodata file. The near-miss note records how
 * to swap them, and what a fix would look like.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include <assert.h>
#include "siint.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/sirawdma/__osSiRawStartDma.s")
