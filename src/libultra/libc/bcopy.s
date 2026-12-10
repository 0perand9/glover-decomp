/*
 * bcopy: memmove semantics, word copies when source and destination share
 * alignment, unaligned lwl/lwr otherwise.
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

glabel bcopy
    beqz       $a2, .L801D1D70
     addu      $a3, $a1, $zero
    beq        $a0, $a1, .L801D1D70
     nop
    slt        $at, $a1, $a0
    bnez       $at, .L801D1D34
     nop
    add        $v0, $a0, $a2
    slt        $at, $a1, $v0
    beqz       $at, .L801D1D34
     nop
    b          .L801D1EA0
     nop
  .L801D1D34:
    slti       $at, $a2, 0x10
    bnez       $at, .L801D1D50
     nop
    andi       $v0, $a0, 0x3
    andi       $v1, $a1, 0x3
    beq        $v0, $v1, .L801D1D78
     nop
  .L801D1D50:
    beqz       $a2, .L801D1D70
     nop
    addu       $v1, $a0, $a2
  .L801D1D5C:
    lb         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x1
    sb         $v0, 0x0($a1)
    bne        $a0, $v1, .L801D1D5C
     addiu     $a1, $a1, 0x1
  .L801D1D70:
    jr         $ra
     addu      $v0, $a3, $zero
  .L801D1D78:
    beqz       $v0, .L801D1DE4
     nop
    addiu      $at, $zero, 0x1
    beq        $v0, $at, .L801D1DC8
     nop
    addiu      $at, $zero, 0x2
    beq        $v0, $at, .L801D1DB0
     nop
    lb         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x1
    sb         $v0, 0x0($a1)
    addiu      $a1, $a1, 0x1
    b          .L801D1DE4
     addiu     $a2, $a2, -0x1
  .L801D1DB0:
    lh         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x2
    sh         $v0, 0x0($a1)
    addiu      $a1, $a1, 0x2
    b          .L801D1DE4
     addiu     $a2, $a2, -0x2
  .L801D1DC8:
    lb         $v0, 0x0($a0)
    lh         $v1, 0x1($a0)
    addiu      $a0, $a0, 0x3
    sb         $v0, 0x0($a1)
    sh         $v1, 0x1($a1)
    addiu      $a1, $a1, 0x3
    addiu      $a2, $a2, -0x3
  .L801D1DE4:
    slti       $at, $a2, 0x20
    bnez       $at, .L801D1E40
     nop
    lw         $v0, 0x0($a0)
    lw         $v1, 0x4($a0)
    lw         $t0, 0x8($a0)
    lw         $t1, 0xC($a0)
    lw         $t2, 0x10($a0)
    lw         $t3, 0x14($a0)
    lw         $t4, 0x18($a0)
    lw         $t5, 0x1C($a0)
    addiu      $a0, $a0, 0x20
    sw         $v0, 0x0($a1)
    sw         $v1, 0x4($a1)
    sw         $t0, 0x8($a1)
    sw         $t1, 0xC($a1)
    sw         $t2, 0x10($a1)
    sw         $t3, 0x14($a1)
    sw         $t4, 0x18($a1)
    sw         $t5, 0x1C($a1)
    addiu      $a1, $a1, 0x20
    b          .L801D1DE4
     addiu     $a2, $a2, -0x20
  .L801D1E40:
    slti       $at, $a2, 0x10
    bnez       $at, .L801D1E7C
     nop
    lw         $v0, 0x0($a0)
    lw         $v1, 0x4($a0)
    lw         $t0, 0x8($a0)
    lw         $t1, 0xC($a0)
    addiu      $a0, $a0, 0x10
    sw         $v0, 0x0($a1)
    sw         $v1, 0x4($a1)
    sw         $t0, 0x8($a1)
    sw         $t1, 0xC($a1)
    addiu      $a1, $a1, 0x10
    b          .L801D1E40
     addiu     $a2, $a2, -0x10
  .L801D1E7C:
    slti       $at, $a2, 0x4
    bnez       $at, .L801D1D50
     nop
    lw         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x4
    sw         $v0, 0x0($a1)
    addiu      $a1, $a1, 0x4
    b          .L801D1E7C
     addiu     $a2, $a2, -0x4
  .L801D1EA0:
    add        $a0, $a0, $a2
    add        $a1, $a1, $a2
    slti       $at, $a2, 0x10
    bnez       $at, .L801D1EC4
     nop
    andi       $v0, $a0, 0x3
    andi       $v1, $a1, 0x3
    beq        $v0, $v1, .L801D1EF4
     nop
  .L801D1EC4:
    beqz       $a2, .L801D1D70
     nop
    addiu      $a0, $a0, -0x1
    addiu      $a1, $a1, -0x1
    subu       $v1, $a0, $a2
  .L801D1ED8:
    lb         $v0, 0x0($a0)
    addiu      $a0, $a0, -0x1
    sb         $v0, 0x0($a1)
    bne        $a0, $v1, .L801D1ED8
     addiu     $a1, $a1, -0x1
    jr         $ra
     addu      $v0, $a3, $zero
  .L801D1EF4:
    beqz       $v0, .L801D1F60
     nop
    addiu      $at, $zero, 0x3
    beq        $v0, $at, .L801D1F44
     nop
    addiu      $at, $zero, 0x2
    beq        $v0, $at, .L801D1F2C
     nop
    lb         $v0, -0x1($a0)
    addiu      $a0, $a0, -0x1
    sb         $v0, -0x1($a1)
    addiu      $a1, $a1, -0x1
    b          .L801D1F60
     addiu     $a2, $a2, -0x1
  .L801D1F2C:
    lh         $v0, -0x2($a0)
    addiu      $a0, $a0, -0x2
    sh         $v0, -0x2($a1)
    addiu      $a1, $a1, -0x2
    b          .L801D1F60
     addiu     $a2, $a2, -0x2
  .L801D1F44:
    lb         $v0, -0x1($a0)
    lh         $v1, -0x3($a0)
    addiu      $a0, $a0, -0x3
    sb         $v0, -0x1($a1)
    sh         $v1, -0x3($a1)
    addiu      $a1, $a1, -0x3
    addiu      $a2, $a2, -0x3
  .L801D1F60:
    slti       $at, $a2, 0x20
    bnez       $at, .L801D1FBC
     nop
    lw         $v0, -0x4($a0)
    lw         $v1, -0x8($a0)
    lw         $t0, -0xC($a0)
    lw         $t1, -0x10($a0)
    lw         $t2, -0x14($a0)
    lw         $t3, -0x18($a0)
    lw         $t4, -0x1C($a0)
    lw         $t5, -0x20($a0)
    addiu      $a0, $a0, -0x20
    sw         $v0, -0x4($a1)
    sw         $v1, -0x8($a1)
    sw         $t0, -0xC($a1)
    sw         $t1, -0x10($a1)
    sw         $t2, -0x14($a1)
    sw         $t3, -0x18($a1)
    sw         $t4, -0x1C($a1)
    sw         $t5, -0x20($a1)
    addiu      $a1, $a1, -0x20
    b          .L801D1F60
     addiu     $a2, $a2, -0x20
  .L801D1FBC:
    slti       $at, $a2, 0x10
    bnez       $at, .L801D1FF8
     nop
    lw         $v0, -0x4($a0)
    lw         $v1, -0x8($a0)
    lw         $t0, -0xC($a0)
    lw         $t1, -0x10($a0)
    addiu      $a0, $a0, -0x10
    sw         $v0, -0x4($a1)
    sw         $v1, -0x8($a1)
    sw         $t0, -0xC($a1)
    sw         $t1, -0x10($a1)
    addiu      $a1, $a1, -0x10
    b          .L801D1FBC
     addiu     $a2, $a2, -0x10
  .L801D1FF8:
    slti       $at, $a2, 0x4
    bnez       $at, .L801D1EC4
     nop
    lw         $v0, -0x4($a0)
    addiu      $a0, $a0, -0x4
    sw         $v0, -0x4($a1)
    addiu      $a1, $a1, -0x4
    b          .L801D1FF8
     addiu     $a2, $a2, -0x4
endlabel bcopy
