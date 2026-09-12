#include "common.h"

/* si/sirawwrite.c -- the N64 SDK's raw SI write accessor, __osSiRawWriteIo,
 * vram 0x801CF4C0-0x801CF52C. One function, which is the whole object.
 *
 * The object names itself: it hands ("EX", "sirawwrite.c", 52) to the assert
 * handler at func_801CA030, which is the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument -- which
 * is why every asserting object in this part of .text leaves "EX\0\0<file>.c\0"
 * at the head of its own .rodata run instead of the text of the condition.
 *
 * The #line directive records two facts read out of the ROM and invents
 * nothing: the file name is the .rodata string at 0x8010C6B4, and the line
 * number is the immediate of the "addiu $a2, $zero, 0x34" that fills the
 * assert call's delay slot. It is needed because the build preprocesses
 * build/src/sirawwrite.c.stripped.c, so __FILE__ would otherwise expand to the
 * build path, and because the original's lines 1-51 are SDK header preamble
 * that is not part of this file. Nothing about that preamble's content is
 * recoverable and none of it is invented here.
 */

/* __assert, at vram 0x801CA030. */
extern void func_801CA030(const char *, const char *, s32);

/* __osSiDeviceBusy, at vram 0x801CF4A0 -- a separate object (this library puts
 * one accessor per object), which is why it is only declared here. */
extern s32 func_801CF4A0(void);

#define assert(EX) ((EX) ? (void)0 : func_801CA030("EX", __FILE__, __LINE__))

#define IO_WRITE(a, d) (*(volatile u32 *)((a) | 0xA0000000) = (u32)(d))

s32 func_801CF4C0(u32 devAddr, u32 data) {
#line 52 "sirawwrite.c"
    assert((devAddr & 0x3) == 0);

    if (func_801CF4A0()) {
        return -1;
    }
    IO_WRITE(devAddr, data);
    return 0;
}

/* Not this object's bytes. cc1's constant pool ends at 0x8010C6C1 and the
 * original linker padded from there to the next object's 16-byte boundary,
 * leaving three zero bytes and then twelve bytes of uninitialised text
 * ("_p__winminor") out of its own buffer -- the rodata analogue of the SN
 * object-record fragments that mark seams in .text lower down. Nothing
 * references them, and they are carried here because they sit inside this
 * run: the ".align 2" spimdisasm writes ahead of D_8010C6C4 is also what
 * emits the three padding bytes, which no separate rodata subsegment can do
 * (see linker_scripts/symbol_addrs.txt). */
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/sirawwrite/D_8010C6C4.s")
