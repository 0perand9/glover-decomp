/*
 * __libm_qnan_f, libm's single-precision quiet NaN. .rodata only.
 *
 * libultra's assembly objects were assembly in the SDK and stay assembly
 * here. This file was generated once from the disassembly of the ROM (splat,
 * spimdisasm) and is maintained by hand from now on; it is not copied from
 * any SDK source. Built by the Makefile's build/src/%.s.o rule: cpp, then GNU
 * as at -O0, so every instruction and nop below is the ROM's.
 */

.include "macro.inc"

.section .rodata, "a"

dlabel __libm_qnan_f
    .word 0x7F810000
    .float 0
    .float 0
    .float 0
enddlabel __libm_qnan_f
