/*
 * osWritebackDCache: write back the data cache lines over a range.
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

glabel osWritebackDCache
    blez       $a1, .L801C64B8
     nop
    addiu      $t3, $zero, 0x2000
    sltu       $at, $a1, $t3
    beqz       $at, .L801C64C0
     nop
    addu       $t0, $a0, $zero
    addu       $t1, $a0, $a1
    sltu       $at, $t0, $t1
    beqz       $at, .L801C64B8
     nop
    addiu      $t1, $t1, -0x10
    andi       $t2, $t0, 0xF
    subu       $t0, $t0, $t2
  .L801C64A8:
    cache      0x19, 0x0($t0)
    sltu       $at, $t0, $t1
    bnez       $at, .L801C64A8
     addiu     $t0, $t0, 0x10
  .L801C64B8:
    jr         $ra
     nop
  .L801C64C0:
    lui        $t0, 0x8000
    addu       $t1, $t0, $t3
    addiu      $t1, $t1, -0x10
  .L801C64CC:
    cache      0x01, 0x0($t0)
    sltu       $at, $t0, $t1
    bnez       $at, .L801C64CC
     addiu     $t0, $t0, (0x80000010 & 0xFFFF)
    jr         $ra
     nop
endlabel osWritebackDCache
