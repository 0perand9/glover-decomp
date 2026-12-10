/* si/sirawread.c -- the N64 SDK's raw SI read accessor, vram
 * 0x801CF410-0x801CF4A0. One function, which is the whole object.
 *
 * Written as the SDK's own source rather than as recovered C: the structure,
 * names and signature are libreultra's matching decompilation of libultra
 * (n64decomp/libreultra, src/io/sirawread.c), which carries this exact
 * filename. The one difference is deliberate and forced by the ROM -- Glover
 * linked an assert-ENABLED build of libultra, so the two assert() calls are
 * really there, where libreultra decompiled a build with them compiled out.
 *
 * The #line records two facts read out of the ROM and invents nothing: the
 * file name is the .rodata string at 0x8010C6A4, and the line numbers are the
 * immediates of the "addiu $a2, $zero, 0x33" and "addiu $a2, $zero, 0x34"
 * filling the two assert calls' delay slots. It is needed because the build
 * preprocesses a stripped copy, so __FILE__ would otherwise expand to a build
 * path. Lines 1-50 of the original are header preamble whose content is not
 * recoverable, and none of it is invented here.
 */
#include <PR/os_internal.h>
#include <assert.h>
#include "siint.h"

s32 __osSiRawReadIo(u32 devAddr, u32 *data) {
/* The directive must sit INSIDE the body: at file scope cc1 emits a .file for
 * it, which collides with the one asm_processor's stripped copy already
 * occupies ("file table slot 1 is already occupied"). Inside a function it
 * becomes a .loc and the line numbers still reach the assert calls. */
#line 51 "sirawread.c"
    assert((devAddr & 0x3) == 0);
    assert(data != NULL);

    if (__osSiDeviceBusy()) {
        return -1;
    }
    *data = IO_READ(devAddr);
    return 0;
}
