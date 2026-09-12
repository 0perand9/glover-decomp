/* si/sirawwrite.c -- the N64 SDK's raw SI write accessor, vram
 * 0x801CF4C0-0x801CF52C. One function, which is the whole object.
 *
 * Written as the SDK's own source rather than as recovered C: the structure,
 * names and signature are libreultra's matching decompilation of libultra
 * (n64decomp/libreultra, src/io/sirawwrite.c), which carries this exact
 * filename. The one difference is deliberate and forced by the ROM -- Glover
 * linked an assert-ENABLED build of libultra, so the assert() call is really
 * there, where libreultra decompiled a build with it compiled out.
 *
 * The #line records two facts read out of the ROM and invents nothing: the
 * file name is the .rodata string at 0x8010C6B4, and the line number is the
 * immediate of the "addiu $a2, $zero, 0x34" at 0x801CF4F4, filling the assert
 * call's delay slot. It is needed because the build preprocesses a stripped
 * copy, so __FILE__ would otherwise expand to a build path. Lines 1-51 of the
 * original are header preamble whose content is not recoverable, and none of
 * it is invented here.
 */
#include <PR/os_internal.h>
#include <assert.h>
#include "siint.h"

s32 __osSiRawWriteIo(u32 devAddr, u32 data) {
/* The directive must sit INSIDE the body: at file scope cc1 emits a .file for
 * it, which collides with the one asm_processor's stripped copy already
 * occupies ("file table slot 1 is already occupied"). Inside a function it
 * becomes a .loc and the line number still reaches the assert call. */
#line 52 "sirawwrite.c"
    assert((devAddr & 0x3) == 0);

    if (__osSiDeviceBusy()) {
        return -1;
    }
    IO_WRITE(devAddr, data);
    return 0;
}

/* Not this object's bytes. cc1's constant pool ends at 0x8010C6C1 and the
 * original linker padded from there to the next object's 16-byte boundary,
 * leaving three zero bytes and then twelve bytes of uninitialised text
 * ("_p__winminor") out of its own buffer -- the rodata analogue of the SN
 * object records that mark seams in .text lower down. It has to be emitted
 * from inside this file's subsegment because that is the only place the
 * ".align 2" supplying the three pad bytes can come from. */
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/sirawwrite/D_8010C6C4.s")
