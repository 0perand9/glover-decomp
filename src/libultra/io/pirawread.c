#include "common.h"

/* pi/pirawread.c -- the N64 SDK's raw PI read accessor, __osPiRawReadIo, vram
 * 0x801D03E0-0x801D0474. One function, which is the whole object.
 *
 * The object names itself: it hands ("EX", "pirawread.c", 61) to the assert
 * handler at func_801CA030, which is the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument.
 *
 * The #line directive records two facts read out of the ROM and invents
 * nothing: the file name is the .rodata string at 0x8010C6E4, and the line
 * number is the immediate of the "addiu $a2, $zero, 0x3D" that fills the
 * assert call's delay slot. It is needed because the build preprocesses
 * build/src/pirawread.c.stripped.c, so __FILE__ would otherwise expand to the
 * build path, and because the original's lines 1-60 are SDK header preamble
 * that is not part of this file. Nothing about that preamble's content is
 * recoverable and none of it is invented here.
 */

/* __assert, at vram 0x801CA030. */
extern void func_801CA030(const char *, const char *, s32);

/* osRomBase, the OS boot-area word at 0x80000308 -- the cartridge base the PI
 * device address is taken relative to. Not a .data or .bss symbol of ours. */
extern u32 D_80000308;

#define assert(EX) ((EX) ? (void)0 : func_801CA030("EX", __FILE__, __LINE__))

#define IO_READ(a) (*(volatile u32 *)((a) | 0xA0000000))

#define PI_STATUS_REG 0x04600010

s32 func_801D03E0(u32 devAddr, u32 *data) {
    u32 stat;

#line 61 "pirawread.c"
    assert(data != NULL);

    /* The SDK's WAIT_ON_IOBUSY: load once, then spin. The ROM has the load
     * duplicated ahead of the loop and the address hoisted into $v1, which is
     * what this spelling produces -- a plain "while (IO_READ(..) & 3);" does
     * not, because it re-tests before the first load. */
    stat = IO_READ(PI_STATUS_REG);
    while (stat & 3) {
        stat = IO_READ(PI_STATUS_REG);
    }
    *data = IO_READ(D_80000308 | devAddr);
    return 0;
}
