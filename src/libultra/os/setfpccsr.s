/*
 * __osSetFpcCsr: the FPU control/status register, returning the old value.
 *
 * libultra's assembly objects were assembly in the SDK and stay assembly
 * here. This file was generated once from the disassembly of the ROM (splat,
 * spimdisasm) and is maintained by hand from now on; it is not copied from
 * any SDK source. Built by the Makefile's build/src/%.s.o rule: cpp, then GNU
 * as at -O0, so every instruction and nop below is the ROM's.
 */

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

glabel __osSetFpcCsr
    cfc1       $v0, $31
    ctc1       $a0, $31
    jr         $ra
     nop
endlabel __osSetFpcCsr
