#include "common.h"

/* si/sirawread.c -- the N64 SDK's raw SI read accessor, __osSiRawReadIo, vram
 * 0x801CF410-0x801CF4A0. One function, which is the whole object.
 *
 * The object names itself: it hands ("EX", "sirawread.c", 51) and
 * ("EX", "sirawread.c", 52) to the assert handler at func_801CA030, which is
 * the IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument -- which
 * is why every asserting object in this part of .text leaves "EX\0\0<file>.c\0"
 * at the head of its own .rodata run instead of the text of the condition.
 *
 * The #line directive records two facts read out of the ROM and invents
 * nothing: the file name is the .rodata string at 0x8010C6A4, and the line
 * numbers are the immediates of the "addiu $a2, $zero, 0x33" and
 * "addiu $a2, $zero, 0x34" that fill the two assert calls' delay slots. It is
 * needed because the build preprocesses build/src/sirawread.c.stripped.c, so
 * __FILE__ would otherwise expand to the build path, and because the original's
 * lines 1-50 are SDK header preamble that is not part of this file. Nothing
 * about that preamble's content is recoverable and none of it is invented here.
 */

/* __assert, at vram 0x801CA030. */
extern void func_801CA030(const char *, const char *, s32);

/* __osSiDeviceBusy, at vram 0x801CF4A0. A separate object -- this library puts
 * one accessor per object -- which is why it is only declared here. */
extern s32 func_801CF4A0(void);

#define assert(EX) ((EX) ? (void)0 : func_801CA030("EX", __FILE__, __LINE__))

/* IO_READ/IO_WRITE reach the SI register block through the uncached kseg1
 * mapping, which is the lone "| 0xA0000000" the ROM shows here. */
#define IO_READ(a) (*(volatile u32 *)((a) | 0xA0000000))

s32 func_801CF410(u32 devAddr, u32 *data) {
#line 51 "sirawread.c"
    assert((devAddr & 0x3) == 0);
    assert(data != NULL);

    if (func_801CF4A0()) {
        return -1;
    }
    *data = IO_READ(devAddr);
    return 0;
}
