/* pi/pirawread.c -- the N64 SDK's raw PI read accessor, vram
 * 0x801D03E0-0x801D0474. One function, which is the whole object.
 *
 * Written as the SDK's own source rather than as recovered C: the structure,
 * name and signature are libreultra's matching decompilation of libultra
 * (n64decomp/libreultra, src/io/pirawread.c), which carries this exact
 * filename. Note the name really is osPiRawReadIo, with no __os prefix,
 * unlike its siblings in this directory -- this one is a public entry point,
 * and Glover's own code calls it (func_80139DE8 reads sixteen words from ROM
 * address 0xFFB000 through it).
 *
 * The #line records two facts read out of the ROM and invents nothing: the
 * file name is the .rodata string at 0x8010C6E4, and the line number is the
 * immediate of the "addiu $a2, $zero, 0x3D" at 0x801D0410, filling the assert
 * call's delay slot. It is needed because the build preprocesses a stripped
 * copy, so __FILE__ would otherwise expand to a build path. Lines 1-60 of the
 * original are header preamble whose content is not recoverable, and none of
 * it is invented here.
 *
 * The only departure from libreultra is the assert(): Glover linked an
 * assert-ENABLED build of libultra, libreultra decompiled one built with
 * NDEBUG. Worth noting that this object asserts only that the destination is
 * non-NULL, and does NOT assert that devAddr is word-aligned the way its SI
 * siblings assert their addresses. Everything else -- the WAIT_ON_IOBUSY
 * spin and the "osRomBase | devAddr" read -- the two agree on exactly.
 */
#include <PR/os_internal.h>
#include <assert.h>
#include "piint.h"

s32 osPiRawReadIo(u32 devAddr, u32 *data) {
    u32 stat;

/* The directive must sit INSIDE the body: at file scope cc1 emits a .file for
 * it, which collides with the one asm_processor's stripped copy already
 * occupies ("file table slot 1 is already occupied"). Inside a function it
 * becomes a .loc and the line number still reaches the assert call. */
#line 61 "pirawread.c"
    assert(data != NULL);

    WAIT_ON_IOBUSY(stat);
    *data = IO_READ(osRomBase | devAddr);
    return 0;
}
