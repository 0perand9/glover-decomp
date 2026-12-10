/*
 * sqrtf: one sqrt.s in the delay slot of the return. (The game's own files
 * call it as func_801C4030, an alias in linker_scripts/hardcoded_syms.txt:
 * spelled sqrtf, cc1 would expand the call inline.)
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

glabel sqrtf
    jr         $ra
     sqrt.s    $f0, $f12
endlabel sqrtf
