/*
 * osWritebackDCacheAll: write back and invalidate the whole data cache.
 *
 * libultra's assembly objects were assembly in the SDK and stay assembly
 * here. This file was generated once from the disassembly of the ROM (splat,
 * spimdisasm) and is maintained by hand from now on; it is not copied from
 * any SDK source. Built by the Makefile's build/lib/%.s.o rule: cpp, then GNU
 * as at -O0, so every instruction and nop below is the ROM's.
 */

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

glabel osWritebackDCacheAll
    lui        $t0, 0x8000
    addiu      $t2, $zero, 0x2000
    addu       $t1, $t0, $t2
    addiu      $t1, $t1, -0x10
  .L801C6500:
    cache      0x01, 0x0($t0)
    sltu       $at, $t0, $t1
    bnez       $at, .L801C6500
     addiu     $t0, $t0, (0x80000010 & 0xFFFF)
    jr         $ra
     nop
endlabel osWritebackDCacheAll
