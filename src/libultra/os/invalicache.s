/*
 * osInvalICache: invalidate the instruction cache lines over a range.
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

glabel osInvalICache
    blez       $a1, .L801C7378
     nop
    addiu      $t3, $zero, 0x4000
    sltu       $at, $a1, $t3
    beqz       $at, .L801C7380
     nop
    addu       $t0, $a0, $zero
    addu       $t1, $a0, $a1
    sltu       $at, $t0, $t1
    beqz       $at, .L801C7378
     nop
    addiu      $t1, $t1, -0x20
    andi       $t2, $t0, 0x1F
    subu       $t0, $t0, $t2
  .L801C7368:
    cache      0x10, 0x0($t0)
    sltu       $at, $t0, $t1
    bnez       $at, .L801C7368
     addiu     $t0, $t0, 0x20
  .L801C7378:
    jr         $ra
     nop
  .L801C7380:
    lui        $t0, 0x8000
    addu       $t1, $t0, $t3
    addiu      $t1, $t1, -0x20
  .L801C738C:
    cache      0x00, 0x0($t0)
    sltu       $at, $t0, $t1
    bnez       $at, .L801C738C
     addiu     $t0, $t0, (0x80000020 & 0xFFFF)
    jr         $ra
     nop
endlabel osInvalICache
