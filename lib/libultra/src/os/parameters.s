/*
 * parameters.s: the boot-area globals, as in the SDK -- names for the words
 * IPL3 and the boot code leave at fixed addresses in 0x80000000..0x80000400,
 * defined here as absolute symbols, so the objects that use them
 * (osInitialize, __osViInit, the PI raw accessors, the game) reference this
 * object and the link loads it from libultra_d.a like any other member --
 * and the object's 0x60 bytes of zero padding, its only bytes. (splat read
 * the zeros as a nop function and named it func_801C6370; the SDK object has
 * no symbol there.) Until 2026-12-10 the names were assignments in
 * linker_scripts/hardcoded_syms.txt and this object defined nothing.
 *
 * The set and order of names are the SDK's (its parameters.s is the
 * structural reference; the addresses are the boot-area layout every N64
 * build shares). What the ROM uses: osTvType (0 = PAL, 1 = NTSC, 2 = MPAL;
 * vi.c and initialize.c branch on it), osRomBase (the cartridge's PI base),
 * osResetType (osInitialize's cold/warm test), osAppNMIBuffer (the 0x40
 * bytes osInitialize clears on a cold boot).
 *
 * libultra's assembly objects were assembly in the SDK and stay assembly
 * here. The padding was generated once from the disassembly of the ROM
 * (splat, spimdisasm); the file is maintained by hand. Built by the
 * top-level build/lib/%.s.o rule: cpp, then GNU as at -O0.
 */

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

.globl leoBootID
.set leoBootID, 0x800001A0
.globl osTvType
.set osTvType, 0x80000300
.globl osRomType
.set osRomType, 0x80000304
.globl osRomBase
.set osRomBase, 0x80000308
.globl osResetType
.set osResetType, 0x8000030C
.globl osCicId
.set osCicId, 0x80000310
.globl osVersion
.set osVersion, 0x80000314
.globl osMemSize
.set osMemSize, 0x80000318
.globl osAppNMIBuffer
.set osAppNMIBuffer, 0x8000031C

.space 0x60
