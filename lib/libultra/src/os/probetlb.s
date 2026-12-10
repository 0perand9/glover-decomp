/*
 * __osProbeTLB: virtual to physical through a TLB probe.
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

glabel __osProbeTLB
    mfc0       $t0, $10
    andi       $t1, $t0, 0xFF
    addiu      $at, $zero, -0x2000
    and        $t2, $a0, $at
    or         $t1, $t1, $t2
    mtc0       $t1, $10
    nop
    nop
    nop
    tlbp
    nop
    nop
    mfc0       $t3, $0
    lui        $at, (0x80000000 >> 16)
    and        $t3, $t3, $at
    bnez       $t3, .L801C7E98
     nop
    tlbr
    nop
    nop
    nop
    mfc0       $t3, $5
    addi       $t3, $t3, 0x2000
    srl        $t3, $t3, 1
    and        $t4, $t3, $a0
    bnez       $t4, .L801C7E68
     addi      $t3, $t3, -0x1
    mfc0       $v0, $2
    b          .L801C7E6C
     nop
  .L801C7E68:
    mfc0       $v0, $3
  .L801C7E6C:
    andi       $t5, $v0, 0x2
    beqz       $t5, .L801C7E98
     nop
    lui        $at, (0x3FFFFFC0 >> 16)
    ori        $at, $at, (0x3FFFFFC0 & 0xFFFF)
    and        $v0, $v0, $at
    sll        $v0, $v0, 6
    and        $t5, $a0, $t3
    add        $v0, $v0, $t5
    b          .L801C7E9C
     nop
  .L801C7E98:
    addiu      $v0, $zero, -0x1
  .L801C7E9C:
    mtc0       $t0, $10
    jr         $ra
     nop
endlabel __osProbeTLB
