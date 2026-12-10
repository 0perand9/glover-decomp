/*
 * osInvalDCache: invalidate the data cache over a range.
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

glabel osInvalDCache
    blez       $a1, .L801C6344
     nop
    addiu      $t3, $zero, 0x2000
    sltu       $at, $a1, $t3
    beqz       $at, .L801C634C
     nop
    addu       $t0, $a0, $zero
    addu       $t1, $a0, $a1
    sltu       $at, $t0, $t1
    beqz       $at, .L801C6344
     nop
    addiu      $t1, $t1, -0x10
    andi       $t2, $t0, 0xF
    beqz       $t2, .L801C6314
     nop
    subu       $t0, $t0, $t2
    cache      0x15, 0x0($t0)
    sltu       $at, $t0, $t1
    beqz       $at, .L801C6344
     nop
    addiu      $t0, $t0, 0x10
  .L801C6314:
    andi       $t2, $t1, 0xF
    beqz       $t2, .L801C6334
     nop
    subu       $t1, $t1, $t2
    cache      0x15, 0x10($t1)
    sltu       $at, $t1, $t0
    bnez       $at, .L801C6344
     nop
  .L801C6334:
    cache      0x11, 0x0($t0)
    sltu       $at, $t0, $t1
    bnez       $at, .L801C6334
     addiu     $t0, $t0, 0x10
  .L801C6344:
    jr         $ra
     nop
  .L801C634C:
    lui        $t0, 0x8000
    addu       $t1, $t0, $t3
    addiu      $t1, $t1, -0x10
  .L801C6358:
    cache      0x01, 0x0($t0)
    sltu       $at, $t0, $t1
    bnez       $at, .L801C6358
     addiu     $t0, $t0, (0x80000010 & 0xFFFF)
    jr         $ra
     nop
endlabel osInvalDCache
